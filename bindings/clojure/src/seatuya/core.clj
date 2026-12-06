;; seatuya/core.clj -- the Clojure binding of libseatuya: plain data
;; over the Java binding (bindings/java), which Clojure uses as it is.
;;
;;   (require '[seatuya.core :as t])
;;   (with-open [d (t/open device-id "192.168.1.50" local-key {:version "3.5"})]
;;     (t/refresh d)                       ;=> {1 true, 2 450, 3 "hello"}
;;     (t/set-dp! d 1 true)                ; one data point
;;     (t/write! d {1 true, 2 500}))       ; several, in one frame
;;   (with-open [d (t/from-config "sousvide")] (t/dp d 102))
;;
;; A device is the Java Device, an AutoCloseable: with-open closes it, and
;; the garbage collector one that was forgotten.  A failed call throws
;; org.seatuya.SeatuyaException; (error-kind e) names it as a keyword
;; (:timeout, :connect, :state ...).  A value is a boolean, a number or a
;; string (an object or array as its text).  The raw layer stays open:
;; (.handle d) for any function of org.seatuya.SeatuyaFFI.  Run with
;; --enable-native-access=ALL-UNNAMED and the Java binding's classes on
;; the classpath.
;;
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
(ns seatuya.core
  (:require [clojure.string :as str])
  (:import (org.seatuya Config Device SeatuyaException SeatuyaFFI SeatuyaFFI$Err)
           (java.util Map NoSuchElementException)
           (java.util.function BiConsumer)))

(defn version
  "The library's version, \"0.2.0\"."
  [] (SeatuyaFFI/tuya_version))

(defn error-code
  "The TUYA_ERR_* status of a SeatuyaException."
  [^SeatuyaException e] (.-code e))

(defn error-kind
  "A SeatuyaException's status as a keyword: :inval, :connect, :timeout,
  :state ...; nil for none that is known."
  [^SeatuyaException e]
  (when-let [^SeatuyaFFI$Err m (.err e)]
    (keyword (str/lower-case (str/replace (.name m) #"^ERR_" "")))))

(defn errstr
  "A TUYA_ERR_* status in words: \"timed out\"."
  [code] (SeatuyaFFI/tuya_errstr (int code)))

(defn open
  "A device, connected to host.  Options: :version (\"3.3\"), :port (0, the
  protocol's), :timeout-ms (the library's), :connect (true)."
  (^Device [device-id host local-key] (open device-id host local-key {}))
  (^Device [device-id host local-key {:keys [version port timeout-ms connect]
                                      :or {version "3.3" port 0 timeout-ms -1 connect true}}]
   (Device. ^String device-id ^String host ^String local-key ^String version
            (int port) (int timeout-ms) (boolean connect))))

(defn from-config
  "The device [name] of seatuya.conf at path (nil: the usual place)."
  (^Device [name] (from-config name nil))
  (^Device [name path] (Device/fromConfig ^String name ^String path)))

(defn close "Frees the device; it may be called more than once." [^Device d] (.close d))

(defn device-id [^Device d] (.deviceId d))
(defn host [^Device d] (.host d))
(defn protocol "The protocol's name, \"3.5\"." [^Device d] (.protocol d))
(defn session "The session's state, a TUYA_SESSION_* value." [^Device d]
  (.value (.session d)))
(defn connected? [^Device d] (.isConnected d))
(defn established? [^Device d] (.isEstablished d))
(defn reconnect! [^Device d] (.reconnect d))
(defn disconnect! [^Device d] (.disconnect d))

(defn dps
  "The data points the last exchange left, as a map by number."
  [^Device d] (into (sorted-map) (.dps d)))

(defn refresh
  "Asks the device for its data points, as a map by number."
  [^Device d] (into (sorted-map) (.refresh d)))

(defn dp
  "One data point's value, or not-found (nil) when the device has none."
  ([^Device d n] (dp d n nil))
  ([^Device d n not-found]
   (try (.get d (int n))
        (catch NoSuchElementException _ not-found))))

(defn- narrow
  "An integer that fits an int as one (Java writes a Long as a number)."
  [v]
  (if (and (integer? v) (<= Integer/MIN_VALUE v Integer/MAX_VALUE)) (int v) v))

(defn write!
  "Writes a map of data points, number to value, in one frame, in the order
  of the numbers."
  [^Device d values]
  (.write d ^Map (into (sorted-map) (map (fn [[k v]] [(int k) (narrow v)])) values)))

(defn set-dp!
  "Writes one data point."
  [^Device d n value] (write! d {n value}))

(defn ping! "Sends a heartbeat and waits for its answer." [^Device d] (.ping d))
(defn status-json "The last answer as the device sent it, or nil." [^Device d] (.statusJson d))

(defn frame-build
  "An encrypted frame (a byte array) for cmd, a TUYA_CMD_* value, with
  payload (nil: the command's own)."
  ([^Device d cmd] (frame-build d cmd nil))
  ([^Device d cmd payload] (.frameBuild d (int cmd) ^String payload)))

(defn frame-decode! "Decrypts a received frame and keeps its data points." [^Device d frame]
  (.frameDecode d ^bytes frame))

(defn send-raw! "Sends bytes as they are; how many were sent." [^Device d bytes]
  (.sendRaw d ^bytes bytes))

(defn recv-frame
  "Receives one whole frame (a byte array), of min-size bytes at least."
  ([^Device d] (recv-frame d 0))
  ([^Device d min-size] (.recvFrame d (int min-size))))

(defn trace!
  "(f sent? frame) for every frame sent or received, frame a byte array; nil
  stops it.  An error in f goes no further."
  [^Device d f]
  (.trace d (when f (reify BiConsumer (accept [_ sent frame] (f sent frame))))))

;; seatuya.conf (seatuya.conf(5)), or a tinytuya.json: an AutoCloseable

(defn load-config
  "The file at path (nil: the usual place); option :tinytuya (false)."
  (^Config [] (load-config nil))
  (^Config [path] (Config. ^String path))
  (^Config [path {:keys [tinytuya]}] (Config. ^String path (boolean tinytuya))))

(defn config-get
  "key in [table] (nil: tinytuya.json's top level), or nil."
  [^Config c table key] (.get c ^String table ^String key))
