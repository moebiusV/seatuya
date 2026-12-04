# test_ruby.rb -- the Ruby binding (bindings/ruby) against tests/fakedev:
# the scenario every binding's test follows.  Run by tests/bindings.sh,
# with SEATUYA_LIB, BINDINGS, FAKEDEV and TMPDIR_BIND set.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
require File.join(ENV.fetch('BINDINGS'), 'ruby', 'seatuya')

KEY = '0123456789abcdef'.freeze
DEV = 'bfa1b2c3d4e5f60718293a'.freeze
TMP = ENV.fetch('TMPDIR_BIND', '.')
$failed = 0

def check(name, got, want)
  if got == want
    puts "PASS: #{name}"
  else
    puts "FAIL: #{name}: got #{got.inspect}, want #{want.inspect}"
    $failed += 1
  end
end

# every string the library gives the caller to free is freed once: count
FREES = []
orig = SeatuyaFFI.method(:c_tuya_free_string)
SeatuyaFFI.define_singleton_method(:c_tuya_free_string) do |p|
  FREES << p.address
  orig.call(p)
end

def fake(version, log)
  io = IO.popen([ENV.fetch('FAKEDEV'), '-v', version, '-k', KEY, '-i', DEV, '-l', log, '-t', '60',
                 '-s', '{"1":false,"2":-5,"3":"hello","4":2.5}'])
  io.gets # "ready"
  io
end

def stop(io)
  Process.kill('TERM', io.pid)
  io.close
end

def controls(log)
  File.readlines(log).select { |l| l.include?(' CONTROL ') }.map { |l| l.split(' ', 2)[1].strip }
end

check('version', Seatuya.version, '0.2.0')
check('enum', [Seatuya::Err[:ERR_TIMEOUT], SeatuyaFFI::Protocol[:V35]], [-6, 3])
begin
  Seatuya::Device.new(DEV, '127.0.0.1', KEY, '9.9')
  check('a bad version raises', false, true)
rescue Seatuya::Error => e
  check('a bad version raises', e.code, SeatuyaFFI::TUYA_ERR_INVAL)
end

%w[3.3 3.5].each do |v|
  log = File.join(TMP, "fake-ruby-#{v}.log")
  begin
    Seatuya::Device.new(DEV, '127.0.0.1', KEY, v)
    check("#{v} refused", false, true)
  rescue Seatuya::Error => e
    check("#{v} refused", e.code, SeatuyaFFI::TUYA_ERR_CONNECT)
  end

  f = fake(v, log)
  Seatuya::Device.open(DEV, '127.0.0.1', KEY, v) do |d|
    check("#{v} established", d.established?, true)
    check("#{v} device_id", d.device_id, DEV)
    check("#{v} refresh", d.refresh, { 1 => false, 2 => -5, 3 => 'hello', 4 => 2.5 })
    check("#{v} [3]", d[3], 'hello')
    d[1] = true
    d.write(2 => 450, 3 => 'world')
    check("#{v} after the writes", d.refresh, { 1 => true, 2 => 450, 3 => 'world', 4 => 2.5 })
    seen = []
    d.trace { |sent, frame| seen << [sent, frame.bytesize > 20] }
    d.ping
    d.trace
    check("#{v} trace: the heartbeat out, its answer in", seen, [[true, true], [false, true]])
    d.send_raw(d.frame_build(SeatuyaFFI::TUYA_CMD_DP_QUERY))
    d.frame_decode(d.recv_frame(30))
    check("#{v} frames by hand", d[3], 'world')
  end

  # v1's module functions, on the same fake
  dev = Seatuya.create(DEV, '127.0.0.1', KEY, v)
  check("#{v} v1 create", dev.nil?, false)
  before = FREES.size
  check("#{v} v1 status", Seatuya.status(dev).to_s.include?('"world"'), true)
  Seatuya.turn_off(dev, 1)
  Seatuya.set_value(dev, 2, 7)
  check("#{v} v1 strings freed once each", FREES.size - before, 3)
  Seatuya.destroy(dev)
  stop(f)
  check("#{v} the device received", controls(log),
        ['CONTROL 1=true', 'CONTROL 2=450 3="world"', 'CONTROL 1=false', 'CONTROL 2=7'])
end

# the handshake a step at a time, through the raw layer
f = fake('3.5', File.join(TMP, 'fake-ruby-hs.log'))
rc, h = SeatuyaFFI.tuya_new(SeatuyaFFI::TUYA_PROTO_V35)
SeatuyaFFI.tuya_set_credentials(h, DEV, KEY)
check('hs connect_tcp', SeatuyaFFI.tuya_connect_tcp(h, '127.0.0.1', 0), 0)
check('hs session_begin', SeatuyaFFI.tuya_session_begin(h), 0)
n, frame = SeatuyaFFI.tuya_recv_frame(h, 4096, 0)
check('hs answer', n.positive?, true)
check('hs session_end', SeatuyaFFI.tuya_session_end(h, frame), 0)
check('hs established', SeatuyaFFI.tuya_session(h), SeatuyaFFI::TUYA_SESSION_ESTABLISHED)
SeatuyaFFI.tuya_free(h)
stop(f)

# seatuya.conf
conf = File.join(TMP, 'seatuya-ruby.conf')
File.write(conf, "[kitchen]\ndevice_id = \"#{DEV}\"\nlocal_key = \"#{KEY}\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n")
f = fake('3.3', File.join(TMP, 'fake-ruby-conf.log'))
d = Seatuya::Device.from_config('kitchen', conf)
check('conf: from_config', d.refresh[3], 'hello')
d.close
stop(f)
begin
  Seatuya::Config.new(File.join(TMP, 'absent.conf'))
  check('conf: absent', false, true)
rescue IOError
  check('conf: absent', true, true)
end

puts "#{$failed} failed"
exit($failed.zero? ? 0 : 1)
