# seatuya.cr -- the idiomatic layer of seatuya's Crystal binding: the module
# Seatuya, over the generated raw layer (seatuya/lib.cr, LibSeatuya).
#
#   require "seatuya"
#
#   Seatuya::Device.open(device_id, "192.168.1.50", local_key, version: "3.5") do |d|
#     d.refresh                       # {1 => true, 2 => 450, 3 => "hello"}
#     d.set(1, true)                  # one data point
#     d.write({1 => true, 2 => 500})  # several, in one frame
#   end
#   Seatuya::Device.from_config("sousvide") { |d| d[102]? }   # from seatuya.conf
#
# A failed call raises Seatuya::Error, whose #reason is a Seatuya::Reason
# (Timeout, Connect, State ...) and #code the TUYA_ERR_* status.  A value is
# a Bool, Int32, Float64, String or Seatuya::Json (an object or array, as
# its text).  A Device is freed by #close, by the block form of .open, or
# by the garbage collector when it was forgotten.  The raw layer stays
# open: #to_unsafe gives the handle for any call of LibSeatuya.
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
require "./seatuya/lib"

module Seatuya
  # the TUYA_ERR_* statuses
  enum Reason
    Inval    =  -1
    NoMem    =  -2
    State    =  -3
    Resolve  =  -4
    Connect  =  -5
    Timeout  =  -6
    Io       =  -7
    Protocol =  -8
    Crypto   =  -9
    Session  = -10
    Device   = -11
    NoSpace  = -12
    Again    = -13
  end

  # a failed call
  class Error < Exception
    # the TUYA_ERR_* status
    getter code : Int32

    def initialize(@code : Int32, what : String? = nil)
      text = Seatuya.errstr(@code)
      super(what ? "#{what}: #{text}" : text)
    end

    # the status as a Reason, nil if it is none that is known
    def reason : Reason?
      Reason.from_value?(@code)
    end
  end

  # an object or array, as its text
  struct Json
    getter text : String

    def initialize(@text : String)
    end

    def to_s(io : IO) : Nil
      io << @text
    end
  end

  alias Value = Bool | Int32 | Float64 | String | Json

  # the library's version, "0.2.0"
  def self.version : String
    String.new(LibSeatuya.tuya_version)
  end

  # a TUYA_ERR_* status in words: "timed out"
  def self.errstr(code : Int32) : String
    String.new(LibSeatuya.tuya_errstr(code))
  end

  # RC when it is not negative; else Error
  protected def self.check(rc : Int32, what : String? = nil) : Int32
    raise Error.new(rc, what) if rc < 0
    rc
  end

  # a string for C: NULL for nil or ""
  protected def self.cstr(s : String?) : Pointer(UInt8)
    s.nil? || s.empty? ? Pointer(UInt8).null : s.to_unsafe
  end

  # a string from C: nil for NULL
  protected def self.str(p : Pointer(UInt8)) : String?
    p.null? ? nil : String.new(p)
  end

  # the string a getter put into a slot: nil when the library says absent
  # (TUYA_ERR_ABSENT; the string is then ""), any other failure raises
  protected def self.got(rc : Int32, p : Pointer(UInt8), what : String? = nil) : String?
    return nil if rc == Raw::TUYA_ERR_ABSENT
    check(rc, what)
    str(p)
  end

  # the C callback: the Proc kept as its ctx, called with the frame copied
  TRAMPOLINE = ->(ctx : Void*, tx : Int32, buf : UInt8*, len : Int32) do
    begin
      frame = len > 0 && !buf.null? ? Bytes.new(buf, len).dup : Bytes.empty
      Box(Proc(Bool, Bytes, Nil)).unbox(ctx).call(tx != 0, frame)
    rescue
      # an error in the trace goes no further
    end
    nil
  end

  # one device
  class Device
    @h : Pointer(LibSeatuya::DeviceT)
    @trace_ctx : Void* = Pointer(Void).null

    private def initialize(@h : Pointer(LibSeatuya::DeviceT))
    end

    # a device, connected to host (port 0: the protocol's) in protocol
    # version, unless connect is false; timeout_ms nil keeps the library's
    def self.open(device_id : String, host : String, local_key : String, *, version : String = "3.3",
                  port : Int32 = 0, timeout_ms : Int32? = nil, connect : Bool = true) : Device
      Seatuya.check(LibSeatuya.tuya_new(out h, version.to_unsafe), "tuya_new #{version.inspect}")
      d = new(h)
      begin
        Seatuya.check(LibSeatuya.tuya_set_credentials(h, Seatuya.cstr(device_id), Seatuya.cstr(local_key)), "credentials")
        if t = timeout_ms
          Seatuya.check(LibSeatuya.tuya_set_timeout(h, t), "timeout")
        end
        Seatuya.check(LibSeatuya.tuya_connect(h, host.to_unsafe, port), "connect #{host}") if connect
      rescue ex
        d.close
        raise ex
      end
      d
    end

    # the same, closed when the block ends
    def self.open(device_id : String, host : String, local_key : String, *, version : String = "3.3",
                  port : Int32 = 0, timeout_ms : Int32? = nil, connect : Bool = true, &)
      d = open(device_id, host, local_key, version: version, port: port, timeout_ms: timeout_ms, connect: connect)
      begin
        yield d
      ensure
        d.close
      end
    end

    # the device [name] of seatuya.conf at path (nil: the usual place)
    def self.from_config(name : String, path : String? = nil) : Device
      id, ip, key, ver = Config.open(path) do |c|
        {c.get(name, "device_id"), c.get(name, "ip"), c.get(name, "local_key"), c.get(name, "version")}
      end
      unless id && ip && key
        raise Error.new(Reason::Inval.value, "[#{name}] lacks device_id, ip or local_key")
      end
      open(id, ip, key, version: ver || "3.3")
    end

    # the same, closed when the block ends
    def self.from_config(name : String, path : String? = nil, &)
      d = from_config(name, path)
      begin
        yield d
      ensure
        d.close
      end
    end

    def finalize
      close
    end

    # frees the device; it may be called more than once
    def close : Nil
      return if @h.null?
      LibSeatuya.tuya_set_trace(@h, nil, Pointer(Void).null)
      LibSeatuya.tuya_free(@h)
      @h = Pointer(LibSeatuya::DeviceT).null
      @trace_ctx = Pointer(Void).null
    end

    def closed? : Bool
      @h.null?
    end

    # the raw handle, for LibSeatuya's calls: the layers stay open
    def to_unsafe : Pointer(LibSeatuya::DeviceT)
      raise Error.new(Reason::State.value, "the device is closed") if @h.null?
      @h
    end

    def reconnect : Nil
      Seatuya.check(LibSeatuya.tuya_reconnect(to_unsafe), "reconnect")
    end

    def disconnect : Nil
      LibSeatuya.tuya_disconnect(to_unsafe)
    end

    def device_id : String
      (rc = LibSeatuya.tuya_device_id(to_unsafe, out p); Seatuya.got(rc, p, "device_id")) || ""
    end

    def host : String
      (rc = LibSeatuya.tuya_host(to_unsafe, out p); Seatuya.got(rc, p, "host")) || ""
    end

    # the protocol's name, "3.5"
    def protocol : String
      (rc = LibSeatuya.tuya_protocol_name(LibSeatuya.tuya_protocol(to_unsafe), out p); Seatuya.got(rc, p, "protocol")) || ""
    end

    # the session's state, a LibSeatuya constant Seatuya::Raw::TUYA_SESSION_*
    def session : Int32
      LibSeatuya.tuya_session(to_unsafe)
    end

    def connected? : Bool
      LibSeatuya.tuya_fd(to_unsafe) >= 0
    end

    def established? : Bool
      session == Raw::TUYA_SESSION_ESTABLISHED
    end

    # the data point at position i as text, nil when absent
    private def dp_str(h, i : Int32) : String?
      rc = LibSeatuya.tuya_dp_str_at(h, i, out p)
      Seatuya.got(rc, p, "dp")
    end

    private def value_at(h, i : Int32) : Value?
      case LibSeatuya.tuya_dp_type_at(h, i)
      when Raw::TUYA_VAL_BOOL   then LibSeatuya.tuya_dp_int_at(h, i) != 0
      when Raw::TUYA_VAL_INT    then LibSeatuya.tuya_dp_int_at(h, i)
      when Raw::TUYA_VAL_STR    then dp_str(h, i) || ""
      when Raw::TUYA_VAL_JSON   then Json.new(dp_str(h, i) || "")
      when Raw::TUYA_VAL_NUMBER
        s = dp_str(h, i) || ""
        (s.to_i32? || s.to_f64?) || Json.new(s)
      end
    end

    # the data points the last exchange left, by number
    def dps : Hash(Int32, Value)
      h = to_unsafe
      m = {} of Int32 => Value
      LibSeatuya.tuya_dp_count(h).times do |i|
        # false is a value: test for nil, not for truth
        v = value_at(h, i)
        m[LibSeatuya.tuya_dp_id_at(h, i).to_i32] = v unless v.nil?
      end
      m
    end

    # asks the device for its data points
    def refresh : Hash(Int32, Value)
      Seatuya.check(LibSeatuya.tuya_refresh(to_unsafe), "refresh")
      dps
    end

    # one data point's value, nil when the device has none
    def []?(dp : Int) : Value?
      h = to_unsafe
      i = LibSeatuya.tuya_dp_index(h, dp.to_u16)
      i < 0 ? nil : value_at(h, i)
    end

    # one data point's value; KeyError when the device has none
    def [](dp : Int) : Value
      v = self[dp]?
      raise KeyError.new("no data point #{dp}") if v.nil?
      v
    end

    # writes one data point
    def set(dp : Int, value : Value) : Nil
      write({dp.to_i32 => value})
    end

    # writes data points in one frame, in the order of their numbers
    def write(values : Hash(Int32, Value)) : Nil
      h = to_unsafe
      Seatuya.check(LibSeatuya.tuya_write_begin(h), "write")
      ok = false
      begin
        values.keys.sort!.each do |dp|
          rc = case v = values[dp]
               in Bool    then LibSeatuya.tuya_write_bool(h, dp.to_u16, v ? 1 : 0)
               in Int32   then LibSeatuya.tuya_write_int(h, dp.to_u16, v)
               in Float64 then LibSeatuya.tuya_write_number(h, dp.to_u16, (v.finite? ? v.to_s : "nan").to_unsafe)
               in String  then LibSeatuya.tuya_write_str(h, dp.to_u16, v.to_unsafe)
               in Json    then LibSeatuya.tuya_write_str(h, dp.to_u16, v.text.to_unsafe)
               end
          Seatuya.check(rc, "dp #{dp}")
        end
        ok = true
      ensure
        LibSeatuya.tuya_write_abort(h) unless ok
      end
      Seatuya.check(LibSeatuya.tuya_write_commit(h), "write")
    end

    # sends a heartbeat and waits for its answer
    def ping : Nil
      Seatuya.check(LibSeatuya.tuya_ping(to_unsafe), "ping")
    end

    # the last answer as the device sent it, or nil
    def status_json : String?
      rc = LibSeatuya.tuya_status_json(to_unsafe, out p)
      Seatuya.got(rc, p, "status")
    end

    # frames and bytes (the lower layers)

    # an encrypted frame for cmd (a Raw::TUYA_CMD_* value), with payload
    # (nil: the command's own)
    def frame_build(cmd : Int32, payload : String? = nil) : Bytes
      buf = Bytes.new(Raw::TUYA_MAX_FRAME)
      n = Seatuya.check(LibSeatuya.tuya_frame_build(to_unsafe, cmd, Seatuya.cstr(payload), buf.to_unsafe, buf.size), "frame_build")
      buf[0, n].dup
    end

    # decrypts a received frame and keeps its data points
    def frame_decode(frame : Bytes) : Nil
      Seatuya.check(LibSeatuya.tuya_frame_decode(to_unsafe, frame.to_unsafe, frame.size), "frame_decode")
    end

    # sends bytes as they are; how many were sent
    def send_raw(bytes : Bytes) : Int32
      Seatuya.check(LibSeatuya.tuya_send(to_unsafe, bytes.to_unsafe, bytes.size), "send_raw")
    end

    # receives one whole frame, of min_size bytes at least
    def recv_frame(min_size : Int32 = 0) : Bytes
      buf = Bytes.new(Raw::TUYA_MAX_FRAME)
      n = Seatuya.check(LibSeatuya.tuya_recv_frame(to_unsafe, buf.to_unsafe, buf.size, min_size), "recv_frame")
      buf[0, n].dup
    end

    # calls the block (sent, frame) for every frame sent or received; an
    # error in it goes no further
    def trace(&block : Bool, Bytes -> Nil) : Nil
      h = to_unsafe
      @trace_ctx = Box(Proc(Bool, Bytes, Nil)).box(block)
      LibSeatuya.tuya_set_trace(h, TRAMPOLINE, @trace_ctx)
    end

    # stops the trace
    def untrace : Nil
      LibSeatuya.tuya_set_trace(to_unsafe, nil, Pointer(Void).null)
      @trace_ctx = Pointer(Void).null
    end
  end

  # seatuya.conf (seatuya.conf(5)), or a tinytuya.json
  class Config
    @c : Pointer(LibSeatuya::ConfT)

    private def initialize(@c : Pointer(LibSeatuya::ConfT))
    end

    # the file at path (nil: the usual place); raises when it cannot be read
    def self.load(path : String? = nil, tinytuya : Bool = false) : Config
      c = Pointer(LibSeatuya::ConfT).null
      tinytuya ? LibSeatuya.tuya_conf_load_tinytuya(Seatuya.cstr(path), pointerof(c)) : LibSeatuya.tuya_conf_load(Seatuya.cstr(path), pointerof(c))
      raise Error.new(Reason::NoMem.value, "the configuration") if c.null?
      cfg = new(c)
      LibSeatuya.tuya_conf_error(c, out ep)
      if (e = Seatuya.str(ep)) && !e.empty?
        cfg.close
        raise ConfigError.new(e)
      end
      cfg
    end

    # the same, closed when the block ends
    def self.open(path : String? = nil, tinytuya : Bool = false, &)
      c = load(path, tinytuya)
      begin
        yield c
      ensure
        c.close
      end
    end

    def finalize
      close
    end

    # key in [table] (nil: tinytuya.json's top level), or nil
    def get(table : String?, key : String) : String?
      return nil if @c.null?
      rc = LibSeatuya.tuya_conf_get(@c, Seatuya.cstr(table), key.to_unsafe, out p)
      Seatuya.got(rc, p, "conf")
    end

    # frees it; it may be called more than once
    def close : Nil
      LibSeatuya.tuya_conf_free(@c) unless @c.null?
      @c = Pointer(LibSeatuya::ConfT).null
    end
  end

  # a configuration file that cannot be read
  class ConfigError < Exception
  end
end
