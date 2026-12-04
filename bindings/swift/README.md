# Swift binding for libseatuya

Swift 5.9 or later (it builds clean in language modes 5 and 6), on Linux
or macOS, with libseatuya installed: the header as `<seatuya/seatuya.h>`
and the library as `-lseatuya`.  Elsewhere, pass the places:
`swift build -Xcc -I/opt/seatuya/include -Xlinker -L/opt/seatuya/lib`.
The package (`Package.swift`) has two targets:

- **`CSeatuya`**: the C module, a module map of the installed header, so
  the C types Swift sees are the header's own.  `CSeatuya/shim.h` is made
  by `tools/genapi`.  A call that has an enum's name (`tuya_protocol`) is
  hidden in Swift by the enum's type, so shim.h gives it a Swift name,
  `tuya_protocol_of`.
- **`Seatuya`**, the library:
  - `Seatuya/SeatuyaFFI.swift`, the raw layer, made by `tools/genapi`
    from `api/seatuya.api` (`make api`; `make check` fails when it differs
    from what the description makes).  Every C call is a static function
    of `SeatuyaFFI` under its C name.  An out argument is returned in a
    tuple after the result (`let (rc, dev) = SeatuyaFFI.tuya_new(...)`);
    bytes are `[UInt8]`; a buffer the call fills is given by its size and
    returned as `[UInt8]`; an enum is its `Int32` value; a string the
    caller must free is copied and freed for you; the trace callback is a
    closure.  Every constant is a `static let`
    (`SeatuyaFFI.TUYA_PROTO_V35`), and each enum is also a Swift enum
    (`SeatuyaFFI.ProtocolEnum.v35`, with `Enum` after a name Swift keeps
    for itself, as the Go binding does).
  - `Seatuya/Device.swift`, the idiomatic layer, by hand: `Device`,
    `Config`, `SeatuyaError`, `DPValue`.
  - `Seatuya/Seatuya.swift`: v1's `Seatuya` functions, `Command`,
    `Protocol_`, `DEFAULT_PORT` and `BUFSIZE`, kept.

## Usage

```swift
import Seatuya

let d = try Device(deviceId: id, host: "192.168.1.50", localKey: key, version: "3.5")
let dps = try d.refresh()          // [1: .bool(true), 2: .int(450), 3: .string("hello")]
try d.set(1, true)                 // one data point
try d.write([1: true, 2: 500])     // several, in one frame
d.close()                          // or let it go

let k = try Device.fromConfig("sousvide")   // from seatuya.conf
```

A failed call throws a `SeatuyaError`, whose `code` is the `TUYA_ERR_*`
status (`err` gives it as `SeatuyaFFI.Err`).  The lower layers stay open:
`frameBuild`, `sendRaw`, `recvFrame`, `frameDecode` and `trace { sent,
frame in ... }` on the same device, and `handle` for any call of
`SeatuyaFFI`.

v1's functions (`Seatuya.create`, `status`, `turnOn`, `setValue`,
`destroy` and the rest) keep their names and work as they did; they are
marked deprecated with the C calls under them, and seatuya(3) says what
replaces each.  Two things changed:
- they no longer `dlopen` the library at run time (and `SEATUYA_LIB` is
  not read): the module links it, as any Swift package links a C library;
- `setValue` sends an `Int` as a number (v1 matched only `Int32`, so a
  plain integer went as a string).

v1's file moved from `seatuya.swift` to `Seatuya/Seatuya.swift`, where
the package needs it.  `example.swift` is a read-only session, built with
the package's sources.

## Tests

`tests/bindings/test_swift.swift`, run by `make check` when Swift is
installed:
- the library must build with no warning in language modes 5 and 6;
- `swift build` must build the package;
- then the test drives both layers and v1's functions against the
  pretend device `tests/fakedev`, in protocols 3.3 and 3.5.
