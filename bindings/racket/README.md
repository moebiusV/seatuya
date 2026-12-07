# Racket binding for libseatuya

Racket 8 or later and libseatuya installed.  One collection, `seatuya`:

- `seatuya/ffi.rkt`: the raw layer (module `seatuya/ffi`), generated from
  `api/seatuya.api` by `tools/genapi` (do not edit it; `make api`
  remakes it).  Every call of libseatuya is defined under its C name
  (`tuya_refresh`) with a `_fun` type: a string is `_string/utf-8` (`#f`
  is NULL), a buffer `_bytes`, a handle a `_cpointer/null`.  A call with an
  output (an argument named `out`) returns the result and then the
  outputs, as values: `(define-values (rc h) (tuya_new "3.5"))`.  The
  constants and enum members are defined under their C names
  (`TUYA_ERR_TIMEOUT`).  The library is `$SEATUYA_LIB`, or
  `libseatuya.so.2` found the usual way.
- `seatuya/checked.rkt`: the checked layer (module `seatuya/checked`), made
  from the same description: every call as a function under contract.  A
  handle must be a live pointer of its own type (`#f`, or a pointer of another
  kind, is refused before C sees it); a string is a string (a NUL in one is
  `TUYA_ERR_INVAL`); bytes and buffers carry their own length; outputs are
  returned as values; a status below zero raises `exn:fail:seatuya` (its
  `handle` is the handle a failed call left, a configuration that says why);
  a string the library hands out is copied; the closure given to
  `set-trace` is kept for as long as the handle lives.  Names are the C
  names without `tuya_`, with hyphens: `(c:refresh h)`.
- `seatuya/main.rkt`: the idiomatic layer, by hand, over the checked one:
  `(require seatuya)`.

Make the collection known with `raco pkg install --link bindings/racket`
(a package that holds the collection), or run with
`racket -S bindings/racket program.rkt`.

## Usage

```racket
(require seatuya)

(call-with-device (device-open device-id "192.168.1.50" local-key #:version "3.5")
  (lambda (d)
    (device-refresh! d)                           ; (hasheqv 1 #t 2 450 3 "hello")
    (device-set! d 1 #t)                          ; one data point
    (device-write! d (hasheqv 1 #t 2 500))        ; several, in one frame
    (device-trace! d (lambda (sent? frame) (printf "~a ~a\n" sent? (bytes-length frame))))))
(call-with-device (device-from-config "sousvide")   ; from seatuya.conf
  (lambda (d) (device-ref d 102)))
```

A failed call raises `exn:fail:seatuya`, whose `reason` is a symbol
(`'timeout`, `'connect`, `'state` ...) and `code` the `TUYA_ERR_*`
status.  A value is a boolean, an exact integer, a flonum, a string, or
a `json` (an object or array, its text in `json-text`); `value->string`
shows one as text.  `call-with-device` closes the device when its
procedure returns, `device-close!` does so at once, and the garbage
collector closes one that was forgotten.  A device is used by one thread
at a time.  The lower layers stay open: `device-frame-build`,
`device-send-raw!`, `device-recv-frame!`, `device-frame-decode!`, and
`device-handle` for the raw handle, to pass to any call of `seatuya/ffi`.
`config-open` reads seatuya.conf, or a tinytuya.json with
`#:tinytuya? #t`.

`example.rkt` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_racket.rkt`, run by `make check` when `racket` is
installed: the binding is compiled (`raco make`) and driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), through the raw layer's handshake, and with seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
