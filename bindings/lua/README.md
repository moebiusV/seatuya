# Lua binding for libseatuya

LuaJIT 2.1 (its `ffi` library), and libseatuya installed; set
`SEATUYA_LIB` to use another copy.  Two files, both on `package.path`:

- **`seatuya_ffi.lua`, the raw layer**: every call of the C library
  under its C name (`F.tuya_new`), its C declarations for `ffi.cdef`,
  every constant (`F.TUYA_PROTO_V35`) and each enum as a table
  (`F.Protocol.V35`); `F.C` is the library itself.  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  An out argument
  is returned after the result, as Lua returns several values (`local rc,
  dev = F.tuya_new(F.TUYA_PROTO_V35)`); bytes are a string; a buffer the
  call fills is given by its size and returned as a string; an array is a
  table; a string the caller must free is copied and freed for you; the
  trace callback is a Lua function, made into a C callback that is kept
  while it is set and freed when it is replaced.  None of these wrappers
  is compiled by the JIT, since a C call that calls back into Lua must not
  be made from compiled code.
- **`seatuya.lua`, the module**: v1's functions and tables, kept, and the
  idiomatic layer, `seatuya.open`, `seatuya.from_config`, `seatuya.Device`,
  `seatuya.Config` and `seatuya.Error`.  `seatuya.ffi` is the raw layer.

## Usage

```lua
local seatuya = require("seatuya")

local d = seatuya.open(device_id, "192.168.1.50", local_key, "3.5")
local dps = d:refresh()               -- {[1] = true, [2] = 450, [3] = "hello"}
d:set(1, true)                        -- one data point
d:write({[1] = true, [2] = 500})      -- several, in one frame
d:close()                             -- or let it be collected

local k = seatuya.from_config("sousvide")   -- from seatuya.conf
```

A failed call raises a `seatuya.Error`, a table whose `code` is the
`TUYA_ERR_*` status (`tostring` gives the message); `pcall` catches it.
`write` sends its data points in the order of their numbers; a whole
number is written as an integer.  A data point holding JSON comes back as
its text.  The lower layers stay open: `frame_build`, `send_raw`,
`recv_frame`, `frame_decode` and `trace(function(sent, frame) ... end)`
on the same device, and `d:handle()` for any call of `seatuya.ffi`.

v1's functions (`seatuya.create`, `status`, `turn_on`, `set_value`,
`destroy` and the rest) and its tables (`Command`, `Protocol`,
`SessionState`, `SocketState`, `DEFAULT_PORT`, `BUFSIZE`) keep their
names and work as they did; their C calls are deprecated, and
seatuya(3) says what replaces each.  The C declarations moved from
seatuya.lua to seatuya_ffi.lua, so the two cannot clash.  `example.lua`
is a read-only session.

## Tests

`tests/bindings/test_lua.lua`, run by `make check` when LuaJIT is
installed: both layers and v1's functions against the pretend device
`tests/fakedev`, in protocols 3.3 and 3.5.
