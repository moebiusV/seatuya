#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# core_wire.sh -- the C core against the fake device in 3.1, 3.3, 3.4 and
# 3.5 (core/test_core_wire.c): it passes when every call works and the
# fake, which speaks as real devices do, finds nothing to NOTE or call BAD.
#
#     sh tests/core_wire.sh
#
# Run by make check from the build's tests directory.  Skips (77) when
# port 6668 on 127.0.0.1 is taken.

[ -x ./test_core_wire ] && [ -x ./fakedev ] || { echo "core_wire.sh: build test_core_wire and fakedev first"; exit 1; }
if command -v ss > /dev/null 2>&1 && ss -ltn 2> /dev/null | grep -q '127\.0\.0\.1:6668 \|\*:6668 \|0\.0\.0\.0:6668 '; then
	echo "core_wire.sh: port 6668 is in use; skipped"
	exit 77
fi

logs=$(mktemp -d) || exit 1
trap 'rm -r "$logs"' EXIT
./test_core_wire ./fakedev "$logs"
