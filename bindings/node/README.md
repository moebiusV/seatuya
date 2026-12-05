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

The constants are the raw layer's enums and `TUYA_*` values
(`ffi.Command.DP_QUERY`, `ffi.TUYA_PROTO_V35`); `Err`, `ValueType` and
`MAX_FRAME` are exported here too.  `example.js` is a read-only session:
it opens the device named in `TUYA_CONF_NAME` from seatuya.conf (or the
one `TUYA_DEVICE_ID`, `TUYA_IP`, `TUYA_LOCAL_KEY` and `TUYA_VERSION`
name), prints its data points and closes it.

## Tests

`tests/bindings/test_node.js`, run by `make check` when Node and koffi are
installed (`npm install` here, or koffi on `NODE_PATH`), drives both
layers against the pretend device `tests/fakedev` in protocols 3.3 and
3.5.  When `typescript` and `@types/node` are installed here too, `make
check` also type-checks `tests/bindings/test_node_types.ts` against both
declaration files with `tsc --strict`.
