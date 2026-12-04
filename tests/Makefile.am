check_PROGRAMS = test_seatuya conf_test

test_seatuya_SOURCES = test_seatuya.c
test_seatuya_CFLAGS = -I$(top_srcdir)/include
test_seatuya_LDADD = $(top_builddir)/src/libseatuya.la

# seatuya.conf(5) and tinytuya.json(5): each conf/FILE.conf or FILE.json against its .out
conf_test_SOURCES = conf_test.c
conf_test_CFLAGS = -I$(top_srcdir)/include
conf_test_LDADD = $(top_builddir)/src/libseatuya.la

# a pretend device for every protocol, on 127.0.0.1:6668 (fake/fakedev.c),
# with the core's crypto (src/core)
fakedev_SOURCES = fake/fakedev.c
fakedev_CPPFLAGS = $(AM_CPPFLAGS) -I$(top_srcdir)/src/core
fakedev_LDADD = $(top_builddir)/src/libcore.la

# the core's own tests, from seatuya2: its crypto against NIST and RFC
# vectors, its frames in every protocol, its device against a forked fake
# with the names src/Makefile.am gives the core's copies of three of v1's calls
# until plan step C4
CORE_TEST_CPPFLAGS = $(AM_CPPFLAGS) -I$(top_srcdir)/src/core \
	-Dtuya_set_credentials=tuya_core_set_credentials \
	-Dtuya_disconnect=tuya_core_disconnect -Dtuya_version=tuya_core_version
test_crypto_SOURCES = core/test_crypto.c
test_crypto_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_crypto_LDADD = $(top_builddir)/src/libcore.la
test_frame_SOURCES = core/test_frame.c
test_frame_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_frame_LDADD = $(top_builddir)/src/libcore.la
test_device_SOURCES = core/test_device.c
test_device_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_device_LDADD = $(top_builddir)/src/libcore.la
# and against the fake device, in every version (core_wire.sh)
test_core_wire_SOURCES = core/test_core_wire.c
test_core_wire_CPPFLAGS = $(CORE_TEST_CPPFLAGS)
test_core_wire_LDADD = $(top_builddir)/src/libcore.la

# every call of the API against the fake, in 3.1, 3.3, 3.4 and 3.5 (wire.sh)
test_wire_SOURCES = test_wire.c
test_wire_CPPFLAGS = $(AM_CPPFLAGS) -D_DEFAULT_SOURCE
test_wire_CFLAGS = -I$(top_srcdir)/include
test_wire_LDADD = $(top_builddir)/src/libseatuya.la

check_PROGRAMS += fakedev test_wire test_crypto test_frame test_device \
	test_core_wire

TESTS = test_seatuya conf_test test_crypto test_frame test_device \
	core_wire.sh wire.sh abi.sh
TEST_EXTENSIONS = .lsp .sh
SH_LOG_COMPILER = $(SHELL)
AM_TESTS_ENVIRONMENT = SEATUYA_LIB=$(abs_top_builddir)/src/.libs/libseatuya.so \
	SEATUYA_LSP_DIR=$(abs_top_srcdir); export SEATUYA_LIB SEATUYA_LSP_DIR;

# the same through newLISP's FFI (seatuya.lsp: tuya:conf-*), when newlisp is installed
if HAVE_NEWLISP
TESTS += conf.lsp
LSP_LOG_COMPILER = $(NEWLISP)
endif

EXTRA_DIST = conf.lsp conf core_wire.sh wire.sh wire.conf wire.expected abi.sh abi.decls \
	abi.symbols

CLEANFILES = wire.out
