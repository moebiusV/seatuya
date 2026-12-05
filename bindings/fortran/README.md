# Fortran binding for libseatuya

A Fortran 2008 compiler (tested with gfortran 14 and 15) and libseatuya
installed; nothing else: the raw layer is Fortran over `iso_c_binding`,
no C.  Compile the two modules with the program that uses them:

```sh
gfortran seatuya_ffi.f90 seatuya.f90 main.f90 -o main -lseatuya
```

- **`seatuya_ffi`, the raw layer** (`seatuya_ffi.f90`): every call of the
  C library under its C name, as a wrapper over a private `bind(C)`
  interface, and every constant and enum member as an integer parameter
  (`TUYA_PROTO_V35`).  It is made by `tools/genapi` from
  `api/seatuya.api` (`make api`), and `make check` fails when it differs
  from what the description makes.  A string argument is
  `character(len=*)`, `""` passed as NULL; a string result is an
  allocatable `character`, `""` for NULL; an out argument is an
  `intent(out)` dummy (`rc = tuya_new(h, "3.5")`); bytes are an
  `integer(c_int8_t)` array, and a buffer the call fills is such an array
  given whole, its size the capacity; a data point's number is a default
  integer from 0 to 65535 (Fortran has no unsigned type); a `bool` is a
  `logical`.  Handles are `type(c_ptr)`, freed by their free call alone.
  A callback is `c_funloc` of a `bind(C)` procedure with the callback's
  abstract interface (`tuya_trace_fn`).
- **`seatuya`, the idiomatic layer** (`seatuya.f90`, by hand): the types
  `seatuya_device` and `seatuya_config` with type-bound procedures, freed
  by `close` or when they go out of scope (their final procedures);
  `seatuya_value` (a value by kind) and `seatuya_dp` (a data point).

## Usage

```fortran
use seatuya
type(seatuya_device) :: d
call d%open(device_id, "192.168.1.50", local_key, "3.5")
call d%refresh()                                   ! then d%dps(), d%get(dp)
call d%set(1, .true.)                              ! one data point, by its type
call d%write([point(1, .true.), point(2, 500)])    ! several, in one frame
call d%close()
call d%from_config("sousvide")                     ! from seatuya.conf
```

Fortran has no exceptions: every call that can fail takes the optional
arguments `stat` (0, or the `TUYA_ERR_*` status) and `errmsg`, as
`allocate` and `open` do, and stops the program with the message when
`stat` is not given.  `set` is generic: a `logical`, an `integer`, a
`real(c_double)` or a string; `json_point(dp, text)` writes an object or
array.  `open` takes `port`, `timeout_ms` and `connect`.  A device frees
itself when it goes out of scope, so do not copy one (`d2 = d`): pass it
by reference.  The lower layers stay open: `frame_build`, `send_raw`,
`recv_frame`, `frame_decode` and `trace` (a procedure
`(logical sent, integer(c_int8_t) frame(:))`) on the same device, and
`d%handle()` for any call of `seatuya_ffi`.

`example.f90` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_fortran.f90`, run by `make check` when `gfortran`
is installed: the modules, the test and the example are compiled with
`-std=f2018 -pedantic` and every warning an error (the link's too), and
the binding is driven against `tests/fakedev` in protocols 3.3 and 3.5
(the scenario every binding's test follows), the handshake through the
raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
