# R binding for libseatuya

R 4.0 or later with its development headers (`r-base-dev` / `R-devel`), a
C compiler, and libseatuya installed.  The binding is C glue called with
`.Call`, built either way:

- **Sourced:**
  `R CMD SHLIB -o seatuya.so seatuya_ffi.c -lseatuya`
  (add `-I` for where `seatuya/seatuya.h` is), then in R
  `source("seatuya.R"); seatuya.init("seatuya.so")`, which also
  sources `seatuya_ffi.R` from beside `seatuya.R`.
- **As a package:** `sh mkpkg.sh -m 'NAME <ADDRESS>' DIR` lays it out in
  DIR (R will not install a package without a maintainer's mail address,
  and none is kept here), then `R CMD INSTALL DIR` and `library(seatuya)`.
  Set `SEATUYA_CPPFLAGS` and `SEATUYA_LIBS` when libseatuya is not under
  `/usr/local`.

The layers:

- **`seatuya_ffi`, the raw layer**: an environment holding every call of
  the C library under its C name (`seatuya_ffi$tuya_new`), every
  constant (`seatuya_ffi$TUYA_PROTO_V35`), and each enum also as a named
  vector (`seatuya_ffi$Protocol[["V35"]]`).  `seatuya_ffi.c` and
  `seatuya_ffi.R` are made by `tools/genapi` from `api/seatuya.api`
  (`make api`), and `make check` fails when they differ from what the
  description makes.  A call with out arguments returns a named list,
  its result as `value` (`r <- seatuya_ffi$tuya_new("3.5"); r$value;
  r$out`); bytes are a raw vector; a buffer the call fills is given by
  its size and comes back as a raw vector; an array is an integer
  vector; a string the caller must free is copied and freed for you.  A
  handle is an external pointer: its free call (`tuya_free`) frees it
  once, and a handle never freed is freed when R collects it.  The trace
  callback is an R function, kept with its handle while it is set; an
  error in it is reported and goes no further.
- **`seatuya.R`, the idiomatic layer**, written by hand over it.

## Usage

```r
d <- seatuya_open(device_id, "192.168.1.50", local_key, "3.5")
dps <- d$refresh()                    # list(`1` = TRUE, `2` = 450L, `3` = "hello")
d$set(1, TRUE)                        # one data point
d$write(list(`1` = TRUE, `2` = 500))  # several, in one frame
d$close()                             # or let R collect it

k <- seatuya_from_config("sousvide")  # from seatuya.conf
```

A failed call signals a condition of class `seatuya_error`, whose `$code`
is the `TUYA_ERR_*` status (`tryCatch(..., seatuya_error = function(e)
e$code)`).  `write` takes a list named by data point numbers and sends
them in the order of their numbers: `TRUE`/`FALSE` as a boolean, a whole
number as an integer (R's `500` is a double, so this is the useful
reading), any other number as a number, anything else as a string.  A
data point that is an object or array comes back as its JSON text, of
class `seatuya_json`.  The lower layers stay open: `$frame_build`,
`$send_raw`, `$recv_frame`, `$frame_decode` and `$trace(function(sent,
frame) ...)` on the same device, and `d$handle()` for any call of
`seatuya_ffi`.  `seatuya_config(path)` reads seatuya.conf(5):
`$get(table, key)`, `$close()`.

`seatuya.init` loads the glue when the files are sourced rather than
installed.  `example.R` is a read-only session.

## Tests

`tests/bindings/test_r.R`, run by `make check` when R is installed: the
glue is built with `-Wall -Wextra -Werror`, the test drives both layers
against the pretend device `tests/fakedev`, in protocols 3.3 and 3.5, then the package is laid out, installed and
loaded.
