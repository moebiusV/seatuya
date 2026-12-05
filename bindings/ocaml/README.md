# OCaml binding for libseatuya

OCaml (the stubs need 4.12 or later; tested with 5.3) and libseatuya
installed; nothing else: no ctypes, no findlib, no dune.  The raw layer
is OCaml's own C stubs.  Built with the program that uses it:

```sh
ocamlopt -I /path/to/bindings/ocaml seatuya_ffi_stubs.c seatuya_ffi.ml \
    seatuya.mli seatuya.ml main.ml -o main -cclib -lseatuya
```

- **`Seatuya_ffi`, the raw layer** (`seatuya_ffi.ml` and its C stubs,
  `seatuya_ffi_stubs.c`): every call of the C library under its C name
  (`Seatuya_ffi.tuya_new`), and every constant and enum member as an
  `int` named in lower case (`tuya_proto_v35`).  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  An out
  argument is returned after the result, in a tuple; a buffer the call
  fills is given by its size and returned as a `string`; bytes are a
  `string`, an array an `int array`.  A string argument `""` is passed as
  NULL; a string result is copied, and is a `string option` where the
  call may return NULL.  A handle (`device`, `conf`) is a custom block:
  the GC frees it, unless its free call has, and any other call on a
  freed handle raises `Failure`.  A callback is a function option, kept
  while it is set; an exception it raises goes no further.  Strings are
  copied out of the OCaml heap before each call, since a callback may run
  the GC.
- **`Seatuya`, the idiomatic layer** (`seatuya.mli`, `seatuya.ml`, by
  hand): `device` and `config`, freed by `close` (or `with_device`) and
  `close_config`, or by the GC; `value` (a data point's value, by kind),
  the data points as a list in the order of their numbers; the exception
  `Error of int * string`.

## Usage

```ocaml
let () =
  let d = Seatuya.open_device device_id "192.168.1.50" local_key "3.5" in
  Seatuya.with_device d (fun d ->
      let _dps = Seatuya.refresh d in              (* [(1, Bool true); (2, Int 450) ...] *)
      Seatuya.set d 1 (Bool true);                 (* one data point *)
      Seatuya.write d [ (1, Bool true); (2, Int 500) ]);   (* several, in one frame *)
  let k = Seatuya.from_config "sousvide" in        (* from seatuya.conf *)
  Seatuya.close k
```

A failed call raises `Seatuya.Error (code, message)`, `code` the
`TUYA_ERR_*` status.  `open_device ?port ?timeout_ms ?connect` opens
with options (`open` is OCaml's keyword).  A data point that is an
object or array comes back as `Json` holding its text.  The lower layers
stay open: `frame_build`, `send_raw`, `recv_frame`, `frame_decode` and
`trace` on the same device, and `handle d` for any call of
`Seatuya_ffi`.

`example.ml` is a read-only session: it opens the device `[sousvide]` of
seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_ocaml.ml`, run by `make check` when `ocamlopt` is
installed: built with every warning an error (the C stubs with
`-Wall -Wextra -Werror`), it drives both layers against the pretend
device `tests/fakedev`, in protocols 3.3 and 3.5; `example.ml` must
compile too.
