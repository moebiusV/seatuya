;;; example.scm -- the Guile binding, read-only: the device [sousvide] of
;;; seatuya.conf, its data points, and nothing written.
;;;
;;;   guile -L /path/to/bindings/guile example.scm
;;;
;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(use-modules (seatuya))

(format #t "seatuya ~a~%" (seatuya-version))
(catch 'seatuya
  (lambda ()
    (call-with-device (device-from-config "sousvide")
      (lambda (d)
        (format #t "device ~a at ~a, protocol ~a~%" (device-id d) (device-host d)
                (device-protocol d))
        (for-each (lambda (p) (format #t "dp ~a = ~s~%" (car p) (cdr p)))
                  (device-refresh d)))))
  (lambda (key code message)
    (format (current-error-port) "example: ~a~%" message)
    (exit 1)))
