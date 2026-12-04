check_PROGRAMS = test_seatuya conf_test

test_seatuya_SOURCES = test_seatuya.c
test_seatuya_CFLAGS = -I$(top_srcdir)/include
test_seatuya_LDADD = $(top_builddir)/src/libseatuya.la

# seatuya.conf(5) and tinytuya.json(5): each conf/FILE.conf or FILE.json against its .out
conf_test_SOURCES = conf_test.c
conf_test_CFLAGS = -I$(top_srcdir)/include
conf_test_LDADD = $(top_builddir)/src/libseatuya.la

# a pretend device for every protocol, on 127.0.0.1:6668 (fake/fakedev.c),
# with the crypto it needs, from seatuya2, in the test tree only.
# _DEFAULT_SOURCE and the tiny-AES switches are given here, not #defined.
fakedev_SOURCES = fake/fakedev.c fake/crypto.c fake/seatuya_crypto.h \
	fake/vendor/aes.c fake/vendor/aes.h \
	fake/vendor/sha256.c fake/vendor/sha256.h \
	fake/vendor/md5.c fake/vendor/md5.h
fakedev_CPPFLAGS = $(AM_CPPFLAGS) -D_DEFAULT_SOURCE -DCBC=0 -DCTR=0 -I$(srcdir)/fake

# every call of the API against the fake, in 3.1, 3.3, 3.4 and 3.5 (wire.sh)
test_wire_SOURCES = test_wire.c
test_wire_CPPFLAGS = $(AM_CPPFLAGS) -D_DEFAULT_SOURCE
test_wire_CFLAGS = -I$(top_srcdir)/include
test_wire_LDADD = $(top_builddir)/src/libseatuya.la

check_PROGRAMS += fakedev test_wire

TESTS = test_seatuya conf_test wire.sh abi.sh
TEST_EXTENSIONS = .lsp .sh
SH_LOG_COMPILER = $(SHELL)
AM_TESTS_ENVIRONMENT = SEATUYA_LIB=$(abs_top_builddir)/src/.libs/libseatuya.so \
	SEATUYA_LSP_DIR=$(abs_top_srcdir); export SEATUYA_LIB SEATUYA_LSP_DIR;

# the same through newLISP's FFI (seatuya.lsp: tuya:conf-*), when newlisp is installed
if HAVE_NEWLISP
TESTS += conf.lsp
LSP_LOG_COMPILER = $(NEWLISP)
endif

EXTRA_DIST = conf.lsp conf wire.sh wire.conf wire.expected abi.sh abi.decls \
	abi.symbols fake/vendor/README.seatuya fake/vendor/unlicense.txt

CLEANFILES = wire.out
