# Perl binding for libseatuya

Perl 5.14 or later with FFI::Platypus 2 (`cpanm FFI::Platypus`, or
Debian's `libffi-platypus-perl`), and libseatuya installed; set
`SEATUYA_LIB` to use another copy.  Two modules, both on `@INC`:

- **`SeatuyaFFI.pm`, the raw layer**: every call of the C library.
  `SeatuyaFFI::c_tuya_new` is the bare C function, with C's arguments;
  `SeatuyaFFI::tuya_new` is its wrapper.  Every constant is a constant
  (`SeatuyaFFI::TUYA_PROTO_V35`), and each enum also a hash
  (`$SeatuyaFFI::Protocol{V35}`).  It is made by `tools/genapi` from
  `api/seatuya.api` (`make api`), and `make check` fails when it differs
  from what the description makes.  A wrapper returns an out argument
  after the result, in a list (`my ($rc, $dev) =
  SeatuyaFFI::tuya_new(SeatuyaFFI::TUYA_PROTO_V35)`); bytes are a string;
  a buffer the call fills is given by its size and returned as a string;
  an array is an array reference; a string the caller must free is copied
  and freed for you; the trace callback is a code reference, kept while it
  is set.
- **`Seatuya.pm`**: v1's functions and constants, kept, and the
  idiomatic layer, `Seatuya::Device`, `Seatuya::Config` and
  `Seatuya::Error` (POD in the module).

## Usage

```perl
use Seatuya;

my $d = Seatuya::Device->open($device_id, '192.168.1.50', $local_key, '3.5');
my $dps = $d->refresh;                 # { 1 => true, 2 => 450, 3 => 'hello' }
$d->set(1 => Seatuya::true);           # one data point
$d->write({ 1 => Seatuya::true, 2 => 500 });   # several, in one frame
$d->close;                             # or let it go out of scope

my $k = Seatuya::Device->from_config('sousvide');   # from seatuya.conf
```

A failed call dies with a `Seatuya::Error`, whose `code` is the
`TUYA_ERR_*` status (it stringifies to the message).  Perl has no
booleans of its own, so a data point that is one comes back as
`Seatuya::true` or `Seatuya::false` (JSON::PP's), and `write` takes
those, `\1` or `\0` for a boolean; an integer is written as one, any other
number as a number, anything else as a string; a JSON value comes back
decoded.  `write` sends the data points in the order of their numbers.
The lower layers stay open: `frame_build`, `send_raw`, `recv_frame`,
`frame_decode` and `trace(sub { my ($sent, $frame) = @_; ... })` on the
same device, and `$d->handle` for any call of `SeatuyaFFI`.

v1's functions (`Seatuya::create`, `status`, `turn_on`, `set_value`,
`destroy` and the rest), its constants and its C functions
`Seatuya::tuya_*` (with C's arguments) keep their names and work as they
did; their C calls are deprecated, and seatuya(3) says what replaces
each.  Two things changed: the strings they return are now freed (they
leaked), so `Seatuya::tuya_free_string` does nothing; and
`build_message`, `receive_frame` and `decode_message`, which passed a
Perl string where C wanted a pointer, now work.  `example.pl` is a
read-only session.

## Tests

`tests/bindings/test_perl.pl`, run by `make check` when Perl and
FFI::Platypus 2 are installed: every file must compile with `perl -cw`
cleanly, then the test drives both layers, v1's functions and its C
functions against the pretend device `tests/fakedev`, in protocols 3.3
and 3.5.
