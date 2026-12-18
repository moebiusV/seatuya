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

  ffi_lib ENV['SEATUYA_LIB'] || ['seatuya', 'libseatuya.so.2']

  CALLBACKS = {}   # kept alive while they are set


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
  TUYA_ERR_ABSENT = -14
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
    ERR_ABSENT: -14,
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

  # enum tuya_report_state
  TUYA_REPORT_UNASKED = 0
  TUYA_REPORT_DECLINED = 1
  TUYA_REPORT_ACCEPTED = 2
  TUYA_REPORT_SENT = 3
  ReportState = {
    UNASKED: 0,
    DECLINED: 1,
    ACCEPTED: 2,
    SENT: 3,
  }.freeze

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

  # ---- Rules ----

  # ---- Tuya command types ----

  # ---- Protocol versions ----

  # ---- Session state ----

  # ---- Socket state ----

  # ---- Opaque device handle ----

  # ---- Constants ----

  # ---- Protocol names ----

  attach_function :c_tuya_protocol_parse, :tuya_protocol_parse, [:string, :pointer], :int

  # a protocol version from its name, "3.1" to "3.5"
  def self.tuya_protocol_parse(s)
    _out = FFI::MemoryPointer.new(:int)
    r = c_tuya_protocol_parse(s, _out)
    [r, _out.read_int]
  end

  attach_function :c_tuya_protocol_name, :tuya_protocol_name, [:int, :pointer], :int

  # the name of a protocol version, "3.3", into *out
  def self.tuya_protocol_name(p)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_protocol_name(p, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  # ---- Handles ----

  attach_function :c_tuya_new, :tuya_new, [:pointer, :string], :int

  # a new handle, not connected, into *out
  def self.tuya_new(version)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_new(_out, version)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_open, :tuya_open, [:pointer, :string, :string, :string, :string], :int

  # a new handle into *out, its credentials set, connected and negotiated
  def self.tuya_open(device_id, host, local_key, version)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_open(_out, device_id, host, local_key, version)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_free, :tuya_free, [:pointer], :void

  # disconnect and free a handle
  def self.tuya_free(dev)
    r = c_tuya_free(dev)
    nil
  end

  attach_function :c_tuya_set_protocol, :tuya_set_protocol, [:pointer, :string], :int

  # change the protocol of a handle that is not connected
  def self.tuya_set_protocol(dev, version)
    r = c_tuya_set_protocol(dev, version)
    r
  end

  attach_function :c_tuya_overlay_apply, :tuya_overlay_apply, [:pointer, :string, :string], :int

  # set a handle's protocol and device22 from what is known of the product
  def self.tuya_overlay_apply(dev, product_id, config_stem)
    r = c_tuya_overlay_apply(dev, product_id, config_stem)
    r
  end

  attach_function :c_tuya_set_credentials, :tuya_set_credentials, [:pointer, :string, :string], :int

  # set the device id and local key
  def self.tuya_set_credentials(dev, device_id, local_key)
    r = c_tuya_set_credentials(dev, device_id, local_key)
    r
  end

  attach_function :c_tuya_device_id, :tuya_device_id, [:pointer, :pointer], :int

  # the device id, into *out
  def self.tuya_device_id(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_device_id(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_local_key, :tuya_local_key, [:pointer, :pointer], :int

  # the local key, into *out
  def self.tuya_local_key(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_local_key(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_host, :tuya_host, [:pointer, :pointer], :int

  # the host it connects to, into *out
  def self.tuya_host(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_host(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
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

  attach_function :c_tuya_errno, :tuya_errno, [:pointer], :int

  # the status code of the handle's last failing call, TUYA_OK when it succeeded
  def self.tuya_errno(dev)
    r = c_tuya_errno(dev)
    r
  end

  # ---- Connection ----

  attach_function :c_tuya_connect, :tuya_connect, [:pointer, :string, :int], :int

  # connect to a host and port and negotiate the session
  def self.tuya_connect(dev, host, port)
    r = c_tuya_connect(dev, host, port)
    r
  end

  attach_function :c_tuya_connect_resume, :tuya_connect_resume, [:pointer], :int

  # carry on a non-blocking connect
  def self.tuya_connect_resume(dev)
    r = c_tuya_connect_resume(dev)
    r
  end

  attach_function :c_tuya_disconnect, :tuya_disconnect, [:pointer], :void

  # close the connection
  def self.tuya_disconnect(dev)
    r = c_tuya_disconnect(dev)
    nil
  end

  attach_function :c_tuya_reconnect, :tuya_reconnect, [:pointer], :int

  # reconnect to the same host, with a status code
  def self.tuya_reconnect(dev)
    r = c_tuya_reconnect(dev)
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

  # ---- device22 ----

  attach_function :c_tuya_set_poll_dps, :tuya_set_poll_dps, [:pointer, :pointer, :int], :int

  # the data points a device22 status query asks for
  def self.tuya_set_poll_dps(dev, dps)
    _dps_a = Array(dps)
    _dps = FFI::MemoryPointer.new(:uint16, [_dps_a.size, 1].max)
    _dps.write_array_of_uint16(_dps_a)
    r = c_tuya_set_poll_dps(dev, _dps, _dps_a.size)
    r
  end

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

  attach_function :c_tuya_dp_str_at, :tuya_dp_str_at, [:pointer, :int, :pointer], :int

  # the value at position i as text, into *out
  def self.tuya_dp_str_at(dev, i)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_dp_str_at(dev, i, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_status_json, :tuya_status_json, [:pointer, :pointer], :int

  # the data points as the device sent them, JSON, into *out
  def self.tuya_status_json(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_status_json(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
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

  attach_function :c_tuya_write_number, :tuya_write_number, [:pointer, :uint16, :string], :int

  # add a number, given as text, to the batch
  def self.tuya_write_number(dev, dp, text)
    r = c_tuya_write_number(dev, dp, text)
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

  attach_function :c_tuya_set_number, :tuya_set_number, [:pointer, :uint16, :string], :int

  # write one number, given as text
  def self.tuya_set_number(dev, dp, text)
    r = c_tuya_set_number(dev, dp, text)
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

  attach_function :c_tuya_send, :tuya_send, [:pointer, :pointer, :int], :int

  # send bytes as they are
  def self.tuya_send(dev, buf)
    _buf_s = String(buf).b
    _buf = FFI::MemoryPointer.new(:uchar, [_buf_s.bytesize, 1].max)
    _buf.put_bytes(0, _buf_s)
    r = c_tuya_send(dev, _buf, _buf_s.bytesize)
    r
  end

  attach_function :c_tuya_recv, :tuya_recv, [:pointer, :pointer, :int], :int

  # receive what bytes there are
  def self.tuya_recv(dev, cap = 4096)
    _buf_size = [Integer(cap), 1].max
    _buf = FFI::MemoryPointer.new(:uchar, _buf_size)
    r = c_tuya_recv(dev, _buf, _buf_size)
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

  # ---- Configuration files ----

  attach_function :c_tuya_conf_load, :tuya_conf_load, [:string, :pointer], :int

  # read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
  def self.tuya_conf_load(path)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_conf_load(path, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_conf_load_tinytuya, :tuya_conf_load_tinytuya, [:string, :pointer], :int

  # read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
  def self.tuya_conf_load_tinytuya(path)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_conf_load_tinytuya(path, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_conf_error, :tuya_conf_error, [:pointer, :pointer], :int

  # why the file was not read: the code, and the words into *out
  def self.tuya_conf_error(conf)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_conf_error(conf, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_conf_get, :tuya_conf_get, [:pointer, :string, :string, :pointer], :int

  # the value of KEY in [TABLE], into *out
  def self.tuya_conf_get(conf, table, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_conf_get(conf, table, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_conf_set, :tuya_conf_set, [:string, :string, :string, :string], :int

  # write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
  def self.tuya_conf_set(path, table, key, value)
    r = c_tuya_conf_set(path, table, key, value)
    r
  end

  attach_function :c_tuya_conf_free, :tuya_conf_free, [:pointer], :void

  # free the handle
  def self.tuya_conf_free(conf)
    r = c_tuya_conf_free(conf)
    nil
  end

  # ---- Models and entities ----

  attach_function :c_tuya_model_count, :tuya_model_count, [], :int

  # how many models there are
  def self.tuya_model_count()
    r = c_tuya_model_count()
    r
  end

  attach_function :c_tuya_model_at, :tuya_model_at, [:int, :pointer], :int

  # the stem of the Ith model (0 up, in the order of the stems), into *out
  def self.tuya_model_at(i)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_model_at(i, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_model_for_product, :tuya_model_for_product, [:string, :int, :pointer], :int

  # the stem of the Ith model that lists the product id (run-time models first), into *out
  def self.tuya_model_for_product(product_id, i)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_model_for_product(product_id, i, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_model_info, :tuya_model_info, [:string, :string, :pointer], :int

  # a fact about the model of STEM, into *out
  def self.tuya_model_info(stem, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_model_info(stem, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_model_load, :tuya_model_load, [:string], :int

  # load the models of a .device file, or of every one in a directory, over those held: how many
  def self.tuya_model_load(path)
    r = c_tuya_model_load(path)
    r
  end

  attach_function :c_tuya_model_error, :tuya_model_error, [:pointer], :int

  # what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
  def self.tuya_model_error()
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_model_error(_out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_set_model, :tuya_set_model, [:pointer, :string], :int

  # set a device's model, by stem or product id
  def self.tuya_set_model(dev, stem_or_product)
    r = c_tuya_set_model(dev, stem_or_product)
    r
  end

  attach_function :c_tuya_match_model, :tuya_match_model, [:pointer, :string, :pointer], :int

  # the stem of the model a product id would get on this device, into *out
  def self.tuya_match_model(dev, product_id)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_match_model(dev, product_id, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_device_model, :tuya_device_model, [:pointer, :pointer], :int

  # the stem of a device's model, into *out
  def self.tuya_device_model(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_device_model(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_entity_count, :tuya_entity_count, [:pointer], :int

  # how many entities a device's model has
  def self.tuya_entity_count(dev)
    r = c_tuya_entity_count(dev)
    r
  end

  attach_function :c_tuya_entity_at, :tuya_entity_at, [:pointer, :int, :pointer], :int

  # the key of the Ith entity, into *out
  def self.tuya_entity_at(dev, i)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_entity_at(dev, i, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_entity_info, :tuya_entity_info, [:pointer, :string, :string, :pointer], :int

  # a fact about an entity, into *out
  def self.tuya_entity_info(dev, ent, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_entity_info(dev, ent, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_prop_count, :tuya_prop_count, [:pointer, :string], :int

  # how many properties an entity has
  def self.tuya_prop_count(dev, ent)
    r = c_tuya_prop_count(dev, ent)
    r
  end

  attach_function :c_tuya_prop_at, :tuya_prop_at, [:pointer, :string, :int, :pointer], :int

  # the name of the Ith property of an entity, into *out
  def self.tuya_prop_at(dev, ent, i)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_prop_at(dev, ent, i, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_prop_info, :tuya_prop_info, [:pointer, :string, :string, :string, :pointer], :int

  # a fact about a property, into *out
  def self.tuya_prop_info(dev, ent, prop, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_prop_info(dev, ent, prop, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_get, :tuya_get, [:pointer, :string, :string, :pointer], :int

  # the value of a property, into *out
  def self.tuya_get(dev, ent, prop)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_get(dev, ent, prop, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_set, :tuya_set, [:pointer, :string, :string, :string], :int

  # set a property to a value, by the rules of the model
  def self.tuya_set(dev, ent, prop, value)
    r = c_tuya_set(dev, ent, prop, value)
    r
  end

  attach_function :c_tuya_set_preview, :tuya_set_preview, [:pointer, :string, :string, :string, :pointer], :int

  # the ID=JSON lines tuya_set would write, into *out; writes nothing
  def self.tuya_set_preview(dev, ent, prop, value)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_set_preview(dev, ent, prop, value, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_entity_error, :tuya_entity_error, [:pointer, :pointer], :int

  # why the last entity call failed, into *out
  def self.tuya_entity_error(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_entity_error(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_prop_has_value, :tuya_prop_has_value, [:pointer, :string, :string], :int

  # TUYA_OK when a property has a value now
  def self.tuya_prop_has_value(dev, ent, prop)
    r = c_tuya_prop_has_value(dev, ent, prop)
    r
  end

  attach_function :c_tuya_prop_int, :tuya_prop_int, [:pointer, :string, :string], :int32

  # a property's value as an int (0 when it has none)
  def self.tuya_prop_int(dev, ent, prop)
    r = c_tuya_prop_int(dev, ent, prop)
    r
  end

  attach_function :c_tuya_prop_float, :tuya_prop_float, [:pointer, :string, :string], :double

  # a property's value as a double (0 when it has none)
  def self.tuya_prop_float(dev, ent, prop)
    r = c_tuya_prop_float(dev, ent, prop)
    r
  end

  attach_function :c_tuya_prop_bool, :tuya_prop_bool, [:pointer, :string, :string], :int

  # a property's value as 0 or 1 (0 when it has none)
  def self.tuya_prop_bool(dev, ent, prop)
    r = c_tuya_prop_bool(dev, ent, prop)
    r
  end

  attach_function :c_tuya_prop_set_int, :tuya_prop_set_int, [:pointer, :string, :string, :int32], :int

  # set a property to an int, by the rules of the model
  def self.tuya_prop_set_int(dev, ent, prop, value)
    r = c_tuya_prop_set_int(dev, ent, prop, value)
    r
  end

  attach_function :c_tuya_prop_set_float, :tuya_prop_set_float, [:pointer, :string, :string, :double], :int

  # set a property to a double, by the rules of the model
  def self.tuya_prop_set_float(dev, ent, prop, value)
    r = c_tuya_prop_set_float(dev, ent, prop, value)
    r
  end

  attach_function :c_tuya_prop_set_bool, :tuya_prop_set_bool, [:pointer, :string, :string, :int], :int

  # set a property to 0 or 1, by the rules of the model
  def self.tuya_prop_set_bool(dev, ent, prop, value)
    r = c_tuya_prop_set_bool(dev, ent, prop, value)
    r
  end

  # ---- Device classes ----

  attach_function :c_tuya_obj_open, :tuya_obj_open, [:pointer, :pointer], :int

  # an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
  def self.tuya_obj_open(dev)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_obj_open(dev, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_obj_free, :tuya_obj_free, [:pointer], :void

  # free the handle
  def self.tuya_obj_free(o)
    r = c_tuya_obj_free(o)
    nil
  end

  attach_function :c_tuya_obj_role_dp, :tuya_obj_role_dp, [:pointer, :string], :int

  # obj role dp (seatuya_class(3))
  def self.tuya_obj_role_dp(o, role)
    r = c_tuya_obj_role_dp(o, role)
    r
  end

  attach_function :c_tuya_obj_has_role, :tuya_obj_has_role, [:pointer, :string], :int

  # obj has role (seatuya_class(3))
  def self.tuya_obj_has_role(o, role)
    r = c_tuya_obj_has_role(o, role)
    r
  end

  attach_function :c_tuya_is, :tuya_is, [:pointer, :string], :int

  # is (seatuya_class(3))
  def self.tuya_is(o, stem)
    r = c_tuya_is(o, stem)
    r
  end

  attach_function :c_tuya_obj_get_num, :tuya_obj_get_num, [:pointer, :string], :double

  # obj get num (seatuya_class(3))
  def self.tuya_obj_get_num(o, role)
    r = c_tuya_obj_get_num(o, role)
    r
  end

  attach_function :c_tuya_obj_get_bool, :tuya_obj_get_bool, [:pointer, :string], :int

  # obj get bool (seatuya_class(3))
  def self.tuya_obj_get_bool(o, role)
    r = c_tuya_obj_get_bool(o, role)
    r
  end

  attach_function :c_tuya_switchable_on, :tuya_switchable_on, [:pointer], :int

  # switchable on (seatuya_class(3))
  def self.tuya_switchable_on(o)
    r = c_tuya_switchable_on(o)
    r
  end

  attach_function :c_tuya_switchable_off, :tuya_switchable_off, [:pointer], :int

  # switchable off (seatuya_class(3))
  def self.tuya_switchable_off(o)
    r = c_tuya_switchable_off(o)
    r
  end

  attach_function :c_tuya_switchable_toggle, :tuya_switchable_toggle, [:pointer], :int

  # switchable toggle (seatuya_class(3))
  def self.tuya_switchable_toggle(o)
    r = c_tuya_switchable_toggle(o)
    r
  end

  attach_function :c_tuya_switchable_is_on, :tuya_switchable_is_on, [:pointer], :int

  # switchable is on (seatuya_class(3))
  def self.tuya_switchable_is_on(o)
    r = c_tuya_switchable_is_on(o)
    r
  end

  attach_function :c_tuya_dimmable_set_percent, :tuya_dimmable_set_percent, [:pointer, :int], :int

  # dimmable set percent (seatuya_class(3))
  def self.tuya_dimmable_set_percent(o, pct)
    r = c_tuya_dimmable_set_percent(o, pct)
    r
  end

  attach_function :c_tuya_dimmable_get_percent, :tuya_dimmable_get_percent, [:pointer], :int

  # dimmable get percent (seatuya_class(3))
  def self.tuya_dimmable_get_percent(o)
    r = c_tuya_dimmable_get_percent(o)
    r
  end

  attach_function :c_tuya_mode_set, :tuya_mode_set, [:pointer, :string, :string], :int

  # mode set (seatuya_class(3))
  def self.tuya_mode_set(o, role, mode)
    r = c_tuya_mode_set(o, role, mode)
    r
  end

  attach_function :c_tuya_climate_set_temp, :tuya_climate_set_temp, [:pointer, :double], :int

  # climate set temp (seatuya_class(3))
  def self.tuya_climate_set_temp(o, celsius)
    r = c_tuya_climate_set_temp(o, celsius)
    r
  end

  attach_function :c_tuya_climate_get_temp, :tuya_climate_get_temp, [:pointer], :double

  # climate get temp (seatuya_class(3))
  def self.tuya_climate_get_temp(o)
    r = c_tuya_climate_get_temp(o)
    r
  end

  attach_function :c_tuya_climate_set_mode, :tuya_climate_set_mode, [:pointer, :string], :int

  # climate set mode (seatuya_class(3))
  def self.tuya_climate_set_mode(o, mode)
    r = c_tuya_climate_set_mode(o, mode)
    r
  end

  attach_function :c_tuya_climate_set_preset, :tuya_climate_set_preset, [:pointer, :string], :int

  # climate set preset (seatuya_class(3))
  def self.tuya_climate_set_preset(o, preset)
    r = c_tuya_climate_set_preset(o, preset)
    r
  end

  attach_function :c_tuya_bulb_on, :tuya_bulb_on, [:pointer], :int

  # bulb on (seatuya_class(3))
  def self.tuya_bulb_on(o)
    r = c_tuya_bulb_on(o)
    r
  end

  attach_function :c_tuya_bulb_off, :tuya_bulb_off, [:pointer], :int

  # bulb off (seatuya_class(3))
  def self.tuya_bulb_off(o)
    r = c_tuya_bulb_off(o)
    r
  end

  attach_function :c_tuya_bulb_set_brightness, :tuya_bulb_set_brightness, [:pointer, :int], :int

  # bulb set brightness (seatuya_class(3))
  def self.tuya_bulb_set_brightness(o, pct)
    r = c_tuya_bulb_set_brightness(o, pct)
    r
  end

  attach_function :c_tuya_bulb_set_color_temp, :tuya_bulb_set_color_temp, [:pointer, :int], :int

  # bulb set color temp (seatuya_class(3))
  def self.tuya_bulb_set_color_temp(o, pct)
    r = c_tuya_bulb_set_color_temp(o, pct)
    r
  end

  attach_function :c_tuya_outlet_on, :tuya_outlet_on, [:pointer], :int

  # outlet on (seatuya_class(3))
  def self.tuya_outlet_on(o)
    r = c_tuya_outlet_on(o)
    r
  end

  attach_function :c_tuya_outlet_off, :tuya_outlet_off, [:pointer], :int

  # outlet off (seatuya_class(3))
  def self.tuya_outlet_off(o)
    r = c_tuya_outlet_off(o)
    r
  end

  attach_function :c_tuya_outlet_power_w, :tuya_outlet_power_w, [:pointer], :double

  # outlet power w (seatuya_class(3))
  def self.tuya_outlet_power_w(o)
    r = c_tuya_outlet_power_w(o)
    r
  end

  attach_function :c_tuya_outlet_energy_kwh, :tuya_outlet_energy_kwh, [:pointer], :double

  # outlet energy kwh (seatuya_class(3))
  def self.tuya_outlet_energy_kwh(o)
    r = c_tuya_outlet_energy_kwh(o)
    r
  end

  attach_function :c_tuya_cover_open, :tuya_cover_open, [:pointer], :int

  # cover open (seatuya_class(3))
  def self.tuya_cover_open(o)
    r = c_tuya_cover_open(o)
    r
  end

  attach_function :c_tuya_cover_close, :tuya_cover_close, [:pointer], :int

  # cover close (seatuya_class(3))
  def self.tuya_cover_close(o)
    r = c_tuya_cover_close(o)
    r
  end

  attach_function :c_tuya_cover_stop, :tuya_cover_stop, [:pointer], :int

  # cover stop (seatuya_class(3))
  def self.tuya_cover_stop(o)
    r = c_tuya_cover_stop(o)
    r
  end

  attach_function :c_tuya_cover_set_position, :tuya_cover_set_position, [:pointer, :int], :int

  # cover set position (seatuya_class(3))
  def self.tuya_cover_set_position(o, pct)
    r = c_tuya_cover_set_position(o, pct)
    r
  end

  attach_function :c_tuya_cover_get_position, :tuya_cover_get_position, [:pointer], :int

  # cover get position (seatuya_class(3))
  def self.tuya_cover_get_position(o)
    r = c_tuya_cover_get_position(o)
    r
  end

  attach_function :c_tuya_fan_on, :tuya_fan_on, [:pointer], :int

  # fan on (seatuya_class(3))
  def self.tuya_fan_on(o)
    r = c_tuya_fan_on(o)
    r
  end

  attach_function :c_tuya_fan_off, :tuya_fan_off, [:pointer], :int

  # fan off (seatuya_class(3))
  def self.tuya_fan_off(o)
    r = c_tuya_fan_off(o)
    r
  end

  attach_function :c_tuya_fan_set_speed, :tuya_fan_set_speed, [:pointer, :int], :int

  # fan set speed (seatuya_class(3))
  def self.tuya_fan_set_speed(o, pct)
    r = c_tuya_fan_set_speed(o, pct)
    r
  end

  attach_function :c_tuya_fan_set_preset, :tuya_fan_set_preset, [:pointer, :string], :int

  # fan set preset (seatuya_class(3))
  def self.tuya_fan_set_preset(o, preset)
    r = c_tuya_fan_set_preset(o, preset)
    r
  end

  attach_function :c_tuya_humidifier_on, :tuya_humidifier_on, [:pointer], :int

  # humidifier on (seatuya_class(3))
  def self.tuya_humidifier_on(o)
    r = c_tuya_humidifier_on(o)
    r
  end

  attach_function :c_tuya_humidifier_off, :tuya_humidifier_off, [:pointer], :int

  # humidifier off (seatuya_class(3))
  def self.tuya_humidifier_off(o)
    r = c_tuya_humidifier_off(o)
    r
  end

  attach_function :c_tuya_humidifier_set_target, :tuya_humidifier_set_target, [:pointer, :int], :int

  # humidifier set target (seatuya_class(3))
  def self.tuya_humidifier_set_target(o, rh)
    r = c_tuya_humidifier_set_target(o, rh)
    r
  end

  attach_function :c_tuya_humidifier_set_mode, :tuya_humidifier_set_mode, [:pointer, :string], :int

  # humidifier set mode (seatuya_class(3))
  def self.tuya_humidifier_set_mode(o, mode)
    r = c_tuya_humidifier_set_mode(o, mode)
    r
  end

  attach_function :c_tuya_vacuum_start, :tuya_vacuum_start, [:pointer], :int

  # vacuum start (seatuya_class(3))
  def self.tuya_vacuum_start(o)
    r = c_tuya_vacuum_start(o)
    r
  end

  attach_function :c_tuya_vacuum_stop, :tuya_vacuum_stop, [:pointer], :int

  # vacuum stop (seatuya_class(3))
  def self.tuya_vacuum_stop(o)
    r = c_tuya_vacuum_stop(o)
    r
  end

  attach_function :c_tuya_vacuum_return_to_base, :tuya_vacuum_return_to_base, [:pointer], :int

  # vacuum return to base (seatuya_class(3))
  def self.tuya_vacuum_return_to_base(o)
    r = c_tuya_vacuum_return_to_base(o)
    r
  end

  attach_function :c_tuya_lock_unlock, :tuya_lock_unlock, [:pointer], :int

  # lock unlock (seatuya_class(3))
  def self.tuya_lock_unlock(o)
    r = c_tuya_lock_unlock(o)
    r
  end

  attach_function :c_tuya_lock_is_locked, :tuya_lock_is_locked, [:pointer], :int

  # lock is locked (seatuya_class(3))
  def self.tuya_lock_is_locked(o)
    r = c_tuya_lock_is_locked(o)
    r
  end

  attach_function :c_tuya_water_heater_on, :tuya_water_heater_on, [:pointer], :int

  # water heater on (seatuya_class(3))
  def self.tuya_water_heater_on(o)
    r = c_tuya_water_heater_on(o)
    r
  end

  attach_function :c_tuya_water_heater_off, :tuya_water_heater_off, [:pointer], :int

  # water heater off (seatuya_class(3))
  def self.tuya_water_heater_off(o)
    r = c_tuya_water_heater_off(o)
    r
  end

  attach_function :c_tuya_water_heater_set_temp, :tuya_water_heater_set_temp, [:pointer, :double], :int

  # water heater set temp (seatuya_class(3))
  def self.tuya_water_heater_set_temp(o, celsius)
    r = c_tuya_water_heater_set_temp(o, celsius)
    r
  end

  attach_function :c_tuya_water_heater_get_temp, :tuya_water_heater_get_temp, [:pointer], :double

  # water heater get temp (seatuya_class(3))
  def self.tuya_water_heater_get_temp(o)
    r = c_tuya_water_heater_get_temp(o)
    r
  end

  attach_function :c_tuya_valve_open, :tuya_valve_open, [:pointer], :int

  # valve open (seatuya_class(3))
  def self.tuya_valve_open(o)
    r = c_tuya_valve_open(o)
    r
  end

  attach_function :c_tuya_valve_close, :tuya_valve_close, [:pointer], :int

  # valve close (seatuya_class(3))
  def self.tuya_valve_close(o)
    r = c_tuya_valve_close(o)
    r
  end

  attach_function :c_tuya_siren_on, :tuya_siren_on, [:pointer], :int

  # siren on (seatuya_class(3))
  def self.tuya_siren_on(o)
    r = c_tuya_siren_on(o)
    r
  end

  attach_function :c_tuya_siren_off, :tuya_siren_off, [:pointer], :int

  # siren off (seatuya_class(3))
  def self.tuya_siren_off(o)
    r = c_tuya_siren_off(o)
    r
  end

  attach_function :c_tuya_siren_set_volume, :tuya_siren_set_volume, [:pointer, :int], :int

  # siren set volume (seatuya_class(3))
  def self.tuya_siren_set_volume(o, pct)
    r = c_tuya_siren_set_volume(o, pct)
    r
  end

  attach_function :c_tuya_siren_set_tone, :tuya_siren_set_tone, [:pointer, :string], :int

  # siren set tone (seatuya_class(3))
  def self.tuya_siren_set_tone(o, tone)
    r = c_tuya_siren_set_tone(o, tone)
    r
  end

  # ---- The Tuya cloud ----

  attach_function :c_tuya_cloud_new, :tuya_cloud_new, [:string, :string, :string, :pointer], :int

  # a client of the Tuya cloud's OpenAPI, a handle into *out
  def self.tuya_cloud_new(region, key, secret)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_new(region, key, secret, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer)]
  end

  attach_function :c_tuya_cloud_free, :tuya_cloud_free, [:pointer], :void

  # free the handle
  def self.tuya_cloud_free(c)
    r = c_tuya_cloud_free(c)
    nil
  end

  attach_function :c_tuya_cloud_use_https, :tuya_cloud_use_https, [:pointer], :int

  # use the HTTPS transport of libseatuya_cloud
  def self.tuya_cloud_use_https(c)
    r = c_tuya_cloud_use_https(c)
    r
  end

  attach_function :c_tuya_cloud_call, :tuya_cloud_call, [:pointer, :string, :string, :string, :pointer], :int

  # a signed call of the OpenAPI, the result as JSON into *out
  def self.tuya_cloud_call(c, method, path, body)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_call(c, method, path, body, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_cloud_device_info, :tuya_cloud_device_info, [:pointer, :string, :string, :pointer], :int

  # a fact of a device (local_key, name, ...) into *out
  def self.tuya_cloud_device_info(c, device_id, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_device_info(c, device_id, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_cloud_devices, :tuya_cloud_devices, [:pointer, :string], :int

  # the devices of the account of a device: how many, or a negative code
  def self.tuya_cloud_devices(c, device_id)
    r = c_tuya_cloud_devices(c, device_id)
    r
  end

  attach_function :c_tuya_cloud_device_at, :tuya_cloud_device_at, [:pointer, :int, :string, :pointer], :int

  # a fact of the I-th device listed by tuya_cloud_devices into *out
  def self.tuya_cloud_device_at(c, i, key)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_device_at(c, i, key, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_cloud_thing_model, :tuya_cloud_thing_model, [:pointer, :string, :pointer], :int

  # a device's thing model, as JSON text into *out
  def self.tuya_cloud_thing_model(c, device_id)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_thing_model(c, device_id, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_thing2dev, :tuya_thing2dev, [:pointer, :string, :string, :string, :pointer], :int

  # a thing model to the text of a .device file into *out
  def self.tuya_thing2dev(c, model_json, product_id, product_name)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_thing2dev(c, model_json, product_id, product_name, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_cloud_error, :tuya_cloud_error, [:pointer, :pointer], :int

  # why the last call failed: the code, and the words into *out
  def self.tuya_cloud_error(c)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_cloud_error(c, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_report_make, :tuya_report_make, [:pointer, :string, :pointer], :int

  # make the report of a device product, the text of its .device into *out
  def self.tuya_report_make(c, device_id)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_report_make(c, device_id, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_report_install, :tuya_report_install, [:pointer, :pointer], :int

  # write the report made where tuya_model_load finds it, the path into *out
  def self.tuya_report_install(c)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_report_install(c, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end

  attach_function :c_tuya_report_state, :tuya_report_state, [:pointer, :string], :int

  # the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
  def self.tuya_report_state(c, product_id)
    r = c_tuya_report_state(c, product_id)
    r
  end

  attach_function :c_tuya_report_answer, :tuya_report_answer, [:pointer, :int], :int

  # record the user's answer (1 yes, 0 no) for the report last made
  def self.tuya_report_answer(c, yes)
    r = c_tuya_report_answer(c, yes)
    r
  end

  attach_function :c_tuya_report_send, :tuya_report_send, [:pointer, :string], :int

  # send the kept report of a product after a yes
  def self.tuya_report_send(c, product_id)
    r = c_tuya_report_send(c, product_id)
    r
  end

  attach_function :c_tuya_report_set_url, :tuya_report_set_url, [:pointer, :string], :int

  # the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
  def self.tuya_report_set_url(c, url)
    r = c_tuya_report_set_url(c, url)
    r
  end

  attach_function :c_tuya_report_url, :tuya_report_url, [:pointer, :pointer], :int

  # the address reports go to, into *out (empty when there is none)
  def self.tuya_report_url(c)
    _out = FFI::MemoryPointer.new(:pointer)
    r = c_tuya_report_url(c, _out)
    [r, (_out.read_pointer.null? ? nil : _out.read_pointer.read_string)]
  end
end
