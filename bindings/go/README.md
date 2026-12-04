# Go binding for libseatuya

Go 1.21 or later with cgo, and libseatuya installed (`make install`: the
header as `<seatuya/seatuya.h>`, the library as `-lseatuya`; elsewhere,
set `CGO_CFLAGS` and `CGO_LDFLAGS`).  The module is `seatuya`, in two
layers:

- **`seatuya/raw`, the raw layer** (`raw/raw.go`, `raw/callbacks.go`):
  every call of the C library, named after it in Go's exported style
  (`tuya_new` is `raw.New`, `tuya_connect_port` is `raw.ConnectPort`).
  Both files are made by `tools/genapi` from `api/seatuya.api` (`make
  api`), and `make check` fails when they differ from what the description
  makes.  A handle is a `raw.Device` or `raw.Conf`; a string is a
  `string`, and one the caller must free is copied and freed for you;
  bytes are a `[]byte`; an out argument is returned after the result
  (`rc, dev := raw.New(raw.TUYA_PROTO_V35)`); a buffer the call fills is
  a `[]byte` whose length is its capacity; the trace callback is a Go
  function (`raw.TraceFn`), carried by an exported trampoline.  Each C
  enum is also a Go type (`raw.ErrTimeout`, `raw.ProtocolV35`).
- **`seatuya`, the idiomatic layer** (`seatuya.go`), by hand.

## Usage

```go
d, err := seatuya.Open(deviceID, "192.168.1.50", localKey, "3.5")
if err != nil {
	return err
}
defer d.Close()
dps, err := d.Refresh()                      // map[int]any{1: true, 2: 450, 3: "hello"}
err = d.Set(1, true)                         // one data point
err = d.Write(map[int]any{1: true, 2: 500})  // several, in one frame

k, err := seatuya.FromConfig("sousvide", "") // from seatuya.conf
```

A failed call returns a `*seatuya.Error`, whose `Code` is the
`TUYA_ERR_*` status.  The lower layers stay open: `FrameBuild`,
`SendRaw`, `RecvFrame`, `FrameDecode` and `Trace(func(sent bool, frame
[]byte))` on the same device, and `Handle()` for any call of
`seatuya/raw`.

v1's functions and methods (`Create`, `Status`, `TurnOn`, `SetValue`,
`Destroy` and the rest) keep their names and work as they did; they are
deprecated with the C calls under them, and seatuya(3) says what
replaces each.  The strings they return are now freed (they leaked
before).  `example.go` is a read-only session: `go run example.go`.

## Tests

`tests/bindings/test_go.go`, run by `make check` when Go is installed, is
built in a module of its own that points `seatuya` at this directory;
`gofmt` and `go vet` must find nothing in the binding, and the test drives
both layers and v1's methods against the pretend device `tests/fakedev`
in protocols 3.3 and 3.5.
