;;; seatuya.scm -- the idiomatic layer of seatuya's Guile binding, the
;;; module (seatuya), over the generated raw layer (seatuya ffi):
;;;
;;;   (use-modules (seatuya))
;;;   (define d (open-device device-id "192.168.1.50" local-key "3.5"))
;;;   (device-refresh d)                    ; ((1 . #t) (2 . 450) (3 . "hello"))
;;;   (device-set! d 1 #t)                  ; one data point
;;;   (device-write! d '((1 . #t) (2 . 500)))   ; several, in one frame
;;;   (close-device d)                      ; or call-with-device
;;;   (device-from-config "sousvide")       ; from seatuya.conf
;;;
;;; A value is #t or #f, an exact integer, an inexact number, a string, or
;;; (json TEXT) for an object or array.  A failed call throws 'seatuya
;;; with the TUYA_ERR_* status and a message: (catch 'seatuya THUNK
;;; (lambda (key code message) ...)).  Nothing frees a device but
;;; close-device (call-with-device closes it however the procedure ends).
;;; The raw layer stays open: (device-handle d) for any procedure of
;;; (seatuya ffi).
;;;
;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(define-module (seatuya)
  #:use-module (rnrs bytevectors)
  #:use-module (seatuya ffi)
  #:use-module (srfi srfi-1)
  #:use-module (srfi srfi-9)
  #:use-module (system foreign)
  #:export (seatuya-version parse-protocol
            open-device device-from-config close-device call-with-device device?
            device-handle device-reconnect device-disconnect device-id device-host
            device-protocol device-session device-connected? device-established?
            device-refresh device-dps device-ref device-set! device-write! device-ping
            device-status-json device-frame-build device-frame-decode device-send-raw
            device-recv-frame device-trace!
            load-config config-ref close-config))

;; the status RC when it is not negative; else a throw to 'seatuya
(define (check what rc)
  (when (< rc 0)
    (throw 'seatuya rc (string-append what ": " (tuya_errstr rc))))
  rc)

(define (seatuya-version) (tuya_version))

;; "3.5" as a TUYA_PROTO_* value
(define (parse-protocol version)
  (call-with-values (lambda () (tuya_protocol_parse version))
    (lambda (rc p)
      (check (string-append "protocol " (object->string version)) rc)
      p)))

;; one device: the handle (#f once closed) and the trace's C pointer, kept
;; while it is set
(define-record-type <device>
  (make-device h trace)
  device?
  (h device-h set-device-h!)
  (trace device-trace set-device-trace!))

;; a device, connected to HOST (#:port 0: the default) in protocol
;; VERSION, unless #:connect? is #f; #:timeout-ms #f keeps the default
(define* (open-device device-id host local-key #:optional (version "3.3")
                      #:key (port 0) (timeout-ms #f) (connect? #t))
  (call-with-values (lambda () (tuya_new version))
    (lambda (rc h)
      (check (string-append "tuya_new " (object->string version)) rc)
      (let ((d (make-device h #f)))
        (catch #t
          (lambda ()
            (check "credentials" (tuya_set_credentials h device-id local-key))
            (when timeout-ms (check "timeout" (tuya_set_timeout h timeout-ms)))
            (when connect? (check (string-append "connect " host) (tuya_connect h host port)))
            d)
          (lambda args
            (close-device d)
            (apply throw args)))))))

;; frees the device; it may be called more than once
(define (close-device d)
  (let ((h (device-h d)))
    (when h
      (set-device-h! d #f)
      (tuya_set_trace h %null-pointer %null-pointer)
      (set-device-trace! d #f)
      (tuya_free h))))

;; (PROC D), D closed after, however PROC ends
(define (call-with-device d proc)
  (dynamic-wind (lambda () #t) (lambda () (proc d)) (lambda () (close-device d))))

;; the raw handle, for (seatuya ffi)'s procedures: the layers stay open
(define (device-handle d)
  (or (device-h d) (throw 'seatuya TUYA_ERR_STATE "seatuya: the device is closed")))

;; connection
(define (device-reconnect d) (check "reconnect" (tuya_reconnect (device-handle d))) *unspecified*)
(define (device-disconnect d) (tuya_disconnect (device-handle d)))
;; a string a call hands out: its text, "" when the code says it is not there
(define (got rc s) (if (= rc TUYA_OK) s ""))
(define (device-id d) (call-with-values (lambda () (tuya_device_id (device-handle d))) got))
(define (device-host d) (call-with-values (lambda () (tuya_host (device-handle d))) got))
;; the protocol's name, "3.5"
(define (device-protocol d)
  (call-with-values (lambda () (tuya_protocol_name (tuya_protocol (device-handle d)))) got))
;; the session's state, a TUYA_SESSION_* value
(define (device-session d) (tuya_session (device-handle d)))
(define (device-connected? d) (>= (tuya_fd (device-handle d)) 0))
(define (device-established? d) (= (device-session d) TUYA_SESSION_ESTABLISHED))

;; the value at position I; *unspecified* for none
(define (value-at h i)
  (let ((t (tuya_dp_type_at h i))
        (str (lambda () (call-with-values (lambda () (tuya_dp_str_at h i)) got))))
    (cond ((= t TUYA_VAL_BOOL) (not (zero? (tuya_dp_int_at h i))))
          ((= t TUYA_VAL_INT) (tuya_dp_int_at h i))
          ((= t TUYA_VAL_NUMBER)
           (let ((n (string->number (str)))) (if n (exact->inexact n) (list 'json (str)))))
          ((= t TUYA_VAL_STR) (str))
          ((= t TUYA_VAL_JSON) (list 'json (str)))
          (else *unspecified*))))

;; the data points the last exchange left: an alist, dp to value, in the
;; order of their numbers
(define (device-dps d)
  (let ((h (device-handle d)))
    (sort (filter-map (lambda (i)
                        (let ((v (value-at h i)))
                          (and (not (unspecified? v)) (cons (tuya_dp_id_at h i) v))))
                      (iota (tuya_dp_count h)))
          (lambda (a b) (< (car a) (car b))))))

;; asks the device for its data points
(define (device-refresh d)
  (check "refresh" (tuya_refresh (device-handle d)))
  (device-dps d))

;; one data point's value, or DEFAULT
(define* (device-ref d dp #:optional (default #f))
  (let* ((h (device-handle d)) (i (tuya_dp_index h dp)))
    (if (< i 0) default (value-at h i))))

;; writes one data point
(define (device-set! d dp value) (device-write! d (list (cons dp value))))

;; writes an alist, dp to value, in one frame, in the order of the data
;; points' numbers
(define (device-write! d values)
  (let ((h (device-handle d)))
    (check "write" (tuya_write_begin h))
    (catch #t
      (lambda ()
        (for-each
         (lambda (p)
           (let ((dp (car p)) (v (cdr p)))
             (check (string-append "dp " (number->string dp))
                    (cond ((boolean? v) (tuya_write_bool h dp (if v 1 0)))
                          ((and (integer? v) (exact? v)) (tuya_write_int h dp v))
                          ((real? v) (if (or (nan? v) (inf? v))
                                         TUYA_ERR_INVAL
                                         (tuya_write_number h dp (number->string (exact->inexact v)))))
                          ((string? v) (tuya_write_str h dp v))
                          ((and (pair? v) (eq? (car v) 'json)) (tuya_write_str h dp (cadr v)))
                          (else TUYA_ERR_INVAL)))))
         (sort values (lambda (a b) (< (car a) (car b))))))
      (lambda args
        (tuya_write_abort h)
        (apply throw args)))
    (check "write" (tuya_write_commit h))
    *unspecified*))

;; sends a heartbeat and waits for its answer
(define (device-ping d) (check "ping" (tuya_ping (device-handle d))) *unspecified*)

;; the last answer as the device sent it, or #f
(define (device-status-json d)
  (call-with-values (lambda () (tuya_status_json (device-handle d)))
    (lambda (rc s) (and (= rc TUYA_OK) s))))

;; frames and bytes (the lower layers): bytevectors

;; an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD (#f: the
;; command's own)
(define* (device-frame-build d cmd #:optional (payload #f))
  (call-with-values (lambda () (tuya_frame_build (device-handle d) cmd payload TUYA_MAX_FRAME))
    (lambda (rc f) (check "frame_build" rc) f)))

;; decrypts a received frame and keeps its data points
(define (device-frame-decode d frame)
  (check "frame_decode" (tuya_frame_decode (device-handle d) frame))
  *unspecified*)

;; sends bytes as they are; how many were sent
(define (device-send-raw d bytes) (check "send_raw" (tuya_send (device-handle d) bytes)))

;; receives one whole frame, of MINSIZE bytes at least
(define* (device-recv-frame d #:optional (minsize 0))
  (call-with-values (lambda () (tuya_recv_frame (device-handle d) TUYA_MAX_FRAME minsize))
    (lambda (rc f) (check "recv_frame" rc) f)))

;; (PROC sent? frame) for every frame sent (#t) or received; #f stops it.
;; An error in PROC goes no further.
(define (device-trace! d proc)
  (let ((h (device-handle d)))
    (if proc
        (let ((p (make-tuya_trace_fn
                  (lambda (tx frame)
                    (catch #t (lambda () (proc (not (zero? tx)) frame)) (const #f))))))
          (tuya_set_trace h p %null-pointer)
          (set-device-trace! d p))
        (begin
          (tuya_set_trace h %null-pointer %null-pointer)
          (set-device-trace! d #f)))))

;; the device [NAME] of seatuya.conf at PATH (#f: the usual place)
(define* (device-from-config name #:optional (path #f))
  (let* ((c (load-config path))
         (get (lambda (k) (config-ref c name k)))
         (id (get "device_id")) (ip (get "ip")) (key (get "local_key")) (v (get "version")))
    (close-config c)
    (unless (and id ip key)
      (throw 'seatuya TUYA_ERR_INVAL
             (string-append "seatuya: [" name "] lacks device_id, ip or local_key")))
    (open-device id ip key (or v "3.3"))))

;; seatuya.conf (seatuya.conf(5)), or a tinytuya.json: a box holding the
;; handle, #f once closed

;; the file at PATH (#f: the usual place); a throw to 'seatuya says why it
;; cannot be read
(define* (load-config #:optional (path #f) #:key (tinytuya? #f))
  (let ((c (call-with-values
               (lambda () ((if tinytuya? tuya_conf_load_tinytuya tuya_conf_load) path))
             (lambda (rc c) c))))
    (when (null-pointer? c)
      (throw 'seatuya TUYA_ERR_NOMEM "seatuya: no memory for the configuration"))
    (let ((err (call-with-values (lambda () (tuya_conf_error c))
                 (lambda (rc s) s))))
      (when (and err (not (string-null? err)))
        (tuya_conf_free c)
        (throw 'seatuya TUYA_ERR_INVAL err)))
    (make-variable c)))

;; KEY in [TABLE] (#f: tinytuya.json's top level), or #f
(define (config-ref c table key)
  (let ((p (variable-ref c)))
    (and p (call-with-values (lambda () (tuya_conf_get p table key))
             (lambda (rc s) (and (= rc TUYA_OK) s))))))

;; frees it; it may be called more than once
(define (close-config c)
  (let ((p (variable-ref c)))
    (when p
      (variable-set! c #f)
      (tuya_conf_free p))))
