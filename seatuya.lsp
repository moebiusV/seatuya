; seatuya.lsp -- newLISP module for the seatuya Tuya device library
;
; Usage:
;   (load "seatuya.lsp")
;   (setq dev (tuya:create "3.3"))
;   (tuya:set-credentials dev "device-id" "local-key")
;   (tuya:connect dev "192.168.1.50")
;   (tuya:set-value dev 1 true)
;   (tuya:destroy dev)

(context 'tuya)

;; ---- library path ----

(constant 'LIB (or (env "SEATUYA_LIB")
                   (if (= ostype "OSX") "libseatuya.dylib"
                       (= ostype "Windows") "seatuya.dll"
                       "libseatuya.so")))

;; ---- raw imports ----
;; Untyped, a call's result is the whole 64-bit register: right for
;; pointers, but a C int of -1 reads as 4294967295.  The calls that return
;; an int that may be negative are imported with their C types.

(import LIB "tuya_version")
(import LIB "tuya_create")
(import LIB "tuya_alloc")
(import LIB "tuya_destroy")
(import LIB "tuya_set_credentials" "int" "void*" "char*" "char*")
(import LIB "tuya_get_device_id")
(import LIB "tuya_get_local_key")
(import LIB "tuya_get_ip")
(import LIB "tuya_connect")
(import LIB "tuya_disconnect")
(import LIB "tuya_is_connected")
(import LIB "tuya_reconnect")
(import LIB "tuya_set_retry_limit")
(import LIB "tuya_set_retry_delay")
(import LIB "tuya_get_retry_limit")
(import LIB "tuya_get_retry_delay")
(import LIB "tuya_negotiate_session")
(import LIB "tuya_negotiate_session_start")
(import LIB "tuya_negotiate_session_finalize")
(import LIB "tuya_get_protocol")
(import LIB "tuya_get_session_state")
(import LIB "tuya_get_socket_state")
(import LIB "tuya_get_last_error")
(import LIB "tuya_set_async_mode")
(import LIB "tuya_is_socket_readable")
(import LIB "tuya_is_socket_writable")
(import LIB "tuya_set_session_ready")
(import LIB "tuya_build_message" "int" "void*" "void*" "int" "char*" "char*")
(import LIB "tuya_decode_message")
(import LIB "tuya_generate_payload")
(import LIB "tuya_send" "int" "void*" "void*" "int")
(import LIB "tuya_receive" "int" "void*" "void*" "int" "int")
(import LIB "tuya_set_value_bool")
(import LIB "tuya_set_value_int")
(import LIB "tuya_set_value_string")
(import LIB "tuya_set_value_float")
(import LIB "tuya_turn_on")
(import LIB "tuya_turn_off")
(import LIB "tuya_status")
(import LIB "tuya_heartbeat")
(import LIB "tuya_free_string")
(import LIB "tuya_conf_load")
(import LIB "tuya_conf_load_tinytuya")
(import LIB "tuya_conf_error")
(import LIB "tuya_conf_get")
(import LIB "tuya_conf_free")

;; the calls that came in with 0.2.0, imported with their C types: they
;; return int status codes that are negative on failure, which an untyped
;; import would read as large positive numbers.  A string that may be NULL
;; is imported as void* (a typed char* NULL is an error in newLISP) and
;; read with str-or-nil.
(import LIB "tuya_abi_version" "int")
(import LIB "tuya_errstr" "char*" "int")
(import LIB "tuya_errno" "int" "void*")
(import LIB "tuya_protocol_parse" "int" "char*" "void*")
(import LIB "tuya_protocol_name" "void*" "int")
(import LIB "tuya_new" "int" "void*" "int")
(import LIB "tuya_open" "int" "void*" "char*" "char*" "char*" "int")
(import LIB "tuya_free" "void" "void*")
(import LIB "tuya_set_protocol" "int" "void*" "int")
(import LIB "tuya_device_id" "void*" "void*")
(import LIB "tuya_local_key" "void*" "void*")
(import LIB "tuya_host" "void*" "void*")
(import LIB "tuya_protocol" "int" "void*")
(import LIB "tuya_session" "int" "void*")
(import LIB "tuya_socket" "int" "void*")
(import LIB "tuya_connect_port" "int" "void*" "char*" "int")
(import LIB "tuya_connect_resume" "int" "void*")
(import LIB "tuya_reconnect_rc" "int" "void*")
(import LIB "tuya_fd" "long" "void*")
(import LIB "tuya_set_timeout" "int" "void*" "int")
(import LIB "tuya_set_retry" "int" "void*" "int" "int")
(import LIB "tuya_timeout" "int" "void*")
(import LIB "tuya_retry_limit" "int" "void*")
(import LIB "tuya_retry_delay" "int" "void*")
(import LIB "tuya_set_nonblocking" "int" "void*" "int")
(import LIB "tuya_set_poll_dps" "int" "void*" "void*" "int")
(import LIB "tuya_refresh" "int" "void*")
(import LIB "tuya_ping" "int" "void*")
(import LIB "tuya_dp_count" "int" "void*")
(import LIB "tuya_dp_index" "int" "void*" "unsigned short int")
(import LIB "tuya_dp_id_at" "unsigned short int" "void*" "int")
(import LIB "tuya_dp_type_at" "int" "void*" "int")
(import LIB "tuya_dp_int_at" "int" "void*" "int")
(import LIB "tuya_dp_str_at" "void*" "void*" "int")
(import LIB "tuya_status_json" "void*" "void*")
(import LIB "tuya_write_begin" "int" "void*")
(import LIB "tuya_write_bool" "int" "void*" "unsigned short int" "int")
(import LIB "tuya_write_int" "int" "void*" "unsigned short int" "int")
(import LIB "tuya_write_str" "int" "void*" "unsigned short int" "char*")
(import LIB "tuya_write_double" "int" "void*" "unsigned short int" "double")
(import LIB "tuya_write_commit" "int" "void*")
(import LIB "tuya_write_abort" "void" "void*")
(import LIB "tuya_set_bool" "int" "void*" "unsigned short int" "int")
(import LIB "tuya_set_int" "int" "void*" "unsigned short int" "int")
(import LIB "tuya_set_str" "int" "void*" "unsigned short int" "char*")
(import LIB "tuya_set_double" "int" "void*" "unsigned short int" "double")
(import LIB "tuya_frame_build" "int" "void*" "int" "void*" "void*" "int")
(import LIB "tuya_frame_decode" "int" "void*" "void*" "int")
(import LIB "tuya_send_raw" "int" "void*" "void*" "int")
(import LIB "tuya_recv_raw" "int" "void*" "void*" "int")
(import LIB "tuya_recv_frame" "int" "void*" "void*" "int" "int")
(import LIB "tuya_readable" "int" "void*")
(import LIB "tuya_writable" "int" "void*")
(import LIB "tuya_set_trace" "void" "void*" "void*" "void*")
(import LIB "tuya_connect_tcp" "int" "void*" "char*" "int")
(import LIB "tuya_session_begin" "int" "void*")
(import LIB "tuya_session_end" "int" "void*" "void*" "int")

;; ---- constants: command types ----

(constant 'CMD_UDP                       0)
(constant 'CMD_AP_CONFIG                 1)
(constant 'CMD_ACTIVE                    2)
(constant 'CMD_BIND                      3)
(constant 'CMD_RENAME_GW                 4)
(constant 'CMD_RENAME_DEVICE             5)
(constant 'CMD_UNBIND                    6)
(constant 'CMD_CONTROL                   7)
(constant 'CMD_STATUS                    8)
(constant 'CMD_HEART_BEAT                9)
(constant 'CMD_DP_QUERY                  10)
(constant 'CMD_QUERY_WIFI                11)
(constant 'CMD_TOKEN_BIND                12)
(constant 'CMD_CONTROL_NEW               13)
(constant 'CMD_ENABLE_WIFI               14)
(constant 'CMD_DP_QUERY_NEW              16)
(constant 'CMD_SCENE_EXECUTE             17)
(constant 'CMD_UPDATEDPS                 18)
(constant 'CMD_UDP_NEW                   19)
(constant 'CMD_AP_CONFIG_NEW             20)
(constant 'CMD_GET_LOCAL_TIME            28)
(constant 'CMD_WEATHER_OPEN              32)
(constant 'CMD_WEATHER_DATA              33)
(constant 'CMD_STATE_UPLOAD_SYN          34)
(constant 'CMD_STATE_UPLOAD_SYN_RECV     35)
(constant 'CMD_HEART_BEAT_STOP           37)
(constant 'CMD_STREAM_TRANS              38)
(constant 'CMD_GET_WIFI_STATUS           43)
(constant 'CMD_WIFI_CONNECT_TEST         44)
(constant 'CMD_GET_MAC                   45)
(constant 'CMD_GET_IR_STATUS             46)
(constant 'CMD_IR_TX_RX_TEST             47)
(constant 'CMD_LAN_GW_ACTIVE            240)
(constant 'CMD_LAN_SUB_DEV_REQUEST      241)
(constant 'CMD_LAN_DELETE_SUB_DEV        242)
(constant 'CMD_LAN_REPORT_SUB_DEV       243)
(constant 'CMD_LAN_SCENE                 244)
(constant 'CMD_LAN_PUBLISH_CLOUD_CONFIG  245)
(constant 'CMD_LAN_PUBLISH_APP_CONFIG    246)
(constant 'CMD_LAN_EXPORT_APP_CONFIG     247)
(constant 'CMD_LAN_PUBLISH_SCENE_PANEL   248)
(constant 'CMD_LAN_REMOVE_GW             249)
(constant 'CMD_LAN_CHECK_GW_UPDATE       250)
(constant 'CMD_LAN_GW_UPDATE             251)
(constant 'CMD_LAN_SET_GW_CHANNEL        252)

;; ---- constants: protocol versions ----

(constant 'PROTO_V31  0)
(constant 'PROTO_V33  1)
(constant 'PROTO_V34  2)
(constant 'PROTO_V35  3)

;; ---- constants: session state ----

(constant 'SESSION_INVALID      0)
(constant 'SESSION_STARTING     1)
(constant 'SESSION_FINALIZING   2)
(constant 'SESSION_ESTABLISHED  3)

;; ---- constants: socket state ----

(constant 'SOCK_NO_SUCH_HOST  0)
(constant 'SOCK_NO_SOCK_AVAIL 1)
(constant 'SOCK_FAILED        2)
(constant 'SOCK_DISCONNECTED  3)
(constant 'SOCK_CONNECTING    4)
(constant 'SOCK_CONNECTED     5)
(constant 'SOCK_READY         6)
(constant 'SOCK_RECEIVING     7)

;; ---- constants: misc ----

(constant 'MAX_FRAME 4096)   ; TUYA_MAX_FRAME: no frame is longer

(constant 'DEFAULT_PORT   6668)
(constant 'BUFSIZE        1024)

;; ---- constants: status codes (enum tuya_err), the 0.2.0 calls' results ----

(constant 'OK                0)
(constant 'ERR_INVAL        -1)
(constant 'ERR_NOMEM        -2)
(constant 'ERR_STATE        -3)
(constant 'ERR_RESOLVE      -4)
(constant 'ERR_CONNECT      -5)
(constant 'ERR_TIMEOUT      -6)
(constant 'ERR_IO           -7)
(constant 'ERR_PROTOCOL     -8)
(constant 'ERR_CRYPTO       -9)
(constant 'ERR_SESSION     -10)
(constant 'ERR_DEVICE      -11)
(constant 'ERR_NOSPACE     -12)
(constant 'ERR_AGAIN       -13)

;; ---- constants: the kinds of a data point's value (enum tuya_value_type) ----

(constant 'VAL_NONE   0)
(constant 'VAL_BOOL   1)
(constant 'VAL_INT    2)
(constant 'VAL_STR    3)
(constant 'VAL_JSON   4)
(constant 'VAL_NUMBER 5)

;; ---- helper: convert a C bool to newLISP true/nil ----
;; A C bool comes back in the low byte of the register; the bits above it
;; are whatever the callee left there (on x86-64, a false from the C
;; library read as -256 without the mask), so only the low byte is read.

(define (bool? n) (if (!= (& n 0xff) 0) true nil))

;; ---- helper: extract malloc'd C string, free original ----

(define (consume-cstr ptr)
  (if (!= ptr 0)
    (let (str (get-string ptr))
      (tuya_free_string ptr)
      str)
    nil))

;; ---- wrapper functions ----

(define (version)
  (get-string (tuya_version)))

(define (create device-id host local-key ver)
  "Create handle, store credentials, connect, and negotiate session.
   Returns handle or nil on failure."
  (let (ptr (tuya_create device-id host local-key ver))
    (if (!= ptr 0) ptr nil)))

(define (alloc ver)
  "Allocate handle without connecting (for incremental setup)."
  (let (ptr (tuya_alloc ver))
    (if (!= ptr 0) ptr nil)))

(define (tuya:destroy dev)
  (tuya_destroy dev))

(define (set-credentials dev device-id local-key)
  (tuya_set_credentials dev device-id local-key))

(define (get-device-id dev)
  (let (ptr (tuya_get_device_id dev))
    (if (!= ptr 0) (get-string ptr) nil)))

(define (get-local-key dev)
  (let (ptr (tuya_get_local_key dev))
    (if (!= ptr 0) (get-string ptr) nil)))

(define (get-ip dev)
  (let (ptr (tuya_get_ip dev))
    (if (!= ptr 0) (get-string ptr) nil)))

(define (connect dev hostname)
  (bool? (tuya_connect dev hostname)))

(define (disconnect dev)
  (tuya_disconnect dev))

(define (is-connected dev)
  (bool? (tuya_is_connected dev)))

(define (reconnect dev)
  (bool? (tuya_reconnect dev)))

(define (set-retry-limit dev limit)
  (tuya_set_retry_limit dev limit))

(define (set-retry-delay dev delay-ms)
  (tuya_set_retry_delay dev delay-ms))

(define (get-retry-limit dev)
  (tuya_get_retry_limit dev))

(define (get-retry-delay dev)
  (tuya_get_retry_delay dev))

(define (negotiate-session dev local-key)
  (bool? (tuya_negotiate_session dev local-key)))

(define (negotiate-session-start dev local-key)
  (bool? (tuya_negotiate_session_start dev local-key)))

(define (negotiate-session-finalize dev buf local-key)
  (bool? (tuya_negotiate_session_finalize dev buf (length buf) local-key)))

(define (get-protocol dev)
  (tuya_get_protocol dev))

(define (get-session-state dev)
  (tuya_get_session_state dev))

(define (get-socket-state dev)
  (tuya_get_socket_state dev))

(define (get-last-error dev)
  (tuya_get_last_error dev))

(define (set-async-mode dev flag)
  (tuya_set_async_mode dev (if flag 1 0)))

(define (is-socket-readable dev)
  (bool? (tuya_is_socket_readable dev)))

(define (is-socket-writable dev)
  (bool? (tuya_is_socket_writable dev)))

(define (set-session-ready dev)
  (bool? (tuya_set_session_ready dev)))

;; ---- low-level message functions (still available for advanced use) ----

(define (build-message dev cmd payload key)
  (letn (buf (dup "\000" BUFSIZE)
         n   (tuya_build_message dev buf cmd payload key))
    (if (> n 0) (slice buf 0 n) nil)))

(define (decode-message dev buf key)
  (consume-cstr (tuya_decode_message dev buf (length buf) key)))

(define (generate-payload dev cmd device-id datapoints)
  (consume-cstr (tuya_generate_payload dev cmd device-id (or datapoints ""))))

(define (tuya:send dev buf)
  (tuya_send dev buf (length buf)))

(define (tuya:receive dev (maxsize BUFSIZE) (minsize 0))
  (letn (buf (dup "\000" maxsize)
         n   (tuya_receive dev buf maxsize minsize))
    (if (> n 0) (slice buf 0 n) nil)))

;; ---- high-level convenience functions ----

(define (set-value dev dp value)
  "Set a single data point on the device.  Value type is auto-detected.
   Returns decoded JSON response or nil."
  (consume-cstr
    (cond
      ((= value true)  (tuya_set_value_bool dev dp 1))
      ((= value nil)   (tuya_set_value_bool dev dp 0))
      ((string? value) (tuya_set_value_string dev dp value))
      ((float? value)  (tuya_set_value_float dev dp (float value)))
      (true            (tuya_set_value_int dev dp (int value))))))

(define (turn-on dev (switch-dp 1))
  "Turn on a switch data point."
  (consume-cstr (tuya_turn_on dev switch-dp)))

(define (turn-off dev (switch-dp 1))
  "Turn off a switch data point."
  (consume-cstr (tuya_turn_off dev switch-dp)))

(define (status dev)
  "Query all data points from the device."
  (consume-cstr (tuya_status dev)))

(define (heartbeat dev)
  "Send a heartbeat to the device."
  (consume-cstr (tuya_heartbeat dev)))

;; ---- status codes ----

(define (abi-version)
  "The ABI generation: raised only when a symbol changes meaning or goes."
  (tuya_abi_version))

(define (errstr code)
  "The words for a status code (OK, ERR_*), e.g. \"timed out\"."
  (get-string (tuya_errstr code)))

(define (tuya:errno dev)
  "The status code of the handle's last failing call; OK when it succeeded."
  (tuya_errno dev))

;; ---- the 0.2.0 calls: handles and connections ----
;; A call that can fail returns its status code: OK (0) or an ERR_*.  A
;; string the library gives belongs to the handle, and is copied here.

(define (str-or-nil ptr) (if (!= ptr 0) (get-string ptr) nil))

(define (protocol-parse name)
  "The protocol for \"3.1\" to \"3.5\" (PROTO_V31 ...), or nil."
  (let (cell (dup "\000" 4))
    (if (= (tuya_protocol_parse name cell) OK) (first (unpack "ld" cell)) nil)))

(define (protocol-name p)
  "The name of a protocol, \"3.3\", or nil."
  (str-or-nil (tuya_protocol_name p)))

(define (proto-of version)
  (if (string? version) (protocol-parse version) version))

(define (handle-out f)
  "Call F with the address of a pointer cell; the handle it set, or nil.
   (The address, not the string: newLISP passes a string to F by value.)"
  (let (cell (dup "\000" 8))
    (if (= (f (address cell)) OK) (first (unpack "Lu" cell)) nil)))

(define (tuya:new version)
  "A new handle, not connected, for VERSION (\"3.3\" or PROTO_V33); nil when refused."
  (let (p (proto-of version))
    (and p (handle-out (fn (cell) (tuya_new cell p))))))

(define (tuya:open device-id host local-key version)
  "A new handle, its credentials set, connected and negotiated; nil on failure."
  (let (p (proto-of version))
    (and p (handle-out (fn (cell) (tuya_open cell device-id host local-key p))))))

(define (tuya:free dev)
  "Disconnect and free a handle."
  (tuya_free dev))

(define (set-protocol dev version) (tuya_set_protocol dev (or (proto-of version) -1)))
(define (device-id dev) (str-or-nil (tuya_device_id dev)))
(define (local-key dev) (str-or-nil (tuya_local_key dev)))
(define (host dev) (str-or-nil (tuya_host dev)))
(define (protocol dev) (tuya_protocol dev))
(define (session dev) (tuya_session dev))
(define (socket dev) (tuya_socket dev))

(define (connect-port dev host (port 0))
  "Connect to HOST and PORT (6668 when 0) and negotiate; a status code."
  (tuya_connect_port dev host port))

(define (connect-resume dev) (tuya_connect_resume dev))
(define (reconnect-rc dev) (tuya_reconnect_rc dev))
(define (fd dev) (tuya_fd dev))
(define (set-timeout dev ms) (tuya_set_timeout dev ms))
(define (set-retry dev limit delay-ms) (tuya_set_retry dev limit delay-ms))
(define (timeout dev) (tuya_timeout dev))
(define (retry-limit dev) (tuya_retry_limit dev))
(define (retry-delay dev) (tuya_retry_delay dev))
(define (set-nonblocking dev flag) (tuya_set_nonblocking dev (if flag 1 0)))

(define (set-poll-dps dev ids)
  "The data points a device22 status query asks for, a list of ids; () clears them."
  (if ids
    (tuya_set_poll_dps dev (pack (dup "u" (length ids)) ids) (length ids))
    (tuya_set_poll_dps dev 0 0)))

;; ---- the 0.2.0 calls: data points ----

(define (refresh dev)
  "Ask the device for its data points and keep them on the handle; a status code."
  (tuya_refresh dev))

(define (ping dev)
  "A heartbeat; a status code."
  (tuya_ping dev))

(define (dp-count dev) (tuya_dp_count dev))
(define (dp-index dev id) (tuya_dp_index dev id))
(define (dp-id-at dev i) (tuya_dp_id_at dev i))
(define (dp-type-at dev i) (tuya_dp_type_at dev i))
(define (dp-int-at dev i) (tuya_dp_int_at dev i))
(define (dp-str-at dev i) (str-or-nil (tuya_dp_str_at dev i)))
(define (status-json dev) (str-or-nil (tuya_status_json dev)))

(define (dp-value dev i)
  "The value at position I in its newLISP type: true/nil, an integer, a
   string, a float (VAL_NUMBER), JSON text (VAL_JSON), or nil."
  (case (tuya_dp_type_at dev i)
    (1 (!= (tuya_dp_int_at dev i) 0))
    (2 (tuya_dp_int_at dev i))
    (3 (dp-str-at dev i))
    (4 (dp-str-at dev i))
    (5 (float (dp-str-at dev i)))
    (true nil)))

(define (dps dev)
  "The data points the handle holds, as ((id value) ...); see dp-value."
  (map (fn (i) (list (tuya_dp_id_at dev i) (dp-value dev i)))
       (sequence 0 (- (tuya_dp_count dev) 1))))

(define (dp dev id)
  "The value of data point ID (see dp-value), or nil when absent."
  (let (i (tuya_dp_index dev id))
    (if (>= i 0) (dp-value dev i) nil)))

;; ---- the 0.2.0 calls: writing data points ----

(define (write-begin dev) (tuya_write_begin dev))
(define (write-bool dev dp flag) (tuya_write_bool dev dp (if flag 1 0)))
(define (write-int dev dp n) (tuya_write_int dev dp n))
(define (write-str dev dp str) (tuya_write_str dev dp str))
(define (write-double dev dp x) (tuya_write_double dev dp (float x)))
(define (write-commit dev) (tuya_write_commit dev))
(define (write-abort dev) (tuya_write_abort dev))
(define (set-bool dev dp flag) (tuya_set_bool dev dp (if flag 1 0)))
(define (set-int dev dp n) (tuya_set_int dev dp n))
(define (set-str dev dp str) (tuya_set_str dev dp str))
(define (set-double dev dp x) (tuya_set_double dev dp (float x)))

(define (write-one dev dp value)
  (cond
    ((or (= value true) (nil? value)) (write-bool dev dp value))
    ((string? value) (write-str dev dp value))
    ((float? value) (write-double dev dp value))
    ((integer? value) (write-int dev dp value))
    (true ERR_INVAL)))

(define (tuya:write dev pairs)
  "Write ((dp value) ...) in one frame, each value by its type: true/nil a
   bool, an integer, a string, a float.  A status code; the handle then
   holds what the device answered (dps, dp)."
  (let (rc (tuya_write_begin dev))
    (dolist (item pairs (!= rc OK))
      (set 'rc (write-one dev (item 0) (item 1))))
    (if (= rc OK) (tuya_write_commit dev) (begin (tuya_write_abort dev) rc))))

(define (set-dp dev dp value)
  "Write one data point, its value by type as tuya:write takes it."
  (tuya:write dev (list (list dp value))))

;; ---- the 0.2.0 calls: raw frames and the wire trace ----

(define (frame-build dev cmd (payload nil))
  "An encrypted frame of command CMD (CMD_*), its payload PAYLOAD or, when
   nil, the command's usual one; the frame's bytes, or nil."
  (letn (buf (dup "\000" MAX_FRAME)
         n   (tuya_frame_build dev cmd (or payload 0) buf MAX_FRAME))
    (if (> n 0) (slice buf 0 n) nil)))

(define (frame-decode dev frame)
  "Decrypt a received frame and keep its data points; a status code."
  (tuya_frame_decode dev frame (length frame)))

(define (send-raw dev bytes)
  "Send BYTES as they are; how many went, or a status code."
  (tuya_send_raw dev bytes (length bytes)))

(define (recv-raw dev (cap MAX_FRAME))
  "What bytes there are, up to CAP; nil when none or on failure."
  (letn (buf (dup "\000" cap) n (tuya_recv_raw dev buf cap))
    (if (> n 0) (slice buf 0 n) nil)))

(define (recv-frame dev (minsize 0))
  "One whole frame, passing over those shorter than MINSIZE; nil when none
   came in time (tuya:errno says why)."
  (letn (buf (dup "\000" MAX_FRAME) n (tuya_recv_frame dev buf MAX_FRAME minsize))
    (if (> n 0) (slice buf 0 n) nil)))

(define (readable dev) (= (tuya_readable dev) 1))
(define (writable dev) (= (tuya_writable dev) 1))

;; The trace: newLISP's callbacks are global, so one handler serves every
;; handle it is set on.  (tuya:set-trace dev (fn (tx bytes) ...)), tx 1
;; for a frame sent and 0 for one received; (tuya:set-trace dev nil) stops it.
(define trace-handler nil)
(define (trace-hook ctx tx buf len)
  (if trace-handler (trace-handler tx (first (unpack (string "s" len) buf)))))
(define (set-trace dev handler)
  "Call HANDLER with (tx bytes) for every frame on DEV; nil stops it."
  (set 'trace-handler handler)
  (tuya_set_trace dev (if handler (callback 'trace-hook "void" "void*" "int" "void*" "int") 0) 0))

;; ---- the 0.2.0 calls: the handshake, step by step (for diagnosis) ----

(define (connect-tcp dev host (port 0))
  "Connect to HOST and PORT (6668 when 0) without the handshake; a status code."
  (tuya_connect_tcp dev host port))

(define (session-begin dev)
  "Send the handshake's opening frame; a status code."
  (tuya_session_begin dev))

(define (session-end dev frame)
  "Check the device's answer FRAME and send the closing frame; a status code
   (ERR_SESSION or ERR_CRYPTO: the answer shows the key is wrong)."
  (tuya_session_end dev frame (length frame)))

;; ---- configuration files (seatuya.conf(5), tinytuya.json(5)) ----
;; Read by the parsers hbnf generates in libseatuya; nothing is parsed here.

(define (conf-load path)
  "Read seatuya.conf (TOML) at PATH; returns a handle for conf-get, conf-error, conf-free."
  (tuya_conf_load path))

(define (conf-load-tinytuya path)
  "Read tinytuya.json at PATH; returns a handle as conf-load does."
  (tuya_conf_load_tinytuya path))

(define (conf-error conf)
  "nil when the file was read, else \"FILE:LINE:COL: why\"."
  (let (ptr (tuya_conf_error conf))
    (if (!= ptr 0) (get-string ptr) nil)))

(define (conf-get conf table key)
  "The value of KEY in [TABLE] (TABLE nil for tinytuya.json), or nil."
  (let (ptr (tuya_conf_get conf (or table 0) key))
    (if (!= ptr 0) (get-string ptr) nil)))

(define (conf-free conf)
  "Free a handle from conf-load or conf-load-tinytuya."
  (tuya_conf_free conf))

(context MAIN)
