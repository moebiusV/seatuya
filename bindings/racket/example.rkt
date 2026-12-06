#lang racket/base
;; example.rkt -- the Racket binding, read-only: the device [sousvide] of
;; seatuya.conf, its data points, and nothing written.
;;
;;   racket -S /path/to/bindings/racket example.rkt
;;
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
(require seatuya racket/list)

(printf "seatuya ~a\n" (seatuya-version))
(with-handlers ([(lambda (e) (or (exn:fail:seatuya? e) (exn:fail:seatuya:config? e)))
                 (lambda (e)
                   (eprintf "example: ~a\n" (exn-message e))
                   (exit 1))])
  (call-with-device (device-from-config "sousvide")
    (lambda (d)
      (printf "device ~a at ~a, protocol ~a\n" (device-id d) (device-host d) (device-protocol d))
      (define dps (device-refresh! d))
      (for ([k (in-list (sort (hash-keys dps) <))])
        (printf "dp ~a = ~a\n" k (value->string (hash-ref dps k)))))))
