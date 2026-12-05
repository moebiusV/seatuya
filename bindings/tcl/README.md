# Tcl binding for libseatuya

Tcl 8.6 or later, with its development files (Debian: `tcl-dev`), and
libseatuya installed.  The raw layer is a Tcl extension built against
Tcl's stubs, so one build loads into any 8.6 interpreter:

```sh
cc -shared -fPIC -DUSE_TCL_STUBS $(pkg-config --cflags tcl) \
    -o libseatuya_ffi.so seatuya_ffi.c -ltclstub8.6 -lseatuya
```

Put `libseatuya_ffi.so`, `seatuya.tcl` and `pkgIndex.tcl` in one
directory on `auto_path` (or `TCLLIBPATH`), then `package require seatuya`.

- **`seatuya_ffi`, the raw layer** (`seatuya_ffi.c`): every call of the
  C library as a command under its C name (`::seatuya_ffi::tuya_new`),
  and every constant and enum member as a variable
  (`$::seatuya_ffi::TUYA_PROTO_V35`).  It is made by `tools/genapi` from
  `api/seatuya.api` (`make api`), and `make check` fails when it differs
  from what the description makes.  Out arguments are returned after the
  result, in a list; a buffer the call fills is given by its size and
  returned as a byte array; bytes are a byte array, an array a list of
  integers.  A string argument `""` is passed as NULL, and a NULL string
  result is `""`.  A handle is a name (`tuya_device_t1`) in a table of the
  interpreter's, valid until its free call forgets it; any other use of a
  freed name is an error with the code `{SEATUYA HANDLE}`.  The
  interpreter's deletion frees what is left.  A callback is a command
  prefix, called with the callback's arguments appended; an error in it
  goes to the background error handler.
- **`seatuya`, the idiomatic layer** (`seatuya.tcl`, by hand): the TclOO
  classes `seatuya::Device` and `seatuya::Config`, freed by `close` or
  `destroy`; the data points as a dict in the order of their numbers.

## Usage

```tcl
package require seatuya
set d [seatuya::Device new $device_id 192.168.1.50 $local_key 3.5]
set dps [$d refresh]                    ;# 1 true 2 450 3 hello
$d set 1 bool true                      ;# one data point
$d write {1 {bool true} 2 {int 500}}    ;# several, in one frame
$d destroy
set k [seatuya::from_config sousvide]   ;# from seatuya.conf
```

Tcl cannot tell 450 from "450", so a write names each value's kind:
`bool`, `int`, `number`, `str` or `json`; `$d kind DP` says what a data
point holds.  A failed call is an error whose `-errorcode` is
`{SEATUYA code}`, `code` the `TUYA_ERR_*` status.  `Device new` takes
`-port`, `-timeout_ms` and `-connect` after the version.  The lower
layers stay open: `frame_build`, `send_raw`, `recv_frame`, `frame_decode`
and `trace` on the same device, and `[$d handle]` for any command of
`::seatuya_ffi`.

`example.tcl` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_tcl.tcl`, run by `make check` when `tclsh` and
Tcl's `tcl.pc` are installed: the extension is built with every warning
an error and loaded through `pkgIndex.tcl`, then driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), the handshake through the raw layer, and seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
