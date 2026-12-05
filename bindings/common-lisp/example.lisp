;;;; example.lisp -- the Common Lisp binding, read-only: the device
;;;; [sousvide] of seatuya.conf, its data points, and nothing written.
;;;;
;;;;   sbcl --non-interactive --eval '(require :asdf)' \
;;;;        --eval '(push #p"/path/to/bindings/common-lisp/" asdf:*central-registry*)' \
;;;;        --eval '(asdf:load-system "seatuya")' --load example.lisp
;;;;
;;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(format t "seatuya ~a~%" (seatuya:seatuya-version))
(handler-case
    (seatuya:with-device (d (seatuya:device-from-config "sousvide"))
      (format t "device ~a at ~a, protocol ~a~%"
              (seatuya:device-id d) (seatuya:device-host d) (seatuya:device-protocol d))
      (loop for (dp . v) in (seatuya:refresh d)
            do (format t "dp ~d = ~s~%" dp v)))
  (seatuya:seatuya-error (e)
    (format *error-output* "example: ~a~%" e)
    (uiop:quit 1)))
