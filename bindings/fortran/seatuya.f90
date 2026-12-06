! seatuya.f90 -- the idiomatic layer of seatuya's Fortran binding, the
! module seatuya, over the generated raw layer seatuya_ffi:
!
!   use seatuya
!   type(seatuya_device) :: d
!   call d%open(device_id, "192.168.1.50", local_key, "3.5")
!   call d%refresh()                    ! then d%dps(), d%get(dp)
!   call d%set(1, .true.)               ! one data point, by its type
!   call d%write([point(1, .true.), point(2, 500)])   ! several, one frame
!   call d%close()                      ! or let it go out of scope
!   call k%from_config("sousvide")      ! from seatuya.conf
!
! Fortran has no exceptions: a call that can fail takes the optional
! arguments stat (0, or the TUYA_ERR_* status) and errmsg, as allocate
! and open do, and stops the program with the message when stat is not
! given.  A device or configuration frees itself when it goes out of
! scope (its final procedure), so it is not to be copied: pass it by
! reference.  The raw layer stays open: d%handle() for any call of
! seatuya_ffi, whose constants (TUYA_CMD_*, TUYA_ERR_*) this module
! passes on.
!
! Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
module seatuya
  use, intrinsic :: iso_c_binding
  use seatuya_ffi
  implicit none
  private

  public :: seatuya_version, seatuya_device, seatuya_config, seatuya_value, seatuya_dp
  public :: point, json_point, text
  public :: c_ptr, c_int8_t, c_double
  public :: TUYA_ERR_INVAL, TUYA_ERR_NOMEM, TUYA_ERR_STATE, TUYA_ERR_RESOLVE, &
            TUYA_ERR_CONNECT, TUYA_ERR_TIMEOUT, TUYA_ERR_IO, TUYA_ERR_PROTOCOL, &
            TUYA_ERR_CRYPTO, TUYA_ERR_SESSION, TUYA_ERR_DEVICE, TUYA_ERR_NOSPACE, &
            TUYA_ERR_AGAIN, TUYA_VAL_NONE, TUYA_VAL_BOOL, TUYA_VAL_INT, TUYA_VAL_STR, &
            TUYA_VAL_JSON, TUYA_VAL_NUMBER, TUYA_CMD_DP_QUERY, TUYA_CMD_CONTROL, &
            TUYA_CMD_HEART_BEAT, TUYA_MAX_FRAME, TUYA_SESSION_ESTABLISHED

  !> a data point's value: KIND is TUYA_VAL_BOOL (in B), _INT (I), _NUMBER
  !! (X), _STR or _JSON (S, the text of an object or array), or _NONE
  type :: seatuya_value
    integer :: kind = TUYA_VAL_NONE
    logical :: b = .false.
    integer :: i = 0
    real(c_double) :: x = 0
    character(len=:), allocatable :: s
  end type seatuya_value

  !> a data point: its number and its value
  type :: seatuya_dp
    integer :: id = 0
    type(seatuya_value) :: value
  end type seatuya_dp

  !> what a trace procedure is: SENT is true for a frame sent
  abstract interface
    subroutine seatuya_trace(sent, frame)
      import :: c_int8_t
      logical, intent(in) :: sent
      integer(c_int8_t), intent(in) :: frame(:)
    end subroutine seatuya_trace
  end interface
  public :: seatuya_trace

  type :: trace_box
    procedure(seatuya_trace), pointer, nopass :: fn => null()
  end type trace_box

  !> one device; freed by close, or when it goes out of scope
  type :: seatuya_device
    private
    type(c_ptr) :: h = c_null_ptr
    type(trace_box), pointer :: tr => null()
  contains
    procedure :: open => device_open
    procedure :: from_config => device_from_config
    procedure :: close => device_close
    procedure :: handle => device_handle
    procedure :: is_open => device_is_open
    procedure :: reconnect => device_reconnect
    procedure :: disconnect => device_disconnect
    procedure :: device_id => device_device_id
    procedure :: host => device_host
    procedure :: protocol => device_protocol
    procedure :: session => device_session
    procedure :: is_connected => device_is_connected
    procedure :: is_established => device_is_established
    procedure :: refresh => device_refresh
    procedure :: count => device_count
    procedure :: dps => device_dps
    procedure :: get => device_get
    procedure :: has => device_has
    procedure, private :: set_bool, set_int, set_real, set_str
    generic :: set => set_bool, set_int, set_real, set_str
    procedure :: write => device_write
    procedure :: ping => device_ping
    procedure :: status_json => device_status_json
    procedure :: frame_build => device_frame_build
    procedure :: frame_decode => device_frame_decode
    procedure :: send_raw => device_send_raw
    procedure :: recv_frame => device_recv_frame
    procedure :: trace => device_trace
    final :: device_final
  end type seatuya_device

  !> seatuya.conf (seatuya.conf(5)), or a tinytuya.json; freed by close,
  !! or when it goes out of scope
  type :: seatuya_config
    private
    type(c_ptr) :: c = c_null_ptr
  contains
    procedure :: load => config_load
    procedure :: get => config_get
    procedure :: close => config_close
    final :: config_final
  end type seatuya_config

  !> a data point to write, its value's kind taken from its type
  interface point
    module procedure point_bool, point_int, point_real, point_str
  end interface point

contains

  ! ---- errors

  ! RC, when it is negative, into STAT and ERRMSG; or, without STAT, the
  ! program stops with the message.  STAT is 0 otherwise.
  subroutine status(rc, what, stat, errmsg)
    integer, intent(in) :: rc
    character(len=*), intent(in) :: what
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (present(stat)) stat = min(rc, 0)
    if (rc >= 0) return
    if (present(errmsg)) errmsg = what // ": " // tuya_errstr(rc)
    if (.not. present(stat)) error stop "seatuya: " // what // ": " // tuya_errstr(rc)
  end subroutine status

  !> the library's version, "0.2.0"
  function seatuya_version() result(v)
    character(len=:), allocatable :: v
    v = tuya_version()
  end function seatuya_version

  ! ---- values

  !> a value as text: true, 450, 2.5, hello
  function text(v) result(s)
    type(seatuya_value), intent(in) :: v
    character(len=:), allocatable :: s
    character(len=40) :: buf
    select case (v%kind)
    case (TUYA_VAL_BOOL)
      s = merge("true ", "false", v%b)
      s = trim(s)
    case (TUYA_VAL_INT)
      write (buf, "(i0)") v%i
      s = trim(buf)
    case (TUYA_VAL_NUMBER)
      if (allocated(v%s)) then
        s = v%s
      else
        write (buf, "(g0)") v%x
        s = trim(buf)
      end if
    case (TUYA_VAL_STR, TUYA_VAL_JSON)
      s = v%s
    case default
      s = ""
    end select
  end function text

  function point_bool(id, b) result(p)
    integer, intent(in) :: id
    logical, intent(in) :: b
    type(seatuya_dp) :: p
    p%id = id
    p%value%kind = TUYA_VAL_BOOL
    p%value%b = b
  end function point_bool

  function point_int(id, i) result(p)
    integer, intent(in) :: id, i
    type(seatuya_dp) :: p
    p%id = id
    p%value%kind = TUYA_VAL_INT
    p%value%i = i
  end function point_int

  function point_real(id, x) result(p)
    integer, intent(in) :: id
    real(c_double), intent(in) :: x
    type(seatuya_dp) :: p
    p%id = id
    p%value%kind = TUYA_VAL_NUMBER
    p%value%x = x
  end function point_real

  function point_str(id, s) result(p)
    integer, intent(in) :: id
    character(len=*), intent(in) :: s
    type(seatuya_dp) :: p
    p%id = id
    p%value%kind = TUYA_VAL_STR
    p%value%s = s
  end function point_str

  !> a data point to write whose value is an object or array, as its text
  function json_point(id, s) result(p)
    integer, intent(in) :: id
    character(len=*), intent(in) :: s
    type(seatuya_dp) :: p
    p%id = id
    p%value%kind = TUYA_VAL_JSON
    p%value%s = s
  end function json_point

  ! ---- the device

  !> opens a device, connected to HOST (PORT 0: the protocol's) in
  !! protocol VERSION, unless CONNECT is false; TIMEOUT_MS -1: the default
  subroutine device_open(d, device_id, host, local_key, version, port, timeout_ms, &
                         connect, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    character(len=*), intent(in) :: device_id, host, local_key
    character(len=*), intent(in), optional :: version
    integer, intent(in), optional :: port, timeout_ms
    logical, intent(in), optional :: connect
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    integer :: rc
    call d%close()
    if (present(version)) then
      rc = tuya_new(d%h, version)
    else
      rc = tuya_new(d%h, "3.3")
    end if
    if (rc < 0) then
      call status(rc, "tuya_new", stat, errmsg)
      return
    end if
    rc = tuya_set_credentials(d%h, device_id, local_key)
    if (rc >= 0 .and. present(timeout_ms)) then
      if (timeout_ms >= 0) rc = tuya_set_timeout(d%h, timeout_ms)
    end if
    if (rc >= 0) then
      if (.not. present(connect)) then
        rc = tuya_connect(d%h, host, port_of(port))
      else if (connect) then
        rc = tuya_connect(d%h, host, port_of(port))
      end if
    end if
    if (rc < 0) call d%close()
    call status(rc, "open " // host, stat, errmsg)
  contains
    integer function port_of(p)
      integer, intent(in), optional :: p
      port_of = 0
      if (present(p)) port_of = p
    end function port_of
  end subroutine device_open

  !> opens the device [NAME] of seatuya.conf at PATH (absent: the usual place)
  subroutine device_from_config(d, name, path, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    character(len=*), intent(in) :: name
    character(len=*), intent(in), optional :: path
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    type(seatuya_config) :: c
    character(len=:), allocatable :: id, ip, key, ver
    integer :: rc
    call c%load(path, stat=rc, errmsg=errmsg)
    if (rc < 0) then
      call status(rc, "seatuya.conf", stat, errmsg)
      return
    end if
    id = c%get(name, "device_id")
    ip = c%get(name, "ip")
    key = c%get(name, "local_key")
    ver = c%get(name, "version", "3.3")
    call c%close()
    if (len(id) == 0 .or. len(ip) == 0 .or. len(key) == 0) then
      call status(TUYA_ERR_INVAL, "[" // name // "] lacks device_id, ip or local_key", stat, errmsg)
      return
    end if
    call d%open(id, ip, key, ver, stat=stat, errmsg=errmsg)
  end subroutine device_from_config

  !> frees the device; it may be called more than once
  subroutine device_close(d)
    class(seatuya_device), intent(inout) :: d
    if (c_associated(d%h)) then
      call tuya_set_trace(d%h, c_null_funptr, c_null_ptr)
      call tuya_free(d%h)
      d%h = c_null_ptr
    end if
    if (associated(d%tr)) deallocate(d%tr)
    d%tr => null()
  end subroutine device_close

  subroutine device_final(d)
    type(seatuya_device), intent(inout) :: d
    call d%close()
  end subroutine device_final

  !> the raw handle, for seatuya_ffi's calls (c_null_ptr once closed)
  function device_handle(d) result(h)
    class(seatuya_device), intent(in) :: d
    type(c_ptr) :: h
    h = d%h
  end function device_handle

  logical function device_is_open(d)
    class(seatuya_device), intent(in) :: d
    device_is_open = c_associated(d%h)
  end function device_is_open

  ! TUYA_ERR_STATE into STAT when D is closed; true when it is open
  logical function alive(d, stat, errmsg)
    class(seatuya_device), intent(in) :: d
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    alive = c_associated(d%h)
    if (.not. alive) call status(TUYA_ERR_STATE, "the device is closed", stat, errmsg)
  end function alive

  subroutine device_reconnect(d, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (alive(d, stat, errmsg)) call status(tuya_reconnect(d%h), "reconnect", stat, errmsg)
  end subroutine device_reconnect

  subroutine device_disconnect(d)
    class(seatuya_device), intent(inout) :: d
    if (c_associated(d%h)) call tuya_disconnect(d%h)
  end subroutine device_disconnect

  function device_device_id(d) result(s)
    class(seatuya_device), intent(in) :: d
    character(len=:), allocatable :: s
    integer :: rc
    s = ""
    if (c_associated(d%h)) rc = tuya_device_id(d%h, s)
  end function device_device_id

  function device_host(d) result(s)
    class(seatuya_device), intent(in) :: d
    character(len=:), allocatable :: s
    integer :: rc
    s = ""
    if (c_associated(d%h)) rc = tuya_host(d%h, s)
  end function device_host

  !> the protocol's name, "3.5"
  function device_protocol(d) result(s)
    class(seatuya_device), intent(in) :: d
    character(len=:), allocatable :: s
    integer :: rc
    s = ""
    if (c_associated(d%h)) rc = tuya_protocol_name(tuya_protocol(d%h), s)
  end function device_protocol

  !> the session's state, a TUYA_SESSION_* value
  integer function device_session(d)
    class(seatuya_device), intent(in) :: d
    device_session = 0
    if (c_associated(d%h)) device_session = tuya_session(d%h)
  end function device_session

  logical function device_is_connected(d)
    class(seatuya_device), intent(in) :: d
    device_is_connected = .false.
    if (c_associated(d%h)) device_is_connected = tuya_fd(d%h) >= 0
  end function device_is_connected

  logical function device_is_established(d)
    class(seatuya_device), intent(in) :: d
    device_is_established = d%session() == TUYA_SESSION_ESTABLISHED
  end function device_is_established

  ! the value at position I
  function value_at(h, i) result(v)
    type(c_ptr), intent(in) :: h
    integer, intent(in) :: i
    type(seatuya_value) :: v
    integer :: ios, rc
    v%kind = tuya_dp_type_at(h, i)
    select case (v%kind)
    case (TUYA_VAL_BOOL)
      v%b = tuya_dp_int_at(h, i) /= 0
    case (TUYA_VAL_INT)
      v%i = tuya_dp_int_at(h, i)
    case (TUYA_VAL_NUMBER)
      rc = tuya_dp_str_at(h, i, v%s)
      read (v%s, *, iostat=ios) v%x
      if (ios /= 0) v%kind = TUYA_VAL_JSON
    case (TUYA_VAL_STR, TUYA_VAL_JSON)
      rc = tuya_dp_str_at(h, i, v%s)
    case default
      v%kind = TUYA_VAL_NONE
    end select
  end function value_at

  !> asks the device for its data points; then dps, get, has
  subroutine device_refresh(d, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (alive(d, stat, errmsg)) call status(tuya_refresh(d%h), "refresh", stat, errmsg)
  end subroutine device_refresh

  !> how many data points the last exchange left
  integer function device_count(d)
    class(seatuya_device), intent(in) :: d
    device_count = 0
    if (c_associated(d%h)) device_count = tuya_dp_count(d%h)
  end function device_count

  !> the data points the last exchange left, in the order of their numbers
  function device_dps(d) result(r)
    class(seatuya_device), intent(in) :: d
    type(seatuya_dp), allocatable :: r(:)
    type(seatuya_dp) :: t
    integer :: i, j, n
    n = d%count()
    allocate(r(n))
    do i = 1, n
      r(i)%id = tuya_dp_id_at(d%h, i - 1)
      r(i)%value = value_at(d%h, i - 1)
    end do
    do i = 2, n
      t = r(i)
      j = i - 1
      do while (j >= 1)
        if (r(j)%id <= t%id) exit
        r(j + 1) = r(j)
        j = j - 1
      end do
      r(j + 1) = t
    end do
  end function device_dps

  !> one data point's value; its kind is TUYA_VAL_NONE when there is none
  function device_get(d, dp) result(v)
    class(seatuya_device), intent(in) :: d
    integer, intent(in) :: dp
    type(seatuya_value) :: v
    integer :: i
    if (.not. c_associated(d%h)) return
    i = tuya_dp_index(d%h, dp)
    if (i >= 0) v = value_at(d%h, i)
  end function device_get

  logical function device_has(d, dp)
    class(seatuya_device), intent(in) :: d
    integer, intent(in) :: dp
    device_has = .false.
    if (c_associated(d%h)) device_has = tuya_dp_index(d%h, dp) >= 0
  end function device_has

  !> writes one data point, its kind taken from its type
  subroutine set_bool(d, dp, b, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(in) :: dp
    logical, intent(in) :: b
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    call d%write([point(dp, b)], stat, errmsg)
  end subroutine set_bool

  subroutine set_int(d, dp, i, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(in) :: dp, i
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    call d%write([point(dp, i)], stat, errmsg)
  end subroutine set_int

  subroutine set_real(d, dp, x, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(in) :: dp
    real(c_double), intent(in) :: x
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    call d%write([point(dp, x)], stat, errmsg)
  end subroutine set_real

  subroutine set_str(d, dp, s, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(in) :: dp
    character(len=*), intent(in) :: s
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    call d%write([point(dp, s)], stat, errmsg)
  end subroutine set_str

  !> X as a JSON number that reads back as the same number (15 to 17
  !! digits), a point in every locale (formatted I/O knows no locale unless
  !! asked); "" when X is not finite
  function number_text(x) result(t)
    use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
    real(c_double), intent(in) :: x
    character(len=:), allocatable :: t
    character(len=48) :: buf
    character(len=24) :: fmt
    real(c_double) :: back
    integer :: nd, ios
    t = ""
    if (.not. ieee_is_finite(x)) return
    do nd = 15, 17
      write (fmt, "(a,i0,a)") "(es40.", nd - 1, "e3)"
      write (buf, fmt) x
      read (buf, *, iostat=ios) back
      if (ios == 0) then
        if (.not. (back < x) .and. .not. (back > x)) exit
      end if
    end do
    t = trim(adjustl(buf))
  end function number_text

  !> writes data points in one frame, in the order of their numbers
  subroutine device_write(d, points, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    type(seatuya_dp), intent(in) :: points(:)
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    integer :: rc, k, i, last, next
    character(len=12) :: num
    if (.not. alive(d, stat, errmsg)) return
    rc = tuya_write_begin(d%h)
    last = -1
    num = ""
    do k = 1, size(points)
      if (rc < 0) exit
      ! the smallest number above the last written
      next = 0
      do i = 1, size(points)
        if (points(i)%id > last .and. (next == 0 .or. points(i)%id < points(max(next, 1))%id)) next = i
      end do
      if (next == 0) exit
      associate (p => points(next))
        select case (p%value%kind)
        case (TUYA_VAL_BOOL)
          rc = tuya_write_bool(d%h, p%id, merge(1, 0, p%value%b))
        case (TUYA_VAL_INT)
          rc = tuya_write_int(d%h, p%id, p%value%i)
        case (TUYA_VAL_NUMBER)
          rc = tuya_write_number(d%h, p%id, number_text(p%value%x))
          if (len(number_text(p%value%x)) == 0) rc = TUYA_ERR_INVAL
        case (TUYA_VAL_STR, TUYA_VAL_JSON)
          rc = tuya_write_str(d%h, p%id, p%value%s)
        case default
          rc = TUYA_ERR_INVAL
        end select
        last = p%id
        write (num, "(i0)") p%id
      end associate
    end do
    if (rc < 0) then
      call tuya_write_abort(d%h)
      call status(rc, "dp " // trim(num), stat, errmsg)
      return
    end if
    call status(tuya_write_commit(d%h), "write", stat, errmsg)
  end subroutine device_write

  !> sends a heartbeat and waits for its answer
  subroutine device_ping(d, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (alive(d, stat, errmsg)) call status(tuya_ping(d%h), "ping", stat, errmsg)
  end subroutine device_ping

  !> the last answer as the device sent it, or ""
  function device_status_json(d) result(s)
    class(seatuya_device), intent(in) :: d
    character(len=:), allocatable :: s
    integer :: rc
    s = ""
    if (c_associated(d%h)) rc = tuya_status_json(d%h, s)
  end function device_status_json

  ! ---- frames and bytes (the lower layers)

  !> an encrypted frame for CMD (a TUYA_CMD_* value) into FRAME, with
  !! PAYLOAD (absent: the command's own)
  subroutine device_frame_build(d, cmd, frame, payload, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer, intent(in) :: cmd
    integer(c_int8_t), allocatable, intent(out) :: frame(:)
    character(len=*), intent(in), optional :: payload
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    integer(c_int8_t) :: buf(TUYA_MAX_FRAME)
    integer :: n
    allocate(frame(0))
    if (.not. alive(d, stat, errmsg)) return
    if (present(payload)) then
      n = tuya_frame_build(d%h, cmd, payload, buf)
    else
      n = tuya_frame_build(d%h, cmd, "", buf)
    end if
    if (n > 0) frame = buf(1:n)
    call status(n, "frame_build", stat, errmsg)
  end subroutine device_frame_build

  !> decrypts a received frame and keeps its data points
  subroutine device_frame_decode(d, frame, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer(c_int8_t), intent(in) :: frame(:)
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (alive(d, stat, errmsg)) call status(tuya_frame_decode(d%h, frame), "frame_decode", stat, errmsg)
  end subroutine device_frame_decode

  !> sends bytes as they are
  subroutine device_send_raw(d, bytes, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer(c_int8_t), intent(in) :: bytes(:)
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    if (alive(d, stat, errmsg)) call status(tuya_send(d%h, bytes), "send_raw", stat, errmsg)
  end subroutine device_send_raw

  !> receives one whole frame, of MINSIZE bytes at least, into FRAME
  subroutine device_recv_frame(d, frame, minsize, stat, errmsg)
    class(seatuya_device), intent(inout) :: d
    integer(c_int8_t), allocatable, intent(out) :: frame(:)
    integer, intent(in), optional :: minsize
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    integer(c_int8_t) :: buf(TUYA_MAX_FRAME)
    integer :: n, m
    allocate(frame(0))
    if (.not. alive(d, stat, errmsg)) return
    m = 0
    if (present(minsize)) m = minsize
    n = tuya_recv_frame(d%h, buf, m)
    if (n > 0) frame = buf(1:n)
    call status(n, "recv_frame", stat, errmsg)
  end subroutine device_recv_frame

  ! the C callback: the device's trace procedure, with the frame copied
  subroutine trampoline(ctx, tx, buf, len) bind(C, name="")
    type(c_ptr), value :: ctx
    integer(c_int), value :: tx
    type(c_ptr), value :: buf
    integer(c_int), value :: len
    type(trace_box), pointer :: box
    integer(c_int8_t), pointer :: bytes(:)
    integer(c_int8_t), allocatable :: frame(:)
    call c_f_pointer(ctx, box)
    allocate(frame(0))
    if (c_associated(buf) .and. len > 0) then
      call c_f_pointer(buf, bytes, [len])
      frame = bytes
    end if
    if (associated(box%fn)) call box%fn(tx /= 0, frame)
  end subroutine trampoline

  !> FN sent frame, for every frame sent or received; absent stops it
  subroutine device_trace(d, fn)
    class(seatuya_device), intent(inout) :: d
    procedure(seatuya_trace), optional :: fn
    ! the address taken at run time: gfortran folds c_funloc of a procedure
    ! into a constant that needs a text relocation in a PIE
    procedure(tuya_trace_fn), pointer :: tp
    if (.not. c_associated(d%h)) return
    call tuya_set_trace(d%h, c_null_funptr, c_null_ptr)
    if (associated(d%tr)) deallocate(d%tr)
    d%tr => null()
    if (present(fn)) then
      allocate(d%tr)
      d%tr%fn => fn
      tp => trampoline
      call tuya_set_trace(d%h, c_funloc(tp), c_loc(d%tr))
    end if
  end subroutine device_trace

  ! ---- seatuya.conf

  !> reads the file at PATH (absent: the usual place); a tinytuya.json
  !! when TINYTUYA is true
  subroutine config_load(c, path, tinytuya, stat, errmsg)
    class(seatuya_config), intent(inout) :: c
    character(len=*), intent(in), optional :: path
    logical, intent(in), optional :: tinytuya
    integer, intent(out), optional :: stat
    character(len=*), intent(inout), optional :: errmsg
    character(len=:), allocatable :: p, e
    logical :: tt
    integer :: rc
    call c%close()
    p = ""
    if (present(path)) p = path
    tt = .false.
    if (present(tinytuya)) tt = tinytuya
    c%c = c_null_ptr
    if (tt) then
      rc = tuya_conf_load_tinytuya(p, c%c)
    else
      rc = tuya_conf_load(p, c%c)
    end if
    if (.not. c_associated(c%c)) then
      call status(TUYA_ERR_NOMEM, "no memory for the configuration", stat, errmsg)
      return
    end if
    rc = tuya_conf_error(c%c, e)
    if (len(e) > 0) then
      call c%close()
      if (present(errmsg)) errmsg = e
      if (present(stat)) then
        stat = TUYA_ERR_INVAL
      else
        error stop "seatuya: " // e
      end if
      return
    end if
    if (present(stat)) stat = 0
  end subroutine config_load

  !> KEY in [TABLE] ("": tinytuya.json's top level), or DEFAULT ("")
  function config_get(c, table, key, default) result(v)
    class(seatuya_config), intent(in) :: c
    character(len=*), intent(in) :: table, key
    character(len=*), intent(in), optional :: default
    character(len=:), allocatable :: v
    integer :: rc
    v = ""
    if (c_associated(c%c)) rc = tuya_conf_get(c%c, table, key, v)
    if (len(v) == 0 .and. present(default)) v = default
  end function config_get

  !> frees it; it may be called more than once
  subroutine config_close(c)
    class(seatuya_config), intent(inout) :: c
    if (c_associated(c%c)) call tuya_conf_free(c%c)
    c%c = c_null_ptr
  end subroutine config_close

  subroutine config_final(c)
    type(seatuya_config), intent(inout) :: c
    call c%close()
  end subroutine config_final

end module seatuya
