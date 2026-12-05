! test_fortran.f90 -- the Fortran binding (bindings/fortran) against
! tests/fakedev: the scenario every binding's test follows.  Built with the
! binding by tests/bindings.sh (warnings are errors) and run with FAKEDEV
! and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC licence:
! see COPYING.

module test_support
  use seatuya
  implicit none
  character(len=*), parameter :: KEY = "0123456789abcdef"
  character(len=*), parameter :: DEV = "bfa1b2c3d4e5f60718293a"
  character(len=:), allocatable :: tmp, seen
  integer :: failed = 0

contains

  subroutine check(name, got, want)
    character(len=*), intent(in) :: name, got, want
    if (got == want .and. len(got) == len(want)) then
      print "(a)", "PASS: " // name
    else
      print "(a)", "FAIL: " // name // ": got [" // got // "], want [" // want // "]"
      failed = failed + 1
    end if
  end subroutine check

  function str(i) result(s)
    integer, intent(in) :: i
    character(len=:), allocatable :: s
    character(len=20) :: buf
    write (buf, "(i0)") i
    s = trim(buf)
  end function str

  function yes(b) result(s)
    logical, intent(in) :: b
    character(len=:), allocatable :: s
    s = trim(merge("true ", "false", b))
  end function yes

  ! data points as "1=false 2=-5 3=hello 4=2.5"
  function show(p) result(s)
    type(seatuya_dp), intent(in) :: p(:)
    character(len=:), allocatable :: s
    integer :: i
    s = ""
    do i = 1, size(p)
      if (i > 1) s = s // " "
      s = s // str(p(i)%id) // "=" // text(p(i)%value)
    end do
  end function show

  ! the trace procedure: "out frame" or "in frame", comma-separated
  subroutine saw(sent, frame)
    logical, intent(in) :: sent
    integer(c_int8_t), intent(in) :: frame(:)
    character(len=:), allocatable :: what
    what = trim(merge("out", "in ", sent))
    if (size(frame) > 20) what = what // " frame"
    if (len(seen) > 0) seen = seen // ","
    seen = seen // what
  end subroutine saw

  ! a fakedev, started and ready, NAME naming its files
  subroutine fake(v, log, name)
    character(len=*), intent(in) :: v, log, name
    character(len=4096) :: exe
    character(len=:), allocatable :: rdy
    integer :: n, u, ios
    character(len=16) :: line
    call get_environment_variable("FAKEDEV", exe)
    rdy = tmp // "/" // name // ".ready"
    call execute_command_line("rm -f '" // rdy // "'; '" // trim(exe) // "' -v " // v // &
        " -k " // KEY // " -i " // DEV // " -l '" // log // "' -t 60 -s " // &
        "'{""1"":false,""2"":-5,""3"":""hello"",""4"":2.5}' > '" // rdy // "' & echo $! > '" // &
        tmp // "/" // name // ".pid'")
    do n = 1, 2000
      line = ""
      open (newunit=u, file=rdy, action="read", iostat=ios)
      if (ios == 0) then
        read (u, "(a)", iostat=ios) line
        close (u)
      end if
      if (line == "ready") return
      call execute_command_line("sleep 0.01")
    end do
    print "(a)", "fake " // name // " never became ready"
    error stop 1
  end subroutine fake

  subroutine stop_fake(name)
    character(len=*), intent(in) :: name
    character(len=:), allocatable :: pid
    pid = tmp // "/" // name // ".pid"
    call execute_command_line("p=$(cat '" // pid // "'); kill $p; while kill -0 $p 2>/dev/null; " // &
        "do sleep 0.01; done")
  end subroutine stop_fake

  ! the CONTROL lines of a fakedev's log
  function controls(log) result(s)
    character(len=*), intent(in) :: log
    character(len=:), allocatable :: s
    character(len=1024) :: line
    integer :: u, ios, i
    s = ""
    open (newunit=u, file=log, action="read")
    do
      read (u, "(a)", iostat=ios) line
      if (ios /= 0) exit
      i = index(line, " CONTROL ")
      if (i > 0) then
        if (len(s) > 0) s = s // "|"
        s = s // trim(adjustl(line(i + 1:)))
      end if
    end do
    close (u)
  end function controls

  ! opening DEV in VERSION: its error code, or 0
  integer function open_code(v)
    character(len=*), intent(in) :: v
    type(seatuya_device) :: d
    call d%open(DEV, "127.0.0.1", KEY, v, timeout_ms=500, stat=open_code)
    call d%close()
  end function open_code

end module test_support

program test_fortran
  use seatuya_ffi, only: tuya_errstr, tuya_new, tuya_set_credentials, tuya_connect_tcp, &
      tuya_session_begin, tuya_recv_frame, tuya_session_end, tuya_session, tuya_free, &
      TUYA_PROTO_V35
  use seatuya
  use test_support
  implicit none
  character(len=4096) :: buf
  character(len=3) :: versions(2) = ["3.3", "3.5"]
  character(len=:), allocatable :: v, log
  character(len=200) :: msg
  type(seatuya_device) :: d
  type(seatuya_config) :: c
  type(c_ptr) :: h
  integer(c_int8_t), allocatable :: frame(:)
  integer(c_int8_t) :: raw(4096)
  integer :: k, n, rc

  call get_environment_variable("TMPDIR_BIND", buf)
  tmp = trim(buf)
  if (len(tmp) == 0) tmp = "."

  call check("version", seatuya_version(), "0.2.0")
  call check("enum", str(TUYA_ERR_TIMEOUT) // str(TUYA_PROTO_V35), "-63")
  call check("errstr", tuya_errstr(TUYA_ERR_TIMEOUT), "timed out")
  call check("a bad version", str(open_code("9.9")), str(TUYA_ERR_INVAL))

  do k = 1, 2
    v = trim(versions(k))
    log = tmp // "/fake-fortran-" // v // ".log"
    call check(v // " refused", str(open_code(v)), str(TUYA_ERR_CONNECT))
    call fake(v, log, "fortran-" // v)
    call d%open(DEV, "127.0.0.1", KEY, v)
    call check(v // " established", yes(d%is_established()), "true")
    call check(v // " device_id", d%device_id(), DEV)
    call check(v // " protocol", d%protocol(), v)
    call d%refresh()
    call check(v // " refresh", show(d%dps()), "1=false 2=-5 3=hello 4=2.5")
    call check(v // " get 3", text(d%get(3)), "hello")
    call check(v // " absent", yes(d%has(99)), "false")
    call d%set(1, .true.)
    call d%write([point(3, "world"), point(2, 450)])
    call d%refresh()
    call check(v // " after the writes", show(d%dps()), "1=true 2=450 3=world 4=2.5")
    seen = ""
    call d%trace(saw)
    call d%ping()
    call d%trace()
    call check(v // " trace: the heartbeat out, its answer in", seen, "out frame,in frame")
    call d%frame_build(TUYA_CMD_DP_QUERY, frame)
    call d%send_raw(frame)
    call d%recv_frame(frame, minsize=30)
    call d%frame_decode(frame)
    call check(v // " frames by hand", text(d%get(3)), "world")
    call check(v // " status_json", yes(index(d%status_json(), """world""") > 0), "true")
    ! the last two writes the device is to receive
    call d%set(1, .false.)
    call d%set(2, 7)
    call d%close()
    call d%close()
    msg = ""
    call d%ping(stat=rc, errmsg=msg)
    call check(v // " closed", str(rc), str(TUYA_ERR_STATE))
    call check(v // " closed: its message", trim(msg), "the device is closed: " // tuya_errstr(TUYA_ERR_STATE))
    call stop_fake("fortran-" // v)
    call check(v // " the device received", controls(log), &
        "CONTROL 1=true|CONTROL 2=450 3=""world""|CONTROL 1=false|CONTROL 2=7")
  end do

  ! the handshake a step at a time, through the raw layer
  call fake("3.5", tmp // "/fake-fortran-hs.log", "fortran-hs")
  call check("hs new", str(tuya_new(h, "3.5")), "0")
  call check("hs credentials", str(tuya_set_credentials(h, DEV, KEY)), "0")
  call check("hs connect_tcp", str(tuya_connect_tcp(h, "127.0.0.1", 0)), "0")
  call check("hs session_begin", str(tuya_session_begin(h)), "0")
  n = tuya_recv_frame(h, raw, 0)
  call check("hs answer", yes(n > 0), "true")
  call check("hs session_end", str(tuya_session_end(h, raw(1:max(n, 0)))), "0")
  call check("hs established", str(tuya_session(h)), str(TUYA_SESSION_ESTABLISHED))
  call tuya_free(h)
  call stop_fake("fortran-hs")

  ! seatuya.conf
  block
    integer :: u
    open (newunit=u, file=tmp // "/seatuya-fortran.conf", action="write", status="replace")
    write (u, "(a)") "[kitchen]", "device_id = """ // DEV // """", "local_key = """ // KEY // """", &
        "ip = ""127.0.0.1""", "version = ""3.3"""
    close (u)
  end block
  call fake("3.3", tmp // "/fake-fortran-conf.log", "fortran-conf")
  call d%from_config("kitchen", tmp // "/seatuya-fortran.conf")
  call d%refresh()
  call check("conf: from_config", text(d%get(3)), "hello")
  call d%close()
  call stop_fake("fortran-conf")
  call c%load(tmp // "/seatuya-fortran.conf")
  call check("conf: get", c%get("kitchen", "version"), "3.3")
  call check("conf: absent key", c%get("kitchen", "nothing", "absent"), "absent")
  call c%close()
  call c%close()
  call check("conf: closed", c%get("kitchen", "version", "absent"), "absent")
  call c%load(tmp // "/absent.conf", stat=rc)
  call check("conf: absent file", yes(rc /= 0), "true")

  print "(i0,a)", failed, " failed"
  if (failed > 0) error stop 1
end program test_fortran
