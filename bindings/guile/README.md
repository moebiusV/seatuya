# Guile binding for libseatuya

GNU Guile 3.0 or later and libseatuya installed; nothing else, and no C
to build: the raw layer is Scheme over Guile's `(system foreign)`.  Put
this directory on the load path (`guile -L /path/to/bindings/guile`, or
`GUILE_LOAD_PATH`) and `(use-modules (seatuya))`.  The library is
`$SEATUYA_LIB` when it is set, else `libseatuya.so.2`.

- **`(seatuya ffi)`, the raw layer** (`seatuya/ffi.scm`): every call of
  the C library under its C name (`tuya_new`), and every constant and
  enum member as a variable (`TUYA_PROTO_V35`).  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  Out arguments
  come back after the result as multiple values; a buffer the call fills
  is given by its size and returned as a bytevector; bytes are a
  bytevector (or a string, as UTF-8), an array a list.  A string argument
  `#f` or `""` is passed as NULL; a string result is copied, `#f` for
  NULL where the call may return NULL.  Handles are pointers, freed by
  their free call alone.  A callback is a pointer made with
  `make-tuya_trace_fn` from a procedure; keep it while the callback is
  set.
- **`(seatuya)`, the idiomatic layer** (`seatuya.scm`, by hand): a device
  record freed by `close-device` (or `call-with-device`, which closes it
  however the procedure ends), the data points as an alist in the order
  of their numbers, and errors thrown to `'seatuya`.

## Usage

```scheme
(use-modules (seatuya))
(define d (open-device device-id "192.168.1.50" local-key "3.5"))
(device-refresh d)                       ; ((1 . #t) (2 . 450) (3 . "hello"))
(device-set! d 1 #t)                     ; one data point
(device-write! d '((1 . #t) (2 . 500)))  ; several, in one frame
(close-device d)
(call-with-device (device-from-config "sousvide") device-refresh)
```

A value is `#t` or `#f`, an exact integer, an inexact number, a string,
or `(json TEXT)` for an object or array.  A failed call throws
`'seatuya` with the `TUYA_ERR_*` status and a message:
`(catch 'seatuya THUNK (lambda (key code message) ...))`.  `open-device`
takes `#:port`, `#:timeout-ms` and `#:connect?`.  The lower layers stay
open: `device-frame-build`, `device-send-raw`, `device-recv-frame`,
`device-frame-decode` and `device-trace!` on the same device, and
`(device-handle d)` for any procedure of `(seatuya ffi)`.  Nothing frees
a device but `close-device`: Guile's collector does not.

`example.scm` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_guile.scm`, run by `make check` when `guile` is
installed: the example is compiled, then the binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), the handshake through the raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
