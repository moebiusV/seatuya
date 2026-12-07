# seatuya

Parent: [All Projects](https://moebiusv.github.io/) | Git Repo: [github.com/moebiusV/seatuya](https://github.com/moebiusV/seatuya) | `git clone https://github.com/moebiusV/seatuya`

A C library with a stable C ABI for controlling Tuya / Smart Life
devices on the local network.  Supports protocol versions 3.1, 3.3,
3.4, and 3.5, and needs libc alone.  It holds a client for the Tuya cloud
(`tuya_cloud(3)`: each device's local key and thing model) whose HTTPS is
a separate library, `libseatuya_cloud`, so the main library still needs no
TLS; with it come `cloud2dev` (a device's model from the cloud as a
`.device` file) and `seatuya-report` (offers, on your yes, to send the
model of a product seatuya does not know).  UDP discovery is done by the
example programs, the wizards and `tuyascan`, not by the library.

## The three points

1. **A C library for FFI.**  One flat C ABI (`tuya_*` calls, opaque
   handles, `int` status codes, C strings, enums) that any language with
   a foreign-function interface can call; the header and every binding's
   raw layer are made from one description, `api/seatuya.api`.
2. **The ISV-300W and sousctl.**  seatuya was built to drive the Inkbird
   ISV-300W sous vide cooker, and sousctl, a SoX-style controller for it
   (ramps, holds, a dry run, power off at the end of every chain), is
   built on it; see "sousctl" below.
3. **Idiomatic FFI, with newLISP worked through.**  Each language gets a
   thin layer in its own idiom over the raw one; newLISP, which has no
   Tuya support of its own, is the worked example: `seatuya.lsp`, device
   classes, a full wizard and an example program, all in newLISP.

Languages with a binding (each with a test and an example, 32 with
newLISP): [Ada](bindings/ada/README.md), [C#](bindings/csharp/README.md), [C++](bindings/cpp/README.md), [Clojure](bindings/clojure/README.md), [Common Lisp](bindings/common-lisp/README.md), [Crystal](bindings/crystal/README.md), [D](bindings/d/README.md), [Dart](bindings/dart/README.md), [Elixir](bindings/elixir/README.md), [Erlang](bindings/erlang/README.md), [F#](bindings/fsharp/README.md), [Fortran](bindings/fortran/README.md), [Go](bindings/go/README.md), [Guile](bindings/guile/README.md), [Haskell](bindings/haskell/README.md), [Java](bindings/java/README.md), [JavaScript and TypeScript (Node)](bindings/node/README.md), [Lua](bindings/lua/README.md), [Objective-C](bindings/objc/README.md), [OCaml](bindings/ocaml/README.md), [Pascal](bindings/pascal/README.md), [Perl](bindings/perl/README.md), [PHP](bindings/php/README.md), [Python](bindings/python/README.md), [R](bindings/r/README.md), [Racket](bindings/racket/README.md), [Ruby](bindings/ruby/README.md), [Rust](bindings/rust/README.md), [Scala](bindings/scala/README.md), [Swift](bindings/swift/README.md), [Tcl](bindings/tcl/README.md), [Vala](bindings/vala/README.md), and newLISP (`seatuya.lsp`).

## Why seatuya?

The Tuya local protocol has been implemented in many languages --
tinytuya (Python), tuyapi (Node.js), tuyapp (C++), and others (see
"Related projects" below).  Each one works well in its own ecosystem.
seatuya takes a different approach: implement the protocol in C
behind a plain C ABI so that any language with a foreign-function
interface can use it.  Opaque handles, C strings, ints, enums -- and
the library exports its `tuya_*` calls and nothing else.  If your
language can call `dlopen`, it can control Tuya devices.

The newLISP modules shipped in this repository are a proof of concept.
newLISP has no Tuya support of its own and never will.  But with
seatuya installed, a thin FFI wrapper (seatuya.lsp) gives it the
full local-control API, and a 530-line script (seatuya-wizard.lsp)
replicates the entire tinytuya wizard -- cloud authentication, device
enumeration, UDP scanning, config generation -- in a language the Tuya
developers have never heard of.  That is the point: write the C
library once, and every language gets Tuya for free.

## Why use seatuya?

seatuya is modeled after tinytuya.  It fills a different niche: a C
ABI that any language can call.

1. **No runtime dependencies but libc.**  No interpreter, no package
   from a language's ecosystem, no crypto library: libseatuya carries
   its own AES, GCM, SHA-256, HMAC, MD5 and CRC-32.  (HTTPS for the
   cloud client is `libseatuya_cloud`, which links libtls or OpenSSL and
   is found when first used; so does the example seatuya-wizard.)

2. **Any language gets Tuya for free.**  tuyapp is C++ and tinytuya
   is Python -- both are great in their ecosystems, but not every
   project uses those languages.  seatuya exposes opaque handles,
   C strings, and ints across the ABI boundary.  If your language can
   call `dlopen`, it can control Tuya devices.  The newLISP modules
   prove this: about 600 lines of FFI wrapping, and a language with zero
   IoT ecosystem gets full local control and a cloud wizard.  The
   same works for Lua, Tcl, Forth, Zig, Nim, Janet, Racket --
   whatever you prefer.

3. **FFI-clean header with no preprocessor constants.**  Most C
   libraries define command codes, protocol versions, and buffer sizes
   as `#define` macros.  Macros disappear after preprocessing -- they
   exist only in the C compiler's world.  An FFI caller in Lua or
   newLISP never sees them, so the integrator has to read the header,
   copy every numeric value by hand, and keep the copies in sync when
   the library updates.  seatuya uses `enum` and `const` for every
   public constant.  Enums are real symbols: they show up in debug
   info, they have addresses, and FFI tools can extract them
   automatically.  Nothing in `seatuya.h` requires a C preprocessor
   to use.

4. **Portable across every major platform.**  Builds with standard
   autotools on Linux (any distribution), macOS, FreeBSD, OpenBSD,
   NetBSD, and Windows.  Starter packaging for 10 distributions is
   included under `dist/`.

5. **Self-contained wizard that uses your system's SSL.**  Tuya
   devices use local encryption keys that are not stored on the
   device itself -- you have to fetch them from the Tuya Cloud API
   once, using your developer account credentials.  tinytuya's
   wizard does this, and so does seatuya-wizard: authenticate, pull
   your device list with local keys, then UDP-scan your network to
   match devices to IP addresses.  seatuya-wizard links directly
   against the system's libcrypto and libtls (or libssl) -- the same
   libraries that sshd, curl, and your package manager already depend
   on.  The output is the same `devices.json` and `tinytuya.json`
   that tinytuya produces, so existing workflows that consume those
   files keep working.

6. **Predictable, auditable behavior.**  A C library with a manpage, a
   clean header, and no magic.  The entire public API fits in one
   header file.  You can read it, understand it, and trust it on a
   system where reliability matters -- a production IoT gateway, a
   brewery controller, an HVAC system.

7. **Familiar API -- if you know tinytuya, you know seatuya.**  The
   function names, argument order, and semantics deliberately mirror
   tinytuya's `Device` class: `tuya_open`, `tuya_refresh`,
   `tuya_set_bool`, `tuya_set_int`, `tuya_ping`, `tuya_reconnect`,
   etc.  Anyone who has used tinytuya can read seatuya code (C or
   newLISP) and understand it immediately, and vice versa.  The API
   mapping table in the "Device classes" section below shows the
   correspondence line by line.  This means porting tinytuya scripts
   to C or newLISP is mechanical translation, not a learning curve.

## What is included

**Library (C ABI):**

| File | Description |
|------|-------------|
| `libseatuya.so` / `libseatuya.a` | shared and static library |
| `seatuya/seatuya.h` | public header (pure C17) |
| `seatuya.3` | section 3 manpage |
| `libseatuya_cloud.so` | HTTPS for the cloud client (libtls or OpenSSL), loaded by `tuya_cloud_use_https`; `SEATUYA_CLOUD_LIB` names it for an uninstalled tree |
| `seatuya.conf.5`, `tinytuya.json.5` | the configuration files: the devices' credentials (TOML) and the cloud credentials (JSON) |
| `tuya_cloud.3`, `tuya_report.3`, `seatuya_class.3` | the cloud client, the reports of unknown models, the class layer |
| `seatuya-device.5`, `tuya-cloud.json.5`, `seatuya-report.journal.5` | the model files, the cloud's replies, the report journal |

**newLISP modules:**

| File | Description |
|------|-------------|
| `find-lib.lsp` | cross-platform shared-library discovery |
| `crypto.lsp` | complete libcrypto FFI wrapper (native calls, caller-owned buffers, SHA3, HMAC, PBKDF2, CSPRNG) |
| `libtls.lsp` | libtls FFI wrapper for HTTPS |
| `seatuya.lsp` | newLISP bindings for libseatuya |
| `tuya-devices.lsp` | device classes (OutletDevice, BulbDevice, CoverDevice, ThermostatDevice, SocketDevice, ClimateDevice, DoorbellDevice, IRRemoteControlDevice, InverterHeatPumpDevice, PresenceDetectorDevice) |

**Example programs (C):**

| File | Description |
|------|-------------|
| `seatuya-wizard` | cloud wizard (libtls backend) |
| `seatuya-wizard-openssl` | cloud wizard (OpenSSL backend) |
| `tuyascan` | zero-dependency UDP broadcast scanner (also cross-compiles for Windows) |

**Programs (installed):**

| File | Description |
|------|-------------|
| `cloud2dev` (`cloud2dev.1`) | a device's thing model from the Tuya cloud, or a saved one, as a `.device` file |
| `seatuya-report` (`seatuya-report.1`) | installs the models of your devices seatuya does not know and, only on your yes, sends them; the address is `--with-report-url` or `-u` (none by default) |
| `seatuya-collect` (`seatuya-collect.8`) | the CGI receiver of those reports; `PRIVACY` says what is held |

**Example programs (newLISP):**

| File | Description |
|------|-------------|
| `sousvide-ramp.lsp` | ramp controller, pure newLISP via FFI |
| `seatuya-wizard.lsp` | full tinytuya wizard clone in newLISP |

### sousctl

sousctl, the local controller for Inkbird sous vide cookers (ramps,
holds, a dry run, power off at the end of every chain and on a crash),
is a project of its own, built on libseatuya; its README and its guide
from sealed box to local control (UNBOXING.md) are there.

**Distribution packaging:**

Starter packaging for RPM, Debian, Arch, Alpine, Gentoo, Slackware,
FreeBSD, OpenBSD, NetBSD, and NixOS under `dist/`.
See `README.distributions` for details.

## Configuration files

Device credentials live in `$XDG_CONFIG_HOME/seatuya/seatuya.conf`
(`~/.config/seatuya/seatuya.conf` by default), TOML, one table per device;
sousctl and `examples/sousvide-ramp.lsp` read `[sousvide]`.  The wizards keep the
Tuya cloud credentials in tinytuya's `tinytuya.json`.  See `seatuya.conf(5)`
and `tinytuya.json(5)`.

Both are read by libseatuya (`tuya_conf_load`, `tuya_conf_load_tinytuya`,
`tuya_conf_get`; in newLISP `tuya:conf-load` and friends), whose parsers are
generated by the [hbnf](https://github.com/moebiusV/hbnf) parser generator
from the grammars in `grammars/`.  The generated C is committed, so building
does not need hbnf; after changing a grammar, `make regen-parsers` (with
`HBNF=/path/to/hbnf`) regenerates it.

## Building

```sh
autoreconf -fi         # from a git checkout only
./configure
make
make check             # offline: a fake device on the loopback
make install
```

Nothing is fetched.  The few third-party sources the library needs
(AES, SHA-256, MD5, a JSON tokenizer) are small, vendored in
`src/core/vendor`, and listed in `COPYING`.

`libseatuya_cloud` (HTTPS for the cloud client) is built with libtls when
it is found, else OpenSSL, else as a stand-in whose calls fail with
`TUYA_ERR_STATE`.  The example wizard is built with OpenSSL when it is
found, and with libtls when that is found; `configure` prints a hint with the install
command for your distribution if libtls is missing.  `make fuzz` runs
the frame decoders under libFuzzer (clang, ASan, UBSan).

## Dependencies

**Required:**

| Dependency | Notes |
|------------|-------|
| C17 compiler | gcc 8+, clang 6+ |
| GNU autotools | autoconf, automake, libtool (only when building from a git checkout; release tarballs ship a pre-generated configure) |

**Optional:**

| Dependency | Notes |
|------------|-------|
| OpenSSL or LibreSSL | for `libseatuya_cloud` (cloud client HTTPS) and the example wizard |
| libtls | preferred for `libseatuya_cloud`; for the libtls wizard variant |
| clang with libFuzzer | for `make fuzz` |
| newLISP 10.7+ | for the newLISP examples and modules |

## Using from other languages

The whole point of seatuya is that you do not need to use C.  After
`make install`, any language with FFI can load `libseatuya.so` and call
its functions.  The API uses only C types: pointers to opaque structs,
char pointers, ints, and enums.

The newLISP device classes (`tuya-devices.lsp`) show what this looks
like in practice.  Controlling a device reads like this:

```newlisp
(load "tuya-devices.lsp")

(new TuyaDevice 'd)
(d "3.4" "192.168.1.100" device-id local-key)

; turn on switch (data point 1)
(println (d:turn-on 1))

; query all data points
(println (d:status))

(d:destroy)
(delete 'd)
```

No buffer management, no byte counting, no pointer arithmetic.
The high-level methods (`turn-on`, `turn-off`, `set-value`,
`status`) each perform a complete round-trip internally and return the
device's answer as JSON text, or nil on failure; `heartbeat` and
`reconnect` return true or nil.

For comparison, the same thing in C:

```c
#include <seatuya/seatuya.h>
#include <stdio.h>

tuya_device_t *d;

if (tuya_open(&d, device_id, "192.168.1.50", local_key, "3.4") != TUYA_OK)
        return 1;

const char *json;

/* turn on switch (data point 1); the device's answer, as it sent it */
if (tuya_set_bool(d, 1, 1) == TUYA_OK && tuya_status_json(d, &json) == TUYA_OK)
        printf("%s\n", json);

/* query all data points */
if (tuya_refresh(d) == TUYA_OK && tuya_status_json(d, &json) == TUYA_OK)
        printf("%s\n", json);

tuya_free(d);   /* every string it gave goes with it */
```

The same approach works in Python ctypes, Lua FFI, Ruby FFI, Tcl,
Zig, Nim, Racket, Janet, or anything else that can call C functions.
`seatuya.lsp` is under 250 lines.  A wrapper in your language of choice
would be about the same.

### Data points and the interaction cycle

Every Tuya device exposes its state through numbered **data points**
(DPs).  A DP is just an integer key with a typed value -- boolean,
integer, string, or enum.  DP 1 on a smart plug is typically the
power switch (true/false).  DP 2 on a cover motor might be the
position (0-100).  DP 103 on an Inkbird sous vide is the target
temperature (integer, Celsius times 10).  The numbers are
device-specific, assigned by the manufacturer, and discoverable
through the Tuya cloud API or by querying the device directly.

The Tuya local protocol treats every interaction the same way,
regardless of device type.  To change a DP value or query the
device's current state, the caller performs a five-step round-trip:

1. **Generate payload** -- build the JSON structure the device
   expects for the command type (`CONTROL` to set a value,
   `DP_QUERY` to read state), embedding the device ID and the
   DP key-value pair.
2. **Build message** -- encrypt and frame the payload into a Tuya
   protocol packet using the device's local key.
3. **Send** -- write the packet to the TCP socket.
4. **Receive** -- read the device's response packet.
5. **Decode** -- decrypt and extract the JSON response.

### The layers: the abstraction leaks on purpose

seatuya lets you speak the protocol at four layers, and every layer
stays open: a program can use the high one for most things and drop to
a lower one for the case the high one does not model, on the same
handle.  Each layer hides one kind of detail.

| Layer | What it hides | Calls |
|---|---|---|
| 1. Bytes | nothing: the socket, the handshake a step at a time, every frame seen | `tuya_connect_tcp`, `tuya_session_begin`, `tuya_session_end`, `tuya_send`, `tuya_recv`, `tuya_set_trace` |
| 2. Frames | encryption and framing | `tuya_frame_build`, `tuya_recv_frame`, `tuya_frame_decode`, `tuya_status_json` |
| 3. Round trips, by DP number | the five steps, retries, reconnection | `tuya_refresh`, the `tuya_dp_*` accessors, `tuya_set_bool` and the other `tuya_set_*`, `tuya_write_begin` ... `tuya_write_commit`, `tuya_ping` |
| 4. Named methods | which DP number means what | the newLISP device classes in `tuya-devices.lsp` |

Layer 2, the five steps by hand, in C:

```c
/* set DP 1 to true (turn on a smart plug) */
unsigned char buf[TUYA_MAX_FRAME];
int n = tuya_frame_build(d, TUYA_CMD_CONTROL, "{\"1\":true}", buf, sizeof buf);
tuya_send(d, buf, n);
n = tuya_recv_frame(d, buf, sizeof buf, 0);
tuya_frame_decode(d, buf, n);
/* tuya_status_json(d, &json) gives the device's reply as it sent it;
   the tuya_dp_* accessors read its data points */
```

(`tuya_frame_build` with a NULL payload makes the command's usual
payload for the device.)

That is a lot of boilerplate for "turn on the plug".  Every
interaction follows exactly the same pattern -- the only things that
change are the command type, the DP number, and the value.  So layer 3
wraps the entire cycle into single calls:

```c
/* same thing, layer 3 */
if (tuya_set_bool(d, 1, 1) != TUYA_OK)
        fprintf(stderr, "%s\n", tuya_errstr(tuya_errno(d)));

/* several DPs in one frame */
tuya_write_begin(d);
tuya_write_bool(d, 1, 1);
tuya_write_int(d, 2, 500);
tuya_write_commit(d);

/* read them all */
tuya_refresh(d);
for (int i = 0; i < tuya_dp_count(d); i++)
        printf("%d = %d\n", tuya_dp_id_at(d, i), tuya_dp_int_at(d, i));
```

The layer-3 calls do the full round trip internally, using the
credentials and the buffers kept on the device handle, and return a
status code (`TUYA_OK`, or a negative `TUYA_ERR_*` that `tuya_errstr`
names).  Strings they give back belong to the handle; nothing is for the
caller to free.

### From data points to named methods

The high-level C functions still require the caller to know the raw
DP numbers.  That is fine for a C program that controls one specific
device, but for a general-purpose library it helps to have one more
layer: named methods that map human-readable operations to the right
DP for each device category.

In newLISP, the device classes provide this.  Each class knows
its own DP layout and exposes named methods:

```newlisp
; Raw DP -- you need to know that DP 1 is the power switch, DP 22 is brightness, DP 24 is colour:
(d:set-value 1 true)
(d:set-value 22 500)
(d:set-value 24 "00dc004603e8")

; Named methods -- the class knows the DP numbers:
(my-bulb:turn-on)
(my-bulb:set-brightness 500)
(my-bulb:set-colour 255 0 0)    ; RGB, converted to HSV hex internally
```

The progression is: bytes on the socket -> frames (5 steps) -> round
trips (1 call, DP number) -> named device method (1 call, no DP
number), each layer hiding exactly one kind of detail, and each still
reachable from the one above it: `d:handle` is the raw handle.

## Device classes (newLISP)

`tuya-devices.lsp` provides high-level device classes using newLISP's
context-based OOP (`new`/`delete`).  Each class maps convenience methods
to the correct data point (DP) numbers for a device category, so you
write `my-plug:turn-on` instead of raw `set-value` calls.

### Relationship to tinytuya

tinytuya (Python) has three built-in device classes -- `OutletDevice`,
`BulbDevice`, and `CoverDevice` -- plus a base `Device` class with
`set_value()`, `set_status()`, and `status()`.  Additional device types
(`ThermostatDevice`, `IRRemoteControlDevice`, `DoorbellDevice`,
`ClimateDevice`, and others) live in tinytuya's community-contributed
`Contrib` module.

seatuya mirrors this in `tuya-devices.lsp`:

- **`TuyaDevice`** is the base class, equivalent to tinytuya's `Device`.
  `d:set-value`, `d:status`, `d:turn-on` are the equivalents of
  `d.set_value()`, `d.status()`, `d.turn_on()`.

- **`OutletDevice`**, **`BulbDevice`**, **`CoverDevice`**, etc. are
  subclasses (via `new`) that add named methods with hardcoded DP
  numbers.  `OutletDevice`, `BulbDevice`, and `CoverDevice` follow the
  same DP mappings as tinytuya's core classes.  The remaining classes
  follow their counterparts in tinytuya's community-contributed
  `Contrib` module.

Read-only devices like humidity sensors or air quality monitors work
through `my-dev:status` on any device class but lack named getters.
There is no generic `SensorDevice` yet.

### API mapping

The API mirrors tinytuya's `Device` class closely enough that the
mapping is mechanical.  If you know tinytuya, you already know
seatuya -- just change the syntax.

**Base TuyaDevice (lifecycle and connection):**

| tinytuya (Python) | seatuya (C) | seatuya (newLISP) |
|--------------------|-------------|---------------------|
| `d = Device(id, addr, key, ver)` | `tuya_open(&d, id, addr, key, ver)` | `(new TuyaDevice 'd) (d ver addr id key)` |
| *(incremental setup)* | `tuya_new(&d, ver)` | *(use tuya:new directly)* |
| *(incremental setup)* | `tuya_set_credentials(d, id, key)` | *(use tuya:set-credentials directly)* |
| *(incremental setup)* | `tuya_connect(d, addr, 0)` (it negotiates 3.4 and 3.5) | *(use tuya:connect-port directly)* |
| `d.close()` | `tuya_disconnect(d)` | `(d:destroy)` |
| `del d` | `tuya_free(d)` | `(d:destroy) (delete 'd)` |

**Round trips:**

| tinytuya (Python) | seatuya (C) | seatuya (newLISP) |
|--------------------|-------------|---------------------|
| `d.turn_on(switch)` | `tuya_set_bool(d, dp, 1)` | `(d:turn-on dp)` |
| `d.turn_off(switch)` | `tuya_set_bool(d, dp, 0)` | `(d:turn-off dp)` |
| `d.set_value(dp, value)` | `tuya_set_bool(d, dp, val)` | `(d:set-value dp val)` |
| | `tuya_set_int(d, dp, val)` | *(type auto-detected)* |
| | `tuya_set_str(d, dp, val)` | |
| | `tuya_set_number(d, dp, "2.5")` (a number as text) | |
| `d.set_multiple_values(...)` | `tuya_write_begin`, `tuya_write_*`, `tuya_write_commit` | *(use tuya:write-begin ... directly)* |
| `d.status()` | `tuya_refresh(d)`, then `tuya_status_json(d, &s)` or the `tuya_dp_*` accessors | `(d:status)` |
| `d.heartbeat()` | `tuya_ping(d)` | `(d:heartbeat)` |
| *(retry in transport layer)* | `tuya_reconnect(d)` | `(d:reconnect)` |

The round trips return `TUYA_OK` or a negative `TUYA_ERR_*`
(`tuya_errstr` names it); the answer is read from the handle.  The
newLISP methods return the device's answer as JSON text, or nil;
`heartbeat` and `reconnect` return true or nil.

**Credential and state getters:**

| tinytuya (Python) | seatuya (C) | seatuya (newLISP) |
|--------------------|-------------|---------------------|
| `d.id` | `tuya_device_id(d, &s)` | `d:id` |
| `d.local_key` | `tuya_local_key(d, &s)` | `d:local-key` |
| `d.address` | `tuya_host(d, &s)` | `d:host` |
| `d.version` | `tuya_protocol_name(tuya_protocol(d), &s)` | `d:version` |
| *(n/a)* | `tuya_session(d)` | `(tuya:session d:handle)` |
| *(n/a)* | `tuya_socket(d)` | `(tuya:socket d:handle)` |
| *(n/a)* | `tuya_errno(d)` | `(tuya:errno d:handle)` |

**Low-level (no tinytuya equivalent -- for pipelining or custom commands):**

| seatuya (C) | seatuya (newLISP) |
|-------------|---------------------|
| `tuya_frame_build(d, cmd, payload, buf, cap)` | `(tuya:frame-build d:handle cmd payload)` |
| `tuya_send(d, buf, len)` | `(tuya:send-raw d:handle bytes)` |
| `tuya_recv_frame(d, buf, cap, minsize)` | `(tuya:recv-frame d:handle)` |
| `tuya_frame_decode(d, buf, len)` | `(tuya:frame-decode d:handle frame)` |

tinytuya's `set_value` accepts any Python type and serializes it.
The C API splits this into four typed functions because C has no
dynamic typing.  The newLISP `TuyaDevice:set-value` (and `tuya:set-dp`
underneath) inspects the value and dispatches to the right C function.

Every string a C call returns belongs to the handle (or is static), and
stays good until the next call on that handle: nothing is the caller's
to free.

### Architectural difference

tinytuya bundles connection management, credentials, message framing,
and device semantics into a single `Device` object.  seatuya splits
these across two layers:

1. **`libseatuya` (C)** -- transport, encryption, framing, credential
   storage, and round-trip operations (`tuya_refresh`, `tuya_set_*`,
   the batched `tuya_write_*`, `tuya_ping`).
2. **`tuya-devices.lsp` (newLISP)** -- `TuyaDevice` base class (mirrors
   tinytuya's `Device` with `d:turn-on`, `d:status`, etc.) plus device
   subclasses with DP mappings and named methods.

`seatuya.lsp` is a thin FFI wrapper that imports the C functions into
newLISP.  `TuyaDevice` wraps those into `obj:method` form so the API
reads identically across Python, C, and newLISP.

Each device instance is a newLISP context cloned via `new`.  You can
always reach through to the raw handle with `d:handle` and call
`tuya:` functions directly -- the abstraction is a convenience, not a
cage.

### Supported device types

| Class | tinytuya equivalent | Key methods |
|-------|---------------------|-------------|
| `OutletDevice` | `OutletDevice` (core) | `turn-on`, `turn-off`, `set-dimmer` |
| `BulbDevice` | `BulbDevice` (core) | `set-colour`, `set-brightness-pct`, `set-colourtemp-pct`, `set-white` |
| `CoverDevice` | `CoverDevice` (core) | `open-cover`, `close-cover`, `stop-cover`, `set-position` |
| `ThermostatDevice` | `ThermostatDevice` (contrib) | `set-temperature`, `set-mode`, `get-temperature` |
| `SocketDevice` | `SocketDevice` (contrib) | `turn-on`, `turn-off`, `get-energy` |
| `ClimateDevice` | `ClimateDevice` (contrib) | `set-temperature`, `set-mode`, `set-fan-speed` |
| `DoorbellDevice` | `DoorbellDevice` (contrib) | `set-volume`, `set-motion-switch`, `set-motion-sensitivity` |
| `IRRemoteControlDevice` | `IRRemoteControlDevice` (contrib) | `study-start`, `study-end`, `send-button`, `send-key` |
| `InverterHeatPumpDevice` | `InverterHeatPumpDevice` (contrib) | `set-target-temp`, `set-silence-mode`, `get-inlet-temp` |
| `PresenceDetectorDevice` | `PresenceDetectorDevice` (contrib) | `set-sensitivity`, `set-near-detection`, `set-far-detection` |

All classes also support `status` (query all DPs), `reconnect`
(re-establish a dropped connection, including session negotiation
for protocol 3.4+), and `destroy` (disconnect and free the handle).

### Example: smart plug

```newlisp
(load "tuya-devices.lsp")

(new OutletDevice 'my-plug)
(my-plug "3.3" "192.168.1.50" "device-id" "local-key")
(my-plug:turn-on)
(my-plug:status)
(my-plug:turn-off)
(my-plug:destroy)
(delete 'my-plug)
```

### Example: RGB bulb

```newlisp
(new BulbDevice 'my-bulb)
(my-bulb "3.4" "192.168.1.51" "device-id" "local-key")
(my-bulb:turn-on)
(my-bulb:set-colour 255 0 0)    ; red
(my-bulb:set-brightness-pct 50) ; half brightness
(my-bulb:set-white 500 500)     ; white mode, mid brightness + temp
(my-bulb:destroy)
(delete 'my-bulb)
```

### Example: thermostat with custom DP map

```newlisp
;; Default DPs: 1=switch, 2=target, 3=current, 4=mode, scale=10
;; Override for a device that uses different DP numbers:
(new ThermostatDevice 'my-therm)
(my-therm "3.3" "192.168.1.52" "dev-id" "key"
           2 16 24 4 1)         ; switch=2, target=16, current=24, mode=4, scale=1
(my-therm:set-temperature 72)
(my-therm:get-temperature)      ; reads current temp from device
(my-therm:destroy)
(delete 'my-therm)
```

### Example: Inkbird sous vide (custom DP map)

The `sousvide-ramp.lsp` example uses `ThermostatDevice` with Inkbird's
non-standard DP numbers (101-110 instead of the usual 1-4):

```newlisp
(new ThermostatDevice 'sv)
(sv version ip device-id local-key
    101 103 104 102 10)           ; power=101, target=103, current=104, status=102, scale=10
(power-on)                        ; wrapper around (sv:turn-on)
(set-temperature-f 145.0)         ; wrapper: F->C conversion, then (sv:set-temperature celsius)
(query-status)                    ; wrapper around (sv:status)
(sv:destroy)
(delete 'sv)
```

The named wrappers (`power-on`, `set-temperature-f`, `query-status`)
are application-level functions that call the device methods, which call
`tuya:set-value`, which calls the raw FFI.  Each layer hides the right
details: the device class hides DP numbers, the convenience functions
hide temperature conversion, the FFI wrapper hides buffers.

### DP number customization

Every constructor accepts optional DP number overrides for devices that
use non-standard mappings.  The defaults match the most common Tuya
device configurations, as documented by tinytuya.

## Related projects

The Tuya local protocol has been reverse-engineered and implemented
by many projects across different languages.  seatuya was first built
on tuyapp, checks its wire format against tinytuya, and takes its API
design from tinytuya, but the broader
ecosystem deserves credit -- the collective work of these projects is
what makes local Tuya control possible at all.

| Project | Language | Notes |
|---------|----------|-------|
| [tinytuya](https://github.com/jasonacox/tinytuya) | Python | Widely used local-control library. seatuya's API, device classes, DP mappings, and device subclass hierarchy are modeled directly on tinytuya. |
| [tuyapp](https://github.com/gordonb3/tuyapp) | C++ | Protocol implementation that seatuya wrapped until its C core replaced it; seatuya's first 48 calls were shaped around it. |
| [tuya-local](https://github.com/make-all/tuya-local) | Python | Home Assistant custom integration for local control. |
| [tuyapi](https://github.com/codetheweb/tuyapi) | Node.js | One of the earliest local-control implementations. |
| [TuyaOpen](https://github.com/tuya/TuyaOpen) | C | Tuya's official open-source SDK for embedded development. |
| [tuyaha](https://github.com/PaulAnnekov/tuyaha) | Python | Cloud-only Tuya API wrapper. |
| [localtuya](https://github.com/rospogrigio/localtuya) | Python | Another Home Assistant integration for local control. |
| [tuya-mqtt](https://github.com/TheAgentK/tuya-mqtt) | Node.js | MQTT bridge for Tuya devices. |
| [TuyaOS](https://developer.tuya.com/en/tuyaos) | C | Tuya's commercial embedded OS (closed source, listed for context). |

seatuya's contribution is a protocol implementation in plain C with a
C ABI that makes the protocol accessible from any language with FFI, plus a device-class hierarchy
(inspired by tinytuya) that maps named operations to raw DP numbers.

## Where seatuya is going

The plan, one step at a time, with everything that works kept working
at every step (POLICIES has the rules):

- done: a test suite that pins what the library does on the wire (a
  pretend device in protocols 3.1 to 3.5, and every call checked against
  it); a pure-C protocol core in place of tuyapp (NEWS lists what changed
  on the wire); status codes, handle-owned strings, typed data points,
  batched writes, raw frames and the handshake a step at a time; one API,
  with v1's Unix names and the new calls' signatures, and no twins
  (0.2.0); bindings for thirty-two languages generated from one description
  of the API (`api/seatuya.api`, which also makes `seatuya.h`), each with
  a hand-written idiomatic layer and a test;
  CI on every push (glibc, musl static, OpenBSD, the sanitizers and the
  fuzzers);
- next: the other languages, generated the same way; a
  pkg-config file and packages for the distributions.

## License

ISC (see `COPYING`).  The vendored parts compiled into the library keep
their own licences, all permissive: jsmn is MIT, tiny-AES-c is under the
Unlicense, Brad Conte's SHA-256 and MD5 are public domain; `COPYING`
lists them.  `db/` (the device models) derives from tuya-local (MIT; its licence is
`db/LICENSE.tuya-local`); tuya-local itself is not kept in the tree: `make update-db
TUYA_LOCAL_REV=TAG` fetches a release into `vendor/tuya-local` (untracked) and
`make import-tuya-local` brings `db/` up to it.  Earlier versions compiled in tuyapp and so were
GPL-3.0-or-later as a whole; this one has no GPL code in it.
