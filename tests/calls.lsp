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

;; handles and connections (D2), against tests/fakedev in 3.3 and 3.4 (the
;; second with its session negotiation)
(set 'KEY "0123456789abcdef" 'DEV "bfa1b2c3d4e5f60718293a")

(check "protocol-parse 3.4" (tuya:protocol-parse "3.4") tuya:PROTO_V34)
(check "protocol-parse 3.2" (tuya:protocol-parse "3.2") nil)
(check "protocol-name" (tuya:protocol-name tuya:PROTO_V35) "3.5")
(check "protocol-name, not one" (tuya:protocol-name 99) nil)
(check "new, not a version" (tuya:new "9.9") nil)

(let (f (tuya:new "3.3"))
  (check "new: protocol" (tuya:protocol f) tuya:PROTO_V33)
  (check "new: not connected" (tuya:fd f) -1)
  (check "new: no host" (tuya:host f) nil)
  (check "reconnect-rc, no host" (tuya:reconnect-rc f) tuya:ERR_STATE)
  (check "set-timeout" (tuya:set-timeout f 250) tuya:OK)
  (check "timeout" (tuya:timeout f) 250)
  (check "set-retry" (tuya:set-retry f 2 40) tuya:OK)
  (check "retry-limit" (tuya:retry-limit f) 2)
  (check "retry-delay" (tuya:retry-delay f) 40)
  (check "set-poll-dps" (tuya:set-poll-dps f '(101 102)) tuya:OK)
  (check "set-poll-dps, cleared" (tuya:set-poll-dps f '()) tuya:OK)
  (check "set-protocol, not connected" (tuya:set-protocol f "3.4") tuya:OK)
  (check "protocol after" (tuya:protocol f) tuya:PROTO_V34)
  (tuya:free f))

(define (fake version)
  "Start tests/fakedev speaking VERSION; its pid."
  (process (string "./fakedev -v " version " -k " KEY " -i " DEV " -l /dev/null -t 60")))

(define (stop pid)
  "Kill a fake and wait until it is gone, so that the next can listen."
  (destroy pid)
  (wait-pid pid))

(define (connect-when-ready d)
  "connect-port, tried until the fake is listening (5 s at most)."
  (let (rc tuya:ERR_CONNECT)
    (dotimes (i 50 (= rc tuya:OK))
      (set 'rc (tuya:connect-port d "127.0.0.1" 0))
      (if (!= rc tuya:OK) (sleep 100)))
    rc))

(dolist (v '("3.3" "3.4"))
  (let (pid (fake v) d (tuya:new v))
    (check (string v " set-credentials") (tuya:set-credentials d DEV KEY) 0)
    (check (string v " device-id") (tuya:device-id d) DEV)
    (check (string v " local-key") (tuya:local-key d) KEY)
    (check (string v " connect-port") (connect-when-ready d) tuya:OK)
    (check (string v " host") (tuya:host d) "127.0.0.1")
    (check (string v " socket") (tuya:socket d) tuya:SOCK_CONNECTED)
    (check (string v " session") (tuya:session d) tuya:SESSION_ESTABLISHED)
    (check (string v " fd") (>= (tuya:fd d) 0) true)
    (check (string v " v1 status on it") (true? (find "hello" (or (tuya:status d) ""))) true)
    (check (string v " set-protocol, connected") (tuya:set-protocol d "3.5") tuya:ERR_STATE)
    (tuya:disconnect d)
    (check (string v " disconnected: fd") (tuya:fd d) -1)
    (check (string v " reconnect-rc") (tuya:reconnect-rc d) tuya:OK)
    (check (string v " reconnected: session") (tuya:session d) tuya:SESSION_ESTABLISHED)
    (tuya:free d)
    (let (o (tuya:open DEV "127.0.0.1" KEY v))
      (check (string v " open") (true? o) true)
      (if o (begin
        (check (string v " open: status") (true? (find "hello" (or (tuya:status o) ""))) true)
        (tuya:free o))))
    (stop pid)))

;; a wrong key: 3.4 refuses it in the negotiation; 3.3 has none, so open
;; succeeds and the first query fails
(let (pid (fake "3.4"))
  (let (d (tuya:new "3.4"))
    (tuya:set-credentials d DEV KEY)
    (connect-when-ready d)
    (tuya:free d))
  (check "3.4 open, wrong key" (tuya:open DEV "127.0.0.1" "fedcba9876543210" "3.4") nil)
  (stop pid))

;; data points (D3): refresh in every protocol, the typed accessors, and a
;; number that is not a whole int32 kept as written
(dolist (v '("3.1" "3.3" "3.4" "3.5"))
  (let (pid (process (string "./fakedev -v " v " -k " KEY " -i " DEV " -l /dev/null -t 60 -s "
                             {{"1":true,"2":-5,"3":"hi","4":2.5,"5":3000000000}}))
        d (tuya:new v))
    (tuya:set-credentials d DEV KEY)
    (connect-when-ready d)
    (check (string v " before refresh: none") (tuya:dp-count d) 0)
    (check (string v " refresh") (tuya:refresh d) tuya:OK)
    (check (string v " dps") (tuya:dps d)
           '((1 true) (2 -5) (3 "hi") (4 2.5) (5 3000000000.0)))
    (check (string v " 2.5 is VAL_NUMBER") (tuya:dp-type-at d (tuya:dp-index d 4)) tuya:VAL_NUMBER)
    (check (string v " 2.5 as written") (tuya:dp-str-at d (tuya:dp-index d 4)) "2.5")
    (check (string v " -5 is VAL_INT") (tuya:dp-type-at d (tuya:dp-index d 2)) tuya:VAL_INT)
    (check (string v " dp absent") (tuya:dp d 99) nil)
    (check (string v " out of range") (list (tuya:dp-id-at d 99) (tuya:dp-type-at d 99) (tuya:dp-str-at d 99))
           (list 0 tuya:VAL_NONE nil))
    (check (string v " status-json") (true? (find {"4":2.5} (or (tuya:status-json d) ""))) true)
    (check (string v " ping") (tuya:ping d) tuya:OK)
    (tuya:free d)
    (stop pid)))

;; writing data points (D4): a batch goes in one CONTROL frame, the answer
;; is kept, abort sends nothing; checked against the fake's own log
(dolist (v '("3.3" "3.5"))
  (let (L (string "calls-fake-" v ".log"))
    (let (pid (process (string "./fakedev -v " v " -k " KEY " -i " DEV " -l " L " -t 60"))
          d (tuya:new v))
      (tuya:set-credentials d DEV KEY)
      (connect-when-ready d)
      (check (string v " write without begin") (tuya:write-int d 2 1) tuya:ERR_STATE)
      (check (string v " write a batch") (tuya:write d '((1 true) (2 42) (3 "world") (4 2.5) (5 nil))) tuya:OK)
      (check (string v " the answer kept") (tuya:dps d)
             '((1 true) (2 42) (3 "world") (4 2.5) (5 nil)))
      (check (string v " set-dp") (tuya:set-dp d 2 -3) tuya:OK)
      (check (string v " set-double, not finite") (tuya:set-double d 4 (div 1 0)) tuya:ERR_INVAL)
      (tuya:write-begin d)
      (tuya:write-int d 2 7)
      (tuya:write-abort d)
      (check (string v " abort, then refresh") (tuya:refresh d) tuya:OK)
      (check (string v " the aborted value was not sent") (tuya:dp d 2) -3)
      (check (string v " set-int, set-str, set-bool")
             (list (tuya:set-int d 2 5) (tuya:set-str d 3 "x") (tuya:set-bool d 1 nil)) '(0 0 0))
      (tuya:free d)
      (stop pid))
    (sleep 200)
    (let (got (filter (fn (l) (find "CONTROL" l)) (parse (read-file L) "\n")))
      (check (string v " what the device received") got
             '("1 CONTROL 1=true 2=42 3=\"world\" 4=2.5 5=false" "1 CONTROL 2=-3"
               "1 CONTROL 2=5" "1 CONTROL 3=\"x\"" "1 CONTROL 1=false")))
    (delete-file L)))

;; raw frames and the wire trace (D5): a query built, sent, received and
;; decoded by hand; the trace sees each frame as on the wire
(dolist (v '("3.3" "3.4"))
  (let (pid (fake v) d (tuya:new v) frames '())
    (tuya:set-credentials d DEV KEY)
    (connect-when-ready d)
    (check (string v " writable") (tuya:writable d) true)
    (check (string v " not readable") (tuya:readable d) nil)
    (let (f (tuya:frame-build d tuya:CMD_DP_QUERY))
      (check (string v " frame-build") (and f (<= (length f) tuya:MAX_FRAME) (= (slice f 0 4) "\000\000U\170")) true)
      (check (string v " send-raw") (tuya:send-raw d f) (length f)))
    (let (r (tuya:recv-frame d 30))
      (check (string v " recv-frame") (true? r) true)
      (check (string v " frame-decode") (and r (tuya:frame-decode d r)) tuya:OK)
      (check (string v " decoded dps") (tuya:dp d 3) "hello"))
    (check (string v " recv-frame, nothing more") (begin (tuya:set-timeout d 200) (tuya:recv-frame d 30)) nil)
    (check (string v " errno: timed out") (tuya:errno d) tuya:ERR_TIMEOUT)
    (tuya:set-trace d (fn (tx bytes) (push (list tx (length bytes)) frames -1)))
    (tuya:refresh d)
    (tuya:set-trace d nil)
    (tuya:ping d)
    (check (string v " trace: the query out, the answer in")
           (map first frames) '(1 0))
    (check (string v " trace: frames of a size") (for-all (fn (x) (> (x 1) 20)) frames) true)
    (tuya:free d)
    (stop pid)))

;; the handshake, step by step (tuyaprobe's calls), in 3.3, 3.4 and 3.5:
;; with the right key the answer comes and the session is made; with a
;; wrong one the fake keeps silent (what a real device does is for the
;; live check, not this test)
(dolist (v '("3.3" "3.4" "3.5"))
  (dolist (k (list KEY "fedcba9876543210"))
    (let (pid (fake v) d (tuya:new v) tag (string v (if (= k KEY) " right key" " wrong key")))
      (tuya:set-credentials d DEV k)
      (tuya:set-timeout d 1000)
      (let (rc tuya:ERR_CONNECT)
        (dotimes (i 50 (= rc tuya:OK))
          (set 'rc (tuya:connect-tcp d "127.0.0.1"))
          (if (!= rc tuya:OK) (sleep 100)))
        (check (string tag " connect-tcp") rc tuya:OK))
      (check (string tag " session after connect-tcp") (tuya:session d) tuya:SESSION_INVALID)
      (check (string tag " session-begin") (tuya:session-begin d) tuya:OK)
      (if (= v "3.3")
        (check (string tag " 3.3 has no handshake") (tuya:session d) tuya:SESSION_ESTABLISHED)
        (let (f (tuya:recv-frame d))
          (if (= k KEY)
            (begin
              (check (string tag " answer") (true? f) true)
              (check (string tag " session-end") (and f (tuya:session-end d f)) tuya:OK)
              (check (string tag " established") (tuya:session d) tuya:SESSION_ESTABLISHED)
              (check (string tag " refresh") (tuya:refresh d) tuya:OK))
            (check (string tag " silence") (list f (tuya:errno d)) (list nil tuya:ERR_TIMEOUT)))))
      (tuya:free d)
      (stop pid))))

(println failed " failed")
(exit (if (= failed 0) 0 1))
