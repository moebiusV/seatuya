#
# seatuya.R -- R bindings for libseatuya (Tuya local device control)
#
# v1's functions (the .Call wrappers of seatuya_r.c), kept, and from 0.2.0
# the idiomatic layer, seatuya_open() and the rest, at the end of this
# file, over the raw layer seatuya_ffi (seatuya_ffi.R and seatuya_ffi.c).
# v1's C calls are deprecated; seatuya(3) says what replaces each.
#
# Build:
#   R CMD SHLIB -o seatuya_r.so seatuya_r.c seatuya_ffi.c -lseatuya
#
# Load (in R):
#   source("seatuya.R")
#   seatuya.init()
#

# ------------------------------------------------------------------
#  Library loading
# ------------------------------------------------------------------

.seatuya.env <- new.env(parent = emptyenv())

# the directory this file was sourced from, where seatuya_ffi.R and the
# compiled glue are looked for
.seatuya.dir <- tryCatch(dirname(sys.frame(1)$ofile), error = function(e) ".")

#' Load the seatuya shared library.
#'
#' @param lib_path Optional path to the compiled seatuya_r.so.
#'   Defaults to looking for \code{seatuya_r.so} alongside this script,
#'   or the path in the \code{SEATUYA_LIB} environment variable.
#' @export
seatuya.init <- function(lib_path = NULL) {
  if (is.null(lib_path)) {
    lib_path <- Sys.getenv("SEATUYA_LIB",
      unset = file.path(.seatuya.dir, "seatuya_r.so"))
  }
  .seatuya.env$lib <- dyn.load(lib_path, local = TRUE)
  # the raw layer, when this file was sourced rather than installed
  if (!exists("seatuya_ffi", inherits = TRUE))
    sys.source(file.path(.seatuya.dir, "seatuya_ffi.R"), envir = globalenv())
  invisible(.seatuya.env$lib)
}

# ------------------------------------------------------------------
#  Helper: extract device from arg, check type
# ------------------------------------------------------------------

.assert_device <- function(dev) {
  if (!inherits(dev, "TuyaDevice"))
    stop("'dev' must be a TuyaDevice object", call. = FALSE)
}

# ------------------------------------------------------------------
#  Lifecycle
# ------------------------------------------------------------------

#' Create a device, connect, and negotiate session.
#' @param device_id Tuya device ID (string)
#' @param address IP address or hostname
#' @param local_key Device local key
#' @param version Protocol version (default "3.3")
#' @return A TuyaDevice object, or NULL on failure
#' @export
tuya_create <- function(device_id, address, local_key,
                        version = "3.3") {
  .Call("R_tuya_create", device_id, address, local_key, version)
}

#' Allocate a device handle without connecting.
#' @param version Protocol version string (e.g. "3.3")
#' @export
tuya_alloc <- function(version) {
  .Call("R_tuya_alloc", version)
}

#' Destroy a device handle.
#' @export
tuya_destroy <- function(dev) {
  .assert_device(dev)
  invisible(.Call("R_tuya_destroy", dev))
}

# ------------------------------------------------------------------
#  Credentials
# ------------------------------------------------------------------

#' Set device credentials on an allocated handle.
#' @export
tuya_set_credentials <- function(dev, device_id, local_key) {
  .assert_device(dev)
  invisible(.Call("R_tuya_set_credentials", dev, device_id, local_key))
}

#' Get the device ID.
#' @export
tuya_get_device_id <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_device_id", dev)
}

#' Get the local key.
#' @export
tuya_get_local_key <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_local_key", dev)
}

#' Get the device IP address.
#' @export
tuya_get_ip <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_ip", dev)
}

# ------------------------------------------------------------------
#  Connection
# ------------------------------------------------------------------

#' Connect to a device by hostname or IP.
#' @export
tuya_connect <- function(dev, hostname) {
  .assert_device(dev)
  .Call("R_tuya_connect", dev, hostname)
}

#' Disconnect from the device.
#' @export
tuya_disconnect <- function(dev) {
  .assert_device(dev)
  invisible(.Call("R_tuya_disconnect", dev))
}

#' Returns TRUE if connected.
#' @export
tuya_is_connected <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_is_connected", dev)
}

#' Reconnect if the connection dropped.
#' @export
tuya_reconnect <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_reconnect", dev)
}

# ------------------------------------------------------------------
#  Retry settings
# ------------------------------------------------------------------

#' Set connection retry limit.
#' @export
tuya_set_retry_limit <- function(dev, limit) {
  .assert_device(dev)
  invisible(.Call("R_tuya_set_retry_limit", dev, as.integer(limit)))
}

#' Set connection retry delay in ms.
#' @export
tuya_set_retry_delay <- function(dev, delay_ms) {
  .assert_device(dev)
  invisible(.Call("R_tuya_set_retry_delay", dev, as.integer(delay_ms)))
}

#' Get connection retry limit.
#' @export
tuya_get_retry_limit <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_retry_limit", dev)
}

#' Get connection retry delay in ms.
#' @export
tuya_get_retry_delay <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_retry_delay", dev)
}

# ------------------------------------------------------------------
#  Session negotiation
# ------------------------------------------------------------------

#' Negotiate session (blocking).
#' @export
tuya_negotiate_session <- function(dev, local_key) {
  .assert_device(dev)
  .Call("R_tuya_negotiate_session", dev, local_key)
}

#' Start session negotiation (async-friendly).
#' @export
tuya_negotiate_session_start <- function(dev, local_key) {
  .assert_device(dev)
  .Call("R_tuya_negotiate_session_start", dev, local_key)
}

#' Finalize session negotiation with device response data.
#' @param buf raw vector containing the device response
#' @export
tuya_negotiate_session_finalize <- function(dev, buf, local_key) {
  .assert_device(dev)
  .Call("R_tuya_negotiate_session_finalize", dev, buf, local_key)
}

# ------------------------------------------------------------------
#  State queries
# ------------------------------------------------------------------

#' Get protocol version enum (integer).
#' @export
tuya_get_protocol <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_protocol", dev)
}

#' Get session state enum (integer).
#' @export
tuya_get_session_state <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_session_state", dev)
}

#' Get socket state enum (integer).
#' @export
tuya_get_socket_state <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_socket_state", dev)
}

#' Get last error code.
#' @export
tuya_get_last_error <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_get_last_error", dev)
}

# ------------------------------------------------------------------
#  Async mode
# ------------------------------------------------------------------

#' Enable or disable async socket mode.
#' @export
tuya_set_async_mode <- function(dev, async) {
  .assert_device(dev)
  invisible(.Call("R_tuya_set_async_mode", dev, async))
}

#' Returns TRUE if the socket has data available to read.
#' @export
tuya_is_socket_readable <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_is_socket_readable", dev)
}

#' Returns TRUE if the socket is ready for writing.
#' @export
tuya_is_socket_writable <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_is_socket_writable", dev)
}

#' Mark the session as ready.
#' @export
tuya_set_session_ready <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_set_session_ready", dev)
}

# ------------------------------------------------------------------
#  Message building / decoding / raw send-receive
# ------------------------------------------------------------------

#' Build an encrypted Tuya protocol message.
#' @param buf raw vector (caller-allocated, recommend 1024+ bytes)
#' @return integer message size, or -1 on error
#' @export
tuya_build_message <- function(dev, buf, cmd, payload, key) {
  .assert_device(dev)
  .Call("R_tuya_build_message", dev, buf, as.integer(cmd), payload, key)
}

#' Decode a received Tuya protocol message.
#' @param buf raw vector of received data
#' @return decoded JSON string, or NULL on error
#' @export
tuya_decode_message <- function(dev, buf, key) {
  .assert_device(dev)
  .Call("R_tuya_decode_message", dev, buf, key)
}

#' Generate a JSON payload for a command.
#' @return JSON string, or NULL on error
#' @export
tuya_generate_payload <- function(dev, cmd, device_id, datapoints) {
  .assert_device(dev)
  .Call("R_tuya_generate_payload", dev, as.integer(cmd), device_id, datapoints)
}

#' Send raw bytes to the device.
#' @return number of bytes sent, or -1 on error
#' @export
tuya_send <- function(dev, buf) {
  .assert_device(dev)
  .Call("R_tuya_send", dev, buf)
}

#' Receive raw bytes from the device.
#' @param maxsize buffer capacity
#' @param minsize minimum response size (0 = default 30)
#' @return raw vector of received bytes, or NULL on error
#' @export
tuya_receive <- function(dev, maxsize, minsize = 0L) {
  .assert_device(dev)
  .Call("R_tuya_receive", dev, as.integer(maxsize), as.integer(minsize))
}

# ------------------------------------------------------------------
#  device22 mode
# ------------------------------------------------------------------

#' Enable device22 mode.
#' @param null_dps_json JSON string of null dps, or NULL to disable
#' @export
tuya_set_device22 <- function(dev, null_dps_json = NULL) {
  .assert_device(dev)
  invisible(.Call("R_tuya_set_device22", dev, null_dps_json))
}

#' Returns TRUE if device22 mode is enabled.
#' @export
tuya_is_device22 <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_is_device22", dev)
}

# ------------------------------------------------------------------
#  High-level round-trip operations
# ------------------------------------------------------------------

#' Set a boolean DP value.
#' @return JSON response string, or NULL on error
#' @export
tuya_set_value_bool <- function(dev, dp, value) {
  .assert_device(dev)
  .Call("R_tuya_set_value_bool", dev, as.integer(dp), value)
}

#' Set an integer DP value.
#' @export
tuya_set_value_int <- function(dev, dp, value) {
  .assert_device(dev)
  .Call("R_tuya_set_value_int", dev, as.integer(dp), as.integer(value))
}

#' Set a string DP value.
#' @export
tuya_set_value_string <- function(dev, dp, value) {
  .assert_device(dev)
  .Call("R_tuya_set_value_string", dev, as.integer(dp), value)
}

#' Set a float DP value.
#' @export
tuya_set_value_float <- function(dev, dp, value) {
  .assert_device(dev)
  .Call("R_tuya_set_value_float", dev, as.integer(dp), value)
}

#' Turn on a switch DP.
#' @export
tuya_turn_on <- function(dev, switch_dp) {
  .assert_device(dev)
  .Call("R_tuya_turn_on", dev, as.integer(switch_dp))
}

#' Turn off a switch DP.
#' @export
tuya_turn_off <- function(dev, switch_dp) {
  .assert_device(dev)
  .Call("R_tuya_turn_off", dev, as.integer(switch_dp))
}

#' Query device status.
#' @export
tuya_status <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_status", dev)
}

#' Send a heartbeat.
#' @export
tuya_heartbeat <- function(dev) {
  .assert_device(dev)
  .Call("R_tuya_heartbeat", dev)
}

# ------------------------------------------------------------------
#  Version
# ------------------------------------------------------------------

#' Get the libseatuya version string.
#' @export
tuya_version <- function() {
  .Call("R_tuya_version")
}

# ------------------------------------------------------------------
#  Type-aware set_value dispatcher
# ------------------------------------------------------------------

#' Set a DP value, dispatching by R type to the correct setter.
#'
#' @param dev a TuyaDevice object
#' @param dp data point ID (integer)
#' @param value the value to set (logical, integer, numeric, or character)
#' @return JSON response string, or NULL on error
#' @export
tuya_set_value <- function(dev, dp, value) {
  if (is.logical(value))
    tuya_set_value_bool(dev, dp, value)
  else if (is.integer(value))
    tuya_set_value_int(dev, dp, value)
  else if (is.numeric(value))
    tuya_set_value_float(dev, dp, value)
  else if (is.character(value))
    tuya_set_value_string(dev, dp, value)
  else
    stop("unsupported value type: ", typeof(value), call. = FALSE)
}

# ------------------------------------------------------------------
#  Constants
# ------------------------------------------------------------------

#' Tuya command type constants
#' @export
TUYA_CMD <- list(
  UDP                   = 0L,
  AP_CONFIG             = 1L,
  ACTIVE                = 2L,
  BIND                  = 3L,
  RENAME_GW             = 4L,
  RENAME_DEVICE         = 5L,
  UNBIND                = 6L,
  CONTROL               = 7L,
  STATUS                = 8L,
  HEART_BEAT            = 9L,
  DP_QUERY              = 10L,
  QUERY_WIFI            = 11L,
  TOKEN_BIND            = 12L,
  CONTROL_NEW           = 13L,
  ENABLE_WIFI           = 14L,
  DP_QUERY_NEW          = 16L,
  SCENE_EXECUTE         = 17L,
  UPDATEDPS             = 18L,
  UDP_NEW               = 19L,
  AP_CONFIG_NEW         = 20L,
  GET_LOCAL_TIME        = 28L,
  WEATHER_OPEN          = 32L,
  WEATHER_DATA          = 33L,
  STATE_UPLOAD_SYN      = 34L,
  STATE_UPLOAD_SYN_RECV = 35L,
  HEART_BEAT_STOP       = 37L,
  STREAM_TRANS          = 38L,
  GET_WIFI_STATUS       = 43L,
  WIFI_CONNECT_TEST     = 44L,
  GET_MAC               = 45L,
  GET_IR_STATUS         = 46L,
  IR_TX_RX_TEST         = 47L,
  LAN_GW_ACTIVE         = 240L,
  LAN_SUB_DEV_REQUEST   = 241L,
  LAN_DELETE_SUB_DEV    = 242L,
  LAN_REPORT_SUB_DEV    = 243L,
  LAN_SCENE             = 244L,
  LAN_PUBLISH_CLOUD_CONFIG = 245L,
  LAN_PUBLISH_APP_CONFIG   = 246L,
  LAN_EXPORT_APP_CONFIG    = 247L,
  LAN_PUBLISH_SCENE_PANEL  = 248L,
  LAN_REMOVE_GW        = 249L,
  LAN_CHECK_GW_UPDATE  = 250L,
  LAN_GW_UPDATE        = 251L,
  LAN_SET_GW_CHANNEL   = 252L
)

#' Protocol version constants
#' @export
TUYA_PROTO <- list(
  V31 = 0L,
  V33 = 1L,
  V34 = 2L,
  V35 = 3L
)

#' Session state constants
#' @export
TUYA_SESSION <- list(
  INVALID     = 0L,
  STARTING    = 1L,
  FINALIZING  = 2L,
  ESTABLISHED = 3L
)

#' Socket state constants
#' @export
TUYA_SOCKET <- list(
  NO_SUCH_HOST  = 0L,
  NO_SOCK_AVAIL = 1L,
  FAILED        = 2L,
  DISCONNECTED  = 3L,
  CONNECTING    = 4L,
  CONNECTED     = 5L,
  READY         = 6L,
  RECEIVING     = 7L
)

#' General constants
#' @export
TUYA_CONST <- list(
  DEFAULT_PORT        = 6668L,
  BUFSIZE             = 1024L,
  DEFAULT_RETRY_LIMIT = 5L,
  DEFAULT_RETRY_DELAY_MS = 100L
)

# ==================================================================
#  0.2.0: the idiomatic layer, over the raw layer seatuya_ffi
# ==================================================================
#
#   d <- seatuya_open(device_id, "192.168.1.50", local_key, "3.5")
#   dps <- d$refresh()               # list(`1` = TRUE, `2` = 450L, `3` = "hello")
#   d$set(1, TRUE)                   # one data point
#   d$write(list(`1` = TRUE, `2` = 500))   # several, in one frame
#   d$close()                        # or let it be collected
#   k <- seatuya_from_config("sousvide")   # from seatuya.conf
#
# A failed call signals a condition of class "seatuya_error", whose $code
# is the TUYA_ERR_* status.

# a seatuya_error condition for status CODE, from WHAT
seatuya_error <- function(code, what = NULL) {
  msg <- seatuya_ffi$tuya_errstr(as.integer(code))
  if (is.null(msg)) msg <- paste("error", code)
  if (!is.null(what)) msg <- paste0(what, ": ", msg)
  structure(class = c("seatuya_error", "error", "condition"),
            list(message = msg, call = NULL, code = as.integer(code)))
}

# RC when it is not negative; else signal a seatuya_error
.seatuya_check <- function(rc, what = NULL) {
  if (rc < 0) stop(seatuya_error(rc, what))
  invisible(rc)
}

#' "3.5" (or a TUYA_PROTO_* value) as a TUYA_PROTO_* value.
#' @export
seatuya_protocol <- function(version) {
  if (is.numeric(version)) return(as.integer(version))
  r <- seatuya_ffi$tuya_protocol_parse(version)
  .seatuya_check(r$value, sprintf('protocol "%s"', version))
  r$out
}

#' seatuya.conf (seatuya.conf(5)) at PATH (NULL: the usual place), or a
#' tinytuya.json: $get(table, key), $close().
#' @export
seatuya_config <- function(path = NULL, tinytuya = FALSE) {
  c <- if (tinytuya) seatuya_ffi$tuya_conf_load_tinytuya(path)
       else seatuya_ffi$tuya_conf_load(path)
  if (is.null(c)) stop("seatuya: no memory for the configuration", call. = FALSE)
  err <- seatuya_ffi$tuya_conf_error(c)
  if (!is.null(err)) {
    seatuya_ffi$tuya_conf_free(c)
    stop(err, call. = FALSE)
  }
  self <- new.env(parent = emptyenv())
  # KEY in [TABLE] (NULL: tinytuya.json's top level), or NULL
  self$get <- function(table, key) seatuya_ffi$tuya_conf_get(c, table, key)
  self$close <- function() invisible(seatuya_ffi$tuya_conf_free(c))
  class(self) <- "seatuya_config"
  self
}

# one data point's value, by position I: TRUE/FALSE, an integer, a
# number, a string, or the JSON text of an object (class "seatuya_json")
.seatuya_value_at <- function(h, i) {
  F <- seatuya_ffi
  t <- F$tuya_dp_type_at(h, i)
  if (t == F$TUYA_VAL_BOOL) return(F$tuya_dp_int_at(h, i) != 0L)
  if (t == F$TUYA_VAL_INT) return(F$tuya_dp_int_at(h, i))
  if (t == F$TUYA_VAL_NUMBER) return(as.numeric(F$tuya_dp_str_at(h, i)))
  if (t == F$TUYA_VAL_JSON) return(structure(F$tuya_dp_str_at(h, i), class = "seatuya_json"))
  if (t == F$TUYA_VAL_STR) return(F$tuya_dp_str_at(h, i))
  NULL
}

# the device object around handle H
.seatuya_device <- function(h) {
  F <- seatuya_ffi
  self <- new.env(parent = emptyenv())
  # the raw handle, for seatuya_ffi's calls: the layers stay open
  self$handle <- function() h
  # free the device (and its trace function); it may be called more than once
  self$close <- function() invisible(F$tuya_free(h))
  self$reconnect <- function() invisible(.seatuya_check(F$tuya_reconnect_rc(h), "reconnect"))
  self$disconnect <- function() invisible(F$tuya_disconnect(h))
  self$device_id <- function() F$tuya_device_id(h)
  self$local_key <- function() F$tuya_local_key(h)
  self$host <- function() F$tuya_host(h)
  # the protocol's name, "3.5"
  self$protocol <- function() F$tuya_protocol_name(F$tuya_protocol(h))
  self$session <- function() F$tuya_session(h)
  self$socket <- function() F$tuya_socket(h)
  # the socket, or -1
  self$fd <- function() F$tuya_fd(h)
  self$is_connected <- function() F$tuya_fd(h) >= 0
  self$is_established <- function() F$tuya_session(h) == F$TUYA_SESSION_ESTABLISHED
  self$timeout_ms <- function() F$tuya_timeout(h)
  self$set_timeout_ms <- function(ms) invisible(.seatuya_check(F$tuya_set_timeout(h, ms), "timeout"))
  self$set_retry <- function(limit, delay_ms) invisible(.seatuya_check(F$tuya_set_retry(h, limit, delay_ms), "retry"))
  # the data points the last exchange left: a list named by their numbers
  self$dps <- function() {
    n <- F$tuya_dp_count(h)
    if (n == 0L) return(list())
    i <- seq_len(n) - 1L
    v <- lapply(i, function(k) .seatuya_value_at(h, k))
    names(v) <- vapply(i, function(k) as.character(F$tuya_dp_id_at(h, k)), "")
    v
  }
  # ask the device for its data points
  self$refresh <- function() {
    .seatuya_check(F$tuya_refresh(h), "refresh")
    self$dps()
  }
  # one data point's value, or NULL
  self$get <- function(dp) {
    i <- F$tuya_dp_index(h, dp)
    if (i < 0L) NULL else .seatuya_value_at(h, i)
  }
  # write one data point
  self$set <- function(dp, value) {
    v <- list(value)
    names(v) <- as.character(dp)
    self$write(v)
  }
  # write a list named by data point numbers, in one frame, in the order
  # of their numbers: TRUE/FALSE as a boolean, a whole number as an
  # integer, any other number as a number, anything else as a string
  self$write <- function(values) {
    .seatuya_check(F$tuya_write_begin(h), "write")
    ok <- FALSE
    on.exit(if (!ok) F$tuya_write_abort(h))
    dps <- as.integer(names(values))
    for (k in order(dps)) {
      dp <- dps[[k]]
      v <- values[[k]]
      rc <- if (is.logical(v)) F$tuya_write_bool(h, dp, isTRUE(v))
            else if (is.numeric(v) && v == round(v) && abs(v) < 2^31) F$tuya_write_int(h, dp, as.integer(v))
            else if (is.numeric(v)) F$tuya_write_double(h, dp, v)
            else F$tuya_write_str(h, dp, as.character(v))
      .seatuya_check(rc, paste("dp", dp))
    }
    ok <- TRUE
    invisible(.seatuya_check(F$tuya_write_commit(h), "write"))
  }
  # send a heartbeat and wait for its answer
  self$ping <- function() invisible(.seatuya_check(F$tuya_ping(h), "ping"))
  # the last answer as the device sent it, or NULL
  self$status_json <- function() F$tuya_status_json(h)
  # an encrypted frame for CMD, with PAYLOAD (NULL: the command's own)
  self$frame_build <- function(cmd, payload = NULL) {
    r <- F$tuya_frame_build(h, cmd, payload, F$TUYA_MAX_FRAME)
    .seatuya_check(r$value, "frame_build")
    r[[2]]
  }
  # decrypt a received frame and keep its data points
  self$frame_decode <- function(frame) invisible(.seatuya_check(F$tuya_frame_decode(h, frame), "frame_decode"))
  # send bytes as they are; how many were sent
  self$send_raw <- function(bytes) .seatuya_check(F$tuya_send_raw(h, bytes), "send_raw")
  # receive one whole frame
  self$recv_frame <- function(minsize = 0L) {
    r <- F$tuya_recv_frame(h, F$TUYA_MAX_FRAME, minsize)
    .seatuya_check(r$value, "recv_frame")
    r[[2]]
  }
  # FN(sent, frame) for every frame sent (TRUE) or received; NULL stops it
  self$trace <- function(fn) {
    F$tuya_set_trace(h, if (is.null(fn)) NULL else function(tx, frame) fn(tx != 0L, frame))
    invisible(NULL)
  }
  class(self) <- "seatuya_device"
  self
}

#' A device, connected to HOST (port = 0: the default) in protocol VERSION,
#' unless connect = FALSE.
#' @export
seatuya_open <- function(device_id, host, local_key, version = "3.3",
                         port = 0L, timeout_ms = NULL, connect = TRUE) {
  F <- seatuya_ffi
  r <- F$tuya_new(seatuya_protocol(version))
  .seatuya_check(r$value, "tuya_new")
  h <- r$out
  ok <- FALSE
  on.exit(if (!ok) F$tuya_free(h))
  .seatuya_check(F$tuya_set_credentials(h, device_id, local_key), "credentials")
  if (!is.null(timeout_ms)) .seatuya_check(F$tuya_set_timeout(h, timeout_ms), "timeout")
  if (connect) .seatuya_check(F$tuya_connect_port(h, host, port), paste("connect", host))
  ok <- TRUE
  .seatuya_device(h)
}

#' The device [NAME] of seatuya.conf at PATH (NULL: the usual place).
#' @export
seatuya_from_config <- function(name, path = NULL, ...) {
  c <- seatuya_config(path)
  v <- lapply(c("device_id", "ip", "local_key", "version"), function(k) c$get(name, k))
  c$close()
  names(v) <- c("device_id", "ip", "local_key", "version")
  missing <- names(v)[1:3][vapply(v[1:3], is.null, TRUE)]
  if (length(missing)) stop(sprintf("seatuya: [%s] lacks %s", name, paste(missing, collapse = " ")), call. = FALSE)
  seatuya_open(v$device_id, v$ip, v$local_key, if (is.null(v$version)) "3.3" else v$version, ...)
}

#' @export
print.seatuya_device <- function(x, ...) {
  h <- x$handle()
  cat(sprintf("<seatuya_device %s>\n", tryCatch(
    sprintf("%s at %s, protocol %s", x$device_id(), x$host(), x$protocol()),
    error = function(e) "closed")))
  invisible(x)
}
