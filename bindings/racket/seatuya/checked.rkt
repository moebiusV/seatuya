;; checked.rkt -- the checked layer of seatuya's Racket binding: the module
;; seatuya/checked.
;; Made by tools/genapi from api/seatuya.api (make api): do not edit.
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
;;
;; Every call of the description as a Racket function under contract: a
;; handle must be a live pointer of its own type (a wrong one, or #f, is
;; refused before C sees it), strings are strings (a NUL in one is
;; TUYA_ERR_INVAL), a buffer or a block of bytes carries its own length,
;; outputs are returned as values, a status below zero raises
;; exn:fail:seatuya, a string the library hands out is copied, and the
;; closures a callback is given are kept for as long as the handle lives.
;; A handle is not thread-safe: one thread at a time.  main.rkt is the
;; idiomatic layer over this one; seatuya/ffi is the raw layer.

#lang racket/base

(require (only-in ffi/unsafe cast cpointer-has-tag? list->cblock memcpy register-finalizer
                  _pointer _intptr _uint16)
         racket/contract
         "ffi.rkt")

;; a failed call: the TUYA_ERR_* status, its reason as a symbol, and the
;; handle the call left (#f when none): a configuration that could not be
;; read holds why
(struct exn:fail:seatuya exn:fail (code reason handle))

(define reasons
  (hasheqv
   TUYA_ERR_INVAL 'inval
   TUYA_ERR_NOMEM 'nomem
   TUYA_ERR_STATE 'state
   TUYA_ERR_RESOLVE 'resolve
   TUYA_ERR_CONNECT 'connect
   TUYA_ERR_TIMEOUT 'timeout
   TUYA_ERR_IO 'io
   TUYA_ERR_PROTOCOL 'protocol
   TUYA_ERR_CRYPTO 'crypto
   TUYA_ERR_SESSION 'session
   TUYA_ERR_DEVICE 'device
   TUYA_ERR_NOSPACE 'nospace
   TUYA_ERR_AGAIN 'again
   TUYA_ERR_ABSENT 'absent))

(define (fail code what [handle #f])
  (define text (or (tuya_errstr code) ""))
  (raise (exn:fail:seatuya (if (and what (not (string=? what ""))) (string-append what ": " text) text)
                           (current-continuation-marks)
                           code
                           (hash-ref reasons code 'unknown)
                           handle)))

;; RC when it is not negative; else raises
(define (check rc what)
  (if (< rc 0) (fail rc what) rc))

;; a handle made: the handle, or why not.  A handle a failed call left is
;; freed when the exception is collected
(define (made rc h what free-fn)
  (cond [(and (>= rc 0) h) h]
        [else (when h (register-finalizer h free-fn))
              (fail (if (< rc 0) rc TUYA_ERR_NOMEM) what h)]))

;; a string for C: a NUL inside it is TUYA_ERR_INVAL
(define (cs s)
  (when (for/or ([c (in-string s)]) (char=? c #\nul))
    (fail TUYA_ERR_INVAL "nul byte in string"))
  s)

;; a length for C: it must fit an int
(define (clen n)
  (when (> n 2147483647) (fail TUYA_ERR_INVAL "too long"))
  n)

(define (handle-device-t/c p) (and p (cpointer-has-tag? p 'tuya_device_t)))
(define (handle-conf-t/c p) (and p (cpointer-has-tag? p 'tuya_conf_t)))
(define keep-set-trace (make-hash))

;; ---- Version ----

;; the library's version, "0.2.0"
(define (version)
  (or (tuya_version) ""))

;; the ABI generation, raised only when a symbol changes meaning or goes
(define (abi-version)
  (tuya_abi_version))

;; ---- Status codes ----

;; the words for a status code
(define (errstr err)
  (or (tuya_errstr err) ""))

;; ---- Rules ----

;; ---- Tuya command types ----

;; ---- Protocol versions ----

;; ---- Session state ----

;; ---- Socket state ----

;; ---- Opaque device handle ----

;; ---- Constants ----

;; ---- Protocol names ----

;; a protocol version from its name, "3.1" to "3.5"
(define (protocol-parse s)
  (define s-s (cs s))
  (define-values (rc o-out) (tuya_protocol_parse s-s))
  (check rc "protocol-parse")
  (values o-out))

;; the name of a protocol version, "3.3", into *out
(define (protocol-name p)
  (define-values (rc o-out) (tuya_protocol_name p))
  (check rc "protocol-name")
  (values (or o-out "")))

;; ---- Handles ----

;; a new handle, not connected, into *out
(define (new version)
  (define s-version (cs version))
  (define-values (rc out) (tuya_new s-version))
  (made rc out "new" tuya_free))

;; a new handle into *out, its credentials set, connected and negotiated
(define (open device-id host local-key version)
  (define s-device-id (cs device-id))
  (define s-host (cs host))
  (define s-local-key (cs local-key))
  (define s-version (cs version))
  (define-values (rc out) (tuya_open s-device-id s-host s-local-key s-version))
  (made rc out "open" tuya_free))

;; disconnect and free a handle
(define (free dev)
  (define key (cast dev _pointer _intptr))
  (hash-remove! keep-set-trace key)
  (tuya_free dev)
  (void))

;; change the protocol of a handle that is not connected
(define (set-protocol dev version)
  (define s-version (cs version))
  (check (tuya_set_protocol dev s-version) "set-protocol")
  (void))

;; set a handle's protocol and device22 from what is known of the product
(define (overlay-apply dev product-id config-stem)
  (define s-product-id (and product-id (cs product-id)))
  (define s-config-stem (and config-stem (cs config-stem)))
  (check (tuya_overlay_apply dev s-product-id s-config-stem) "overlay-apply")
  (void))

;; set the device id and local key
(define (set-credentials dev device-id local-key)
  (define s-device-id (cs device-id))
  (define s-local-key (cs local-key))
  (check (tuya_set_credentials dev s-device-id s-local-key) "set-credentials")
  (void))

;; the device id, into *out
(define (device-id dev)
  (define-values (rc o-out) (tuya_device_id dev))
  (check rc "device-id")
  (values (or o-out "")))

;; the local key, into *out
(define (local-key dev)
  (define-values (rc o-out) (tuya_local_key dev))
  (check rc "local-key")
  (values (or o-out "")))

;; the host it connects to, into *out
(define (host dev)
  (define-values (rc o-out) (tuya_host dev))
  (check rc "host")
  (values (or o-out "")))

;; the protocol version
(define (protocol dev)
  (tuya_protocol dev))

;; the state of the session
(define (session dev)
  (tuya_session dev))

;; the state of the socket
(define (socket dev)
  (tuya_socket dev))

;; the status code of the handle's last failing call, TUYA_OK when it succeeded
(define (errno dev)
  (tuya_errno dev))

;; ---- Connection ----

;; connect to a host and port and negotiate the session
(define (connect dev host port)
  (define s-host (cs host))
  (check (tuya_connect dev s-host port) "connect")
  (void))

;; carry on a non-blocking connect
(define (connect-resume dev)
  (check (tuya_connect_resume dev) "connect-resume")
  (void))

;; close the connection
(define (disconnect dev)
  (tuya_disconnect dev)
  (void))

;; reconnect to the same host, with a status code
(define (reconnect dev)
  (check (tuya_reconnect dev) "reconnect")
  (void))

;; the socket, for an event loop; -1 when not connected
(define (fd dev)
  (tuya_fd dev))

;; ---- Timing and retry ----

;; the deadline of a round trip, in milliseconds
(define (set-timeout dev ms)
  (check (tuya_set_timeout dev ms) "set-timeout")
  (void))

;; how often, and how far apart, a failed exchange is retried
(define (set-retry dev limit delay-ms)
  (check (tuya_set_retry dev limit delay-ms) "set-retry")
  (void))

;; the deadline of a round trip, in milliseconds
(define (timeout dev)
  (tuya_timeout dev))

;; how often a failed exchange is retried
(define (retry-limit dev)
  (tuya_retry_limit dev))

;; the milliseconds between retries
(define (retry-delay dev)
  (tuya_retry_delay dev))

;; non-blocking mode on (1) or off (0)
(define (set-nonblocking dev enable)
  (check (tuya_set_nonblocking dev enable) "set-nonblocking")
  (void))

;; ---- device22 ----

;; the data points a device22 status query asks for
(define (set-poll-dps dev dps)
  (define a-dps (list->cblock dps _uint16))
  (check (tuya_set_poll_dps dev a-dps (clen (length dps))) "set-poll-dps")
  (void))

;; poll the data points named (device22 mode), or stop with NULL
(define (set-device22 dev null-dps-json)
  (define s-null-dps-json (and null-dps-json (cs null-dps-json)))
  (tuya_set_device22 dev s-null-dps-json)
  (void))

;; whether device22 mode is on
(define (is-device22 dev)
  (tuya_is_device22 dev))

;; ---- Data points ----

;; ask the device for its data points and keep them on the handle
(define (refresh dev)
  (check (tuya_refresh dev) "refresh")
  (void))

;; a heartbeat: whether the device answers
(define (ping dev)
  (check (tuya_ping dev) "ping")
  (void))

;; how many data points the handle holds
(define (dp-count dev)
  (tuya_dp_count dev))

;; the position of data point dp, or -1
(define (dp-index dev dp)
  (tuya_dp_index dev dp))

;; the id of the data point at position i
(define (dp-id-at dev i)
  (tuya_dp_id_at dev i))

;; the kind of the value at position i, enum tuya_value_type
(define (dp-type-at dev i)
  (tuya_dp_type_at dev i))

;; the value at position i, a bool or int
(define (dp-int-at dev i)
  (tuya_dp_int_at dev i))

;; the value at position i as text, into *out
(define (dp-str-at dev i)
  (define-values (rc o-out) (tuya_dp_str_at dev i))
  (check rc "dp-str-at")
  (values (or o-out "")))

;; the data points as the device sent them, JSON, into *out
(define (status-json dev)
  (define-values (rc o-out) (tuya_status_json dev))
  (check rc "status-json")
  (values (or o-out "")))

;; ---- Writing data points ----

;; open a batch of writes
(define (write-begin dev)
  (check (tuya_write_begin dev) "write-begin")
  (void))

;; add a bool (0 or 1) to the batch
(define (write-bool dev dp value)
  (check (tuya_write_bool dev dp value) "write-bool")
  (void))

;; add an integer to the batch
(define (write-int dev dp value)
  (check (tuya_write_int dev dp value) "write-int")
  (void))

;; add a string to the batch
(define (write-str dev dp value)
  (define s-value (cs value))
  (check (tuya_write_str dev dp s-value) "write-str")
  (void))

;; add a number, given as text, to the batch
(define (write-number dev dp text)
  (define s-text (cs text))
  (check (tuya_write_number dev dp s-text) "write-number")
  (void))

;; send the batch in one frame and keep the answer
(define (write-commit dev)
  (check (tuya_write_commit dev) "write-commit")
  (void))

;; drop the batch
(define (write-abort dev)
  (tuya_write_abort dev)
  (void))

;; write one bool (0 or 1)
(define (set-bool dev dp value)
  (check (tuya_set_bool dev dp value) "set-bool")
  (void))

;; write one integer
(define (set-int dev dp value)
  (check (tuya_set_int dev dp value) "set-int")
  (void))

;; write one string
(define (set-str dev dp value)
  (define s-value (cs value))
  (check (tuya_set_str dev dp s-value) "set-str")
  (void))

;; write one number, given as text
(define (set-number dev dp text)
  (define s-text (cs text))
  (check (tuya_set_number dev dp s-text) "set-number")
  (void))

;; ---- Raw frames ----

;; an encrypted frame for a command, into the caller's buffer
(define (frame-build dev cmd payload out)
  (define s-payload (and payload (cs payload)))
  (check (tuya_frame_build dev cmd s-payload out (clen (bytes-length out))) "frame-build"))

;; decrypt a received frame and keep its data points
(define (frame-decode dev in)
  (check (tuya_frame_decode dev in (clen (bytes-length in))) "frame-decode")
  (void))

;; send bytes as they are
(define (send dev buf)
  (check (tuya_send dev buf (clen (bytes-length buf))) "send"))

;; receive what bytes there are
(define (recv dev buf)
  (check (tuya_recv dev buf (clen (bytes-length buf))) "recv"))

;; receive one whole frame
(define (recv-frame dev buf minsize)
  (check (tuya_recv_frame dev buf (clen (bytes-length buf)) minsize) "recv-frame"))

;; 1 when a receive would not wait
(define (readable dev)
  (tuya_readable dev))

;; 1 when a send would not wait
(define (writable dev)
  (tuya_writable dev))

;; a function told of every frame, for debugging
(define (set-trace dev proc)
  (define key (cast dev _pointer _intptr))
  (cond
    [proc
      (define cb
        (lambda (c-ctx c-tx c-buf c-len)
          (with-handlers ([exn:fail? void])
            (proc c-tx (if (and c-buf (> c-len 0)) (let ([b (make-bytes c-len)]) (memcpy b c-buf c-len) b) #"")))
          (void)))
      (hash-set! keep-set-trace key cb)
      (tuya_set_trace dev cb #f)]
    [else
      (tuya_set_trace dev #f #f)
      (hash-remove! keep-set-trace key)])
  (void))

;; ---- The handshake, step by step ----

;; connect to a host and port without the handshake
(define (connect-tcp dev host port)
  (define s-host (cs host))
  (check (tuya_connect_tcp dev s-host port) "connect-tcp")
  (void))

;; send the handshake's opening frame
(define (session-begin dev)
  (check (tuya_session_begin dev) "session-begin")
  (void))

;; check the device's answer and send the closing frame
(define (session-end dev in)
  (check (tuya_session_end dev in (clen (bytes-length in))) "session-end")
  (void))

;; ---- Configuration files ----

;; read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
(define (conf-load path)
  (define s-path (and path (cs path)))
  (define-values (rc out) (tuya_conf_load s-path))
  (made rc out "conf-load" tuya_conf_free))

;; read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
(define (conf-load-tinytuya path)
  (define s-path (and path (cs path)))
  (define-values (rc out) (tuya_conf_load_tinytuya s-path))
  (made rc out "conf-load-tinytuya" tuya_conf_free))

;; why the file was not read: the code, and the words into *out
(define (conf-error conf)
  (define-values (v o-out) (tuya_conf_error conf))
  (values v (or o-out "")))

;; the value of KEY in [TABLE], into *out
(define (conf-get conf table key)
  (define s-table (and table (cs table)))
  (define s-key (cs key))
  (define-values (rc o-out) (tuya_conf_get conf s-table s-key))
  (check rc "conf-get")
  (values (or o-out "")))

;; free the handle
(define (conf-free conf)
  (define key (cast conf _pointer _intptr))
  (tuya_conf_free conf)
  (void))

;; ---- Models and entities ----

;; how many models there are
(define (model-count)
  (tuya_model_count))

;; the stem of the Ith model (0 up, in the order of the stems), into *out
(define (model-at i)
  (define-values (rc o-out) (tuya_model_at i))
  (check rc "model-at")
  (values (or o-out "")))

;; the stem of the Ith model that lists the product id (run-time models first), into *out
(define (model-for-product product-id i)
  (define s-product-id (cs product-id))
  (define-values (rc o-out) (tuya_model_for_product s-product-id i))
  (check rc "model-for-product")
  (values (or o-out "")))

;; a fact about the model of STEM, into *out
(define (model-info stem key)
  (define s-stem (cs stem))
  (define s-key (cs key))
  (define-values (rc o-out) (tuya_model_info s-stem s-key))
  (check rc "model-info")
  (values (or o-out "")))

;; load the models of a .device file, or of every one in a directory, over those held: how many
(define (model-load path)
  (define s-path (cs path))
  (check (tuya_model_load s-path) "model-load"))

;; what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
(define (model-error)
  (define-values (rc o-out) (tuya_model_error))
  (check rc "model-error")
  (values (or o-out "")))

;; set a device's model, by stem or product id
(define (set-model dev stem-or-product)
  (define s-stem-or-product (cs stem-or-product))
  (check (tuya_set_model dev s-stem-or-product) "set-model")
  (void))

;; the stem of the model a product id would get on this device, into *out
(define (match-model dev product-id)
  (define s-product-id (cs product-id))
  (define-values (rc o-out) (tuya_match_model dev s-product-id))
  (check rc "match-model")
  (values (or o-out "")))

;; the stem of a device's model, into *out
(define (device-model dev)
  (define-values (rc o-out) (tuya_device_model dev))
  (check rc "device-model")
  (values (or o-out "")))

;; how many entities a device's model has
(define (entity-count dev)
  (check (tuya_entity_count dev) "entity-count"))

;; the key of the Ith entity, into *out
(define (entity-at dev i)
  (define-values (rc o-out) (tuya_entity_at dev i))
  (check rc "entity-at")
  (values (or o-out "")))

;; a fact about an entity, into *out
(define (entity-info dev ent key)
  (define s-ent (cs ent))
  (define s-key (cs key))
  (define-values (rc o-out) (tuya_entity_info dev s-ent s-key))
  (check rc "entity-info")
  (values (or o-out "")))

;; how many properties an entity has
(define (prop-count dev ent)
  (define s-ent (cs ent))
  (check (tuya_prop_count dev s-ent) "prop-count"))

;; the name of the Ith property of an entity, into *out
(define (prop-at dev ent i)
  (define s-ent (cs ent))
  (define-values (rc o-out) (tuya_prop_at dev s-ent i))
  (check rc "prop-at")
  (values (or o-out "")))

;; a fact about a property, into *out
(define (prop-info dev ent prop key)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (define s-key (cs key))
  (define-values (rc o-out) (tuya_prop_info dev s-ent s-prop s-key))
  (check rc "prop-info")
  (values (or o-out "")))

;; the value of a property, into *out
(define (get dev ent prop)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (define-values (rc o-out) (tuya_get dev s-ent s-prop))
  (check rc "get")
  (values (or o-out "")))

;; set a property to a value, by the rules of the model
(define (set dev ent prop value)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (define s-value (cs value))
  (check (tuya_set dev s-ent s-prop s-value) "set")
  (void))

;; the ID=JSON lines tuya_set would write, into *out; writes nothing
(define (set-preview dev ent prop value)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (define s-value (cs value))
  (define-values (rc o-out) (tuya_set_preview dev s-ent s-prop s-value))
  (check rc "set-preview")
  (values (or o-out "")))

;; why the last entity call failed, into *out
(define (entity-error dev)
  (define-values (rc o-out) (tuya_entity_error dev))
  (check rc "entity-error")
  (values (or o-out "")))

;; TUYA_OK when a property has a value now
(define (prop-has-value dev ent prop)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (check (tuya_prop_has_value dev s-ent s-prop) "prop-has-value")
  (void))

;; a property's value as an int (0 when it has none)
(define (prop-int dev ent prop)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (tuya_prop_int dev s-ent s-prop))

;; a property's value as a double (0 when it has none)
(define (prop-float dev ent prop)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (tuya_prop_float dev s-ent s-prop))

;; a property's value as 0 or 1 (0 when it has none)
(define (prop-bool dev ent prop)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (tuya_prop_bool dev s-ent s-prop))

;; set a property to an int, by the rules of the model
(define (prop-set-int dev ent prop value)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (check (tuya_prop_set_int dev s-ent s-prop value) "prop-set-int")
  (void))

;; set a property to a double, by the rules of the model
(define (prop-set-float dev ent prop value)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (check (tuya_prop_set_float dev s-ent s-prop value) "prop-set-float")
  (void))

;; set a property to 0 or 1, by the rules of the model
(define (prop-set-bool dev ent prop value)
  (define s-ent (cs ent))
  (define s-prop (cs prop))
  (check (tuya_prop_set_bool dev s-ent s-prop value) "prop-set-bool")
  (void))

(provide (struct-out exn:fail:seatuya)
         (rename-out [fail seatuya-fail])
         (contract-out
          [version (-> any)]
          [abi-version (-> any)]
          [errstr (-> exact-integer? any)]
          [protocol-parse (-> string? any)]
          [protocol-name (-> exact-integer? any)]
          [new (-> string? any)]
          [open (-> string? string? string? string? any)]
          [free (-> handle-device-t/c any)]
          [set-protocol (-> handle-device-t/c string? any)]
          [overlay-apply (-> handle-device-t/c (or/c #f string?) (or/c #f string?) any)]
          [set-credentials (-> handle-device-t/c string? string? any)]
          [device-id (-> handle-device-t/c any)]
          [local-key (-> handle-device-t/c any)]
          [host (-> handle-device-t/c any)]
          [protocol (-> handle-device-t/c any)]
          [session (-> handle-device-t/c any)]
          [socket (-> handle-device-t/c any)]
          [errno (-> handle-device-t/c any)]
          [connect (-> handle-device-t/c string? exact-integer? any)]
          [connect-resume (-> handle-device-t/c any)]
          [disconnect (-> handle-device-t/c any)]
          [reconnect (-> handle-device-t/c any)]
          [fd (-> handle-device-t/c any)]
          [set-timeout (-> handle-device-t/c exact-integer? any)]
          [set-retry (-> handle-device-t/c exact-integer? exact-integer? any)]
          [timeout (-> handle-device-t/c any)]
          [retry-limit (-> handle-device-t/c any)]
          [retry-delay (-> handle-device-t/c any)]
          [set-nonblocking (-> handle-device-t/c exact-integer? any)]
          [set-poll-dps (-> handle-device-t/c (listof (integer-in 0 65535)) any)]
          [set-device22 (-> handle-device-t/c (or/c #f string?) any)]
          [is-device22 (-> handle-device-t/c any)]
          [refresh (-> handle-device-t/c any)]
          [ping (-> handle-device-t/c any)]
          [dp-count (-> handle-device-t/c any)]
          [dp-index (-> handle-device-t/c (integer-in 0 65535) any)]
          [dp-id-at (-> handle-device-t/c exact-integer? any)]
          [dp-type-at (-> handle-device-t/c exact-integer? any)]
          [dp-int-at (-> handle-device-t/c exact-integer? any)]
          [dp-str-at (-> handle-device-t/c exact-integer? any)]
          [status-json (-> handle-device-t/c any)]
          [write-begin (-> handle-device-t/c any)]
          [write-bool (-> handle-device-t/c (integer-in 0 65535) exact-integer? any)]
          [write-int (-> handle-device-t/c (integer-in 0 65535) exact-integer? any)]
          [write-str (-> handle-device-t/c (integer-in 0 65535) string? any)]
          [write-number (-> handle-device-t/c (integer-in 0 65535) string? any)]
          [write-commit (-> handle-device-t/c any)]
          [write-abort (-> handle-device-t/c any)]
          [set-bool (-> handle-device-t/c (integer-in 0 65535) exact-integer? any)]
          [set-int (-> handle-device-t/c (integer-in 0 65535) exact-integer? any)]
          [set-str (-> handle-device-t/c (integer-in 0 65535) string? any)]
          [set-number (-> handle-device-t/c (integer-in 0 65535) string? any)]
          [frame-build (-> handle-device-t/c exact-integer? (or/c #f string?) bytes? any)]
          [frame-decode (-> handle-device-t/c bytes? any)]
          [send (-> handle-device-t/c bytes? any)]
          [recv (-> handle-device-t/c bytes? any)]
          [recv-frame (-> handle-device-t/c bytes? exact-integer? any)]
          [readable (-> handle-device-t/c any)]
          [writable (-> handle-device-t/c any)]
          [set-trace (-> handle-device-t/c (or/c #f procedure?) any)]
          [connect-tcp (-> handle-device-t/c string? exact-integer? any)]
          [session-begin (-> handle-device-t/c any)]
          [session-end (-> handle-device-t/c bytes? any)]
          [conf-load (-> (or/c #f string?) any)]
          [conf-load-tinytuya (-> (or/c #f string?) any)]
          [conf-error (-> handle-conf-t/c any)]
          [conf-get (-> handle-conf-t/c (or/c #f string?) string? any)]
          [conf-free (-> handle-conf-t/c any)]
          [model-count (-> any)]
          [model-at (-> exact-integer? any)]
          [model-for-product (-> string? exact-integer? any)]
          [model-info (-> string? string? any)]
          [model-load (-> string? any)]
          [model-error (-> any)]
          [set-model (-> handle-device-t/c string? any)]
          [match-model (-> handle-device-t/c string? any)]
          [device-model (-> handle-device-t/c any)]
          [entity-count (-> handle-device-t/c any)]
          [entity-at (-> handle-device-t/c exact-integer? any)]
          [entity-info (-> handle-device-t/c string? string? any)]
          [prop-count (-> handle-device-t/c string? any)]
          [prop-at (-> handle-device-t/c string? exact-integer? any)]
          [prop-info (-> handle-device-t/c string? string? string? any)]
          [get (-> handle-device-t/c string? string? any)]
          [set (-> handle-device-t/c string? string? string? any)]
          [set-preview (-> handle-device-t/c string? string? string? any)]
          [entity-error (-> handle-device-t/c any)]
          [prop-has-value (-> handle-device-t/c string? string? any)]
          [prop-int (-> handle-device-t/c string? string? any)]
          [prop-float (-> handle-device-t/c string? string? any)]
          [prop-bool (-> handle-device-t/c string? string? any)]
          [prop-set-int (-> handle-device-t/c string? string? exact-integer? any)]
          [prop-set-float (-> handle-device-t/c string? string? real? any)]
          [prop-set-bool (-> handle-device-t/c string? string? exact-integer? any)]))
