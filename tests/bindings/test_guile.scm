;;; test_guile.scm -- the Guile binding (bindings/guile) against
;;; tests/fakedev: the scenario every binding's test follows.  Run by
;;; tests/bindings.sh with guile -L bindings/guile, and SEATUYA_LIB,
;;; FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
;;; licence: see COPYING.

(use-modules (ice-9 rdelim) (ice-9 textual-ports) (rnrs bytevectors) (srfi srfi-1)
             (seatuya) (seatuya ffi))

(define key "0123456789abcdef")
(define dev "bfa1b2c3d4e5f60718293a")
(define tmp (or (getenv "TMPDIR_BIND") "."))
(define failed 0)

(define (check name got want)
  (if (equal? got want)
      (format #t "PASS: ~a~%" name)
      (begin
        (format #t "FAIL: ~a: got [~s], want [~s]~%" name got want)
        (set! failed (1+ failed)))))

(define (text v)
  (cond ((eq? v #t) "true")
        ((eq? v #f) "false")
        ((number? v) (number->string v))
        ((string? v) v)
        (else (object->string v))))

;; an alist as "1=false 2=-5 3=hello 4=2.5"
(define (show m)
  (string-join (map (lambda (p) (string-append (number->string (car p)) "=" (text (cdr p)))) m)
               " "))

;; a fakedev, started and ready: (pid . port)
(define (fake v log)
  (let* ((p (pipe))
         (exe (getenv "FAKEDEV"))
         (pid (spawn exe (list exe "-v" v "-k" key "-i" dev "-l" log "-t" "60"
                               "-s" "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}")
                     #:output (cdr p))))
    (close-port (cdr p))
    (read-line (car p))                 ; "ready"
    (cons pid (car p))))

(define (stop f)
  (kill (car f) SIGTERM)
  (waitpid (car f))
  (close-port (cdr f)))

;; the CONTROL lines of a fakedev's log
(define (controls log)
  (string-join
   (filter-map (lambda (l)
                 (let ((i (string-contains l " CONTROL ")))
                   (and i (string-trim-both (substring l (1+ i))))))
               (string-split (call-with-input-file log get-string-all) #\newline))
   "|"))

;; opening DEV in VERSION: its error code, or 0
(define (open-code v)
  (catch 'seatuya
    (lambda () (close-device (open-device dev "127.0.0.1" key v #:timeout-ms 500)) 0)
    (lambda (k code msg) code)))

(check "version" (seatuya-version) "0.2.0")
(check "enum" (string-append (number->string TUYA_ERR_TIMEOUT) (number->string TUYA_PROTO_V35)) "-63")
(check "errstr" (tuya_errstr TUYA_ERR_TIMEOUT) "timed out")
(check "a bad version" (open-code "9.9") TUYA_ERR_INVAL)

(for-each
 (lambda (v)
   (let ((log (string-append tmp "/fake-guile-" v ".log"))
         (seen '()))
     (check (string-append v " refused") (open-code v) TUYA_ERR_CONNECT)
     (let* ((f (fake v log))
            (d (open-device dev "127.0.0.1" key v)))
       (call-with-device d
         (lambda (d)
           (check (string-append v " established") (device-established? d) #t)
           (check (string-append v " device_id") (device-id d) dev)
           (check (string-append v " protocol") (device-protocol d) v)
           (check (string-append v " refresh") (show (device-refresh d)) "1=false 2=-5 3=hello 4=2.5")
           (check (string-append v " get 3") (device-ref d 3) "hello")
           (check (string-append v " absent") (device-ref d 99 'absent) 'absent)
           (device-set! d 1 #t)
           (device-write! d '((3 . "world") (2 . 450)))
           (check (string-append v " after the writes") (show (device-refresh d))
                  "1=true 2=450 3=world 4=2.5")
           (device-trace! d (lambda (sent frame)
                              (set! seen (append seen
                                                 (list (string-append
                                                        (if sent "out" "in")
                                                        (if (> (bytevector-length frame) 20)
                                                            " frame" "")))))))
           (device-ping d)
           (device-trace! d #f)
           (check (string-append v " trace: the heartbeat out, its answer in")
                  (string-join seen ",") "out frame,in frame")
           (device-send-raw d (device-frame-build d TUYA_CMD_DP_QUERY))
           (device-frame-decode d (device-recv-frame d 30))
           (check (string-append v " frames by hand") (device-ref d 3) "world")
           (check (string-append v " status_json")
                  (and (string-contains (or (device-status-json d) "") "\"world\"") #t) #t)
           ;; the last two writes the device is to receive
           (device-set! d 1 #f)
           (device-set! d 2 7)))
       (close-device d)
       (check (string-append v " closed")
              (catch 'seatuya (lambda () (device-session d) 'open) (lambda (k code msg) code))
              TUYA_ERR_STATE)
       (stop f)
       (check (string-append v " the device received") (controls log)
              "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"))))
 '("3.3" "3.5"))

;; the handshake a step at a time, through the raw layer
(let ((f (fake "3.5" (string-append tmp "/fake-guile-hs.log"))))
  (call-with-values (lambda () (tuya_new "3.5"))
    (lambda (rc h)
      (check "hs new" rc 0)
      (check "hs credentials" (tuya_set_credentials h dev key) 0)
      (check "hs connect_tcp" (tuya_connect_tcp h "127.0.0.1" 0) 0)
      (check "hs session_begin" (tuya_session_begin h) 0)
      (call-with-values (lambda () (tuya_recv_frame h 4096 0))
        (lambda (n fr)
          (check "hs answer" (> n 0) #t)
          (check "hs session_end" (tuya_session_end h fr) 0)))
      (check "hs established" (tuya_session h) TUYA_SESSION_ESTABLISHED)
      (tuya_free h)))
  (stop f))

;; seatuya.conf
(let ((conf (string-append tmp "/seatuya-guile.conf")))
  (call-with-output-file conf
    (lambda (p)
      (format p "[kitchen]\ndevice_id = ~s\nlocal_key = ~s\nip = \"127.0.0.1\"\nversion = \"3.3\"\n"
              dev key)))
  (let ((f (fake "3.3" (string-append tmp "/fake-guile-conf.log"))))
    (call-with-device (device-from-config "kitchen" conf)
      (lambda (d) (check "conf: from_config" (assv-ref (device-refresh d) 3) "hello")))
    (stop f))
  (let ((c (load-config conf)))
    (check "conf: get" (config-ref c "kitchen" "version") "3.3")
    (check "conf: absent key" (config-ref c "kitchen" "nothing") #f)
    (close-config c)
    (close-config c)
    (check "conf: closed" (config-ref c "kitchen" "version") #f))
  (check "conf: absent file"
         (catch 'seatuya
           (lambda () (load-config (string-append tmp "/absent.conf")) 'loaded)
           (lambda (k code msg) 'raised))
         'raised))

(format #t "~a failed~%" failed)
(exit (if (zero? failed) 0 1))
