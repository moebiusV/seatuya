;;; ffi.scm -- the raw layer of seatuya's Guile binding: (seatuya ffi).
;;; Made by tools/genapi from api/seatuya.api (make api): do not edit.
;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
;;;
;;; Every call of libseatuya (seatuya(3)) under its C name, over (system
;;; foreign), and every constant and enum member as a variable.  Out
;;; arguments come back after the result as multiple values; bytes and a
;;; buffer the call fills are bytevectors, the buffer given by its size;
;;; an array is a list.  A string argument #f or "" is passed as NULL; a
;;; string result is copied, #f for NULL where the call may return NULL.
;;; Handles are pointers, freed by their free call alone.  A callback is a
;;; pointer made with make-NAME from a procedure; keep the pointer while
;;; the callback is set.  The library is $SEATUYA_LIB, or libseatuya.so.2.
;;; The idiomatic layer is (seatuya).

(define-module (seatuya ffi)
  #:use-module (rnrs bytevectors)
  #:use-module (system foreign)
  #:export (tuya_version tuya_abi_version TUYA_OK TUYA_ERR_INVAL
            TUYA_ERR_NOMEM TUYA_ERR_STATE TUYA_ERR_RESOLVE TUYA_ERR_CONNECT
            TUYA_ERR_TIMEOUT TUYA_ERR_IO TUYA_ERR_PROTOCOL TUYA_ERR_CRYPTO
            TUYA_ERR_SESSION TUYA_ERR_DEVICE TUYA_ERR_NOSPACE TUYA_ERR_AGAIN
            TUYA_ERR_ABSENT tuya_errstr TUYA_CMD_UDP TUYA_CMD_AP_CONFIG
            TUYA_CMD_ACTIVE TUYA_CMD_BIND TUYA_CMD_RENAME_GW
            TUYA_CMD_RENAME_DEVICE TUYA_CMD_UNBIND TUYA_CMD_CONTROL
            TUYA_CMD_STATUS TUYA_CMD_HEART_BEAT TUYA_CMD_DP_QUERY
            TUYA_CMD_QUERY_WIFI TUYA_CMD_TOKEN_BIND TUYA_CMD_CONTROL_NEW
            TUYA_CMD_ENABLE_WIFI TUYA_CMD_DP_QUERY_NEW TUYA_CMD_SCENE_EXECUTE
            TUYA_CMD_UPDATEDPS TUYA_CMD_UDP_NEW TUYA_CMD_AP_CONFIG_NEW
            TUYA_CMD_GET_LOCAL_TIME TUYA_CMD_WEATHER_OPEN
            TUYA_CMD_WEATHER_DATA TUYA_CMD_STATE_UPLOAD_SYN
            TUYA_CMD_STATE_UPLOAD_SYN_RECV TUYA_CMD_HEART_BEAT_STOP
            TUYA_CMD_STREAM_TRANS TUYA_CMD_GET_WIFI_STATUS
            TUYA_CMD_WIFI_CONNECT_TEST TUYA_CMD_GET_MAC TUYA_CMD_GET_IR_STATUS
            TUYA_CMD_IR_TX_RX_TEST TUYA_CMD_LAN_GW_ACTIVE
            TUYA_CMD_LAN_SUB_DEV_REQUEST TUYA_CMD_LAN_DELETE_SUB_DEV
            TUYA_CMD_LAN_REPORT_SUB_DEV TUYA_CMD_LAN_SCENE
            TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG TUYA_CMD_LAN_PUBLISH_APP_CONFIG
            TUYA_CMD_LAN_EXPORT_APP_CONFIG TUYA_CMD_LAN_PUBLISH_SCENE_PANEL
            TUYA_CMD_LAN_REMOVE_GW TUYA_CMD_LAN_CHECK_GW_UPDATE
            TUYA_CMD_LAN_GW_UPDATE TUYA_CMD_LAN_SET_GW_CHANNEL TUYA_PROTO_V31
            TUYA_PROTO_V33 TUYA_PROTO_V34 TUYA_PROTO_V35 TUYA_SESSION_INVALID
            TUYA_SESSION_STARTING TUYA_SESSION_FINALIZING
            TUYA_SESSION_ESTABLISHED TUYA_SOCK_NO_SUCH_HOST
            TUYA_SOCK_NO_SOCK_AVAIL TUYA_SOCK_FAILED TUYA_SOCK_DISCONNECTED
            TUYA_SOCK_CONNECTING TUYA_SOCK_CONNECTED TUYA_SOCK_READY
            TUYA_SOCK_RECEIVING TUYA_DEFAULT_PORT TUYA_DEFAULT_RETRY_LIMIT
            TUYA_DEFAULT_RETRY_DELAY_MS tuya_protocol_parse tuya_protocol_name
            tuya_new tuya_open tuya_free tuya_set_protocol tuya_overlay_apply
            tuya_set_credentials tuya_device_id tuya_local_key tuya_host
            tuya_protocol tuya_session tuya_socket tuya_errno tuya_connect
            tuya_connect_resume tuya_disconnect tuya_reconnect tuya_fd
            TUYA_DEFAULT_TIMEOUT_MS tuya_set_timeout tuya_set_retry
            tuya_timeout tuya_retry_limit tuya_retry_delay
            tuya_set_nonblocking tuya_set_poll_dps tuya_set_device22
            tuya_is_device22 TUYA_VAL_NONE TUYA_VAL_BOOL TUYA_VAL_INT
            TUYA_VAL_STR TUYA_VAL_JSON TUYA_VAL_NUMBER tuya_refresh tuya_ping
            tuya_dp_count tuya_dp_index tuya_dp_id_at tuya_dp_type_at
            tuya_dp_int_at tuya_dp_str_at tuya_status_json tuya_write_begin
            tuya_write_bool tuya_write_int tuya_write_str tuya_write_number
            tuya_write_commit tuya_write_abort tuya_set_bool tuya_set_int
            tuya_set_str tuya_set_number TUYA_MAX_FRAME tuya_frame_build
            tuya_frame_decode tuya_send tuya_recv tuya_recv_frame
            tuya_readable tuya_writable make-tuya_trace_fn tuya_set_trace
            tuya_connect_tcp tuya_session_begin tuya_session_end
            tuya_conf_load tuya_conf_load_tinytuya tuya_conf_error
            tuya_conf_get tuya_conf_set tuya_conf_free tuya_model_count
            tuya_model_at tuya_model_for_product tuya_model_info
            tuya_model_load tuya_model_error tuya_set_model tuya_match_model
            tuya_device_model tuya_entity_count tuya_entity_at
            tuya_entity_info tuya_prop_count tuya_prop_at tuya_prop_info
            tuya_get tuya_set tuya_set_preview tuya_entity_error
            tuya_prop_has_value tuya_prop_int tuya_prop_float tuya_prop_bool
            tuya_prop_set_int tuya_prop_set_float tuya_prop_set_bool
            tuya_obj_open tuya_obj_free tuya_obj_role_dp tuya_obj_has_role
            tuya_is tuya_obj_get_num tuya_obj_get_bool tuya_switchable_on
            tuya_switchable_off tuya_switchable_toggle tuya_switchable_is_on
            tuya_dimmable_set_percent tuya_dimmable_get_percent tuya_mode_set
            tuya_climate_set_temp tuya_climate_get_temp tuya_climate_set_mode
            tuya_climate_set_preset tuya_bulb_on tuya_bulb_off
            tuya_bulb_set_brightness tuya_bulb_set_color_temp tuya_outlet_on
            tuya_outlet_off tuya_outlet_power_w tuya_outlet_energy_kwh
            tuya_cover_open tuya_cover_close tuya_cover_stop
            tuya_cover_set_position tuya_cover_get_position tuya_fan_on
            tuya_fan_off tuya_fan_set_speed tuya_fan_set_preset
            tuya_humidifier_on tuya_humidifier_off tuya_humidifier_set_target
            tuya_humidifier_set_mode tuya_vacuum_start tuya_vacuum_stop
            tuya_vacuum_return_to_base tuya_lock_unlock tuya_lock_is_locked
            tuya_water_heater_on tuya_water_heater_off
            tuya_water_heater_set_temp tuya_water_heater_get_temp
            tuya_valve_open tuya_valve_close tuya_siren_on tuya_siren_off
            tuya_siren_set_volume tuya_siren_set_tone tuya_cloud_new
            tuya_cloud_free tuya_cloud_use_https tuya_cloud_call
            tuya_cloud_device_info tuya_cloud_devices tuya_cloud_device_at
            tuya_cloud_thing_model tuya_thing2dev tuya_cloud_error
            TUYA_REPORT_UNASKED TUYA_REPORT_DECLINED TUYA_REPORT_ACCEPTED
            TUYA_REPORT_SENT tuya_report_make tuya_report_install
            tuya_report_state tuya_report_answer tuya_report_send
            tuya_report_set_url tuya_report_url))

(define lib (dynamic-link (or (getenv "SEATUYA_LIB") "libseatuya.so.2")))

(define (fn name ret args)
  (pointer->procedure ret (dynamic-func name lib) args))

;; a string argument: NULL for #f or ""
(define (str->ptr s)
  (if (or (not s) (string-null? s)) %null-pointer (string->pointer s "UTF-8")))

;; a string the library returned, copied; #f for NULL
(define (ptr->str p)
  (if (null-pointer? p) #f (pointer->string p -1 "UTF-8")))

;; a bytevector (or a string, as UTF-8) for C
(define (bytes->ptr b)
  (bytevector->pointer (if (string? b) (string->utf8 b) b)))

;; the first N bytes of BV, copied (none when N < 1)
(define (bv-head bv n)
  (let ((r (make-bytevector (max 0 n))))
    (when (> n 0) (bytevector-copy! bv 0 r 0 n))
    r))

;; N bytes at the pointer P, copied (none for NULL or N < 1)
(define (ptr-bytes p n)
  (if (or (null-pointer? p) (< n 1))
      (make-bytevector 0)
      (bv-head (pointer->bytevector p n) n)))

;; a list of numbers from 0 to 65535 as uint16_t values
(define (u16-list->bytevector l)
  (let ((bv (make-bytevector (max 2 (* 2 (length l))) 0)))
    (let loop ((l l) (i 0))
      (unless (null? l)
        (bytevector-u16-native-set! bv i (car l))
        (loop (cdr l) (+ i 2))))
    bv))

;; enum tuya_err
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

;; enum tuya_command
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

;; enum tuya_protocol
(define TUYA_PROTO_V31 0)
(define TUYA_PROTO_V33 1)
(define TUYA_PROTO_V34 2)
(define TUYA_PROTO_V35 3)

;; enum tuya_session_state
(define TUYA_SESSION_INVALID 0)
(define TUYA_SESSION_STARTING 1)
(define TUYA_SESSION_FINALIZING 2)
(define TUYA_SESSION_ESTABLISHED 3)

;; enum tuya_socket_state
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

;; enum tuya_value_type
(define TUYA_VAL_NONE 0)
(define TUYA_VAL_BOOL 1)
(define TUYA_VAL_INT 2)
(define TUYA_VAL_STR 3)
(define TUYA_VAL_JSON 4)
(define TUYA_VAL_NUMBER 5)

(define TUYA_MAX_FRAME 4096)

;; told of each frame sent or received: a C pointer that calls
;; (PROC tx buf), bytes as a bytevector; keep it while it is set
(define (make-tuya_trace_fn proc)
  (procedure->pointer void
    (lambda (ctx tx buf len)
      (proc tx (ptr-bytes buf len)))
    (list '* int '* int)))

;; enum tuya_report_state
(define TUYA_REPORT_UNASKED 0)
(define TUYA_REPORT_DECLINED 1)
(define TUYA_REPORT_ACCEPTED 2)
(define TUYA_REPORT_SENT 3)

;; ---- Version ----

;; the library's version, "0.2.0"
(define %tuya_version (fn "tuya_version" '* (list)))
(define (tuya_version)
  (let* ((rv (%tuya_version)))
    (or (ptr->str rv) "")))

;; the ABI generation, raised only when a symbol changes meaning or goes
(define %tuya_abi_version (fn "tuya_abi_version" int (list)))
(define (tuya_abi_version)
  (let* ((rv (%tuya_abi_version)))
    rv))

;; ---- Status codes ----

;; the words for a status code
(define %tuya_errstr (fn "tuya_errstr" '* (list int)))
(define (tuya_errstr err)
  (let* ((rv (%tuya_errstr err)))
    (or (ptr->str rv) "")))

;; ---- Rules ----

;; ---- Tuya command types ----

;; ---- Protocol versions ----

;; ---- Session state ----

;; ---- Socket state ----

;; ---- Opaque device handle ----

;; ---- Constants ----

;; ---- Protocol names ----

;; a protocol version from its name, "3.1" to "3.5"
(define %tuya_protocol_parse (fn "tuya_protocol_parse" int (list '* '*)))
(define (tuya_protocol_parse s)
  (let* ((s-s (str->ptr s))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_protocol_parse s-s (bytevector->pointer o-out))))
    (values rv (bytevector-s32-native-ref o-out 0))))

;; the name of a protocol version, "3.3", into *out
(define %tuya_protocol_name (fn "tuya_protocol_name" int (list int '*)))
(define (tuya_protocol_name p)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_protocol_name p (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; ---- Handles ----

;; a new handle, not connected, into *out
(define %tuya_new (fn "tuya_new" int (list '* '*)))
(define (tuya_new version)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (s-version (str->ptr version))
         (rv (%tuya_new (bytevector->pointer o-out) s-version)))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; a new handle into *out, its credentials set, connected and negotiated
(define %tuya_open (fn "tuya_open" int (list '* '* '* '* '*)))
(define (tuya_open device_id host local_key version)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (s-device_id (str->ptr device_id))
         (s-host (str->ptr host))
         (s-local_key (str->ptr local_key))
         (s-version (str->ptr version))
         (rv (%tuya_open (bytevector->pointer o-out) s-device_id s-host s-local_key s-version)))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; disconnect and free a handle
(define %tuya_free (fn "tuya_free" void (list '*)))
(define (tuya_free dev)
  (let* ((rv (%tuya_free dev)))
    *unspecified*))

;; change the protocol of a handle that is not connected
(define %tuya_set_protocol (fn "tuya_set_protocol" int (list '* '*)))
(define (tuya_set_protocol dev version)
  (let* ((s-version (str->ptr version))
         (rv (%tuya_set_protocol dev s-version)))
    rv))

;; set a handle's protocol and device22 from what is known of the product
(define %tuya_overlay_apply (fn "tuya_overlay_apply" int (list '* '* '*)))
(define (tuya_overlay_apply dev product_id config_stem)
  (let* ((s-product_id (str->ptr product_id))
         (s-config_stem (str->ptr config_stem))
         (rv (%tuya_overlay_apply dev s-product_id s-config_stem)))
    rv))

;; set the device id and local key
(define %tuya_set_credentials (fn "tuya_set_credentials" int (list '* '* '*)))
(define (tuya_set_credentials dev device_id local_key)
  (let* ((s-device_id (str->ptr device_id))
         (s-local_key (str->ptr local_key))
         (rv (%tuya_set_credentials dev s-device_id s-local_key)))
    rv))

;; the device id, into *out
(define %tuya_device_id (fn "tuya_device_id" int (list '* '*)))
(define (tuya_device_id dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_device_id dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the local key, into *out
(define %tuya_local_key (fn "tuya_local_key" int (list '* '*)))
(define (tuya_local_key dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_local_key dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the host it connects to, into *out
(define %tuya_host (fn "tuya_host" int (list '* '*)))
(define (tuya_host dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_host dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the protocol version
(define %tuya_protocol (fn "tuya_protocol" int (list '*)))
(define (tuya_protocol dev)
  (let* ((rv (%tuya_protocol dev)))
    rv))

;; the state of the session
(define %tuya_session (fn "tuya_session" int (list '*)))
(define (tuya_session dev)
  (let* ((rv (%tuya_session dev)))
    rv))

;; the state of the socket
(define %tuya_socket (fn "tuya_socket" int (list '*)))
(define (tuya_socket dev)
  (let* ((rv (%tuya_socket dev)))
    rv))

;; the status code of the handle's last failing call, TUYA_OK when it succeeded
(define %tuya_errno (fn "tuya_errno" int (list '*)))
(define (tuya_errno dev)
  (let* ((rv (%tuya_errno dev)))
    rv))

;; ---- Connection ----

;; connect to a host and port and negotiate the session
(define %tuya_connect (fn "tuya_connect" int (list '* '* int)))
(define (tuya_connect dev host port)
  (let* ((s-host (str->ptr host))
         (rv (%tuya_connect dev s-host port)))
    rv))

;; carry on a non-blocking connect
(define %tuya_connect_resume (fn "tuya_connect_resume" int (list '*)))
(define (tuya_connect_resume dev)
  (let* ((rv (%tuya_connect_resume dev)))
    rv))

;; close the connection
(define %tuya_disconnect (fn "tuya_disconnect" void (list '*)))
(define (tuya_disconnect dev)
  (let* ((rv (%tuya_disconnect dev)))
    *unspecified*))

;; reconnect to the same host, with a status code
(define %tuya_reconnect (fn "tuya_reconnect" int (list '*)))
(define (tuya_reconnect dev)
  (let* ((rv (%tuya_reconnect dev)))
    rv))

;; the socket, for an event loop; -1 when not connected
(define %tuya_fd (fn "tuya_fd" intptr_t (list '*)))
(define (tuya_fd dev)
  (let* ((rv (%tuya_fd dev)))
    rv))

;; ---- Timing and retry ----

;; the deadline of a round trip, in milliseconds
(define %tuya_set_timeout (fn "tuya_set_timeout" int (list '* int)))
(define (tuya_set_timeout dev ms)
  (let* ((rv (%tuya_set_timeout dev ms)))
    rv))

;; how often, and how far apart, a failed exchange is retried
(define %tuya_set_retry (fn "tuya_set_retry" int (list '* int int)))
(define (tuya_set_retry dev limit delay_ms)
  (let* ((rv (%tuya_set_retry dev limit delay_ms)))
    rv))

;; the deadline of a round trip, in milliseconds
(define %tuya_timeout (fn "tuya_timeout" int (list '*)))
(define (tuya_timeout dev)
  (let* ((rv (%tuya_timeout dev)))
    rv))

;; how often a failed exchange is retried
(define %tuya_retry_limit (fn "tuya_retry_limit" int (list '*)))
(define (tuya_retry_limit dev)
  (let* ((rv (%tuya_retry_limit dev)))
    rv))

;; the milliseconds between retries
(define %tuya_retry_delay (fn "tuya_retry_delay" int (list '*)))
(define (tuya_retry_delay dev)
  (let* ((rv (%tuya_retry_delay dev)))
    rv))

;; non-blocking mode on (1) or off (0)
(define %tuya_set_nonblocking (fn "tuya_set_nonblocking" int (list '* int)))
(define (tuya_set_nonblocking dev enable)
  (let* ((rv (%tuya_set_nonblocking dev enable)))
    rv))

;; ---- device22 ----

;; the data points a device22 status query asks for
(define %tuya_set_poll_dps (fn "tuya_set_poll_dps" int (list '* '* int)))
(define (tuya_set_poll_dps dev dps)
  (let* ((a-dps (u16-list->bytevector dps))
         (rv (%tuya_set_poll_dps dev (bytevector->pointer a-dps) (length dps))))
    rv))

;; poll the data points named (device22 mode), or stop with NULL
(define %tuya_set_device22 (fn "tuya_set_device22" void (list '* '*)))
(define (tuya_set_device22 dev null_dps_json)
  (let* ((s-null_dps_json (str->ptr null_dps_json))
         (rv (%tuya_set_device22 dev s-null_dps_json)))
    *unspecified*))

;; whether device22 mode is on
(define %tuya_is_device22 (fn "tuya_is_device22" uint8 (list '*)))
(define (tuya_is_device22 dev)
  (let* ((rv (%tuya_is_device22 dev)))
    (not (zero? rv))))

;; ---- Data points ----

;; ask the device for its data points and keep them on the handle
(define %tuya_refresh (fn "tuya_refresh" int (list '*)))
(define (tuya_refresh dev)
  (let* ((rv (%tuya_refresh dev)))
    rv))

;; a heartbeat: whether the device answers
(define %tuya_ping (fn "tuya_ping" int (list '*)))
(define (tuya_ping dev)
  (let* ((rv (%tuya_ping dev)))
    rv))

;; how many data points the handle holds
(define %tuya_dp_count (fn "tuya_dp_count" int (list '*)))
(define (tuya_dp_count dev)
  (let* ((rv (%tuya_dp_count dev)))
    rv))

;; the position of data point dp, or -1
(define %tuya_dp_index (fn "tuya_dp_index" int (list '* uint16)))
(define (tuya_dp_index dev dp)
  (let* ((rv (%tuya_dp_index dev dp)))
    rv))

;; the id of the data point at position i
(define %tuya_dp_id_at (fn "tuya_dp_id_at" uint16 (list '* int)))
(define (tuya_dp_id_at dev i)
  (let* ((rv (%tuya_dp_id_at dev i)))
    rv))

;; the kind of the value at position i, enum tuya_value_type
(define %tuya_dp_type_at (fn "tuya_dp_type_at" int (list '* int)))
(define (tuya_dp_type_at dev i)
  (let* ((rv (%tuya_dp_type_at dev i)))
    rv))

;; the value at position i, a bool or int
(define %tuya_dp_int_at (fn "tuya_dp_int_at" int32 (list '* int)))
(define (tuya_dp_int_at dev i)
  (let* ((rv (%tuya_dp_int_at dev i)))
    rv))

;; the value at position i as text, into *out
(define %tuya_dp_str_at (fn "tuya_dp_str_at" int (list '* int '*)))
(define (tuya_dp_str_at dev i)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_dp_str_at dev i (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the data points as the device sent them, JSON, into *out
(define %tuya_status_json (fn "tuya_status_json" int (list '* '*)))
(define (tuya_status_json dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_status_json dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; ---- Writing data points ----

;; open a batch of writes
(define %tuya_write_begin (fn "tuya_write_begin" int (list '*)))
(define (tuya_write_begin dev)
  (let* ((rv (%tuya_write_begin dev)))
    rv))

;; add a bool (0 or 1) to the batch
(define %tuya_write_bool (fn "tuya_write_bool" int (list '* uint16 int)))
(define (tuya_write_bool dev dp value)
  (let* ((rv (%tuya_write_bool dev dp value)))
    rv))

;; add an integer to the batch
(define %tuya_write_int (fn "tuya_write_int" int (list '* uint16 int32)))
(define (tuya_write_int dev dp value)
  (let* ((rv (%tuya_write_int dev dp value)))
    rv))

;; add a string to the batch
(define %tuya_write_str (fn "tuya_write_str" int (list '* uint16 '*)))
(define (tuya_write_str dev dp value)
  (let* ((s-value (str->ptr value))
         (rv (%tuya_write_str dev dp s-value)))
    rv))

;; add a number, given as text, to the batch
(define %tuya_write_number (fn "tuya_write_number" int (list '* uint16 '*)))
(define (tuya_write_number dev dp text)
  (let* ((s-text (str->ptr text))
         (rv (%tuya_write_number dev dp s-text)))
    rv))

;; send the batch in one frame and keep the answer
(define %tuya_write_commit (fn "tuya_write_commit" int (list '*)))
(define (tuya_write_commit dev)
  (let* ((rv (%tuya_write_commit dev)))
    rv))

;; drop the batch
(define %tuya_write_abort (fn "tuya_write_abort" void (list '*)))
(define (tuya_write_abort dev)
  (let* ((rv (%tuya_write_abort dev)))
    *unspecified*))

;; write one bool (0 or 1)
(define %tuya_set_bool (fn "tuya_set_bool" int (list '* uint16 int)))
(define (tuya_set_bool dev dp value)
  (let* ((rv (%tuya_set_bool dev dp value)))
    rv))

;; write one integer
(define %tuya_set_int (fn "tuya_set_int" int (list '* uint16 int32)))
(define (tuya_set_int dev dp value)
  (let* ((rv (%tuya_set_int dev dp value)))
    rv))

;; write one string
(define %tuya_set_str (fn "tuya_set_str" int (list '* uint16 '*)))
(define (tuya_set_str dev dp value)
  (let* ((s-value (str->ptr value))
         (rv (%tuya_set_str dev dp s-value)))
    rv))

;; write one number, given as text
(define %tuya_set_number (fn "tuya_set_number" int (list '* uint16 '*)))
(define (tuya_set_number dev dp text)
  (let* ((s-text (str->ptr text))
         (rv (%tuya_set_number dev dp s-text)))
    rv))

;; ---- Raw frames ----

;; an encrypted frame for a command, into the caller's buffer
(define %tuya_frame_build (fn "tuya_frame_build" int (list '* int '* '* int)))
(define (tuya_frame_build dev cmd payload cap)
  (let* ((s-payload (str->ptr payload))
         (b-out (make-bytevector (max 1 cap) 0))
         (rv (%tuya_frame_build dev cmd s-payload (bytevector->pointer b-out) (max 1 cap))))
    (values rv (bv-head b-out rv))))

;; decrypt a received frame and keep its data points
(define %tuya_frame_decode (fn "tuya_frame_decode" int (list '* '* int)))
(define (tuya_frame_decode dev in)
  (let* ((rv (%tuya_frame_decode dev (bytes->ptr in) (bytevector-length in))))
    rv))

;; send bytes as they are
(define %tuya_send (fn "tuya_send" int (list '* '* int)))
(define (tuya_send dev buf)
  (let* ((rv (%tuya_send dev (bytes->ptr buf) (bytevector-length buf))))
    rv))

;; receive what bytes there are
(define %tuya_recv (fn "tuya_recv" int (list '* '* int)))
(define (tuya_recv dev cap)
  (let* ((b-buf (make-bytevector (max 1 cap) 0))
         (rv (%tuya_recv dev (bytevector->pointer b-buf) (max 1 cap))))
    (values rv (bv-head b-buf rv))))

;; receive one whole frame
(define %tuya_recv_frame (fn "tuya_recv_frame" int (list '* '* int int)))
(define (tuya_recv_frame dev cap minsize)
  (let* ((b-buf (make-bytevector (max 1 cap) 0))
         (rv (%tuya_recv_frame dev (bytevector->pointer b-buf) (max 1 cap) minsize)))
    (values rv (bv-head b-buf rv))))

;; 1 when a receive would not wait
(define %tuya_readable (fn "tuya_readable" int (list '*)))
(define (tuya_readable dev)
  (let* ((rv (%tuya_readable dev)))
    rv))

;; 1 when a send would not wait
(define %tuya_writable (fn "tuya_writable" int (list '*)))
(define (tuya_writable dev)
  (let* ((rv (%tuya_writable dev)))
    rv))

;; a function told of every frame, for debugging
(define %tuya_set_trace (fn "tuya_set_trace" void (list '* '* '*)))
(define (tuya_set_trace dev cb ctx)
  (let* ((rv (%tuya_set_trace dev cb ctx)))
    *unspecified*))

;; ---- The handshake, step by step ----

;; connect to a host and port without the handshake
(define %tuya_connect_tcp (fn "tuya_connect_tcp" int (list '* '* int)))
(define (tuya_connect_tcp dev host port)
  (let* ((s-host (str->ptr host))
         (rv (%tuya_connect_tcp dev s-host port)))
    rv))

;; send the handshake's opening frame
(define %tuya_session_begin (fn "tuya_session_begin" int (list '*)))
(define (tuya_session_begin dev)
  (let* ((rv (%tuya_session_begin dev)))
    rv))

;; check the device's answer and send the closing frame
(define %tuya_session_end (fn "tuya_session_end" int (list '* '* int)))
(define (tuya_session_end dev in)
  (let* ((rv (%tuya_session_end dev (bytes->ptr in) (bytevector-length in))))
    rv))

;; ---- Configuration files ----

;; read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
(define %tuya_conf_load (fn "tuya_conf_load" int (list '* '*)))
(define (tuya_conf_load path)
  (let* ((s-path (str->ptr path))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_conf_load s-path (bytevector->pointer o-out))))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
(define %tuya_conf_load_tinytuya (fn "tuya_conf_load_tinytuya" int (list '* '*)))
(define (tuya_conf_load_tinytuya path)
  (let* ((s-path (str->ptr path))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_conf_load_tinytuya s-path (bytevector->pointer o-out))))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; why the file was not read: the code, and the words into *out
(define %tuya_conf_error (fn "tuya_conf_error" int (list '* '*)))
(define (tuya_conf_error conf)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_conf_error conf (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the value of KEY in [TABLE], into *out
(define %tuya_conf_get (fn "tuya_conf_get" int (list '* '* '* '*)))
(define (tuya_conf_get conf table key)
  (let* ((s-table (str->ptr table))
         (s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_conf_get conf s-table s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
(define %tuya_conf_set (fn "tuya_conf_set" int (list '* '* '* '*)))
(define (tuya_conf_set path table key value)
  (let* ((s-path (str->ptr path))
         (s-table (str->ptr table))
         (s-key (str->ptr key))
         (s-value (str->ptr value))
         (rv (%tuya_conf_set s-path s-table s-key s-value)))
    rv))

;; free the handle
(define %tuya_conf_free (fn "tuya_conf_free" void (list '*)))
(define (tuya_conf_free conf)
  (let* ((rv (%tuya_conf_free conf)))
    *unspecified*))

;; ---- Models and entities ----

;; how many models there are
(define %tuya_model_count (fn "tuya_model_count" int (list)))
(define (tuya_model_count)
  (let* ((rv (%tuya_model_count)))
    rv))

;; the stem of the Ith model (0 up, in the order of the stems), into *out
(define %tuya_model_at (fn "tuya_model_at" int (list int '*)))
(define (tuya_model_at i)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_model_at i (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the stem of the Ith model that lists the product id (run-time models first), into *out
(define %tuya_model_for_product (fn "tuya_model_for_product" int (list '* int '*)))
(define (tuya_model_for_product product_id i)
  (let* ((s-product_id (str->ptr product_id))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_model_for_product s-product_id i (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a fact about the model of STEM, into *out
(define %tuya_model_info (fn "tuya_model_info" int (list '* '* '*)))
(define (tuya_model_info stem key)
  (let* ((s-stem (str->ptr stem))
         (s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_model_info s-stem s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; load the models of a .device file, or of every one in a directory, over those held: how many
(define %tuya_model_load (fn "tuya_model_load" int (list '*)))
(define (tuya_model_load path)
  (let* ((s-path (str->ptr path))
         (rv (%tuya_model_load s-path)))
    rv))

;; what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
(define %tuya_model_error (fn "tuya_model_error" int (list '*)))
(define (tuya_model_error)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_model_error (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; set a device's model, by stem or product id
(define %tuya_set_model (fn "tuya_set_model" int (list '* '*)))
(define (tuya_set_model dev stem_or_product)
  (let* ((s-stem_or_product (str->ptr stem_or_product))
         (rv (%tuya_set_model dev s-stem_or_product)))
    rv))

;; the stem of the model a product id would get on this device, into *out
(define %tuya_match_model (fn "tuya_match_model" int (list '* '* '*)))
(define (tuya_match_model dev product_id)
  (let* ((s-product_id (str->ptr product_id))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_match_model dev s-product_id (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the stem of a device's model, into *out
(define %tuya_device_model (fn "tuya_device_model" int (list '* '*)))
(define (tuya_device_model dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_device_model dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; how many entities a device's model has
(define %tuya_entity_count (fn "tuya_entity_count" int (list '*)))
(define (tuya_entity_count dev)
  (let* ((rv (%tuya_entity_count dev)))
    rv))

;; the key of the Ith entity, into *out
(define %tuya_entity_at (fn "tuya_entity_at" int (list '* int '*)))
(define (tuya_entity_at dev i)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_entity_at dev i (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a fact about an entity, into *out
(define %tuya_entity_info (fn "tuya_entity_info" int (list '* '* '* '*)))
(define (tuya_entity_info dev ent key)
  (let* ((s-ent (str->ptr ent))
         (s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_entity_info dev s-ent s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; how many properties an entity has
(define %tuya_prop_count (fn "tuya_prop_count" int (list '* '*)))
(define (tuya_prop_count dev ent)
  (let* ((s-ent (str->ptr ent))
         (rv (%tuya_prop_count dev s-ent)))
    rv))

;; the name of the Ith property of an entity, into *out
(define %tuya_prop_at (fn "tuya_prop_at" int (list '* '* int '*)))
(define (tuya_prop_at dev ent i)
  (let* ((s-ent (str->ptr ent))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_prop_at dev s-ent i (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a fact about a property, into *out
(define %tuya_prop_info (fn "tuya_prop_info" int (list '* '* '* '* '*)))
(define (tuya_prop_info dev ent prop key)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_prop_info dev s-ent s-prop s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the value of a property, into *out
(define %tuya_get (fn "tuya_get" int (list '* '* '* '*)))
(define (tuya_get dev ent prop)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_get dev s-ent s-prop (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; set a property to a value, by the rules of the model
(define %tuya_set (fn "tuya_set" int (list '* '* '* '*)))
(define (tuya_set dev ent prop value)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (s-value (str->ptr value))
         (rv (%tuya_set dev s-ent s-prop s-value)))
    rv))

;; the ID=JSON lines tuya_set would write, into *out; writes nothing
(define %tuya_set_preview (fn "tuya_set_preview" int (list '* '* '* '* '*)))
(define (tuya_set_preview dev ent prop value)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (s-value (str->ptr value))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_set_preview dev s-ent s-prop s-value (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; why the last entity call failed, into *out
(define %tuya_entity_error (fn "tuya_entity_error" int (list '* '*)))
(define (tuya_entity_error dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_entity_error dev (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; TUYA_OK when a property has a value now
(define %tuya_prop_has_value (fn "tuya_prop_has_value" int (list '* '* '*)))
(define (tuya_prop_has_value dev ent prop)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_has_value dev s-ent s-prop)))
    rv))

;; a property's value as an int (0 when it has none)
(define %tuya_prop_int (fn "tuya_prop_int" int32 (list '* '* '*)))
(define (tuya_prop_int dev ent prop)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_int dev s-ent s-prop)))
    rv))

;; a property's value as a double (0 when it has none)
(define %tuya_prop_float (fn "tuya_prop_float" double (list '* '* '*)))
(define (tuya_prop_float dev ent prop)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_float dev s-ent s-prop)))
    rv))

;; a property's value as 0 or 1 (0 when it has none)
(define %tuya_prop_bool (fn "tuya_prop_bool" int (list '* '* '*)))
(define (tuya_prop_bool dev ent prop)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_bool dev s-ent s-prop)))
    rv))

;; set a property to an int, by the rules of the model
(define %tuya_prop_set_int (fn "tuya_prop_set_int" int (list '* '* '* int32)))
(define (tuya_prop_set_int dev ent prop value)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_set_int dev s-ent s-prop value)))
    rv))

;; set a property to a double, by the rules of the model
(define %tuya_prop_set_float (fn "tuya_prop_set_float" int (list '* '* '* double)))
(define (tuya_prop_set_float dev ent prop value)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_set_float dev s-ent s-prop value)))
    rv))

;; set a property to 0 or 1, by the rules of the model
(define %tuya_prop_set_bool (fn "tuya_prop_set_bool" int (list '* '* '* int)))
(define (tuya_prop_set_bool dev ent prop value)
  (let* ((s-ent (str->ptr ent))
         (s-prop (str->ptr prop))
         (rv (%tuya_prop_set_bool dev s-ent s-prop value)))
    rv))

;; ---- Device classes ----

;; an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
(define %tuya_obj_open (fn "tuya_obj_open" int (list '* '*)))
(define (tuya_obj_open dev)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_obj_open dev (bytevector->pointer o-out))))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; free the handle
(define %tuya_obj_free (fn "tuya_obj_free" void (list '*)))
(define (tuya_obj_free o)
  (let* ((rv (%tuya_obj_free o)))
    *unspecified*))

;; obj role dp (seatuya_class(3))
(define %tuya_obj_role_dp (fn "tuya_obj_role_dp" int (list '* '*)))
(define (tuya_obj_role_dp o role)
  (let* ((s-role (str->ptr role))
         (rv (%tuya_obj_role_dp o s-role)))
    rv))

;; obj has role (seatuya_class(3))
(define %tuya_obj_has_role (fn "tuya_obj_has_role" int (list '* '*)))
(define (tuya_obj_has_role o role)
  (let* ((s-role (str->ptr role))
         (rv (%tuya_obj_has_role o s-role)))
    rv))

;; is (seatuya_class(3))
(define %tuya_is (fn "tuya_is" int (list '* '*)))
(define (tuya_is o stem)
  (let* ((s-stem (str->ptr stem))
         (rv (%tuya_is o s-stem)))
    rv))

;; obj get num (seatuya_class(3))
(define %tuya_obj_get_num (fn "tuya_obj_get_num" double (list '* '*)))
(define (tuya_obj_get_num o role)
  (let* ((s-role (str->ptr role))
         (rv (%tuya_obj_get_num o s-role)))
    rv))

;; obj get bool (seatuya_class(3))
(define %tuya_obj_get_bool (fn "tuya_obj_get_bool" int (list '* '*)))
(define (tuya_obj_get_bool o role)
  (let* ((s-role (str->ptr role))
         (rv (%tuya_obj_get_bool o s-role)))
    rv))

;; switchable on (seatuya_class(3))
(define %tuya_switchable_on (fn "tuya_switchable_on" int (list '*)))
(define (tuya_switchable_on o)
  (let* ((rv (%tuya_switchable_on o)))
    rv))

;; switchable off (seatuya_class(3))
(define %tuya_switchable_off (fn "tuya_switchable_off" int (list '*)))
(define (tuya_switchable_off o)
  (let* ((rv (%tuya_switchable_off o)))
    rv))

;; switchable toggle (seatuya_class(3))
(define %tuya_switchable_toggle (fn "tuya_switchable_toggle" int (list '*)))
(define (tuya_switchable_toggle o)
  (let* ((rv (%tuya_switchable_toggle o)))
    rv))

;; switchable is on (seatuya_class(3))
(define %tuya_switchable_is_on (fn "tuya_switchable_is_on" int (list '*)))
(define (tuya_switchable_is_on o)
  (let* ((rv (%tuya_switchable_is_on o)))
    rv))

;; dimmable set percent (seatuya_class(3))
(define %tuya_dimmable_set_percent (fn "tuya_dimmable_set_percent" int (list '* int)))
(define (tuya_dimmable_set_percent o pct)
  (let* ((rv (%tuya_dimmable_set_percent o pct)))
    rv))

;; dimmable get percent (seatuya_class(3))
(define %tuya_dimmable_get_percent (fn "tuya_dimmable_get_percent" int (list '*)))
(define (tuya_dimmable_get_percent o)
  (let* ((rv (%tuya_dimmable_get_percent o)))
    rv))

;; mode set (seatuya_class(3))
(define %tuya_mode_set (fn "tuya_mode_set" int (list '* '* '*)))
(define (tuya_mode_set o role mode)
  (let* ((s-role (str->ptr role))
         (s-mode (str->ptr mode))
         (rv (%tuya_mode_set o s-role s-mode)))
    rv))

;; climate set temp (seatuya_class(3))
(define %tuya_climate_set_temp (fn "tuya_climate_set_temp" int (list '* double)))
(define (tuya_climate_set_temp o celsius)
  (let* ((rv (%tuya_climate_set_temp o celsius)))
    rv))

;; climate get temp (seatuya_class(3))
(define %tuya_climate_get_temp (fn "tuya_climate_get_temp" double (list '*)))
(define (tuya_climate_get_temp o)
  (let* ((rv (%tuya_climate_get_temp o)))
    rv))

;; climate set mode (seatuya_class(3))
(define %tuya_climate_set_mode (fn "tuya_climate_set_mode" int (list '* '*)))
(define (tuya_climate_set_mode o mode)
  (let* ((s-mode (str->ptr mode))
         (rv (%tuya_climate_set_mode o s-mode)))
    rv))

;; climate set preset (seatuya_class(3))
(define %tuya_climate_set_preset (fn "tuya_climate_set_preset" int (list '* '*)))
(define (tuya_climate_set_preset o preset)
  (let* ((s-preset (str->ptr preset))
         (rv (%tuya_climate_set_preset o s-preset)))
    rv))

;; bulb on (seatuya_class(3))
(define %tuya_bulb_on (fn "tuya_bulb_on" int (list '*)))
(define (tuya_bulb_on o)
  (let* ((rv (%tuya_bulb_on o)))
    rv))

;; bulb off (seatuya_class(3))
(define %tuya_bulb_off (fn "tuya_bulb_off" int (list '*)))
(define (tuya_bulb_off o)
  (let* ((rv (%tuya_bulb_off o)))
    rv))

;; bulb set brightness (seatuya_class(3))
(define %tuya_bulb_set_brightness (fn "tuya_bulb_set_brightness" int (list '* int)))
(define (tuya_bulb_set_brightness o pct)
  (let* ((rv (%tuya_bulb_set_brightness o pct)))
    rv))

;; bulb set color temp (seatuya_class(3))
(define %tuya_bulb_set_color_temp (fn "tuya_bulb_set_color_temp" int (list '* int)))
(define (tuya_bulb_set_color_temp o pct)
  (let* ((rv (%tuya_bulb_set_color_temp o pct)))
    rv))

;; outlet on (seatuya_class(3))
(define %tuya_outlet_on (fn "tuya_outlet_on" int (list '*)))
(define (tuya_outlet_on o)
  (let* ((rv (%tuya_outlet_on o)))
    rv))

;; outlet off (seatuya_class(3))
(define %tuya_outlet_off (fn "tuya_outlet_off" int (list '*)))
(define (tuya_outlet_off o)
  (let* ((rv (%tuya_outlet_off o)))
    rv))

;; outlet power w (seatuya_class(3))
(define %tuya_outlet_power_w (fn "tuya_outlet_power_w" double (list '*)))
(define (tuya_outlet_power_w o)
  (let* ((rv (%tuya_outlet_power_w o)))
    rv))

;; outlet energy kwh (seatuya_class(3))
(define %tuya_outlet_energy_kwh (fn "tuya_outlet_energy_kwh" double (list '*)))
(define (tuya_outlet_energy_kwh o)
  (let* ((rv (%tuya_outlet_energy_kwh o)))
    rv))

;; cover open (seatuya_class(3))
(define %tuya_cover_open (fn "tuya_cover_open" int (list '*)))
(define (tuya_cover_open o)
  (let* ((rv (%tuya_cover_open o)))
    rv))

;; cover close (seatuya_class(3))
(define %tuya_cover_close (fn "tuya_cover_close" int (list '*)))
(define (tuya_cover_close o)
  (let* ((rv (%tuya_cover_close o)))
    rv))

;; cover stop (seatuya_class(3))
(define %tuya_cover_stop (fn "tuya_cover_stop" int (list '*)))
(define (tuya_cover_stop o)
  (let* ((rv (%tuya_cover_stop o)))
    rv))

;; cover set position (seatuya_class(3))
(define %tuya_cover_set_position (fn "tuya_cover_set_position" int (list '* int)))
(define (tuya_cover_set_position o pct)
  (let* ((rv (%tuya_cover_set_position o pct)))
    rv))

;; cover get position (seatuya_class(3))
(define %tuya_cover_get_position (fn "tuya_cover_get_position" int (list '*)))
(define (tuya_cover_get_position o)
  (let* ((rv (%tuya_cover_get_position o)))
    rv))

;; fan on (seatuya_class(3))
(define %tuya_fan_on (fn "tuya_fan_on" int (list '*)))
(define (tuya_fan_on o)
  (let* ((rv (%tuya_fan_on o)))
    rv))

;; fan off (seatuya_class(3))
(define %tuya_fan_off (fn "tuya_fan_off" int (list '*)))
(define (tuya_fan_off o)
  (let* ((rv (%tuya_fan_off o)))
    rv))

;; fan set speed (seatuya_class(3))
(define %tuya_fan_set_speed (fn "tuya_fan_set_speed" int (list '* int)))
(define (tuya_fan_set_speed o pct)
  (let* ((rv (%tuya_fan_set_speed o pct)))
    rv))

;; fan set preset (seatuya_class(3))
(define %tuya_fan_set_preset (fn "tuya_fan_set_preset" int (list '* '*)))
(define (tuya_fan_set_preset o preset)
  (let* ((s-preset (str->ptr preset))
         (rv (%tuya_fan_set_preset o s-preset)))
    rv))

;; humidifier on (seatuya_class(3))
(define %tuya_humidifier_on (fn "tuya_humidifier_on" int (list '*)))
(define (tuya_humidifier_on o)
  (let* ((rv (%tuya_humidifier_on o)))
    rv))

;; humidifier off (seatuya_class(3))
(define %tuya_humidifier_off (fn "tuya_humidifier_off" int (list '*)))
(define (tuya_humidifier_off o)
  (let* ((rv (%tuya_humidifier_off o)))
    rv))

;; humidifier set target (seatuya_class(3))
(define %tuya_humidifier_set_target (fn "tuya_humidifier_set_target" int (list '* int)))
(define (tuya_humidifier_set_target o rh)
  (let* ((rv (%tuya_humidifier_set_target o rh)))
    rv))

;; humidifier set mode (seatuya_class(3))
(define %tuya_humidifier_set_mode (fn "tuya_humidifier_set_mode" int (list '* '*)))
(define (tuya_humidifier_set_mode o mode)
  (let* ((s-mode (str->ptr mode))
         (rv (%tuya_humidifier_set_mode o s-mode)))
    rv))

;; vacuum start (seatuya_class(3))
(define %tuya_vacuum_start (fn "tuya_vacuum_start" int (list '*)))
(define (tuya_vacuum_start o)
  (let* ((rv (%tuya_vacuum_start o)))
    rv))

;; vacuum stop (seatuya_class(3))
(define %tuya_vacuum_stop (fn "tuya_vacuum_stop" int (list '*)))
(define (tuya_vacuum_stop o)
  (let* ((rv (%tuya_vacuum_stop o)))
    rv))

;; vacuum return to base (seatuya_class(3))
(define %tuya_vacuum_return_to_base (fn "tuya_vacuum_return_to_base" int (list '*)))
(define (tuya_vacuum_return_to_base o)
  (let* ((rv (%tuya_vacuum_return_to_base o)))
    rv))

;; lock unlock (seatuya_class(3))
(define %tuya_lock_unlock (fn "tuya_lock_unlock" int (list '*)))
(define (tuya_lock_unlock o)
  (let* ((rv (%tuya_lock_unlock o)))
    rv))

;; lock is locked (seatuya_class(3))
(define %tuya_lock_is_locked (fn "tuya_lock_is_locked" int (list '*)))
(define (tuya_lock_is_locked o)
  (let* ((rv (%tuya_lock_is_locked o)))
    rv))

;; water heater on (seatuya_class(3))
(define %tuya_water_heater_on (fn "tuya_water_heater_on" int (list '*)))
(define (tuya_water_heater_on o)
  (let* ((rv (%tuya_water_heater_on o)))
    rv))

;; water heater off (seatuya_class(3))
(define %tuya_water_heater_off (fn "tuya_water_heater_off" int (list '*)))
(define (tuya_water_heater_off o)
  (let* ((rv (%tuya_water_heater_off o)))
    rv))

;; water heater set temp (seatuya_class(3))
(define %tuya_water_heater_set_temp (fn "tuya_water_heater_set_temp" int (list '* double)))
(define (tuya_water_heater_set_temp o celsius)
  (let* ((rv (%tuya_water_heater_set_temp o celsius)))
    rv))

;; water heater get temp (seatuya_class(3))
(define %tuya_water_heater_get_temp (fn "tuya_water_heater_get_temp" double (list '*)))
(define (tuya_water_heater_get_temp o)
  (let* ((rv (%tuya_water_heater_get_temp o)))
    rv))

;; valve open (seatuya_class(3))
(define %tuya_valve_open (fn "tuya_valve_open" int (list '*)))
(define (tuya_valve_open o)
  (let* ((rv (%tuya_valve_open o)))
    rv))

;; valve close (seatuya_class(3))
(define %tuya_valve_close (fn "tuya_valve_close" int (list '*)))
(define (tuya_valve_close o)
  (let* ((rv (%tuya_valve_close o)))
    rv))

;; siren on (seatuya_class(3))
(define %tuya_siren_on (fn "tuya_siren_on" int (list '*)))
(define (tuya_siren_on o)
  (let* ((rv (%tuya_siren_on o)))
    rv))

;; siren off (seatuya_class(3))
(define %tuya_siren_off (fn "tuya_siren_off" int (list '*)))
(define (tuya_siren_off o)
  (let* ((rv (%tuya_siren_off o)))
    rv))

;; siren set volume (seatuya_class(3))
(define %tuya_siren_set_volume (fn "tuya_siren_set_volume" int (list '* int)))
(define (tuya_siren_set_volume o pct)
  (let* ((rv (%tuya_siren_set_volume o pct)))
    rv))

;; siren set tone (seatuya_class(3))
(define %tuya_siren_set_tone (fn "tuya_siren_set_tone" int (list '* '*)))
(define (tuya_siren_set_tone o tone)
  (let* ((s-tone (str->ptr tone))
         (rv (%tuya_siren_set_tone o s-tone)))
    rv))

;; ---- The Tuya cloud ----

;; a client of the Tuya cloud's OpenAPI, a handle into *out
(define %tuya_cloud_new (fn "tuya_cloud_new" int (list '* '* '* '*)))
(define (tuya_cloud_new region key secret)
  (let* ((s-region (str->ptr region))
         (s-key (str->ptr key))
         (s-secret (str->ptr secret))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_new s-region s-key s-secret (bytevector->pointer o-out))))
    (values rv (dereference-pointer (bytevector->pointer o-out)))))

;; free the handle
(define %tuya_cloud_free (fn "tuya_cloud_free" void (list '*)))
(define (tuya_cloud_free c)
  (let* ((rv (%tuya_cloud_free c)))
    *unspecified*))

;; use the HTTPS transport of libseatuya_cloud
(define %tuya_cloud_use_https (fn "tuya_cloud_use_https" int (list '*)))
(define (tuya_cloud_use_https c)
  (let* ((rv (%tuya_cloud_use_https c)))
    rv))

;; a signed call of the OpenAPI, the result as JSON into *out
(define %tuya_cloud_call (fn "tuya_cloud_call" int (list '* '* '* '* '*)))
(define (tuya_cloud_call c method path body)
  (let* ((s-method (str->ptr method))
         (s-path (str->ptr path))
         (s-body (str->ptr body))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_call c s-method s-path s-body (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a fact of a device (local_key, name, ...) into *out
(define %tuya_cloud_device_info (fn "tuya_cloud_device_info" int (list '* '* '* '*)))
(define (tuya_cloud_device_info c device_id key)
  (let* ((s-device_id (str->ptr device_id))
         (s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_device_info c s-device_id s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the devices of the account of a device: how many, or a negative code
(define %tuya_cloud_devices (fn "tuya_cloud_devices" int (list '* '*)))
(define (tuya_cloud_devices c device_id)
  (let* ((s-device_id (str->ptr device_id))
         (rv (%tuya_cloud_devices c s-device_id)))
    rv))

;; a fact of the I-th device listed by tuya_cloud_devices into *out
(define %tuya_cloud_device_at (fn "tuya_cloud_device_at" int (list '* int '* '*)))
(define (tuya_cloud_device_at c i key)
  (let* ((s-key (str->ptr key))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_device_at c i s-key (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a device's thing model, as JSON text into *out
(define %tuya_cloud_thing_model (fn "tuya_cloud_thing_model" int (list '* '* '*)))
(define (tuya_cloud_thing_model c device_id)
  (let* ((s-device_id (str->ptr device_id))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_thing_model c s-device_id (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; a thing model to the text of a .device file into *out
(define %tuya_thing2dev (fn "tuya_thing2dev" int (list '* '* '* '* '*)))
(define (tuya_thing2dev c model_json product_id product_name)
  (let* ((s-model_json (str->ptr model_json))
         (s-product_id (str->ptr product_id))
         (s-product_name (str->ptr product_name))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_thing2dev c s-model_json s-product_id s-product_name (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; why the last call failed: the code, and the words into *out
(define %tuya_cloud_error (fn "tuya_cloud_error" int (list '* '*)))
(define (tuya_cloud_error c)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_cloud_error c (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; make the report of a device product, the text of its .device into *out
(define %tuya_report_make (fn "tuya_report_make" int (list '* '* '*)))
(define (tuya_report_make c device_id)
  (let* ((s-device_id (str->ptr device_id))
         (o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_report_make c s-device_id (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; write the report made where tuya_model_load finds it, the path into *out
(define %tuya_report_install (fn "tuya_report_install" int (list '* '*)))
(define (tuya_report_install c)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_report_install c (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))

;; the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
(define %tuya_report_state (fn "tuya_report_state" int (list '* '*)))
(define (tuya_report_state c product_id)
  (let* ((s-product_id (str->ptr product_id))
         (rv (%tuya_report_state c s-product_id)))
    rv))

;; record the user's answer (1 yes, 0 no) for the report last made
(define %tuya_report_answer (fn "tuya_report_answer" int (list '* int)))
(define (tuya_report_answer c yes)
  (let* ((rv (%tuya_report_answer c yes)))
    rv))

;; send the kept report of a product after a yes
(define %tuya_report_send (fn "tuya_report_send" int (list '* '*)))
(define (tuya_report_send c product_id)
  (let* ((s-product_id (str->ptr product_id))
         (rv (%tuya_report_send c s-product_id)))
    rv))

;; the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
(define %tuya_report_set_url (fn "tuya_report_set_url" int (list '* '*)))
(define (tuya_report_set_url c url)
  (let* ((s-url (str->ptr url))
         (rv (%tuya_report_set_url c s-url)))
    rv))

;; the address reports go to, into *out (empty when there is none)
(define %tuya_report_url (fn "tuya_report_url" int (list '* '*)))
(define (tuya_report_url c)
  (let* ((o-out (make-bytevector (sizeof '*) 0))
         (rv (%tuya_report_url c (bytevector->pointer o-out))))
    (values rv (or (ptr->str (dereference-pointer (bytevector->pointer o-out))) ""))))
