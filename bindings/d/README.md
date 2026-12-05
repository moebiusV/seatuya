# D binding for libseatuya

A D compiler (LDC 1.40 tested; DMD and GDC take the same sources) and
libseatuya installed; nothing else.  Compile the two modules with the
program, or use `dub.json` (a source library linking `-lseatuya`):

```sh
ldc2 -I/path/to/bindings/d main.d /path/to/bindings/d/seatuya/*.d -L-lseatuya
```

- **`seatuya.ffi`, the raw layer** (`seatuya/ffi.d`): every call of the
  C library, `extern(C) nothrow @nogc`, with the C types as D spells them
  (`const(char)*`, `ushort` for `uint16_t`, `ubyte*` for bytes), each
  handle a pointer to an opaque struct, each enum `int` with its members
  as constants (`TUYA_PROTO_V35`; C's enum tags have a namespace of their
  own, so `enum tuya_protocol` would clash in D with `tuya_protocol()`).
  An argument whose C name is a D keyword gets a trailing underscore
  (`version_`).  It is made by `tools/genapi` from `api/seatuya.api`
  (`make api`), and `make check` fails when it differs from what the
  description makes.  Nothing is converted or freed for you.
- **`seatuya`, the idiomatic layer** (`seatuya/package.d`, by hand): the
  structs `Device` and `Config`, which cannot be copied and free
  themselves at the end of their scope (or on `close`); `Value`, a
  `SumType` of `bool`, `int`, `double`, `string` and `Json`; the data
  points as a `Value[int]`; `SeatuyaException`.

## Usage

```d
import seatuya;

auto d = Device.open(deviceId, "192.168.1.50", localKey, "3.5");
auto dps = d.refresh();                         // Value[int]
d.set(1, true);                                 // one data point
d.write([1: Value(true), 2: Value(500)]);       // several, in one frame
auto k = Device.fromConfig("sousvide");         // from seatuya.conf
```

A failed call throws `SeatuyaException`, whose `code` is the `TUYA_ERR_*`
status.  `Device.open` takes a port, a timeout and whether to connect
after the version.  `d.get(dp)` is a `Nullable!Value`; `text(v)` shows a
value.  The lower layers stay open: `frameBuild`, `sendRaw`,
`recvFrame`, `frameDecode` and `trace` (a delegate `(bool sent,
const(ubyte)[] frame)`) on the same device, and `d.handle` for any call
of `seatuya.ffi`.

`example.d` is a read-only session: it opens the device `[sousvide]` of
seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_d.d`, run by `make check` when `ldc2` is installed:
the modules, the test and the example are compiled with warnings and
deprecations as errors, and the binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), the handshake through the raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
