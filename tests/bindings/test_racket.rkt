#lang racket/base
;; test_racket.rkt -- the Racket binding (bindings/racket) against
;; tests/fakedev: the scenario every binding's test follows.  Run by
;; tests/bindings.sh with the collection on the path and FAKEDEV and
;; TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC licence: see
;; COPYING.
(require racket/list racket/string racket/port racket/file seatuya seatuya/ffi
         (prefix-in c: seatuya/checked)
         (only-in ffi/unsafe cast _intptr _pointer))

(define KEY "0123456789abcdef")
(define DEV "bfa1b2c3d4e5f60718293a")
(define tmp (or (getenv "TMPDIR_BIND") "."))
(define failed 0)

(define (check name got want)
  (cond [(equal? got want) (printf "PASS: ~a\n" name)]
        [else (printf "FAIL: ~a: got [~a], want [~a]\n" name got want)
              (set! failed (add1 failed))]))

;; data points as "1=false 2=-5 3=hello 4=2.5"
(define (show dps)
  (string-join (for/list ([k (in-list (sort (hash-keys dps) <))])
                 (format "~a=~a" k (value->string (hash-ref dps k))))
               " "))

;; a fakedev, started and ready
(define (fake v log)
  (define-values (sp out in err)
    (subprocess #f #f 'stdout (getenv "FAKEDEV") "-v" v "-k" KEY "-i" DEV "-l" log "-t" "60"
                "-s" "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}"))
  (close-output-port in)
  (read-line out)                        ; "ready"
  (cons sp out))

(define (stop f)
  (subprocess-kill (car f) #f)
  (subprocess-wait (car f))
  (close-input-port (cdr f)))

;; the device's CONTROL lines, joined by |
(define (controls log)
  (string-join
   (for*/list ([l (in-list (file->lines log))]
               [m (in-value (regexp-match-positions #rx" CONTROL " l))]
               #:when m)
     (string-trim (substring l (add1 (caar m)))))
   "|"))

;; opening DEV in V: how it failed
(define (open-reason v)
  (with-handlers ([exn:fail:seatuya? exn:fail:seatuya-reason])
    (device-close! (device-open DEV "127.0.0.1" KEY #:version v #:timeout-ms 500))
    'opened))

(check "version" (seatuya-version) "0.2.0")
(check "enum" (format "~a~a" TUYA_ERR_TIMEOUT TUYA_PROTO_V35) "-63")
(check "errstr" (seatuya-errstr TUYA_ERR_TIMEOUT) "timed out")
(check "a bad version" (open-reason "9.9") 'inval)

;; the checked layer refuses what C would take blindly
(define (reason-of thunk)
  (with-handlers ([exn:fail:seatuya? exn:fail:seatuya-reason]
                  [exn:fail:contract? (lambda (e) 'contract)])
    (thunk)
    'no-error))
(let ([h (c:new "3.3")])
  (check "checked: a NUL in a string" (reason-of (lambda () (c:protocol-parse "3\u0000.3"))) 'inval)
  (check "checked: a frame before credentials"
         (reason-of (lambda () (c:frame-build h TUYA_CMD_DP_QUERY #f (make-bytes 64)))) 'state)
  (c:set-credentials h DEV KEY)
  (check "checked: a buffer too small"
         (reason-of (lambda () (c:frame-build h TUYA_CMD_DP_QUERY #f (make-bytes 4)))) 'nospace)
  (check "checked: a NUL in a payload"
         (reason-of (lambda () (c:frame-build h TUYA_CMD_DP_QUERY "a\u0000b" (make-bytes 64)))) 'inval)
  (check "checked: not connected" (reason-of (lambda () (c:refresh h))) 'state)
  (check "checked: no handle" (reason-of (lambda () (c:refresh #f))) 'contract)
  (check "checked: a wrong kind of pointer" (reason-of (lambda () (c:refresh (cast 0 _intptr _pointer)))) 'contract)
  (c:free h))
(let ([e (with-handlers ([exn:fail:seatuya? values]) (c:conf-load "/nonexistent/seatuya.conf") #f)])
  (check "checked: a failed load"
         (and e (exn:fail:seatuya-reason e)) 'io)
  (check "checked: and its handle says why"
         (and e (exn:fail:seatuya-handle e)
              (let-values ([(code why) (c:conf-error (exn:fail:seatuya-handle e))])
                (and (= code TUYA_ERR_IO) (not (string=? why "")))))
         #t))

(for ([v (in-list '("3.3" "3.5"))])
  (define log (format "~a/fake-racket-~a.log" tmp v))
  (define (name s) (string-append v " " s))
  (check (name "refused") (open-reason v) 'connect)
  (define f (fake v log))
  (define d (device-open DEV "127.0.0.1" KEY #:version v))
  (check (name "established") (device-established? d) #t)
  (check (name "device_id") (device-id d) DEV)
  (check (name "protocol") (device-protocol d) v)
  (check (name "refresh") (show (device-refresh! d)) "1=false 2=-5 3=hello 4=2.5")
  (check (name "get 3") (device-ref d 3) "hello")
  (check (name "absent") (device-ref d 99) #f)
  (device-set! d 1 #t)
  (device-write! d (hasheqv 3 "world" 2 450))
  (check (name "after the writes") (show (device-refresh! d)) "1=true 2=450 3=world 4=2.5")
  (define seen '())
  (device-trace! d (lambda (sent? frame)
                     (set! seen (cons (string-append (if sent? "out" "in")
                                                     (if (> (bytes-length frame) 20) " frame" ""))
                                      seen))))
  (device-ping! d)
  (device-trace! d #f)
  (check (name "trace: the heartbeat out, its answer in") (string-join (reverse seen) ",")
         "out frame,in frame")
  (device-send-raw! d (device-frame-build d TUYA_CMD_DP_QUERY))
  (device-frame-decode! d (device-recv-frame! d 30))
  (check (name "frames by hand") (device-ref d 3) "world")
  (check (name "status_json") (and (regexp-match? #rx"\"world\"" (device-status-json d)) #t) #t)
  (device-set! d 1 #f)
  (device-set! d 2 7)
  ;; two threads on one device: each call holds the device's lock
  (let* ([n 0]
         [work (lambda () (for ([i (in-range 10)]) (device-ping! d) (set! n (add1 n))))]
         [t1 (thread work)] [t2 (thread work)])
    (thread-wait t1)
    (thread-wait t2)
    (check (name "two threads, twenty pings") n 20))
  (device-close! d)
  (device-close! d)
  (check (name "closed")
         (with-handlers ([exn:fail:seatuya? exn:fail:seatuya-reason]) (device-ping! d) 'none)
         'state)
  (stop f)
  (check (name "the device received") (controls log)
         "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"))

;; the handshake a step at a time, through the raw layer
(let ([f (fake "3.5" (string-append tmp "/fake-racket-hs.log"))])
  (define-values (rc h) (tuya_new "3.5"))
  (check "hs new" rc 0)
  (define buf (make-bytes 4096))
  (check "hs credentials" (tuya_set_credentials h DEV KEY) 0)
  (check "hs connect_tcp" (tuya_connect_tcp h "127.0.0.1" 0) 0)
  (check "hs session_begin" (tuya_session_begin h) 0)
  (define n (tuya_recv_frame h buf (bytes-length buf) 0))
  (check "hs answer" (> n 0) #t)
  (check "hs session_end" (tuya_session_end h buf (max n 0)) 0)
  (check "hs established" (tuya_session h) TUYA_SESSION_ESTABLISHED)
  (tuya_free h)
  (stop f))

;; seatuya.conf
(let ([conf (string-append tmp "/seatuya-racket.conf")])
  (display-to-file (format "[kitchen]\ndevice_id = \"~a\"\nlocal_key = \"~a\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n" DEV KEY)
                   conf #:exists 'truncate)
  (define f (fake "3.3" (string-append tmp "/fake-racket-conf.log")))
  (call-with-device (device-from-config "kitchen" conf)
    (lambda (d) (check "conf: from_config" (device-ref (begin (device-refresh! d) d) 3) "hello")))
  (stop f)
  (define c (config-open conf))
  (check "conf: get" (config-ref c "kitchen" "version") "3.3")
  (check "conf: absent key" (config-ref c "kitchen" "nothing") #f)
  (config-close! c)
  (config-close! c)
  (check "conf: closed" (config-ref c "kitchen" "version") #f)
  (check "conf: absent file"
         (with-handlers ([exn:fail:seatuya:config? (lambda (e) 'raised)])
           (config-open (string-append tmp "/absent.conf")) 'loaded)
         'raised))

(printf "~a failed\n" failed)
(exit (if (zero? failed) 0 1))
