#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# abi.sh -- pins seatuya's interface: every declaration in
# include/seatuya.h (prototypes, enums and their values, typedefs), one
# statement per line, and the tuya_* symbols libseatuya.so exports.
#
#     sh tests/abi.sh SRCDIR LIBRARY           compare with tests/abi.*
#     sh tests/abi.sh SRCDIR LIBRARY update    rewrite tests/abi.*
#
# A difference fails the test: a change to the interface is made on
# purpose, with "update", and explained in the commit that makes it.
# (Pinned from v1 on 2026-12-03.  The 9 tuya_conf_* helpers beyond the
# public 4 are exported only by accident; plan step C5 hides them.)

# under make check, with no arguments: the source and the built library
src=${1:-${srcdir:-.}/..} lib=${2:-../src/.libs/libseatuya.so} mode=$3
[ -f "$src/include/seatuya.h" ] || { echo "usage: abi.sh SRCDIR LIBRARY [update]" >&2; exit 2; }
# the built shared library, whatever the system names it (libseatuya.so,
# libseatuya.so.2.0 on OpenBSD, libseatuya.dylib on macOS); none: a static build
resolve_lib() {
	d=$(dirname "$1")
	for f in "$1" "$d"/libseatuya.so.[0-9]* "$d"/libseatuya.dylib "$d"/libseatuya.[0-9]*.dylib; do
		if [ -f "$f" ]; then echo "$f"; return 0; fi
	done
	return 1
}
lib=$(resolve_lib "$lib") || { echo "abi.sh: no shared library (a static build)"; exit 77; }
# the C compiler: CC, else the first of cc, gcc, clang there is (not every system has "cc")
if [ -z "$CC" ]; then
	for c in cc gcc clang; do
		command -v "$c" > /dev/null 2>&1 && { CC=$c; break; }
	done
fi
: "${CC:=cc}"
command -v nm > /dev/null 2>&1 || { echo "abi.sh: no nm"; exit 77; }

# the header with its comments and preprocessor lines gone (system
# headers left out, so only what seatuya declares remains), one
# statement per line, spaces collapsed
decls() {
	grep -v '^[[:space:]]*#[[:space:]]*include' "$src/include/seatuya.h" |
	    $CC -E -P -x c - |
	    tr '\n\t' '  ' | sed 's/;/;\
/g' | sed 's/  */ /g; s/^ //; s/ $//; s/ *\([(),]\) */\1/g' | grep -v '^$'
}

syms() {
	# GNU nm reads the dynamic table; the BSDs' and macOS's read the symbol table
	# (macOS puts an underscore before each name)
	{ nm -D --defined-only "$lib" 2> /dev/null | awk '$3 ~ /^tuya_/ { print $3 }'
	  nm -g "$lib" 2> /dev/null | awk '$2 ~ /^[TDBR]$/ { n = $3; sub(/^_/, "", n); if (n ~ /^tuya_/) print n }'
	  # POSIX format (name, type, value): Solaris and illumos
	  nm -gP "$lib" 2> /dev/null | awk '$2 ~ /^[TDBR]$/ { n = $1; sub(/^_/, "", n); if (n ~ /^tuya_/) print n }'
	} | LC_ALL=C sort -u
}

tmp=$(mktemp -d) || exit 1
trap 'rm -r "$tmp"' EXIT
decls > "$tmp/decls"
syms > "$tmp/syms"
[ -s "$tmp/decls" ] || { echo "abi.sh: no declarations read (CC=$CC, src=$src)"; exit 1; }

if [ "$mode" = update ]; then
	cp "$tmp/decls" "$src/tests/abi.decls"
	cp "$tmp/syms" "$src/tests/abi.symbols"
	echo "abi.sh: updated ($(wc -l < "$tmp/decls") declarations, $(wc -l < "$tmp/syms") symbols)"
	exit 0
fi
bad=0
diff -u "$src/tests/abi.decls" "$tmp/decls" || { echo "FAIL: the header's declarations changed"; bad=1; }
diff -u "$src/tests/abi.symbols" "$tmp/syms" || { echo "FAIL: the exported symbols changed"; bad=1; }
[ $bad = 0 ] && echo "abi: $(wc -l < "$tmp/decls") declarations, $(wc -l < "$tmp/syms") symbols, unchanged"
exit $bad
