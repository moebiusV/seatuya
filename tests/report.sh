#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# seatuya-report against a fake HTTPS transport (tests/report/fake_https.c, loaded in place of
# libseatuya_cloud through SEATUYA_CLOUD_LIB), with seatuya-collect receiving what it sends.
SEATUYA_CLOUD_LIB=$FAKE_HTTPS
FAKE_MODEL=$REPORT_SRC/cloud/isv300w-thing-model.json
export SEATUYA_CLOUD_LIB FAKE_MODEL
LD_LIBRARY_PATH=$(dirname "$REPORT_PROG")/src/.libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}
export LD_LIBRARY_PATH
exec sh "$REPORT_SRC/report/run.sh" "$REPORT_PROG" "$COLLECT_PROG"
