;;;; test_cl.lisp -- the Common Lisp binding (bindings/common-lisp) against
;;;; tests/fakedev: the scenario every binding's test follows.  Run by
;;;; tests/bindings.sh with the binding compiled (warnings are failures)
;;;; and SEATUYA_LIB, FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David
;;;; Walther.  ISC licence: see COPYING.

(defpackage #:seatuya-test
  (:use #:cl #:seatuya #:seatuya-ffi))

(in-package #:seatuya-test)

(defparameter *key* "0123456789abcdef")
(defparameter *dev* "bfa1b2c3d4e5f60718293a")
(defparameter *tmp* (let ((s (uiop:getenv "TMPDIR_BIND"))) (if (plusp (length s)) s ".")))
(defvar *failed* 0)

(defun check (name got want)
  (if (equal got want)
      (format t "PASS: ~a~%" name)
      (progn
        (format t "FAIL: ~a: got [~s], want [~s]~%" name got want)
        (incf *failed*))))

(defun text (v)
  (cond ((eq v t) "true")
        ((null v) "false")
        ((floatp v) (let ((s (format nil "~f" v)))
                      (string-right-trim "." (string-right-trim "0" s))))
        ((numberp v) (format nil "~d" v))
        ((stringp v) v)
        (t (format nil "~s" v))))

(defun show (alist)
  "an alist as \"1=false 2=-5 3=hello 4=2.5\""
  (format nil "~{~a~^ ~}" (mapcar (lambda (p) (format nil "~d=~a" (car p) (text (cdr p)))) alist)))

(defun fake (v log)
  "a fakedev, started and ready"
  (let ((p (uiop:launch-program
            (list (uiop:getenv "FAKEDEV") "-v" v "-k" *key* "-i" *dev* "-l" log "-t" "60"
                  "-s" "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}")
            :output :stream)))
    (read-line (uiop:process-info-output p))       ; "ready"
    p))

(defun stop (p)
  (uiop:terminate-process p)
  (uiop:wait-process p))

(defun controls (log)
  (format nil "~{~a~^|~}"
          (loop for l in (uiop:read-file-lines log)
                for i = (search " CONTROL " l)
                when i collect (string-trim " " (subseq l (1+ i))))))

(defun open-code (v)
  "opening *DEV* in V: its error code, or 0"
  (handler-case (progn (close-device (open-device *dev* "127.0.0.1" *key* :version v :timeout-ms 500)) 0)
    (seatuya-error (e) (seatuya-error-code e))))

(defun main ()
  (check "version" (seatuya-version) "0.2.0")
  (check "enum" (format nil "~d~d" +tuya-err-timeout+ +tuya-proto-v35+) "-63")
  (check "errstr" (tuya-errstr +tuya-err-timeout+) "timed out")
  (check "a bad version" (open-code "9.9") +tuya-err-inval+)

  (dolist (v '("3.3" "3.5"))
    (let ((log (format nil "~a/fake-cl-~a.log" *tmp* v))
          (seen '()))
      (check (format nil "~a refused" v) (open-code v) +tuya-err-connect+)
      (let ((f (fake v log))
            (d (open-device *dev* "127.0.0.1" *key* :version v)))
        (with-device (d d)
          (check (format nil "~a established" v) (device-established-p d) t)
          (check (format nil "~a device_id" v) (device-id d) *dev*)
          (check (format nil "~a protocol" v) (device-protocol d) v)
          (check (format nil "~a refresh" v) (show (refresh d)) "1=false 2=-5 3=hello 4=2.5")
          (check (format nil "~a get 3" v) (dp-value d 3) "hello")
          (check (format nil "~a absent" v) (multiple-value-list (dp-value d 99)) '(nil nil))
          (set-dp d 1 t)
          (write-dps d '((3 . "world") (2 . 450)))
          (check (format nil "~a after the writes" v) (show (refresh d)) "1=true 2=450 3=world 4=2.5")
          (trace-frames d (lambda (sent frame)
                            (push (format nil "~a~a" (if sent "out" "in")
                                          (if (> (length frame) 20) " frame" ""))
                                  seen)))
          (ping d)
          (trace-frames d nil)
          (check (format nil "~a trace: the heartbeat out, its answer in" v)
                 (format nil "~{~a~^,~}" (reverse seen)) "out frame,in frame")
          (send-raw d (frame-build d +tuya-cmd-dp-query+))
          (frame-decode d (recv-frame d 30))
          (check (format nil "~a frames by hand" v) (dp-value d 3) "world")
          (check (format nil "~a status_json" v) (and (search "\"world\"" (status-json d)) t) t)
          ;; the last two writes the device is to receive
          (set-dp d 1 nil)
          (set-dp d 2 7))
        (close-device d)
        (check (format nil "~a closed" v)
               (handler-case (progn (ping d) :open) (seatuya-error (e) (seatuya-error-code e)))
               +tuya-err-state+)
        (stop f)
        (check (format nil "~a the device received" v) (controls log)
               "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"))))

  ;; the handshake a step at a time, through the raw layer
  (let ((f (fake "3.5" (format nil "~a/fake-cl-hs.log" *tmp*))))
    (multiple-value-bind (rc h) (tuya-new "3.5")
      (check "hs new" rc 0)
      (check "hs credentials" (tuya-set-credentials h *dev* *key*) 0)
      (check "hs connect_tcp" (tuya-connect-tcp h "127.0.0.1" 0) 0)
      (check "hs session_begin" (tuya-session-begin h) 0)
      (multiple-value-bind (n fr) (tuya-recv-frame h 4096 0)
        (check "hs answer" (> n 0) t)
        (check "hs session_end" (tuya-session-end h fr) 0))
      (check "hs established" (tuya-session h) +tuya-session-established+)
      (tuya-free h))
    (stop f))

  ;; seatuya.conf
  (let ((conf (format nil "~a/seatuya-cl.conf" *tmp*)))
    (with-open-file (s conf :direction :output :if-exists :supersede)
      (format s "[kitchen]~%device_id = ~s~%local_key = ~s~%ip = \"127.0.0.1\"~%version = \"3.3\"~%"
              *dev* *key*))
    (let ((f (fake "3.3" (format nil "~a/fake-cl-conf.log" *tmp*))))
      (with-device (d (device-from-config "kitchen" :path conf))
        (check "conf: from_config" (cdr (assoc 3 (refresh d))) "hello"))
      (stop f))
    (let ((c (load-config :path conf)))
      (check "conf: get" (config-get c "kitchen" "version") "3.3")
      (check "conf: absent key" (config-get c "kitchen" "nothing") nil)
      (close-config c)
      (close-config c)
      (check "conf: closed" (config-get c "kitchen" "version") nil))
    (check "conf: absent file"
           (handler-case (progn (load-config :path (format nil "~a/absent.conf" *tmp*)) :loaded)
             (seatuya-error () :raised))
           :raised))

  (format t "~d failed~%" *failed*)
  (uiop:quit (if (zerop *failed*) 0 1)))

(main)
