#!/usr/bin/env Rscript
# example.R -- the R binding, read-only: Rscript example.R, beside the
# glue built with
#   R CMD SHLIB -o seatuya_r.so seatuya_r.c seatuya_ffi.c -lseatuya
# with TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION set.
# (Installed as a package, library(seatuya) replaces the first two lines.)
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

source("seatuya.R")
seatuya.init("seatuya_r.so")

device_id <- Sys.getenv("TUYA_DEVICE_ID", "0123456789abcdef01234567")
local_key <- Sys.getenv("TUYA_LOCAL_KEY", "0123456789abcdef")
ip        <- Sys.getenv("TUYA_IP", "192.168.1.50")
ver       <- Sys.getenv("TUYA_VERSION", "3.4")

cat("seatuya version:", tuya_version(), "\n")

d <- seatuya_open(device_id, ip, local_key, ver)
dps <- d$refresh()
for (dp in names(dps)) cat("dp ", dp, ": ", format(dps[[dp]]), "\n", sep = "")
d$close()
