#!/usr/bin/env python3
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
"""example.py -- the Python binding, read-only: connect, read the data
points, close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and
TUYA_VERSION, or TUYA_CONF_NAME for a device in seatuya.conf."""

import os
import sys

import seatuya

print("seatuya", seatuya.version())
try:
    name = os.environ.get("TUYA_CONF_NAME")
    if name:
        d = seatuya.Device.from_config(name)
    else:
        d = seatuya.Device(os.environ.get("TUYA_DEVICE_ID", "0123456789abcdef01234567"),
                           os.environ.get("TUYA_IP", "192.168.1.50"),
                           os.environ.get("TUYA_LOCAL_KEY", "0123456789abcdef"),
                           os.environ.get("TUYA_VERSION", "3.4"))
    with d:
        print("protocol", d.protocol.name, "session", d.session.name)
        for dp, value in sorted(d.refresh().items()):
            print(f"  dp {dp}: {value!r}")
except seatuya.Error as e:
    print("seatuya:", e, file=sys.stderr)
    sys.exit(1)
