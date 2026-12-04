# seatuya.rb -- the Ruby binding of libseatuya: the idiomatic layer.
#
# Over SeatuyaFFI (seatuya_ffi.rb), every C call under its C name, which
# tools/genapi makes from api/seatuya.api.  Requires the ffi gem.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
# The 0.2.0 way:
#   require_relative 'seatuya'
#   Seatuya::Device.open(device_id, "192.168.1.50", local_key, "3.5") do |d|
#     p d.refresh                 # {1=>true, 2=>450, 3=>"hello"}
#     d[1] = true                 # one data point
#     d.write(1 => true, 2 => 500)  # several, in one frame
#   end
#   d = Seatuya::Device.from_config("sousvide")   # from seatuya.conf
#
# A failed call raises Seatuya::Error, whose #code is the TUYA_ERR_*
# status.  v1's module functions (Seatuya.create, .status, .turn_on and
# the rest) work as before; they are deprecated with the C calls under
# them, and seatuya(3) says what replaces each.  The strings they return
# are now freed (they leaked before).

require 'ffi'
require 'json'
require_relative 'seatuya_ffi'

module Seatuya
  extend FFI::Library

  lib = ENV['SEATUYA_LIB'] ||
    case RbConfig::CONFIG['host_os']
    when /darwin/ then 'libseatuya.dylib'
    when /mswin|mingw/ then 'seatuya.dll'
    else 'libseatuya.so'
    end
  ffi_lib lib

  # ── Enums ──
  Command = {
    UDP: 0, AP_CONFIG: 1, ACTIVE: 2, BIND: 3, RENAME_GW: 4,
    RENAME_DEVICE: 5, UNBIND: 6, CONTROL: 7, STATUS: 8, HEART_BEAT: 9,
    DP_QUERY: 10, QUERY_WIFI: 11, TOKEN_BIND: 12, CONTROL_NEW: 13,
    ENABLE_WIFI: 14, DP_QUERY_NEW: 16, SCENE_EXECUTE: 17, UPDATEDPS: 18,
    UDP_NEW: 19, AP_CONFIG_NEW: 20, GET_LOCAL_TIME: 28, WEATHER_OPEN: 32,
    WEATHER_DATA: 33, STATE_UPLOAD_SYN: 34, STATE_UPLOAD_SYN_RECV: 35,
    HEART_BEAT_STOP: 37, STREAM_TRANS: 38, GET_WIFI_STATUS: 43,
    WIFI_CONNECT_TEST: 44, GET_MAC: 45, GET_IR_STATUS: 46, IR_TX_RX_TEST: 47,
    LAN_GW_ACTIVE: 240, LAN_SUB_DEV_REQUEST: 241, LAN_DELETE_SUB_DEV: 242,
    LAN_REPORT_SUB_DEV: 243, LAN_SCENE: 244, LAN_PUBLISH_CLOUD_CONFIG: 245,
    LAN_PUBLISH_APP_CONFIG: 246, LAN_EXPORT_APP_CONFIG: 247,
    LAN_PUBLISH_SCENE_PANEL: 248, LAN_REMOVE_GW: 249, LAN_CHECK_GW_UPDATE: 250,
    LAN_GW_UPDATE: 251, LAN_SET_GW_CHANNEL: 252,
  }.freeze

  Protocol     = { V31: 0, V33: 1, V34: 2, V35: 3 }.freeze
  SessionState = { INVALID: 0, STARTING: 1, FINALIZING: 2, ESTABLISHED: 3 }.freeze
  SocketState  = { NO_SUCH_HOST: 0, NO_SOCK_AVAIL: 1, FAILED: 2, DISCONNECTED: 3,
                   CONNECTING: 4, CONNECTED: 5, READY: 6, RECEIVING: 7 }.freeze

  DEFAULT_PORT          = 6668
  BUFSIZE              = 1024
  DEFAULT_RETRY_LIMIT  = 5
  DEFAULT_RETRY_DELAY  = 100

  # ── FFI function declarations ──
  attach_function :tuya_version, [], :string
  attach_function :tuya_create, [:string, :string, :string, :string], :pointer
  attach_function :tuya_alloc, [:string], :pointer
  attach_function :tuya_destroy, [:pointer], :void
  attach_function :tuya_set_credentials, [:pointer, :string, :string], :void
  attach_function :tuya_get_device_id, [:pointer], :string
  attach_function :tuya_get_local_key, [:pointer], :string
  attach_function :tuya_get_ip, [:pointer], :string
  attach_function :tuya_connect, [:pointer, :string], :bool
  attach_function :tuya_disconnect, [:pointer], :void
  attach_function :tuya_is_connected, [:pointer], :bool
  attach_function :tuya_reconnect, [:pointer], :bool
  attach_function :tuya_set_retry_limit, [:pointer, :int], :void
  attach_function :tuya_set_retry_delay, [:pointer, :int], :void
  attach_function :tuya_get_retry_limit, [:pointer], :int
  attach_function :tuya_get_retry_delay, [:pointer], :int
  attach_function :tuya_negotiate_session, [:pointer, :string], :bool
  attach_function :tuya_negotiate_session_start, [:pointer, :string], :bool
  attach_function :tuya_negotiate_session_finalize, [:pointer, :pointer, :int, :string], :bool
  attach_function :tuya_get_protocol, [:pointer], :int
  attach_function :tuya_get_session_state, [:pointer], :int
  attach_function :tuya_get_socket_state, [:pointer], :int
  attach_function :tuya_get_last_error, [:pointer], :int
  attach_function :tuya_set_async_mode, [:pointer, :bool], :void
  attach_function :tuya_is_socket_readable, [:pointer], :bool
  attach_function :tuya_is_socket_writable, [:pointer], :bool
  attach_function :tuya_set_session_ready, [:pointer], :bool
  attach_function :tuya_build_message, [:pointer, :pointer, :int, :string, :string], :int
  attach_function :tuya_decode_message, [:pointer, :pointer, :int, :string], :string
  attach_function :tuya_generate_payload, [:pointer, :int, :string, :string], :string
  attach_function :tuya_send, [:pointer, :pointer, :int], :int
  attach_function :tuya_receive, [:pointer, :pointer, :int, :int], :int
  attach_function :tuya_set_value_bool, [:pointer, :int, :bool], :string
  attach_function :tuya_set_value_int, [:pointer, :int, :int], :string
  attach_function :tuya_set_value_string, [:pointer, :int, :string], :string
  attach_function :tuya_set_value_float, [:pointer, :int, :double], :string
  attach_function :tuya_turn_on, [:pointer, :int], :string
  attach_function :tuya_turn_off, [:pointer, :int], :string
  attach_function :tuya_status, [:pointer], :string
  attach_function :tuya_heartbeat, [:pointer], :string
  attach_function :tuya_free_string, [:string], :void
  attach_function :tuya_set_device22, [:pointer, :string], :void
  attach_function :tuya_is_device22, [:pointer], :bool

  # ── Convenience module methods ──
  class << self
    def version; tuya_version; end

    def create(device_id, address, local_key, ver)
      dev = tuya_create(device_id, address, local_key, ver)
      dev unless dev.null?
    end

    def alloc(ver)
      dev = tuya_alloc(ver)
      dev unless dev.null?
    end

    def destroy(dev); tuya_destroy(dev); end
    def set_credentials(dev, id, key); tuya_set_credentials(dev, id, key); end
    def get_device_id(dev); tuya_get_device_id(dev); end
    def get_local_key(dev); tuya_get_local_key(dev); end
    def get_ip(dev); tuya_get_ip(dev); end
    def connect(dev, host); tuya_connect(dev, host); end
    def disconnect(dev); tuya_disconnect(dev); end
    def is_connected(dev); tuya_is_connected(dev); end
    def reconnect(dev); tuya_reconnect(dev); end
    def negotiate_session(dev, key); tuya_negotiate_session(dev, key); end
    def get_protocol(dev); tuya_get_protocol(dev); end
    def get_session_state(dev); tuya_get_session_state(dev); end
    def get_socket_state(dev); tuya_get_socket_state(dev); end
    def get_last_error(dev); tuya_get_last_error(dev); end
    def set_async_mode(dev, flag); tuya_set_async_mode(dev, flag); end

    # these give strings the caller frees: through SeatuyaFFI, which frees them
    def set_value(dev, dp, value)
      case value
      when TrueClass, FalseClass
        SeatuyaFFI.tuya_set_value_bool(dev, dp, value)
      when Integer
        SeatuyaFFI.tuya_set_value_int(dev, dp, value)
      when Float
        SeatuyaFFI.tuya_set_value_float(dev, dp, value)
      else
        SeatuyaFFI.tuya_set_value_string(dev, dp, value.to_s)
      end
    end

    def turn_on(dev, dp = 1); SeatuyaFFI.tuya_turn_on(dev, dp); end
    def turn_off(dev, dp = 1); SeatuyaFFI.tuya_turn_off(dev, dp); end
    def status(dev); SeatuyaFFI.tuya_status(dev); end
    def heartbeat(dev); SeatuyaFFI.tuya_heartbeat(dev); end
    def set_device22(dev, json); tuya_set_device22(dev, json); end
    def is_device22(dev); tuya_is_device22(dev); end

    # Low-level
    def build_message(dev, cmd, payload, key)
      buf = FFI::MemoryPointer.new(:char, BUFSIZE)
      n = tuya_build_message(dev, buf, cmd, payload, key)
      n > 0 ? buf.read_bytes(n) : nil
    end

    def decode_message(dev, buf, key)
      SeatuyaFFI.tuya_decode_message(dev, buf, key)
    end

    def send_frame(dev, buf)
      tuya_send(dev, buf, buf.bytesize)
    end

    def receive_frame(dev, maxsize = BUFSIZE, minsize = 0)
      buf = FFI::MemoryPointer.new(:char, maxsize)
      n = tuya_receive(dev, buf, maxsize, minsize)
      n > 0 ? buf.read_bytes(n) : nil
    end
  end

  # ---------------------------------------------------------------------
  # 0.2.0
  # ---------------------------------------------------------------------

  MAX_FRAME = SeatuyaFFI::TUYA_MAX_FRAME
  Err = SeatuyaFFI::Err
  ValueType = SeatuyaFFI::ValueType

  # a call failed: #code is its status, a negative TUYA_ERR_*
  class Error < StandardError
    attr_reader :code

    def initialize(code, what = nil)
      @code = code
      msg = SeatuyaFFI.tuya_errstr(code)
      super(what ? "#{what}: #{msg}" : msg)
    end
  end

  def self.check(rc, what)
    raise Error.new(rc, what) if rc.negative?

    rc
  end

  def self.parse_protocol(version)
    return version if version.is_a?(Integer)

    rc, p = SeatuyaFFI.tuya_protocol_parse(version.to_s)
    check(rc, "protocol #{version.inspect}")
    p
  end

  # seatuya.conf (seatuya.conf(5)), or a tinytuya.json
  class Config
    def self.open(path = nil, tinytuya: false)
      c = new(path, tinytuya: tinytuya)
      return c unless block_given?

      begin
        yield c
      ensure
        c.close
      end
    end

    def initialize(path = nil, tinytuya: false)
      @c = tinytuya ? SeatuyaFFI.tuya_conf_load_tinytuya(path) : SeatuyaFFI.tuya_conf_load(path)
      raise NoMemoryError, 'seatuya: no memory for the configuration' if @c.nil?

      err = SeatuyaFFI.tuya_conf_error(@c)
      return unless err

      close
      raise IOError, err
    end

    # KEY in [TABLE] (nil: tinytuya.json's top level), or nil
    def get(table, key)
      SeatuyaFFI.tuya_conf_get(@c, table, key)
    end

    def close
      SeatuyaFFI.tuya_conf_free(@c) if @c
      @c = nil
    end
  end

  # one device, connected; closed by #close, by the block of Device.open,
  # or when it is collected
  class Device
    def self.open(*args, **kw)
      d = new(*args, **kw)
      return d unless block_given?

      begin
        yield d
      ensure
        d.close
      end
    end

    # the device [NAME] of seatuya.conf (PATH, or the usual place)
    def self.from_config(name, path = nil, **kw)
      v = Config.open(path) do |c|
        %w[device_id ip local_key version].to_h { |k| [k, c.get(name, k)] }
      end
      missing = %w[device_id ip local_key].select { |k| v[k].nil? }
      raise KeyError, "[#{name}] lacks #{missing.join(', ')}" unless missing.empty?

      new(v['device_id'], v['ip'], v['local_key'], v['version'] || '3.3', **kw)
    end

    def self.finalizer(cell)
      proc { SeatuyaFFI.tuya_free(cell[0]) if cell[0] }
    end

    def initialize(device_id, host, local_key, version = '3.3', port: 0, timeout_ms: nil, connect: true)
      rc, h = SeatuyaFFI.tuya_new(Seatuya.parse_protocol(version))
      Seatuya.check(rc, 'tuya_new')
      @cell = [h]
      ObjectSpace.define_finalizer(self, self.class.finalizer(@cell))
      begin
        Seatuya.check(SeatuyaFFI.tuya_set_credentials(h, device_id, local_key), 'credentials')
        Seatuya.check(SeatuyaFFI.tuya_set_timeout(h, timeout_ms), 'timeout') if timeout_ms
        Seatuya.check(SeatuyaFFI.tuya_connect_port(h, host, port), "connect #{host}") if connect
      rescue StandardError
        close
        raise
      end
    end

    # the raw handle, for SeatuyaFFI's calls: the layers stay open
    def handle
      @cell[0]
    end

    def close
      h = @cell[0]
      return unless h

      @cell[0] = nil
      SeatuyaFFI::CALLBACKS.delete([:tuya_set_trace, h.address])
      SeatuyaFFI.tuya_free(h)
    end

    # -- connection
    def reconnect = Seatuya.check(SeatuyaFFI.tuya_reconnect_rc(handle), 'reconnect') && nil
    def disconnect = SeatuyaFFI.tuya_disconnect(handle)
    def device_id = SeatuyaFFI.tuya_device_id(handle)
    def local_key = SeatuyaFFI.tuya_local_key(handle)
    def host = SeatuyaFFI.tuya_host(handle)
    def protocol = SeatuyaFFI.tuya_protocol_name(SeatuyaFFI.tuya_protocol(handle))
    def session = SeatuyaFFI.tuya_session(handle)
    def socket = SeatuyaFFI.tuya_socket(handle)
    def fd = SeatuyaFFI.tuya_fd(handle)
    def connected? = fd >= 0
    def established? = session == SeatuyaFFI::TUYA_SESSION_ESTABLISHED
    def timeout_ms = SeatuyaFFI.tuya_timeout(handle)

    def timeout_ms=(ms)
      Seatuya.check(SeatuyaFFI.tuya_set_timeout(handle, ms), 'timeout')
    end

    def set_retry(limit, delay_ms)
      Seatuya.check(SeatuyaFFI.tuya_set_retry(handle, limit, delay_ms), 'retry')
      nil
    end

    # -- data points
    # ask the device for its data points: {dp => value}
    def refresh
      Seatuya.check(SeatuyaFFI.tuya_refresh(handle), 'refresh')
      dps
    end

    # the data points the last exchange left, {dp => value}
    def dps
      h = handle
      (0...SeatuyaFFI.tuya_dp_count(h)).to_h { |i| [SeatuyaFFI.tuya_dp_id_at(h, i), value_at(i)] }
    end

    def [](dp)
      i = SeatuyaFFI.tuya_dp_index(handle, dp)
      raise KeyError, "no data point #{dp}" if i.negative?

      value_at(i)
    end

    def []=(dp, value)
      write(dp => value)
    end

    # write {dp => value} in one frame: true/false, Integer, Float or String
    def write(values)
      h = handle
      Seatuya.check(SeatuyaFFI.tuya_write_begin(h), 'write')
      begin
        values.each do |dp, v|
          rc = case v
               when true, false then SeatuyaFFI.tuya_write_bool(h, dp, v ? 1 : 0)
               when Integer then SeatuyaFFI.tuya_write_int(h, dp, v)
               when Float then SeatuyaFFI.tuya_write_double(h, dp, v)
               else SeatuyaFFI.tuya_write_str(h, dp, v.to_s)
               end
          Seatuya.check(rc, "dp #{dp}")
        end
      rescue StandardError
        SeatuyaFFI.tuya_write_abort(h)
        raise
      end
      Seatuya.check(SeatuyaFFI.tuya_write_commit(h), 'write')
      nil
    end

    def ping
      Seatuya.check(SeatuyaFFI.tuya_ping(handle), 'ping')
      nil
    end

    # the last answer as the device sent it, or nil
    def status_json = SeatuyaFFI.tuya_status_json(handle)

    # -- frames and bytes (the lower layers)
    def frame_build(cmd, payload = nil)
      rc, frame = SeatuyaFFI.tuya_frame_build(handle, cmd, payload, MAX_FRAME)
      Seatuya.check(rc, 'frame_build')
      frame
    end

    def frame_decode(frame)
      Seatuya.check(SeatuyaFFI.tuya_frame_decode(handle, frame), 'frame_decode')
      nil
    end

    def send_raw(data) = Seatuya.check(SeatuyaFFI.tuya_send_raw(handle, data), 'send_raw')

    def recv_frame(minsize = 0)
      rc, frame = SeatuyaFFI.tuya_recv_frame(handle, MAX_FRAME, minsize)
      Seatuya.check(rc, 'recv_frame')
      frame
    end

    # the block is called with (sent, frame) for every frame sent (true)
    # or received; without a block, it stops
    def trace(&blk)
      fn = blk && ->(_ctx, tx, data) { blk.call(tx != 0, data) }
      SeatuyaFFI.tuya_set_trace(handle, fn, nil)
      nil
    end

    private

    def value_at(i)
      h = handle
      case SeatuyaFFI.tuya_dp_type_at(h, i)
      when SeatuyaFFI::TUYA_VAL_BOOL then SeatuyaFFI.tuya_dp_int_at(h, i) != 0
      when SeatuyaFFI::TUYA_VAL_INT then SeatuyaFFI.tuya_dp_int_at(h, i)
      when SeatuyaFFI::TUYA_VAL_NUMBER
        s = SeatuyaFFI.tuya_dp_str_at(h, i)
        s.match?(/\A-?\d+\z/) ? Integer(s) : Float(s)
      when SeatuyaFFI::TUYA_VAL_JSON then JSON.parse(SeatuyaFFI.tuya_dp_str_at(h, i))
      when SeatuyaFFI::TUYA_VAL_STR then SeatuyaFFI.tuya_dp_str_at(h, i)
      end
    end
  end
end
