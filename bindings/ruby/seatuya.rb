# seatuya.rb -- the Ruby binding of libseatuya: the idiomatic layer.
#
# Over SeatuyaFFI (seatuya_ffi.rb), every C call under its C name, which
# tools/genapi makes from api/seatuya.api.  Requires the ffi gem.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
#   require_relative 'seatuya'
#   Seatuya::Device.open(device_id, "192.168.1.50", local_key, "3.5") do |d|
#     p d.refresh                 # {1=>true, 2=>450, 3=>"hello"}
#     d[1] = true                 # one data point
#     d.write(1 => true, 2 => 500)  # several, in one frame
#   end
#   d = Seatuya::Device.from_config("sousvide")   # from seatuya.conf
#
# A failed call raises Seatuya::Error, whose #code is the TUYA_ERR_*
# status.

require 'ffi'
require 'json'
require_relative 'seatuya_ffi'

module Seatuya
  MAX_FRAME = SeatuyaFFI::TUYA_MAX_FRAME
  Err = SeatuyaFFI::Err
  ValueType = SeatuyaFFI::ValueType

  # the library's version, "0.2.0"
  def self.version = SeatuyaFFI.tuya_version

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

  # a getter's [code, string] as the string, or nil when it holds nothing
  def self.text(got)
    rc, out = got
    rc.zero? ? out : nil
  end

  # a Float as a JSON number: Ruby's shortest text that round-trips, a point
  # in every locale; the non-finite are refused
  def self.number_text(value)
    raise Error.new(SeatuyaFFI::TUYA_ERR_INVAL, 'number') unless value.finite?

    value.to_s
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
      rc, @c = tinytuya ? SeatuyaFFI.tuya_conf_load_tinytuya(path) : SeatuyaFFI.tuya_conf_load(path)
      raise NoMemoryError, 'seatuya: no memory for the configuration' if @c.nil?
      return if rc.zero?

      # the code and the words: the words are the error here
      _, err = SeatuyaFFI.tuya_conf_error(@c)
      err = nil if err&.empty?
      return unless err

      close
      raise IOError, err
    end

    # KEY in [TABLE] (nil: tinytuya.json's top level), or nil
    def get(table, key)
      Seatuya.text(SeatuyaFFI.tuya_conf_get(@c, table, key))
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
      rc, h = SeatuyaFFI.tuya_new(Seatuya.text(SeatuyaFFI.tuya_protocol_name(Seatuya.parse_protocol(version))))
      Seatuya.check(rc, 'tuya_new')
      @cell = [h]
      ObjectSpace.define_finalizer(self, self.class.finalizer(@cell))
      begin
        Seatuya.check(SeatuyaFFI.tuya_set_credentials(h, device_id, local_key), 'credentials')
        Seatuya.check(SeatuyaFFI.tuya_set_timeout(h, timeout_ms), 'timeout') if timeout_ms
        Seatuya.check(SeatuyaFFI.tuya_connect(h, host, port), "connect #{host}") if connect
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
    def reconnect = Seatuya.check(SeatuyaFFI.tuya_reconnect(handle), 'reconnect') && nil
    def disconnect = SeatuyaFFI.tuya_disconnect(handle)
    def device_id = Seatuya.text(SeatuyaFFI.tuya_device_id(handle))
    def local_key = Seatuya.text(SeatuyaFFI.tuya_local_key(handle))
    def host = Seatuya.text(SeatuyaFFI.tuya_host(handle))
    def protocol = Seatuya.text(SeatuyaFFI.tuya_protocol_name(SeatuyaFFI.tuya_protocol(handle)))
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
               when Float then SeatuyaFFI.tuya_write_number(h, dp, Seatuya.number_text(v))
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
    def status_json = Seatuya.text(SeatuyaFFI.tuya_status_json(handle))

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

    def send_raw(data) = Seatuya.check(SeatuyaFFI.tuya_send(handle, data), 'send_raw')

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
        s = Seatuya.text(SeatuyaFFI.tuya_dp_str_at(h, i))
        s.match?(/\A-?\d+\z/) ? Integer(s) : Float(s)
      when SeatuyaFFI::TUYA_VAL_JSON then JSON.parse(Seatuya.text(SeatuyaFFI.tuya_dp_str_at(h, i)))
      when SeatuyaFFI::TUYA_VAL_STR then Seatuya.text(SeatuyaFFI.tuya_dp_str_at(h, i))
      end
    end
  end
end
