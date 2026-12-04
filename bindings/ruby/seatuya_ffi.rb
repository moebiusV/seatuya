# seatuya_ffi.rb -- the raw layer of seatuya's Ruby binding: SeatuyaFFI.
# Made by tools/genapi from api/seatuya.api (make api): do not edit.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
# Every call of libseatuya (seatuya(3)) through the ffi gem, under its C
# name; c_NAME is the bare C function.  The arguments are the C call's,
# except: an out argument is not passed but returned; bytes are passed as
# one String (their length goes with them); a buffer the call fills is
# given by its size (default 4096) and returned as a binary String; an
# array is passed as one Array.  A call with outputs returns [result,
# output, ...], or the output alone when it returns nothing.  A string
# the caller must free is copied and freed here.  The idiomatic layer is
# seatuya.rb.

require 'ffi'

module SeatuyaFFI
  extend FFI::Library

  ffi_lib ENV['SEATUYA_LIB'] || ['seatuya', 'libseatuya.so.0']

  CALLBACKS = {}   # kept alive while they are set

  # a string the caller frees: copied, then freed
  def self._take(p)
    return nil if p.null?

    s = p.read_string.force_encoding(Encoding::UTF_8)
    c_tuya_free_string(p)
    s
  end

  # enum tuya_err
  TUYA_OK = 0
  TUYA_ERR_INVAL = -1
  TUYA_ERR_NOMEM = -2
  TUYA_ERR_STATE = -3
  TUYA_ERR_RESOLVE = -4
  TUYA_ERR_CONNECT = -5
  TUYA_ERR_TIMEOUT = -6
  TUYA_ERR_IO = -7
  TUYA_ERR_PROTOCOL = -8
  TUYA_ERR_CRYPTO = -9
  TUYA_ERR_SESSION = -10
  TUYA_ERR_DEVICE = -11
  TUYA_ERR_NOSPACE = -12
  TUYA_ERR_AGAIN = -13
  Err = {
    OK: 0,
    ERR_INVAL: -1,
    ERR_NOMEM: -2,
    ERR_STATE: -3,
    ERR_RESOLVE: -4,
    ERR_CONNECT: -5,
    ERR_TIMEOUT: -6,
    ERR_IO: -7,
    ERR_PROTOCOL: -8,
    ERR_CRYPTO: -9,
    ERR_SESSION: -10,
    ERR_DEVICE: -11,
    ERR_NOSPACE: -12,
    ERR_AGAIN: -13,
  }.freeze

  # enum tuya_command
  TUYA_CMD_UDP = 0
  TUYA_CMD_AP_CONFIG = 1
  TUYA_CMD_ACTIVE = 2
  TUYA_CMD_BIND = 3
  TUYA_CMD_RENAME_GW = 4
  TUYA_CMD_RENAME_DEVICE = 5
  TUYA_CMD_UNBIND = 6
  TUYA_CMD_CONTROL = 7
  TUYA_CMD_STATUS = 8
  TUYA_CMD_HEART_BEAT = 9
  TUYA_CMD_DP_QUERY = 10
  TUYA_CMD_QUERY_WIFI = 11
  TUYA_CMD_TOKEN_BIND = 12
  TUYA_CMD_CONTROL_NEW = 13
  TUYA_CMD_ENABLE_WIFI = 14
  TUYA_CMD_DP_QUERY_NEW = 16
  TUYA_CMD_SCENE_EXECUTE = 17
  TUYA_CMD_UPDATEDPS = 18
  TUYA_CMD_UDP_NEW = 19
  TUYA_CMD_AP_CONFIG_NEW = 20
  TUYA_CMD_GET_LOCAL_TIME = 28
  TUYA_CMD_WEATHER_OPEN = 32
  TUYA_CMD_WEATHER_DATA = 33
  TUYA_CMD_STATE_UPLOAD_SYN = 34
  TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
  TUYA_CMD_HEART_BEAT_STOP = 37
  TUYA_CMD_STREAM_TRANS = 38
  TUYA_CMD_GET_WIFI_STATUS = 43
  TUYA_CMD_WIFI_CONNECT_TEST = 44
  TUYA_CMD_GET_MAC = 45
  TUYA_CMD_GET_IR_STATUS = 46
  TUYA_CMD_IR_TX_RX_TEST = 47
  TUYA_CMD_LAN_GW_ACTIVE = 240
  TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
  TUYA_CMD_LAN_DELETE_SUB_DEV = 242
  TUYA_CMD_LAN_REPORT_SUB_DEV = 243
  TUYA_CMD_LAN_SCENE = 244
  TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
  TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
  TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
  TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
  TUYA_CMD_LAN_REMOVE_GW = 249
  TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
  TUYA_CMD_LAN_GW_UPDATE = 251
  TUYA_CMD_LAN_SET_GW_CHANNEL = 252
  Command = {
    UDP: 0,
    AP_CONFIG: 1,
    ACTIVE: 2,
    BIND: 3,
    RENAME_GW: 4,
    RENAME_DEVICE: 5,
    UNBIND: 6,
    CONTROL: 7,
    STATUS: 8,
    HEART_BEAT: 9,
    DP_QUERY: 10,
    QUERY_WIFI: 11,
    TOKEN_BIND: 12,
    CONTROL_NEW: 13,
    ENABLE_WIFI: 14,
    DP_QUERY_NEW: 16,
    SCENE_EXECUTE: 17,
    UPDATEDPS: 18,
    UDP_NEW: 19,
    AP_CONFIG_NEW: 20,
    GET_LOCAL_TIME: 28,
    WEATHER_OPEN: 32,
    WEATHER_DATA: 33,
    STATE_UPLOAD_SYN: 34,
    STATE_UPLOAD_SYN_RECV: 35,
    HEART_BEAT_STOP: 37,
    STREAM_TRANS: 38,
    GET_WIFI_STATUS: 43,
    WIFI_CONNECT_TEST: 44,
    GET_MAC: 45,
    GET_IR_STATUS: 46,
    IR_TX_RX_TEST: 47,
    LAN_GW_ACTIVE: 240,
    LAN_SUB_DEV_REQUEST: 241,
    LAN_DELETE_SUB_DEV: 242,
    LAN_REPORT_SUB_DEV: 243,
    LAN_SCENE: 244,
    LAN_PUBLISH_CLOUD_CONFIG: 245,
    LAN_PUBLISH_APP_CONFIG: 246,
    LAN_EXPORT_APP_CONFIG: 247,
    LAN_PUBLISH_SCENE_PANEL: 248,
    LAN_REMOVE_GW: 249,
    LAN_CHECK_GW_UPDATE: 250,
    LAN_GW_UPDATE: 251,
    LAN_SET_GW_CHANNEL: 252,
  }.freeze

  # enum tuya_protocol
  TUYA_PROTO_V31 = 0
  TUYA_PROTO_V33 = 1
  TUYA_PROTO_V34 = 2
  TUYA_PROTO_V35 = 3
  Protocol = {
    V31: 0,
    V33: 1,
    V34: 2,
    V35: 3,
  }.freeze

  # enum tuya_session_state
  TUYA_SESSION_INVALID = 0
  TUYA_SESSION_STARTING = 1
  TUYA_SESSION_FINALIZING = 2
  TUYA_SESSION_ESTABLISHED = 3
  SessionState = {
    INVALID: 0,
    STARTING: 1,
    FINALIZING: 2,
    ESTABLISHED: 3,
  }.freeze

  # enum tuya_socket_state
  TUYA_SOCK_NO_SUCH_HOST = 0
  TUYA_SOCK_NO_SOCK_AVAIL = 1
  TUYA_SOCK_FAILED = 2
  TUYA_SOCK_DISCONNECTED = 3
  TUYA_SOCK_CONNECTING = 4
  TUYA_SOCK_CONNECTED = 5
  TUYA_SOCK_READY = 6
  TUYA_SOCK_RECEIVING = 7
  SocketState = {
    NO_SUCH_HOST: 0,
    NO_SOCK_AVAIL: 1,
    FAILED: 2,
    DISCONNECTED: 3,
    CONNECTING: 4,
    CONNECTED: 5,
    READY: 6,
    RECEIVING: 7,
  }.freeze

  TUYA_DEFAULT_PORT = 6668

  TUYA_RECOMMENDED_BUFSIZE = 1024

  TUYA_DEFAULT_RETRY_LIMIT = 5

  TUYA_DEFAULT_RETRY_DELAY_MS = 100

  TUYA_DEFAULT_TIMEOUT_MS = 1000

  # enum tuya_value_type
  TUYA_VAL_NONE = 0
  TUYA_VAL_BOOL = 1
  TUYA_VAL_INT = 2
  TUYA_VAL_STR = 3
  TUYA_VAL_JSON = 4
  TUYA_VAL_NUMBER = 5
  ValueType = {
    NONE: 0,
    BOOL: 1,
    INT: 2,
    STR: 3,
    JSON: 4,
    NUMBER: 5,
  }.freeze

  TUYA_MAX_FRAME = 4096

  # told of each frame sent or received
  callback :tuya_trace_fn, [:pointer, :int, :pointer, :int], :void

  # a Ruby callable as a tuya_trace_fn (nil: NULL); bytes come as a String
  def self._tuya_trace_fn(fn)
    return nil if fn.nil?

    proc do |ctx, tx, buf, len|
      fn.call(ctx, tx, buf.read_bytes(len))
    end
  end

  # ---- Version ----

  attach_function :c_tuya_version, :tuya_version, [], :string

  # the library's version, "0.2.0"
  def self.tuya_version()
    r = c_tuya_version()
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_abi_version, :tuya_abi_version, [], :int

  # the ABI generation, raised only when a symbol changes meaning or goes
  def self.tuya_abi_version()
    r = c_tuya_abi_version()
    r
  end

  # ---- Status codes ----

  attach_function :c_tuya_errstr, :tuya_errstr, [:int], :string

  # the words for a status code
  def self.tuya_errstr(err)
    r = c_tuya_errstr(err)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  # ---- Tuya command types ----

  # ---- Protocol versions ----

  # ---- Session state ----

  # ---- Socket state ----

  # ---- Opaque device handle ----

  # ---- Lifecycle ----

  attach_function :c_tuya_create, :tuya_create, [:string, :string, :string, :string], :pointer

  # a handle for a device, connected and its session negotiated
  # Deprecated: use tuya_open.
  def self.tuya_create(device_id, address, local_key, version)
    r = c_tuya_create(device_id, address, local_key, version)
    r = nil if r.null?
    r
  end

  attach_function :c_tuya_alloc, :tuya_alloc, [:string], :pointer

  # a handle for a device that speaks VERSION, not connected
  # Deprecated: use tuya_new.
  def self.tuya_alloc(version)
    r = c_tuya_alloc(version)
    r = nil if r.null?
    r
  end

  attach_function :c_tuya_destroy, :tuya_destroy, [:pointer], :void

  # disconnect and free the handle
  # Deprecated: use tuya_free.
  def self.tuya_destroy(dev)
    r = c_tuya_destroy(dev)
    nil
  end

  # ---- Credentials ----

  attach_function :c_tuya_set_credentials, :tuya_set_credentials, [:pointer, :string, :string], :int

  # set the device id and local key
  def self.tuya_set_credentials(dev, device_id, local_key)
    r = c_tuya_set_credentials(dev, device_id, local_key)
    r
  end

  attach_function :c_tuya_get_device_id, :tuya_get_device_id, [:pointer], :string

  # the device id set
  # Deprecated: use tuya_device_id.
  def self.tuya_get_device_id(dev)
    r = c_tuya_get_device_id(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_get_local_key, :tuya_get_local_key, [:pointer], :string

  # the local key set
  # Deprecated: use tuya_local_key.
  def self.tuya_get_local_key(dev)
    r = c_tuya_get_local_key(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_get_ip, :tuya_get_ip, [:pointer], :string

  # the address connected to
  # Deprecated: use tuya_host.
  def self.tuya_get_ip(dev)
    r = c_tuya_get_ip(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  # ---- Connection ----

  attach_function :c_tuya_connect, :tuya_connect, [:pointer, :string], :bool

  # connect to the device at HOSTNAME, port 6668
  # Deprecated: use tuya_connect_port.
  def self.tuya_connect(dev, hostname)
    r = c_tuya_connect(dev, hostname)
    r
  end

  attach_function :c_tuya_disconnect, :tuya_disconnect, [:pointer], :void

  # close the connection
  def self.tuya_disconnect(dev)
    r = c_tuya_disconnect(dev)
    nil
  end

  attach_function :c_tuya_is_connected, :tuya_is_connected, [:pointer], :bool

  # whether it is connected
  # Deprecated: use tuya_fd, -1 when not connected.
  def self.tuya_is_connected(dev)
    r = c_tuya_is_connected(dev)
    r
  end

  attach_function :c_tuya_reconnect, :tuya_reconnect, [:pointer], :bool

  # connect again, and negotiate the session again in 3.4 and 3.5
  # Deprecated: use tuya_reconnect_rc.
  def self.tuya_reconnect(dev)
    r = c_tuya_reconnect(dev)
    r
  end

  attach_function :c_tuya_set_retry_limit, :tuya_set_retry_limit, [:pointer, :int], :void

  # how many times a round trip retries
  # Deprecated: use tuya_set_retry.
  def self.tuya_set_retry_limit(dev, limit)
    r = c_tuya_set_retry_limit(dev, limit)
    nil
  end

  attach_function :c_tuya_set_retry_delay, :tuya_set_retry_delay, [:pointer, :int], :void

  # the milliseconds between retries
  # Deprecated: use tuya_set_retry.
  def self.tuya_set_retry_delay(dev, delay_ms)
    r = c_tuya_set_retry_delay(dev, delay_ms)
    nil
  end

  attach_function :c_tuya_get_retry_limit, :tuya_get_retry_limit, [:pointer], :int

  # how many times a round trip retries
  # Deprecated: use tuya_retry_limit.
  def self.tuya_get_retry_limit(dev)
    r = c_tuya_get_retry_limit(dev)
    r
  end

  attach_function :c_tuya_get_retry_delay, :tuya_get_retry_delay, [:pointer], :int

  # the milliseconds between retries
  # Deprecated: use tuya_retry_delay.
  def self.tuya_get_retry_delay(dev)
    r = c_tuya_get_retry_delay(dev)
    r
  end

  # ---- Session negotiation (required for protocol 3.4+) ----

  attach_function :c_tuya_negotiate_session, :tuya_negotiate_session, [:pointer, :string], :bool

  # negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
  # Deprecated: tuya_connect_port negotiates.
  def self.tuya_negotiate_session(dev, local_key)
    r = c_tuya_negotiate_session(dev, local_key)
    r
  end

  attach_function :c_tuya_negotiate_session_start, :tuya_negotiate_session_start, [:pointer, :string], :bool

  # send the first message of the negotiation
  # Deprecated: tuya_connect_port negotiates.
  def self.tuya_negotiate_session_start(dev, local_key)
    r = c_tuya_negotiate_session_start(dev, local_key)
    r
  end

  attach_function :c_tuya_negotiate_session_finalize, :tuya_negotiate_session_finalize, [:pointer, :pointer, :int, :string], :bool

  # finish the negotiation with the device's answer
  # Deprecated: tuya_connect_port negotiates.
  def self.tuya_negotiate_session_finalize(dev, buf, local_key)
    _buf_s = String(buf).b
    _buf = FFI::MemoryPointer.new(:uchar, [_buf_s.bytesize, 1].max)
    _buf.put_bytes(0, _buf_s)
    r = c_tuya_negotiate_session_finalize(dev, _buf, _buf_s.bytesize, local_key)
    r
  end

  # ---- State queries ----

  attach_function :c_tuya_get_protocol, :tuya_get_protocol, [:pointer], :int

  # the protocol version
  # Deprecated: use tuya_protocol.
  def self.tuya_get_protocol(dev)
    r = c_tuya_get_protocol(dev)
    r
  end

  attach_function :c_tuya_get_session_state, :tuya_get_session_state, [:pointer], :int

  # the state of the session
  # Deprecated: use tuya_session.
  def self.tuya_get_session_state(dev)
    r = c_tuya_get_session_state(dev)
    r
  end

  attach_function :c_tuya_get_socket_state, :tuya_get_socket_state, [:pointer], :int

  # the state of the connection
  # Deprecated: use tuya_socket.
  def self.tuya_get_socket_state(dev)
    r = c_tuya_get_socket_state(dev)
    r
  end

  attach_function :c_tuya_get_last_error, :tuya_get_last_error, [:pointer], :int

  # the last error of the connection, an errno value
  # Deprecated: use tuya_errno.
  def self.tuya_get_last_error(dev)
    r = c_tuya_get_last_error(dev)
    r
  end

  attach_function :c_tuya_errno, :tuya_errno, [:pointer], :int

  # the status code of the handle's last failing call, TUYA_OK when it succeeded
  def self.tuya_errno(dev)
    r = c_tuya_errno(dev)
    r
  end

  # ---- Async mode ----

  attach_function :c_tuya_set_async_mode, :tuya_set_async_mode, [:pointer, :bool], :void

  # make receives return at once when nothing is waiting
  # Deprecated: use tuya_set_nonblocking.
  def self.tuya_set_async_mode(dev, async)
    r = c_tuya_set_async_mode(dev, async)
    nil
  end

  attach_function :c_tuya_is_socket_readable, :tuya_is_socket_readable, [:pointer], :bool

  # whether something is waiting to be read
  # Deprecated: use tuya_readable.
  def self.tuya_is_socket_readable(dev)
    r = c_tuya_is_socket_readable(dev)
    r
  end

  attach_function :c_tuya_is_socket_writable, :tuya_is_socket_writable, [:pointer], :bool

  # whether the connection can be written
  # Deprecated: use tuya_writable.
  def self.tuya_is_socket_writable(dev)
    r = c_tuya_is_socket_writable(dev)
    r
  end

  attach_function :c_tuya_set_session_ready, :tuya_set_session_ready, [:pointer], :bool

  # mark the session ready (async use, 3.4 and 3.5)
  # Deprecated: tuya_connect_port makes the session ready.
  def self.tuya_set_session_ready(dev)
    r = c_tuya_set_session_ready(dev)
    r
  end

  # ---- Message building and decoding ----

  attach_function :c_tuya_build_message, :tuya_build_message, [:pointer, :pointer, :int, :string, :string], :int

  # a frame for CMD carrying PAYLOAD, into BUF
  # Deprecated: use tuya_frame_build.
  def self.tuya_build_message(dev, cmd, payload, key)
    _buf_size = 1024
    _buf = FFI::MemoryPointer.new(:uchar, _buf_size)
    r = c_tuya_build_message(dev, _buf, cmd, payload, key)
    [r, (r > 0 ? _buf.read_bytes(r) : "".b)]
  end

  attach_function :c_tuya_decode_message, :tuya_decode_message, [:pointer, :pointer, :int, :string], :pointer

  # the payload of the frames in BUF
  # Deprecated: use tuya_frame_decode.
  def self.tuya_decode_message(dev, buf, key)
    _buf_s = String(buf).b
    _buf = FFI::MemoryPointer.new(:uchar, [_buf_s.bytesize, 1].max)
    _buf.put_bytes(0, _buf_s)
    r = c_tuya_decode_message(dev, _buf, _buf_s.bytesize, key)
    r = _take(r)
    r
  end

  attach_function :c_tuya_generate_payload, :tuya_generate_payload, [:pointer, :int, :string, :string], :pointer

  # the JSON payload of CMD for a device
  # Deprecated: use tuya_frame_build with a NULL payload.
  def self.tuya_generate_payload(dev, cmd, device_id, datapoints)
    r = c_tuya_generate_payload(dev, cmd, device_id, datapoints)
    r = _take(r)
    r
  end

  # ---- Raw send/receive ----

  attach_function :c_tuya_send, :tuya_send, [:pointer, :pointer, :int], :int

  # send bytes as they are
  # Deprecated: use tuya_send_raw.
  def self.tuya_send(dev, buf)
    _buf_s = String(buf).b
    _buf = FFI::MemoryPointer.new(:uchar, [_buf_s.bytesize, 1].max)
    _buf.put_bytes(0, _buf_s)
    r = c_tuya_send(dev, _buf, _buf_s.bytesize)
    r
  end

  attach_function :c_tuya_receive, :tuya_receive, [:pointer, :pointer, :int, :int], :int

  # receive bytes as they come
  # Deprecated: use tuya_recv_frame.
  def self.tuya_receive(dev, maxsize, minsize)
    _buf_size = [Integer(maxsize), 1].max
    _buf = FFI::MemoryPointer.new(:uchar, _buf_size)
    r = c_tuya_receive(dev, _buf, _buf_size, minsize)
    [r, (r > 0 ? _buf.read_bytes(r) : "".b)]
  end

  # ---- High-level round-trip operations ----

  attach_function :c_tuya_set_device22, :tuya_set_device22, [:pointer, :string], :void

  # poll the data points named (device22 mode), or stop with NULL
  def self.tuya_set_device22(dev, null_dps_json)
    r = c_tuya_set_device22(dev, null_dps_json)
    nil
  end

  attach_function :c_tuya_is_device22, :tuya_is_device22, [:pointer], :bool

  # whether device22 mode is on
  def self.tuya_is_device22(dev)
    r = c_tuya_is_device22(dev)
    r
  end

  attach_function :c_tuya_set_value_bool, :tuya_set_value_bool, [:pointer, :int, :bool], :pointer

  # set data point DP to a boolean
  # Deprecated: use tuya_set_bool.
  def self.tuya_set_value_bool(dev, dp, value)
    r = c_tuya_set_value_bool(dev, dp, value)
    r = _take(r)
    r
  end

  attach_function :c_tuya_set_value_int, :tuya_set_value_int, [:pointer, :int, :int], :pointer

  # set data point DP to an integer
  # Deprecated: use tuya_set_int.
  def self.tuya_set_value_int(dev, dp, value)
    r = c_tuya_set_value_int(dev, dp, value)
    r = _take(r)
    r
  end

  attach_function :c_tuya_set_value_string, :tuya_set_value_string, [:pointer, :int, :string], :pointer

  # set data point DP to a string
  # Deprecated: use tuya_set_str.
  def self.tuya_set_value_string(dev, dp, value)
    r = c_tuya_set_value_string(dev, dp, value)
    r = _take(r)
    r
  end

  attach_function :c_tuya_set_value_float, :tuya_set_value_float, [:pointer, :int, :double], :pointer

  # set data point DP to a number
  # Deprecated: use tuya_set_double.
  def self.tuya_set_value_float(dev, dp, value)
    r = c_tuya_set_value_float(dev, dp, value)
    r = _take(r)
    r
  end

  attach_function :c_tuya_turn_on, :tuya_turn_on, [:pointer, :int], :pointer

  # set the switch data point to true
  # Deprecated: use tuya_set_bool.
  def self.tuya_turn_on(dev, switch_dp)
    r = c_tuya_turn_on(dev, switch_dp)
    r = _take(r)
    r
  end

  attach_function :c_tuya_turn_off, :tuya_turn_off, [:pointer, :int], :pointer

  # set the switch data point to false
  # Deprecated: use tuya_set_bool.
  def self.tuya_turn_off(dev, switch_dp)
    r = c_tuya_turn_off(dev, switch_dp)
    r = _take(r)
    r
  end

  attach_function :c_tuya_status, :tuya_status, [:pointer], :pointer

  # the device's data points
  # Deprecated: use tuya_refresh and the tuya_dp_* accessors.
  def self.tuya_status(dev)
    r = c_tuya_status(dev)
    r = _take(r)
    r
  end

  attach_function :c_tuya_heartbeat, :tuya_heartbeat, [:pointer], :pointer

  # send a heartbeat
  # Deprecated: use tuya_ping.
  def self.tuya_heartbeat(dev)
    r = c_tuya_heartbeat(dev)
    r = _take(r)
    r
  end

  # ---- Memory management ----

  attach_function :c_tuya_free_string, :tuya_free_string, [:pointer], :void

  # free a string the library returned to the caller
  # Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's.
  def self.tuya_free_string(str)
    r = c_tuya_free_string(str)
    nil
  end

  # ---- Configuration files ----

  attach_function :c_tuya_conf_load, :tuya_conf_load, [:string], :pointer

  # read seatuya.conf at PATH
  def self.tuya_conf_load(path)
    r = c_tuya_conf_load(path)
    r = nil if r.null?
    r
  end

  attach_function :c_tuya_conf_load_tinytuya, :tuya_conf_load_tinytuya, [:string], :pointer

  # read tinytuya.json at PATH
  def self.tuya_conf_load_tinytuya(path)
    r = c_tuya_conf_load_tinytuya(path)
    r = nil if r.null?
    r
  end

  attach_function :c_tuya_conf_error, :tuya_conf_error, [:pointer], :string

  # why the file was not read, or NULL
  def self.tuya_conf_error(conf)
    r = c_tuya_conf_error(conf)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_conf_get, :tuya_conf_get, [:pointer, :string, :string], :string

  # the value of KEY in [TABLE]
  def self.tuya_conf_get(conf, table, key)
    r = c_tuya_conf_get(conf, table, key)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_conf_free, :tuya_conf_free, [:pointer], :void

  # free the handle
  def self.tuya_conf_free(conf)
    r = c_tuya_conf_free(conf)
    nil
  end

  # ---- Constants ----

  # ---- The 0.2.0 interface: rules ----

  # ---- Protocol names ----

  attach_function :c_tuya_protocol_parse, :tuya_protocol_parse, [:string, :pointer], :int

  # a protocol version from its name, "3.1" to "3.5"
  def self.tuya_protocol_parse(s)
    _out = FFI::MemoryPointer.new(:int)
    r = c_tuya_protocol_parse(s, _out)
    [r, _out.read_int]
  end

  attach_function :c_tuya_protocol_name, :tuya_protocol_name, [:int], :string

  # the name of a protocol version, "3.3"
  def self.tuya_protocol_name(p)
    r = c_tuya_protocol_name(p)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  # ---- Handles ----

  attach_function :c_tuya_new, :tuya_new, [:pointer, :int], :int

  # a new handle, not connected, into *out
  def self.tuya_new(proto)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_new(_out, proto)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_open, :tuya_open, [:pointer, :string, :string, :string, :int], :int

  # a new handle into *out, its credentials set, connected and negotiated
  def self.tuya_open(device_id, host, local_key, proto)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_open(_out, device_id, host, local_key, proto)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_free, :tuya_free, [:pointer], :void

  # disconnect and free a handle
  def self.tuya_free(dev)
    r = c_tuya_free(dev)
    nil
  end

  attach_function :c_tuya_set_protocol, :tuya_set_protocol, [:pointer, :int], :int

  # change the protocol of a handle that is not connected
  def self.tuya_set_protocol(dev, proto)
    r = c_tuya_set_protocol(dev, proto)
    r
  end

  attach_function :c_tuya_device_id, :tuya_device_id, [:pointer], :string

  # the device id
  def self.tuya_device_id(dev)
    r = c_tuya_device_id(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_local_key, :tuya_local_key, [:pointer], :string

  # the local key
  def self.tuya_local_key(dev)
    r = c_tuya_local_key(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_host, :tuya_host, [:pointer], :string

  # the host it connects to
  def self.tuya_host(dev)
    r = c_tuya_host(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_protocol, :tuya_protocol, [:pointer], :int

  # the protocol version
  def self.tuya_protocol(dev)
    r = c_tuya_protocol(dev)
    r
  end

  attach_function :c_tuya_session, :tuya_session, [:pointer], :int

  # the state of the session
  def self.tuya_session(dev)
    r = c_tuya_session(dev)
    r
  end

  attach_function :c_tuya_socket, :tuya_socket, [:pointer], :int

  # the state of the socket
  def self.tuya_socket(dev)
    r = c_tuya_socket(dev)
    r
  end

  # ---- Connection ----

  attach_function :c_tuya_connect_port, :tuya_connect_port, [:pointer, :string, :int], :int

  # connect to a host and port and negotiate the session
  def self.tuya_connect_port(dev, host, port)
    r = c_tuya_connect_port(dev, host, port)
    r
  end

  attach_function :c_tuya_connect_resume, :tuya_connect_resume, [:pointer], :int

  # carry on a non-blocking connect
  def self.tuya_connect_resume(dev)
    r = c_tuya_connect_resume(dev)
    r
  end

  attach_function :c_tuya_reconnect_rc, :tuya_reconnect_rc, [:pointer], :int

  # reconnect to the same host, with a status code
  def self.tuya_reconnect_rc(dev)
    r = c_tuya_reconnect_rc(dev)
    r
  end

  attach_function :c_tuya_fd, :tuya_fd, [:pointer], :intptr_t

  # the socket, for an event loop; -1 when not connected
  def self.tuya_fd(dev)
    r = c_tuya_fd(dev)
    r
  end

  # ---- Timing and retry ----

  attach_function :c_tuya_set_timeout, :tuya_set_timeout, [:pointer, :int], :int

  # the deadline of a round trip, in milliseconds
  def self.tuya_set_timeout(dev, ms)
    r = c_tuya_set_timeout(dev, ms)
    r
  end

  attach_function :c_tuya_set_retry, :tuya_set_retry, [:pointer, :int, :int], :int

  # how often, and how far apart, a failed exchange is retried
  def self.tuya_set_retry(dev, limit, delay_ms)
    r = c_tuya_set_retry(dev, limit, delay_ms)
    r
  end

  attach_function :c_tuya_timeout, :tuya_timeout, [:pointer], :int

  # the deadline of a round trip, in milliseconds
  def self.tuya_timeout(dev)
    r = c_tuya_timeout(dev)
    r
  end

  attach_function :c_tuya_retry_limit, :tuya_retry_limit, [:pointer], :int

  # how often a failed exchange is retried
  def self.tuya_retry_limit(dev)
    r = c_tuya_retry_limit(dev)
    r
  end

  attach_function :c_tuya_retry_delay, :tuya_retry_delay, [:pointer], :int

  # the milliseconds between retries
  def self.tuya_retry_delay(dev)
    r = c_tuya_retry_delay(dev)
    r
  end

  attach_function :c_tuya_set_nonblocking, :tuya_set_nonblocking, [:pointer, :int], :int

  # non-blocking mode on (1) or off (0)
  def self.tuya_set_nonblocking(dev, enable)
    r = c_tuya_set_nonblocking(dev, enable)
    r
  end

  # ---- Poll set (device22) ----

  attach_function :c_tuya_set_poll_dps, :tuya_set_poll_dps, [:pointer, :pointer, :int], :int

  # the data points a device22 status query asks for
  def self.tuya_set_poll_dps(dev, dps)
    _dps_a = Array(dps)
    _dps = FFI::MemoryPointer.new(:uint16, [_dps_a.size, 1].max)
    _dps.write_array_of_uint16(_dps_a)
    r = c_tuya_set_poll_dps(dev, _dps, _dps_a.size)
    r
  end

  # ---- Data points ----

  attach_function :c_tuya_refresh, :tuya_refresh, [:pointer], :int

  # ask the device for its data points and keep them on the handle
  def self.tuya_refresh(dev)
    r = c_tuya_refresh(dev)
    r
  end

  attach_function :c_tuya_ping, :tuya_ping, [:pointer], :int

  # a heartbeat: whether the device answers
  def self.tuya_ping(dev)
    r = c_tuya_ping(dev)
    r
  end

  attach_function :c_tuya_dp_count, :tuya_dp_count, [:pointer], :int

  # how many data points the handle holds
  def self.tuya_dp_count(dev)
    r = c_tuya_dp_count(dev)
    r
  end

  attach_function :c_tuya_dp_index, :tuya_dp_index, [:pointer, :uint16], :int

  # the position of data point dp, or -1
  def self.tuya_dp_index(dev, dp)
    r = c_tuya_dp_index(dev, dp)
    r
  end

  attach_function :c_tuya_dp_id_at, :tuya_dp_id_at, [:pointer, :int], :uint16

  # the id of the data point at position i
  def self.tuya_dp_id_at(dev, i)
    r = c_tuya_dp_id_at(dev, i)
    r
  end

  attach_function :c_tuya_dp_type_at, :tuya_dp_type_at, [:pointer, :int], :int

  # the kind of the value at position i, enum tuya_value_type
  def self.tuya_dp_type_at(dev, i)
    r = c_tuya_dp_type_at(dev, i)
    r
  end

  attach_function :c_tuya_dp_int_at, :tuya_dp_int_at, [:pointer, :int], :int32

  # the value at position i, a bool or int
  def self.tuya_dp_int_at(dev, i)
    r = c_tuya_dp_int_at(dev, i)
    r
  end

  attach_function :c_tuya_dp_str_at, :tuya_dp_str_at, [:pointer, :int], :string

  # the value at position i as text
  def self.tuya_dp_str_at(dev, i)
    r = c_tuya_dp_str_at(dev, i)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  attach_function :c_tuya_status_json, :tuya_status_json, [:pointer], :string

  # the data points as the device sent them, JSON
  def self.tuya_status_json(dev)
    r = c_tuya_status_json(dev)
    r = r&.dup&.force_encoding(Encoding::UTF_8)
    r
  end

  # ---- Writing data points ----

  attach_function :c_tuya_write_begin, :tuya_write_begin, [:pointer], :int

  # open a batch of writes
  def self.tuya_write_begin(dev)
    r = c_tuya_write_begin(dev)
    r
  end

  attach_function :c_tuya_write_bool, :tuya_write_bool, [:pointer, :uint16, :int], :int

  # add a bool (0 or 1) to the batch
  def self.tuya_write_bool(dev, dp, value)
    r = c_tuya_write_bool(dev, dp, value)
    r
  end

  attach_function :c_tuya_write_int, :tuya_write_int, [:pointer, :uint16, :int32], :int

  # add an integer to the batch
  def self.tuya_write_int(dev, dp, value)
    r = c_tuya_write_int(dev, dp, value)
    r
  end

  attach_function :c_tuya_write_str, :tuya_write_str, [:pointer, :uint16, :string], :int

  # add a string to the batch
  def self.tuya_write_str(dev, dp, value)
    r = c_tuya_write_str(dev, dp, value)
    r
  end

  attach_function :c_tuya_write_double, :tuya_write_double, [:pointer, :uint16, :double], :int

  # add a number with a fraction to the batch
  def self.tuya_write_double(dev, dp, value)
    r = c_tuya_write_double(dev, dp, value)
    r
  end

  attach_function :c_tuya_write_commit, :tuya_write_commit, [:pointer], :int

  # send the batch in one frame and keep the answer
  def self.tuya_write_commit(dev)
    r = c_tuya_write_commit(dev)
    r
  end

  attach_function :c_tuya_write_abort, :tuya_write_abort, [:pointer], :void

  # drop the batch
  def self.tuya_write_abort(dev)
    r = c_tuya_write_abort(dev)
    nil
  end

  attach_function :c_tuya_set_bool, :tuya_set_bool, [:pointer, :uint16, :int], :int

  # write one bool (0 or 1)
  def self.tuya_set_bool(dev, dp, value)
    r = c_tuya_set_bool(dev, dp, value)
    r
  end

  attach_function :c_tuya_set_int, :tuya_set_int, [:pointer, :uint16, :int32], :int

  # write one integer
  def self.tuya_set_int(dev, dp, value)
    r = c_tuya_set_int(dev, dp, value)
    r
  end

  attach_function :c_tuya_set_str, :tuya_set_str, [:pointer, :uint16, :string], :int

  # write one string
  def self.tuya_set_str(dev, dp, value)
    r = c_tuya_set_str(dev, dp, value)
    r
  end

  attach_function :c_tuya_set_double, :tuya_set_double, [:pointer, :uint16, :double], :int

  # write one number with a fraction
  def self.tuya_set_double(dev, dp, value)
    r = c_tuya_set_double(dev, dp, value)
    r
  end

  # ---- Raw frames ----

  attach_function :c_tuya_frame_build, :tuya_frame_build, [:pointer, :int, :string, :pointer, :int], :int

  # an encrypted frame for a command, into the caller's buffer
  def self.tuya_frame_build(dev, cmd, payload, cap = 4096)
    _out_size = [Integer(cap), 1].max
    _out = FFI::MemoryPointer.new(:uchar, _out_size)
    r = c_tuya_frame_build(dev, cmd, payload, _out, _out_size)
    [r, (r > 0 ? _out.read_bytes(r) : "".b)]
  end

  attach_function :c_tuya_frame_decode, :tuya_frame_decode, [:pointer, :pointer, :int], :int

  # decrypt a received frame and keep its data points
  def self.tuya_frame_decode(dev, in_)
    _in_s = String(in_).b
    _in = FFI::MemoryPointer.new(:uchar, [_in_s.bytesize, 1].max)
    _in.put_bytes(0, _in_s)
    r = c_tuya_frame_decode(dev, _in, _in_s.bytesize)
    r
  end

  attach_function :c_tuya_send_raw, :tuya_send_raw, [:pointer, :pointer, :int], :int

  # send bytes as they are
  def self.tuya_send_raw(dev, buf)
    _buf_s = String(buf).b
    _buf = FFI::MemoryPointer.new(:uchar, [_buf_s.bytesize, 1].max)
    _buf.put_bytes(0, _buf_s)
    r = c_tuya_send_raw(dev, _buf, _buf_s.bytesize)
    r
  end

  attach_function :c_tuya_recv_raw, :tuya_recv_raw, [:pointer, :pointer, :int], :int

  # receive what bytes there are
  def self.tuya_recv_raw(dev, cap = 4096)
    _buf_size = [Integer(cap), 1].max
    _buf = FFI::MemoryPointer.new(:uchar, _buf_size)
    r = c_tuya_recv_raw(dev, _buf, _buf_size)
    [r, (r > 0 ? _buf.read_bytes(r) : "".b)]
  end

  attach_function :c_tuya_recv_frame, :tuya_recv_frame, [:pointer, :pointer, :int, :int], :int

  # receive one whole frame
  def self.tuya_recv_frame(dev, cap, minsize)
    _buf_size = [Integer(cap), 1].max
    _buf = FFI::MemoryPointer.new(:uchar, _buf_size)
    r = c_tuya_recv_frame(dev, _buf, _buf_size, minsize)
    [r, (r > 0 ? _buf.read_bytes(r) : "".b)]
  end

  attach_function :c_tuya_readable, :tuya_readable, [:pointer], :int

  # 1 when a receive would not wait
  def self.tuya_readable(dev)
    r = c_tuya_readable(dev)
    r
  end

  attach_function :c_tuya_writable, :tuya_writable, [:pointer], :int

  # 1 when a send would not wait
  def self.tuya_writable(dev)
    r = c_tuya_writable(dev)
    r
  end

  attach_function :c_tuya_set_trace, :tuya_set_trace, [:pointer, :tuya_trace_fn, :pointer], :void

  # a function told of every frame, for debugging
  def self.tuya_set_trace(dev, cb, ctx)
    _cb = _tuya_trace_fn(cb)
    r = c_tuya_set_trace(dev, _cb, ctx)
    CALLBACKS[[:tuya_set_trace, dev.address]] = _cb
    nil
  end

  # ---- The handshake, step by step ----

  attach_function :c_tuya_connect_tcp, :tuya_connect_tcp, [:pointer, :string, :int], :int

  # connect to a host and port without the handshake
  def self.tuya_connect_tcp(dev, host, port)
    r = c_tuya_connect_tcp(dev, host, port)
    r
  end

  attach_function :c_tuya_session_begin, :tuya_session_begin, [:pointer], :int

  # send the handshake's opening frame
  def self.tuya_session_begin(dev)
    r = c_tuya_session_begin(dev)
    r
  end

  attach_function :c_tuya_session_end, :tuya_session_end, [:pointer, :pointer, :int], :int

  # check the device's answer and send the closing frame
  def self.tuya_session_end(dev, in_)
    _in_s = String(in_).b
    _in = FFI::MemoryPointer.new(:uchar, [_in_s.bytesize, 1].max)
    _in.put_bytes(0, _in_s)
    r = c_tuya_session_end(dev, _in, _in_s.bytesize)
    r
  end
end
