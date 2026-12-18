! seatuya_ffi.f90 -- the raw layer of seatuya's Fortran binding: the
! module seatuya_ffi, over iso_c_binding.
! Made by tools/genapi from api/seatuya.api (make api): do not edit.
! Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
!
! Every call of libseatuya (seatuya(3)) under its C name, with Fortran's
! types: a string is character(len=*), "" passed as NULL, and a string
! result an allocatable character, "" for NULL; an out argument is an
! intent(out) dummy; bytes are an integer(c_int8_t) array, and a buffer
! the call fills is such an array given whole; a data point's number is
! a default integer from 0 to 65535.  Handles are type(c_ptr), freed by
! their free call alone.  A callback is c_funloc of a bind(C) procedure
! with the callback's abstract interface.  Fortran 2008; link with
! -lseatuya.  The idiomatic layer is the module seatuya.
module seatuya_ffi
  use, intrinsic :: iso_c_binding
  implicit none
  private
  public :: c_ptr, c_null_ptr, c_funptr, c_null_funptr, c_associated, c_funloc, c_loc
  public :: c_int, c_int8_t, c_int16_t, c_int32_t, c_intptr_t, c_double, c_bool

  ! enum tuya_err
  integer, parameter, public :: TUYA_OK = 0
  integer, parameter, public :: TUYA_ERR_INVAL = -1
  integer, parameter, public :: TUYA_ERR_NOMEM = -2
  integer, parameter, public :: TUYA_ERR_STATE = -3
  integer, parameter, public :: TUYA_ERR_RESOLVE = -4
  integer, parameter, public :: TUYA_ERR_CONNECT = -5
  integer, parameter, public :: TUYA_ERR_TIMEOUT = -6
  integer, parameter, public :: TUYA_ERR_IO = -7
  integer, parameter, public :: TUYA_ERR_PROTOCOL = -8
  integer, parameter, public :: TUYA_ERR_CRYPTO = -9
  integer, parameter, public :: TUYA_ERR_SESSION = -10
  integer, parameter, public :: TUYA_ERR_DEVICE = -11
  integer, parameter, public :: TUYA_ERR_NOSPACE = -12
  integer, parameter, public :: TUYA_ERR_AGAIN = -13
  integer, parameter, public :: TUYA_ERR_ABSENT = -14

  ! enum tuya_command
  integer, parameter, public :: TUYA_CMD_UDP = 0
  integer, parameter, public :: TUYA_CMD_AP_CONFIG = 1
  integer, parameter, public :: TUYA_CMD_ACTIVE = 2
  integer, parameter, public :: TUYA_CMD_BIND = 3
  integer, parameter, public :: TUYA_CMD_RENAME_GW = 4
  integer, parameter, public :: TUYA_CMD_RENAME_DEVICE = 5
  integer, parameter, public :: TUYA_CMD_UNBIND = 6
  integer, parameter, public :: TUYA_CMD_CONTROL = 7
  integer, parameter, public :: TUYA_CMD_STATUS = 8
  integer, parameter, public :: TUYA_CMD_HEART_BEAT = 9
  integer, parameter, public :: TUYA_CMD_DP_QUERY = 10
  integer, parameter, public :: TUYA_CMD_QUERY_WIFI = 11
  integer, parameter, public :: TUYA_CMD_TOKEN_BIND = 12
  integer, parameter, public :: TUYA_CMD_CONTROL_NEW = 13
  integer, parameter, public :: TUYA_CMD_ENABLE_WIFI = 14
  integer, parameter, public :: TUYA_CMD_DP_QUERY_NEW = 16
  integer, parameter, public :: TUYA_CMD_SCENE_EXECUTE = 17
  integer, parameter, public :: TUYA_CMD_UPDATEDPS = 18
  integer, parameter, public :: TUYA_CMD_UDP_NEW = 19
  integer, parameter, public :: TUYA_CMD_AP_CONFIG_NEW = 20
  integer, parameter, public :: TUYA_CMD_GET_LOCAL_TIME = 28
  integer, parameter, public :: TUYA_CMD_WEATHER_OPEN = 32
  integer, parameter, public :: TUYA_CMD_WEATHER_DATA = 33
  integer, parameter, public :: TUYA_CMD_STATE_UPLOAD_SYN = 34
  integer, parameter, public :: TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
  integer, parameter, public :: TUYA_CMD_HEART_BEAT_STOP = 37
  integer, parameter, public :: TUYA_CMD_STREAM_TRANS = 38
  integer, parameter, public :: TUYA_CMD_GET_WIFI_STATUS = 43
  integer, parameter, public :: TUYA_CMD_WIFI_CONNECT_TEST = 44
  integer, parameter, public :: TUYA_CMD_GET_MAC = 45
  integer, parameter, public :: TUYA_CMD_GET_IR_STATUS = 46
  integer, parameter, public :: TUYA_CMD_IR_TX_RX_TEST = 47
  integer, parameter, public :: TUYA_CMD_LAN_GW_ACTIVE = 240
  integer, parameter, public :: TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
  integer, parameter, public :: TUYA_CMD_LAN_DELETE_SUB_DEV = 242
  integer, parameter, public :: TUYA_CMD_LAN_REPORT_SUB_DEV = 243
  integer, parameter, public :: TUYA_CMD_LAN_SCENE = 244
  integer, parameter, public :: TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
  integer, parameter, public :: TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
  integer, parameter, public :: TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
  integer, parameter, public :: TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
  integer, parameter, public :: TUYA_CMD_LAN_REMOVE_GW = 249
  integer, parameter, public :: TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
  integer, parameter, public :: TUYA_CMD_LAN_GW_UPDATE = 251
  integer, parameter, public :: TUYA_CMD_LAN_SET_GW_CHANNEL = 252

  ! enum tuya_protocol
  integer, parameter, public :: TUYA_PROTO_V31 = 0
  integer, parameter, public :: TUYA_PROTO_V33 = 1
  integer, parameter, public :: TUYA_PROTO_V34 = 2
  integer, parameter, public :: TUYA_PROTO_V35 = 3

  ! enum tuya_session_state
  integer, parameter, public :: TUYA_SESSION_INVALID = 0
  integer, parameter, public :: TUYA_SESSION_STARTING = 1
  integer, parameter, public :: TUYA_SESSION_FINALIZING = 2
  integer, parameter, public :: TUYA_SESSION_ESTABLISHED = 3

  ! enum tuya_socket_state
  integer, parameter, public :: TUYA_SOCK_NO_SUCH_HOST = 0
  integer, parameter, public :: TUYA_SOCK_NO_SOCK_AVAIL = 1
  integer, parameter, public :: TUYA_SOCK_FAILED = 2
  integer, parameter, public :: TUYA_SOCK_DISCONNECTED = 3
  integer, parameter, public :: TUYA_SOCK_CONNECTING = 4
  integer, parameter, public :: TUYA_SOCK_CONNECTED = 5
  integer, parameter, public :: TUYA_SOCK_READY = 6
  integer, parameter, public :: TUYA_SOCK_RECEIVING = 7

  integer, parameter, public :: TUYA_DEFAULT_PORT = 6668

  integer, parameter, public :: TUYA_DEFAULT_RETRY_LIMIT = 5

  integer, parameter, public :: TUYA_DEFAULT_RETRY_DELAY_MS = 100

  integer, parameter, public :: TUYA_DEFAULT_TIMEOUT_MS = 1000

  ! enum tuya_value_type
  integer, parameter, public :: TUYA_VAL_NONE = 0
  integer, parameter, public :: TUYA_VAL_BOOL = 1
  integer, parameter, public :: TUYA_VAL_INT = 2
  integer, parameter, public :: TUYA_VAL_STR = 3
  integer, parameter, public :: TUYA_VAL_JSON = 4
  integer, parameter, public :: TUYA_VAL_NUMBER = 5

  integer, parameter, public :: TUYA_MAX_FRAME = 4096

  ! enum tuya_report_state
  integer, parameter, public :: TUYA_REPORT_UNASKED = 0
  integer, parameter, public :: TUYA_REPORT_DECLINED = 1
  integer, parameter, public :: TUYA_REPORT_ACCEPTED = 2
  integer, parameter, public :: TUYA_REPORT_SENT = 3

  !> told of each frame sent or received
  abstract interface
    subroutine tuya_trace_fn(ctx, tx, buf, len) bind(C)
      import
      type(c_ptr), value :: ctx
      integer(c_int), value :: tx
      type(c_ptr), value :: buf
      integer(c_int), value :: len
    end subroutine tuya_trace_fn
  end interface
  public :: tuya_trace_fn

  public :: tuya_version
  public :: tuya_abi_version
  public :: tuya_errstr
  public :: tuya_protocol_parse
  public :: tuya_protocol_name
  public :: tuya_new
  public :: tuya_open
  public :: tuya_free
  public :: tuya_set_protocol
  public :: tuya_overlay_apply
  public :: tuya_set_credentials
  public :: tuya_device_id
  public :: tuya_local_key
  public :: tuya_host
  public :: tuya_protocol
  public :: tuya_session
  public :: tuya_socket
  public :: tuya_errno
  public :: tuya_connect
  public :: tuya_connect_resume
  public :: tuya_disconnect
  public :: tuya_reconnect
  public :: tuya_fd
  public :: tuya_set_timeout
  public :: tuya_set_retry
  public :: tuya_timeout
  public :: tuya_retry_limit
  public :: tuya_retry_delay
  public :: tuya_set_nonblocking
  public :: tuya_set_poll_dps
  public :: tuya_set_device22
  public :: tuya_is_device22
  public :: tuya_refresh
  public :: tuya_ping
  public :: tuya_dp_count
  public :: tuya_dp_index
  public :: tuya_dp_id_at
  public :: tuya_dp_type_at
  public :: tuya_dp_int_at
  public :: tuya_dp_str_at
  public :: tuya_status_json
  public :: tuya_write_begin
  public :: tuya_write_bool
  public :: tuya_write_int
  public :: tuya_write_str
  public :: tuya_write_number
  public :: tuya_write_commit
  public :: tuya_write_abort
  public :: tuya_set_bool
  public :: tuya_set_int
  public :: tuya_set_str
  public :: tuya_set_number
  public :: tuya_frame_build
  public :: tuya_frame_decode
  public :: tuya_send
  public :: tuya_recv
  public :: tuya_recv_frame
  public :: tuya_readable
  public :: tuya_writable
  public :: tuya_set_trace
  public :: tuya_connect_tcp
  public :: tuya_session_begin
  public :: tuya_session_end
  public :: tuya_conf_load
  public :: tuya_conf_load_tinytuya
  public :: tuya_conf_error
  public :: tuya_conf_get
  public :: tuya_conf_set
  public :: tuya_conf_free
  public :: tuya_model_count
  public :: tuya_model_at
  public :: tuya_model_for_product
  public :: tuya_model_info
  public :: tuya_model_load
  public :: tuya_model_error
  public :: tuya_set_model
  public :: tuya_match_model
  public :: tuya_device_model
  public :: tuya_entity_count
  public :: tuya_entity_at
  public :: tuya_entity_info
  public :: tuya_prop_count
  public :: tuya_prop_at
  public :: tuya_prop_info
  public :: tuya_get
  public :: tuya_set
  public :: tuya_set_preview
  public :: tuya_entity_error
  public :: tuya_prop_has_value
  public :: tuya_prop_int
  public :: tuya_prop_float
  public :: tuya_prop_bool
  public :: tuya_prop_set_int
  public :: tuya_prop_set_float
  public :: tuya_prop_set_bool
  public :: tuya_obj_open
  public :: tuya_obj_free
  public :: tuya_obj_role_dp
  public :: tuya_obj_has_role
  public :: tuya_is
  public :: tuya_obj_get_num
  public :: tuya_obj_get_bool
  public :: tuya_switchable_on
  public :: tuya_switchable_off
  public :: tuya_switchable_toggle
  public :: tuya_switchable_is_on
  public :: tuya_dimmable_set_percent
  public :: tuya_dimmable_get_percent
  public :: tuya_mode_set
  public :: tuya_climate_set_temp
  public :: tuya_climate_get_temp
  public :: tuya_climate_set_mode
  public :: tuya_climate_set_preset
  public :: tuya_bulb_on
  public :: tuya_bulb_off
  public :: tuya_bulb_set_brightness
  public :: tuya_bulb_set_color_temp
  public :: tuya_outlet_on
  public :: tuya_outlet_off
  public :: tuya_outlet_power_w
  public :: tuya_outlet_energy_kwh
  public :: tuya_cover_open
  public :: tuya_cover_close
  public :: tuya_cover_stop
  public :: tuya_cover_set_position
  public :: tuya_cover_get_position
  public :: tuya_fan_on
  public :: tuya_fan_off
  public :: tuya_fan_set_speed
  public :: tuya_fan_set_preset
  public :: tuya_humidifier_on
  public :: tuya_humidifier_off
  public :: tuya_humidifier_set_target
  public :: tuya_humidifier_set_mode
  public :: tuya_vacuum_start
  public :: tuya_vacuum_stop
  public :: tuya_vacuum_return_to_base
  public :: tuya_lock_unlock
  public :: tuya_lock_is_locked
  public :: tuya_water_heater_on
  public :: tuya_water_heater_off
  public :: tuya_water_heater_set_temp
  public :: tuya_water_heater_get_temp
  public :: tuya_valve_open
  public :: tuya_valve_close
  public :: tuya_siren_on
  public :: tuya_siren_off
  public :: tuya_siren_set_volume
  public :: tuya_siren_set_tone
  public :: tuya_cloud_new
  public :: tuya_cloud_free
  public :: tuya_cloud_use_https
  public :: tuya_cloud_call
  public :: tuya_cloud_device_info
  public :: tuya_cloud_devices
  public :: tuya_cloud_device_at
  public :: tuya_cloud_thing_model
  public :: tuya_thing2dev
  public :: tuya_cloud_error
  public :: tuya_report_make
  public :: tuya_report_install
  public :: tuya_report_state
  public :: tuya_report_answer
  public :: tuya_report_send
  public :: tuya_report_set_url
  public :: tuya_report_url

  interface
    function c_strlen(s) bind(C, name="strlen") result(r)
      import
      type(c_ptr), value :: s
      integer(c_size_t) :: r
    end function c_strlen
    function c_tuya_version() &
        bind(C, name="tuya_version") result(r)
      import
      type(c_ptr) :: r
    end function c_tuya_version
    function c_tuya_abi_version() &
        bind(C, name="tuya_abi_version") result(r)
      import
      integer(c_int) :: r
    end function c_tuya_abi_version
    function c_tuya_errstr(err) &
        bind(C, name="tuya_errstr") result(r)
      import
      integer(c_int), value :: err
      type(c_ptr) :: r
    end function c_tuya_errstr
    function c_tuya_protocol_parse(s, out) &
        bind(C, name="tuya_protocol_parse") result(r)
      import
      type(c_ptr), value :: s
      integer(c_int), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_protocol_parse
    function c_tuya_protocol_name(p, out) &
        bind(C, name="tuya_protocol_name") result(r)
      import
      integer(c_int), value :: p
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_protocol_name
    function c_tuya_new(out, version) &
        bind(C, name="tuya_new") result(r)
      import
      type(c_ptr), intent(out) :: out
      type(c_ptr), value :: version
      integer(c_int) :: r
    end function c_tuya_new
    function c_tuya_open(out, device_id, host, local_key, version) &
        bind(C, name="tuya_open") result(r)
      import
      type(c_ptr), intent(out) :: out
      type(c_ptr), value :: device_id
      type(c_ptr), value :: host
      type(c_ptr), value :: local_key
      type(c_ptr), value :: version
      integer(c_int) :: r
    end function c_tuya_open
    subroutine c_tuya_free(dev) &
        bind(C, name="tuya_free")
      import
      type(c_ptr), value :: dev
    end subroutine c_tuya_free
    function c_tuya_set_protocol(dev, version) &
        bind(C, name="tuya_set_protocol") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: version
      integer(c_int) :: r
    end function c_tuya_set_protocol
    function c_tuya_overlay_apply(dev, product_id, config_stem) &
        bind(C, name="tuya_overlay_apply") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: product_id
      type(c_ptr), value :: config_stem
      integer(c_int) :: r
    end function c_tuya_overlay_apply
    function c_tuya_set_credentials(dev, device_id, local_key) &
        bind(C, name="tuya_set_credentials") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: device_id
      type(c_ptr), value :: local_key
      integer(c_int) :: r
    end function c_tuya_set_credentials
    function c_tuya_device_id(dev, out) &
        bind(C, name="tuya_device_id") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_device_id
    function c_tuya_local_key(dev, out) &
        bind(C, name="tuya_local_key") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_local_key
    function c_tuya_host(dev, out) &
        bind(C, name="tuya_host") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_host
    function c_tuya_protocol(dev) &
        bind(C, name="tuya_protocol") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_protocol
    function c_tuya_session(dev) &
        bind(C, name="tuya_session") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_session
    function c_tuya_socket(dev) &
        bind(C, name="tuya_socket") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_socket
    function c_tuya_errno(dev) &
        bind(C, name="tuya_errno") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_errno
    function c_tuya_connect(dev, host, port) &
        bind(C, name="tuya_connect") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: host
      integer(c_int), value :: port
      integer(c_int) :: r
    end function c_tuya_connect
    function c_tuya_connect_resume(dev) &
        bind(C, name="tuya_connect_resume") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_connect_resume
    subroutine c_tuya_disconnect(dev) &
        bind(C, name="tuya_disconnect")
      import
      type(c_ptr), value :: dev
    end subroutine c_tuya_disconnect
    function c_tuya_reconnect(dev) &
        bind(C, name="tuya_reconnect") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_reconnect
    function c_tuya_fd(dev) &
        bind(C, name="tuya_fd") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_intptr_t) :: r
    end function c_tuya_fd
    function c_tuya_set_timeout(dev, ms) &
        bind(C, name="tuya_set_timeout") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: ms
      integer(c_int) :: r
    end function c_tuya_set_timeout
    function c_tuya_set_retry(dev, limit, delay_ms) &
        bind(C, name="tuya_set_retry") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: limit
      integer(c_int), value :: delay_ms
      integer(c_int) :: r
    end function c_tuya_set_retry
    function c_tuya_timeout(dev) &
        bind(C, name="tuya_timeout") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_timeout
    function c_tuya_retry_limit(dev) &
        bind(C, name="tuya_retry_limit") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_retry_limit
    function c_tuya_retry_delay(dev) &
        bind(C, name="tuya_retry_delay") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_retry_delay
    function c_tuya_set_nonblocking(dev, enable) &
        bind(C, name="tuya_set_nonblocking") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: enable
      integer(c_int) :: r
    end function c_tuya_set_nonblocking
    function c_tuya_set_poll_dps(dev, dps, n) &
        bind(C, name="tuya_set_poll_dps") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), intent(in) :: dps(*)
      integer(c_int), value :: n
      integer(c_int) :: r
    end function c_tuya_set_poll_dps
    subroutine c_tuya_set_device22(dev, null_dps_json) &
        bind(C, name="tuya_set_device22")
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: null_dps_json
    end subroutine c_tuya_set_device22
    function c_tuya_is_device22(dev) &
        bind(C, name="tuya_is_device22") result(r)
      import
      type(c_ptr), value :: dev
      logical(c_bool) :: r
    end function c_tuya_is_device22
    function c_tuya_refresh(dev) &
        bind(C, name="tuya_refresh") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_refresh
    function c_tuya_ping(dev) &
        bind(C, name="tuya_ping") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_ping
    function c_tuya_dp_count(dev) &
        bind(C, name="tuya_dp_count") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_dp_count
    function c_tuya_dp_index(dev, dp) &
        bind(C, name="tuya_dp_index") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      integer(c_int) :: r
    end function c_tuya_dp_index
    function c_tuya_dp_id_at(dev, i) &
        bind(C, name="tuya_dp_id_at") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: i
      integer(c_int16_t) :: r
    end function c_tuya_dp_id_at
    function c_tuya_dp_type_at(dev, i) &
        bind(C, name="tuya_dp_type_at") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: i
      integer(c_int) :: r
    end function c_tuya_dp_type_at
    function c_tuya_dp_int_at(dev, i) &
        bind(C, name="tuya_dp_int_at") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: i
      integer(c_int32_t) :: r
    end function c_tuya_dp_int_at
    function c_tuya_dp_str_at(dev, i, out) &
        bind(C, name="tuya_dp_str_at") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: i
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_dp_str_at
    function c_tuya_status_json(dev, out) &
        bind(C, name="tuya_status_json") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_status_json
    function c_tuya_write_begin(dev) &
        bind(C, name="tuya_write_begin") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_write_begin
    function c_tuya_write_bool(dev, dp, value) &
        bind(C, name="tuya_write_bool") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      integer(c_int), value :: value
      integer(c_int) :: r
    end function c_tuya_write_bool
    function c_tuya_write_int(dev, dp, value) &
        bind(C, name="tuya_write_int") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      integer(c_int32_t), value :: value
      integer(c_int) :: r
    end function c_tuya_write_int
    function c_tuya_write_str(dev, dp, value) &
        bind(C, name="tuya_write_str") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      type(c_ptr), value :: value
      integer(c_int) :: r
    end function c_tuya_write_str
    function c_tuya_write_number(dev, dp, text) &
        bind(C, name="tuya_write_number") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      type(c_ptr), value :: text
      integer(c_int) :: r
    end function c_tuya_write_number
    function c_tuya_write_commit(dev) &
        bind(C, name="tuya_write_commit") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_write_commit
    subroutine c_tuya_write_abort(dev) &
        bind(C, name="tuya_write_abort")
      import
      type(c_ptr), value :: dev
    end subroutine c_tuya_write_abort
    function c_tuya_set_bool(dev, dp, value) &
        bind(C, name="tuya_set_bool") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      integer(c_int), value :: value
      integer(c_int) :: r
    end function c_tuya_set_bool
    function c_tuya_set_int(dev, dp, value) &
        bind(C, name="tuya_set_int") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      integer(c_int32_t), value :: value
      integer(c_int) :: r
    end function c_tuya_set_int
    function c_tuya_set_str(dev, dp, value) &
        bind(C, name="tuya_set_str") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      type(c_ptr), value :: value
      integer(c_int) :: r
    end function c_tuya_set_str
    function c_tuya_set_number(dev, dp, text) &
        bind(C, name="tuya_set_number") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int16_t), value :: dp
      type(c_ptr), value :: text
      integer(c_int) :: r
    end function c_tuya_set_number
    function c_tuya_frame_build(dev, cmd, payload, out, cap) &
        bind(C, name="tuya_frame_build") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: cmd
      type(c_ptr), value :: payload
      integer(c_int8_t), intent(inout) :: out(*)
      integer(c_int), value :: cap
      integer(c_int) :: r
    end function c_tuya_frame_build
    function c_tuya_frame_decode(dev, in, len) &
        bind(C, name="tuya_frame_decode") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int8_t), intent(in) :: in(*)
      integer(c_int), value :: len
      integer(c_int) :: r
    end function c_tuya_frame_decode
    function c_tuya_send(dev, buf, len) &
        bind(C, name="tuya_send") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int8_t), intent(in) :: buf(*)
      integer(c_int), value :: len
      integer(c_int) :: r
    end function c_tuya_send
    function c_tuya_recv(dev, buf, cap) &
        bind(C, name="tuya_recv") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int8_t), intent(inout) :: buf(*)
      integer(c_int), value :: cap
      integer(c_int) :: r
    end function c_tuya_recv
    function c_tuya_recv_frame(dev, buf, cap, minsize) &
        bind(C, name="tuya_recv_frame") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int8_t), intent(inout) :: buf(*)
      integer(c_int), value :: cap
      integer(c_int), value :: minsize
      integer(c_int) :: r
    end function c_tuya_recv_frame
    function c_tuya_readable(dev) &
        bind(C, name="tuya_readable") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_readable
    function c_tuya_writable(dev) &
        bind(C, name="tuya_writable") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_writable
    subroutine c_tuya_set_trace(dev, cb, ctx) &
        bind(C, name="tuya_set_trace")
      import
      type(c_ptr), value :: dev
      type(c_funptr), value :: cb
      type(c_ptr), value :: ctx
    end subroutine c_tuya_set_trace
    function c_tuya_connect_tcp(dev, host, port) &
        bind(C, name="tuya_connect_tcp") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: host
      integer(c_int), value :: port
      integer(c_int) :: r
    end function c_tuya_connect_tcp
    function c_tuya_session_begin(dev) &
        bind(C, name="tuya_session_begin") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_session_begin
    function c_tuya_session_end(dev, in, len) &
        bind(C, name="tuya_session_end") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int8_t), intent(in) :: in(*)
      integer(c_int), value :: len
      integer(c_int) :: r
    end function c_tuya_session_end
    function c_tuya_conf_load(path, out) &
        bind(C, name="tuya_conf_load") result(r)
      import
      type(c_ptr), value :: path
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_conf_load
    function c_tuya_conf_load_tinytuya(path, out) &
        bind(C, name="tuya_conf_load_tinytuya") result(r)
      import
      type(c_ptr), value :: path
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_conf_load_tinytuya
    function c_tuya_conf_error(conf, out) &
        bind(C, name="tuya_conf_error") result(r)
      import
      type(c_ptr), value :: conf
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_conf_error
    function c_tuya_conf_get(conf, table, key, out) &
        bind(C, name="tuya_conf_get") result(r)
      import
      type(c_ptr), value :: conf
      type(c_ptr), value :: table
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_conf_get
    function c_tuya_conf_set(path, table, key, value) &
        bind(C, name="tuya_conf_set") result(r)
      import
      type(c_ptr), value :: path
      type(c_ptr), value :: table
      type(c_ptr), value :: key
      type(c_ptr), value :: value
      integer(c_int) :: r
    end function c_tuya_conf_set
    subroutine c_tuya_conf_free(conf) &
        bind(C, name="tuya_conf_free")
      import
      type(c_ptr), value :: conf
    end subroutine c_tuya_conf_free
    function c_tuya_model_count() &
        bind(C, name="tuya_model_count") result(r)
      import
      integer(c_int) :: r
    end function c_tuya_model_count
    function c_tuya_model_at(i, out) &
        bind(C, name="tuya_model_at") result(r)
      import
      integer(c_int), value :: i
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_model_at
    function c_tuya_model_for_product(product_id, i, out) &
        bind(C, name="tuya_model_for_product") result(r)
      import
      type(c_ptr), value :: product_id
      integer(c_int), value :: i
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_model_for_product
    function c_tuya_model_info(stem, key, out) &
        bind(C, name="tuya_model_info") result(r)
      import
      type(c_ptr), value :: stem
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_model_info
    function c_tuya_model_load(path) &
        bind(C, name="tuya_model_load") result(r)
      import
      type(c_ptr), value :: path
      integer(c_int) :: r
    end function c_tuya_model_load
    function c_tuya_model_error(out) &
        bind(C, name="tuya_model_error") result(r)
      import
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_model_error
    function c_tuya_set_model(dev, stem_or_product) &
        bind(C, name="tuya_set_model") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: stem_or_product
      integer(c_int) :: r
    end function c_tuya_set_model
    function c_tuya_match_model(dev, product_id, out) &
        bind(C, name="tuya_match_model") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: product_id
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_match_model
    function c_tuya_device_model(dev, out) &
        bind(C, name="tuya_device_model") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_device_model
    function c_tuya_entity_count(dev) &
        bind(C, name="tuya_entity_count") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int) :: r
    end function c_tuya_entity_count
    function c_tuya_entity_at(dev, i, out) &
        bind(C, name="tuya_entity_at") result(r)
      import
      type(c_ptr), value :: dev
      integer(c_int), value :: i
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_entity_at
    function c_tuya_entity_info(dev, ent, key, out) &
        bind(C, name="tuya_entity_info") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_entity_info
    function c_tuya_prop_count(dev, ent) &
        bind(C, name="tuya_prop_count") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      integer(c_int) :: r
    end function c_tuya_prop_count
    function c_tuya_prop_at(dev, ent, i, out) &
        bind(C, name="tuya_prop_at") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      integer(c_int), value :: i
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_prop_at
    function c_tuya_prop_info(dev, ent, prop, key, out) &
        bind(C, name="tuya_prop_info") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_prop_info
    function c_tuya_get(dev, ent, prop, out) &
        bind(C, name="tuya_get") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_get
    function c_tuya_set(dev, ent, prop, value) &
        bind(C, name="tuya_set") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      type(c_ptr), value :: value
      integer(c_int) :: r
    end function c_tuya_set
    function c_tuya_set_preview(dev, ent, prop, value, out) &
        bind(C, name="tuya_set_preview") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      type(c_ptr), value :: value
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_set_preview
    function c_tuya_entity_error(dev, out) &
        bind(C, name="tuya_entity_error") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_entity_error
    function c_tuya_prop_has_value(dev, ent, prop) &
        bind(C, name="tuya_prop_has_value") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      integer(c_int) :: r
    end function c_tuya_prop_has_value
    function c_tuya_prop_int(dev, ent, prop) &
        bind(C, name="tuya_prop_int") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      integer(c_int32_t) :: r
    end function c_tuya_prop_int
    function c_tuya_prop_float(dev, ent, prop) &
        bind(C, name="tuya_prop_float") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      real(c_double) :: r
    end function c_tuya_prop_float
    function c_tuya_prop_bool(dev, ent, prop) &
        bind(C, name="tuya_prop_bool") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      integer(c_int) :: r
    end function c_tuya_prop_bool
    function c_tuya_prop_set_int(dev, ent, prop, value) &
        bind(C, name="tuya_prop_set_int") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      integer(c_int32_t), value :: value
      integer(c_int) :: r
    end function c_tuya_prop_set_int
    function c_tuya_prop_set_float(dev, ent, prop, value) &
        bind(C, name="tuya_prop_set_float") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      real(c_double), value :: value
      integer(c_int) :: r
    end function c_tuya_prop_set_float
    function c_tuya_prop_set_bool(dev, ent, prop, value) &
        bind(C, name="tuya_prop_set_bool") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), value :: ent
      type(c_ptr), value :: prop
      integer(c_int), value :: value
      integer(c_int) :: r
    end function c_tuya_prop_set_bool
    function c_tuya_obj_open(dev, out) &
        bind(C, name="tuya_obj_open") result(r)
      import
      type(c_ptr), value :: dev
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_obj_open
    subroutine c_tuya_obj_free(o) &
        bind(C, name="tuya_obj_free")
      import
      type(c_ptr), value :: o
    end subroutine c_tuya_obj_free
    function c_tuya_obj_role_dp(o, role) &
        bind(C, name="tuya_obj_role_dp") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: role
      integer(c_int) :: r
    end function c_tuya_obj_role_dp
    function c_tuya_obj_has_role(o, role) &
        bind(C, name="tuya_obj_has_role") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: role
      integer(c_int) :: r
    end function c_tuya_obj_has_role
    function c_tuya_is(o, stem) &
        bind(C, name="tuya_is") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: stem
      integer(c_int) :: r
    end function c_tuya_is
    function c_tuya_obj_get_num(o, role) &
        bind(C, name="tuya_obj_get_num") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: role
      real(c_double) :: r
    end function c_tuya_obj_get_num
    function c_tuya_obj_get_bool(o, role) &
        bind(C, name="tuya_obj_get_bool") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: role
      integer(c_int) :: r
    end function c_tuya_obj_get_bool
    function c_tuya_switchable_on(o) &
        bind(C, name="tuya_switchable_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_switchable_on
    function c_tuya_switchable_off(o) &
        bind(C, name="tuya_switchable_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_switchable_off
    function c_tuya_switchable_toggle(o) &
        bind(C, name="tuya_switchable_toggle") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_switchable_toggle
    function c_tuya_switchable_is_on(o) &
        bind(C, name="tuya_switchable_is_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_switchable_is_on
    function c_tuya_dimmable_set_percent(o, pct) &
        bind(C, name="tuya_dimmable_set_percent") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_dimmable_set_percent
    function c_tuya_dimmable_get_percent(o) &
        bind(C, name="tuya_dimmable_get_percent") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_dimmable_get_percent
    function c_tuya_mode_set(o, role, mode) &
        bind(C, name="tuya_mode_set") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: role
      type(c_ptr), value :: mode
      integer(c_int) :: r
    end function c_tuya_mode_set
    function c_tuya_climate_set_temp(o, celsius) &
        bind(C, name="tuya_climate_set_temp") result(r)
      import
      type(c_ptr), value :: o
      real(c_double), value :: celsius
      integer(c_int) :: r
    end function c_tuya_climate_set_temp
    function c_tuya_climate_get_temp(o) &
        bind(C, name="tuya_climate_get_temp") result(r)
      import
      type(c_ptr), value :: o
      real(c_double) :: r
    end function c_tuya_climate_get_temp
    function c_tuya_climate_set_mode(o, mode) &
        bind(C, name="tuya_climate_set_mode") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: mode
      integer(c_int) :: r
    end function c_tuya_climate_set_mode
    function c_tuya_climate_set_preset(o, preset) &
        bind(C, name="tuya_climate_set_preset") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: preset
      integer(c_int) :: r
    end function c_tuya_climate_set_preset
    function c_tuya_bulb_on(o) &
        bind(C, name="tuya_bulb_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_bulb_on
    function c_tuya_bulb_off(o) &
        bind(C, name="tuya_bulb_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_bulb_off
    function c_tuya_bulb_set_brightness(o, pct) &
        bind(C, name="tuya_bulb_set_brightness") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_bulb_set_brightness
    function c_tuya_bulb_set_color_temp(o, pct) &
        bind(C, name="tuya_bulb_set_color_temp") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_bulb_set_color_temp
    function c_tuya_outlet_on(o) &
        bind(C, name="tuya_outlet_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_outlet_on
    function c_tuya_outlet_off(o) &
        bind(C, name="tuya_outlet_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_outlet_off
    function c_tuya_outlet_power_w(o) &
        bind(C, name="tuya_outlet_power_w") result(r)
      import
      type(c_ptr), value :: o
      real(c_double) :: r
    end function c_tuya_outlet_power_w
    function c_tuya_outlet_energy_kwh(o) &
        bind(C, name="tuya_outlet_energy_kwh") result(r)
      import
      type(c_ptr), value :: o
      real(c_double) :: r
    end function c_tuya_outlet_energy_kwh
    function c_tuya_cover_open(o) &
        bind(C, name="tuya_cover_open") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_cover_open
    function c_tuya_cover_close(o) &
        bind(C, name="tuya_cover_close") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_cover_close
    function c_tuya_cover_stop(o) &
        bind(C, name="tuya_cover_stop") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_cover_stop
    function c_tuya_cover_set_position(o, pct) &
        bind(C, name="tuya_cover_set_position") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_cover_set_position
    function c_tuya_cover_get_position(o) &
        bind(C, name="tuya_cover_get_position") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_cover_get_position
    function c_tuya_fan_on(o) &
        bind(C, name="tuya_fan_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_fan_on
    function c_tuya_fan_off(o) &
        bind(C, name="tuya_fan_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_fan_off
    function c_tuya_fan_set_speed(o, pct) &
        bind(C, name="tuya_fan_set_speed") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_fan_set_speed
    function c_tuya_fan_set_preset(o, preset) &
        bind(C, name="tuya_fan_set_preset") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: preset
      integer(c_int) :: r
    end function c_tuya_fan_set_preset
    function c_tuya_humidifier_on(o) &
        bind(C, name="tuya_humidifier_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_humidifier_on
    function c_tuya_humidifier_off(o) &
        bind(C, name="tuya_humidifier_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_humidifier_off
    function c_tuya_humidifier_set_target(o, rh) &
        bind(C, name="tuya_humidifier_set_target") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: rh
      integer(c_int) :: r
    end function c_tuya_humidifier_set_target
    function c_tuya_humidifier_set_mode(o, mode) &
        bind(C, name="tuya_humidifier_set_mode") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: mode
      integer(c_int) :: r
    end function c_tuya_humidifier_set_mode
    function c_tuya_vacuum_start(o) &
        bind(C, name="tuya_vacuum_start") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_vacuum_start
    function c_tuya_vacuum_stop(o) &
        bind(C, name="tuya_vacuum_stop") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_vacuum_stop
    function c_tuya_vacuum_return_to_base(o) &
        bind(C, name="tuya_vacuum_return_to_base") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_vacuum_return_to_base
    function c_tuya_lock_unlock(o) &
        bind(C, name="tuya_lock_unlock") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_lock_unlock
    function c_tuya_lock_is_locked(o) &
        bind(C, name="tuya_lock_is_locked") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_lock_is_locked
    function c_tuya_water_heater_on(o) &
        bind(C, name="tuya_water_heater_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_water_heater_on
    function c_tuya_water_heater_off(o) &
        bind(C, name="tuya_water_heater_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_water_heater_off
    function c_tuya_water_heater_set_temp(o, celsius) &
        bind(C, name="tuya_water_heater_set_temp") result(r)
      import
      type(c_ptr), value :: o
      real(c_double), value :: celsius
      integer(c_int) :: r
    end function c_tuya_water_heater_set_temp
    function c_tuya_water_heater_get_temp(o) &
        bind(C, name="tuya_water_heater_get_temp") result(r)
      import
      type(c_ptr), value :: o
      real(c_double) :: r
    end function c_tuya_water_heater_get_temp
    function c_tuya_valve_open(o) &
        bind(C, name="tuya_valve_open") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_valve_open
    function c_tuya_valve_close(o) &
        bind(C, name="tuya_valve_close") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_valve_close
    function c_tuya_siren_on(o) &
        bind(C, name="tuya_siren_on") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_siren_on
    function c_tuya_siren_off(o) &
        bind(C, name="tuya_siren_off") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int) :: r
    end function c_tuya_siren_off
    function c_tuya_siren_set_volume(o, pct) &
        bind(C, name="tuya_siren_set_volume") result(r)
      import
      type(c_ptr), value :: o
      integer(c_int), value :: pct
      integer(c_int) :: r
    end function c_tuya_siren_set_volume
    function c_tuya_siren_set_tone(o, tone) &
        bind(C, name="tuya_siren_set_tone") result(r)
      import
      type(c_ptr), value :: o
      type(c_ptr), value :: tone
      integer(c_int) :: r
    end function c_tuya_siren_set_tone
    function c_tuya_cloud_new(region, key, secret, out) &
        bind(C, name="tuya_cloud_new") result(r)
      import
      type(c_ptr), value :: region
      type(c_ptr), value :: key
      type(c_ptr), value :: secret
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_new
    subroutine c_tuya_cloud_free(c) &
        bind(C, name="tuya_cloud_free")
      import
      type(c_ptr), value :: c
    end subroutine c_tuya_cloud_free
    function c_tuya_cloud_use_https(c) &
        bind(C, name="tuya_cloud_use_https") result(r)
      import
      type(c_ptr), value :: c
      integer(c_int) :: r
    end function c_tuya_cloud_use_https
    function c_tuya_cloud_call(c, method, path, body, out) &
        bind(C, name="tuya_cloud_call") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: method
      type(c_ptr), value :: path
      type(c_ptr), value :: body
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_call
    function c_tuya_cloud_device_info(c, device_id, key, out) &
        bind(C, name="tuya_cloud_device_info") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: device_id
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_device_info
    function c_tuya_cloud_devices(c, device_id) &
        bind(C, name="tuya_cloud_devices") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: device_id
      integer(c_int) :: r
    end function c_tuya_cloud_devices
    function c_tuya_cloud_device_at(c, i, key, out) &
        bind(C, name="tuya_cloud_device_at") result(r)
      import
      type(c_ptr), value :: c
      integer(c_int), value :: i
      type(c_ptr), value :: key
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_device_at
    function c_tuya_cloud_thing_model(c, device_id, out) &
        bind(C, name="tuya_cloud_thing_model") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: device_id
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_thing_model
    function c_tuya_thing2dev(c, model_json, product_id, product_name, out) &
        bind(C, name="tuya_thing2dev") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: model_json
      type(c_ptr), value :: product_id
      type(c_ptr), value :: product_name
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_thing2dev
    function c_tuya_cloud_error(c, out) &
        bind(C, name="tuya_cloud_error") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_cloud_error
    function c_tuya_report_make(c, device_id, out) &
        bind(C, name="tuya_report_make") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: device_id
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_report_make
    function c_tuya_report_install(c, out) &
        bind(C, name="tuya_report_install") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_report_install
    function c_tuya_report_state(c, product_id) &
        bind(C, name="tuya_report_state") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: product_id
      integer(c_int) :: r
    end function c_tuya_report_state
    function c_tuya_report_answer(c, yes) &
        bind(C, name="tuya_report_answer") result(r)
      import
      type(c_ptr), value :: c
      integer(c_int), value :: yes
      integer(c_int) :: r
    end function c_tuya_report_answer
    function c_tuya_report_send(c, product_id) &
        bind(C, name="tuya_report_send") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: product_id
      integer(c_int) :: r
    end function c_tuya_report_send
    function c_tuya_report_set_url(c, url) &
        bind(C, name="tuya_report_set_url") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), value :: url
      integer(c_int) :: r
    end function c_tuya_report_set_url
    function c_tuya_report_url(c, out) &
        bind(C, name="tuya_report_url") result(r)
      import
      type(c_ptr), value :: c
      type(c_ptr), intent(out) :: out
      integer(c_int) :: r
    end function c_tuya_report_url
  end interface

contains

  ! S as a C string in BUF
  subroutine to_c(s, buf)
    character(len=*), intent(in) :: s
    character(kind=c_char), allocatable, intent(out) :: buf(:)
    integer :: i
    allocate(buf(len(s) + 1))
    do i = 1, len(s)
      buf(i) = s(i:i)
    end do
    buf(len(s) + 1) = c_null_char
  end subroutine to_c

  ! BUF, made from S by to_c, for C: NULL when S is empty
  function cptr(s, buf) result(p)
    character(len=*), intent(in) :: s
    character(kind=c_char), intent(in), target :: buf(:)
    type(c_ptr) :: p
    p = c_null_ptr
    if (len(s) > 0) p = c_loc(buf)
  end function cptr

  ! the C string at P, copied; "" for NULL
  function fstr(p) result(s)
    type(c_ptr), intent(in) :: p
    character(len=:), allocatable :: s
    character(kind=c_char), pointer :: c(:)
    integer :: i, n
    if (.not. c_associated(p)) then
      s = ""
      return
    end if
    n = int(c_strlen(p))
    call c_f_pointer(p, c, [n])
    allocate(character(len=n) :: s)
    do i = 1, n
      s(i:i) = c(i)
    end do
  end function fstr

  ! a number from 0 to 65535 as a uint16_t
  elemental function u16(x) result(r)
    integer, intent(in) :: x
    integer(c_int16_t) :: r
    if (x > 32767) then
      r = int(x - 65536, c_int16_t)
    else
      r = int(x, c_int16_t)
    end if
  end function u16

  ! a uint16_t as a number from 0 to 65535
  elemental function from_u16(x) result(r)
    integer(c_int16_t), intent(in) :: x
    integer :: r
    r = int(x)
    if (r < 0) r = r + 65536
  end function from_u16

  ! ---- Version ----

  !> the library's version, "0.2.0"
  function tuya_version() result(res)
    character(len=:), allocatable :: res
    res = fstr(c_tuya_version())
  end function tuya_version

  !> the ABI generation, raised only when a symbol changes meaning or goes
  function tuya_abi_version() result(res)
    integer :: res
    res = int(c_tuya_abi_version())
  end function tuya_abi_version

  ! ---- Status codes ----

  !> the words for a status code
  function tuya_errstr(err) result(res)
    integer, intent(in) :: err
    character(len=:), allocatable :: res
    res = fstr(c_tuya_errstr(int(err, c_int)))
  end function tuya_errstr

  ! ---- Rules ----

  ! ---- Tuya command types ----

  ! ---- Protocol versions ----

  ! ---- Session state ----

  ! ---- Socket state ----

  ! ---- Opaque device handle ----

  ! ---- Constants ----

  ! ---- Protocol names ----

  !> a protocol version from its name, "3.1" to "3.5"
  function tuya_protocol_parse(s, out) result(res)
    character(len=*), intent(in) :: s
    integer, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_s(:)
    integer(c_int) :: o_out
    call to_c(s, s_s)
    res = int(c_tuya_protocol_parse(cptr(s, s_s), o_out))
    out = int(o_out)
  end function tuya_protocol_parse

  !> the name of a protocol version, "3.3", into *out
  function tuya_protocol_name(p, out) result(res)
    integer, intent(in) :: p
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_protocol_name(int(p, c_int), o_out))
    out = fstr(o_out)
  end function tuya_protocol_name

  ! ---- Handles ----

  !> a new handle, not connected, into *out
  function tuya_new(out, version) result(res)
    type(c_ptr), intent(out) :: out
    character(len=*), intent(in) :: version
    integer :: res
    character(kind=c_char), allocatable, target :: s_version(:)
    call to_c(version, s_version)
    res = int(c_tuya_new(out, cptr(version, s_version)))
  end function tuya_new

  !> a new handle into *out, its credentials set, connected and negotiated
  function tuya_open(out, device_id, host, local_key, version) result(res)
    type(c_ptr), intent(out) :: out
    character(len=*), intent(in) :: device_id
    character(len=*), intent(in) :: host
    character(len=*), intent(in) :: local_key
    character(len=*), intent(in) :: version
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    character(kind=c_char), allocatable, target :: s_host(:)
    character(kind=c_char), allocatable, target :: s_local_key(:)
    character(kind=c_char), allocatable, target :: s_version(:)
    call to_c(device_id, s_device_id)
    call to_c(host, s_host)
    call to_c(local_key, s_local_key)
    call to_c(version, s_version)
    res = int(c_tuya_open(out, cptr(device_id, s_device_id), cptr(host, s_host), &
          cptr(local_key, s_local_key), cptr(version, s_version)))
  end function tuya_open

  !> disconnect and free a handle
  subroutine tuya_free(dev)
    type(c_ptr), intent(in) :: dev
    call c_tuya_free(dev)
  end subroutine tuya_free

  !> change the protocol of a handle that is not connected
  function tuya_set_protocol(dev, version) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: version
    integer :: res
    character(kind=c_char), allocatable, target :: s_version(:)
    call to_c(version, s_version)
    res = int(c_tuya_set_protocol(dev, cptr(version, s_version)))
  end function tuya_set_protocol

  !> set a handle's protocol and device22 from what is known of the product
  function tuya_overlay_apply(dev, product_id, config_stem) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: product_id
    character(len=*), intent(in) :: config_stem
    integer :: res
    character(kind=c_char), allocatable, target :: s_product_id(:)
    character(kind=c_char), allocatable, target :: s_config_stem(:)
    call to_c(product_id, s_product_id)
    call to_c(config_stem, s_config_stem)
    res = int(c_tuya_overlay_apply(dev, cptr(product_id, s_product_id), &
          cptr(config_stem, s_config_stem)))
  end function tuya_overlay_apply

  !> set the device id and local key
  function tuya_set_credentials(dev, device_id, local_key) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: device_id
    character(len=*), intent(in) :: local_key
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    character(kind=c_char), allocatable, target :: s_local_key(:)
    call to_c(device_id, s_device_id)
    call to_c(local_key, s_local_key)
    res = int(c_tuya_set_credentials(dev, cptr(device_id, s_device_id), &
          cptr(local_key, s_local_key)))
  end function tuya_set_credentials

  !> the device id, into *out
  function tuya_device_id(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_device_id(dev, o_out))
    out = fstr(o_out)
  end function tuya_device_id

  !> the local key, into *out
  function tuya_local_key(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_local_key(dev, o_out))
    out = fstr(o_out)
  end function tuya_local_key

  !> the host it connects to, into *out
  function tuya_host(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_host(dev, o_out))
    out = fstr(o_out)
  end function tuya_host

  !> the protocol version
  function tuya_protocol(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_protocol(dev))
  end function tuya_protocol

  !> the state of the session
  function tuya_session(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_session(dev))
  end function tuya_session

  !> the state of the socket
  function tuya_socket(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_socket(dev))
  end function tuya_socket

  !> the status code of the handle's last failing call, TUYA_OK when it succeeded
  function tuya_errno(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_errno(dev))
  end function tuya_errno

  ! ---- Connection ----

  !> connect to a host and port and negotiate the session
  function tuya_connect(dev, host, port) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: host
    integer, intent(in) :: port
    integer :: res
    character(kind=c_char), allocatable, target :: s_host(:)
    call to_c(host, s_host)
    res = int(c_tuya_connect(dev, cptr(host, s_host), int(port, c_int)))
  end function tuya_connect

  !> carry on a non-blocking connect
  function tuya_connect_resume(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_connect_resume(dev))
  end function tuya_connect_resume

  !> close the connection
  subroutine tuya_disconnect(dev)
    type(c_ptr), intent(in) :: dev
    call c_tuya_disconnect(dev)
  end subroutine tuya_disconnect

  !> reconnect to the same host, with a status code
  function tuya_reconnect(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_reconnect(dev))
  end function tuya_reconnect

  !> the socket, for an event loop; -1 when not connected
  function tuya_fd(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_intptr_t) :: res
    res = c_tuya_fd(dev)
  end function tuya_fd

  ! ---- Timing and retry ----

  !> the deadline of a round trip, in milliseconds
  function tuya_set_timeout(dev, ms) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: ms
    integer :: res
    res = int(c_tuya_set_timeout(dev, int(ms, c_int)))
  end function tuya_set_timeout

  !> how often, and how far apart, a failed exchange is retried
  function tuya_set_retry(dev, limit, delay_ms) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: limit
    integer, intent(in) :: delay_ms
    integer :: res
    res = int(c_tuya_set_retry(dev, int(limit, c_int), int(delay_ms, c_int)))
  end function tuya_set_retry

  !> the deadline of a round trip, in milliseconds
  function tuya_timeout(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_timeout(dev))
  end function tuya_timeout

  !> how often a failed exchange is retried
  function tuya_retry_limit(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_retry_limit(dev))
  end function tuya_retry_limit

  !> the milliseconds between retries
  function tuya_retry_delay(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_retry_delay(dev))
  end function tuya_retry_delay

  !> non-blocking mode on (1) or off (0)
  function tuya_set_nonblocking(dev, enable) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: enable
    integer :: res
    res = int(c_tuya_set_nonblocking(dev, int(enable, c_int)))
  end function tuya_set_nonblocking

  ! ---- device22 ----

  !> the data points a device22 status query asks for
  function tuya_set_poll_dps(dev, dps) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dps(:)
    integer :: res
    integer(c_int16_t) :: a_dps(max(1, size(dps)))
    integer :: i_
    a_dps(1:size(dps)) = [(u16(dps(i_)), i_ = 1, size(dps))]
    res = int(c_tuya_set_poll_dps(dev, a_dps, int(size(dps), c_int)))
  end function tuya_set_poll_dps

  !> poll the data points named (device22 mode), or stop with NULL
  subroutine tuya_set_device22(dev, null_dps_json)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: null_dps_json
    character(kind=c_char), allocatable, target :: s_null_dps_json(:)
    call to_c(null_dps_json, s_null_dps_json)
    call c_tuya_set_device22(dev, cptr(null_dps_json, s_null_dps_json))
  end subroutine tuya_set_device22

  !> whether device22 mode is on
  function tuya_is_device22(dev) result(res)
    type(c_ptr), intent(in) :: dev
    logical :: res
    res = logical(c_tuya_is_device22(dev))
  end function tuya_is_device22

  ! ---- Data points ----

  !> ask the device for its data points and keep them on the handle
  function tuya_refresh(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_refresh(dev))
  end function tuya_refresh

  !> a heartbeat: whether the device answers
  function tuya_ping(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_ping(dev))
  end function tuya_ping

  !> how many data points the handle holds
  function tuya_dp_count(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_dp_count(dev))
  end function tuya_dp_count

  !> the position of data point dp, or -1
  function tuya_dp_index(dev, dp) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    integer :: res
    res = int(c_tuya_dp_index(dev, u16(dp)))
  end function tuya_dp_index

  !> the id of the data point at position i
  function tuya_dp_id_at(dev, i) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: i
    integer :: res
    res = from_u16(c_tuya_dp_id_at(dev, int(i, c_int)))
  end function tuya_dp_id_at

  !> the kind of the value at position i, enum tuya_value_type
  function tuya_dp_type_at(dev, i) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: i
    integer :: res
    res = int(c_tuya_dp_type_at(dev, int(i, c_int)))
  end function tuya_dp_type_at

  !> the value at position i, a bool or int
  function tuya_dp_int_at(dev, i) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: i
    integer :: res
    res = int(c_tuya_dp_int_at(dev, int(i, c_int)))
  end function tuya_dp_int_at

  !> the value at position i as text, into *out
  function tuya_dp_str_at(dev, i, out) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: i
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_dp_str_at(dev, int(i, c_int), o_out))
    out = fstr(o_out)
  end function tuya_dp_str_at

  !> the data points as the device sent them, JSON, into *out
  function tuya_status_json(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_status_json(dev, o_out))
    out = fstr(o_out)
  end function tuya_status_json

  ! ---- Writing data points ----

  !> open a batch of writes
  function tuya_write_begin(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_write_begin(dev))
  end function tuya_write_begin

  !> add a bool (0 or 1) to the batch
  function tuya_write_bool(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    integer, intent(in) :: value
    integer :: res
    res = int(c_tuya_write_bool(dev, u16(dp), int(value, c_int)))
  end function tuya_write_bool

  !> add an integer to the batch
  function tuya_write_int(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    integer, intent(in) :: value
    integer :: res
    res = int(c_tuya_write_int(dev, u16(dp), int(value, c_int32_t)))
  end function tuya_write_int

  !> add a string to the batch
  function tuya_write_str(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    character(len=*), intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_value(:)
    call to_c(value, s_value)
    res = int(c_tuya_write_str(dev, u16(dp), cptr(value, s_value)))
  end function tuya_write_str

  !> add a number, given as text, to the batch
  function tuya_write_number(dev, dp, text) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    character(len=*), intent(in) :: text
    integer :: res
    character(kind=c_char), allocatable, target :: s_text(:)
    call to_c(text, s_text)
    res = int(c_tuya_write_number(dev, u16(dp), cptr(text, s_text)))
  end function tuya_write_number

  !> send the batch in one frame and keep the answer
  function tuya_write_commit(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_write_commit(dev))
  end function tuya_write_commit

  !> drop the batch
  subroutine tuya_write_abort(dev)
    type(c_ptr), intent(in) :: dev
    call c_tuya_write_abort(dev)
  end subroutine tuya_write_abort

  !> write one bool (0 or 1)
  function tuya_set_bool(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    integer, intent(in) :: value
    integer :: res
    res = int(c_tuya_set_bool(dev, u16(dp), int(value, c_int)))
  end function tuya_set_bool

  !> write one integer
  function tuya_set_int(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    integer, intent(in) :: value
    integer :: res
    res = int(c_tuya_set_int(dev, u16(dp), int(value, c_int32_t)))
  end function tuya_set_int

  !> write one string
  function tuya_set_str(dev, dp, value) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    character(len=*), intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_value(:)
    call to_c(value, s_value)
    res = int(c_tuya_set_str(dev, u16(dp), cptr(value, s_value)))
  end function tuya_set_str

  !> write one number, given as text
  function tuya_set_number(dev, dp, text) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: dp
    character(len=*), intent(in) :: text
    integer :: res
    character(kind=c_char), allocatable, target :: s_text(:)
    call to_c(text, s_text)
    res = int(c_tuya_set_number(dev, u16(dp), cptr(text, s_text)))
  end function tuya_set_number

  ! ---- Raw frames ----

  !> an encrypted frame for a command, into the caller's buffer
  function tuya_frame_build(dev, cmd, payload, out) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: cmd
    character(len=*), intent(in) :: payload
    integer(c_int8_t), intent(inout) :: out(:)
    integer :: res
    character(kind=c_char), allocatable, target :: s_payload(:)
    call to_c(payload, s_payload)
    res = int(c_tuya_frame_build(dev, int(cmd, c_int), cptr(payload, s_payload), out, &
          int(size(out), c_int)))
  end function tuya_frame_build

  !> decrypt a received frame and keep its data points
  function tuya_frame_decode(dev, in) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_int8_t), intent(in) :: in(:)
    integer :: res
    res = int(c_tuya_frame_decode(dev, in, int(size(in), c_int)))
  end function tuya_frame_decode

  !> send bytes as they are
  function tuya_send(dev, buf) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_int8_t), intent(in) :: buf(:)
    integer :: res
    res = int(c_tuya_send(dev, buf, int(size(buf), c_int)))
  end function tuya_send

  !> receive what bytes there are
  function tuya_recv(dev, buf) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_int8_t), intent(inout) :: buf(:)
    integer :: res
    res = int(c_tuya_recv(dev, buf, int(size(buf), c_int)))
  end function tuya_recv

  !> receive one whole frame
  function tuya_recv_frame(dev, buf, minsize) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_int8_t), intent(inout) :: buf(:)
    integer, intent(in) :: minsize
    integer :: res
    res = int(c_tuya_recv_frame(dev, buf, int(size(buf), c_int), int(minsize, c_int)))
  end function tuya_recv_frame

  !> 1 when a receive would not wait
  function tuya_readable(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_readable(dev))
  end function tuya_readable

  !> 1 when a send would not wait
  function tuya_writable(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_writable(dev))
  end function tuya_writable

  !> a function told of every frame, for debugging
  subroutine tuya_set_trace(dev, cb, ctx)
    type(c_ptr), intent(in) :: dev
    type(c_funptr), intent(in) :: cb
    type(c_ptr), intent(in) :: ctx
    call c_tuya_set_trace(dev, cb, ctx)
  end subroutine tuya_set_trace

  ! ---- The handshake, step by step ----

  !> connect to a host and port without the handshake
  function tuya_connect_tcp(dev, host, port) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: host
    integer, intent(in) :: port
    integer :: res
    character(kind=c_char), allocatable, target :: s_host(:)
    call to_c(host, s_host)
    res = int(c_tuya_connect_tcp(dev, cptr(host, s_host), int(port, c_int)))
  end function tuya_connect_tcp

  !> send the handshake's opening frame
  function tuya_session_begin(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_session_begin(dev))
  end function tuya_session_begin

  !> check the device's answer and send the closing frame
  function tuya_session_end(dev, in) result(res)
    type(c_ptr), intent(in) :: dev
    integer(c_int8_t), intent(in) :: in(:)
    integer :: res
    res = int(c_tuya_session_end(dev, in, int(size(in), c_int)))
  end function tuya_session_end

  ! ---- Configuration files ----

  !> read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
  function tuya_conf_load(path, out) result(res)
    character(len=*), intent(in) :: path
    type(c_ptr), intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_path(:)
    call to_c(path, s_path)
    res = int(c_tuya_conf_load(cptr(path, s_path), out))
  end function tuya_conf_load

  !> read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
  function tuya_conf_load_tinytuya(path, out) result(res)
    character(len=*), intent(in) :: path
    type(c_ptr), intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_path(:)
    call to_c(path, s_path)
    res = int(c_tuya_conf_load_tinytuya(cptr(path, s_path), out))
  end function tuya_conf_load_tinytuya

  !> why the file was not read: the code, and the words into *out
  function tuya_conf_error(conf, out) result(res)
    type(c_ptr), intent(in) :: conf
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_conf_error(conf, o_out))
    out = fstr(o_out)
  end function tuya_conf_error

  !> the value of KEY in [TABLE], into *out
  function tuya_conf_get(conf, table, key, out) result(res)
    type(c_ptr), intent(in) :: conf
    character(len=*), intent(in) :: table
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_table(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(table, s_table)
    call to_c(key, s_key)
    res = int(c_tuya_conf_get(conf, cptr(table, s_table), cptr(key, s_key), o_out))
    out = fstr(o_out)
  end function tuya_conf_get

  !> write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
  function tuya_conf_set(path, table, key, value) result(res)
    character(len=*), intent(in) :: path
    character(len=*), intent(in) :: table
    character(len=*), intent(in) :: key
    character(len=*), intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_path(:)
    character(kind=c_char), allocatable, target :: s_table(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    character(kind=c_char), allocatable, target :: s_value(:)
    call to_c(path, s_path)
    call to_c(table, s_table)
    call to_c(key, s_key)
    call to_c(value, s_value)
    res = int(c_tuya_conf_set(cptr(path, s_path), cptr(table, s_table), cptr(key, s_key), &
          cptr(value, s_value)))
  end function tuya_conf_set

  !> free the handle
  subroutine tuya_conf_free(conf)
    type(c_ptr), intent(in) :: conf
    call c_tuya_conf_free(conf)
  end subroutine tuya_conf_free

  ! ---- Models and entities ----

  !> how many models there are
  function tuya_model_count() result(res)
    integer :: res
    res = int(c_tuya_model_count())
  end function tuya_model_count

  !> the stem of the Ith model (0 up, in the order of the stems), into *out
  function tuya_model_at(i, out) result(res)
    integer, intent(in) :: i
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_model_at(int(i, c_int), o_out))
    out = fstr(o_out)
  end function tuya_model_at

  !> the stem of the Ith model that lists the product id (run-time models first), into *out
  function tuya_model_for_product(product_id, i, out) result(res)
    character(len=*), intent(in) :: product_id
    integer, intent(in) :: i
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_product_id(:)
    type(c_ptr) :: o_out
    call to_c(product_id, s_product_id)
    res = int(c_tuya_model_for_product(cptr(product_id, s_product_id), int(i, c_int), &
          o_out))
    out = fstr(o_out)
  end function tuya_model_for_product

  !> a fact about the model of STEM, into *out
  function tuya_model_info(stem, key, out) result(res)
    character(len=*), intent(in) :: stem
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_stem(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(stem, s_stem)
    call to_c(key, s_key)
    res = int(c_tuya_model_info(cptr(stem, s_stem), cptr(key, s_key), o_out))
    out = fstr(o_out)
  end function tuya_model_info

  !> load the models of a .device file, or of every one in a directory, over those held: how many
  function tuya_model_load(path) result(res)
    character(len=*), intent(in) :: path
    integer :: res
    character(kind=c_char), allocatable, target :: s_path(:)
    call to_c(path, s_path)
    res = int(c_tuya_model_load(cptr(path, s_path)))
  end function tuya_model_load

  !> what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
  function tuya_model_error(out) result(res)
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_model_error(o_out))
    out = fstr(o_out)
  end function tuya_model_error

  !> set a device's model, by stem or product id
  function tuya_set_model(dev, stem_or_product) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: stem_or_product
    integer :: res
    character(kind=c_char), allocatable, target :: s_stem_or_product(:)
    call to_c(stem_or_product, s_stem_or_product)
    res = int(c_tuya_set_model(dev, cptr(stem_or_product, s_stem_or_product)))
  end function tuya_set_model

  !> the stem of the model a product id would get on this device, into *out
  function tuya_match_model(dev, product_id, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: product_id
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_product_id(:)
    type(c_ptr) :: o_out
    call to_c(product_id, s_product_id)
    res = int(c_tuya_match_model(dev, cptr(product_id, s_product_id), o_out))
    out = fstr(o_out)
  end function tuya_match_model

  !> the stem of a device's model, into *out
  function tuya_device_model(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_device_model(dev, o_out))
    out = fstr(o_out)
  end function tuya_device_model

  !> how many entities a device's model has
  function tuya_entity_count(dev) result(res)
    type(c_ptr), intent(in) :: dev
    integer :: res
    res = int(c_tuya_entity_count(dev))
  end function tuya_entity_count

  !> the key of the Ith entity, into *out
  function tuya_entity_at(dev, i, out) result(res)
    type(c_ptr), intent(in) :: dev
    integer, intent(in) :: i
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_entity_at(dev, int(i, c_int), o_out))
    out = fstr(o_out)
  end function tuya_entity_at

  !> a fact about an entity, into *out
  function tuya_entity_info(dev, ent, key, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(ent, s_ent)
    call to_c(key, s_key)
    res = int(c_tuya_entity_info(dev, cptr(ent, s_ent), cptr(key, s_key), o_out))
    out = fstr(o_out)
  end function tuya_entity_info

  !> how many properties an entity has
  function tuya_prop_count(dev, ent) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    call to_c(ent, s_ent)
    res = int(c_tuya_prop_count(dev, cptr(ent, s_ent)))
  end function tuya_prop_count

  !> the name of the Ith property of an entity, into *out
  function tuya_prop_at(dev, ent, i, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    integer, intent(in) :: i
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    type(c_ptr) :: o_out
    call to_c(ent, s_ent)
    res = int(c_tuya_prop_at(dev, cptr(ent, s_ent), int(i, c_int), o_out))
    out = fstr(o_out)
  end function tuya_prop_at

  !> a fact about a property, into *out
  function tuya_prop_info(dev, ent, prop, key, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    call to_c(key, s_key)
    res = int(c_tuya_prop_info(dev, cptr(ent, s_ent), cptr(prop, s_prop), &
          cptr(key, s_key), o_out))
    out = fstr(o_out)
  end function tuya_prop_info

  !> the value of a property, into *out
  function tuya_get(dev, ent, prop, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    type(c_ptr) :: o_out
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_get(dev, cptr(ent, s_ent), cptr(prop, s_prop), o_out))
    out = fstr(o_out)
  end function tuya_get

  !> set a property to a value, by the rules of the model
  function tuya_set(dev, ent, prop, value) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    character(len=*), intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    character(kind=c_char), allocatable, target :: s_value(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    call to_c(value, s_value)
    res = int(c_tuya_set(dev, cptr(ent, s_ent), cptr(prop, s_prop), cptr(value, s_value)))
  end function tuya_set

  !> the ID=JSON lines tuya_set would write, into *out; writes nothing
  function tuya_set_preview(dev, ent, prop, value, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    character(len=*), intent(in) :: value
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    character(kind=c_char), allocatable, target :: s_value(:)
    type(c_ptr) :: o_out
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    call to_c(value, s_value)
    res = int(c_tuya_set_preview(dev, cptr(ent, s_ent), cptr(prop, s_prop), &
          cptr(value, s_value), o_out))
    out = fstr(o_out)
  end function tuya_set_preview

  !> why the last entity call failed, into *out
  function tuya_entity_error(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_entity_error(dev, o_out))
    out = fstr(o_out)
  end function tuya_entity_error

  !> TUYA_OK when a property has a value now
  function tuya_prop_has_value(dev, ent, prop) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_has_value(dev, cptr(ent, s_ent), cptr(prop, s_prop)))
  end function tuya_prop_has_value

  !> a property's value as an int (0 when it has none)
  function tuya_prop_int(dev, ent, prop) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_int(dev, cptr(ent, s_ent), cptr(prop, s_prop)))
  end function tuya_prop_int

  !> a property's value as a double (0 when it has none)
  function tuya_prop_float(dev, ent, prop) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_float(dev, cptr(ent, s_ent), cptr(prop, s_prop)))
  end function tuya_prop_float

  !> a property's value as 0 or 1 (0 when it has none)
  function tuya_prop_bool(dev, ent, prop) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_bool(dev, cptr(ent, s_ent), cptr(prop, s_prop)))
  end function tuya_prop_bool

  !> set a property to an int, by the rules of the model
  function tuya_prop_set_int(dev, ent, prop, value) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer, intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_set_int(dev, cptr(ent, s_ent), cptr(prop, s_prop), &
          int(value, c_int32_t)))
  end function tuya_prop_set_int

  !> set a property to a double, by the rules of the model
  function tuya_prop_set_float(dev, ent, prop, value) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    real(c_double), intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_set_float(dev, cptr(ent, s_ent), cptr(prop, s_prop), value))
  end function tuya_prop_set_float

  !> set a property to 0 or 1, by the rules of the model
  function tuya_prop_set_bool(dev, ent, prop, value) result(res)
    type(c_ptr), intent(in) :: dev
    character(len=*), intent(in) :: ent
    character(len=*), intent(in) :: prop
    integer, intent(in) :: value
    integer :: res
    character(kind=c_char), allocatable, target :: s_ent(:)
    character(kind=c_char), allocatable, target :: s_prop(:)
    call to_c(ent, s_ent)
    call to_c(prop, s_prop)
    res = int(c_tuya_prop_set_bool(dev, cptr(ent, s_ent), cptr(prop, s_prop), &
          int(value, c_int)))
  end function tuya_prop_set_bool

  ! ---- Device classes ----

  !> an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
  function tuya_obj_open(dev, out) result(res)
    type(c_ptr), intent(in) :: dev
    type(c_ptr), intent(out) :: out
    integer :: res
    res = int(c_tuya_obj_open(dev, out))
  end function tuya_obj_open

  !> free the handle
  subroutine tuya_obj_free(o)
    type(c_ptr), intent(in) :: o
    call c_tuya_obj_free(o)
  end subroutine tuya_obj_free

  !> obj role dp (seatuya_class(3))
  function tuya_obj_role_dp(o, role) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: role
    integer :: res
    character(kind=c_char), allocatable, target :: s_role(:)
    call to_c(role, s_role)
    res = int(c_tuya_obj_role_dp(o, cptr(role, s_role)))
  end function tuya_obj_role_dp

  !> obj has role (seatuya_class(3))
  function tuya_obj_has_role(o, role) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: role
    integer :: res
    character(kind=c_char), allocatable, target :: s_role(:)
    call to_c(role, s_role)
    res = int(c_tuya_obj_has_role(o, cptr(role, s_role)))
  end function tuya_obj_has_role

  !> is (seatuya_class(3))
  function tuya_is(o, stem) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: stem
    integer :: res
    character(kind=c_char), allocatable, target :: s_stem(:)
    call to_c(stem, s_stem)
    res = int(c_tuya_is(o, cptr(stem, s_stem)))
  end function tuya_is

  !> obj get num (seatuya_class(3))
  function tuya_obj_get_num(o, role) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: role
    integer :: res
    character(kind=c_char), allocatable, target :: s_role(:)
    call to_c(role, s_role)
    res = int(c_tuya_obj_get_num(o, cptr(role, s_role)))
  end function tuya_obj_get_num

  !> obj get bool (seatuya_class(3))
  function tuya_obj_get_bool(o, role) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: role
    integer :: res
    character(kind=c_char), allocatable, target :: s_role(:)
    call to_c(role, s_role)
    res = int(c_tuya_obj_get_bool(o, cptr(role, s_role)))
  end function tuya_obj_get_bool

  !> switchable on (seatuya_class(3))
  function tuya_switchable_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_switchable_on(o))
  end function tuya_switchable_on

  !> switchable off (seatuya_class(3))
  function tuya_switchable_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_switchable_off(o))
  end function tuya_switchable_off

  !> switchable toggle (seatuya_class(3))
  function tuya_switchable_toggle(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_switchable_toggle(o))
  end function tuya_switchable_toggle

  !> switchable is on (seatuya_class(3))
  function tuya_switchable_is_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_switchable_is_on(o))
  end function tuya_switchable_is_on

  !> dimmable set percent (seatuya_class(3))
  function tuya_dimmable_set_percent(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_dimmable_set_percent(o, int(pct, c_int)))
  end function tuya_dimmable_set_percent

  !> dimmable get percent (seatuya_class(3))
  function tuya_dimmable_get_percent(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_dimmable_get_percent(o))
  end function tuya_dimmable_get_percent

  !> mode set (seatuya_class(3))
  function tuya_mode_set(o, role, mode) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: role
    character(len=*), intent(in) :: mode
    integer :: res
    character(kind=c_char), allocatable, target :: s_role(:)
    character(kind=c_char), allocatable, target :: s_mode(:)
    call to_c(role, s_role)
    call to_c(mode, s_mode)
    res = int(c_tuya_mode_set(o, cptr(role, s_role), cptr(mode, s_mode)))
  end function tuya_mode_set

  !> climate set temp (seatuya_class(3))
  function tuya_climate_set_temp(o, celsius) result(res)
    type(c_ptr), intent(in) :: o
    real(c_double), intent(in) :: celsius
    integer :: res
    res = int(c_tuya_climate_set_temp(o, celsius))
  end function tuya_climate_set_temp

  !> climate get temp (seatuya_class(3))
  function tuya_climate_get_temp(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_climate_get_temp(o))
  end function tuya_climate_get_temp

  !> climate set mode (seatuya_class(3))
  function tuya_climate_set_mode(o, mode) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: mode
    integer :: res
    character(kind=c_char), allocatable, target :: s_mode(:)
    call to_c(mode, s_mode)
    res = int(c_tuya_climate_set_mode(o, cptr(mode, s_mode)))
  end function tuya_climate_set_mode

  !> climate set preset (seatuya_class(3))
  function tuya_climate_set_preset(o, preset) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: preset
    integer :: res
    character(kind=c_char), allocatable, target :: s_preset(:)
    call to_c(preset, s_preset)
    res = int(c_tuya_climate_set_preset(o, cptr(preset, s_preset)))
  end function tuya_climate_set_preset

  !> bulb on (seatuya_class(3))
  function tuya_bulb_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_bulb_on(o))
  end function tuya_bulb_on

  !> bulb off (seatuya_class(3))
  function tuya_bulb_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_bulb_off(o))
  end function tuya_bulb_off

  !> bulb set brightness (seatuya_class(3))
  function tuya_bulb_set_brightness(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_bulb_set_brightness(o, int(pct, c_int)))
  end function tuya_bulb_set_brightness

  !> bulb set color temp (seatuya_class(3))
  function tuya_bulb_set_color_temp(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_bulb_set_color_temp(o, int(pct, c_int)))
  end function tuya_bulb_set_color_temp

  !> outlet on (seatuya_class(3))
  function tuya_outlet_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_outlet_on(o))
  end function tuya_outlet_on

  !> outlet off (seatuya_class(3))
  function tuya_outlet_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_outlet_off(o))
  end function tuya_outlet_off

  !> outlet power w (seatuya_class(3))
  function tuya_outlet_power_w(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_outlet_power_w(o))
  end function tuya_outlet_power_w

  !> outlet energy kwh (seatuya_class(3))
  function tuya_outlet_energy_kwh(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_outlet_energy_kwh(o))
  end function tuya_outlet_energy_kwh

  !> cover open (seatuya_class(3))
  function tuya_cover_open(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_cover_open(o))
  end function tuya_cover_open

  !> cover close (seatuya_class(3))
  function tuya_cover_close(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_cover_close(o))
  end function tuya_cover_close

  !> cover stop (seatuya_class(3))
  function tuya_cover_stop(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_cover_stop(o))
  end function tuya_cover_stop

  !> cover set position (seatuya_class(3))
  function tuya_cover_set_position(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_cover_set_position(o, int(pct, c_int)))
  end function tuya_cover_set_position

  !> cover get position (seatuya_class(3))
  function tuya_cover_get_position(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_cover_get_position(o))
  end function tuya_cover_get_position

  !> fan on (seatuya_class(3))
  function tuya_fan_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_fan_on(o))
  end function tuya_fan_on

  !> fan off (seatuya_class(3))
  function tuya_fan_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_fan_off(o))
  end function tuya_fan_off

  !> fan set speed (seatuya_class(3))
  function tuya_fan_set_speed(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_fan_set_speed(o, int(pct, c_int)))
  end function tuya_fan_set_speed

  !> fan set preset (seatuya_class(3))
  function tuya_fan_set_preset(o, preset) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: preset
    integer :: res
    character(kind=c_char), allocatable, target :: s_preset(:)
    call to_c(preset, s_preset)
    res = int(c_tuya_fan_set_preset(o, cptr(preset, s_preset)))
  end function tuya_fan_set_preset

  !> humidifier on (seatuya_class(3))
  function tuya_humidifier_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_humidifier_on(o))
  end function tuya_humidifier_on

  !> humidifier off (seatuya_class(3))
  function tuya_humidifier_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_humidifier_off(o))
  end function tuya_humidifier_off

  !> humidifier set target (seatuya_class(3))
  function tuya_humidifier_set_target(o, rh) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: rh
    integer :: res
    res = int(c_tuya_humidifier_set_target(o, int(rh, c_int)))
  end function tuya_humidifier_set_target

  !> humidifier set mode (seatuya_class(3))
  function tuya_humidifier_set_mode(o, mode) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: mode
    integer :: res
    character(kind=c_char), allocatable, target :: s_mode(:)
    call to_c(mode, s_mode)
    res = int(c_tuya_humidifier_set_mode(o, cptr(mode, s_mode)))
  end function tuya_humidifier_set_mode

  !> vacuum start (seatuya_class(3))
  function tuya_vacuum_start(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_vacuum_start(o))
  end function tuya_vacuum_start

  !> vacuum stop (seatuya_class(3))
  function tuya_vacuum_stop(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_vacuum_stop(o))
  end function tuya_vacuum_stop

  !> vacuum return to base (seatuya_class(3))
  function tuya_vacuum_return_to_base(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_vacuum_return_to_base(o))
  end function tuya_vacuum_return_to_base

  !> lock unlock (seatuya_class(3))
  function tuya_lock_unlock(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_lock_unlock(o))
  end function tuya_lock_unlock

  !> lock is locked (seatuya_class(3))
  function tuya_lock_is_locked(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_lock_is_locked(o))
  end function tuya_lock_is_locked

  !> water heater on (seatuya_class(3))
  function tuya_water_heater_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_water_heater_on(o))
  end function tuya_water_heater_on

  !> water heater off (seatuya_class(3))
  function tuya_water_heater_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_water_heater_off(o))
  end function tuya_water_heater_off

  !> water heater set temp (seatuya_class(3))
  function tuya_water_heater_set_temp(o, celsius) result(res)
    type(c_ptr), intent(in) :: o
    real(c_double), intent(in) :: celsius
    integer :: res
    res = int(c_tuya_water_heater_set_temp(o, celsius))
  end function tuya_water_heater_set_temp

  !> water heater get temp (seatuya_class(3))
  function tuya_water_heater_get_temp(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_water_heater_get_temp(o))
  end function tuya_water_heater_get_temp

  !> valve open (seatuya_class(3))
  function tuya_valve_open(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_valve_open(o))
  end function tuya_valve_open

  !> valve close (seatuya_class(3))
  function tuya_valve_close(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_valve_close(o))
  end function tuya_valve_close

  !> siren on (seatuya_class(3))
  function tuya_siren_on(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_siren_on(o))
  end function tuya_siren_on

  !> siren off (seatuya_class(3))
  function tuya_siren_off(o) result(res)
    type(c_ptr), intent(in) :: o
    integer :: res
    res = int(c_tuya_siren_off(o))
  end function tuya_siren_off

  !> siren set volume (seatuya_class(3))
  function tuya_siren_set_volume(o, pct) result(res)
    type(c_ptr), intent(in) :: o
    integer, intent(in) :: pct
    integer :: res
    res = int(c_tuya_siren_set_volume(o, int(pct, c_int)))
  end function tuya_siren_set_volume

  !> siren set tone (seatuya_class(3))
  function tuya_siren_set_tone(o, tone) result(res)
    type(c_ptr), intent(in) :: o
    character(len=*), intent(in) :: tone
    integer :: res
    character(kind=c_char), allocatable, target :: s_tone(:)
    call to_c(tone, s_tone)
    res = int(c_tuya_siren_set_tone(o, cptr(tone, s_tone)))
  end function tuya_siren_set_tone

  ! ---- The Tuya cloud ----

  !> a client of the Tuya cloud's OpenAPI, a handle into *out
  function tuya_cloud_new(region, key, secret, out) result(res)
    character(len=*), intent(in) :: region
    character(len=*), intent(in) :: key
    character(len=*), intent(in) :: secret
    type(c_ptr), intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_region(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    character(kind=c_char), allocatable, target :: s_secret(:)
    call to_c(region, s_region)
    call to_c(key, s_key)
    call to_c(secret, s_secret)
    res = int(c_tuya_cloud_new(cptr(region, s_region), cptr(key, s_key), &
          cptr(secret, s_secret), out))
  end function tuya_cloud_new

  !> free the handle
  subroutine tuya_cloud_free(c)
    type(c_ptr), intent(in) :: c
    call c_tuya_cloud_free(c)
  end subroutine tuya_cloud_free

  !> use the HTTPS transport of libseatuya_cloud
  function tuya_cloud_use_https(c) result(res)
    type(c_ptr), intent(in) :: c
    integer :: res
    res = int(c_tuya_cloud_use_https(c))
  end function tuya_cloud_use_https

  !> a signed call of the OpenAPI, the result as JSON into *out
  function tuya_cloud_call(c, method, path, body, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: method
    character(len=*), intent(in) :: path
    character(len=*), intent(in) :: body
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_method(:)
    character(kind=c_char), allocatable, target :: s_path(:)
    character(kind=c_char), allocatable, target :: s_body(:)
    type(c_ptr) :: o_out
    call to_c(method, s_method)
    call to_c(path, s_path)
    call to_c(body, s_body)
    res = int(c_tuya_cloud_call(c, cptr(method, s_method), cptr(path, s_path), &
          cptr(body, s_body), o_out))
    out = fstr(o_out)
  end function tuya_cloud_call

  !> a fact of a device (local_key, name, ...) into *out
  function tuya_cloud_device_info(c, device_id, key, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: device_id
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(device_id, s_device_id)
    call to_c(key, s_key)
    res = int(c_tuya_cloud_device_info(c, cptr(device_id, s_device_id), cptr(key, s_key), &
          o_out))
    out = fstr(o_out)
  end function tuya_cloud_device_info

  !> the devices of the account of a device: how many, or a negative code
  function tuya_cloud_devices(c, device_id) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: device_id
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    call to_c(device_id, s_device_id)
    res = int(c_tuya_cloud_devices(c, cptr(device_id, s_device_id)))
  end function tuya_cloud_devices

  !> a fact of the I-th device listed by tuya_cloud_devices into *out
  function tuya_cloud_device_at(c, i, key, out) result(res)
    type(c_ptr), intent(in) :: c
    integer, intent(in) :: i
    character(len=*), intent(in) :: key
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_key(:)
    type(c_ptr) :: o_out
    call to_c(key, s_key)
    res = int(c_tuya_cloud_device_at(c, int(i, c_int), cptr(key, s_key), o_out))
    out = fstr(o_out)
  end function tuya_cloud_device_at

  !> a device's thing model, as JSON text into *out
  function tuya_cloud_thing_model(c, device_id, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: device_id
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    type(c_ptr) :: o_out
    call to_c(device_id, s_device_id)
    res = int(c_tuya_cloud_thing_model(c, cptr(device_id, s_device_id), o_out))
    out = fstr(o_out)
  end function tuya_cloud_thing_model

  !> a thing model to the text of a .device file into *out
  function tuya_thing2dev(c, model_json, product_id, product_name, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: model_json
    character(len=*), intent(in) :: product_id
    character(len=*), intent(in) :: product_name
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_model_json(:)
    character(kind=c_char), allocatable, target :: s_product_id(:)
    character(kind=c_char), allocatable, target :: s_product_name(:)
    type(c_ptr) :: o_out
    call to_c(model_json, s_model_json)
    call to_c(product_id, s_product_id)
    call to_c(product_name, s_product_name)
    res = int(c_tuya_thing2dev(c, cptr(model_json, s_model_json), &
          cptr(product_id, s_product_id), cptr(product_name, s_product_name), o_out))
    out = fstr(o_out)
  end function tuya_thing2dev

  !> why the last call failed: the code, and the words into *out
  function tuya_cloud_error(c, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_cloud_error(c, o_out))
    out = fstr(o_out)
  end function tuya_cloud_error

  !> make the report of a device product, the text of its .device into *out
  function tuya_report_make(c, device_id, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: device_id
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    character(kind=c_char), allocatable, target :: s_device_id(:)
    type(c_ptr) :: o_out
    call to_c(device_id, s_device_id)
    res = int(c_tuya_report_make(c, cptr(device_id, s_device_id), o_out))
    out = fstr(o_out)
  end function tuya_report_make

  !> write the report made where tuya_model_load finds it, the path into *out
  function tuya_report_install(c, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_report_install(c, o_out))
    out = fstr(o_out)
  end function tuya_report_install

  !> the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
  function tuya_report_state(c, product_id) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: product_id
    integer :: res
    character(kind=c_char), allocatable, target :: s_product_id(:)
    call to_c(product_id, s_product_id)
    res = int(c_tuya_report_state(c, cptr(product_id, s_product_id)))
  end function tuya_report_state

  !> record the user's answer (1 yes, 0 no) for the report last made
  function tuya_report_answer(c, yes) result(res)
    type(c_ptr), intent(in) :: c
    integer, intent(in) :: yes
    integer :: res
    res = int(c_tuya_report_answer(c, int(yes, c_int)))
  end function tuya_report_answer

  !> send the kept report of a product after a yes
  function tuya_report_send(c, product_id) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: product_id
    integer :: res
    character(kind=c_char), allocatable, target :: s_product_id(:)
    call to_c(product_id, s_product_id)
    res = int(c_tuya_report_send(c, cptr(product_id, s_product_id)))
  end function tuya_report_send

  !> the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
  function tuya_report_set_url(c, url) result(res)
    type(c_ptr), intent(in) :: c
    character(len=*), intent(in) :: url
    integer :: res
    character(kind=c_char), allocatable, target :: s_url(:)
    call to_c(url, s_url)
    res = int(c_tuya_report_set_url(c, cptr(url, s_url)))
  end function tuya_report_set_url

  !> the address reports go to, into *out (empty when there is none)
  function tuya_report_url(c, out) result(res)
    type(c_ptr), intent(in) :: c
    character(len=:), allocatable, intent(out) :: out
    integer :: res
    type(c_ptr) :: o_out
    res = int(c_tuya_report_url(c, o_out))
    out = fstr(o_out)
  end function tuya_report_url

end module seatuya_ffi
