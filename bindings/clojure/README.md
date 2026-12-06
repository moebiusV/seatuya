# Clojure binding for libseatuya

Clojure 1.10 or later on Java 22 or later, over the Java binding
(`bindings/java`): Clojure runs on the same JVM, so the raw layer is that
binding's generated `SeatuyaFFI`, used as it is.  `src/seatuya/core.clj`
is the idiomatic layer, by hand: plain data (maps by data point number,
keywords for errors), and no wrapper class, since the Java `Device` is
an `AutoCloseable` that `with-open` closes.

Compile the Java binding, then run with its classes on the classpath and
native access allowed:

```sh
javac -d classes ../java/org/seatuya/*.java
java --enable-native-access=ALL-UNNAMED -cp clojure.jar:classes:src clojure.main script.clj
```

## Usage

```clojure
(require '[seatuya.core :as t])

(with-open [d (t/open device-id "192.168.1.50" local-key {:version "3.5"})]
  (t/refresh d)                  ;=> {1 true, 2 450, 3 "hello"}
  (t/set-dp! d 1 true)           ; one data point
  (t/write! d {1 true, 2 500})   ; several, in one frame
  (t/trace! d (fn [sent? frame] (println sent? (alength frame)))))

(with-open [d (t/from-config "sousvide")]
  (t/dp d 102))                  ; one value, or nil
```

A failed call throws `org.seatuya.SeatuyaException`; `(t/error-kind e)`
names it as a keyword (`:timeout`, `:connect`, `:state` ...) and
`(t/error-code e)` is the `TUYA_ERR_*` status.  A value is a boolean, a
number or a string (an object or array as its text).  Integers are
written as integers, which the Java layer would take for numbers if they
were `Long`s.  The lower layers stay open: `frame-build`, `send-raw!`,
`recv-frame`, `frame-decode!`, and `(.handle d)` for any function of
`SeatuyaFFI`.  `load-config` and `config-get` read seatuya.conf, or a
tinytuya.json with `{:tinytuya true}`.

`src/seatuya/example.clj` is a read-only session: it opens the device
`[sousvide]` of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_clojure.clj`, run by `make check` when `clojure`
and `javac` (22 or later) are installed: the binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), through the raw layer's handshake, and with seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
