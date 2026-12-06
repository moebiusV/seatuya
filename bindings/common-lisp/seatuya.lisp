;;;; seatuya.lisp -- the idiomatic layer of seatuya's Common Lisp binding,
;;;; the package SEATUYA, over the generated raw layer SEATUYA-FFI:
;;;;
;;;;   (seatuya:with-device (d (seatuya:open-device id "192.168.1.50" key :version "3.5"))
;;;;     (seatuya:refresh d)                  ; ((1 . T) (2 . 450) (3 . "hello"))
;;;;     (seatuya:set-dp d 1 t)               ; one data point
;;;;     (seatuya:write-dps d '((1 . t) (2 . 500))))   ; several, in one frame
;;;;   (seatuya:device-from-config "sousvide")         ; from seatuya.conf
;;;;
;;;; A value is T or NIL (a bool), an integer, a float, a string, or
;;;; (:json TEXT) for an object or array.  A failed call signals
;;;; SEATUYA-ERROR, whose code is the TUYA_ERR_* status.  Nothing frees a
;;;; device but CLOSE-DEVICE (WITH-DEVICE closes it however its body
;;;; ends).  The raw layer stays open: (device-handle d) for any function
;;;; of SEATUYA-FFI.
;;;;
;;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(defpackage #:seatuya
  (:use #:cl #:seatuya-ffi)
  (:export #:seatuya-error #:seatuya-error-code #:seatuya-version #:parse-protocol
           #:device #:device-p #:open-device #:device-from-config #:close-device #:with-device
           #:device-handle #:device-reconnect #:device-disconnect #:device-id #:device-host
           #:device-protocol #:device-session #:device-connected-p #:device-established-p
           #:refresh #:dps #:dp-value #:set-dp #:write-dps #:ping #:status-json
           #:frame-build #:frame-decode #:send-raw #:recv-frame #:trace-frames
           #:load-config #:config-get #:close-config #:with-config))

(in-package #:seatuya)

(define-condition seatuya-error (error)
  ((code :initarg :code :reader seatuya-error-code)
   (what :initarg :what :reader seatuya-error-what))
  (:report (lambda (c s)
             (format s "~a: ~a" (seatuya-error-what c) (tuya-errstr (seatuya-error-code c))))))

(defun check (what rc)
  "RC when it is not negative; else a SEATUYA-ERROR"
  (when (< rc 0)
    (error 'seatuya-error :code rc :what what))
  rc)

(defun seatuya-version ()
  "the library's version, \"0.2.0\""
  (tuya-version))

(defun parse-protocol (version)
  "\"3.5\" as a +TUYA-PROTO-*+ value"
  (multiple-value-bind (rc p) (tuya-protocol-parse version)
    (check (format nil "protocol ~s" version) rc)
    p))

(defstruct (device (:constructor %make-device (handle)))
  "one device: its handle, NIL once closed"
  (handle nil))

(defun open-device (device-id host local-key
                    &key (version "3.3") (port 0) timeout-ms (connect t))
  "a device, connected to HOST (port 0: the protocol's) in protocol VERSION,
unless CONNECT is NIL; TIMEOUT-MS NIL keeps the default"
  (multiple-value-bind (rc h) (tuya-new version)
    (check (format nil "tuya_new ~s" version) rc)
    (let ((d (%make-device h)) (ok nil))
      (unwind-protect
           (progn
             (check "credentials" (tuya-set-credentials h device-id local-key))
             (when timeout-ms (check "timeout" (tuya-set-timeout h timeout-ms)))
             (when connect (check (format nil "connect ~a" host) (tuya-connect h host port)))
             (setf ok t)
             d)
        (unless ok (close-device d))))))

(defun close-device (d)
  "frees the device; it may be called more than once"
  (let ((h (device-handle d)))
    (when h
      (setf (device-handle d) nil)
      (tuya-set-trace h nil)
      (tuya-free h)))
  (values))

(defmacro with-device ((var form) &body body)
  "BODY with VAR the device FORM opens, closed however BODY ends"
  `(let ((,var ,form))
     (unwind-protect (progn ,@body)
       (close-device ,var))))

(defun handle (d)
  "the raw handle, or a SEATUYA-ERROR when D is closed"
  (or (device-handle d)
      (error 'seatuya-error :code +tuya-err-state+ :what "the device is closed")))

(defun device-reconnect (d) (check "reconnect" (tuya-reconnect (handle d))) (values))
(defun device-disconnect (d) (tuya-disconnect (handle d)))
(defun got (rc s)
  "a string a call hands out: its text, \"\" when the code says it is not there"
  (if (= rc +tuya-ok+) s ""))
(defun device-id (d) (multiple-value-call #'got (tuya-device-id (handle d))))
(defun device-host (d) (multiple-value-call #'got (tuya-host (handle d))))
(defun device-protocol (d)
  "the protocol's name, \"3.5\""
  (multiple-value-call #'got (tuya-protocol-name (tuya-protocol (handle d)))))
(defun device-session (d)
  "the session's state, a +TUYA-SESSION-*+ value"
  (tuya-session (handle d)))
(defun device-connected-p (d) (>= (tuya-fd (handle d)) 0))
(defun device-established-p (d) (= (device-session d) +tuya-session-established+))

(defun value-at (h i)
  "the value at position I, and T; or NIL and NIL for none"
  (let ((ty (tuya-dp-type-at h i))
        (str (lambda () (multiple-value-call #'got (tuya-dp-str-at h i)))))
    (cond ((= ty +tuya-val-bool+) (values (/= (tuya-dp-int-at h i) 0) t))
          ((= ty +tuya-val-int+) (values (tuya-dp-int-at h i) t))
          ((= ty +tuya-val-number+)
           (let* ((s (funcall str))
                  (n (ignore-errors (let ((*read-eval* nil) (*read-default-float-format* 'double-float))
                                      (read-from-string s)))))
             (values (if (realp n) (float n 1d0) (list :json s)) t)))
          ((= ty +tuya-val-str+) (values (funcall str) t))
          ((= ty +tuya-val-json+) (values (list :json (funcall str)) t))
          (t (values nil nil)))))

(defun dps (d)
  "the data points the last exchange left: an alist, by number"
  (let ((h (handle d)) (l '()))
    (dotimes (i (tuya-dp-count h))
      (multiple-value-bind (v there) (value-at h i)
        (when there (push (cons (tuya-dp-id-at h i) v) l))))
    (sort l #'< :key #'car)))

(defun refresh (d)
  "asks the device for its data points"
  (check "refresh" (tuya-refresh (handle d)))
  (dps d))

(defun dp-value (d dp)
  "one data point's value, and T; or NIL and NIL when the device has none"
  (let* ((h (handle d)) (i (tuya-dp-index h dp)))
    (if (< i 0) (values nil nil) (value-at h i))))

(defun write-dps (d values)
  "writes an alist, number to value, in one frame, in the order of the numbers"
  (let ((h (handle d)) (ok nil))
    (check "write" (tuya-write-begin h))
    (unwind-protect
         (progn
           (dolist (p (sort (copy-list values) #'< :key #'car))
             (let ((dp (car p)) (v (cdr p)))
               (check (format nil "dp ~d" dp)
                      (cond ((or (eq v t) (null v)) (tuya-write-bool h dp (if v 1 0)))
                            ((integerp v) (tuya-write-int h dp v))
                            ((realp v) (tuya-write-number h dp (let ((*read-default-float-format* 'double-float))
                                                               (prin1-to-string (float v 1d0)))))
                            ((stringp v) (tuya-write-str h dp v))
                            ((and (consp v) (eq (car v) :json)) (tuya-write-str h dp (cadr v)))
                            (t +tuya-err-inval+)))))
           (setf ok t))
      (unless ok (tuya-write-abort h)))
    (check "write" (tuya-write-commit h))
    (values)))

(defun set-dp (d dp value)
  "writes one data point"
  (write-dps d (list (cons dp value))))

(defun ping (d)
  "sends a heartbeat and waits for its answer"
  (check "ping" (tuya-ping (handle d)))
  (values))

(defun status-json (d)
  "the last answer as the device sent it, or NIL"
  (multiple-value-bind (rc s) (tuya-status-json (handle d))
    (and (= rc +tuya-ok+) s)))

;;; frames and bytes (the lower layers): (unsigned-byte 8) vectors

(defun frame-build (d cmd &optional payload)
  "an encrypted frame for CMD (a +TUYA-CMD-*+ value), with PAYLOAD (NIL: the
command's own)"
  (multiple-value-bind (rc f) (tuya-frame-build (handle d) cmd payload +tuya-max-frame+)
    (check "frame_build" rc)
    f))

(defun frame-decode (d frame)
  "decrypts a received frame and keeps its data points"
  (check "frame_decode" (tuya-frame-decode (handle d) frame))
  (values))

(defun send-raw (d bytes)
  "sends bytes as they are; how many were sent"
  (check "send_raw" (tuya-send (handle d) bytes)))

(defun recv-frame (d &optional (minsize 0))
  "receives one whole frame, of MINSIZE bytes at least"
  (multiple-value-bind (rc f) (tuya-recv-frame (handle d) +tuya-max-frame+ minsize)
    (check "recv_frame" rc)
    f))

(defun trace-frames (d fn)
  "(FN sent-p frame) for every frame sent or received; NIL stops it.  An error
in FN goes no further."
  (tuya-set-trace (handle d) (and fn (lambda (tx frame) (funcall fn (/= tx 0) frame))))
  (values))

;;; seatuya.conf (seatuya.conf(5)), or a tinytuya.json: a cons holding the
;;; handle, NIL once closed

(defun load-config (&key path tinytuya)
  "the file at PATH (NIL: the usual place); a SEATUYA-ERROR says why it cannot
be read"
  (let ((c (nth-value 1 (if tinytuya (tuya-conf-load-tinytuya path) (tuya-conf-load path)))))
    (when (cffi:null-pointer-p c)
      (error 'seatuya-error :code +tuya-err-nomem+ :what "the configuration"))
    (let ((e (nth-value 1 (tuya-conf-error c))))
      (when (and e (plusp (length e)))
        (tuya-conf-free c)
        (error 'seatuya-error :code +tuya-err-inval+ :what e)))
    (list c)))

(defun config-get (c table key)
  "KEY in [TABLE] (NIL: tinytuya.json's top level), or NIL"
  (and (car c)
       (multiple-value-bind (rc s) (tuya-conf-get (car c) table key)
         (and (= rc +tuya-ok+) s))))

(defun close-config (c)
  "frees it; it may be called more than once"
  (when (car c)
    (tuya-conf-free (car c))
    (setf (car c) nil))
  (values))

(defmacro with-config ((var &rest args) &body body)
  "BODY with VAR the configuration LOAD-CONFIG gives for ARGS, closed after"
  `(let ((,var (load-config ,@args)))
     (unwind-protect (progn ,@body)
       (close-config ,var))))

(defun device-from-config (name &key path)
  "the device [NAME] of seatuya.conf at PATH (NIL: the usual place)"
  (multiple-value-bind (id ip key version)
      (with-config (c :path path)
        (values (config-get c name "device_id") (config-get c name "ip")
                (config-get c name "local_key") (config-get c name "version")))
    (unless (and id ip key)
      (error 'seatuya-error :code +tuya-err-inval+
                            :what (format nil "[~a] lacks device_id, ip or local_key" name)))
    (open-device id ip key :version (or version "3.3"))))
