; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
; conf.lsp -- tuya:conf-* in seatuya.lsp give, over newLISP's FFI, what
; libseatuya's tuya_conf_* give (tests/conf_test.c checks those).
; Run by make check with SEATUYA_LIB and SEATUYA_LSP_DIR set.

(load (string (env "SEATUYA_LSP_DIR") "/seatuya.lsp"))

(set 'failed 0 'dir (string (or (env "srcdir") ".") "/conf/"))

(define (check name got want)
  (if (= got want)
    (println "PASS: " name)
    (begin (println "FAIL: " name ": got " got ", want " want) (inc failed))))

(let (c (tuya:conf-load (string dir "good-two-tables.conf")))
  (check "read" (tuya:conf-error c) nil)
  (check "ip" (tuya:conf-get c "sousvide" "ip") "10.0.0.2")
  (check "version as written" (tuya:conf-get c "kettle" "version") "3")
  (check "absent" (tuya:conf-get c "kettle" "ip") nil)
  (check "no table" (tuya:conf-get c nil "ip") nil)
  (tuya:conf-free c))

(let (c (tuya:conf-load (string dir "good-escapes.conf")))
  (check "escapes" (tuya:conf-get c "sousvide" "device_id")
         "tab\there \"q\" \195\169 \240\159\152\128")
  (tuya:conf-free c))

(let (c (tuya:conf-load (string dir "bad-dup-key.conf")))
  (check "error" (tuya:conf-error c) (string dir "bad-dup-key.conf:3:1: ip is given twice"))
  (check "no values" (tuya:conf-get c "sousvide" "ip") nil)
  (tuya:conf-free c))

(let (c (tuya:conf-load-tinytuya (string dir "good-tinytuya.json")))
  (check "json" (tuya:conf-get c nil "apiRegion") "us")
  (tuya:conf-free c))

(println failed " failed")
(exit (if (= failed 0) 0 1))
