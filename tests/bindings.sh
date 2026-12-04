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

# the scratch a test may write in (logs, a seatuya.conf, a build)
TMPDIR_BIND=$PWD/bindings.tmp
rm -rf "$TMPDIR_BIND" && mkdir -p "$TMPDIR_BIND/inc/seatuya" || exit 1
cp "$srcdir/../include/seatuya.h" "$TMPDIR_BIND/inc/seatuya/" || exit 1
export TMPDIR_BIND
LIBDIR=$(dirname "$SEATUYA_LIB")

lang python python3 python3 -I "$srcdir/bindings/test_python.py"

cpp() {
	${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -I"$TMPDIR_BIND/inc" -I"$BINDINGS/cpp" \
	    -o "$TMPDIR_BIND/test_cpp" "$srcdir/bindings/test_cpp.cpp" \
	    "$SEATUYA_LIB" -Wl,-rpath,"$LIBDIR" && "$TMPDIR_BIND/test_cpp"
}
lang c++ "${CXX:-c++}" cpp

rust() {
	rustc --edition 2021 -D warnings --crate-type rlib --crate-name seatuya \
	    -o "$TMPDIR_BIND/libseatuya.rlib" "$BINDINGS/rust/src/lib.rs" \
	    -L native="$LIBDIR" &&
	rustc --edition 2021 -D warnings -o "$TMPDIR_BIND/test_rust" \
	    --extern seatuya="$TMPDIR_BIND/libseatuya.rlib" -L native="$LIBDIR" \
	    -C link-args=-Wl,-rpath,"$LIBDIR" "$srcdir/bindings/test_rust.rs" &&
	"$TMPDIR_BIND/test_rust"
}
lang rust rustc rust

ruby_() {
	ruby -e 'require "ffi"' 2>/dev/null || { echo "(the ffi gem is not installed)"; return 1; }
	ruby "$srcdir/bindings/test_ruby.rb"
}
if command -v ruby >/dev/null 2>&1 && ! ruby -e 'require "ffi"' 2>/dev/null; then
	echo "SKIP: ruby (the ffi gem is not installed)"
else
	lang ruby ruby ruby_
fi

rm -rf "$TMPDIR_BIND"

[ "$ran" -gt 0 ] || exit 77
exit $bad
