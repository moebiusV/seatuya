# Common Lisp binding for libseatuya

Any Lisp CFFI runs on (tested with SBCL), with CFFI (Debian: `cl-cffi`,
or Quicklisp) and libseatuya installed.  Two packages, one ASDF system,
`seatuya`:

- `seatuya-ffi.lisp`, the package SEATUYA-FFI: the raw layer, generated
  from `api/seatuya.api` by `tools/genapi` (do not edit it; `make api`
  remakes it).  Every call is a Lisp function, `tuya_new` as `TUYA-NEW`
  (the foreign function itself is `%TUYA-NEW`), and every constant and
  enum member a constant, `+TUYA-PROTO-V35+`.  Strings are Lisp strings
  (`NIL` or `""` passed as NULL); out arguments come back after the
  result as multiple values; bytes and a buffer the call fills are
  `(unsigned-byte 8)` vectors, the buffer given by its size; a callback
  is a Lisp function, or `NIL` for none.  Handles are foreign pointers,
  freed by their free call alone.
- `seatuya.lisp`, the package SEATUYA: the idiomatic layer, by hand.

The library is `$SEATUYA_LIB` if that is set, else `libseatuya.so.2`.

## Usage

```lisp
(asdf:load-system "seatuya")

(seatuya:with-device (d (seatuya:open-device id "192.168.1.50" key :version "3.5"))
  (seatuya:refresh d)                         ; ((1 . T) (2 . 450) (3 . "hello"))
  (seatuya:set-dp d 1 t)                      ; one data point
  (seatuya:write-dps d '((1 . t) (2 . 500)))) ; several, in one frame

(seatuya:with-device (d (seatuya:device-from-config "sousvide"))
  (seatuya:dp-value d 102))
```

A value is `T` or `NIL` (a bool), an integer, a float, a string, or
`(:json TEXT)` for an object or array.  A failed call signals
`SEATUYA-ERROR`, whose `SEATUYA-ERROR-CODE` is the `TUYA_ERR_*` status.
Nothing frees a device but `CLOSE-DEVICE`, which `WITH-DEVICE` calls
however its body ends.  The lower layers stay open: `FRAME-BUILD`,
`SEND-RAW`, `RECV-FRAME`, `FRAME-DECODE` and `TRACE-FRAMES` on the same
device, and `(DEVICE-HANDLE D)` for any function of SEATUYA-FFI.
`LOAD-CONFIG`, `CONFIG-GET` and `WITH-CONFIG` read seatuya.conf, or a
tinytuya.json with `:tinytuya t`.

`example.lisp` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_cl.lisp`, run by `make check` when `sbcl` and CFFI
are installed: the system is compiled with every warning a failure, and
the binding is driven against `tests/fakedev` in protocols 3.3 and 3.5
(the scenario every binding's test follows), the handshake through the
raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
