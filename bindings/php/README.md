# PHP binding for libseatuya

PHP 8.1 or later with the FFI extension (`php -m | grep FFI`), and
libseatuya installed; set `SEATUYA_LIB` to use another copy.  FFI must be
enabled: on the command line `ffi.enable` is `preload` by default, which
allows it; on a server set `ffi.enable=1`, or preload the binding.
Composer: `composer.json` here (`seatuya/seatuya`).  Three files:

- **`SeatuyaFFI.php`, the raw layer**: every call of the C library as a
  static method of `SeatuyaFFI` under its C name, its C declarations for
  `FFI::cdef()`, every constant (`SeatuyaFFI::TUYA_PROTO_V35`), and each
  enum as a backed enum too (`SeatuyaFFI\Protocol::V35`).  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  A handle is an
  `FFI\CData`; strings are PHP strings, and one the caller must free is
  copied and freed for you; bytes are a string; an out argument is
  returned after the result (`[$rc, $dev] = SeatuyaFFI::tuya_new(...)`);
  a buffer the call fills is given by its size and returned as a string;
  the trace callback is any PHP callable.
- **`Device.php`, the idiomatic layer**, by hand: `Seatuya\Device`,
  `Seatuya\Config`, `Seatuya\SeatuyaException`.
- **`Seatuya.php`**: v1's static class `Seatuya`, kept.

## Usage

```php
require_once 'Device.php';

$d = Seatuya\Device::open($deviceId, '192.168.1.50', $localKey, '3.5');
$dps = $d->refresh();                 // [1 => true, 2 => 450, 3 => 'hello']
$d[1] = true;                         // one data point
$d->write([1 => true, 2 => 500]);     // several, in one frame
$d->close();                          // or let it go out of scope

$k = Seatuya\Device::fromConfig('sousvide');   // from seatuya.conf
```

A failed call throws a `Seatuya\SeatuyaException`, whose `getCode()` is
the `TUYA_ERR_*` status.  The lower layers stay open: `frameBuild`,
`sendRaw`, `recvFrame`, `frameDecode` and `trace(fn (bool $sent, string
$frame) => ...)` on the same device, and `handle()` for any call of
`SeatuyaFFI`.

v1's static class (`Seatuya::create`, `status`, `turnOn`, `setValue`,
`destroy` and the rest) keeps its names and constants and works as it
did; its calls are deprecated with the C calls under them, and seatuya(3)
says what replaces each.  The strings it returns are now freed (a
`char *` result came back as a pointer before, and `tuya_free_string` was
given a copy).  `example.php` is a read-only session.

## Tests

`tests/bindings/test_php.php`, run by `make check` when PHP and its FFI
extension are installed: every file must pass `php -l`, then the test
drives both layers and v1's class against the pretend device
`tests/fakedev` in protocols 3.3 and 3.5.
