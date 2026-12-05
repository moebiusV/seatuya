;;;; seatuya.asd -- the Common Lisp binding of libseatuya: SEATUYA-FFI (made
;;;; by tools/genapi from api/seatuya.api) and SEATUYA, over CFFI.
;;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

(defsystem "seatuya"
  :description "Local control of Tuya devices: libseatuya over CFFI"
  :version "0.2.0"
  :author "David Walther"
  :license "ISC"
  :depends-on ("cffi" "babel")
  :serial t
  :components ((:file "seatuya-ffi")
               (:file "seatuya")))
