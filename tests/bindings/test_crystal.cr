# test_crystal.cr -- the Crystal binding (bindings/crystal) against
# tests/fakedev: the scenario every binding's test follows.  Compiled by
# tests/bindings.sh with the binding (warnings are errors) and run with
# FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
# licence: see COPYING.
require "seatuya"

KEY = "0123456789abcdef"
DEV = "bfa1b2c3d4e5f60718293a"
TMP = ENV["TMPDIR_BIND"]? || "."

failed = 0

def check(name : String, got, want)
  if got == want
    puts "PASS: #{name}"
    true
  else
    puts "FAIL: #{name}: got [#{got.inspect}], want [#{want.inspect}]"
    false
  end
end

macro ck(name, got, want)
  failed += 1 unless check({{name}}, {{got}}, {{want}})
end

# data points as "1=false 2=-5 3=hello 4=2.5"
def show(m : Hash(Int32, Seatuya::Value)) : String
  m.keys.sort!.map { |k| "#{k}=#{m[k]}" }.join(" ")
end

# a fakedev, started and ready
def fake(v : String, log : String) : Process
  p = Process.new(ENV["FAKEDEV"], ["-v", v, "-k", KEY, "-i", DEV, "-l", log, "-t", "60",
                                   "-s", %({"1":false,"2":-5,"3":"hello","4":2.5})],
    output: Process::Redirect::Pipe)
  p.output.gets # "ready"
  p
end

def stop(p : Process)
  p.terminate
  p.wait
end

def controls(log : String) : String
  File.read_lines(log).compact_map { |l| (i = l.index(" CONTROL ")) ? l[(i + 1)..].strip : nil }.join("|")
end

# opening DEV in v: the reason it failed, or nil
def open_reason(v : String) : Seatuya::Reason?
  Seatuya::Device.open(DEV, "127.0.0.1", KEY, version: v, timeout_ms: 500) { }
  nil
rescue e : Seatuya::Error
  e.reason
end

ck "version", Seatuya.version, "0.2.0"
ck "enum", "#{Seatuya::Raw::TUYA_ERR_TIMEOUT}#{Seatuya::Raw::TUYA_PROTO_V35}", "-63"
ck "errstr", Seatuya.errstr(Seatuya::Raw::TUYA_ERR_TIMEOUT), "timed out"
ck "a bad version", open_reason("9.9"), Seatuya::Reason::Inval

["3.3", "3.5"].each do |v|
  log = "#{TMP}/fake-crystal-#{v}.log"
  ck "#{v} refused", open_reason(v), Seatuya::Reason::Connect
  f = fake(v, log)
  d = Seatuya::Device.open(DEV, "127.0.0.1", KEY, version: v)
  seen = [] of String
  ck "#{v} established", d.established?, true
  ck "#{v} device_id", d.device_id, DEV
  ck "#{v} protocol", d.protocol, v
  ck "#{v} refresh", show(d.refresh), "1=false 2=-5 3=hello 4=2.5"
  ck "#{v} get 3", d[3], "hello"
  ck "#{v} absent", d[99]?, nil
  d.set(1, true)
  d.write({3 => "world", 2 => 450})
  ck "#{v} after the writes", show(d.refresh), "1=true 2=450 3=world 4=2.5"
  d.trace { |sent, frame| seen << "#{sent ? "out" : "in"}#{frame.size > 20 ? " frame" : ""}" }
  d.ping
  d.untrace
  ck "#{v} trace: the heartbeat out, its answer in", seen.join(","), "out frame,in frame"
  d.send_raw(d.frame_build(Seatuya::Raw::TUYA_CMD_DP_QUERY))
  d.frame_decode(d.recv_frame(30))
  ck "#{v} frames by hand", d[3], "world"
  ck "#{v} status_json", d.status_json.try(&.includes?(%("world"))), true
  # the last two writes the device is to receive
  d.set(1, false)
  d.set(2, 7)
  d.close
  d.close
  ck "#{v} closed", (begin; d.ping; nil; rescue e : Seatuya::Error; e.reason; end), Seatuya::Reason::State
  stop f
  ck "#{v} the device received", controls(log),
    %(CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7)
end

# the handshake a step at a time, through the raw layer
begin
  f = fake("3.5", "#{TMP}/fake-crystal-hs.log")
  ck "hs new", LibSeatuya.tuya_new(out h, "3.5"), 0
  buf = Bytes.new(4096)
  ck "hs credentials", LibSeatuya.tuya_set_credentials(h, DEV, KEY), 0
  ck "hs connect_tcp", LibSeatuya.tuya_connect_tcp(h, "127.0.0.1", 0), 0
  ck "hs session_begin", LibSeatuya.tuya_session_begin(h), 0
  n = LibSeatuya.tuya_recv_frame(h, buf, buf.size, 0)
  ck "hs answer", n > 0, true
  ck "hs session_end", LibSeatuya.tuya_session_end(h, buf, Math.max(n, 0)), 0
  ck "hs established", LibSeatuya.tuya_session(h), Seatuya::Raw::TUYA_SESSION_ESTABLISHED
  LibSeatuya.tuya_free(h)
  stop f
end

# seatuya.conf
conf = "#{TMP}/seatuya-crystal.conf"
File.write(conf, %([kitchen]\ndevice_id = "#{DEV}"\nlocal_key = "#{KEY}"\nip = "127.0.0.1"\nversion = "3.3"\n))
f = fake("3.3", "#{TMP}/fake-crystal-conf.log")
Seatuya::Device.from_config("kitchen", conf) do |d|
  ck "conf: from_config", d.refresh[3], "hello"
end
stop f
c = Seatuya::Config.load(conf)
ck "conf: get", c.get("kitchen", "version"), "3.3"
ck "conf: absent key", c.get("kitchen", "nothing"), nil
c.close
c.close
ck "conf: closed", c.get("kitchen", "version"), nil
ck "conf: absent file", (begin; Seatuya::Config.load("#{TMP}/absent.conf"); :loaded; rescue Seatuya::ConfigError; :raised; end), :raised

puts "#{failed} failed"
exit(failed == 0 ? 0 : 1)
