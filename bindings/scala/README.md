# Scala binding for libseatuya

Scala 2.11 or later on Java 22 or later, over the Java binding
(`bindings/java`): Scala runs on the same JVM, so the raw layer is that
binding's generated `SeatuyaFFI`, used as it is.  `seatuya/Seatuya.scala`
is the idiomatic layer, by hand, in the package `seatuya`.

Compile the Java binding, then the Scala one against it, and run with
native access allowed:

```sh
javac -d classes ../java/org/seatuya/*.java
scalac -cp classes -d classes seatuya/Seatuya.scala
java --enable-native-access=ALL-UNNAMED -cp classes:scala-library.jar YourMain
```

## Usage

```scala
import seatuya._

Device.using(Device(deviceId, "192.168.1.50", localKey, version = "3.5")) { d =>
  d.refresh()                     // SortedMap(1 -> Bool(true), 2 -> Whole(450), 3 -> Text("hello"))
  d.set(1, true)                  // one data point
  d.write(1 -> true, 2 -> 500)    // several, in one frame
  d.trace((sent, frame) => println(s"$sent ${frame.length}"))
}

Device.using(Device.fromConfig("sousvide"))(_.get(102))   // Option[Value]
```

A value is a `Value`: `Bool`, `Whole`, `Real` or `Text` (an object or
array as its text), which pattern matching takes apart; implicit
conversions let a `Boolean`, `Int`, `Long`, `Double` or `String` stand
for one when writing.  A device wraps the Java `Device`, an
`AutoCloseable`: `Device.using` closes it, and the garbage collector one
that was forgotten.  A failed call throws
`org.seatuya.SeatuyaException`, which the extractor `Failed` names:

```scala
Try(d.ping()) match {
  case Failure(Failed(Reason.Timeout)) => ...
  case Failure(Failed(r))              => println(Seatuya.errstr(r.code))
  case _                               =>
}
```

`Reason` has a case object for each `TUYA_ERR_*` status.  The lower
layers stay open: `frameBuild`, `sendRaw`, `recvFrame`, `frameDecode`,
and `d.handle` for any function of `SeatuyaFFI`.  `Config` reads
seatuya.conf, or a tinytuya.json with `tinytuya = true`.

`seatuya/Example.scala` is a read-only session: it opens the device
`[sousvide]` of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/TestScala.scala`, run by `make check` when `scalac` and
`javac` (22 or later) are installed: the Java binding is compiled with
`-Werror`, this one with `-Xfatal-warnings -deprecation -feature
-unchecked`, and it is driven against `tests/fakedev` in protocols 3.3
and 3.5 (the scenario every binding's test follows), through the raw
layer's handshake, and with seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
