# test_r.R -- the R binding (bindings/r) against tests/fakedev: the
# scenario every binding's test follows.  Run by tests/bindings.sh as
#   Rscript test_r.R BINDINGS GLUE.so
# with FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.
# ISC licence: see COPYING.

args <- commandArgs(trailingOnly = TRUE)
bindings <- args[[1]]
source(file.path(bindings, "r", "seatuya.R"), chdir = FALSE)
seatuya.init(args[[2]])
F <- seatuya_ffi

KEY <- "0123456789abcdef"
DEV <- "bfa1b2c3d4e5f60718293a"
tmp <- Sys.getenv("TMPDIR_BIND", ".")
failed <- 0L

show <- function(v) paste(deparse(v, control = c("keepNA", "niceNames")), collapse = "")

check <- function(name, got, want) {
  if (identical(got, want)) {
    cat("PASS:", name, "\n")
  } else {
    cat("FAIL: ", name, ": got ", show(got), ", want ", show(want), "\n", sep = "")
    failed <<- failed + 1L
  }
}

# a fakedev, started and ready: its pid and its pipe
fake <- function(version, log) {
  cmd <- sprintf("echo $$; exec '%s' -v %s -k %s -i %s -l '%s' -t 60 -s '%s'",
                 Sys.getenv("FAKEDEV"), version, KEY, DEV, log,
                 '{"1":false,"2":-5,"3":"hello","4":2.5}')
  p <- pipe(cmd, "r")
  pid <- as.integer(readLines(p, 1))
  readLines(p, 1)                         # "ready"
  list(pid = pid, pipe = p)
}

stop_fake <- function(f) {
  tools::pskill(f$pid)
  close(f$pipe)
}

controls <- function(log) {
  l <- readLines(log, warn = FALSE)
  l <- l[grepl(" CONTROL ", l)]
  trimws(sub("^\\S+\\s+", "", l))
}

code <- function(expr) {
  tryCatch({ force(expr); 0L }, seatuya_error = function(e) e$code)
}

check("version", tuya_version(), "0.2.0")
check("enum", c(F$TUYA_ERR_TIMEOUT, F$Protocol[["V35"]], TUYA_PROTO$V35), c(-6L, 3L, 3L))
check("errstr", conditionMessage(seatuya_error(-6L)), F$tuya_errstr(-6L))
check("a bad version", code(seatuya_open(DEV, "127.0.0.1", KEY, "9.9")), F$TUYA_ERR_INVAL)

for (v in c("3.3", "3.5")) {
  log <- file.path(tmp, sprintf("fake-r-%s.log", v))
  check(paste(v, "refused"), code(seatuya_open(DEV, "127.0.0.1", KEY, v)), F$TUYA_ERR_CONNECT)

  f <- fake(v, log)
  d <- seatuya_open(DEV, "127.0.0.1", KEY, v)
  check(paste(v, "established"), d$is_established(), TRUE)
  check(paste(v, "device_id"), d$device_id(), DEV)
  check(paste(v, "protocol"), d$protocol(), v)
  check(paste(v, "refresh"), d$refresh(), list(`1` = FALSE, `2` = -5L, `3` = "hello", `4` = 2.5))
  check(paste(v, "get(3)"), d$get(3), "hello")
  check(paste(v, "absent"), d$get(99), NULL)
  d$set(1, TRUE)
  d$write(list(`3` = "world", `2` = 450))
  check(paste(v, "after the writes"), d$refresh(), list(`1` = TRUE, `2` = 450L, `3` = "world", `4` = 2.5))
  seen <- character()
  d$trace(function(sent, frame) seen <<- c(seen, paste0(if (sent) "out" else "in",
                                                         if (length(frame) > 20) " frame" else "")))
  d$ping()
  d$trace(NULL)
  check(paste(v, "trace: the heartbeat out, its answer in"), seen, c("out frame", "in frame"))
  fr <- d$frame_build(F$TUYA_CMD_DP_QUERY)
  d$send_raw(fr)
  d$frame_decode(d$recv_frame(30L))
  check(paste(v, "frames by hand"), d$get(3), "world")
  check(paste(v, "status_json"), grepl('"world"', d$status_json()), TRUE)
  d$close()
  d$close()

  # v1's functions on the same fake
  old <- tuya_create(DEV, "127.0.0.1", KEY, v)
  check(paste(v, "v1 is_connected"), tuya_is_connected(old), TRUE)
  check(paste(v, "v1 status"), grepl('"world"', tuya_status(old)), TRUE)
  tuya_turn_off(old, 1L)
  tuya_set_value(old, 2L, 7L)
  check(paste(v, "v1 get_protocol"), tuya_get_protocol(old),
        if (v == "3.3") TUYA_PROTO$V33 else TUYA_PROTO$V35)
  tuya_destroy(old)
  stop_fake(f)
  check(paste(v, "the device received"), controls(log),
        c("CONTROL 1=true", 'CONTROL 2=450 3="world"', "CONTROL 1=false", "CONTROL 2=7"))
}

# the handshake a step at a time, through the raw layer
local({
  f <- fake("3.5", file.path(tmp, "fake-r-hs.log"))
  r <- F$tuya_new(F$TUYA_PROTO_V35)
  check("hs new", r$value, 0L)
  h <- r$out
  F$tuya_set_credentials(h, DEV, KEY)
  check("hs connect_tcp", F$tuya_connect_tcp(h, "127.0.0.1", 0L), 0L)
  check("hs session_begin", F$tuya_session_begin(h), 0L)
  a <- F$tuya_recv_frame(h, 4096L, 0L)
  check("hs answer", a$value > 0L, TRUE)
  check("hs session_end", F$tuya_session_end(h, a[[2]]), 0L)
  check("hs established", F$tuya_session(h), F$TUYA_SESSION_ESTABLISHED)
  F$tuya_free(h)
  F$tuya_free(h)                          # freed already: nothing
  stop_fake(f)
})

# seatuya.conf
local({
  conf <- file.path(tmp, "seatuya-r.conf")
  writeLines(c("[kitchen]", sprintf('device_id = "%s"', DEV), sprintf('local_key = "%s"', KEY),
               'ip = "127.0.0.1"', 'version = "3.3"'), conf)
  f <- fake("3.3", file.path(tmp, "fake-r-conf.log"))
  d <- seatuya_from_config("kitchen", conf)
  check("conf: from_config", d$refresh()[["3"]], "hello")
  rm(d)
  invisible(gc())                         # the finalizer frees it
  stop_fake(f)
  c <- seatuya_config(conf)
  check("conf: get", c$get("kitchen", "version"), "3.3")
  check("conf: absent key", c$get("kitchen", "nothing"), NULL)
  c$close()
  c$close()
  check("conf: absent file", tryCatch({ seatuya_config(file.path(tmp, "absent.conf")); FALSE },
                                      error = function(e) TRUE), TRUE)
})

cat(failed, "failed\n")
quit(status = if (failed > 0L) 1L else 0L)
