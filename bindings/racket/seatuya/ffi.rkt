;; ffi.rkt -- the raw layer of seatuya's Racket binding: the module seatuya/ffi.
;; Made by tools/genapi from api/seatuya.api (make api): do not edit.
;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
;;
;; Every call of libseatuya (seatuya(3)) under its C name, with the C
;; types as Racket's FFI spells them: a string is _string/utf-8 (#f is
;; NULL), a buffer _bytes, a handle a _cpointer/null, an enum an _int with
;; its members as constants, a callback a _fun type (#f is NULL).  A call
;; with an output (an argument named out) returns the result and then
;; the outputs, as values.  Nothing is converted or freed for you: the
;; idiomatic layer is seatuya.

#lang racket/base

(require ffi/unsafe ffi/unsafe/define)

(provide (except-out (all-defined-out) seatuya-lib define-seatuya))

(define seatuya-lib
  (ffi-lib (or (getenv "SEATUYA_LIB") "libseatuya") '("2" #f)))
(define-ffi-definer define-seatuya seatuya-lib)

;; the constants and enum members of seatuya.h
(define TUYA_OK 0)
(define TUYA_ERR_INVAL -1)
(define TUYA_ERR_NOMEM -2)
(define TUYA_ERR_STATE -3)
(define TUYA_ERR_RESOLVE -4)
(define TUYA_ERR_CONNECT -5)
(define TUYA_ERR_TIMEOUT -6)
(define TUYA_ERR_IO -7)
(define TUYA_ERR_PROTOCOL -8)
(define TUYA_ERR_CRYPTO -9)
(define TUYA_ERR_SESSION -10)
(define TUYA_ERR_DEVICE -11)
(define TUYA_ERR_NOSPACE -12)
(define TUYA_ERR_AGAIN -13)
(define TUYA_ERR_ABSENT -14)
(define TUYA_CMD_UDP 0)
(define TUYA_CMD_AP_CONFIG 1)
(define TUYA_CMD_ACTIVE 2)
(define TUYA_CMD_BIND 3)
(define TUYA_CMD_RENAME_GW 4)
(define TUYA_CMD_RENAME_DEVICE 5)
(define TUYA_CMD_UNBIND 6)
(define TUYA_CMD_CONTROL 7)
(define TUYA_CMD_STATUS 8)
(define TUYA_CMD_HEART_BEAT 9)
(define TUYA_CMD_DP_QUERY 10)
(define TUYA_CMD_QUERY_WIFI 11)
(define TUYA_CMD_TOKEN_BIND 12)
(define TUYA_CMD_CONTROL_NEW 13)
(define TUYA_CMD_ENABLE_WIFI 14)
(define TUYA_CMD_DP_QUERY_NEW 16)
(define TUYA_CMD_SCENE_EXECUTE 17)
(define TUYA_CMD_UPDATEDPS 18)
(define TUYA_CMD_UDP_NEW 19)
(define TUYA_CMD_AP_CONFIG_NEW 20)
(define TUYA_CMD_GET_LOCAL_TIME 28)
(define TUYA_CMD_WEATHER_OPEN 32)
(define TUYA_CMD_WEATHER_DATA 33)
(define TUYA_CMD_STATE_UPLOAD_SYN 34)
(define TUYA_CMD_STATE_UPLOAD_SYN_RECV 35)
(define TUYA_CMD_HEART_BEAT_STOP 37)
(define TUYA_CMD_STREAM_TRANS 38)
(define TUYA_CMD_GET_WIFI_STATUS 43)
(define TUYA_CMD_WIFI_CONNECT_TEST 44)
(define TUYA_CMD_GET_MAC 45)
(define TUYA_CMD_GET_IR_STATUS 46)
(define TUYA_CMD_IR_TX_RX_TEST 47)
(define TUYA_CMD_LAN_GW_ACTIVE 240)
(define TUYA_CMD_LAN_SUB_DEV_REQUEST 241)
(define TUYA_CMD_LAN_DELETE_SUB_DEV 242)
(define TUYA_CMD_LAN_REPORT_SUB_DEV 243)
(define TUYA_CMD_LAN_SCENE 244)
(define TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG 245)
(define TUYA_CMD_LAN_PUBLISH_APP_CONFIG 246)
(define TUYA_CMD_LAN_EXPORT_APP_CONFIG 247)
(define TUYA_CMD_LAN_PUBLISH_SCENE_PANEL 248)
(define TUYA_CMD_LAN_REMOVE_GW 249)
(define TUYA_CMD_LAN_CHECK_GW_UPDATE 250)
(define TUYA_CMD_LAN_GW_UPDATE 251)
(define TUYA_CMD_LAN_SET_GW_CHANNEL 252)
(define TUYA_PROTO_V31 0)
(define TUYA_PROTO_V33 1)
(define TUYA_PROTO_V34 2)
(define TUYA_PROTO_V35 3)
(define TUYA_SESSION_INVALID 0)
(define TUYA_SESSION_STARTING 1)
(define TUYA_SESSION_FINALIZING 2)
(define TUYA_SESSION_ESTABLISHED 3)
(define TUYA_SOCK_NO_SUCH_HOST 0)
(define TUYA_SOCK_NO_SOCK_AVAIL 1)
(define TUYA_SOCK_FAILED 2)
(define TUYA_SOCK_DISCONNECTED 3)
(define TUYA_SOCK_CONNECTING 4)
(define TUYA_SOCK_CONNECTED 5)
(define TUYA_SOCK_READY 6)
(define TUYA_SOCK_RECEIVING 7)
(define TUYA_DEFAULT_PORT 6668)
(define TUYA_DEFAULT_RETRY_LIMIT 5)
(define TUYA_DEFAULT_RETRY_DELAY_MS 100)
(define TUYA_DEFAULT_TIMEOUT_MS 1000)
(define TUYA_VAL_NONE 0)
(define TUYA_VAL_BOOL 1)
(define TUYA_VAL_INT 2)
(define TUYA_VAL_STR 3)
(define TUYA_VAL_JSON 4)
(define TUYA_VAL_NUMBER 5)
(define TUYA_MAX_FRAME 4096)
(define TUYA_REPORT_UNASKED 0)
(define TUYA_REPORT_DECLINED 1)
(define TUYA_REPORT_ACCEPTED 2)
(define TUYA_REPORT_SENT 3)

;; the opaque handles and the callbacks
(define _tuya_device_t (_cpointer/null 'tuya_device_t))
;; told of each frame sent or received
(define _tuya_trace_fn (_fun _pointer _int _pointer _int -> _void))
(define _tuya_conf_t (_cpointer/null 'tuya_conf_t))
(define _tuya_obj_t (_cpointer/null 'tuya_obj_t))
(define _tuya_cloud_t (_cpointer/null 'tuya_cloud_t))

;; ---- Version ----

;; the library's version, "0.2.0"
(define-seatuya tuya_version
  (_fun -> (result : _string/utf-8)))

;; the ABI generation, raised only when a symbol changes meaning or goes
(define-seatuya tuya_abi_version
  (_fun -> (result : _int)))

;; ---- Status codes ----

;; the words for a status code
(define-seatuya tuya_errstr
  (_fun (err : _int) -> (result : _string/utf-8)))

;; ---- Rules ----

;; ---- Tuya command types ----

;; ---- Protocol versions ----

;; ---- Session state ----

;; ---- Socket state ----

;; ---- Opaque device handle ----

;; ---- Constants ----

;; ---- Protocol names ----

;; a protocol version from its name, "3.1" to "3.5"
(define-seatuya tuya_protocol_parse
  (_fun (s : _string/utf-8) (out : (_ptr o _int)) -> (result : _int) -> (values result out)))

;; the name of a protocol version, "3.3", into *out
(define-seatuya tuya_protocol_name
  (_fun (p : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; ---- Handles ----

;; a new handle, not connected, into *out
(define-seatuya tuya_new
  (_fun (out : (_ptr o _tuya_device_t)) (version : _string/utf-8) -> (result : _int) -> (values result out)))

;; a new handle into *out, its credentials set, connected and negotiated
(define-seatuya tuya_open
  (_fun (out : (_ptr o _tuya_device_t)) (device_id : _string/utf-8) (host : _string/utf-8) (local_key : _string/utf-8) (version : _string/utf-8) -> (result : _int) -> (values result out)))

;; disconnect and free a handle
(define-seatuya tuya_free
  (_fun (dev : _tuya_device_t) -> (result : _void)))

;; change the protocol of a handle that is not connected
(define-seatuya tuya_set_protocol
  (_fun (dev : _tuya_device_t) (version : _string/utf-8) -> (result : _int)))

;; set a handle's protocol and device22 from what is known of the product
(define-seatuya tuya_overlay_apply
  (_fun (dev : _tuya_device_t) (product_id : _string/utf-8) (config_stem : _string/utf-8) -> (result : _int)))

;; set the device id and local key
(define-seatuya tuya_set_credentials
  (_fun (dev : _tuya_device_t) (device_id : _string/utf-8) (local_key : _string/utf-8) -> (result : _int)))

;; the device id, into *out
(define-seatuya tuya_device_id
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the local key, into *out
(define-seatuya tuya_local_key
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the host it connects to, into *out
(define-seatuya tuya_host
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the protocol version
(define-seatuya tuya_protocol
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the state of the session
(define-seatuya tuya_session
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the state of the socket
(define-seatuya tuya_socket
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the status code of the handle's last failing call, TUYA_OK when it succeeded
(define-seatuya tuya_errno
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; ---- Connection ----

;; connect to a host and port and negotiate the session
(define-seatuya tuya_connect
  (_fun (dev : _tuya_device_t) (host : _string/utf-8) (port : _int) -> (result : _int)))

;; carry on a non-blocking connect
(define-seatuya tuya_connect_resume
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; close the connection
(define-seatuya tuya_disconnect
  (_fun (dev : _tuya_device_t) -> (result : _void)))

;; reconnect to the same host, with a status code
(define-seatuya tuya_reconnect
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the socket, for an event loop; -1 when not connected
(define-seatuya tuya_fd
  (_fun (dev : _tuya_device_t) -> (result : _intptr)))

;; ---- Timing and retry ----

;; the deadline of a round trip, in milliseconds
(define-seatuya tuya_set_timeout
  (_fun (dev : _tuya_device_t) (ms : _int) -> (result : _int)))

;; how often, and how far apart, a failed exchange is retried
(define-seatuya tuya_set_retry
  (_fun (dev : _tuya_device_t) (limit : _int) (delay_ms : _int) -> (result : _int)))

;; the deadline of a round trip, in milliseconds
(define-seatuya tuya_timeout
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; how often a failed exchange is retried
(define-seatuya tuya_retry_limit
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the milliseconds between retries
(define-seatuya tuya_retry_delay
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; non-blocking mode on (1) or off (0)
(define-seatuya tuya_set_nonblocking
  (_fun (dev : _tuya_device_t) (enable : _int) -> (result : _int)))

;; ---- device22 ----

;; the data points a device22 status query asks for
(define-seatuya tuya_set_poll_dps
  (_fun (dev : _tuya_device_t) (dps : _pointer) (n : _int) -> (result : _int)))

;; poll the data points named (device22 mode), or stop with NULL
(define-seatuya tuya_set_device22
  (_fun (dev : _tuya_device_t) (null_dps_json : _string/utf-8) -> (result : _void)))

;; whether device22 mode is on
(define-seatuya tuya_is_device22
  (_fun (dev : _tuya_device_t) -> (result : _stdbool)))

;; ---- Data points ----

;; ask the device for its data points and keep them on the handle
(define-seatuya tuya_refresh
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; a heartbeat: whether the device answers
(define-seatuya tuya_ping
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; how many data points the handle holds
(define-seatuya tuya_dp_count
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the position of data point dp, or -1
(define-seatuya tuya_dp_index
  (_fun (dev : _tuya_device_t) (dp : _uint16) -> (result : _int)))

;; the id of the data point at position i
(define-seatuya tuya_dp_id_at
  (_fun (dev : _tuya_device_t) (i : _int) -> (result : _uint16)))

;; the kind of the value at position i, enum tuya_value_type
(define-seatuya tuya_dp_type_at
  (_fun (dev : _tuya_device_t) (i : _int) -> (result : _int)))

;; the value at position i, a bool or int
(define-seatuya tuya_dp_int_at
  (_fun (dev : _tuya_device_t) (i : _int) -> (result : _int)))

;; the value at position i as text, into *out
(define-seatuya tuya_dp_str_at
  (_fun (dev : _tuya_device_t) (i : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the data points as the device sent them, JSON, into *out
(define-seatuya tuya_status_json
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; ---- Writing data points ----

;; open a batch of writes
(define-seatuya tuya_write_begin
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; add a bool (0 or 1) to the batch
(define-seatuya tuya_write_bool
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _int) -> (result : _int)))

;; add an integer to the batch
(define-seatuya tuya_write_int
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _int) -> (result : _int)))

;; add a string to the batch
(define-seatuya tuya_write_str
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _string/utf-8) -> (result : _int)))

;; add a number, given as text, to the batch
(define-seatuya tuya_write_number
  (_fun (dev : _tuya_device_t) (dp : _uint16) (text : _string/utf-8) -> (result : _int)))

;; send the batch in one frame and keep the answer
(define-seatuya tuya_write_commit
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; drop the batch
(define-seatuya tuya_write_abort
  (_fun (dev : _tuya_device_t) -> (result : _void)))

;; write one bool (0 or 1)
(define-seatuya tuya_set_bool
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _int) -> (result : _int)))

;; write one integer
(define-seatuya tuya_set_int
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _int) -> (result : _int)))

;; write one string
(define-seatuya tuya_set_str
  (_fun (dev : _tuya_device_t) (dp : _uint16) (value : _string/utf-8) -> (result : _int)))

;; write one number, given as text
(define-seatuya tuya_set_number
  (_fun (dev : _tuya_device_t) (dp : _uint16) (text : _string/utf-8) -> (result : _int)))

;; ---- Raw frames ----

;; an encrypted frame for a command, into the caller's buffer
(define-seatuya tuya_frame_build
  (_fun (dev : _tuya_device_t) (cmd : _int) (payload : _string/utf-8) (out : _bytes) (cap : _int) -> (result : _int)))

;; decrypt a received frame and keep its data points
(define-seatuya tuya_frame_decode
  (_fun (dev : _tuya_device_t) (in : _bytes) (len : _int) -> (result : _int)))

;; send bytes as they are
(define-seatuya tuya_send
  (_fun (dev : _tuya_device_t) (buf : _bytes) (len : _int) -> (result : _int)))

;; receive what bytes there are
(define-seatuya tuya_recv
  (_fun (dev : _tuya_device_t) (buf : _bytes) (cap : _int) -> (result : _int)))

;; receive one whole frame
(define-seatuya tuya_recv_frame
  (_fun (dev : _tuya_device_t) (buf : _bytes) (cap : _int) (minsize : _int) -> (result : _int)))

;; 1 when a receive would not wait
(define-seatuya tuya_readable
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; 1 when a send would not wait
(define-seatuya tuya_writable
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; a function told of every frame, for debugging
(define-seatuya tuya_set_trace
  (_fun (dev : _tuya_device_t) (cb : _tuya_trace_fn) (ctx : _pointer) -> (result : _void)))

;; ---- The handshake, step by step ----

;; connect to a host and port without the handshake
(define-seatuya tuya_connect_tcp
  (_fun (dev : _tuya_device_t) (host : _string/utf-8) (port : _int) -> (result : _int)))

;; send the handshake's opening frame
(define-seatuya tuya_session_begin
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; check the device's answer and send the closing frame
(define-seatuya tuya_session_end
  (_fun (dev : _tuya_device_t) (in : _bytes) (len : _int) -> (result : _int)))

;; ---- Configuration files ----

;; read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
(define-seatuya tuya_conf_load
  (_fun (path : _string/utf-8) (out : (_ptr o _tuya_conf_t)) -> (result : _int) -> (values result out)))

;; read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
(define-seatuya tuya_conf_load_tinytuya
  (_fun (path : _string/utf-8) (out : (_ptr o _tuya_conf_t)) -> (result : _int) -> (values result out)))

;; why the file was not read: the code, and the words into *out
(define-seatuya tuya_conf_error
  (_fun (conf : _tuya_conf_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the value of KEY in [TABLE], into *out
(define-seatuya tuya_conf_get
  (_fun (conf : _tuya_conf_t) (table : _string/utf-8) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
(define-seatuya tuya_conf_set
  (_fun (path : _string/utf-8) (table : _string/utf-8) (key : _string/utf-8) (value : _string/utf-8) -> (result : _int)))

;; free the handle
(define-seatuya tuya_conf_free
  (_fun (conf : _tuya_conf_t) -> (result : _void)))

;; ---- Models and entities ----

;; how many models there are
(define-seatuya tuya_model_count
  (_fun -> (result : _int)))

;; the stem of the Ith model (0 up, in the order of the stems), into *out
(define-seatuya tuya_model_at
  (_fun (i : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the stem of the Ith model that lists the product id (run-time models first), into *out
(define-seatuya tuya_model_for_product
  (_fun (product_id : _string/utf-8) (i : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a fact about the model of STEM, into *out
(define-seatuya tuya_model_info
  (_fun (stem : _string/utf-8) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; load the models of a .device file, or of every one in a directory, over those held: how many
(define-seatuya tuya_model_load
  (_fun (path : _string/utf-8) -> (result : _int)))

;; what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
(define-seatuya tuya_model_error
  (_fun (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; set a device's model, by stem or product id
(define-seatuya tuya_set_model
  (_fun (dev : _tuya_device_t) (stem_or_product : _string/utf-8) -> (result : _int)))

;; the stem of the model a product id would get on this device, into *out
(define-seatuya tuya_match_model
  (_fun (dev : _tuya_device_t) (product_id : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the stem of a device's model, into *out
(define-seatuya tuya_device_model
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; how many entities a device's model has
(define-seatuya tuya_entity_count
  (_fun (dev : _tuya_device_t) -> (result : _int)))

;; the key of the Ith entity, into *out
(define-seatuya tuya_entity_at
  (_fun (dev : _tuya_device_t) (i : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a fact about an entity, into *out
(define-seatuya tuya_entity_info
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; how many properties an entity has
(define-seatuya tuya_prop_count
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) -> (result : _int)))

;; the name of the Ith property of an entity, into *out
(define-seatuya tuya_prop_at
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (i : _int) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a fact about a property, into *out
(define-seatuya tuya_prop_info
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the value of a property, into *out
(define-seatuya tuya_get
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; set a property to a value, by the rules of the model
(define-seatuya tuya_set
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (value : _string/utf-8) -> (result : _int)))

;; the ID=JSON lines tuya_set would write, into *out; writes nothing
(define-seatuya tuya_set_preview
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (value : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; why the last entity call failed, into *out
(define-seatuya tuya_entity_error
  (_fun (dev : _tuya_device_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; TUYA_OK when a property has a value now
(define-seatuya tuya_prop_has_value
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) -> (result : _int)))

;; a property's value as an int (0 when it has none)
(define-seatuya tuya_prop_int
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) -> (result : _int)))

;; a property's value as a double (0 when it has none)
(define-seatuya tuya_prop_float
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) -> (result : _double)))

;; a property's value as 0 or 1 (0 when it has none)
(define-seatuya tuya_prop_bool
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) -> (result : _int)))

;; set a property to an int, by the rules of the model
(define-seatuya tuya_prop_set_int
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (value : _int) -> (result : _int)))

;; set a property to a double, by the rules of the model
(define-seatuya tuya_prop_set_float
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (value : _double) -> (result : _int)))

;; set a property to 0 or 1, by the rules of the model
(define-seatuya tuya_prop_set_bool
  (_fun (dev : _tuya_device_t) (ent : _string/utf-8) (prop : _string/utf-8) (value : _int) -> (result : _int)))

;; ---- Device classes ----

;; an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
(define-seatuya tuya_obj_open
  (_fun (dev : _tuya_device_t) (out : (_ptr o _tuya_obj_t)) -> (result : _int) -> (values result out)))

;; free the handle
(define-seatuya tuya_obj_free
  (_fun (o : _tuya_obj_t) -> (result : _void)))

;; obj role dp (seatuya_class(3))
(define-seatuya tuya_obj_role_dp
  (_fun (o : _tuya_obj_t) (role : _string/utf-8) -> (result : _int)))

;; obj has role (seatuya_class(3))
(define-seatuya tuya_obj_has_role
  (_fun (o : _tuya_obj_t) (role : _string/utf-8) -> (result : _int)))

;; is (seatuya_class(3))
(define-seatuya tuya_is
  (_fun (o : _tuya_obj_t) (stem : _string/utf-8) -> (result : _int)))

;; obj get num (seatuya_class(3))
(define-seatuya tuya_obj_get_num
  (_fun (o : _tuya_obj_t) (role : _string/utf-8) -> (result : _double)))

;; obj get bool (seatuya_class(3))
(define-seatuya tuya_obj_get_bool
  (_fun (o : _tuya_obj_t) (role : _string/utf-8) -> (result : _int)))

;; switchable on (seatuya_class(3))
(define-seatuya tuya_switchable_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; switchable off (seatuya_class(3))
(define-seatuya tuya_switchable_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; switchable toggle (seatuya_class(3))
(define-seatuya tuya_switchable_toggle
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; switchable is on (seatuya_class(3))
(define-seatuya tuya_switchable_is_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; dimmable set percent (seatuya_class(3))
(define-seatuya tuya_dimmable_set_percent
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; dimmable get percent (seatuya_class(3))
(define-seatuya tuya_dimmable_get_percent
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; mode set (seatuya_class(3))
(define-seatuya tuya_mode_set
  (_fun (o : _tuya_obj_t) (role : _string/utf-8) (mode : _string/utf-8) -> (result : _int)))

;; climate set temp (seatuya_class(3))
(define-seatuya tuya_climate_set_temp
  (_fun (o : _tuya_obj_t) (celsius : _double) -> (result : _int)))

;; climate get temp (seatuya_class(3))
(define-seatuya tuya_climate_get_temp
  (_fun (o : _tuya_obj_t) -> (result : _double)))

;; climate set mode (seatuya_class(3))
(define-seatuya tuya_climate_set_mode
  (_fun (o : _tuya_obj_t) (mode : _string/utf-8) -> (result : _int)))

;; climate set preset (seatuya_class(3))
(define-seatuya tuya_climate_set_preset
  (_fun (o : _tuya_obj_t) (preset : _string/utf-8) -> (result : _int)))

;; bulb on (seatuya_class(3))
(define-seatuya tuya_bulb_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; bulb off (seatuya_class(3))
(define-seatuya tuya_bulb_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; bulb set brightness (seatuya_class(3))
(define-seatuya tuya_bulb_set_brightness
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; bulb set color temp (seatuya_class(3))
(define-seatuya tuya_bulb_set_color_temp
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; outlet on (seatuya_class(3))
(define-seatuya tuya_outlet_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; outlet off (seatuya_class(3))
(define-seatuya tuya_outlet_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; outlet power w (seatuya_class(3))
(define-seatuya tuya_outlet_power_w
  (_fun (o : _tuya_obj_t) -> (result : _double)))

;; outlet energy kwh (seatuya_class(3))
(define-seatuya tuya_outlet_energy_kwh
  (_fun (o : _tuya_obj_t) -> (result : _double)))

;; cover open (seatuya_class(3))
(define-seatuya tuya_cover_open
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; cover close (seatuya_class(3))
(define-seatuya tuya_cover_close
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; cover stop (seatuya_class(3))
(define-seatuya tuya_cover_stop
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; cover set position (seatuya_class(3))
(define-seatuya tuya_cover_set_position
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; cover get position (seatuya_class(3))
(define-seatuya tuya_cover_get_position
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; fan on (seatuya_class(3))
(define-seatuya tuya_fan_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; fan off (seatuya_class(3))
(define-seatuya tuya_fan_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; fan set speed (seatuya_class(3))
(define-seatuya tuya_fan_set_speed
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; fan set preset (seatuya_class(3))
(define-seatuya tuya_fan_set_preset
  (_fun (o : _tuya_obj_t) (preset : _string/utf-8) -> (result : _int)))

;; humidifier on (seatuya_class(3))
(define-seatuya tuya_humidifier_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; humidifier off (seatuya_class(3))
(define-seatuya tuya_humidifier_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; humidifier set target (seatuya_class(3))
(define-seatuya tuya_humidifier_set_target
  (_fun (o : _tuya_obj_t) (rh : _int) -> (result : _int)))

;; humidifier set mode (seatuya_class(3))
(define-seatuya tuya_humidifier_set_mode
  (_fun (o : _tuya_obj_t) (mode : _string/utf-8) -> (result : _int)))

;; vacuum start (seatuya_class(3))
(define-seatuya tuya_vacuum_start
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; vacuum stop (seatuya_class(3))
(define-seatuya tuya_vacuum_stop
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; vacuum return to base (seatuya_class(3))
(define-seatuya tuya_vacuum_return_to_base
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; lock unlock (seatuya_class(3))
(define-seatuya tuya_lock_unlock
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; lock is locked (seatuya_class(3))
(define-seatuya tuya_lock_is_locked
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; water heater on (seatuya_class(3))
(define-seatuya tuya_water_heater_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; water heater off (seatuya_class(3))
(define-seatuya tuya_water_heater_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; water heater set temp (seatuya_class(3))
(define-seatuya tuya_water_heater_set_temp
  (_fun (o : _tuya_obj_t) (celsius : _double) -> (result : _int)))

;; water heater get temp (seatuya_class(3))
(define-seatuya tuya_water_heater_get_temp
  (_fun (o : _tuya_obj_t) -> (result : _double)))

;; valve open (seatuya_class(3))
(define-seatuya tuya_valve_open
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; valve close (seatuya_class(3))
(define-seatuya tuya_valve_close
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; siren on (seatuya_class(3))
(define-seatuya tuya_siren_on
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; siren off (seatuya_class(3))
(define-seatuya tuya_siren_off
  (_fun (o : _tuya_obj_t) -> (result : _int)))

;; siren set volume (seatuya_class(3))
(define-seatuya tuya_siren_set_volume
  (_fun (o : _tuya_obj_t) (pct : _int) -> (result : _int)))

;; siren set tone (seatuya_class(3))
(define-seatuya tuya_siren_set_tone
  (_fun (o : _tuya_obj_t) (tone : _string/utf-8) -> (result : _int)))

;; ---- The Tuya cloud ----

;; a client of the Tuya cloud's OpenAPI, a handle into *out
(define-seatuya tuya_cloud_new
  (_fun (region : _string/utf-8) (key : _string/utf-8) (secret : _string/utf-8) (out : (_ptr o _tuya_cloud_t)) -> (result : _int) -> (values result out)))

;; free the handle
(define-seatuya tuya_cloud_free
  (_fun (c : _tuya_cloud_t) -> (result : _void)))

;; use the HTTPS transport of libseatuya_cloud
(define-seatuya tuya_cloud_use_https
  (_fun (c : _tuya_cloud_t) -> (result : _int)))

;; a signed call of the OpenAPI, the result as JSON into *out
(define-seatuya tuya_cloud_call
  (_fun (c : _tuya_cloud_t) (method : _string/utf-8) (path : _string/utf-8) (body : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a fact of a device (local_key, name, ...) into *out
(define-seatuya tuya_cloud_device_info
  (_fun (c : _tuya_cloud_t) (device_id : _string/utf-8) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the devices of the account of a device: how many, or a negative code
(define-seatuya tuya_cloud_devices
  (_fun (c : _tuya_cloud_t) (device_id : _string/utf-8) -> (result : _int)))

;; a fact of the I-th device listed by tuya_cloud_devices into *out
(define-seatuya tuya_cloud_device_at
  (_fun (c : _tuya_cloud_t) (i : _int) (key : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a device's thing model, as JSON text into *out
(define-seatuya tuya_cloud_thing_model
  (_fun (c : _tuya_cloud_t) (device_id : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; a thing model to the text of a .device file into *out
(define-seatuya tuya_thing2dev
  (_fun (c : _tuya_cloud_t) (model_json : _string/utf-8) (product_id : _string/utf-8) (product_name : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; why the last call failed: the code, and the words into *out
(define-seatuya tuya_cloud_error
  (_fun (c : _tuya_cloud_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; make the report of a device product, the text of its .device into *out
(define-seatuya tuya_report_make
  (_fun (c : _tuya_cloud_t) (device_id : _string/utf-8) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; write the report made where tuya_model_load finds it, the path into *out
(define-seatuya tuya_report_install
  (_fun (c : _tuya_cloud_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))

;; the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
(define-seatuya tuya_report_state
  (_fun (c : _tuya_cloud_t) (product_id : _string/utf-8) -> (result : _int)))

;; record the user's answer (1 yes, 0 no) for the report last made
(define-seatuya tuya_report_answer
  (_fun (c : _tuya_cloud_t) (yes : _int) -> (result : _int)))

;; send the kept report of a product after a yes
(define-seatuya tuya_report_send
  (_fun (c : _tuya_cloud_t) (product_id : _string/utf-8) -> (result : _int)))

;; the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
(define-seatuya tuya_report_set_url
  (_fun (c : _tuya_cloud_t) (url : _string/utf-8) -> (result : _int)))

;; the address reports go to, into *out (empty when there is none)
(define-seatuya tuya_report_url
  (_fun (c : _tuya_cloud_t) (out : (_ptr o _string/utf-8)) -> (result : _int) -> (values result out)))
