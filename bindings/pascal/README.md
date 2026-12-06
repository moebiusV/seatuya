# Free Pascal binding for libseatuya

Free Pascal 3.2 or later (`fpc`, mode objfpc) and libseatuya installed.
Two units:

- `seatuya_ffi.pas`: the raw layer, generated from `api/seatuya.api` by
  `tools/genapi` (do not edit it; `make api` remakes it).  Every call
  of libseatuya is a `cdecl; external` function, with the C types as
  Pascal spells them (a string is `PChar`, a handle a pointer to an
  opaque record), and every constant and enum member a `const`
  (`TUYA_ERR_TIMEOUT`).  It needs only the RTL.
- `seatuya.pas`: the idiomatic layer, by hand: `uses seatuya;`.

Put both on the unit path (`-Fu`) and link with `-lseatuya`:

```sh
fpc -Mobjfpc -Fubindings/pascal program.pas -Fl/usr/local/lib -k-rpath=/usr/local/lib
```

## Usage

```pascal
uses seatuya;

var D: TDevice; Dps: TDataPoints;
begin
  D := TDevice.Create(DeviceId, '192.168.1.50', LocalKey, '3.5');
  try
    Dps := D.Refresh;                     // the data points: Id and Value
    D.SetBool(1, True);                   // one data point
    D.Write([DataPoint(1, ValBool(True)), DataPoint(2, ValInt(500))]);   // several, in one frame
  finally
    D.Free;
  end;
  D := TDevice.FromConfig('sousvide');    // from seatuya.conf
```

A failed call raises `ESeatuya`, whose `Reason` is a `TReason`
(`rTimeout`, `rConnect`, `rState` ...) and `Code` the `TUYA_ERR_*`
status.  A value is a `TValue`: its `Kind` says which of `B`, `I`, `F`
and `S` holds it (an object or array is a `vkJson`, its text in `S`);
`ValueText` shows one as text.  `Free` or `Close` closes the device; the
trace is an event, `OnTrace`.  The lower layers stay open: `FrameBuild`,
`SendRaw`, `RecvFrame`, `FrameDecode`, and `Handle` for the raw handle,
to pass to any call of `seatuya_ffi`.  `TConfig` reads seatuya.conf, or
a tinytuya.json with `Tinytuya = True`.

`example.pas` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_pascal.pas`, run by `make check` when `fpc` is
installed: the binding is compiled with warnings as errors and driven
against `tests/fakedev` in protocols 3.3 and 3.5 (the scenario every
binding's test follows), through the raw layer's handshake, and with
seatuya.conf.  It needs only the RTL (it starts the fake with `fpFork`),
not the `fp-units-fcl` package.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
