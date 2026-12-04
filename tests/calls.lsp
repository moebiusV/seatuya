; calls.lsp -- the calls that came in with 0.2.0, through newLISP's FFI and
; seatuya.lsp, against the installed shape of the library (SEATUYA_LIB).
; Run by make check with SEATUYA_LIB and SEATUYA_LSP_DIR set.  Copyright
; (c) 2026 David Walther.  ISC licence: see COPYING.

(load (string (env "SEATUYA_LSP_DIR") "/seatuya.lsp"))

(set 'failed 0)

(define (check name got want)
  (if (= got want)
    (println "PASS: " name)
    (begin (println "FAIL: " name ": got " got ", want " want) (inc failed))))

;; status codes
(check "abi-version" (tuya:abi-version) 1)
(check "errstr OK" (tuya:errstr tuya:OK) "ok")
(check "errstr TIMEOUT" (tuya:errstr tuya:ERR_TIMEOUT) "timed out")
(check "errstr AGAIN" (tuya:errstr tuya:ERR_AGAIN) "would block")
(check "errstr unknown" (tuya:errstr 12345) "unknown error")

(let (d (tuya:alloc "3.3"))
  (check "errno, new" (tuya:errno d) tuya:OK)
  (tuya:set-credentials d "bfa1b2c3d4e5f60718293a" "0123456789abcdef")
  (check "errno, credentials" (tuya:errno d) tuya:OK)
  ; nothing listens on 127.0.0.1:6668 here: the connect is refused
  (check "connect refused" (tuya:connect d "127.0.0.1") nil)
  (check "errno, refused" (tuya:errno d) tuya:ERR_CONNECT)
  (tuya:set-credentials d "bfa1b2c3d4e5f60718293a" "short")
  (check "errno, a short key" (tuya:errno d) tuya:ERR_INVAL)
  (tuya:destroy d))

;; v1's calls through seatuya.lsp: a false bool and a negative int read as
;; such (the bits a C bool leaves above its byte, and an int's sign)
(let (d (tuya:alloc "3.3"))
  (check "v1 is-connected, false" (tuya:is-connected d) nil)
  (check "v1 set-credentials, a short key" (tuya:set-credentials d "x" "short") -1)
  (check "v1 receive, not connected" (tuya:receive d) nil)
  (check "v1 send, not connected" (< (tuya:send d "abc") 0) true)
  (tuya:destroy d))

(println failed " failed")
(exit (if (= failed 0) 0 1))
