#
# seatuya.R -- the R binding of libseatuya: the idiomatic layer,
# seatuya_open() and the rest, over the raw layer seatuya_ffi
# (seatuya_ffi.R and its .Call glue seatuya_ffi.c, which tools/genapi
# makes from api/seatuya.api).  Copyright (c) 2026 David Walther.  ISC
# licence: see COPYING.
#
# Build the glue:
#   R CMD SHLIB -o seatuya.so seatuya_ffi.c -lseatuya
#
# Load (in R):
#   source("seatuya.R")
#   seatuya.init()
#
# or install the package (mkpkg.sh, README.md) and library(seatuya).
#

# ------------------------------------------------------------------
#  Library loading
# ------------------------------------------------------------------

.seatuya.env <- new.env(parent = emptyenv())

# the directory this file was sourced from, where seatuya_ffi.R and the
# compiled glue are looked for
.seatuya.dir <- tryCatch(dirname(sys.frame(1)$ofile), error = function(e) ".")

#' Load the compiled glue (seatuya_ffi.c) when this file is sourced.
#'
#' @param lib_path Optional path to the compiled glue.
#'   Defaults to the path in the \code{SEATUYA_LIB} environment variable,
#'   or \code{seatuya.so} alongside this script.
#' @export
seatuya.init <- function(lib_path = NULL) {
  if (is.null(lib_path)) {
    lib_path <- Sys.getenv("SEATUYA_LIB",
      unset = file.path(.seatuya.dir, "seatuya.so"))
  }
  .seatuya.env$lib <- dyn.load(lib_path, local = TRUE)
  # the raw layer, when this file was sourced rather than installed
  if (!exists("seatuya_ffi", inherits = TRUE))
    sys.source(file.path(.seatuya.dir, "seatuya_ffi.R"), envir = globalenv())
  invisible(.seatuya.env$lib)
}

# ==================================================================
#  The idiomatic layer, over the raw layer seatuya_ffi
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

# the string a getter put in its out slot, or NULL when the library has
# none (TUYA_ERR_ABSENT or any other failure)
.seatuya_str <- function(r) if (r$value == 0L) r$out else NULL

# V as the text of a JSON number: the shortest of 15 to 17 digits that
# reads back as V, a point in every locale (sprintf takes the C locale);
# a non-finite V is refused with TUYA_ERR_INVAL
.seatuya_number_text <- function(v) {
  if (!is.finite(v))
    .seatuya_check(seatuya_ffi$TUYA_ERR_INVAL, "number")
  for (d in 15:17) {
    t <- sprintf(paste0("%.", d, "g"), v)
    if (as.numeric(t) == v) break
  }
  t
}

#' seatuya.conf (seatuya.conf(5)) at PATH (NULL: the usual place), or a
#' tinytuya.json: $get(table, key), $close().
#' @export
seatuya_config <- function(path = NULL, tinytuya = FALSE) {
  r <- if (tinytuya) seatuya_ffi$tuya_conf_load_tinytuya(path)
       else seatuya_ffi$tuya_conf_load(path)
  c <- r$out
  if (is.null(c)) stop("seatuya: no memory for the configuration", call. = FALSE)
  er <- seatuya_ffi$tuya_conf_error(c)
  err <- if (er$value == 0L) NULL else er$out
  if (!is.null(err)) {
    seatuya_ffi$tuya_conf_free(c)
    stop(err, call. = FALSE)
  }
  self <- new.env(parent = emptyenv())
  # KEY in [TABLE] (NULL: tinytuya.json's top level), or NULL
  self$get <- function(table, key) .seatuya_str(seatuya_ffi$tuya_conf_get(c, table, key))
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
  if (t == F$TUYA_VAL_NUMBER) return(as.numeric(F$tuya_dp_str_at(h, i)$out))
  if (t == F$TUYA_VAL_JSON) return(structure(F$tuya_dp_str_at(h, i)$out, class = "seatuya_json"))
  if (t == F$TUYA_VAL_STR) return(F$tuya_dp_str_at(h, i)$out)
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
  self$reconnect <- function() invisible(.seatuya_check(F$tuya_reconnect(h), "reconnect"))
  self$disconnect <- function() invisible(F$tuya_disconnect(h))
  self$device_id <- function() .seatuya_str(F$tuya_device_id(h))
  self$local_key <- function() .seatuya_str(F$tuya_local_key(h))
  self$host <- function() .seatuya_str(F$tuya_host(h))
  # the protocol's name, "3.5"
  self$protocol <- function() F$tuya_protocol_name(F$tuya_protocol(h))$out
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
            else if (is.numeric(v)) F$tuya_write_number(h, dp, .seatuya_number_text(v))
            else F$tuya_write_str(h, dp, as.character(v))
      .seatuya_check(rc, paste("dp", dp))
    }
    ok <- TRUE
    invisible(.seatuya_check(F$tuya_write_commit(h), "write"))
  }
  # send a heartbeat and wait for its answer
  self$ping <- function() invisible(.seatuya_check(F$tuya_ping(h), "ping"))
  # the last answer as the device sent it, or NULL
  self$status_json <- function() .seatuya_str(F$tuya_status_json(h))
  # an encrypted frame for CMD, with PAYLOAD (NULL: the command's own)
  self$frame_build <- function(cmd, payload = NULL) {
    r <- F$tuya_frame_build(h, cmd, payload, F$TUYA_MAX_FRAME)
    .seatuya_check(r$value, "frame_build")
    r[[2]]
  }
  # decrypt a received frame and keep its data points
  self$frame_decode <- function(frame) invisible(.seatuya_check(F$tuya_frame_decode(h, frame), "frame_decode"))
  # send bytes as they are; how many were sent
  self$send_raw <- function(bytes) .seatuya_check(F$tuya_send(h, bytes), "send_raw")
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
  r <- F$tuya_new(F$tuya_protocol_name(seatuya_protocol(version))$out)
  .seatuya_check(r$value, "tuya_new")
  h <- r$out
  ok <- FALSE
  on.exit(if (!ok) F$tuya_free(h))
  .seatuya_check(F$tuya_set_credentials(h, device_id, local_key), "credentials")
  if (!is.null(timeout_ms)) .seatuya_check(F$tuya_set_timeout(h, timeout_ms), "timeout")
  if (connect) .seatuya_check(F$tuya_connect(h, host, port), paste("connect", host))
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
