# Objective-C binding for libseatuya

GNUstep Base (Debian: `gnustep-devel`) with GCC or Clang, or Apple's
Foundation, and libseatuya installed.  Objective-C is C, so the raw
layer is `seatuya.h` itself, generated from `api/seatuya.api` like every
binding's; this directory holds the idiomatic layer, by hand, to compile
with the program:

```sh
gcc $(gnustep-config --objc-flags) Seatuya.m main.m -o main \
    $(gnustep-config --base-libs) -lseatuya
```

`Seatuya.h` and `Seatuya.m` are written for GCC's Objective-C runtime,
which has neither ARC nor blocks: objects are retained and released as
Cocoa always did them, and the trace is a delegate.

- `SeatuyaDevice`: one device, freed by `-close` or its release.
- `SeatuyaConfig`: seatuya.conf or a tinytuya.json.
- `SeatuyaJSON`: a data point's value that is an object or array.
- `SeatuyaTracer`: the protocol of a device's tracer.

## Usage

```objc
NSError *err = nil;
SeatuyaDevice *d = [SeatuyaDevice deviceWithId: devId host: @"192.168.1.50"
                        localKey: key version: @"3.5" error: &err];
NSDictionary *dps = [d refresh: &err];          // NSNumber => value
[d setBool: YES forDp: 1 error: &err];           // one data point
[d write: values error: &err];                   // several, in one frame
[d close];
SeatuyaDevice *k = [SeatuyaDevice deviceFromConfig: @"sousvide" path: nil error: &err];
```

A call that can fail returns `NO` or `nil` and sets `*error` to an
`NSError` in `SeatuyaErrorDomain`, whose `code` is the `TUYA_ERR_*`
status.  A value is an `NSNumber` (a bool, an int or a double), an
`NSString` or a `SeatuyaJSON`; in `-write:error:` an `NSNumber` made
with `numberWithBool:` is written as a bool, one made with
`numberWithDouble:` as a number, any other as an int.  (GCC has no `@YES`
or `@{...}` literals.)  The lower layers stay open: `-frameBuild:`,
`-sendRaw:`, `-recvFrame:`, `-frameDecode:` and `-setTracer:` on the
same device, and `-handle` for any call of `seatuya.h`.

`example.m` is a read-only session: it opens the device `[sousvide]` of
seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_objc.m`, run by `make check` when `gnustep-config`
is installed: the class, the test and the example are compiled with
`-Wall -Wextra -Werror`, and the binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), the handshake through the raw layer, and seatuya.conf.
(GNUstep's own headers trip `-Wexpansion-to-defined`, which alone is
turned off.)

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
