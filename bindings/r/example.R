#!/usr/bin/env Rscript
# example.R -- the R binding, read-only: open the device [sousvide] of
# seatuya.conf (or the one named by TUYA_CONF_NAME), read its data points,
# close.  Rscript example.R, beside the glue built with
#   R CMD SHLIB -o seatuya.so seatuya_ffi.c -lseatuya
# (Installed as a package, library(seatuya) replaces the first two lines.)
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

source("seatuya.R")
seatuya.init("seatuya.so")

cat("seatuya version:", seatuya_ffi$tuya_version(), "\n")

d <- tryCatch(seatuya_from_config(Sys.getenv("TUYA_CONF_NAME", "sousvide")),
              error = function(e) { message("seatuya: ", conditionMessage(e)); quit(status = 1L) })
cat("protocol", d$protocol(), "\n")
dps <- d$refresh()
for (dp in names(dps)) cat("  dp ", dp, ": ", format(dps[[dp]]), "\n", sep = "")
d$close()
