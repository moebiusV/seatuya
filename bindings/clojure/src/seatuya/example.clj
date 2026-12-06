;; example.clj -- the Clojure binding, read-only: the device [sousvide] of
;; seatuya.conf, its data points, and nothing written.
;;
;;   java --enable-native-access=ALL-UNNAMED -cp clojure.jar:spec.alpha.jar:core.specs.alpha.jar:JAVA-CLASSES:src \
;;        clojure.main -m seatuya.example
;;
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
(ns seatuya.example
  (:require [seatuya.core :as t]))

(defn -main [& _]
  (println "seatuya" (t/version))
  (try
    (with-open [d (t/from-config "sousvide")]
      (println (str "device " (t/device-id d) " at " (t/host d) ", protocol " (t/protocol d)))
      (doseq [[n v] (t/refresh d)]
        (println "dp" n "=" (pr-str v))))
    (catch Exception e
      (binding [*out* *err*] (println "example:" (.getMessage e)))
      (System/exit 1))))
