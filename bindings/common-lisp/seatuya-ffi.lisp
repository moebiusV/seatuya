;;;; seatuya-ffi.lisp -- the raw layer of seatuya's Common Lisp binding:
;;;; the package SEATUYA-FFI, over CFFI.
;;;; Made by tools/genapi from api/seatuya.api (make api): do not edit.
;;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
;;;;
;;;; Every call of libseatuya (seatuya(3)) as a Lisp function, tuya_new as
;;;; TUYA-NEW (the foreign function itself is %TUYA-NEW), and every
;;;; constant and enum member as +TUYA-PROTO-V35+.  Strings are Lisp
;;;; strings (NIL or "" passed as NULL; NIL for a NULL result where the
;;;; call may return one); out arguments come back after the result as
;;;; multiple values; bytes and a buffer the call fills are (unsigned-byte
;;;; 8) vectors, the buffer given by its size; an array is a list.
;;;; Handles are foreign pointers, freed by their free call alone.  A
;;;; callback is a Lisp function, or NIL for none.  The library is
;;;; $SEATUYA_LIB, or libseatuya.so.2.  The idiomatic layer is SEATUYA.

(defpackage #:seatuya-ffi
  (:use #:cl)
  (:export
   #:tuya-version
   #:tuya-abi-version
   #:+tuya-ok+
   #:+tuya-err-inval+
   #:+tuya-err-nomem+
   #:+tuya-err-state+
   #:+tuya-err-resolve+
   #:+tuya-err-connect+
   #:+tuya-err-timeout+
   #:+tuya-err-io+
   #:+tuya-err-protocol+
   #:+tuya-err-crypto+
   #:+tuya-err-session+
   #:+tuya-err-device+
   #:+tuya-err-nospace+
   #:+tuya-err-again+
   #:+tuya-err-absent+
   #:tuya-errstr
   #:+tuya-cmd-udp+
   #:+tuya-cmd-ap-config+
   #:+tuya-cmd-active+
   #:+tuya-cmd-bind+
   #:+tuya-cmd-rename-gw+
   #:+tuya-cmd-rename-device+
   #:+tuya-cmd-unbind+
   #:+tuya-cmd-control+
   #:+tuya-cmd-status+
   #:+tuya-cmd-heart-beat+
   #:+tuya-cmd-dp-query+
   #:+tuya-cmd-query-wifi+
   #:+tuya-cmd-token-bind+
   #:+tuya-cmd-control-new+
   #:+tuya-cmd-enable-wifi+
   #:+tuya-cmd-dp-query-new+
   #:+tuya-cmd-scene-execute+
   #:+tuya-cmd-updatedps+
   #:+tuya-cmd-udp-new+
   #:+tuya-cmd-ap-config-new+
   #:+tuya-cmd-get-local-time+
   #:+tuya-cmd-weather-open+
   #:+tuya-cmd-weather-data+
   #:+tuya-cmd-state-upload-syn+
   #:+tuya-cmd-state-upload-syn-recv+
   #:+tuya-cmd-heart-beat-stop+
   #:+tuya-cmd-stream-trans+
   #:+tuya-cmd-get-wifi-status+
   #:+tuya-cmd-wifi-connect-test+
   #:+tuya-cmd-get-mac+
   #:+tuya-cmd-get-ir-status+
   #:+tuya-cmd-ir-tx-rx-test+
   #:+tuya-cmd-lan-gw-active+
   #:+tuya-cmd-lan-sub-dev-request+
   #:+tuya-cmd-lan-delete-sub-dev+
   #:+tuya-cmd-lan-report-sub-dev+
   #:+tuya-cmd-lan-scene+
   #:+tuya-cmd-lan-publish-cloud-config+
   #:+tuya-cmd-lan-publish-app-config+
   #:+tuya-cmd-lan-export-app-config+
   #:+tuya-cmd-lan-publish-scene-panel+
   #:+tuya-cmd-lan-remove-gw+
   #:+tuya-cmd-lan-check-gw-update+
   #:+tuya-cmd-lan-gw-update+
   #:+tuya-cmd-lan-set-gw-channel+
   #:+tuya-proto-v31+
   #:+tuya-proto-v33+
   #:+tuya-proto-v34+
   #:+tuya-proto-v35+
   #:+tuya-session-invalid+
   #:+tuya-session-starting+
   #:+tuya-session-finalizing+
   #:+tuya-session-established+
   #:+tuya-sock-no-such-host+
   #:+tuya-sock-no-sock-avail+
   #:+tuya-sock-failed+
   #:+tuya-sock-disconnected+
   #:+tuya-sock-connecting+
   #:+tuya-sock-connected+
   #:+tuya-sock-ready+
   #:+tuya-sock-receiving+
   #:+tuya-default-port+
   #:+tuya-default-retry-limit+
   #:+tuya-default-retry-delay-ms+
   #:tuya-protocol-parse
   #:tuya-protocol-name
   #:tuya-new
   #:tuya-open
   #:tuya-free
   #:tuya-set-protocol
   #:tuya-overlay-apply
   #:tuya-set-credentials
   #:tuya-device-id
   #:tuya-local-key
   #:tuya-host
   #:tuya-protocol
   #:tuya-session
   #:tuya-socket
   #:tuya-errno
   #:tuya-connect
   #:tuya-connect-resume
   #:tuya-disconnect
   #:tuya-reconnect
   #:tuya-fd
   #:+tuya-default-timeout-ms+
   #:tuya-set-timeout
   #:tuya-set-retry
   #:tuya-timeout
   #:tuya-retry-limit
   #:tuya-retry-delay
   #:tuya-set-nonblocking
   #:tuya-set-poll-dps
   #:tuya-set-device22
   #:tuya-is-device22
   #:+tuya-val-none+
   #:+tuya-val-bool+
   #:+tuya-val-int+
   #:+tuya-val-str+
   #:+tuya-val-json+
   #:+tuya-val-number+
   #:tuya-refresh
   #:tuya-ping
   #:tuya-dp-count
   #:tuya-dp-index
   #:tuya-dp-id-at
   #:tuya-dp-type-at
   #:tuya-dp-int-at
   #:tuya-dp-str-at
   #:tuya-status-json
   #:tuya-write-begin
   #:tuya-write-bool
   #:tuya-write-int
   #:tuya-write-str
   #:tuya-write-number
   #:tuya-write-commit
   #:tuya-write-abort
   #:tuya-set-bool
   #:tuya-set-int
   #:tuya-set-str
   #:tuya-set-number
   #:+tuya-max-frame+
   #:tuya-frame-build
   #:tuya-frame-decode
   #:tuya-send
   #:tuya-recv
   #:tuya-recv-frame
   #:tuya-readable
   #:tuya-writable
   #:tuya-set-trace
   #:tuya-connect-tcp
   #:tuya-session-begin
   #:tuya-session-end
   #:tuya-conf-load
   #:tuya-conf-load-tinytuya
   #:tuya-conf-error
   #:tuya-conf-get
   #:tuya-conf-set
   #:tuya-conf-free
   #:tuya-model-count
   #:tuya-model-at
   #:tuya-model-for-product
   #:tuya-model-info
   #:tuya-model-load
   #:tuya-model-error
   #:tuya-set-model
   #:tuya-match-model
   #:tuya-device-model
   #:tuya-entity-count
   #:tuya-entity-at
   #:tuya-entity-info
   #:tuya-prop-count
   #:tuya-prop-at
   #:tuya-prop-info
   #:tuya-get
   #:tuya-set
   #:tuya-set-preview
   #:tuya-entity-error
   #:tuya-prop-has-value
   #:tuya-prop-int
   #:tuya-prop-float
   #:tuya-prop-bool
   #:tuya-prop-set-int
   #:tuya-prop-set-float
   #:tuya-prop-set-bool
   #:tuya-obj-open
   #:tuya-obj-free
   #:tuya-obj-role-dp
   #:tuya-obj-has-role
   #:tuya-is
   #:tuya-obj-get-num
   #:tuya-obj-get-bool
   #:tuya-switchable-on
   #:tuya-switchable-off
   #:tuya-switchable-toggle
   #:tuya-switchable-is-on
   #:tuya-dimmable-set-percent
   #:tuya-dimmable-get-percent
   #:tuya-mode-set
   #:tuya-climate-set-temp
   #:tuya-climate-get-temp
   #:tuya-climate-set-mode
   #:tuya-climate-set-preset
   #:tuya-bulb-on
   #:tuya-bulb-off
   #:tuya-bulb-set-brightness
   #:tuya-bulb-set-color-temp
   #:tuya-outlet-on
   #:tuya-outlet-off
   #:tuya-outlet-power-w
   #:tuya-outlet-energy-kwh
   #:tuya-cover-open
   #:tuya-cover-close
   #:tuya-cover-stop
   #:tuya-cover-set-position
   #:tuya-cover-get-position
   #:tuya-fan-on
   #:tuya-fan-off
   #:tuya-fan-set-speed
   #:tuya-fan-set-preset
   #:tuya-humidifier-on
   #:tuya-humidifier-off
   #:tuya-humidifier-set-target
   #:tuya-humidifier-set-mode
   #:tuya-vacuum-start
   #:tuya-vacuum-stop
   #:tuya-vacuum-return-to-base
   #:tuya-lock-unlock
   #:tuya-lock-is-locked
   #:tuya-water-heater-on
   #:tuya-water-heater-off
   #:tuya-water-heater-set-temp
   #:tuya-water-heater-get-temp
   #:tuya-valve-open
   #:tuya-valve-close
   #:tuya-siren-on
   #:tuya-siren-off
   #:tuya-siren-set-volume
   #:tuya-siren-set-tone
   #:tuya-cloud-new
   #:tuya-cloud-free
   #:tuya-cloud-use-https
   #:tuya-cloud-call
   #:tuya-cloud-device-info
   #:tuya-cloud-devices
   #:tuya-cloud-device-at
   #:tuya-cloud-thing-model
   #:tuya-thing2dev
   #:tuya-cloud-error
   #:+tuya-report-unasked+
   #:+tuya-report-declined+
   #:+tuya-report-accepted+
   #:+tuya-report-sent+
   #:tuya-report-make
   #:tuya-report-install
   #:tuya-report-state
   #:tuya-report-answer
   #:tuya-report-send
   #:tuya-report-set-url
   #:tuya-report-url))

(in-package #:seatuya-ffi)

(cffi:load-foreign-library
 (let ((lib (uiop:getenv "SEATUYA_LIB")))
   (if (and lib (plusp (length lib))) lib "libseatuya.so.2")))

;; a string argument: NULL for NIL or ""
(defmacro with-cstr ((p s) &body body)
  (let ((g (gensym)))
    `(let ((,g ,s))
       (if (or (null ,g) (zerop (length ,g)))
           (let ((,p (cffi:null-pointer))) ,@body)
           (cffi:with-foreign-string (,p ,g :encoding :utf-8) ,@body)))))

;; a string the library returned, copied; NIL for NULL
(defun ptr-string (p)
  (if (cffi:null-pointer-p p) nil (cffi:foreign-string-to-lisp p :encoding :utf-8)))

;; N bytes at P as a vector (none for NULL or N < 1)
(defun ptr-bytes (p n)
  (let ((v (make-array (max 0 n) :element-type '(unsigned-byte 8))))
    (unless (cffi:null-pointer-p p)
      (dotimes (i (length v)) (setf (aref v i) (cffi:mem-aref p :uint8 i))))
    v))

;; a vector of bytes (or a string, as UTF-8) in foreign memory
(defmacro with-bytes ((p v) &body body)
  (let ((g (gensym)) (n (gensym)))
    `(let* ((,g (let ((x ,v)) (if (stringp x) (babel:string-to-octets x :encoding :utf-8) x)))
            (,n (length ,g)))
       (cffi:with-foreign-pointer (,p (max 1 ,n))
         (dotimes (i ,n) (setf (cffi:mem-aref ,p :uint8 i) (aref ,g i)))
         ,@body))))

;; a list of numbers from 0 to 65535 as uint16_t values
(defmacro with-u16-array ((p l) &body body)
  (let ((g (gensym)))
    `(let ((,g ,l))
       (cffi:with-foreign-object (,p :uint16 (max 1 (length ,g)))
         (loop for x in ,g for i from 0 do (setf (cffi:mem-aref ,p :uint16 i) x))
         ,@body))))

;; the callbacks set, by the address of the handle they were set on
(defvar *callbacks* (make-hash-table))

;; FN kept for HANDLE (NIL forgets it): the ctx to pass, or NIL
(defun keep-callback (handle fn)
  (let ((k (cffi:pointer-address handle)))
    (if fn
        (progn (setf (gethash k *callbacks*) fn) handle)
        (progn (remhash k *callbacks*) nil))))

;; enum tuya_err
(defconstant +tuya-ok+ 0)
(defconstant +tuya-err-inval+ -1)
(defconstant +tuya-err-nomem+ -2)
(defconstant +tuya-err-state+ -3)
(defconstant +tuya-err-resolve+ -4)
(defconstant +tuya-err-connect+ -5)
(defconstant +tuya-err-timeout+ -6)
(defconstant +tuya-err-io+ -7)
(defconstant +tuya-err-protocol+ -8)
(defconstant +tuya-err-crypto+ -9)
(defconstant +tuya-err-session+ -10)
(defconstant +tuya-err-device+ -11)
(defconstant +tuya-err-nospace+ -12)
(defconstant +tuya-err-again+ -13)
(defconstant +tuya-err-absent+ -14)

;; enum tuya_command
(defconstant +tuya-cmd-udp+ 0)
(defconstant +tuya-cmd-ap-config+ 1)
(defconstant +tuya-cmd-active+ 2)
(defconstant +tuya-cmd-bind+ 3)
(defconstant +tuya-cmd-rename-gw+ 4)
(defconstant +tuya-cmd-rename-device+ 5)
(defconstant +tuya-cmd-unbind+ 6)
(defconstant +tuya-cmd-control+ 7)
(defconstant +tuya-cmd-status+ 8)
(defconstant +tuya-cmd-heart-beat+ 9)
(defconstant +tuya-cmd-dp-query+ 10)
(defconstant +tuya-cmd-query-wifi+ 11)
(defconstant +tuya-cmd-token-bind+ 12)
(defconstant +tuya-cmd-control-new+ 13)
(defconstant +tuya-cmd-enable-wifi+ 14)
(defconstant +tuya-cmd-dp-query-new+ 16)
(defconstant +tuya-cmd-scene-execute+ 17)
(defconstant +tuya-cmd-updatedps+ 18)
(defconstant +tuya-cmd-udp-new+ 19)
(defconstant +tuya-cmd-ap-config-new+ 20)
(defconstant +tuya-cmd-get-local-time+ 28)
(defconstant +tuya-cmd-weather-open+ 32)
(defconstant +tuya-cmd-weather-data+ 33)
(defconstant +tuya-cmd-state-upload-syn+ 34)
(defconstant +tuya-cmd-state-upload-syn-recv+ 35)
(defconstant +tuya-cmd-heart-beat-stop+ 37)
(defconstant +tuya-cmd-stream-trans+ 38)
(defconstant +tuya-cmd-get-wifi-status+ 43)
(defconstant +tuya-cmd-wifi-connect-test+ 44)
(defconstant +tuya-cmd-get-mac+ 45)
(defconstant +tuya-cmd-get-ir-status+ 46)
(defconstant +tuya-cmd-ir-tx-rx-test+ 47)
(defconstant +tuya-cmd-lan-gw-active+ 240)
(defconstant +tuya-cmd-lan-sub-dev-request+ 241)
(defconstant +tuya-cmd-lan-delete-sub-dev+ 242)
(defconstant +tuya-cmd-lan-report-sub-dev+ 243)
(defconstant +tuya-cmd-lan-scene+ 244)
(defconstant +tuya-cmd-lan-publish-cloud-config+ 245)
(defconstant +tuya-cmd-lan-publish-app-config+ 246)
(defconstant +tuya-cmd-lan-export-app-config+ 247)
(defconstant +tuya-cmd-lan-publish-scene-panel+ 248)
(defconstant +tuya-cmd-lan-remove-gw+ 249)
(defconstant +tuya-cmd-lan-check-gw-update+ 250)
(defconstant +tuya-cmd-lan-gw-update+ 251)
(defconstant +tuya-cmd-lan-set-gw-channel+ 252)

;; enum tuya_protocol
(defconstant +tuya-proto-v31+ 0)
(defconstant +tuya-proto-v33+ 1)
(defconstant +tuya-proto-v34+ 2)
(defconstant +tuya-proto-v35+ 3)

;; enum tuya_session_state
(defconstant +tuya-session-invalid+ 0)
(defconstant +tuya-session-starting+ 1)
(defconstant +tuya-session-finalizing+ 2)
(defconstant +tuya-session-established+ 3)

;; enum tuya_socket_state
(defconstant +tuya-sock-no-such-host+ 0)
(defconstant +tuya-sock-no-sock-avail+ 1)
(defconstant +tuya-sock-failed+ 2)
(defconstant +tuya-sock-disconnected+ 3)
(defconstant +tuya-sock-connecting+ 4)
(defconstant +tuya-sock-connected+ 5)
(defconstant +tuya-sock-ready+ 6)
(defconstant +tuya-sock-receiving+ 7)

(defconstant +tuya-default-port+ 6668)

(defconstant +tuya-default-retry-limit+ 5)

(defconstant +tuya-default-retry-delay-ms+ 100)

(defconstant +tuya-default-timeout-ms+ 1000)

;; enum tuya_value_type
(defconstant +tuya-val-none+ 0)
(defconstant +tuya-val-bool+ 1)
(defconstant +tuya-val-int+ 2)
(defconstant +tuya-val-str+ 3)
(defconstant +tuya-val-json+ 4)
(defconstant +tuya-val-number+ 5)

(defconstant +tuya-max-frame+ 4096)

;; enum tuya_report_state
(defconstant +tuya-report-unasked+ 0)
(defconstant +tuya-report-declined+ 1)
(defconstant +tuya-report-accepted+ 2)
(defconstant +tuya-report-sent+ 3)

;; told of each frame sent or received: the Lisp function kept
;; under the ctx's address; an error in it goes no further
(cffi:defcallback %trampoline-tuya-trace-fn :void ((ctx :pointer) (tx :int) (buf :pointer) (len :int))
  (let ((fn (gethash (cffi:pointer-address ctx) *callbacks*)))
    (when fn
      (ignore-errors (funcall fn tx (ptr-bytes buf len)))))
  (values))

;;; ---- Version ----

(cffi:defcfun ("tuya_version" %tuya-version) :pointer)

(defun tuya-version ()
  "the library's version, \"0.2.0\""
  (let ((rv (%tuya-version)))
    (or (ptr-string rv) "")))

(cffi:defcfun ("tuya_abi_version" %tuya-abi-version) :int)

(defun tuya-abi-version ()
  "the ABI generation, raised only when a symbol changes meaning or goes"
  (let ((rv (%tuya-abi-version)))
    rv))

;;; ---- Status codes ----

(cffi:defcfun ("tuya_errstr" %tuya-errstr) :pointer
  (err :int))

(defun tuya-errstr (err)
  "the words for a status code"
  (let ((rv (%tuya-errstr err)))
    (or (ptr-string rv) "")))

;;; ---- Rules ----

;;; ---- Tuya command types ----

;;; ---- Protocol versions ----

;;; ---- Session state ----

;;; ---- Socket state ----

;;; ---- Opaque device handle ----

;;; ---- Constants ----

;;; ---- Protocol names ----

(cffi:defcfun ("tuya_protocol_parse" %tuya-protocol-parse) :int
  (s :pointer)
  (out :pointer))

(defun tuya-protocol-parse (s)
  "a protocol version from its name, \"3.1\" to \"3.5\""
  (with-cstr (s-s s)
    (cffi:with-foreign-object (o-out :int)
      (let ((rv (%tuya-protocol-parse s-s o-out)))
        (values rv (cffi:mem-ref o-out :int))))))

(cffi:defcfun ("tuya_protocol_name" %tuya-protocol-name) :int
  (p :int)
  (out :pointer))

(defun tuya-protocol-name (p)
  "the name of a protocol version, \"3.3\", into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-protocol-name p o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

;;; ---- Handles ----

(cffi:defcfun ("tuya_new" %tuya-new) :int
  (out :pointer)
  (version :pointer))

(defun tuya-new (version)
  "a new handle, not connected, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (with-cstr (s-version version)
      (let ((rv (%tuya-new o-out s-version)))
        (values rv (cffi:mem-ref o-out :pointer))))))

(cffi:defcfun ("tuya_open" %tuya-open) :int
  (out :pointer)
  (device-id :pointer)
  (host :pointer)
  (local-key :pointer)
  (version :pointer))

(defun tuya-open (device-id host local-key version)
  "a new handle into *out, its credentials set, connected and negotiated"
  (cffi:with-foreign-object (o-out :pointer)
    (with-cstr (s-device-id device-id)
      (with-cstr (s-host host)
        (with-cstr (s-local-key local-key)
          (with-cstr (s-version version)
            (let ((rv (%tuya-open o-out s-device-id s-host s-local-key s-version)))
              (values rv (cffi:mem-ref o-out :pointer)))))))))

(cffi:defcfun ("tuya_free" %tuya-free) :void
  (dev :pointer))

(defun tuya-free (dev)
  "disconnect and free a handle"
  (let ((rv (%tuya-free dev)))
    (declare (ignore rv))
    (values)))

(cffi:defcfun ("tuya_set_protocol" %tuya-set-protocol) :int
  (dev :pointer)
  (version :pointer))

(defun tuya-set-protocol (dev version)
  "change the protocol of a handle that is not connected"
  (with-cstr (s-version version)
    (let ((rv (%tuya-set-protocol dev s-version)))
      rv)))

(cffi:defcfun ("tuya_overlay_apply" %tuya-overlay-apply) :int
  (dev :pointer)
  (product-id :pointer)
  (config-stem :pointer))

(defun tuya-overlay-apply (dev product-id config-stem)
  "set a handle's protocol and device22 from what is known of the product"
  (with-cstr (s-product-id product-id)
    (with-cstr (s-config-stem config-stem)
      (let ((rv (%tuya-overlay-apply dev s-product-id s-config-stem)))
        rv))))

(cffi:defcfun ("tuya_set_credentials" %tuya-set-credentials) :int
  (dev :pointer)
  (device-id :pointer)
  (local-key :pointer))

(defun tuya-set-credentials (dev device-id local-key)
  "set the device id and local key"
  (with-cstr (s-device-id device-id)
    (with-cstr (s-local-key local-key)
      (let ((rv (%tuya-set-credentials dev s-device-id s-local-key)))
        rv))))

(cffi:defcfun ("tuya_device_id" %tuya-device-id) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-device-id (dev)
  "the device id, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-device-id dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_local_key" %tuya-local-key) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-local-key (dev)
  "the local key, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-local-key dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_host" %tuya-host) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-host (dev)
  "the host it connects to, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-host dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_protocol" %tuya-protocol) :int
  (dev :pointer))

(defun tuya-protocol (dev)
  "the protocol version"
  (let ((rv (%tuya-protocol dev)))
    rv))

(cffi:defcfun ("tuya_session" %tuya-session) :int
  (dev :pointer))

(defun tuya-session (dev)
  "the state of the session"
  (let ((rv (%tuya-session dev)))
    rv))

(cffi:defcfun ("tuya_socket" %tuya-socket) :int
  (dev :pointer))

(defun tuya-socket (dev)
  "the state of the socket"
  (let ((rv (%tuya-socket dev)))
    rv))

(cffi:defcfun ("tuya_errno" %tuya-errno) :int
  (dev :pointer))

(defun tuya-errno (dev)
  "the status code of the handle's last failing call, TUYA_OK when it succeeded"
  (let ((rv (%tuya-errno dev)))
    rv))

;;; ---- Connection ----

(cffi:defcfun ("tuya_connect" %tuya-connect) :int
  (dev :pointer)
  (host :pointer)
  (port :int))

(defun tuya-connect (dev host port)
  "connect to a host and port and negotiate the session"
  (with-cstr (s-host host)
    (let ((rv (%tuya-connect dev s-host port)))
      rv)))

(cffi:defcfun ("tuya_connect_resume" %tuya-connect-resume) :int
  (dev :pointer))

(defun tuya-connect-resume (dev)
  "carry on a non-blocking connect"
  (let ((rv (%tuya-connect-resume dev)))
    rv))

(cffi:defcfun ("tuya_disconnect" %tuya-disconnect) :void
  (dev :pointer))

(defun tuya-disconnect (dev)
  "close the connection"
  (let ((rv (%tuya-disconnect dev)))
    (declare (ignore rv))
    (values)))

(cffi:defcfun ("tuya_reconnect" %tuya-reconnect) :int
  (dev :pointer))

(defun tuya-reconnect (dev)
  "reconnect to the same host, with a status code"
  (let ((rv (%tuya-reconnect dev)))
    rv))

(cffi:defcfun ("tuya_fd" %tuya-fd) :intptr
  (dev :pointer))

(defun tuya-fd (dev)
  "the socket, for an event loop; -1 when not connected"
  (let ((rv (%tuya-fd dev)))
    rv))

;;; ---- Timing and retry ----

(cffi:defcfun ("tuya_set_timeout" %tuya-set-timeout) :int
  (dev :pointer)
  (ms :int))

(defun tuya-set-timeout (dev ms)
  "the deadline of a round trip, in milliseconds"
  (let ((rv (%tuya-set-timeout dev ms)))
    rv))

(cffi:defcfun ("tuya_set_retry" %tuya-set-retry) :int
  (dev :pointer)
  (limit :int)
  (delay-ms :int))

(defun tuya-set-retry (dev limit delay-ms)
  "how often, and how far apart, a failed exchange is retried"
  (let ((rv (%tuya-set-retry dev limit delay-ms)))
    rv))

(cffi:defcfun ("tuya_timeout" %tuya-timeout) :int
  (dev :pointer))

(defun tuya-timeout (dev)
  "the deadline of a round trip, in milliseconds"
  (let ((rv (%tuya-timeout dev)))
    rv))

(cffi:defcfun ("tuya_retry_limit" %tuya-retry-limit) :int
  (dev :pointer))

(defun tuya-retry-limit (dev)
  "how often a failed exchange is retried"
  (let ((rv (%tuya-retry-limit dev)))
    rv))

(cffi:defcfun ("tuya_retry_delay" %tuya-retry-delay) :int
  (dev :pointer))

(defun tuya-retry-delay (dev)
  "the milliseconds between retries"
  (let ((rv (%tuya-retry-delay dev)))
    rv))

(cffi:defcfun ("tuya_set_nonblocking" %tuya-set-nonblocking) :int
  (dev :pointer)
  (enable :int))

(defun tuya-set-nonblocking (dev enable)
  "non-blocking mode on (1) or off (0)"
  (let ((rv (%tuya-set-nonblocking dev enable)))
    rv))

;;; ---- device22 ----

(cffi:defcfun ("tuya_set_poll_dps" %tuya-set-poll-dps) :int
  (dev :pointer)
  (dps :pointer)
  (n :int))

(defun tuya-set-poll-dps (dev dps)
  "the data points a device22 status query asks for"
  (with-u16-array (a-dps dps)
    (let ((rv (%tuya-set-poll-dps dev a-dps (length dps))))
      rv)))

(cffi:defcfun ("tuya_set_device22" %tuya-set-device22) :void
  (dev :pointer)
  (null-dps-json :pointer))

(defun tuya-set-device22 (dev null-dps-json)
  "poll the data points named (device22 mode), or stop with NULL"
  (with-cstr (s-null-dps-json null-dps-json)
    (let ((rv (%tuya-set-device22 dev s-null-dps-json)))
      (declare (ignore rv))
      (values))))

(cffi:defcfun ("tuya_is_device22" %tuya-is-device22) :uint8
  (dev :pointer))

(defun tuya-is-device22 (dev)
  "whether device22 mode is on"
  (let ((rv (%tuya-is-device22 dev)))
    (/= rv 0)))

;;; ---- Data points ----

(cffi:defcfun ("tuya_refresh" %tuya-refresh) :int
  (dev :pointer))

(defun tuya-refresh (dev)
  "ask the device for its data points and keep them on the handle"
  (let ((rv (%tuya-refresh dev)))
    rv))

(cffi:defcfun ("tuya_ping" %tuya-ping) :int
  (dev :pointer))

(defun tuya-ping (dev)
  "a heartbeat: whether the device answers"
  (let ((rv (%tuya-ping dev)))
    rv))

(cffi:defcfun ("tuya_dp_count" %tuya-dp-count) :int
  (dev :pointer))

(defun tuya-dp-count (dev)
  "how many data points the handle holds"
  (let ((rv (%tuya-dp-count dev)))
    rv))

(cffi:defcfun ("tuya_dp_index" %tuya-dp-index) :int
  (dev :pointer)
  (dp :uint16))

(defun tuya-dp-index (dev dp)
  "the position of data point dp, or -1"
  (let ((rv (%tuya-dp-index dev dp)))
    rv))

(cffi:defcfun ("tuya_dp_id_at" %tuya-dp-id-at) :uint16
  (dev :pointer)
  (i :int))

(defun tuya-dp-id-at (dev i)
  "the id of the data point at position i"
  (let ((rv (%tuya-dp-id-at dev i)))
    rv))

(cffi:defcfun ("tuya_dp_type_at" %tuya-dp-type-at) :int
  (dev :pointer)
  (i :int))

(defun tuya-dp-type-at (dev i)
  "the kind of the value at position i, enum tuya_value_type"
  (let ((rv (%tuya-dp-type-at dev i)))
    rv))

(cffi:defcfun ("tuya_dp_int_at" %tuya-dp-int-at) :int32
  (dev :pointer)
  (i :int))

(defun tuya-dp-int-at (dev i)
  "the value at position i, a bool or int"
  (let ((rv (%tuya-dp-int-at dev i)))
    rv))

(cffi:defcfun ("tuya_dp_str_at" %tuya-dp-str-at) :int
  (dev :pointer)
  (i :int)
  (out :pointer))

(defun tuya-dp-str-at (dev i)
  "the value at position i as text, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-dp-str-at dev i o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_status_json" %tuya-status-json) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-status-json (dev)
  "the data points as the device sent them, JSON, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-status-json dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

;;; ---- Writing data points ----

(cffi:defcfun ("tuya_write_begin" %tuya-write-begin) :int
  (dev :pointer))

(defun tuya-write-begin (dev)
  "open a batch of writes"
  (let ((rv (%tuya-write-begin dev)))
    rv))

(cffi:defcfun ("tuya_write_bool" %tuya-write-bool) :int
  (dev :pointer)
  (dp :uint16)
  (value :int))

(defun tuya-write-bool (dev dp value)
  "add a bool (0 or 1) to the batch"
  (let ((rv (%tuya-write-bool dev dp value)))
    rv))

(cffi:defcfun ("tuya_write_int" %tuya-write-int) :int
  (dev :pointer)
  (dp :uint16)
  (value :int32))

(defun tuya-write-int (dev dp value)
  "add an integer to the batch"
  (let ((rv (%tuya-write-int dev dp value)))
    rv))

(cffi:defcfun ("tuya_write_str" %tuya-write-str) :int
  (dev :pointer)
  (dp :uint16)
  (value :pointer))

(defun tuya-write-str (dev dp value)
  "add a string to the batch"
  (with-cstr (s-value value)
    (let ((rv (%tuya-write-str dev dp s-value)))
      rv)))

(cffi:defcfun ("tuya_write_number" %tuya-write-number) :int
  (dev :pointer)
  (dp :uint16)
  (text :pointer))

(defun tuya-write-number (dev dp text)
  "add a number, given as text, to the batch"
  (with-cstr (s-text text)
    (let ((rv (%tuya-write-number dev dp s-text)))
      rv)))

(cffi:defcfun ("tuya_write_commit" %tuya-write-commit) :int
  (dev :pointer))

(defun tuya-write-commit (dev)
  "send the batch in one frame and keep the answer"
  (let ((rv (%tuya-write-commit dev)))
    rv))

(cffi:defcfun ("tuya_write_abort" %tuya-write-abort) :void
  (dev :pointer))

(defun tuya-write-abort (dev)
  "drop the batch"
  (let ((rv (%tuya-write-abort dev)))
    (declare (ignore rv))
    (values)))

(cffi:defcfun ("tuya_set_bool" %tuya-set-bool) :int
  (dev :pointer)
  (dp :uint16)
  (value :int))

(defun tuya-set-bool (dev dp value)
  "write one bool (0 or 1)"
  (let ((rv (%tuya-set-bool dev dp value)))
    rv))

(cffi:defcfun ("tuya_set_int" %tuya-set-int) :int
  (dev :pointer)
  (dp :uint16)
  (value :int32))

(defun tuya-set-int (dev dp value)
  "write one integer"
  (let ((rv (%tuya-set-int dev dp value)))
    rv))

(cffi:defcfun ("tuya_set_str" %tuya-set-str) :int
  (dev :pointer)
  (dp :uint16)
  (value :pointer))

(defun tuya-set-str (dev dp value)
  "write one string"
  (with-cstr (s-value value)
    (let ((rv (%tuya-set-str dev dp s-value)))
      rv)))

(cffi:defcfun ("tuya_set_number" %tuya-set-number) :int
  (dev :pointer)
  (dp :uint16)
  (text :pointer))

(defun tuya-set-number (dev dp text)
  "write one number, given as text"
  (with-cstr (s-text text)
    (let ((rv (%tuya-set-number dev dp s-text)))
      rv)))

;;; ---- Raw frames ----

(cffi:defcfun ("tuya_frame_build" %tuya-frame-build) :int
  (dev :pointer)
  (cmd :int)
  (payload :pointer)
  (out :pointer)
  (cap :int))

(defun tuya-frame-build (dev cmd payload cap)
  "an encrypted frame for a command, into the caller's buffer"
  (with-cstr (s-payload payload)
    (cffi:with-foreign-pointer (b-out (max 1 cap))
      (let ((rv (%tuya-frame-build dev cmd s-payload b-out (max 1 cap))))
        (values rv (ptr-bytes b-out rv))))))

(cffi:defcfun ("tuya_frame_decode" %tuya-frame-decode) :int
  (dev :pointer)
  (in :pointer)
  (len :int))

(defun tuya-frame-decode (dev in)
  "decrypt a received frame and keep its data points"
  (with-bytes (p-in in)
    (let ((rv (%tuya-frame-decode dev p-in (length in))))
      rv)))

(cffi:defcfun ("tuya_send" %tuya-send) :int
  (dev :pointer)
  (buf :pointer)
  (len :int))

(defun tuya-send (dev buf)
  "send bytes as they are"
  (with-bytes (p-buf buf)
    (let ((rv (%tuya-send dev p-buf (length buf))))
      rv)))

(cffi:defcfun ("tuya_recv" %tuya-recv) :int
  (dev :pointer)
  (buf :pointer)
  (cap :int))

(defun tuya-recv (dev cap)
  "receive what bytes there are"
  (cffi:with-foreign-pointer (b-buf (max 1 cap))
    (let ((rv (%tuya-recv dev b-buf (max 1 cap))))
      (values rv (ptr-bytes b-buf rv)))))

(cffi:defcfun ("tuya_recv_frame" %tuya-recv-frame) :int
  (dev :pointer)
  (buf :pointer)
  (cap :int)
  (minsize :int))

(defun tuya-recv-frame (dev cap minsize)
  "receive one whole frame"
  (cffi:with-foreign-pointer (b-buf (max 1 cap))
    (let ((rv (%tuya-recv-frame dev b-buf (max 1 cap) minsize)))
      (values rv (ptr-bytes b-buf rv)))))

(cffi:defcfun ("tuya_readable" %tuya-readable) :int
  (dev :pointer))

(defun tuya-readable (dev)
  "1 when a receive would not wait"
  (let ((rv (%tuya-readable dev)))
    rv))

(cffi:defcfun ("tuya_writable" %tuya-writable) :int
  (dev :pointer))

(defun tuya-writable (dev)
  "1 when a send would not wait"
  (let ((rv (%tuya-writable dev)))
    rv))

(cffi:defcfun ("tuya_set_trace" %tuya-set-trace) :void
  (dev :pointer)
  (cb :pointer)
  (ctx :pointer))

(defun tuya-set-trace (dev cb)
  "a function told of every frame, for debugging"
  (let ((ctx (keep-callback dev cb)))
    (let ((rv (%tuya-set-trace dev (if ctx (cffi:callback %trampoline-tuya-trace-fn) (cffi:null-pointer)) (or ctx (cffi:null-pointer)))))
      (declare (ignore rv))
      (values))))

;;; ---- The handshake, step by step ----

(cffi:defcfun ("tuya_connect_tcp" %tuya-connect-tcp) :int
  (dev :pointer)
  (host :pointer)
  (port :int))

(defun tuya-connect-tcp (dev host port)
  "connect to a host and port without the handshake"
  (with-cstr (s-host host)
    (let ((rv (%tuya-connect-tcp dev s-host port)))
      rv)))

(cffi:defcfun ("tuya_session_begin" %tuya-session-begin) :int
  (dev :pointer))

(defun tuya-session-begin (dev)
  "send the handshake's opening frame"
  (let ((rv (%tuya-session-begin dev)))
    rv))

(cffi:defcfun ("tuya_session_end" %tuya-session-end) :int
  (dev :pointer)
  (in :pointer)
  (len :int))

(defun tuya-session-end (dev in)
  "check the device's answer and send the closing frame"
  (with-bytes (p-in in)
    (let ((rv (%tuya-session-end dev p-in (length in))))
      rv)))

;;; ---- Configuration files ----

(cffi:defcfun ("tuya_conf_load" %tuya-conf-load) :int
  (path :pointer)
  (out :pointer))

(defun tuya-conf-load (path)
  "read seatuya.conf at PATH (NULL or \"\": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out"
  (with-cstr (s-path path)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-conf-load s-path o-out)))
        (values rv (cffi:mem-ref o-out :pointer))))))

(cffi:defcfun ("tuya_conf_load_tinytuya" %tuya-conf-load-tinytuya) :int
  (path :pointer)
  (out :pointer))

(defun tuya-conf-load-tinytuya (path)
  "read tinytuya.json at PATH (NULL or \"\": tinytuya.json in the current directory), a handle into *out"
  (with-cstr (s-path path)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-conf-load-tinytuya s-path o-out)))
        (values rv (cffi:mem-ref o-out :pointer))))))

(cffi:defcfun ("tuya_conf_error" %tuya-conf-error) :int
  (conf :pointer)
  (out :pointer))

(defun tuya-conf-error (conf)
  "why the file was not read: the code, and the words into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-conf-error conf o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_conf_get" %tuya-conf-get) :int
  (conf :pointer)
  (table :pointer)
  (key :pointer)
  (out :pointer))

(defun tuya-conf-get (conf table key)
  "the value of KEY in [TABLE], into *out"
  (with-cstr (s-table table)
    (with-cstr (s-key key)
      (cffi:with-foreign-object (o-out :pointer)
        (let ((rv (%tuya-conf-get conf s-table s-key o-out)))
          (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))))

(cffi:defcfun ("tuya_conf_set" %tuya-conf-set) :int
  (path :pointer)
  (table :pointer)
  (key :pointer)
  (value :pointer))

(defun tuya-conf-set (path table key value)
  "write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or \"\": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept"
  (with-cstr (s-path path)
    (with-cstr (s-table table)
      (with-cstr (s-key key)
        (with-cstr (s-value value)
          (let ((rv (%tuya-conf-set s-path s-table s-key s-value)))
            rv))))))

(cffi:defcfun ("tuya_conf_free" %tuya-conf-free) :void
  (conf :pointer))

(defun tuya-conf-free (conf)
  "free the handle"
  (let ((rv (%tuya-conf-free conf)))
    (declare (ignore rv))
    (values)))

;;; ---- Models and entities ----

(cffi:defcfun ("tuya_model_count" %tuya-model-count) :int)

(defun tuya-model-count ()
  "how many models there are"
  (let ((rv (%tuya-model-count)))
    rv))

(cffi:defcfun ("tuya_model_at" %tuya-model-at) :int
  (i :int)
  (out :pointer))

(defun tuya-model-at (i)
  "the stem of the Ith model (0 up, in the order of the stems), into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-model-at i o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_model_for_product" %tuya-model-for-product) :int
  (product-id :pointer)
  (i :int)
  (out :pointer))

(defun tuya-model-for-product (product-id i)
  "the stem of the Ith model that lists the product id (run-time models first), into *out"
  (with-cstr (s-product-id product-id)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-model-for-product s-product-id i o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_model_info" %tuya-model-info) :int
  (stem :pointer)
  (key :pointer)
  (out :pointer))

(defun tuya-model-info (stem key)
  "a fact about the model of STEM, into *out"
  (with-cstr (s-stem stem)
    (with-cstr (s-key key)
      (cffi:with-foreign-object (o-out :pointer)
        (let ((rv (%tuya-model-info s-stem s-key o-out)))
          (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))))

(cffi:defcfun ("tuya_model_load" %tuya-model-load) :int
  (path :pointer))

(defun tuya-model-load (path)
  "load the models of a .device file, or of every one in a directory, over those held: how many"
  (with-cstr (s-path path)
    (let ((rv (%tuya-model-load s-path)))
      rv)))

(cffi:defcfun ("tuya_model_error" %tuya-model-error) :int
  (out :pointer))

(defun tuya-model-error ()
  "what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-model-error o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_set_model" %tuya-set-model) :int
  (dev :pointer)
  (stem-or-product :pointer))

(defun tuya-set-model (dev stem-or-product)
  "set a device's model, by stem or product id"
  (with-cstr (s-stem-or-product stem-or-product)
    (let ((rv (%tuya-set-model dev s-stem-or-product)))
      rv)))

(cffi:defcfun ("tuya_match_model" %tuya-match-model) :int
  (dev :pointer)
  (product-id :pointer)
  (out :pointer))

(defun tuya-match-model (dev product-id)
  "the stem of the model a product id would get on this device, into *out"
  (with-cstr (s-product-id product-id)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-match-model dev s-product-id o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_device_model" %tuya-device-model) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-device-model (dev)
  "the stem of a device's model, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-device-model dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_entity_count" %tuya-entity-count) :int
  (dev :pointer))

(defun tuya-entity-count (dev)
  "how many entities a device's model has"
  (let ((rv (%tuya-entity-count dev)))
    rv))

(cffi:defcfun ("tuya_entity_at" %tuya-entity-at) :int
  (dev :pointer)
  (i :int)
  (out :pointer))

(defun tuya-entity-at (dev i)
  "the key of the Ith entity, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-entity-at dev i o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_entity_info" %tuya-entity-info) :int
  (dev :pointer)
  (ent :pointer)
  (key :pointer)
  (out :pointer))

(defun tuya-entity-info (dev ent key)
  "a fact about an entity, into *out"
  (with-cstr (s-ent ent)
    (with-cstr (s-key key)
      (cffi:with-foreign-object (o-out :pointer)
        (let ((rv (%tuya-entity-info dev s-ent s-key o-out)))
          (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))))

(cffi:defcfun ("tuya_prop_count" %tuya-prop-count) :int
  (dev :pointer)
  (ent :pointer))

(defun tuya-prop-count (dev ent)
  "how many properties an entity has"
  (with-cstr (s-ent ent)
    (let ((rv (%tuya-prop-count dev s-ent)))
      rv)))

(cffi:defcfun ("tuya_prop_at" %tuya-prop-at) :int
  (dev :pointer)
  (ent :pointer)
  (i :int)
  (out :pointer))

(defun tuya-prop-at (dev ent i)
  "the name of the Ith property of an entity, into *out"
  (with-cstr (s-ent ent)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-prop-at dev s-ent i o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_prop_info" %tuya-prop-info) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (key :pointer)
  (out :pointer))

(defun tuya-prop-info (dev ent prop key)
  "a fact about a property, into *out"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (with-cstr (s-key key)
        (cffi:with-foreign-object (o-out :pointer)
          (let ((rv (%tuya-prop-info dev s-ent s-prop s-key o-out)))
            (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))))

(cffi:defcfun ("tuya_get" %tuya-get) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (out :pointer))

(defun tuya-get (dev ent prop)
  "the value of a property, into *out"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (cffi:with-foreign-object (o-out :pointer)
        (let ((rv (%tuya-get dev s-ent s-prop o-out)))
          (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))))

(cffi:defcfun ("tuya_set" %tuya-set) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (value :pointer))

(defun tuya-set (dev ent prop value)
  "set a property to a value, by the rules of the model"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (with-cstr (s-value value)
        (let ((rv (%tuya-set dev s-ent s-prop s-value)))
          rv)))))

(cffi:defcfun ("tuya_set_preview" %tuya-set-preview) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (value :pointer)
  (out :pointer))

(defun tuya-set-preview (dev ent prop value)
  "the ID=JSON lines tuya_set would write, into *out; writes nothing"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (with-cstr (s-value value)
        (cffi:with-foreign-object (o-out :pointer)
          (let ((rv (%tuya-set-preview dev s-ent s-prop s-value o-out)))
            (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))))

(cffi:defcfun ("tuya_entity_error" %tuya-entity-error) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-entity-error (dev)
  "why the last entity call failed, into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-entity-error dev o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_prop_has_value" %tuya-prop-has-value) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer))

(defun tuya-prop-has-value (dev ent prop)
  "TUYA_OK when a property has a value now"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-has-value dev s-ent s-prop)))
        rv))))

(cffi:defcfun ("tuya_prop_int" %tuya-prop-int) :int32
  (dev :pointer)
  (ent :pointer)
  (prop :pointer))

(defun tuya-prop-int (dev ent prop)
  "a property's value as an int (0 when it has none)"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-int dev s-ent s-prop)))
        rv))))

(cffi:defcfun ("tuya_prop_float" %tuya-prop-float) :double
  (dev :pointer)
  (ent :pointer)
  (prop :pointer))

(defun tuya-prop-float (dev ent prop)
  "a property's value as a double (0 when it has none)"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-float dev s-ent s-prop)))
        rv))))

(cffi:defcfun ("tuya_prop_bool" %tuya-prop-bool) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer))

(defun tuya-prop-bool (dev ent prop)
  "a property's value as 0 or 1 (0 when it has none)"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-bool dev s-ent s-prop)))
        rv))))

(cffi:defcfun ("tuya_prop_set_int" %tuya-prop-set-int) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (value :int32))

(defun tuya-prop-set-int (dev ent prop value)
  "set a property to an int, by the rules of the model"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-set-int dev s-ent s-prop value)))
        rv))))

(cffi:defcfun ("tuya_prop_set_float" %tuya-prop-set-float) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (value :double))

(defun tuya-prop-set-float (dev ent prop value)
  "set a property to a double, by the rules of the model"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-set-float dev s-ent s-prop value)))
        rv))))

(cffi:defcfun ("tuya_prop_set_bool" %tuya-prop-set-bool) :int
  (dev :pointer)
  (ent :pointer)
  (prop :pointer)
  (value :int))

(defun tuya-prop-set-bool (dev ent prop value)
  "set a property to 0 or 1, by the rules of the model"
  (with-cstr (s-ent ent)
    (with-cstr (s-prop prop)
      (let ((rv (%tuya-prop-set-bool dev s-ent s-prop value)))
        rv))))

;;; ---- Device classes ----

(cffi:defcfun ("tuya_obj_open" %tuya-obj-open) :int
  (dev :pointer)
  (out :pointer))

(defun tuya-obj-open (dev)
  "an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-obj-open dev o-out)))
      (values rv (cffi:mem-ref o-out :pointer)))))

(cffi:defcfun ("tuya_obj_free" %tuya-obj-free) :void
  (o :pointer))

(defun tuya-obj-free (o)
  "free the handle"
  (let ((rv (%tuya-obj-free o)))
    (declare (ignore rv))
    (values)))

(cffi:defcfun ("tuya_obj_role_dp" %tuya-obj-role-dp) :int
  (o :pointer)
  (role :pointer))

(defun tuya-obj-role-dp (o role)
  "obj role dp (seatuya_class(3))"
  (with-cstr (s-role role)
    (let ((rv (%tuya-obj-role-dp o s-role)))
      rv)))

(cffi:defcfun ("tuya_obj_has_role" %tuya-obj-has-role) :int
  (o :pointer)
  (role :pointer))

(defun tuya-obj-has-role (o role)
  "obj has role (seatuya_class(3))"
  (with-cstr (s-role role)
    (let ((rv (%tuya-obj-has-role o s-role)))
      rv)))

(cffi:defcfun ("tuya_is" %tuya-is) :int
  (o :pointer)
  (stem :pointer))

(defun tuya-is (o stem)
  "is (seatuya_class(3))"
  (with-cstr (s-stem stem)
    (let ((rv (%tuya-is o s-stem)))
      rv)))

(cffi:defcfun ("tuya_obj_get_num" %tuya-obj-get-num) :double
  (o :pointer)
  (role :pointer))

(defun tuya-obj-get-num (o role)
  "obj get num (seatuya_class(3))"
  (with-cstr (s-role role)
    (let ((rv (%tuya-obj-get-num o s-role)))
      rv)))

(cffi:defcfun ("tuya_obj_get_bool" %tuya-obj-get-bool) :int
  (o :pointer)
  (role :pointer))

(defun tuya-obj-get-bool (o role)
  "obj get bool (seatuya_class(3))"
  (with-cstr (s-role role)
    (let ((rv (%tuya-obj-get-bool o s-role)))
      rv)))

(cffi:defcfun ("tuya_switchable_on" %tuya-switchable-on) :int
  (o :pointer))

(defun tuya-switchable-on (o)
  "switchable on (seatuya_class(3))"
  (let ((rv (%tuya-switchable-on o)))
    rv))

(cffi:defcfun ("tuya_switchable_off" %tuya-switchable-off) :int
  (o :pointer))

(defun tuya-switchable-off (o)
  "switchable off (seatuya_class(3))"
  (let ((rv (%tuya-switchable-off o)))
    rv))

(cffi:defcfun ("tuya_switchable_toggle" %tuya-switchable-toggle) :int
  (o :pointer))

(defun tuya-switchable-toggle (o)
  "switchable toggle (seatuya_class(3))"
  (let ((rv (%tuya-switchable-toggle o)))
    rv))

(cffi:defcfun ("tuya_switchable_is_on" %tuya-switchable-is-on) :int
  (o :pointer))

(defun tuya-switchable-is-on (o)
  "switchable is on (seatuya_class(3))"
  (let ((rv (%tuya-switchable-is-on o)))
    rv))

(cffi:defcfun ("tuya_dimmable_set_percent" %tuya-dimmable-set-percent) :int
  (o :pointer)
  (pct :int))

(defun tuya-dimmable-set-percent (o pct)
  "dimmable set percent (seatuya_class(3))"
  (let ((rv (%tuya-dimmable-set-percent o pct)))
    rv))

(cffi:defcfun ("tuya_dimmable_get_percent" %tuya-dimmable-get-percent) :int
  (o :pointer))

(defun tuya-dimmable-get-percent (o)
  "dimmable get percent (seatuya_class(3))"
  (let ((rv (%tuya-dimmable-get-percent o)))
    rv))

(cffi:defcfun ("tuya_mode_set" %tuya-mode-set) :int
  (o :pointer)
  (role :pointer)
  (mode :pointer))

(defun tuya-mode-set (o role mode)
  "mode set (seatuya_class(3))"
  (with-cstr (s-role role)
    (with-cstr (s-mode mode)
      (let ((rv (%tuya-mode-set o s-role s-mode)))
        rv))))

(cffi:defcfun ("tuya_climate_set_temp" %tuya-climate-set-temp) :int
  (o :pointer)
  (celsius :double))

(defun tuya-climate-set-temp (o celsius)
  "climate set temp (seatuya_class(3))"
  (let ((rv (%tuya-climate-set-temp o celsius)))
    rv))

(cffi:defcfun ("tuya_climate_get_temp" %tuya-climate-get-temp) :double
  (o :pointer))

(defun tuya-climate-get-temp (o)
  "climate get temp (seatuya_class(3))"
  (let ((rv (%tuya-climate-get-temp o)))
    rv))

(cffi:defcfun ("tuya_climate_set_mode" %tuya-climate-set-mode) :int
  (o :pointer)
  (mode :pointer))

(defun tuya-climate-set-mode (o mode)
  "climate set mode (seatuya_class(3))"
  (with-cstr (s-mode mode)
    (let ((rv (%tuya-climate-set-mode o s-mode)))
      rv)))

(cffi:defcfun ("tuya_climate_set_preset" %tuya-climate-set-preset) :int
  (o :pointer)
  (preset :pointer))

(defun tuya-climate-set-preset (o preset)
  "climate set preset (seatuya_class(3))"
  (with-cstr (s-preset preset)
    (let ((rv (%tuya-climate-set-preset o s-preset)))
      rv)))

(cffi:defcfun ("tuya_bulb_on" %tuya-bulb-on) :int
  (o :pointer))

(defun tuya-bulb-on (o)
  "bulb on (seatuya_class(3))"
  (let ((rv (%tuya-bulb-on o)))
    rv))

(cffi:defcfun ("tuya_bulb_off" %tuya-bulb-off) :int
  (o :pointer))

(defun tuya-bulb-off (o)
  "bulb off (seatuya_class(3))"
  (let ((rv (%tuya-bulb-off o)))
    rv))

(cffi:defcfun ("tuya_bulb_set_brightness" %tuya-bulb-set-brightness) :int
  (o :pointer)
  (pct :int))

(defun tuya-bulb-set-brightness (o pct)
  "bulb set brightness (seatuya_class(3))"
  (let ((rv (%tuya-bulb-set-brightness o pct)))
    rv))

(cffi:defcfun ("tuya_bulb_set_color_temp" %tuya-bulb-set-color-temp) :int
  (o :pointer)
  (pct :int))

(defun tuya-bulb-set-color-temp (o pct)
  "bulb set color temp (seatuya_class(3))"
  (let ((rv (%tuya-bulb-set-color-temp o pct)))
    rv))

(cffi:defcfun ("tuya_outlet_on" %tuya-outlet-on) :int
  (o :pointer))

(defun tuya-outlet-on (o)
  "outlet on (seatuya_class(3))"
  (let ((rv (%tuya-outlet-on o)))
    rv))

(cffi:defcfun ("tuya_outlet_off" %tuya-outlet-off) :int
  (o :pointer))

(defun tuya-outlet-off (o)
  "outlet off (seatuya_class(3))"
  (let ((rv (%tuya-outlet-off o)))
    rv))

(cffi:defcfun ("tuya_outlet_power_w" %tuya-outlet-power-w) :double
  (o :pointer))

(defun tuya-outlet-power-w (o)
  "outlet power w (seatuya_class(3))"
  (let ((rv (%tuya-outlet-power-w o)))
    rv))

(cffi:defcfun ("tuya_outlet_energy_kwh" %tuya-outlet-energy-kwh) :double
  (o :pointer))

(defun tuya-outlet-energy-kwh (o)
  "outlet energy kwh (seatuya_class(3))"
  (let ((rv (%tuya-outlet-energy-kwh o)))
    rv))

(cffi:defcfun ("tuya_cover_open" %tuya-cover-open) :int
  (o :pointer))

(defun tuya-cover-open (o)
  "cover open (seatuya_class(3))"
  (let ((rv (%tuya-cover-open o)))
    rv))

(cffi:defcfun ("tuya_cover_close" %tuya-cover-close) :int
  (o :pointer))

(defun tuya-cover-close (o)
  "cover close (seatuya_class(3))"
  (let ((rv (%tuya-cover-close o)))
    rv))

(cffi:defcfun ("tuya_cover_stop" %tuya-cover-stop) :int
  (o :pointer))

(defun tuya-cover-stop (o)
  "cover stop (seatuya_class(3))"
  (let ((rv (%tuya-cover-stop o)))
    rv))

(cffi:defcfun ("tuya_cover_set_position" %tuya-cover-set-position) :int
  (o :pointer)
  (pct :int))

(defun tuya-cover-set-position (o pct)
  "cover set position (seatuya_class(3))"
  (let ((rv (%tuya-cover-set-position o pct)))
    rv))

(cffi:defcfun ("tuya_cover_get_position" %tuya-cover-get-position) :int
  (o :pointer))

(defun tuya-cover-get-position (o)
  "cover get position (seatuya_class(3))"
  (let ((rv (%tuya-cover-get-position o)))
    rv))

(cffi:defcfun ("tuya_fan_on" %tuya-fan-on) :int
  (o :pointer))

(defun tuya-fan-on (o)
  "fan on (seatuya_class(3))"
  (let ((rv (%tuya-fan-on o)))
    rv))

(cffi:defcfun ("tuya_fan_off" %tuya-fan-off) :int
  (o :pointer))

(defun tuya-fan-off (o)
  "fan off (seatuya_class(3))"
  (let ((rv (%tuya-fan-off o)))
    rv))

(cffi:defcfun ("tuya_fan_set_speed" %tuya-fan-set-speed) :int
  (o :pointer)
  (pct :int))

(defun tuya-fan-set-speed (o pct)
  "fan set speed (seatuya_class(3))"
  (let ((rv (%tuya-fan-set-speed o pct)))
    rv))

(cffi:defcfun ("tuya_fan_set_preset" %tuya-fan-set-preset) :int
  (o :pointer)
  (preset :pointer))

(defun tuya-fan-set-preset (o preset)
  "fan set preset (seatuya_class(3))"
  (with-cstr (s-preset preset)
    (let ((rv (%tuya-fan-set-preset o s-preset)))
      rv)))

(cffi:defcfun ("tuya_humidifier_on" %tuya-humidifier-on) :int
  (o :pointer))

(defun tuya-humidifier-on (o)
  "humidifier on (seatuya_class(3))"
  (let ((rv (%tuya-humidifier-on o)))
    rv))

(cffi:defcfun ("tuya_humidifier_off" %tuya-humidifier-off) :int
  (o :pointer))

(defun tuya-humidifier-off (o)
  "humidifier off (seatuya_class(3))"
  (let ((rv (%tuya-humidifier-off o)))
    rv))

(cffi:defcfun ("tuya_humidifier_set_target" %tuya-humidifier-set-target) :int
  (o :pointer)
  (rh :int))

(defun tuya-humidifier-set-target (o rh)
  "humidifier set target (seatuya_class(3))"
  (let ((rv (%tuya-humidifier-set-target o rh)))
    rv))

(cffi:defcfun ("tuya_humidifier_set_mode" %tuya-humidifier-set-mode) :int
  (o :pointer)
  (mode :pointer))

(defun tuya-humidifier-set-mode (o mode)
  "humidifier set mode (seatuya_class(3))"
  (with-cstr (s-mode mode)
    (let ((rv (%tuya-humidifier-set-mode o s-mode)))
      rv)))

(cffi:defcfun ("tuya_vacuum_start" %tuya-vacuum-start) :int
  (o :pointer))

(defun tuya-vacuum-start (o)
  "vacuum start (seatuya_class(3))"
  (let ((rv (%tuya-vacuum-start o)))
    rv))

(cffi:defcfun ("tuya_vacuum_stop" %tuya-vacuum-stop) :int
  (o :pointer))

(defun tuya-vacuum-stop (o)
  "vacuum stop (seatuya_class(3))"
  (let ((rv (%tuya-vacuum-stop o)))
    rv))

(cffi:defcfun ("tuya_vacuum_return_to_base" %tuya-vacuum-return-to-base) :int
  (o :pointer))

(defun tuya-vacuum-return-to-base (o)
  "vacuum return to base (seatuya_class(3))"
  (let ((rv (%tuya-vacuum-return-to-base o)))
    rv))

(cffi:defcfun ("tuya_lock_unlock" %tuya-lock-unlock) :int
  (o :pointer))

(defun tuya-lock-unlock (o)
  "lock unlock (seatuya_class(3))"
  (let ((rv (%tuya-lock-unlock o)))
    rv))

(cffi:defcfun ("tuya_lock_is_locked" %tuya-lock-is-locked) :int
  (o :pointer))

(defun tuya-lock-is-locked (o)
  "lock is locked (seatuya_class(3))"
  (let ((rv (%tuya-lock-is-locked o)))
    rv))

(cffi:defcfun ("tuya_water_heater_on" %tuya-water-heater-on) :int
  (o :pointer))

(defun tuya-water-heater-on (o)
  "water heater on (seatuya_class(3))"
  (let ((rv (%tuya-water-heater-on o)))
    rv))

(cffi:defcfun ("tuya_water_heater_off" %tuya-water-heater-off) :int
  (o :pointer))

(defun tuya-water-heater-off (o)
  "water heater off (seatuya_class(3))"
  (let ((rv (%tuya-water-heater-off o)))
    rv))

(cffi:defcfun ("tuya_water_heater_set_temp" %tuya-water-heater-set-temp) :int
  (o :pointer)
  (celsius :double))

(defun tuya-water-heater-set-temp (o celsius)
  "water heater set temp (seatuya_class(3))"
  (let ((rv (%tuya-water-heater-set-temp o celsius)))
    rv))

(cffi:defcfun ("tuya_water_heater_get_temp" %tuya-water-heater-get-temp) :double
  (o :pointer))

(defun tuya-water-heater-get-temp (o)
  "water heater get temp (seatuya_class(3))"
  (let ((rv (%tuya-water-heater-get-temp o)))
    rv))

(cffi:defcfun ("tuya_valve_open" %tuya-valve-open) :int
  (o :pointer))

(defun tuya-valve-open (o)
  "valve open (seatuya_class(3))"
  (let ((rv (%tuya-valve-open o)))
    rv))

(cffi:defcfun ("tuya_valve_close" %tuya-valve-close) :int
  (o :pointer))

(defun tuya-valve-close (o)
  "valve close (seatuya_class(3))"
  (let ((rv (%tuya-valve-close o)))
    rv))

(cffi:defcfun ("tuya_siren_on" %tuya-siren-on) :int
  (o :pointer))

(defun tuya-siren-on (o)
  "siren on (seatuya_class(3))"
  (let ((rv (%tuya-siren-on o)))
    rv))

(cffi:defcfun ("tuya_siren_off" %tuya-siren-off) :int
  (o :pointer))

(defun tuya-siren-off (o)
  "siren off (seatuya_class(3))"
  (let ((rv (%tuya-siren-off o)))
    rv))

(cffi:defcfun ("tuya_siren_set_volume" %tuya-siren-set-volume) :int
  (o :pointer)
  (pct :int))

(defun tuya-siren-set-volume (o pct)
  "siren set volume (seatuya_class(3))"
  (let ((rv (%tuya-siren-set-volume o pct)))
    rv))

(cffi:defcfun ("tuya_siren_set_tone" %tuya-siren-set-tone) :int
  (o :pointer)
  (tone :pointer))

(defun tuya-siren-set-tone (o tone)
  "siren set tone (seatuya_class(3))"
  (with-cstr (s-tone tone)
    (let ((rv (%tuya-siren-set-tone o s-tone)))
      rv)))

;;; ---- The Tuya cloud ----

(cffi:defcfun ("tuya_cloud_new" %tuya-cloud-new) :int
  (region :pointer)
  (key :pointer)
  (secret :pointer)
  (out :pointer))

(defun tuya-cloud-new (region key secret)
  "a client of the Tuya cloud's OpenAPI, a handle into *out"
  (with-cstr (s-region region)
    (with-cstr (s-key key)
      (with-cstr (s-secret secret)
        (cffi:with-foreign-object (o-out :pointer)
          (let ((rv (%tuya-cloud-new s-region s-key s-secret o-out)))
            (values rv (cffi:mem-ref o-out :pointer))))))))

(cffi:defcfun ("tuya_cloud_free" %tuya-cloud-free) :void
  (c :pointer))

(defun tuya-cloud-free (c)
  "free the handle"
  (let ((rv (%tuya-cloud-free c)))
    (declare (ignore rv))
    (values)))

(cffi:defcfun ("tuya_cloud_use_https" %tuya-cloud-use-https) :int
  (c :pointer))

(defun tuya-cloud-use-https (c)
  "use the HTTPS transport of libseatuya_cloud"
  (let ((rv (%tuya-cloud-use-https c)))
    rv))

(cffi:defcfun ("tuya_cloud_call" %tuya-cloud-call) :int
  (c :pointer)
  (method :pointer)
  (path :pointer)
  (body :pointer)
  (out :pointer))

(defun tuya-cloud-call (c method path body)
  "a signed call of the OpenAPI, the result as JSON into *out"
  (with-cstr (s-method method)
    (with-cstr (s-path path)
      (with-cstr (s-body body)
        (cffi:with-foreign-object (o-out :pointer)
          (let ((rv (%tuya-cloud-call c s-method s-path s-body o-out)))
            (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))))

(cffi:defcfun ("tuya_cloud_device_info" %tuya-cloud-device-info) :int
  (c :pointer)
  (device-id :pointer)
  (key :pointer)
  (out :pointer))

(defun tuya-cloud-device-info (c device-id key)
  "a fact of a device (local_key, name, ...) into *out"
  (with-cstr (s-device-id device-id)
    (with-cstr (s-key key)
      (cffi:with-foreign-object (o-out :pointer)
        (let ((rv (%tuya-cloud-device-info c s-device-id s-key o-out)))
          (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))))

(cffi:defcfun ("tuya_cloud_devices" %tuya-cloud-devices) :int
  (c :pointer)
  (device-id :pointer))

(defun tuya-cloud-devices (c device-id)
  "the devices of the account of a device: how many, or a negative code"
  (with-cstr (s-device-id device-id)
    (let ((rv (%tuya-cloud-devices c s-device-id)))
      rv)))

(cffi:defcfun ("tuya_cloud_device_at" %tuya-cloud-device-at) :int
  (c :pointer)
  (i :int)
  (key :pointer)
  (out :pointer))

(defun tuya-cloud-device-at (c i key)
  "a fact of the I-th device listed by tuya_cloud_devices into *out"
  (with-cstr (s-key key)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-cloud-device-at c i s-key o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_cloud_thing_model" %tuya-cloud-thing-model) :int
  (c :pointer)
  (device-id :pointer)
  (out :pointer))

(defun tuya-cloud-thing-model (c device-id)
  "a device's thing model, as JSON text into *out"
  (with-cstr (s-device-id device-id)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-cloud-thing-model c s-device-id o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_thing2dev" %tuya-thing2dev) :int
  (c :pointer)
  (model-json :pointer)
  (product-id :pointer)
  (product-name :pointer)
  (out :pointer))

(defun tuya-thing2dev (c model-json product-id product-name)
  "a thing model to the text of a .device file into *out"
  (with-cstr (s-model-json model-json)
    (with-cstr (s-product-id product-id)
      (with-cstr (s-product-name product-name)
        (cffi:with-foreign-object (o-out :pointer)
          (let ((rv (%tuya-thing2dev c s-model-json s-product-id s-product-name o-out)))
            (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))))

(cffi:defcfun ("tuya_cloud_error" %tuya-cloud-error) :int
  (c :pointer)
  (out :pointer))

(defun tuya-cloud-error (c)
  "why the last call failed: the code, and the words into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-cloud-error c o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_report_make" %tuya-report-make) :int
  (c :pointer)
  (device-id :pointer)
  (out :pointer))

(defun tuya-report-make (c device-id)
  "make the report of a device product, the text of its .device into *out"
  (with-cstr (s-device-id device-id)
    (cffi:with-foreign-object (o-out :pointer)
      (let ((rv (%tuya-report-make c s-device-id o-out)))
        (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) ""))))))

(cffi:defcfun ("tuya_report_install" %tuya-report-install) :int
  (c :pointer)
  (out :pointer))

(defun tuya-report-install (c)
  "write the report made where tuya_model_load finds it, the path into *out"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-report-install c o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))

(cffi:defcfun ("tuya_report_state" %tuya-report-state) :int
  (c :pointer)
  (product-id :pointer))

(defun tuya-report-state (c product-id)
  "the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code"
  (with-cstr (s-product-id product-id)
    (let ((rv (%tuya-report-state c s-product-id)))
      rv)))

(cffi:defcfun ("tuya_report_answer" %tuya-report-answer) :int
  (c :pointer)
  (yes :int))

(defun tuya-report-answer (c yes)
  "record the user's answer (1 yes, 0 no) for the report last made"
  (let ((rv (%tuya-report-answer c yes)))
    rv))

(cffi:defcfun ("tuya_report_send" %tuya-report-send) :int
  (c :pointer)
  (product-id :pointer))

(defun tuya-report-send (c product-id)
  "send the kept report of a product after a yes"
  (with-cstr (s-product-id product-id)
    (let ((rv (%tuya-report-send c s-product-id)))
      rv)))

(cffi:defcfun ("tuya_report_set_url" %tuya-report-set-url) :int
  (c :pointer)
  (url :pointer))

(defun tuya-report-set-url (c url)
  "the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)"
  (with-cstr (s-url url)
    (let ((rv (%tuya-report-set-url c s-url)))
      rv)))

(cffi:defcfun ("tuya_report_url" %tuya-report-url) :int
  (c :pointer)
  (out :pointer))

(defun tuya-report-url (c)
  "the address reports go to, into *out (empty when there is none)"
  (cffi:with-foreign-object (o-out :pointer)
    (let ((rv (%tuya-report-url c o-out)))
      (values rv (or (ptr-string (cffi:mem-ref o-out :pointer)) "")))))
