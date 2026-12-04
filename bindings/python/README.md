# Python binding for libseatuya

Pure Python over the standard library's `ctypes`: no other dependency.
Python 3.8 or later, and libseatuya installed (`make install`), or
`SEATUYA_LIB` set to its path.

Two layers, both in this directory:

- **`seatuya_ffi.py`, the raw layer**: every call of the C library under
  its C name.  It is made by `tools/genapi` from `api/seatuya.api` (`make
  api`) and must not be edited: `make check` fails when it differs from
  what the description makes.  An out argument is returned rather than
  passed (`rc, dev = tuya_new(TUYA_PROTO_V35)`), bytes go as one `bytes`
  object, a buffer the call fills is given by its size and returned as
  `bytes`, and a string the caller must free is copied and freed for you.
- **`seatuya.py`, the idiomatic layer**, written by hand over it.

## Usage

```python
import seatuya

with seatuya.Device(device_id, "192.168.1.50", local_key, "3.5") as d:
    print(d.refresh())            # {1: True, 2: 450, 3: 'hello'}
    d[1] = True                   # one data point
    d.write({1: True, 2: 500})    # several, in one frame
    print(d[2])

# or with the credentials from seatuya.conf (seatuya.conf(5))
d = seatuya.Device.from_config("sousvide")
```

A failed call raises `seatuya.Error`; its `.code` is the `TUYA_ERR_*`
status (`seatuya.Err`).  The lower layers stay open: `d.frame_build`,
`d.send_raw`, `d.recv_frame`, `d.frame_decode` and `d.trace(fn)` on the
same device, and `d.handle` for any call of `seatuya_ffi`.

v1's functions (`create`, `status`, `turn_on`, `set_value`, `destroy` and
the rest) still work as they did; they are deprecated with the C calls
under them, and seatuya(3) says what replaces each.

## Tests

`tests/bindings/test_python.py`, run by `make check` when `python3` is
installed, drives both layers against the pretend device `tests/fakedev`
in protocols 3.3 and 3.5, and checks that every string the library hands
over is freed exactly once.
