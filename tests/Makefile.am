check_PROGRAMS = test_seatuya conf_test

test_seatuya_SOURCES = test_seatuya.c
test_seatuya_CFLAGS = -I$(top_srcdir)/include
test_seatuya_LDADD = $(top_builddir)/src/libseatuya.la

# seatuya.conf(5) and tinytuya.json(5): each conf/FILE.conf or FILE.json against its .out
conf_test_SOURCES = conf_test.c
conf_test_CFLAGS = -I$(top_srcdir)/include
conf_test_LDADD = $(top_builddir)/src/libseatuya.la

TESTS = test_seatuya conf_test
TEST_EXTENSIONS = .lsp

# the same through newLISP's FFI (seatuya.lsp: tuya:conf-*), when newlisp is installed
if HAVE_NEWLISP
TESTS += conf.lsp
LSP_LOG_COMPILER = $(NEWLISP)
AM_TESTS_ENVIRONMENT = SEATUYA_LIB=$(abs_top_builddir)/src/.libs/libseatuya.so \
	SEATUYA_LSP_DIR=$(abs_top_srcdir); export SEATUYA_LIB SEATUYA_LSP_DIR;
endif

EXTRA_DIST = conf.lsp conf
