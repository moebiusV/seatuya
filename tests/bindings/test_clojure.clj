;; test_clojure.clj -- the Clojure binding (bindings/clojure) against
;; tests/fakedev: the scenario every binding's test follows.  Run by
;; tests/bindings.sh with the Java binding compiled, and SEATUYA_LIB,
;; FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
;; licence: see COPYING.
(ns test-clojure
  (:require [clojure.string :as str]
            [seatuya.core :as t])
  (:import (java.io BufferedReader InputStreamReader)
           (org.seatuya SeatuyaException SeatuyaFFI)))

(def key* "0123456789abcdef")
(def dev "bfa1b2c3d4e5f60718293a")
(def failed (atom 0))
(def tmp (or (System/getenv "TMPDIR_BIND") "."))

(defn check [name got want]
  (if (= got want)
    (println (str "PASS: " name))
    (do (println (str "FAIL: " name ": got [" (pr-str got) "], want [" (pr-str want) "]"))
        (swap! failed inc))))

(defn text [v] (if (string? v) v (str v)))

;; data points as "1=false 2=-5 3=hello 4=2.5"
(defn show [m] (str/join " " (map (fn [[k v]] (str k "=" (text v))) (sort m))))

;; a fakedev, started and ready: its process
(defn fake [v log]
  (let [p (.start (ProcessBuilder.
                   ^java.util.List
                   [(System/getenv "FAKEDEV") "-v" v "-k" key* "-i" dev "-l" log "-t" "60"
                    "-s" "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}"]))
        out (BufferedReader. (InputStreamReader. (.getInputStream p)))]
    (.readLine out)                     ; "ready"
    p))

(defn stop [^Process p]
  (.destroy p)
  (.waitFor p))

(defn controls [log]
  (->> (str/split-lines (slurp log))
       (keep #(when-let [i (str/index-of % " CONTROL ")] (str/trim (subs % (inc i)))))
       (str/join "|")))

;; opening dev in v: its error as a keyword, or :ok
(defn open-kind [v]
  (try (with-open [_ (t/open dev "127.0.0.1" key* {:version v :timeout-ms 500})] :ok)
       (catch SeatuyaException e (t/error-kind e))))

;; the trace: "out frame,in frame"
(defn trace-line [sent? frame]
  (str (if sent? "out" "in") (when (> (alength ^bytes frame) 20) " frame")))

(defn -main [& _]
  ;; no call of the binding goes through reflection
  (check "no reflection warnings"
         (let [w (java.io.StringWriter.)]
           (binding [*err* w *warn-on-reflection* true]
             (require 'seatuya.core :reload))
           (str w))
         "")
  (check "version" (t/version) "0.2.0")
  (check "enum" (str SeatuyaFFI/TUYA_ERR_TIMEOUT SeatuyaFFI/TUYA_PROTO_V35) "-63")
  (check "errstr" (t/errstr SeatuyaFFI/TUYA_ERR_TIMEOUT) "timed out")
  (check "a bad version" (open-kind "9.9") :inval)

  (doseq [v ["3.3" "3.5"]]
    (let [log (str tmp "/fake-clojure-" v ".log")]
      (check (str v " refused") (open-kind v) :connect)
      (let [f (fake v log)
            d (t/open dev "127.0.0.1" key* {:version v})
            seen (atom [])]
        (check (str v " established") (t/established? d) true)
        (check (str v " device_id") (t/device-id d) dev)
        (check (str v " protocol") (t/protocol d) v)
        (check (str v " refresh") (show (t/refresh d)) "1=false 2=-5 3=hello 4=2.5")
        (check (str v " get 3") (t/dp d 3) "hello")
        (check (str v " absent") (t/dp d 99 ::none) ::none)
        (t/set-dp! d 1 true)
        (t/write! d {3 "world" 2 450})
        (check (str v " after the writes") (show (t/refresh d)) "1=true 2=450 3=world 4=2.5")
        (t/trace! d (fn [sent? frame] (swap! seen conj (trace-line sent? frame))))
        (t/ping! d)
        (t/trace! d nil)
        (check (str v " trace: the heartbeat out, its answer in") (str/join "," @seen) "out frame,in frame")
        (t/send-raw! d (t/frame-build d SeatuyaFFI/TUYA_CMD_DP_QUERY))
        (t/frame-decode! d (t/recv-frame d 30))
        (check (str v " frames by hand") (t/dp d 3) "world")
        (check (str v " status_json") (str/includes? (t/status-json d) "\"world\"") true)
        ;; the last two writes the device is to receive
        (t/set-dp! d 1 false)
        (t/set-dp! d 2 7)
        (t/close d)
        (t/close d)
        (check (str v " closed")
               (try (t/ping! d) :open (catch SeatuyaException e (t/error-kind e)))
               :state)
        (stop f)
        (check (str v " the device received") (controls log)
               "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"))))

  ;; the handshake a step at a time, through the raw layer
  (let [f (fake "3.5" (str tmp "/fake-clojure-hs.log"))
        out (make-array java.lang.foreign.MemorySegment 1)]
    (check "hs new" (SeatuyaFFI/tuya_new out "3.5") 0)
    (let [h (aget out 0)
          buf (byte-array 4096)]
      (check "hs credentials" (SeatuyaFFI/tuya_set_credentials h dev key*) 0)
      (check "hs connect_tcp" (SeatuyaFFI/tuya_connect_tcp h "127.0.0.1" 0) 0)
      (check "hs session_begin" (SeatuyaFFI/tuya_session_begin h) 0)
      (let [n (SeatuyaFFI/tuya_recv_frame h buf 0)]
        (check "hs answer" (pos? n) true)
        (check "hs session_end" (SeatuyaFFI/tuya_session_end h (java.util.Arrays/copyOf buf (max n 0))) 0))
      (check "hs established" (SeatuyaFFI/tuya_session h) SeatuyaFFI/TUYA_SESSION_ESTABLISHED)
      (SeatuyaFFI/tuya_free h))
    (stop f))

  ;; seatuya.conf
  (let [conf (str tmp "/seatuya-clojure.conf")]
    (spit conf (str "[kitchen]\ndevice_id = \"" dev "\"\nlocal_key = \"" key*
                    "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n"))
    (let [f (fake "3.3" (str tmp "/fake-clojure-conf.log"))]
      (with-open [d (t/from-config "kitchen" conf)]
        (check "conf: from_config" (get (t/refresh d) 3) "hello"))
      (stop f))
    (let [c (t/load-config conf)]
      (check "conf: get" (t/config-get c "kitchen" "version") "3.3")
      (check "conf: absent key" (t/config-get c "kitchen" "nothing") nil)
      (.close c)
      (.close c)
      (check "conf: closed"
             (try (t/config-get c "kitchen" "version") :open (catch IllegalStateException _ :closed))
             :closed))
    (check "conf: absent file"
           (try (t/load-config (str tmp "/absent.conf")) :loaded (catch Exception _ :raised))
           :raised))

  (println (str @failed " failed"))
  (shutdown-agents)
  (System/exit (if (zero? @failed) 0 1)))

(-main)
