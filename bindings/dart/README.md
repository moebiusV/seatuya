# Dart binding for libseatuya

Dart 3.1 or later and libseatuya installed; set `SEATUYA_LIB` to use
another copy.  It uses `dart:ffi` alone (no `package:ffi`), so `dart pub
get` fetches nothing.  A package, `seatuya`, with two libraries:

- **`lib/seatuya_ffi.dart`, the raw layer**: every call of the C library.
  `c_tuya_new` is the bare C function, with its native types;
  `tuya_new` is its wrapper.  Every constant is a constant
  (`TUYA_PROTO_V35`), and each enum also a class of constants
  (`TuyaProtocol.V35`); handles are typed (`Pointer<TuyaDevice>`).  It is
  made by `tools/genapi` from `api/seatuya.api` (`make api`), and `make
  check` fails when it differs from what the description makes.  A
  wrapper returns an out argument after the result, in a record
  (`final (rc, dev) = tuya_new(TUYA_PROTO_V35);`); bytes are a
  `Uint8List`; a buffer the call fills is given by its size (an optional
  last argument, 4096 by default) and returned as a `Uint8List`; an array
  is a `List<int>`; a string the caller must free is copied and freed for
  you; the trace callback is a Dart function, kept while it is set.
- **`lib/seatuya.dart`**: v1's functions and constants, kept, and the
  idiomatic layer, `Device`, `Config` and `SeatuyaException`; it exports
  the raw layer too.

## Usage

```dart
import 'package:seatuya/seatuya.dart';

final d = Device.open(deviceId, '192.168.1.50', localKey, '3.5');
final dps = d.refresh();            // {1: true, 2: 450, 3: 'hello'}
d[1] = true;                        // one data point (or d.set(1, true))
d.write({1: true, 2: 500});         // several, in one frame
d.close();                          // or let it be collected

final k = Device.fromConfig('sousvide');   // from seatuya.conf
```

A failed call throws a `SeatuyaException`, whose `code` is the
`TUYA_ERR_*` status.  `write` sends the data points in the order of their
numbers: a `bool`, an `int`, a `double` and a `String` as themselves,
anything else as its JSON; a data point that is an object or array comes
back decoded.  A `Device` not closed is freed when it is collected (a
`NativeFinalizer`).  The lower layers stay open: `frameBuild`, `sendRaw`,
`recvFrame`, `frameDecode` and `trace((sent, frame) { ... })` on the same
device, and `d.handle` for any call of `seatuya_ffi.dart`.

v1's functions (`create`, `status`, `turnOn`, `setValue`, `destroy` and
the rest) and constants (`Command`, `Proto`, `defaultPort` and the rest)
keep their names; their C calls are deprecated, and seatuya(3) says what
replaces each.  v1's file did not compile (it used `package:ffi` without
importing it); it now does, and `seatuya.dart` where v1 had it exports the
library, so `import 'seatuya.dart'` still works.  `example.dart` is a
read-only session.

## Tests

`tests/bindings/test_dart.dart`, run by `make check` when Dart is
installed: the package is analysed with `dart analyze --fatal-infos`,
then the test drives both layers and v1's functions against the pretend
device `tests/fakedev`, in protocols 3.3 and 3.5.
