# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
AM_LDFLAGS = -Wl,-rpath,$(abs_top_builddir)/src/.libs

noinst_PROGRAMS = tuyaprobe

tuyaprobe_SOURCES = tuyaprobe.c
tuyaprobe_CFLAGS = -std=c17 -I$(top_srcdir)/include
tuyaprobe_LDADD = $(top_builddir)/src/libseatuya.la

if HAVE_OPENSSL
noinst_PROGRAMS += seatuya-wizard-openssl
seatuya_wizard_openssl_SOURCES = wizard-common.c wizard-https-openssl.c
seatuya_wizard_openssl_CFLAGS = -std=c17 -I$(top_srcdir)/include $(OPENSSL_CFLAGS)
seatuya_wizard_openssl_LDADD = $(top_builddir)/src/libseatuya.la $(OPENSSL_LIBS)
endif

if USE_LIBTLS
noinst_PROGRAMS += seatuya-wizard
seatuya_wizard_SOURCES = wizard-common.c wizard-https-libtls.c
seatuya_wizard_CFLAGS = -std=c17 -I$(top_srcdir)/include $(LIBTLS_CFLAGS) $(OPENSSL_CFLAGS)
seatuya_wizard_LDADD = $(top_builddir)/src/libseatuya.la $(LIBTLS_LIBS) $(OPENSSL_LIBS)
endif

EXTRA_DIST = sousvide-ramp.lsp seatuya-wizard.lsp wizard-common.h tuyascan.c
