# Crystal binding for libseatuya

Crystal 1.0 or later and libseatuya installed.  Two files:

- `src/seatuya/lib.cr`: the raw layer, `lib LibSeatuya`, generated from
  `api/seatuya.api` by `tools/genapi` (do not edit it; `make api` remakes
  it).  Every call of libseatuya is a `fun`, with the C types as Crystal
  spells them (a string is `UInt8*`, a handle a pointer to an opaque
  type), and every constant and enum member a constant of
  `Seatuya::Raw`, `Seatuya::Raw::TUYA_ERR_TIMEOUT`.
- `src/seatuya.cr`: the idiomatic layer, by hand: `require "seatuya"`.

Put `src` on the library path (`CRYSTAL_PATH`, or a `shard.yml`
dependency) and link with `-lseatuya`:

```sh
crystal build program.cr --link-flags "-L/usr/local/lib -Wl,-rpath,/usr/local/lib"
```

## Usage

```crystal
require "seatuya"

Seatuya::Device.open(device_id, "192.168.1.50", local_key, version: "3.5") do |d|
  d.refresh                       # {1 => true, 2 => 450, 3 => "hello"}
  d.set(1, true)                  # one data point
  d.write({1 => true, 2 => 500})  # several, in one frame
  d.trace { |sent, frame| puts "#{sent} #{frame.size}" }
end

Seatuya::Device.from_config("sousvide") { |d| d[102]? }   # from seatuya.conf
```

A failed call raises `Seatuya::Error`, whose `#reason` is a
`Seatuya::Reason` (`Timeout`, `Connect`, `State` ...) and `#code` the
`TUYA_ERR_*` status.  A value is a `Bool`, `Int32`, `Float64`, `String`
or `Seatuya::Json` (an object or array, as its text).  The block form of
`.open` closes the device when it ends, `#close` does so at once, and
the garbage collector frees one that was forgotten.  The lower layers
stay open: `#frame_build`, `#send_raw`, `#recv_frame`, `#frame_decode`,
and `#to_unsafe` for the handle, to pass to any call of `LibSeatuya`.
`Seatuya::Config` reads seatuya.conf, or a tinytuya.json with
`tinytuya: true`.

`example.cr` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_crystal.cr`, run by `make check` when `crystal` is
installed: the binding is compiled with `--warnings all
--error-on-warnings` and driven against `tests/fakedev` in protocols 3.3
and 3.5 (the scenario every binding's test follows), through the raw
layer's handshake, and with seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
