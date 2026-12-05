# F# binding for libseatuya

.NET 8 or later (F# is part of the SDK), with libseatuya installed
(`make install`), or `SEATUYA_LIB` set to its path.  The F# binding is
an idiomatic layer over the C# binding (`../csharp`), whose raw layer
`SeatuyaFFI` (`[LibraryImport]`, made by `tools/genapi` from
`api/seatuya.api`) it uses as it is: there is no second raw layer to keep
in step.  `Seatuya.FSharp.fsproj` references `../csharp/Seatuya.csproj`.

- **`Seatuya.FSharp.Tuya` (`Seatuya.fs`), the idiomatic layer**, by hand:
  a data point's value is the union `Value` (`Bool`, `Int`, `Number`,
  `Str`, `Json`), the data points are a `Map<int, Value>`, a device is
  the C# `Seatuya.Device` (an `IDisposable`: `use` frees it), and the
  calls are functions taking the device first.
- **`Seatuya.SeatuyaFFI`, the raw layer**: every call under its C name,
  for anything the idiomatic layer does not cover (see the C# README).

## Usage

```fsharp
open Seatuya.FSharp

use d = Tuya.openDevice deviceId "192.168.1.50" localKey "3.5"
let dps = Tuya.refresh d                               // map [1, Bool true; 2, Int 450]
Tuya.set d 1 (Tuya.Bool true)                          // one data point
Tuya.write d [ 1, Tuya.Bool true; 2, Tuya.Int 500 ]    // several, in one frame
use k = Tuya.fromConfig "sousvide"                     // from seatuya.conf
```

A failed call raises `Seatuya.SeatuyaException`; the active pattern
`Tuya.SeatuyaError (code, message)` matches it, `code` the `TUYA_ERR_*`
status.  `Tuya.openWith { Tuya.defaultOptions with TimeoutMs = 500 } ...`
opens with options.  `Tuya.tryGet d dp` is a `Value option`.  The lower
layers stay open: `frameBuild`, `sendRaw`, `recvFrame`, `frameDecode` and
`trace` on the same device, and `Tuya.handle d` for any call of
`SeatuyaFFI`.

`Example.fs` (`dotnet run`) is a read-only session: it opens the device
`[sousvide]` of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_fsharp.fs`, run by `make check` when `dotnet` is
installed: the C# binding and this layer are built with every warning an
error, the example with them, and the binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), the handshake through the raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
