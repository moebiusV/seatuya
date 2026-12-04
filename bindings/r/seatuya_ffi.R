# seatuya_ffi.R -- the raw layer of seatuya's R binding: seatuya_ffi.
# Made by tools/genapi from api/seatuya.api (make api): do not edit.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
# The environment seatuya_ffi holds every call of libseatuya (seatuya(3))
# under its C name, through the .Call glue of seatuya_ffi.c, and every
# constant; each enum is also a named integer vector (Protocol[["V35"]]).
# The arguments are the C call's, except: an out argument is not passed
# but returned, with the result as "value", in a named list; bytes are
# one raw vector; a buffer the call fills is given by its size (default
# 4096) and returned as a raw vector; an array is one integer vector; a
# callback is an R function, and its ctx is not given.  A handle is an
# external pointer, freed when it is collected unless freed before.  A
# string the caller must free is copied and freed in the glue.  The
# idiomatic layer is seatuya.R.

seatuya_ffi <- new.env()

local({
  F <- seatuya_ffi

  # enum tuya_err
  F$TUYA_OK <- 0L
  F$TUYA_ERR_INVAL <- -1L
  F$TUYA_ERR_NOMEM <- -2L
  F$TUYA_ERR_STATE <- -3L
  F$TUYA_ERR_RESOLVE <- -4L
  F$TUYA_ERR_CONNECT <- -5L
  F$TUYA_ERR_TIMEOUT <- -6L
  F$TUYA_ERR_IO <- -7L
  F$TUYA_ERR_PROTOCOL <- -8L
  F$TUYA_ERR_CRYPTO <- -9L
  F$TUYA_ERR_SESSION <- -10L
  F$TUYA_ERR_DEVICE <- -11L
  F$TUYA_ERR_NOSPACE <- -12L
  F$TUYA_ERR_AGAIN <- -13L
  F$Err <- c(
    OK = 0L,
    ERR_INVAL = -1L,
    ERR_NOMEM = -2L,
    ERR_STATE = -3L,
    ERR_RESOLVE = -4L,
    ERR_CONNECT = -5L,
    ERR_TIMEOUT = -6L,
    ERR_IO = -7L,
    ERR_PROTOCOL = -8L,
    ERR_CRYPTO = -9L,
    ERR_SESSION = -10L,
    ERR_DEVICE = -11L,
    ERR_NOSPACE = -12L,
    ERR_AGAIN = -13L
  )

  # enum tuya_command
  F$TUYA_CMD_UDP <- 0L
  F$TUYA_CMD_AP_CONFIG <- 1L
  F$TUYA_CMD_ACTIVE <- 2L
  F$TUYA_CMD_BIND <- 3L
  F$TUYA_CMD_RENAME_GW <- 4L
  F$TUYA_CMD_RENAME_DEVICE <- 5L
  F$TUYA_CMD_UNBIND <- 6L
  F$TUYA_CMD_CONTROL <- 7L
  F$TUYA_CMD_STATUS <- 8L
  F$TUYA_CMD_HEART_BEAT <- 9L
  F$TUYA_CMD_DP_QUERY <- 10L
  F$TUYA_CMD_QUERY_WIFI <- 11L
  F$TUYA_CMD_TOKEN_BIND <- 12L
  F$TUYA_CMD_CONTROL_NEW <- 13L
  F$TUYA_CMD_ENABLE_WIFI <- 14L
  F$TUYA_CMD_DP_QUERY_NEW <- 16L
  F$TUYA_CMD_SCENE_EXECUTE <- 17L
  F$TUYA_CMD_UPDATEDPS <- 18L
  F$TUYA_CMD_UDP_NEW <- 19L
  F$TUYA_CMD_AP_CONFIG_NEW <- 20L
  F$TUYA_CMD_GET_LOCAL_TIME <- 28L
  F$TUYA_CMD_WEATHER_OPEN <- 32L
  F$TUYA_CMD_WEATHER_DATA <- 33L
  F$TUYA_CMD_STATE_UPLOAD_SYN <- 34L
  F$TUYA_CMD_STATE_UPLOAD_SYN_RECV <- 35L
  F$TUYA_CMD_HEART_BEAT_STOP <- 37L
  F$TUYA_CMD_STREAM_TRANS <- 38L
  F$TUYA_CMD_GET_WIFI_STATUS <- 43L
  F$TUYA_CMD_WIFI_CONNECT_TEST <- 44L
  F$TUYA_CMD_GET_MAC <- 45L
  F$TUYA_CMD_GET_IR_STATUS <- 46L
  F$TUYA_CMD_IR_TX_RX_TEST <- 47L
  F$TUYA_CMD_LAN_GW_ACTIVE <- 240L
  F$TUYA_CMD_LAN_SUB_DEV_REQUEST <- 241L
  F$TUYA_CMD_LAN_DELETE_SUB_DEV <- 242L
  F$TUYA_CMD_LAN_REPORT_SUB_DEV <- 243L
  F$TUYA_CMD_LAN_SCENE <- 244L
  F$TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG <- 245L
  F$TUYA_CMD_LAN_PUBLISH_APP_CONFIG <- 246L
  F$TUYA_CMD_LAN_EXPORT_APP_CONFIG <- 247L
  F$TUYA_CMD_LAN_PUBLISH_SCENE_PANEL <- 248L
  F$TUYA_CMD_LAN_REMOVE_GW <- 249L
  F$TUYA_CMD_LAN_CHECK_GW_UPDATE <- 250L
  F$TUYA_CMD_LAN_GW_UPDATE <- 251L
  F$TUYA_CMD_LAN_SET_GW_CHANNEL <- 252L
  F$Command <- c(
    UDP = 0L,
    AP_CONFIG = 1L,
    ACTIVE = 2L,
    BIND = 3L,
    RENAME_GW = 4L,
    RENAME_DEVICE = 5L,
    UNBIND = 6L,
    CONTROL = 7L,
    STATUS = 8L,
    HEART_BEAT = 9L,
    DP_QUERY = 10L,
    QUERY_WIFI = 11L,
    TOKEN_BIND = 12L,
    CONTROL_NEW = 13L,
    ENABLE_WIFI = 14L,
    DP_QUERY_NEW = 16L,
    SCENE_EXECUTE = 17L,
    UPDATEDPS = 18L,
    UDP_NEW = 19L,
    AP_CONFIG_NEW = 20L,
    GET_LOCAL_TIME = 28L,
    WEATHER_OPEN = 32L,
    WEATHER_DATA = 33L,
    STATE_UPLOAD_SYN = 34L,
    STATE_UPLOAD_SYN_RECV = 35L,
    HEART_BEAT_STOP = 37L,
    STREAM_TRANS = 38L,
    GET_WIFI_STATUS = 43L,
    WIFI_CONNECT_TEST = 44L,
    GET_MAC = 45L,
    GET_IR_STATUS = 46L,
    IR_TX_RX_TEST = 47L,
    LAN_GW_ACTIVE = 240L,
    LAN_SUB_DEV_REQUEST = 241L,
    LAN_DELETE_SUB_DEV = 242L,
    LAN_REPORT_SUB_DEV = 243L,
    LAN_SCENE = 244L,
    LAN_PUBLISH_CLOUD_CONFIG = 245L,
    LAN_PUBLISH_APP_CONFIG = 246L,
    LAN_EXPORT_APP_CONFIG = 247L,
    LAN_PUBLISH_SCENE_PANEL = 248L,
    LAN_REMOVE_GW = 249L,
    LAN_CHECK_GW_UPDATE = 250L,
    LAN_GW_UPDATE = 251L,
    LAN_SET_GW_CHANNEL = 252L
  )

  # enum tuya_protocol
  F$TUYA_PROTO_V31 <- 0L
  F$TUYA_PROTO_V33 <- 1L
  F$TUYA_PROTO_V34 <- 2L
  F$TUYA_PROTO_V35 <- 3L
  F$Protocol <- c(
    V31 = 0L,
    V33 = 1L,
    V34 = 2L,
    V35 = 3L
  )

  # enum tuya_session_state
  F$TUYA_SESSION_INVALID <- 0L
  F$TUYA_SESSION_STARTING <- 1L
  F$TUYA_SESSION_FINALIZING <- 2L
  F$TUYA_SESSION_ESTABLISHED <- 3L
  F$SessionState <- c(
    INVALID = 0L,
    STARTING = 1L,
    FINALIZING = 2L,
    ESTABLISHED = 3L
  )

  # enum tuya_socket_state
  F$TUYA_SOCK_NO_SUCH_HOST <- 0L
  F$TUYA_SOCK_NO_SOCK_AVAIL <- 1L
  F$TUYA_SOCK_FAILED <- 2L
  F$TUYA_SOCK_DISCONNECTED <- 3L
  F$TUYA_SOCK_CONNECTING <- 4L
  F$TUYA_SOCK_CONNECTED <- 5L
  F$TUYA_SOCK_READY <- 6L
  F$TUYA_SOCK_RECEIVING <- 7L
  F$SocketState <- c(
    NO_SUCH_HOST = 0L,
    NO_SOCK_AVAIL = 1L,
    FAILED = 2L,
    DISCONNECTED = 3L,
    CONNECTING = 4L,
    CONNECTED = 5L,
    READY = 6L,
    RECEIVING = 7L
  )

  F$TUYA_DEFAULT_PORT <- 6668L

  F$TUYA_RECOMMENDED_BUFSIZE <- 1024L

  F$TUYA_DEFAULT_RETRY_LIMIT <- 5L

  F$TUYA_DEFAULT_RETRY_DELAY_MS <- 100L

  F$TUYA_DEFAULT_TIMEOUT_MS <- 1000L

  # enum tuya_value_type
  F$TUYA_VAL_NONE <- 0L
  F$TUYA_VAL_BOOL <- 1L
  F$TUYA_VAL_INT <- 2L
  F$TUYA_VAL_STR <- 3L
  F$TUYA_VAL_JSON <- 4L
  F$TUYA_VAL_NUMBER <- 5L
  F$ValueType <- c(
    NONE = 0L,
    BOOL = 1L,
    INT = 2L,
    STR = 3L,
    JSON = 4L,
    NUMBER = 5L
  )

  F$TUYA_MAX_FRAME <- 4096L

  # ---- Version ----

  # the library's version, "0.2.0"
  F$tuya_version <- function()
    .Call("seatuya_ffi_tuya_version")

  # the ABI generation, raised only when a symbol changes meaning or goes
  F$tuya_abi_version <- function()
    .Call("seatuya_ffi_tuya_abi_version")

  # ---- Status codes ----

  # the words for a status code
  F$tuya_errstr <- function(err)
    .Call("seatuya_ffi_tuya_errstr", err)

  # ---- Tuya command types ----

  # ---- Protocol versions ----

  # ---- Session state ----

  # ---- Socket state ----

  # ---- Opaque device handle ----

  # ---- Lifecycle ----

  # a handle for a device, connected and its session negotiated
  # Deprecated: use tuya_open.
  F$tuya_create <- function(device_id, address, local_key, version)
    .Call("seatuya_ffi_tuya_create", device_id, address, local_key, version)

  # a handle for a device that speaks VERSION, not connected
  # Deprecated: use tuya_new.
  F$tuya_alloc <- function(version)
    .Call("seatuya_ffi_tuya_alloc", version)

  # disconnect and free the handle
  # Deprecated: use tuya_free.
  F$tuya_destroy <- function(dev)
    .Call("seatuya_ffi_tuya_destroy", dev)

  # ---- Credentials ----

  # set the device id and local key
  F$tuya_set_credentials <- function(dev, device_id, local_key)
    .Call("seatuya_ffi_tuya_set_credentials", dev, device_id, local_key)

  # the device id set
  # Deprecated: use tuya_device_id.
  F$tuya_get_device_id <- function(dev)
    .Call("seatuya_ffi_tuya_get_device_id", dev)

  # the local key set
  # Deprecated: use tuya_local_key.
  F$tuya_get_local_key <- function(dev)
    .Call("seatuya_ffi_tuya_get_local_key", dev)

  # the address connected to
  # Deprecated: use tuya_host.
  F$tuya_get_ip <- function(dev)
    .Call("seatuya_ffi_tuya_get_ip", dev)

  # ---- Connection ----

  # connect to the device at HOSTNAME, port 6668
  # Deprecated: use tuya_connect_port.
  F$tuya_connect <- function(dev, hostname)
    .Call("seatuya_ffi_tuya_connect", dev, hostname)

  # close the connection
  F$tuya_disconnect <- function(dev)
    .Call("seatuya_ffi_tuya_disconnect", dev)

  # whether it is connected
  # Deprecated: use tuya_fd, -1 when not connected.
  F$tuya_is_connected <- function(dev)
    .Call("seatuya_ffi_tuya_is_connected", dev)

  # connect again, and negotiate the session again in 3.4 and 3.5
  # Deprecated: use tuya_reconnect_rc.
  F$tuya_reconnect <- function(dev)
    .Call("seatuya_ffi_tuya_reconnect", dev)

  # how many times a round trip retries
  # Deprecated: use tuya_set_retry.
  F$tuya_set_retry_limit <- function(dev, limit)
    .Call("seatuya_ffi_tuya_set_retry_limit", dev, limit)

  # the milliseconds between retries
  # Deprecated: use tuya_set_retry.
  F$tuya_set_retry_delay <- function(dev, delay_ms)
    .Call("seatuya_ffi_tuya_set_retry_delay", dev, delay_ms)

  # how many times a round trip retries
  # Deprecated: use tuya_retry_limit.
  F$tuya_get_retry_limit <- function(dev)
    .Call("seatuya_ffi_tuya_get_retry_limit", dev)

  # the milliseconds between retries
  # Deprecated: use tuya_retry_delay.
  F$tuya_get_retry_delay <- function(dev)
    .Call("seatuya_ffi_tuya_get_retry_delay", dev)

  # ---- Session negotiation (required for protocol 3.4+) ----

  # negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
  # Deprecated: tuya_connect_port negotiates.
  F$tuya_negotiate_session <- function(dev, local_key)
    .Call("seatuya_ffi_tuya_negotiate_session", dev, local_key)

  # send the first message of the negotiation
  # Deprecated: tuya_connect_port negotiates.
  F$tuya_negotiate_session_start <- function(dev, local_key)
    .Call("seatuya_ffi_tuya_negotiate_session_start", dev, local_key)

  # finish the negotiation with the device's answer
  # Deprecated: tuya_connect_port negotiates.
  F$tuya_negotiate_session_finalize <- function(dev, buf, local_key)
    .Call("seatuya_ffi_tuya_negotiate_session_finalize", dev, buf, local_key)

  # ---- State queries ----

  # the protocol version
  # Deprecated: use tuya_protocol.
  F$tuya_get_protocol <- function(dev)
    .Call("seatuya_ffi_tuya_get_protocol", dev)

  # the state of the session
  # Deprecated: use tuya_session.
  F$tuya_get_session_state <- function(dev)
    .Call("seatuya_ffi_tuya_get_session_state", dev)

  # the state of the connection
  # Deprecated: use tuya_socket.
  F$tuya_get_socket_state <- function(dev)
    .Call("seatuya_ffi_tuya_get_socket_state", dev)

  # the last error of the connection, an errno value
  # Deprecated: use tuya_errno.
  F$tuya_get_last_error <- function(dev)
    .Call("seatuya_ffi_tuya_get_last_error", dev)

  # the status code of the handle's last failing call, TUYA_OK when it succeeded
  F$tuya_errno <- function(dev)
    .Call("seatuya_ffi_tuya_errno", dev)

  # ---- Async mode ----

  # make receives return at once when nothing is waiting
  # Deprecated: use tuya_set_nonblocking.
  F$tuya_set_async_mode <- function(dev, async)
    .Call("seatuya_ffi_tuya_set_async_mode", dev, async)

  # whether something is waiting to be read
  # Deprecated: use tuya_readable.
  F$tuya_is_socket_readable <- function(dev)
    .Call("seatuya_ffi_tuya_is_socket_readable", dev)

  # whether the connection can be written
  # Deprecated: use tuya_writable.
  F$tuya_is_socket_writable <- function(dev)
    .Call("seatuya_ffi_tuya_is_socket_writable", dev)

  # mark the session ready (async use, 3.4 and 3.5)
  # Deprecated: tuya_connect_port makes the session ready.
  F$tuya_set_session_ready <- function(dev)
    .Call("seatuya_ffi_tuya_set_session_ready", dev)

  # ---- Message building and decoding ----

  # a frame for CMD carrying PAYLOAD, into BUF
  # Deprecated: use tuya_frame_build.
  F$tuya_build_message <- function(dev, cmd, payload, key)
    .Call("seatuya_ffi_tuya_build_message", dev, cmd, payload, key)

  # the payload of the frames in BUF
  # Deprecated: use tuya_frame_decode.
  F$tuya_decode_message <- function(dev, buf, key)
    .Call("seatuya_ffi_tuya_decode_message", dev, buf, key)

  # the JSON payload of CMD for a device
  # Deprecated: use tuya_frame_build with a NULL payload.
  F$tuya_generate_payload <- function(dev, cmd, device_id, datapoints)
    .Call("seatuya_ffi_tuya_generate_payload", dev, cmd, device_id, datapoints)

  # ---- Raw send/receive ----

  # send bytes as they are
  # Deprecated: use tuya_send_raw.
  F$tuya_send <- function(dev, buf)
    .Call("seatuya_ffi_tuya_send", dev, buf)

  # receive bytes as they come
  # Deprecated: use tuya_recv_frame.
  F$tuya_receive <- function(dev, maxsize = 4096L, minsize)
    .Call("seatuya_ffi_tuya_receive", dev, maxsize, minsize)

  # ---- High-level round-trip operations ----

  # poll the data points named (device22 mode), or stop with NULL
  F$tuya_set_device22 <- function(dev, null_dps_json)
    .Call("seatuya_ffi_tuya_set_device22", dev, null_dps_json)

  # whether device22 mode is on
  F$tuya_is_device22 <- function(dev)
    .Call("seatuya_ffi_tuya_is_device22", dev)

  # set data point DP to a boolean
  # Deprecated: use tuya_set_bool.
  F$tuya_set_value_bool <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_value_bool", dev, dp, value)

  # set data point DP to an integer
  # Deprecated: use tuya_set_int.
  F$tuya_set_value_int <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_value_int", dev, dp, value)

  # set data point DP to a string
  # Deprecated: use tuya_set_str.
  F$tuya_set_value_string <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_value_string", dev, dp, value)

  # set data point DP to a number
  # Deprecated: use tuya_set_double.
  F$tuya_set_value_float <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_value_float", dev, dp, value)

  # set the switch data point to true
  # Deprecated: use tuya_set_bool.
  F$tuya_turn_on <- function(dev, switch_dp)
    .Call("seatuya_ffi_tuya_turn_on", dev, switch_dp)

  # set the switch data point to false
  # Deprecated: use tuya_set_bool.
  F$tuya_turn_off <- function(dev, switch_dp)
    .Call("seatuya_ffi_tuya_turn_off", dev, switch_dp)

  # the device's data points
  # Deprecated: use tuya_refresh and the tuya_dp_* accessors.
  F$tuya_status <- function(dev)
    .Call("seatuya_ffi_tuya_status", dev)

  # send a heartbeat
  # Deprecated: use tuya_ping.
  F$tuya_heartbeat <- function(dev)
    .Call("seatuya_ffi_tuya_heartbeat", dev)

  # ---- Memory management ----

  # free a string the library returned to the caller
  # Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's.
  F$tuya_free_string <- function(str)
    .Call("seatuya_ffi_tuya_free_string", str)

  # ---- Configuration files ----

  # read seatuya.conf at PATH
  F$tuya_conf_load <- function(path)
    .Call("seatuya_ffi_tuya_conf_load", path)

  # read tinytuya.json at PATH
  F$tuya_conf_load_tinytuya <- function(path)
    .Call("seatuya_ffi_tuya_conf_load_tinytuya", path)

  # why the file was not read, or NULL
  F$tuya_conf_error <- function(conf)
    .Call("seatuya_ffi_tuya_conf_error", conf)

  # the value of KEY in [TABLE]
  F$tuya_conf_get <- function(conf, table, key)
    .Call("seatuya_ffi_tuya_conf_get", conf, table, key)

  # free the handle
  F$tuya_conf_free <- function(conf)
    .Call("seatuya_ffi_tuya_conf_free", conf)

  # ---- Constants ----

  # ---- The 0.2.0 interface: rules ----

  # ---- Protocol names ----

  # a protocol version from its name, "3.1" to "3.5"
  F$tuya_protocol_parse <- function(s)
    .Call("seatuya_ffi_tuya_protocol_parse", s)

  # the name of a protocol version, "3.3"
  F$tuya_protocol_name <- function(p)
    .Call("seatuya_ffi_tuya_protocol_name", p)

  # ---- Handles ----

  # a new handle, not connected, into *out
  F$tuya_new <- function(proto)
    .Call("seatuya_ffi_tuya_new", proto)

  # a new handle into *out, its credentials set, connected and negotiated
  F$tuya_open <- function(device_id, host, local_key, proto)
    .Call("seatuya_ffi_tuya_open", device_id, host, local_key, proto)

  # disconnect and free a handle
  F$tuya_free <- function(dev)
    .Call("seatuya_ffi_tuya_free", dev)

  # change the protocol of a handle that is not connected
  F$tuya_set_protocol <- function(dev, proto)
    .Call("seatuya_ffi_tuya_set_protocol", dev, proto)

  # the device id
  F$tuya_device_id <- function(dev)
    .Call("seatuya_ffi_tuya_device_id", dev)

  # the local key
  F$tuya_local_key <- function(dev)
    .Call("seatuya_ffi_tuya_local_key", dev)

  # the host it connects to
  F$tuya_host <- function(dev)
    .Call("seatuya_ffi_tuya_host", dev)

  # the protocol version
  F$tuya_protocol <- function(dev)
    .Call("seatuya_ffi_tuya_protocol", dev)

  # the state of the session
  F$tuya_session <- function(dev)
    .Call("seatuya_ffi_tuya_session", dev)

  # the state of the socket
  F$tuya_socket <- function(dev)
    .Call("seatuya_ffi_tuya_socket", dev)

  # ---- Connection ----

  # connect to a host and port and negotiate the session
  F$tuya_connect_port <- function(dev, host, port)
    .Call("seatuya_ffi_tuya_connect_port", dev, host, port)

  # carry on a non-blocking connect
  F$tuya_connect_resume <- function(dev)
    .Call("seatuya_ffi_tuya_connect_resume", dev)

  # reconnect to the same host, with a status code
  F$tuya_reconnect_rc <- function(dev)
    .Call("seatuya_ffi_tuya_reconnect_rc", dev)

  # the socket, for an event loop; -1 when not connected
  F$tuya_fd <- function(dev)
    .Call("seatuya_ffi_tuya_fd", dev)

  # ---- Timing and retry ----

  # the deadline of a round trip, in milliseconds
  F$tuya_set_timeout <- function(dev, ms)
    .Call("seatuya_ffi_tuya_set_timeout", dev, ms)

  # how often, and how far apart, a failed exchange is retried
  F$tuya_set_retry <- function(dev, limit, delay_ms)
    .Call("seatuya_ffi_tuya_set_retry", dev, limit, delay_ms)

  # the deadline of a round trip, in milliseconds
  F$tuya_timeout <- function(dev)
    .Call("seatuya_ffi_tuya_timeout", dev)

  # how often a failed exchange is retried
  F$tuya_retry_limit <- function(dev)
    .Call("seatuya_ffi_tuya_retry_limit", dev)

  # the milliseconds between retries
  F$tuya_retry_delay <- function(dev)
    .Call("seatuya_ffi_tuya_retry_delay", dev)

  # non-blocking mode on (1) or off (0)
  F$tuya_set_nonblocking <- function(dev, enable)
    .Call("seatuya_ffi_tuya_set_nonblocking", dev, enable)

  # ---- Poll set (device22) ----

  # the data points a device22 status query asks for
  F$tuya_set_poll_dps <- function(dev, dps)
    .Call("seatuya_ffi_tuya_set_poll_dps", dev, dps)

  # ---- Data points ----

  # ask the device for its data points and keep them on the handle
  F$tuya_refresh <- function(dev)
    .Call("seatuya_ffi_tuya_refresh", dev)

  # a heartbeat: whether the device answers
  F$tuya_ping <- function(dev)
    .Call("seatuya_ffi_tuya_ping", dev)

  # how many data points the handle holds
  F$tuya_dp_count <- function(dev)
    .Call("seatuya_ffi_tuya_dp_count", dev)

  # the position of data point dp, or -1
  F$tuya_dp_index <- function(dev, dp)
    .Call("seatuya_ffi_tuya_dp_index", dev, dp)

  # the id of the data point at position i
  F$tuya_dp_id_at <- function(dev, i)
    .Call("seatuya_ffi_tuya_dp_id_at", dev, i)

  # the kind of the value at position i, enum tuya_value_type
  F$tuya_dp_type_at <- function(dev, i)
    .Call("seatuya_ffi_tuya_dp_type_at", dev, i)

  # the value at position i, a bool or int
  F$tuya_dp_int_at <- function(dev, i)
    .Call("seatuya_ffi_tuya_dp_int_at", dev, i)

  # the value at position i as text
  F$tuya_dp_str_at <- function(dev, i)
    .Call("seatuya_ffi_tuya_dp_str_at", dev, i)

  # the data points as the device sent them, JSON
  F$tuya_status_json <- function(dev)
    .Call("seatuya_ffi_tuya_status_json", dev)

  # ---- Writing data points ----

  # open a batch of writes
  F$tuya_write_begin <- function(dev)
    .Call("seatuya_ffi_tuya_write_begin", dev)

  # add a bool (0 or 1) to the batch
  F$tuya_write_bool <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_write_bool", dev, dp, value)

  # add an integer to the batch
  F$tuya_write_int <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_write_int", dev, dp, value)

  # add a string to the batch
  F$tuya_write_str <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_write_str", dev, dp, value)

  # add a number with a fraction to the batch
  F$tuya_write_double <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_write_double", dev, dp, value)

  # send the batch in one frame and keep the answer
  F$tuya_write_commit <- function(dev)
    .Call("seatuya_ffi_tuya_write_commit", dev)

  # drop the batch
  F$tuya_write_abort <- function(dev)
    .Call("seatuya_ffi_tuya_write_abort", dev)

  # write one bool (0 or 1)
  F$tuya_set_bool <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_bool", dev, dp, value)

  # write one integer
  F$tuya_set_int <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_int", dev, dp, value)

  # write one string
  F$tuya_set_str <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_str", dev, dp, value)

  # write one number with a fraction
  F$tuya_set_double <- function(dev, dp, value)
    .Call("seatuya_ffi_tuya_set_double", dev, dp, value)

  # ---- Raw frames ----

  # an encrypted frame for a command, into the caller's buffer
  F$tuya_frame_build <- function(dev, cmd, payload, cap = 4096L)
    .Call("seatuya_ffi_tuya_frame_build", dev, cmd, payload, cap)

  # decrypt a received frame and keep its data points
  F$tuya_frame_decode <- function(dev, in_)
    .Call("seatuya_ffi_tuya_frame_decode", dev, in_)

  # send bytes as they are
  F$tuya_send_raw <- function(dev, buf)
    .Call("seatuya_ffi_tuya_send_raw", dev, buf)

  # receive what bytes there are
  F$tuya_recv_raw <- function(dev, cap = 4096L)
    .Call("seatuya_ffi_tuya_recv_raw", dev, cap)

  # receive one whole frame
  F$tuya_recv_frame <- function(dev, cap = 4096L, minsize)
    .Call("seatuya_ffi_tuya_recv_frame", dev, cap, minsize)

  # 1 when a receive would not wait
  F$tuya_readable <- function(dev)
    .Call("seatuya_ffi_tuya_readable", dev)

  # 1 when a send would not wait
  F$tuya_writable <- function(dev)
    .Call("seatuya_ffi_tuya_writable", dev)

  # a function told of every frame, for debugging
  F$tuya_set_trace <- function(dev, cb)
    .Call("seatuya_ffi_tuya_set_trace", dev, cb)

  # ---- The handshake, step by step ----

  # connect to a host and port without the handshake
  F$tuya_connect_tcp <- function(dev, host, port)
    .Call("seatuya_ffi_tuya_connect_tcp", dev, host, port)

  # send the handshake's opening frame
  F$tuya_session_begin <- function(dev)
    .Call("seatuya_ffi_tuya_session_begin", dev)

  # check the device's answer and send the closing frame
  F$tuya_session_end <- function(dev, in_)
    .Call("seatuya_ffi_tuya_session_end", dev, in_)
})
