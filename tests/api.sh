#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# api.sh -- include/seatuya.h is exactly what tools/genapi makes of
# api/seatuya.api, and genapi reads tests/api/*.api as it should.  The header is never edited by hand: change the
# description and run make api (POLICIES 3.11).
: "${srcdir:=.}" "${GENAPI:=tools/genapi}"
[ -x "$GENAPI" ] || { echo "api.sh: build tools/genapi first"; exit 1; }
tmp=$(mktemp) || exit 1
syms=$(mktemp) || exit 1
trap 'rm -f "$tmp" "$syms"' EXIT
rm -f "$syms"
"$GENAPI" -s "$syms" "$srcdir/api/seatuya.api" > "$tmp" || exit 1
bad=0
if cmp -s "$tmp" "$srcdir/include/seatuya.h"; then
	echo "api: include/seatuya.h is what api/seatuya.api makes"
else
	diff -u "$srcdir/include/seatuya.h" "$tmp"
	echo "FAIL: include/seatuya.h differs from what api/seatuya.api makes: run make api"
	bad=1
fi
# each generated binding, as make api writes it
for b in python=bindings/python/seatuya_ffi.py cpp=bindings/cpp/seatuya_gen.hpp \
    rust=bindings/rust/src/sys.rs rustchecked=bindings/rust/src/checked.rs ruby=bindings/ruby/seatuya_ffi.rb \
    js=bindings/node/seatuya_ffi.js ts=bindings/node/seatuya_ffi.d.ts \
    java=bindings/java/org/seatuya/SeatuyaFFI.java csharp=bindings/csharp/SeatuyaFFI.g.cs \
    go=bindings/go/raw/raw.go gocb=bindings/go/raw/callbacks.go \
    php=bindings/php/SeatuyaFFI.php swift=bindings/swift/Seatuya/SeatuyaFFI.swift \
    swiftshim=bindings/swift/CSeatuya/shim.h lua=bindings/lua/seatuya_ffi.lua \
    perl=bindings/perl/SeatuyaFFI.pm r=bindings/r/seatuya_ffi.R rc=bindings/r/seatuya_ffi.c \
    dart=bindings/dart/lib/seatuya_ffi.dart ada=bindings/ada/seatuya_ffi.ads \
    adabody=bindings/ada/seatuya_ffi.adb haskell=bindings/haskell/Seatuya/FFI.hs \
    ocaml=bindings/ocaml/seatuya_ffi.ml ocamlc=bindings/ocaml/seatuya_ffi_stubs.c \
    tcl=bindings/tcl/seatuya_ffi.c guile=bindings/guile/seatuya/ffi.scm \
    fortran=bindings/fortran/seatuya_ffi.f90 d=bindings/d/seatuya/ffi.d \
    cl=bindings/common-lisp/seatuya-ffi.lisp erlnif=bindings/erlang/c_src/seatuya_nif.c \
    erlang=bindings/erlang/src/seatuya_nif.erl erlhrl=bindings/erlang/include/seatuya.hrl \
    crystal=bindings/crystal/src/seatuya/lib.cr pascal=bindings/pascal/seatuya_ffi.pas \
    vala=bindings/vala/seatuya-raw.vapi \
    racket=bindings/racket/seatuya/ffi.rkt racketchecked=bindings/racket/seatuya/checked.rkt; do
	file=${b#*=}
	"$GENAPI" -b "${b%%=*}=$tmp.bind" "$srcdir/api/seatuya.api" > /dev/null || exit 1
	if cmp -s "$tmp.bind" "$srcdir/$file"; then
		echo "api: $file is what api/seatuya.api makes"
	else
		diff -u "$srcdir/$file" "$tmp.bind" | head -40
		echo "FAIL: $file differs from what api/seatuya.api makes: run make api"
		bad=1
	fi
	rm -f "$tmp.bind"
done
if cmp -s "$syms" "$srcdir/src/seatuya.sym"; then
	echo "api: src/seatuya.sym is what api/seatuya.api makes"
else
	diff -u "$srcdir/src/seatuya.sym" "$syms"
	echo "FAIL: src/seatuya.sym differs from what api/seatuya.api makes: run make api"
	bad=1
fi

# the reader itself: each tests/api/NAME.api against NAME.out, what genapi
# writes (the header, or why it refuses the file) and its exit status
case $GENAPI in /*) ;; *) GENAPI=$PWD/$GENAPI ;; esac
n=0
for f in "$srcdir"/tests/api/*.api; do
	name=$(basename "$f" .api)
	(cd "$srcdir/tests" && { "$GENAPI" "api/$name.api" 2>&1; echo "exit $?"; }) > "$tmp"
	n=$((n + 1))
	if ! cmp -s "$tmp" "$srcdir/tests/api/$name.out"; then
		diff -u "$srcdir/tests/api/$name.out" "$tmp"
		echo "FAIL: tests/api/$name.api"
		bad=1
	fi
done
echo "api: $n descriptions read as expected"
exit $bad
