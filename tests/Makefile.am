# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
AM_CFLAGS = -std=c17
check_PROGRAMS = test_seatuya conf_test

test_seatuya_SOURCES = test_seatuya.c
test_seatuya_CFLAGS = -std=c17 -I$(top_srcdir)/include
test_seatuya_LDADD = $(top_builddir)/src/libseatuya.la

# seatuya.conf(5) and tinytuya.json(5): each conf/FILE.conf or FILE.json against its .out
conf_test_SOURCES = conf_test.c
conf_test_CFLAGS = -std=c17 -I$(top_srcdir)/include
conf_test_LDADD = $(top_builddir)/src/libseatuya.la

# a pretend device for every protocol, on 127.0.0.1:6668 (fake/fakedev.c),
# with the core's crypto (src/core)
fakedev_SOURCES = fake/fakedev.c
fakedev_CPPFLAGS = $(AM_CPPFLAGS) -I$(top_srcdir)/src/core -I$(top_srcdir)/include
fakedev_LDADD = $(top_builddir)/src/libcore.la

# the core's own tests, from seatuya2: its crypto against NIST and RFC
# vectors, its frames in every protocol, its device against a forked fake
CORE_TEST_CPPFLAGS = $(AM_CPPFLAGS) -I$(top_srcdir)/src/core -I$(top_srcdir)/include
test_crypto_SOURCES = core/test_crypto.c
test_crypto_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_crypto_LDADD = $(top_builddir)/src/libcore.la
test_frame_SOURCES = core/test_frame.c
test_frame_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_frame_LDADD = $(top_builddir)/src/libcore.la
test_device_SOURCES = core/test_device.c
test_device_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_device_LDADD = $(top_builddir)/src/libcore.la
test_overlay_SOURCES = core/test_overlay.c
test_overlay_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_overlay_LDADD = $(top_builddir)/src/libcore.la
# and against the fake device, in every version (core_wire.sh)
test_core_wire_SOURCES = core/test_core_wire.c
test_core_wire_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_core_wire_LDADD = $(top_builddir)/src/libcore.la

# every call of the API against the fake, in 3.1, 3.3, 3.4 and 3.5 (wire.sh)
test_wire_SOURCES = test_wire.c
test_wire_CPPFLAGS = $(AM_CPPFLAGS) -D_DEFAULT_SOURCE
test_wire_CFLAGS = -std=c17 -I$(top_srcdir)/include
test_wire_LDADD = $(top_builddir)/src/libseatuya.la

check_PROGRAMS += fakedev test_wire test_crypto test_frame test_device test_overlay \
	test_core_wire

TESTS = test_seatuya conf_test test_crypto test_frame test_device test_overlay \
	core_wire.sh wire.sh abi.sh bindings.sh
TEST_EXTENSIONS = .lsp .sh
SH_LOG_COMPILER = $(SHELL)
AM_TESTS_ENVIRONMENT = SEATUYA_LIB=$(abs_top_builddir)/src/.libs/libseatuya.so \
	SEATUYA_LSP_DIR=$(abs_top_srcdir); export SEATUYA_LIB SEATUYA_LSP_DIR;

# the same through newLISP's FFI (seatuya.lsp: tuya:conf-*), when newlisp is installed
if HAVE_NEWLISP
TESTS += conf.lsp calls.lsp devices.lsp
LSP_LOG_COMPILER = $(NEWLISP)
endif

# make fuzz: libFuzzer targets for what the core reads off the network,
# built with clang under ASan and UBSan from the core's sources (not from
# libcore, which is not instrumented), each run for FUZZ_TIME seconds from
# its seeds (fuzz/NAME/) and the corpus it grows (fuzz-corpus/NAME, kept
# between runs).  Never part of all or check.
FUZZ_CC = clang
FUZZ_TIME = 120
FUZZ_FLAGS = -g -O1 -std=c17 -fsanitize=fuzzer,address,undefined \
	-fno-sanitize-recover=all
CORE = $(top_srcdir)/src/core
FUZZ_CPPFLAGS = -I$(top_builddir) -I$(CORE) -I$(top_srcdir)/include \
	-DCBC=0 -DCTR=0
FUZZ_CORE = $(CORE)/crypto.c $(CORE)/frame.c $(CORE)/device.c $(CORE)/sa.c \
	$(CORE)/plat_posix.c $(CORE)/var_$(core_var).c $(CORE)/vendor/aes.c \
	$(CORE)/vendor/sha256.c $(CORE)/vendor/md5.c
fuzz_frame: $(srcdir)/fuzz/fuzz_frame.c $(FUZZ_CORE)
	$(FUZZ_CC) $(FUZZ_FLAGS) $(FUZZ_CPPFLAGS) -o $@ \
		$(srcdir)/fuzz/fuzz_frame.c $(FUZZ_CORE) $(LIBS) -lm
# the configuration readers: the generated TOML and JSON parsers, each under
# its own name as src/Makefile.am builds them, and the loader over them
SRC = $(top_srcdir)/src
CONF_FUZZ_CPPFLAGS = -I$(top_builddir) -I$(top_srcdir)/include -I$(SRC) -I$(CORE)
CONF_FUZZ_W = -Wno-unused-parameter -Wno-missing-field-initializers -Wno-unused-function
fuzz_conf: $(srcdir)/fuzz/fuzz_conf.c $(SRC)/tuya_conf.c $(SRC)/tuya_unquote.c \
		$(CORE)/sa.c $(SRC)/seatuya_conf.c $(SRC)/tinytuya_conf.c
	$(FUZZ_CC) $(FUZZ_FLAGS) $(CONF_FUZZ_CPPFLAGS) $(CONF_FUZZ_W) -c -o fuzz_conf_toml.o \
		-Dparse_text=tuya_conf_parse_toml $(SRC)/seatuya_conf.c
	$(FUZZ_CC) $(FUZZ_FLAGS) $(CONF_FUZZ_CPPFLAGS) $(CONF_FUZZ_W) -c -o fuzz_conf_json.o \
		-Dparse_text=tuya_conf_parse_json $(SRC)/tinytuya_conf.c
	$(FUZZ_CC) $(FUZZ_FLAGS) $(CONF_FUZZ_CPPFLAGS) -o $@ $(srcdir)/fuzz/fuzz_conf.c \
		$(SRC)/tuya_conf.c $(SRC)/tuya_unquote.c $(CORE)/sa.c fuzz_conf_toml.o fuzz_conf_json.o $(LIBS) -lm
# genapi's reader of api/seatuya.api
fuzz_api: $(srcdir)/fuzz/fuzz_api.c $(top_srcdir)/tools/seatuya_api.c $(SRC)/tuya_unquote.c
	$(FUZZ_CC) $(FUZZ_FLAGS) $(CONF_FUZZ_CPPFLAGS) $(CONF_FUZZ_W) -I$(top_srcdir)/tools -o $@ \
		$(srcdir)/fuzz/fuzz_api.c $(top_srcdir)/tools/seatuya_api.c $(SRC)/tuya_unquote.c $(LIBS)
fuzz: fuzz_frame fuzz_conf fuzz_api
	mkdir -p fuzz-corpus/frame fuzz-corpus/conf fuzz-corpus/api
	./fuzz_frame -max_total_time=$(FUZZ_TIME) fuzz-corpus/frame $(srcdir)/fuzz/frame
	./fuzz_conf -max_total_time=$(FUZZ_TIME) fuzz-corpus/conf $(srcdir)/fuzz/conf
	./fuzz_api -max_total_time=$(FUZZ_TIME) fuzz-corpus/api $(srcdir)/fuzz/api
.PHONY: fuzz

EXTRA_DIST = bindings.sh bindings/test_python.py bindings/test_cpp.cpp bindings/test_rust.rs bindings/test_ruby.rb bindings/test_node.js bindings/test_node_types.ts bindings/TestJava.java bindings/TestCSharp.cs bindings/test_go.go bindings/test_php.php bindings/test_swift.swift bindings/test_lua.lua bindings/test_perl.pl bindings/test_r.R bindings/test_dart.dart bindings/test_ada.adb bindings/test_haskell.hs bindings/test_ocaml.ml bindings/test_tcl.tcl bindings/test_guile.scm bindings/test_fsharp.fs bindings/test_fortran.f90 bindings/test_d.d bindings/test_objc.m bindings/test_cl.lisp bindings/test_erlang.erl bindings/test_elixir.exs bindings/test_clojure.clj bindings/TestScala.scala bindings/test_crystal.cr bindings/test_pascal.pas bindings/test_vala.vala bindings/test_racket.rkt conf.lsp calls.lsp devices.lsp conf core_wire.sh wire.sh wire.conf wire.expected abi.sh abi.decls \
	abi.symbols fuzz/fuzz_frame.c fuzz/frame fuzz/fuzz_conf.c fuzz/conf fuzz/fuzz_api.c fuzz/api

CLEANFILES = wire.out fuzz_frame fuzz_conf fuzz_api fuzz_conf_toml.o fuzz_conf_json.o
