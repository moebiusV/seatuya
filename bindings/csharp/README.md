# C# / .NET binding for libseatuya

.NET 8 or later, with libseatuya installed (`make install`), or
`SEATUYA_LIB` set to its path.  Everything is in the namespace `Seatuya`,
in two layers:

- **`SeatuyaFFI` (`SeatuyaFFI.g.cs`), the raw layer**: every call of the C
  library as a static method under its C name, through `[LibraryImport]`
  over blittable types only, so nothing is marshalled behind your back (a
  C `bool` is read as the one byte it is).  It is made by `tools/genapi`
  from `api/seatuya.api` (`make api`), and `make check` fails when it
  differs from what the description makes.  A handle is an `nint`; a
  string is a `string?` (UTF-8), and one the caller must free is copied
  and freed for you; an out argument is an `out` parameter
  (`SeatuyaFFI.tuya_new(out nint dev, SeatuyaFFI.TUYA_PROTO_V35)`); bytes
  are a `ReadOnlySpan<byte>`; a buffer the call fills is a `Span<byte>`
  whose length is its capacity; the trace callback is the delegate
  `SeatuyaFFI.TraceFn`.  Each C enum is also a C# enum inside SeatuyaFFI
  (`SeatuyaFFI.Err.ErrTimeout`).
- **`Device`, `Config` and `SeatuyaException` (`Device.cs`), the idiomatic
  layer**, by hand; and **v1's names (`Seatuya.cs`)**: `SeatuyaApi`,
  `TuyaDevice`, `TuyaCommand`, `TuyaProtocol`, `SessionState`,
  `SocketState`, as they were.

## Usage

```csharp
using Seatuya;

using var d = new Device(deviceId, "192.168.1.50", localKey, "3.5");
foreach (var (dp, value) in d.Refresh())
    Console.WriteLine($"dp {dp}: {value}");
d[1] = true;                                                       // one data point
d.Write(new Dictionary<int, object?> { [1] = true, [2] = 500 });   // several, in one frame

using var k = Device.FromConfig("sousvide");                       // from seatuya.conf
```

A failed call throws `SeatuyaException`, whose `Code` is the `TUYA_ERR_*`
status.  The lower layers stay open: `FrameBuild`, `SendRaw`, `RecvFrame`,
`FrameDecode` and `Trace((sent, frame) => ...)` on the same device, and
`Handle` for any call of `SeatuyaFFI`.

v1's `SeatuyaApi` (`Create`, `Status`, `TurnOn`, `SetValueInt`, ...) works
as it did, over SeatuyaFFI; it is deprecated with the C calls under it,
and seatuya(3) says what replaces each.  Under v1's `[DllImport]`, its
bools were read as 4-byte Win32 BOOLs where the library gives one byte;
that is fixed.

## Build and run

`dotnet run` runs `Example.cs`, a read-only session (set `TUYA_DEVICE_ID`,
`TUYA_IP`, `TUYA_LOCAL_KEY` and `TUYA_VERSION`, or `TUYA_CONF_NAME`);
`dotnet pack` makes a NuGet package.  The project needs
`AllowUnsafeBlocks`, as `Seatuya.csproj` sets.

## Tests

`tests/bindings/TestCSharp.cs`, run by `make check` when the .NET SDK is
installed, is built with the binding (warnings are errors) and drives the
raw layer, `Device` and v1's `SeatuyaApi` against the pretend device
`tests/fakedev` in protocols 3.3 and 3.5.
