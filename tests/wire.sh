#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# wire.sh -- every call of the API, on the wire, against the fake
# device (tests/fake/fakedev.c), compared with tests/wire.expected.  See
# test_wire.c for what it pins and why.
#
#     sh tests/wire.sh [update]
#
# Run by make check from the build's tests directory.  Skips (77) when
# port 6668 on 127.0.0.1 is taken.

: "${srcdir:=.}"
mode=$1
[ -x ./test_wire ] && [ -x ./fakedev ] || { echo "wire.sh: build test_wire and fakedev first"; exit 1; }
if command -v ss > /dev/null 2>&1 && ss -ltn 2> /dev/null | grep -q '127\.0\.0\.1:6668 \|\*:6668 \|0\.0\.0\.0:6668 '; then
	echo "wire.sh: port 6668 is in use; skipped"
	exit 77
fi

logs=$(mktemp -d) || exit 1
trap 'rm -r "$logs"' EXIT
# a run takes about a minute; one that takes five has hung somewhere, and
# make check must not hang with it: the last line of wire.out says where
if command -v timeout > /dev/null 2>&1; then limit="timeout 300"; else limit=; fi
$limit ./test_wire ./fakedev "$srcdir/wire.conf" "$logs" > wire.out 2>&1 || {
	rc=$?
	if [ "$rc" = 124 ]; then
		echo "FAIL: test_wire hung; its last line: $(tail -1 wire.out)"
	else
		echo "FAIL: test_wire exited $rc"
	fi
	exit 1
}
if grep -q 'the fake did not start' wire.out; then
	echo "wire.sh: the fake could not listen on 6668; skipped"
	exit 77
fi
if [ "$mode" = update ]; then
	cp wire.out "$srcdir/wire.expected"
	echo "wire.sh: updated ($(wc -l < wire.out) lines)"
	exit 0
fi
diff -u "$srcdir/wire.expected" wire.out && echo "wire: $(wc -l < wire.out) lines, unchanged"
