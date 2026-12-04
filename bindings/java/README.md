# Java binding for libseatuya

Java 22 or later: the binding uses the Foreign Function and Memory API
(`java.lang.foreign`), so there is no JNI and no C to compile.  It needs
libseatuya installed (`make install`), or `SEATUYA_LIB` set to its path,
and the JVM run with `--enable-native-access=ALL-UNNAMED` (or your
module's name).  The package is `org.seatuya`, in two layers:

- **`SeatuyaFFI`, the raw layer**: every call of the C library as a static
  method under its C name, made by `tools/genapi` from `api/seatuya.api`
  (`make api`); `make check` fails when it differs from what the
  description makes.  A handle is a `MemorySegment` (null for NULL); a
  string is a `String`, and one the caller must free is copied and freed
  for you; bytes are a `byte[]`; an out argument is a one-element array
  the call fills (`MemorySegment[] out = new MemorySegment[1];
  tuya_new(out, TUYA_PROTO_V35)`); a buffer the call fills is a `byte[]`
  whose length is its capacity; the trace callback is the functional
  interface `SeatuyaFFI.TraceFn`.  Each C enum is also a Java enum
  (`SeatuyaFFI.Err.ERR_TIMEOUT.value`, `SeatuyaFFI.Err.of(code)`).
- **`Device`, `Config` and `SeatuyaException`, the idiomatic layer**, by
  hand.

## Usage

```java
import org.seatuya.Device;

try (Device d = new Device(deviceId, "192.168.1.50", localKey, "3.5")) {
    System.out.println(d.refresh());    // {1=true, 2=450, 3=hello}
    d.set(1, true);                     // one data point
    d.write(Map.of(1, true, 2, 500));   // several, in one frame
}

try (Device k = Device.fromConfig("sousvide")) { ... }   // from seatuya.conf
```

A failed call throws `SeatuyaException`, an unchecked exception whose
`code` is the `TUYA_ERR_*` status.  The lower layers stay open:
`frameBuild`, `sendRaw`, `recvFrame`, `frameDecode` and
`trace((sent, frame) -> ...)` on the same device, and `handle()` for any
call of `SeatuyaFFI`.  A device dropped without `close()` is freed when
it is collected.

`pom.xml` builds a jar with Maven (`mvn package`); `Example.java` shows a
read-only session.

## Tests

`tests/bindings/TestJava.java`, run by `make check` when a JDK of version
22 or later is installed, is compiled with the binding (`-Xlint:all
-Werror`, all but the FFM API's notes about restricted methods) and drives
both layers against the pretend device `tests/fakedev` in protocols 3.3
and 3.5.
