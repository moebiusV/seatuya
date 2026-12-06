# C++ binding for libseatuya

Header-only, C++17, no dependency but libseatuya.  Two headers:

- **`seatuya_gen.hpp`**: the C API's enums as `enum class`es
  (`seatuya::Protocol`, `Err`, `Command`, `SessionState`, `SocketState`,
  `ValueType`) and its constants as `constexpr`, each tied to the C name.
  It is made by `tools/genapi` from `api/seatuya.api` (`make api`), and
  `make check` fails when it differs from what the description makes.  The
  calls themselves are `<seatuya/seatuya.h>`'s, which C++ includes as it is.
- **`seatuya.hpp`**, written by hand: RAII over both.

## Usage

```cpp
#include "seatuya.hpp"

seatuya::device d(device_id, "192.168.1.50", local_key, seatuya::Protocol::V35);
for (auto &[dp, v] : d.refresh())           // std::map<uint16_t, seatuya::value>
        ;                                    // value: bool, int32_t, double, std::string
d.set(1, true);                              // one data point
d.write({ {1, true}, {2, 500}, {3, "hi"} }); // several, in one frame

auto k = seatuya::device::from_config("sousvide");   // from seatuya.conf
```

Compile with `-std=c++17` and link `-lseatuya`.

A failed call throws `seatuya::error`; its `code()` is the `TUYA_ERR_*`
status and `err()` the same as a `seatuya::Err`.  A `device` owns its
handle and is move-only.  Every string the library returns is copied at
once, and nothing is the caller's to free.  The lower layers stay open:
`frame_build`, `send_raw`, `recv_frame`, `frame_decode` and `trace` work on
the same device, and `handle()` gives the C handle for any C call.

## Tests

`tests/bindings/test_cpp.cpp`, built and run by `make check` when a C++
compiler is found, drives the binding against the pretend device
`tests/fakedev` in protocols 3.3 and 3.5.

## Compilers

C++17.  `value` is a `std::variant<monostate, bool, int32_t, double, std::string>`,
and a string literal must make a `std::string` of it, not a `bool`: that is the
variant converting constructor of P0608R3, in GCC 10 and later (libstdc++) and
Clang 10 and later.  An older compiler turns `value("x")` into `true`; the test
`string literal is a string` in tests/bindings/test_cpp.cpp fails there.
