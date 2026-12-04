#!/bin/sh
# bindings.sh -- each language binding's test (tests/bindings/test_LANG.*)
# against tests/fakedev, for every language whose toolchain is installed;
# the others are reported as skipped.  Exit 77 (skipped) when none could
# run.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
: "${srcdir:=.}"
BINDINGS=$(cd "$srcdir/../bindings" && pwd) || exit 1
FAKEDEV=$PWD/fakedev
export BINDINGS FAKEDEV
ran=0 bad=0

lang() {        # NAME TOOL COMMAND...
	name=$1 tool=$2
	shift 2
	if ! command -v "$tool" >/dev/null 2>&1; then
		echo "SKIP: $name ($tool is not installed)"
		return
	fi
	ran=$((ran + 1))
	if "$@"; then
		echo "PASS: $name"
	else
		echo "FAIL: $name"
		bad=1
	fi
}

lang python python3 python3 -I "$srcdir/bindings/test_python.py"

[ "$ran" -gt 0 ] || exit 77
exit $bad
