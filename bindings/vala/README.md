# Vala binding for libseatuya

Vala 0.48 or later (`valac`), GLib, and libseatuya installed.  Two
files:

- `seatuya-raw.vapi`: the raw layer, generated from `api/seatuya.api` by
  `tools/genapi` (do not edit it; `make api` remakes it).  It declares
  `Seatuya.Raw`: every call of libseatuya under its C name without the
  `tuya_` prefix (`Raw.refresh`, `Raw.write_bool`), with the C types as
  Vala spells them (a string is `string?`, a handle a pointer to an
  opaque struct), and every constant and enum member as a constant
  (`Raw.TUYA_ERR_TIMEOUT`).
- `seatuya.vala`: the idiomatic layer, by hand, in the namespace
  `Seatuya`.  It is compiled with your program.

```sh
valac --pkg seatuya-raw --vapidir=bindings/vala bindings/vala/seatuya.vala program.vala \
      -X -lseatuya -X -L/usr/local/lib -X -Wl,-rpath,/usr/local/lib
```

## Usage

```vala
try {
    var d = new Seatuya.Device (device_id, "192.168.1.50", local_key, "3.5");
    foreach (var dp in d.refresh ())          // Seatuya.Dp: id and value
        print ("%d = %s\n", dp.id, dp.value.to_string ());
    d.set_bool (1, true);                     // one data point
    d.write ({ new Seatuya.Dp (1, new Seatuya.Value.from_bool (true)),
               new Seatuya.Dp (2, new Seatuya.Value.from_int (500)) });   // several, in one frame
    d.trace ((sent, frame) => print ("%s %d\n", sent ? "out" : "in", frame.length));
    var k = new Seatuya.Device.from_config ("sousvide");   // from seatuya.conf
} catch (Seatuya.Error e) {
    print ("%s\n", e.message);
}
```

A failed call throws `Seatuya.Error`, whose code says why
(`Error.TIMEOUT`, `Error.CONNECT`, `Error.STATE` ...); `e is
Seatuya.Error.TIMEOUT` tests it.  A value is a `Seatuya.Value`: its
`kind` says which of `b`, `i`, `f` and `s` holds it (an object or array
is `ValueKind.JSON`, its text in `s`), and `to_string ()` shows one.
`close ()` frees a device at once, or the last reference does.  The
lower layers stay open: `frame_build`, `send_raw`, `recv_frame`,
`frame_decode`, and `handle` for the raw handle, to pass to any call of
`Seatuya.Raw`.  `Seatuya.Config` reads seatuya.conf, or a tinytuya.json
with `tinytuya: true`.

`example.vala` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_vala.vala`, run by `make check` when `valac` is
installed: the binding is compiled with `--fatal-warnings` and driven
against `tests/fakedev` in protocols 3.3 and 3.5 (the scenario every
binding's test follows), through the raw layer's handshake, and with
seatuya.conf.  The C compiler's own warnings about glib's macros in
Vala's generated code are silenced (`-X -w`); Vala's are not.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
