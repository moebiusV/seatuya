#lang racket/base
;; main.rkt -- the idiomatic layer of seatuya's Racket binding: the module
;; seatuya, over the generated raw layer seatuya/ffi.
;;
;;   (require seatuya)
;;
;;   (call-with-device (device-open device-id "192.168.1.50" local-key #:version "3.5")
;;     (lambda (d)
;;       (device-refresh! d)                          ; (hasheqv 1 #t 2 450 3 "hello")
;;       (device-set! d 1 #t)                         ; one data point
;;       (device-write! d (hasheqv 1 #t 2 500))))     ; several, in one frame
;;   (call-with-device (device-from-config "sousvide")   ; from seatuya.conf
;;     (lambda (d) (device-ref d 102)))
;;
;; A failed call raises exn:fail:seatuya, whose reason is a symbol ('timeout,
;; 'connect, 'state ...) and code the TUYA_ERR_* status.  A value is a boolean,
;; an exact integer, a flonum, a string, or a json (an object or array, as its
;; text).  A device is closed by device-close!, by call-with-device, or by the
;; garbage collector when it was forgotten; one thread uses it at a time.  The
;; raw layer stays open: device-handle for any call of seatuya/ffi.
;;
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(require (only-in ffi/unsafe register-finalizer memcpy)
         racket/contract
         "ffi.rkt")

;; an object or array, as its text
(struct json (text) #:transparent)

(define dp/c (integer-in 0 65535))
(define value/c (or/c boolean? exact-integer? flonum? string? json?))

;; a failed call: the TUYA_ERR_* status and its reason as a symbol
(struct exn:fail:seatuya exn:fail (code reason))
;; a configuration file that cannot be read
(struct exn:fail:seatuya:config exn:fail ())

;; a device and a configuration: the handle, #f once closed
(struct device ([h #:mutable] [tracer #:mutable] lock))
(struct config ([c #:mutable]))

(provide (struct-out json)
         (struct-out exn:fail:seatuya)
         (struct-out exn:fail:seatuya:config)
         device?
         config?
         (contract-out
          [seatuya-version (-> string?)]
          [seatuya-errstr (-> exact-integer? string?)]
          [value->string (-> value/c string?)]
          [device-open (->* (string? string? string?)
                            (#:version string? #:port (integer-in 0 65535)
                             #:timeout-ms (or/c #f exact-nonnegative-integer?) #:connect? boolean?)
                            device?)]
          [device-from-config (->* (string?) ((or/c #f path-string?)) device?)]
          [call-with-device (-> device? (-> device? any) any)]
          [device-close! (-> device? void?)]
          [device-closed? (-> device? boolean?)]
          [device-handle (-> device? any/c)]
          [device-reconnect! (-> device? void?)]
          [device-disconnect! (-> device? void?)]
          [device-id (-> device? string?)]
          [device-host (-> device? string?)]
          [device-protocol (-> device? string?)]
          [device-session (-> device? exact-integer?)]
          [device-connected? (-> device? boolean?)]
          [device-established? (-> device? boolean?)]
          [device-dps (-> device? (hash/c exact-nonnegative-integer? value/c))]
          [device-refresh! (-> device? (hash/c exact-nonnegative-integer? value/c))]
          [device-ref (->* (device? dp/c) (any/c) any)]
          [device-set! (-> device? dp/c value/c void?)]
          [device-write! (-> device? (or/c (hash/c dp/c value/c) (listof (cons/c dp/c value/c))) void?)]
          [device-ping! (-> device? void?)]
          [device-status-json (-> device? (or/c #f string?))]
          [device-frame-build (->* (device? exact-integer?) ((or/c #f string?)) bytes?)]
          [device-frame-decode! (-> device? bytes? void?)]
          [device-send-raw! (-> device? bytes? exact-nonnegative-integer?)]
          [device-recv-frame! (->* (device?) (exact-nonnegative-integer?) bytes?)]
          [device-trace! (-> device? (or/c #f (-> boolean? bytes? any)) void?)]
          [config-open (->* () ((or/c #f path-string?) #:tinytuya? boolean?) config?)]
          [config-ref (->* (config? (or/c #f string?) string?) (any/c) any)]
          [config-close! (-> config? void?)]))

(define (seatuya-version) (or (tuya_version) ""))
(define (seatuya-errstr code) (or (tuya_errstr code) ""))

(define reasons
  (hasheqv TUYA_ERR_INVAL 'inval TUYA_ERR_NOMEM 'nomem TUYA_ERR_STATE 'state
           TUYA_ERR_RESOLVE 'resolve TUYA_ERR_CONNECT 'connect TUYA_ERR_TIMEOUT 'timeout
           TUYA_ERR_IO 'io TUYA_ERR_PROTOCOL 'protocol TUYA_ERR_CRYPTO 'crypto
           TUYA_ERR_SESSION 'session TUYA_ERR_DEVICE 'device TUYA_ERR_NOSPACE 'nospace
           TUYA_ERR_AGAIN 'again))

(define (fail code what)
  (define text (seatuya-errstr code))
  (raise (exn:fail:seatuya (if what (string-append what ": " text) text)
                           (current-continuation-marks)
                           code
                           (hash-ref reasons code 'unknown))))

;; RC when it is not negative; else raises
(define (check rc [what #f])
  (if (< rc 0) (fail rc what) rc))

;; a string for C: #f for "" (NULL)
(define (c-str s)
  (and s (not (string=? s "")) s))

(define (any-exn? e) #t)

(define (value->string v)
  (cond [(eq? v #t) "true"]
        [(eq? v #f) "false"]
        [(number? v) (number->string v)]
        [(json? v) (json-text v)]
        [else v]))

;; ---- devices

(define (wrap h)
  (define d (device h #f (make-semaphore 1)))
  (register-finalizer d device-close!)
  d)

;; A handle is not thread-safe (seatuya.h, rule 5): one thread at a time
;; on it, and never a call racing with the closing of it.  Every operation
;; on a device holds its semaphore, so two Racket threads share one safely.
;; A trace procedure runs inside a call, so it must not use the device.
(define-syntax-rule (locked d body ...)
  (call-with-semaphore (device-lock d) (lambda () body ...)))

(define (live d)
  (or (device-h d) (fail TUYA_ERR_STATE "the device is closed")))

(define (device-open id host key
                     #:version [version "3.3"] #:port [port 0]
                     #:timeout-ms [timeout-ms #f] #:connect? [connect? #t])
  (define-values (rc h) (tuya_new version))
  (check rc (format "tuya_new ~s" version))
  (define d (wrap h))
  (with-handlers ([any-exn? (lambda (e) (device-close! d) (raise e))])
    (check (tuya_set_credentials h (c-str id) (c-str key)) "credentials")
    (when timeout-ms (check (tuya_set_timeout h timeout-ms) "timeout"))
    (when connect? (check (tuya_connect h host port) (string-append "connect " host))))
  d)

(define (device-from-config name [path #f])
  (define c (config-open path))
  (define-values (id ip key ver)
    (dynamic-wind void
                  (lambda ()
                    (values (config-ref c name "device_id") (config-ref c name "ip")
                            (config-ref c name "local_key") (config-ref c name "version" "3.3")))
                  (lambda () (config-close! c))))
  (unless (and id ip key)
    (fail TUYA_ERR_INVAL (format "[~a] lacks device_id, ip or local_key" name)))
  (device-open id ip key #:version ver))

(define (call-with-device d proc)
  (dynamic-wind void (lambda () (proc d)) (lambda () (device-close! d))))

;; closes the device; it may be called more than once
(define (device-close! d)
  (locked d
    (define h (device-h d))
    (when h
      (tuya_set_trace h #f #f)
      (tuya_free h)
      (set-device-h! d #f))
    (set-device-tracer! d #f)))

(define (device-closed? d) (not (device-h d)))
(define (device-handle d) (live d))

(define (device-reconnect! d) (locked d (check (tuya_reconnect (live d)) "reconnect") (void)))
(define (device-disconnect! d) (locked d (tuya_disconnect (live d)) (void)))

(define (text-of rc s) (or s ""))   ; the library gives "" when absent

(define (device-id d)
  (locked d (let ([h (device-h d)]) (if h (call-with-values (lambda () (tuya_device_id h)) text-of) ""))))
(define (device-host d)
  (locked d (let ([h (device-h d)]) (if h (call-with-values (lambda () (tuya_host h)) text-of) ""))))
(define (device-protocol d)
  (locked d
    (let ([h (device-h d)])
      (if h (call-with-values (lambda () (tuya_protocol_name (tuya_protocol h))) text-of) ""))))
(define (device-session d) (locked d (let ([h (device-h d)]) (if h (tuya_session h) -1))))
(define (device-connected? d) (locked d (let ([h (device-h d)]) (and h (>= (tuya_fd h) 0)))))
(define (device-established? d) (= (device-session d) TUYA_SESSION_ESTABLISHED))
(define (device-status-json d)
  (locked d
    (let ([h (device-h d)])
      (and h (call-with-values (lambda () (tuya_status_json h))
                               (lambda (rc s) (and (= rc TUYA_OK) s)))))))

;; the value at position I as text
(define (dp-str h i) (call-with-values (lambda () (tuya_dp_str_at h i)) text-of))

;; a flonum as a JSON number: the shortest text that reads back the same,
;; a point whatever the locale; #f for +inf.0, -inf.0 and +nan.0
(define (flonum->json-text x)
  (and (not (or (= x +inf.0) (= x -inf.0) (not (= x x)))) (number->string x)))

;; the value at position I, or #f with the second value #f when there is none
(define (value-at h i)
  (define t (tuya_dp_type_at h i))
  (cond [(= t TUYA_VAL_BOOL) (values (not (zero? (tuya_dp_int_at h i))) #t)]
        [(= t TUYA_VAL_INT) (values (tuya_dp_int_at h i) #t)]
        [(= t TUYA_VAL_STR) (values (dp-str h i) #t)]
        [(= t TUYA_VAL_JSON) (values (json (dp-str h i)) #t)]
        [(= t TUYA_VAL_NUMBER)
         (let* ([s (dp-str h i)]
                [n (string->number s 10)])
           (values (cond [(not n) (json s)]
                         [(exact-integer? n) n]
                         [(real? n) (exact->inexact n)]
                         [else (json s)])
                   #t))]
        [else (values #f #f)]))

;; the data points the last exchange left, by number
(define (dps-of h)
  (for/fold ([m (hasheqv)]) ([i (in-range (tuya_dp_count h))])
    (define-values (v ok) (value-at h i))
    (if ok (hash-set m (tuya_dp_id_at h i) v) m)))
(define (device-dps d) (locked d (dps-of (live d))))

;; asks the device for its data points
(define (device-refresh! d)
  (locked d
    (define h (live d))
    (check (tuya_refresh h) "refresh")
    (dps-of h)))

;; one data point's value, or DEFAULT (#f) when the device has none
(define (device-ref d dp [default #f])
  (locked d
    (define h (live d))
    (define i (tuya_dp_index h dp))
    (if (< i 0)
        default
        (let-values ([(v ok) (value-at h i)]) (if ok v default)))))

(define (device-set! d dp v) (device-write! d (list (cons dp v))))

;; writes data points in one frame, in the order of their numbers
(define (device-write! d values)
  (locked d (device-write!/locked d values)))
(define (device-write!/locked d values)
  (define h (live d))
  (define sorted
    (sort (if (hash? values) (hash->list values) values) < #:key car))
  (check (tuya_write_begin h) "write")
  (with-handlers ([any-exn? (lambda (e) (tuya_write_abort h) (raise e))])
    (for ([p (in-list sorted)])
      (define dp (car p))
      (define v (cdr p))
      (check (cond [(boolean? v) (tuya_write_bool h dp (if v 1 0))]
                   [(exact-integer? v) (tuya_write_int h dp v)]
                   [(flonum? v) (let ([t (flonum->json-text v)])
                                  (if t (tuya_write_number h dp t) TUYA_ERR_INVAL))]
                   [(json? v) (tuya_write_str h dp (json-text v))]
                   [else (tuya_write_str h dp v)])
             (format "dp ~a" dp))))
  (check (tuya_write_commit h) "write")
  (void))

;; sends a heartbeat and waits for its answer
(define (device-ping! d) (locked d (check (tuya_ping (live d)) "ping") (void)))

;; ---- frames and bytes (the lower layers)

;; an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD (#f: the command's own)
(define (device-frame-build d cmd [payload #f])
  (define buf (make-bytes TUYA_MAX_FRAME))
  (define n (locked d (check (tuya_frame_build (live d) cmd (c-str payload) buf (bytes-length buf))
                             "frame_build")))
  (subbytes buf 0 n))

;; decrypts a received frame and keeps its data points
(define (device-frame-decode! d frame)
  (locked d (check (tuya_frame_decode (live d) frame (bytes-length frame)) "frame_decode"))
  (void))

;; sends bytes as they are; how many were sent
(define (device-send-raw! d bs)
  (locked d (check (tuya_send (live d) bs (bytes-length bs)) "send_raw")))

;; receives one whole frame, of MIN-SIZE bytes at least
(define (device-recv-frame! d [min-size 0])
  (define buf (make-bytes TUYA_MAX_FRAME))
  (define n (locked d (check (tuya_recv_frame (live d) buf (bytes-length buf) min-size) "recv_frame")))
  (subbytes buf 0 n))

;; calls PROC (sent? frame) for every frame sent or received; #f stops it.  An
;; error in PROC goes no further.
(define (device-trace! d proc)
  (locked d (device-trace!/locked d proc)))
(define (device-trace!/locked d proc)
  (define h (live d))
  (cond
    [proc
     (define cb
       (lambda (ctx tx buf len)
         (with-handlers ([exn:fail? void])
           (define frame
             (if (and buf (> len 0))
                 (let ([b (make-bytes len)]) (memcpy b buf len) b)
                 #""))
           (proc (not (zero? tx)) frame))
         (void)))
     (set-device-tracer! d cb)           ; keeps the callback alive
     (tuya_set_trace h cb #f)]
    [else
     (tuya_set_trace h #f #f)
     (set-device-tracer! d #f)])
  (void))

;; ---- configuration (seatuya.conf(5), or a tinytuya.json)

;; the file at PATH (#f: the usual place); raises when it cannot be read
(define (config-open [path #f] #:tinytuya? [tinytuya? #f])
  (define p (and path (path->string* path)))
  (define-values (rc c) (if tinytuya? (tuya_conf_load_tinytuya p) (tuya_conf_load p)))
  (unless c (fail TUYA_ERR_NOMEM "the configuration"))
  (define cfg (config c))
  (register-finalizer cfg config-close!)
  (define-values (erc e) (tuya_conf_error c))
  (when (or (not (= erc TUYA_OK)) (and e (not (string=? e ""))))
    (config-close! cfg)
    (raise (exn:fail:seatuya:config e (current-continuation-marks))))
  cfg)

(define (path->string* p) (if (path? p) (path->string p) p))

;; KEY in [TABLE] (#f: tinytuya.json's top level), or DEFAULT (#f)
(define (config-ref cfg table key [default #f])
  (define c (config-c cfg))
  (or (and c (let-values ([(rc v) (tuya_conf_get c table key)]) (and (= rc TUYA_OK) v)))
      default))

;; frees it; it may be called more than once
(define (config-close! cfg)
  (define c (config-c cfg))
  (when c (tuya_conf_free c))
  (set-config-c! cfg #f)
  (void))
