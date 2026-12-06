# Rust binding for libseatuya

No dependency but libseatuya (installed with `make install`); Rust 1.70
or later, edition 2021.  Two layers, in one crate:

- **`seatuya::sys`** (`src/sys.rs`), the raw layer: every C call with its
  exact C types, the opaque handle types, the callback type, and the C
  enums as their C type, their constants, and Rust enums with `from_i32`
  (the safe layer uses these: `seatuya::Protocol` is `sys::Protocol`).
  It is made by `tools/genapi` from `api/seatuya.api` (`make api`), and
  `make check` fails when it differs from what the description makes.
- **`seatuya`** (`src/lib.rs`), the safe layer, written by hand over it.

## Build

```sh
SEATUYA_LIB_DIR=/usr/local/lib cargo build      # SEATUYA_LIB_DIR: where libseatuya is,
SEATUYA_LIB_DIR=/usr/local/lib cargo run --example example   # when not in the usual places
```

## Usage

```rust
use seatuya::{Device, Protocol, Value};

let d = Device::open(device_id, "192.168.1.50", local_key, Protocol::V35)?;
for (dp, v) in d.refresh()? {          // BTreeMap<u16, Value>
    println!("{}: {:?}", dp, v);       // Value::Bool, Int, Number, Str, Json
}
d.set(1, true)?;                                              // one data point
d.write(&[(1, Value::from(true)), (2, Value::from(500))])?;   // several, one frame

let k = Device::from_config("sousvide", None)?;               // from seatuya.conf
```

A `Device` owns its handle and frees it when dropped.  A failed call
gives a `StatusError`, whose `code()` is the `TUYA_ERR_*` status
(`err()` the same as a `sys::Err`); it converts into `seatuya::Error`, so
`?` works in either.  The lower layers stay open: `frame_build`,
`send_raw`, `recv_frame`, `frame_decode` and `trace` on the same device,
and the `unsafe` `raw_handle()` for any call of `seatuya::sys` (the caller keeps the
pointer to the Device's lifetime and to one thread; a `Device` is neither `Send` nor `Sync`).
A panic in a trace closure is caught: it ends that trace call and never unwinds into C.

## Tests

`tests/bindings/test_rust.rs`, built with `rustc` and run by `make check`
when Rust is installed, drives both layers against the pretend device
`tests/fakedev` in protocols 3.3 and 3.5.
