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

# ONLY="python rust" runs those languages alone, SKIP="c# f#" leaves those out
# (names as reported)
lang() {        # NAME TOOL COMMAND...
	name=$1 tool=$2
	shift 2
	case " ${ONLY:-} " in "  "|*" $name "*) ;; *) return ;; esac
	case " ${SKIP:-} " in *" $name "*) echo "SKIP: $name (left out by SKIP)"; return ;; esac
	if ! command -v "$tool" >/dev/null 2>&1; then
		echo "SKIP: $name ($tool is not installed)"
		return
	fi
	if [ "$tool" = dotnet ] && ! dotnet --list-runtimes 2>/dev/null | grep -q .; then
		echo "SKIP: $name (no .NET runtime is installed)"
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

# the built shared library, whatever the system names it (libseatuya.so,
# libseatuya.so.2.0 on OpenBSD, libseatuya.dylib on macOS); none: a static build
resolve_lib() {
	d=$(dirname "$1")
	for f in "$1" "$d"/libseatuya.so.[0-9]* "$d"/libseatuya.dylib "$d"/libseatuya.[0-9]*.dylib; do
		if [ -f "$f" ]; then echo "$f"; return 0; fi
	done
	return 1
}

# the scratch a test may write in (logs, a seatuya.conf, a build)
TMPDIR_BIND=$PWD/bindings.tmp
rm -rf "$TMPDIR_BIND" && mkdir -p "$TMPDIR_BIND/inc/seatuya" || exit 1
cp "$srcdir/../include/seatuya.h" "$TMPDIR_BIND/inc/seatuya/" || exit 1
export TMPDIR_BIND
SEATUYA_LIB=$(resolve_lib "$SEATUYA_LIB") || { echo "SKIP: no shared library (a static build)"; exit 77; }
export SEATUYA_LIB
LIBDIR=$(dirname "$SEATUYA_LIB")
# macOS: an install name that is an absolute path (/usr/local/lib/...) ignores rpath
DYLD_LIBRARY_PATH=$LIBDIR${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}
export DYLD_LIBRARY_PATH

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

# koffi: in bindings/node/node_modules (npm install there), or on NODE_PATH
if command -v node >/dev/null 2>&1 &&
    ! node -e 'require.resolve("koffi", { paths: [process.argv[1]].concat((process.env.NODE_PATH || "").split(":")) })' \
	"$BINDINGS/node" 2>/dev/null; then
	echo "SKIP: javascript (koffi is not installed: npm install in bindings/node)"
else
	lang javascript node node "$srcdir/bindings/test_node.js"
fi

# Java: the binding and the test compiled together, run with native access
java_() {
	d=$TMPDIR_BIND/java
	mkdir -p "$d"
	javac -Xlint:all,-restricted -Werror -d "$d" "$BINDINGS"/java/org/seatuya/*.java \
	    "$srcdir/bindings/TestJava.java" &&
	java --enable-native-access=ALL-UNNAMED -cp "$d" TestJava
}
if command -v javac >/dev/null 2>&1 && [ "$(javac -version 2>&1 | sed 's/^javac \([0-9]*\).*/\1/')" -lt 22 ]; then
	echo "SKIP: java (the FFM API needs Java 22 or later)"
else
	lang java javac java_
fi

# C#: the binding and the test built together (warnings are errors) for
# the .NET the SDK here targets, offline
csharp_() {
	d=$TMPDIR_BIND/cs
	mkdir -p "$d"
	src=$(cd "$srcdir" && pwd) bnd=$(cd "$BINDINGS" && pwd)
	tfm=net$(dotnet --version | sed 's/^\([0-9]*\).*/\1/').0
	cat > "$d/TestCSharp.csproj" <<EOF
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>$tfm</TargetFramework>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <Nullable>enable</Nullable>
    <TreatWarningsAsErrors>true</TreatWarningsAsErrors>
    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="$bnd/csharp/SeatuyaFFI.g.cs" />
    <Compile Include="$bnd/csharp/Device.cs" />
    <Compile Include="$src/bindings/TestCSharp.cs" />
  </ItemGroup>
</Project>
EOF
	DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1 \
	    dotnet build -nologo -v q -o "$d/out" "$d/TestCSharp.csproj" >"$d/build.log" 2>&1 ||
	    { cat "$d/build.log"; return 1; }
	"$d/out/TestCSharp"
}
lang c# dotnet csharp_

# F#: the module Seatuya.FSharp.Tuya over the C# binding, every warning an
# error; the example built with it
fsharp_() {
	d=$TMPDIR_BIND/fs
	mkdir -p "$d"
	src=$(cd "$srcdir" && pwd) bnd=$(cd "$BINDINGS" && pwd)
	tfm=net$(dotnet --version | sed 's/^\([0-9]*\).*/\1/').0
	cat > "$d/SeatuyaCs.csproj" <<EOF
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>$tfm</TargetFramework>
    <AssemblyName>Seatuya</AssemblyName>
    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>
    <Nullable>enable</Nullable>
    <TreatWarningsAsErrors>true</TreatWarningsAsErrors>
    <EnableDefaultCompileItems>false</EnableDefaultCompileItems>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="$bnd/csharp/SeatuyaFFI.g.cs" />
    <Compile Include="$bnd/csharp/Device.cs" />
  </ItemGroup>
</Project>
EOF
	for m in TestFSharp Example; do
		if [ $m = TestFSharp ]; then main=$src/bindings/test_fsharp.fs; else main=$bnd/fsharp/Example.fs; fi
		mkdir -p "$d/$m"
		cat > "$d/$m/$m.fsproj" <<EOF
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>$tfm</TargetFramework>
    <TreatWarningsAsErrors>true</TreatWarningsAsErrors>
  </PropertyGroup>
  <ItemGroup>
    <Compile Include="$bnd/fsharp/Seatuya.fs" />
    <Compile Include="$main" />
  </ItemGroup>
  <ItemGroup>
    <ProjectReference Include="$d/SeatuyaCs.csproj" />
  </ItemGroup>
</Project>
EOF
		DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1 \
		    dotnet build -nologo -v q -o "$d/$m/out" "$d/$m/$m.fsproj" >"$d/$m/build.log" 2>&1 ||
		    { cat "$d/$m/build.log"; return 1; }
	done
	"$d/TestFSharp/out/TestFSharp"
}
lang f# dotnet fsharp_

# Go: a module of its own that points seatuya at bindings/go, built
# offline against the header in inc/ and the library in LIBDIR; gofmt and
# go vet must find nothing in the binding
go_() {
	d=$TMPDIR_BIND/go
	mkdir -p "$d"
	bnd=$(cd "$BINDINGS" && pwd)
	cp "$srcdir/bindings/test_go.go" "$d/main.go"
	printf 'module seatuyatest\n\ngo 1.21\n\nrequire seatuya v0.0.0\n\nreplace seatuya => %s/go\n' \
	    "$bnd" > "$d/go.mod"
	bad=$(gofmt -l "$bnd/go/seatuya.go" "$bnd/go/raw" "$d/main.go")
	[ -z "$bad" ] || { echo "gofmt: $bad"; return 1; }
	(cd "$d" && export GOFLAGS=-mod=mod GOPROXY=off GOTOOLCHAIN=local GOCACHE="$d/cache" \
	    CGO_CFLAGS="-I$TMPDIR_BIND/inc" CGO_LDFLAGS="-L$LIBDIR" &&
	    go vet seatuya seatuya/raw . && go build -o test_go . ) &&
	LD_LIBRARY_PATH=$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH} "$d/test_go"
}
lang go go go_

# PHP: the FFI extension, enabled for this run; every file must lint clean
php_() {
	for f in SeatuyaFFI.php Device.php example.php; do
		php -l "$BINDINGS/php/$f" >/dev/null || { echo "php -l: $f"; return 1; }
	done
	php -d ffi.enable=1 "$srcdir/bindings/test_php.php"
}
# Swift: the library's sources with no warning in language modes 5 and 6,
# the package by swift build, then the test as main.swift with them (where
# no warnings at all)
swift_() {
	d=$TMPDIR_BIND/swift
	mkdir -p "$d"
	bnd=$(cd "$BINDINGS" && pwd)
	inc="-I$bnd/swift/CSeatuya -Xcc -I$TMPDIR_BIND/inc"
	for v in 5 6; do
		swiftc -swift-version $v -warnings-as-errors -parse-as-library -typecheck \
		    -module-name Seatuya $inc "$bnd"/swift/Seatuya/*.swift || return 1
	done
	swift build -q --package-path "$bnd/swift" --scratch-path "$d/pkg" \
	    -Xcc "-I$TMPDIR_BIND/inc" -Xlinker "-L$LIBDIR" >"$d/build.log" 2>&1 ||
	    { cat "$d/build.log"; return 1; }
	cp "$srcdir/bindings/test_swift.swift" "$d/main.swift"
	swiftc -swift-version 6 -module-name SeatuyaTest $inc -L"$LIBDIR" \
	    "$bnd"/swift/Seatuya/*.swift "$d/main.swift" -o "$d/test_swift" 2>"$d/compile.log" ||
	    { cat "$d/compile.log"; return 1; }
	if grep -E '^[^ ]+: warning:' "$d/compile.log"; then
		return 1
	fi
	LD_LIBRARY_PATH=$LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH} "$d/test_swift"
}
lang swift swiftc swift_

# Lua: LuaJIT, with the binding's directory first on its path
lua_() {
	LUA_PATH="$BINDINGS/lua/?.lua;;" luajit "$srcdir/bindings/test_lua.lua"
}
lang lua luajit lua_

# Perl: FFI::Platypus 2; every file must compile cleanly
perl_() {
	for f in SeatuyaFFI.pm Seatuya.pm example.pl; do
		PERL5LIB="$BINDINGS/perl" perl -cw "$BINDINGS/perl/$f" 2>&1 | grep -v ' syntax OK$' |
		    grep -v 'used only once: possible typo at .*XSLoader' | grep . && return 1
	done
	PERL5LIB="$BINDINGS/perl" perl "$srcdir/bindings/test_perl.pl"
}
if command -v perl >/dev/null 2>&1 && ! perl -MFFI::Platypus\ 2.00 -e1 2>/dev/null; then
	echo "SKIP: perl (FFI::Platypus 2 is not installed)"
else
	lang perl perl perl_
fi

# R: the generated glue built with R CMD SHLIB, warnings as errors, then
# the test sourcing seatuya.R, then the package
r_() {
	rd="$TMPDIR_BIND/r"
	mkdir -p "$rd" && cp "$BINDINGS/r/seatuya_ffi.c" "$rd/" || return 1
	(cd "$rd" && PKG_CPPFLAGS="-I$TMPDIR_BIND/inc -I$TMPDIR_BIND/inc/seatuya" \
	    PKG_CFLAGS="-Wall -Wextra -Werror -Wno-unused-parameter" \
	    PKG_LIBS="$SEATUYA_LIB -Wl,-rpath,$LIBDIR" \
	    R CMD SHLIB -o seatuya.so seatuya_ffi.c) > "$rd/build.log" 2>&1 ||
	    { cat "$rd/build.log"; return 1; }
	Rscript "$srcdir/bindings/test_r.R" "$BINDINGS" "$rd/seatuya.so" || return 1
	# and as a package: mkpkg.sh, R CMD INSTALL, library(seatuya)
	sh "$BINDINGS/r/mkpkg.sh" -m 'seatuya test <test@localhost>' "$rd/pkg" &&
	    mkdir -p "$rd/lib" || return 1
	SEATUYA_CPPFLAGS="-I$TMPDIR_BIND/inc -I$TMPDIR_BIND/inc/seatuya" \
	    SEATUYA_LIBS="$SEATUYA_LIB -Wl,-rpath,$LIBDIR" \
	    R CMD INSTALL --no-test-load -l "$rd/lib" "$rd/pkg" > "$rd/install.log" 2>&1 ||
	    { cat "$rd/install.log"; return 1; }
	Rscript -e "library(seatuya, lib.loc = '$rd/lib')" \
	    -e 'stopifnot(seatuya_ffi$tuya_version() == "0.2.0",
	                 seatuya_protocol("3.5") == seatuya_ffi$TUYA_PROTO_V35)' \
	    -e 'cat("PASS: the package\n")'
}
lang r Rscript r_

# Dart: a copy of the package with the test as its bin/, analysed with
# infos fatal (dart:ffi alone, so pub get needs no network), then run
dart_() {
	dd="$TMPDIR_BIND/dart"
	mkdir -p "$dd/bin" && cp -R "$BINDINGS/dart/lib" "$BINDINGS/dart/pubspec.yaml" "$dd/" &&
	    cp "$BINDINGS/dart/example.dart" "$dd/bin/example.dart" &&
	    cp "$srcdir/bindings/test_dart.dart" "$dd/bin/test_dart.dart" || return 1
	chmod -R u+w "$dd"
	(cd "$dd" && dart pub get --offline > pub.log 2>&1 || { cat pub.log; exit 1; }
	    dart analyze --fatal-infos --fatal-warnings . && dart run bin/test_dart.dart)
}
lang dart dart dart_

# Ada: GNAT, every warning an error; the generated Seatuya_FFI and
# Seatuya.Devices, built with the test and with example.adb
ada_() {
	ad="$TMPDIR_BIND/ada"
	mkdir -p "$ad" && cp "$BINDINGS/ada/"*.ad[sb] "$srcdir/bindings/test_ada.adb" "$ad/" || return 1
	(cd "$ad" && gnatmake -q -gnat2012 -gnatwa -gnatwe test_ada.adb \
	    -largs "$SEATUYA_LIB" -Wl,-rpath,"$LIBDIR" &&
	    gnatmake -q -gnat2012 -gnatwa -gnatwe example.adb \
	    -largs "$SEATUYA_LIB" -Wl,-rpath,"$LIBDIR") || return 1
	"$ad/test_ada"
}
lang ada gnatmake ada_

# Haskell: GHC, -Wall -Werror; Seatuya.FFI and Seatuya built with the
# test and with example.hs
haskell_() {
	hd="$TMPDIR_BIND/haskell"
	mkdir -p "$hd" || return 1
	for m in test_haskell example; do
		f="$srcdir/bindings/test_haskell.hs"
		[ "$m" = example ] && f="$BINDINGS/haskell/example.hs"
		ghc -v0 -Wall -Werror -i"$BINDINGS/haskell" -outputdir "$hd/$m.o" \
		    -o "$hd/$m" "$f" -L"$LIBDIR" -lseatuya -optl-Wl,-rpath,"$LIBDIR" || return 1
	done
	"$hd/test_haskell"
}
lang haskell ghc haskell_

# OCaml: ocamlopt, every warning an error (the C stubs too); Seatuya_ffi
# and Seatuya built with the test and with example.ml
ocaml_() {
	od="$TMPDIR_BIND/ocaml"
	mkdir -p "$od" && cp "$BINDINGS/ocaml/"*.ml "$BINDINGS/ocaml/"*.mli \
	    "$BINDINGS/ocaml/"*.c "$srcdir/bindings/test_ocaml.ml" "$od/" || return 1
	(cd "$od" &&
	    for m in test_ocaml example; do
		ocamlopt -w +a-4-9-40-41-42-44-45-70 -warn-error +a -I +unix unix.cmxa \
		    -ccopt "-std=c17 -Wall -Wextra -Werror -I$TMPDIR_BIND/inc" \
		    seatuya_ffi_stubs.c seatuya_ffi.ml seatuya.mli seatuya.ml "$m.ml" -o "$m" \
		    -cclib -L"$LIBDIR" -cclib -lseatuya -ccopt -Wl,-rpath,"$LIBDIR" || exit 1
	    done) || return 1
	"$od/test_ocaml"
}
lang ocaml ocamlopt ocaml_

# Tcl: the extension built against Tcl's stubs, every warning an error,
# and loaded through pkgIndex.tcl as an installed package is; the example
# checked to be complete Tcl
tcl_() {
	td="$TMPDIR_BIND/tcl"
	tv=$(pkg-config --modversion tcl | cut -d. -f1,2)
	mkdir -p "$td" && cp "$BINDINGS/tcl/seatuya.tcl" "$BINDINGS/tcl/pkgIndex.tcl" "$td/" || return 1
	cc -std=c17 -Wall -Wextra -Werror -shared -fPIC -DUSE_TCL_STUBS $(pkg-config --cflags tcl) \
	    -I"$TMPDIR_BIND/inc" -o "$td/libseatuya_ffi.so" "$BINDINGS/tcl/seatuya_ffi.c" \
	    -ltclstub"$tv" -L"$LIBDIR" -lseatuya -Wl,-rpath,"$LIBDIR" || return 1
	echo 'set f [open [lindex $argv 0]]; exit [expr {![info complete [read $f]]}]' |
	    tclsh /dev/stdin "$BINDINGS/tcl/example.tcl" || return 1
	TCLLIBPATH="$td" tclsh "$srcdir/bindings/test_tcl.tcl"
}
if pkg-config --exists tcl 2>/dev/null; then
	lang tcl tclsh tcl_
else
	lang tcl tcl-dev tcl_   # SKIP: no tcl.pc
fi

# Guile: the module (seatuya) over (system foreign), no C; the example
# compiled
guile_() {
	GUILE_AUTO_COMPILE=0 SEATUYA_LIB="$SEATUYA_LIB" guile -L "$BINDINGS/guile" -c \
	    "(use-modules (system base compile)) (compile-file \"$BINDINGS/guile/example.scm\" #:output-file \"$TMPDIR_BIND/example.go\")" \
	    >/dev/null || return 1
	GUILE_AUTO_COMPILE=0 SEATUYA_LIB="$SEATUYA_LIB" guile -L "$BINDINGS/guile" "$srcdir/bindings/test_guile.scm"
}
lang guile guile guile_

# Fortran: the modules, the test and the example with -std=f2018 -pedantic,
# every warning an error, the link's too
fortran_() {
	fd="$TMPDIR_BIND/fortran"
	mkdir -p "$fd" || return 1
	for m in test example; do
		if [ $m = test ]; then main=$srcdir/bindings/test_fortran.f90; else main=$BINDINGS/fortran/example.f90; fi
		gfortran -std=f2018 -Wall -Wextra -Wimplicit-interface -pedantic -Werror \
		    -Wl,--fatal-warnings -J "$fd" "$BINDINGS/fortran/seatuya_ffi.f90" \
		    "$BINDINGS/fortran/seatuya.f90" "$main" -o "$fd/$m" \
		    -L"$LIBDIR" -lseatuya -Wl,-rpath,"$LIBDIR" || return 1
	done
	"$fd/test"
}
lang fortran gfortran fortran_

# D: LDC, warnings and deprecations as errors; seatuya.ffi and seatuya
# built with the test and with example.d
d_() {
	dd="$TMPDIR_BIND/d"
	mkdir -p "$dd" || return 1
	for m in test example; do
		if [ $m = test ]; then main=$srcdir/bindings/test_d.d; else main=$BINDINGS/d/example.d; fi
		ldc2 -w -de -I"$BINDINGS/d" -od="$dd/$m.o" -of="$dd/$m" "$main" \
		    "$BINDINGS/d/seatuya/ffi.d" "$BINDINGS/d/seatuya/package.d" \
		    -L-L"$LIBDIR" -L-lseatuya -L-rpath="$LIBDIR" || return 1
	done
	"$dd/test"
}
lang d ldc2 d_

# Objective-C: GNUstep Base; the class, the test and the example with
# -Wall -Wextra -Werror (GNUstep's own headers trip -Wexpansion-to-defined)
objc_() {
	od="$TMPDIR_BIND/objc"
	mkdir -p "$od" || return 1
	for m in test example; do
		if [ $m = test ]; then main=$srcdir/bindings/test_objc.m; else main=$BINDINGS/objc/example.m; fi
		${OBJC:-gcc} $(gnustep-config --objc-flags) -Wextra -Wno-expansion-to-defined -Werror \
		    -I"$TMPDIR_BIND/inc" -I"$BINDINGS/objc" "$BINDINGS/objc/Seatuya.m" "$main" -o "$od/$m" \
		    $(gnustep-config --base-libs) -L"$LIBDIR" -lseatuya -Wl,-rpath,"$LIBDIR" || return 1
	done
	"$od/test"
}
lang objective-c gnustep-config objc_

# Common Lisp: SBCL and CFFI; CFFI loaded first (its warnings are not
# ours), then the system compiled with every warning a failure (but
# SBCL's notice that loading redefines what compiling defined), the
# fasls under $TMPDIR_BIND
cl_() {
	cd_=$TMPDIR_BIND/common-lisp
	rm -rf "$cd_" && mkdir -p "$cd_" && cp "$BINDINGS"/common-lisp/*.asd "$BINDINGS"/common-lisp/*.lisp "$cd_"/ || return 1
	XDG_CACHE_HOME=$TMPDIR_BIND/cache sbcl --noinform --non-interactive \
	    --eval '(require :asdf)' \
	    --eval "(push #p\"$cd_/\" asdf:*central-registry*)" \
	    --eval '(asdf:load-systems "cffi" "babel")' \
	    --eval '(handler-bind ((warning (lambda (w) (unless (typep w (quote sb-kernel:redefinition-warning)) (format t "WARNING: ~a~%" w) (uiop:quit 2))))) (asdf:load-system "seatuya"))' \
	    --load "$srcdir/bindings/test_cl.lisp"
}
if command -v sbcl >/dev/null 2>&1 &&
    ! sbcl --noinform --non-interactive --eval '(require :asdf)' \
	--eval '(uiop:quit (if (asdf:find-system "cffi" nil) 0 1))' >/dev/null 2>&1; then
	echo "SKIP: common-lisp (CFFI is not installed)"
else
	lang common-lisp sbcl cl_
fi

# Erlang: the NIF with -Wall -Wextra -Werror, the modules with -Werror
# +warn_missing_spec, into DIR/priv and DIR/ebin
erlang_build() {
	ed=$1
	rm -rf "$ed" && mkdir -p "$ed/ebin" "$ed/priv" || return 1
	erts=$(erl -noshell -eval 'io:format("~s/erts-~s/include", [code:root_dir(), erlang:system_info(version)])' \
	    -s init stop) || return 1
	${CC:-cc} -std=c17 -Wall -Wextra -Werror -fPIC -shared -I"$erts" -I"$TMPDIR_BIND/inc" \
	    "$BINDINGS/erlang/c_src/seatuya_nif.c" -o "$ed/priv/seatuya_nif.so" \
	    "$SEATUYA_LIB" -Wl,-rpath,"$LIBDIR" || return 1
	erlc -Werror +warn_missing_spec -I "$BINDINGS/erlang/include" -o "$ed/ebin" \
	    "$BINDINGS"/erlang/src/*.erl
}

# Erlang: the binding, the example and the test
erlang_() {
	ed=$TMPDIR_BIND/erlang
	erlang_build "$ed" || return 1
	erlc -Werror -I "$BINDINGS/erlang/include" -o "$ed/ebin" "$BINDINGS/erlang/example.erl" \
	    "$srcdir/bindings/test_erlang.erl" || return 1
	SEATUYA_NIF="$ed/priv/seatuya_nif.so" erl -noshell -pa "$ed/ebin" -s test_erlang main
}
lang erlang erlc erlang_

# Elixir: over the Erlang binding, its modules with --warnings-as-errors
elixir_() {
	xd=$TMPDIR_BIND/elixir
	erlang_build "$xd" || return 1
	elixirc --warnings-as-errors -pa "$xd/ebin" -o "$xd/ebin" "$BINDINGS/elixir/lib/seatuya.ex" \
	    "$BINDINGS/elixir/lib/seatuya/config.ex" || return 1
	SEATUYA_NIF="$xd/priv/seatuya_nif.so" elixir -pa "$xd/ebin" "$srcdir/bindings/test_elixir.exs"
}
lang elixir elixirc elixir_

# Clojure: over the Java binding, which is compiled with -Werror first
clojure_() {
	cd_=$TMPDIR_BIND/clojure
	rm -rf "$cd_" && mkdir -p "$cd_" || return 1
	javac -Xlint:all,-restricted -Werror -d "$cd_" "$BINDINGS"/java/org/seatuya/*.java || return 1
	JAVA_TOOL_OPTIONS=--enable-native-access=ALL-UNNAMED \
	    clojure -cp "$cd_:$BINDINGS/clojure/src" "$srcdir/bindings/test_clojure.clj"
}
if command -v javac >/dev/null 2>&1 && [ "$(javac -version 2>&1 | sed 's/^javac \([0-9]*\).*/\1/')" -lt 22 ]; then
	echo "SKIP: clojure (the Java binding needs Java 22 or later)"
else
	lang clojure clojure clojure_
fi

# Scala: over the Java binding (compiled with -Werror first); this one and
# the test with -Xfatal-warnings -deprecation -feature -unchecked -Xlint
scala_() {
	sd=$TMPDIR_BIND/scala
	rm -rf "$sd" && mkdir -p "$sd" || return 1
	javac -Xlint:all,-restricted -Werror -d "$sd" "$BINDINGS"/java/org/seatuya/*.java || return 1
	scalac -cp "$sd" -d "$sd" -deprecation -feature -unchecked -Xfatal-warnings -Xlint \
	    "$BINDINGS"/scala/seatuya/*.scala "$srcdir/bindings/TestScala.scala" || return 1
	JAVA_TOOL_OPTIONS=--enable-native-access=ALL-UNNAMED scala -cp "$sd" TestScala
}
if command -v javac >/dev/null 2>&1 && [ "$(javac -version 2>&1 | sed 's/^javac \([0-9]*\).*/\1/')" -lt 22 ]; then
	echo "SKIP: scala (the Java binding needs Java 22 or later)"
else
	lang scala scalac scala_
fi

# Crystal: the binding and the test compiled with --warnings all
# --error-on-warnings
crystal_() {
	cd_=$TMPDIR_BIND/crystal
	rm -rf "$cd_" && mkdir -p "$cd_" || return 1
	CRYSTAL_PATH="$BINDINGS/crystal/src:$(crystal env CRYSTAL_PATH)" crystal build --warnings all \
	    --error-on-warnings "$srcdir/bindings/test_crystal.cr" -o "$cd_/test" \
	    --link-flags "-L$LIBDIR -Wl,-rpath,$LIBDIR" || return 1
	"$cd_/test"
}
lang crystal crystal crystal_

# Free Pascal: the binding and the test compiled with warnings as errors
pascal_() {
	pd_=$TMPDIR_BIND/pascal
	rm -rf "$pd_" && mkdir -p "$pd_" || return 1
	fpc -Mobjfpc -Sew -vew -FU"$pd_" -FE"$pd_" -Fu"$BINDINGS/pascal" -Fl"$LIBDIR" \
	    -k-rpath="$LIBDIR" "$srcdir/bindings/test_pascal.pas" >"$pd_/build.log" 2>&1 \
	    || { cat "$pd_/build.log"; return 1; }
	"$pd_/test_pascal"
}
lang pascal fpc pascal_

# Vala: the binding and the test compiled with --fatal-warnings (-X -w
# silences the C compiler on glib's macros in the generated C, not Vala)
vala_() {
	vd_=$TMPDIR_BIND/vala
	rm -rf "$vd_" && mkdir -p "$vd_" || return 1
	valac --fatal-warnings --pkg gio-2.0 --pkg posix --vapidir="$BINDINGS/vala" --pkg seatuya-raw \
	    -o "$vd_/test_vala" "$BINDINGS/vala/seatuya.vala" "$srcdir/bindings/test_vala.vala" \
	    -X -w -X -I"$TMPDIR_BIND/inc" -X -L"$LIBDIR" -X -lseatuya -X -Wl,-rpath,"$LIBDIR" || return 1
	"$vd_/test_vala"
}
lang vala valac vala_

# Racket: the collection compiled (raco make) in a copy, then the test run
racket_() {
	rd_=$TMPDIR_BIND/racket
	rm -rf "$rd_" && mkdir -p "$rd_" || return 1
	cp -R "$BINDINGS/racket" "$rd_/" && cp "$srcdir/bindings/test_racket.rkt" "$rd_/" || return 1
	chmod -R u+w "$rd_" || return 1	# a distcheck's sources are read-only
	(cd "$rd_" && racket -S "$rd_/racket" -l- raco make racket/seatuya/main.rkt test_racket.rkt) || return 1
	(cd "$rd_" && racket -S "$rd_/racket" test_racket.rkt)
}
lang racket racket racket_

if command -v php >/dev/null 2>&1 && ! php -m 2>/dev/null | grep -qx FFI; then
	echo "SKIP: php (its FFI extension is not installed)"
else
	lang php php php_
fi

# the TypeScript declarations: tsc and @types/node beside koffi
tsc_() {
	d=$TMPDIR_BIND/ts
	mkdir -p "$d/node_modules"
	ln -sfn "$BINDINGS/node" "$d/node_modules/seatuya"
	ln -sfn "$BINDINGS/node/node_modules/@types" "$d/node_modules/@types"
	cp "$srcdir/bindings/test_node_types.ts" "$d/"
	"$BINDINGS/node/node_modules/.bin/tsc" --noEmit --strict --esModuleInterop \
	    --module nodenext --moduleResolution nodenext --target es2022 \
	    --types node --typeRoots "$d/node_modules/@types" "$d/test_node_types.ts"
}
if [ -x "$BINDINGS/node/node_modules/.bin/tsc" ] && [ -d "$BINDINGS/node/node_modules/@types/node" ]; then
	lang typescript node tsc_
else
	echo "SKIP: typescript (npm install typescript @types/node in bindings/node)"
fi

rm -rf "$TMPDIR_BIND"

[ "$ran" -gt 0 ] || exit 77
exit $bad
