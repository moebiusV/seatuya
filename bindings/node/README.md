# JavaScript and TypeScript binding for libseatuya

Node 18 or later with [koffi](https://koffi.dev) (`npm install` in this
directory), and libseatuya installed (`make install`), or `SEATUYA_LIB`
set to its path.  Two layers, both in this directory, each with its
TypeScript declarations:

- **`seatuya_ffi.js` and `seatuya_ffi.d.ts`, the raw layer**: every call
  of the C library under its C name (`c.NAME` is the bare C function).
  Both are made by `tools/genapi` from `api/seatuya.api` (`make api`),
  and `make check` fails when they differ from what the description
  makes.  An out argument is returned
  (`const [rc, dev] = ffi.tuya_new(ffi.TUYA_PROTO_V35)`), bytes go as one
  Buffer or string, a buffer the call fills is given by its size and
  returned as a Buffer, and a string the caller must free is copied and
  freed for you.
- **`seatuya.js` and `seatuya.d.ts`, the idiomatic layer**, by hand.

## Usage

```js
const { Device } = require('./seatuya.js');

const d = new Device(deviceId, '192.168.1.50', localKey, '3.5');
console.log(d.refresh());          // Map { 1 => true, 2 => 450, 3 => 'hello' }
d.set(1, true);                    // one data point
d.write({ 1: true, 2: 500 });      // several, in one frame
d.close();

const k = Device.fromConfig('sousvide');   // from seatuya.conf
```

A failed call throws `SeatuyaError`; its `code` is the `TUYA_ERR_*`
status.  The lower layers stay open: `frameBuild`, `sendRaw`, `recvFrame`,
`frameDecode` and `trace((sent, frame) => ...)` on the same device, and
`handle` for any call of `ffi` (the raw layer, exported as
`require('./seatuya.js').ffi`).

v1's functions (`create`, `status`, `turnOn`, `setValue`, `destroy` and
the rest) keep their names and work as they did; they now run on koffi
(ffi-napi no longer builds on current Node), and the strings they return
are freed.  They are deprecated with the C calls under them, and
seatuya(3) says what replaces each.

## Tests

`tests/bindings/test_node.js`, run by `make check` when Node and koffi are
installed (`npm install` here, or koffi on `NODE_PATH`), drives both
layers against the pretend device `tests/fakedev` in protocols 3.3 and
3.5, and counts that every string the library hands over is freed exactly
once.  When `typescript` and `@types/node` are installed here too, `make
check` also type-checks `tests/bindings/test_node_types.ts` against both
declaration files with `tsc --strict`.
