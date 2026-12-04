# Ruby binding for libseatuya

Ruby 3.0 or later with the `ffi` gem (`gem install ffi`), and libseatuya
installed (`make install`), or `SEATUYA_LIB` set to its path.  Two layers,
both in this directory:

- **`seatuya_ffi.rb`, the raw layer** (module `SeatuyaFFI`): every call of
  the C library under its C name (`c_NAME` is the bare C function).  It is
  made by `tools/genapi` from `api/seatuya.api` (`make api`), and `make
  check` fails when it differs from what the description makes.  An out
  argument is returned (`rc, dev = SeatuyaFFI.tuya_new(SeatuyaFFI::TUYA_PROTO_V35)`),
  bytes go as one String, a buffer the call fills is given by its size and
  returned as a binary String, and a string the caller must free is copied
  and freed for you.
- **`seatuya.rb`, the idiomatic layer** (module `Seatuya`), by hand.

## Usage

```ruby
require_relative 'seatuya'

Seatuya::Device.open(device_id, '192.168.1.50', local_key, '3.5') do |d|
  p d.refresh                    # {1=>true, 2=>450, 3=>"hello"}
  d[1] = true                    # one data point
  d.write(1 => true, 2 => 500)   # several, in one frame
end

d = Seatuya::Device.from_config('sousvide')   # from seatuya.conf
```

A failed call raises `Seatuya::Error`; its `code` is the `TUYA_ERR_*`
status.  The lower layers stay open: `frame_build`, `send_raw`,
`recv_frame`, `frame_decode` and `trace { |sent, frame| ... }` on the same
device, and `handle` for any call of `SeatuyaFFI`.

v1's module functions (`Seatuya.create`, `status`, `turn_on`, `set_value`,
`destroy` and the rest) work as they did, and the strings they return are
now freed; they are deprecated with the C calls under them, and seatuya(3)
says what replaces each.

## Tests

`tests/bindings/test_ruby.rb`, run by `make check` when Ruby and the ffi
gem are installed, drives both layers against the pretend device
`tests/fakedev` in protocols 3.3 and 3.5, and counts that every string the
library hands over is freed exactly once.
