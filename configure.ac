dnl Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
AC_PREREQ([2.69])
AC_INIT([seatuya], [0.2.0], [david@clearbrookdistillery.com])
AC_CONFIG_SRCDIR([src/core/device.c])
AC_CONFIG_HEADERS([config.h])
AC_DEFINE([JSMN_STATIC], [1], [Make the bundled jsmn static, as one translation unit uses it])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIRS([m4])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wall -Werror])

# Programs
AC_PROG_CC

# The feature-test macros (_GNU_SOURCE and the rest) go into config.h, which
# every C file of the core (src/core) includes first; no source #defines one.
AC_USE_SYSTEM_EXTENSIONS

# The core's platform layer (src/core): Winsock and BSD sockets are different
# APIs, so they are different files, and what differs within the POSIX family
# is a third file.  Selection happens here; no source file holds a platform
# #ifdef.  (As seatuya2's configure.ac.)
AC_CANONICAL_HOST
core_var=posix
case $host_os in
  mingw*|cygwin*|msys*)
        core_var=none
        CFLAGS="$CFLAGS -D_WIN32_WINNT=0x0600"
        LIBS="$LIBS -lws2_32 -liphlpapi -lbcrypt" ;;
  darwin*|*bsd*|dragonfly*) core_var=bsd ;;
  nto-qnx*|qnx*)
        core_var=qnx
        CFLAGS="$CFLAGS -D_QNX_SOURCE" ;;
  haiku*|beos*)
        core_var=haiku
        LIBS="$LIBS -lnetwork" ;;
  linux*) core_var=linux ;;
  *)
        AC_MSG_WARN([unrecognised host $host_os; the core uses the most
                     conservative variant (/dev/urandom, no SO_REUSEPORT
                     assumptions)]) ;;
esac
AM_CONDITIONAL([CORE_WIN32], [test "x$core_var" = "xnone"])
AM_CONDITIONAL([CORE_VAR_LINUX], [test "x$core_var" = "xlinux"])
AM_CONDITIONAL([CORE_VAR_BSD], [test "x$core_var" = "xbsd"])
AM_CONDITIONAL([CORE_VAR_HAIKU], [test "x$core_var" = "xhaiku"])
AM_CONDITIONAL([CORE_VAR_QNX], [test "x$core_var" = "xqnx"])
AM_CONDITIONAL([CORE_VAR_POSIX], [test "x$core_var" = "xposix"])
# NetBSD's libtool does not apply -export-symbols; its GNU ld takes a version script
AM_CONDITIONAL([NETBSD_VERSION_SCRIPT], [case $host_os in netbsd*) true;; *) false;; esac])
# for make fuzz, which compiles the core's sources itself (tests/Makefile.am)
AC_SUBST([core_var])
# CLOCK_MONOTONIC may need -lrt on older systems; sockets need more on some
AC_SEARCH_LIBS([clock_gettime], [rt])
AC_SEARCH_LIBS([dlopen], [dl])   # tuya_cloud_use_https finds libseatuya_cloud
AC_SEARCH_LIBS([socket], [socket network])
AC_SEARCH_LIBS([getaddrinfo], [nsl])

# newLISP, for make check to try seatuya.lsp's tuya:conf-* (skipped without it)
AC_PATH_PROG([NEWLISP], [newlisp])
AM_CONDITIONAL([HAVE_NEWLISP], [test -n "$NEWLISP"])
AM_PROG_AR
LT_INIT

# ---------- OpenSSL (optional, for seatuya-wizard-openssl only) ----------
# The library needs no crypto library: the C core carries its own AES,
# SHA-256 and MD5 (src/core/vendor).  Only the wizard's HTTPS uses one.
AC_ARG_WITH([openssl],
    [AS_HELP_STRING([--without-openssl], [do not build seatuya-wizard-openssl])],
    [with_openssl=$withval],
    [with_openssl=auto])
# pkg-config is a convenience, not a requirement (and its autoconf macros, pkg.m4,
# are not either): without it the libraries are looked for by name, and without
# them the wizard is not built
AC_PATH_TOOL([PKG_CONFIG], [pkg-config])
have_openssl=no
if test "x$with_openssl" != "xno"; then
    if test -n "$PKG_CONFIG" && $PKG_CONFIG --exists openssl 2> /dev/null; then
        have_openssl=yes
        OPENSSL_CFLAGS=`$PKG_CONFIG --cflags openssl`
        OPENSSL_LIBS=`$PKG_CONFIG --libs openssl`
    else
        AC_CHECK_HEADER([openssl/ssl.h],
            [AC_CHECK_LIB([ssl], [SSL_new],
                [have_openssl=yes; OPENSSL_CFLAGS=; OPENSSL_LIBS="-lssl -lcrypto"],
                [], [-lcrypto])])
    fi
fi
AC_SUBST([OPENSSL_CFLAGS])
AC_SUBST([OPENSSL_LIBS])
AM_CONDITIONAL([HAVE_OPENSSL], [test "x$have_openssl" = "xyes"])

# ---------- libtls (optional, for seatuya-wizard) ----------

AC_ARG_WITH([libtls],
    [AS_HELP_STRING([--with-libtls],
        [use libtls instead of OpenSSL BIO for HTTPS in seatuya-wizard])],
    [with_libtls=$withval],
    [with_libtls=auto])

use_libtls=no
if test "x$with_libtls" != "xno"; then
    if test -n "$PKG_CONFIG" && $PKG_CONFIG --exists libtls 2> /dev/null; then
        use_libtls=yes
        LIBTLS_CFLAGS=`$PKG_CONFIG --cflags libtls`
        LIBTLS_LIBS=`$PKG_CONFIG --libs libtls`
    else
        AC_CHECK_HEADER([tls.h],
            [AC_CHECK_LIB([tls], [tls_init],
                [use_libtls=yes; LIBTLS_CFLAGS=; LIBTLS_LIBS="-ltls"])])
    fi
    if test "x$use_libtls" != "xyes" && test "x$with_libtls" = "xyes"; then
        AC_MSG_ERROR([libtls requested but not found])
    fi
    AC_SUBST([LIBTLS_CFLAGS])
    AC_SUBST([LIBTLS_LIBS])
fi
AM_CONDITIONAL([USE_LIBTLS], [test "x$use_libtls" = "xyes"])
if test "x$use_libtls" = "xyes"; then
    AC_DEFINE([HAVE_LIBTLS], [1], [Define if libtls is available])
fi
# HTTPS for the Tuya cloud client is libseatuya_cloud, a library of its own (libseatuya needs no
# TLS): libtls if the wizard's check found it, else OpenSSL, else a stand-in whose calls all fail
AM_CONDITIONAL([CLOUD_LIBTLS], [test "x$use_libtls" = "xyes"])
AM_CONDITIONAL([CLOUD_OPENSSL], [test "x$use_libtls" != "xyes" && test "x$have_openssl" = "xyes"])
AM_CONDITIONAL([CLOUD_NOTLS], [test "x$use_libtls" != "xyes" && test "x$have_openssl" != "xyes"])
AC_MSG_NOTICE([seatuya-wizard TLS backend: $(test "x$use_libtls" = "xyes" && echo libtls || echo OpenSSL)])

if test "x$use_libtls" != "xyes" && test "x$with_libtls" != "xno"; then
    AC_MSG_NOTICE([])
    AC_MSG_NOTICE([  Tip: libtls was not found. The wizard will use OpenSSL, which works])
    AC_MSG_NOTICE([  fine, but libtls provides a cleaner and safer TLS API. To install it:])
    AC_MSG_NOTICE([])
    # Detect distro and suggest the right package command
    if test -f /etc/os-release; then
        # only ID, in a subshell: os-release's VERSION would replace ours
        os_id=$(. /etc/os-release && echo "$ID")
        case "$os_id" in
        ubuntu|debian|linuxmint|pop|elementary|zorin|kali|raspbian)
            AC_MSG_NOTICE([    sudo apt-get install libtls-dev]) ;;
        fedora)
            AC_MSG_NOTICE([    sudo dnf install libretls-devel]) ;;
        rhel|centos|rocky|alma|ol)
            AC_MSG_NOTICE([    sudo dnf install libretls-devel    (from EPEL)]) ;;
        opensuse*|suse|sles)
            AC_MSG_NOTICE([    sudo zypper addrepo https://download.opensuse.org/repositories/security:tls/openSUSE_Tumbleweed/security:tls.repo])
            AC_MSG_NOTICE([    sudo zypper refresh && sudo zypper install libretls-devel]) ;;
        arch|manjaro|endeavouros|artix|garuda)
            AC_MSG_NOTICE([    sudo pacman -S libressl]) ;;
        alpine)
            AC_MSG_NOTICE([    apk add libretls-dev]) ;;
        gentoo)
            AC_MSG_NOTICE([    sudo emerge dev-libs/libretls]) ;;
        void)
            AC_MSG_NOTICE([    sudo xbps-install libretls-devel]) ;;
        nixos)
            AC_MSG_NOTICE([    nix-env -iA nixpkgs.libretls    (or add to environment.systemPackages)]) ;;
        slackware)
            AC_MSG_NOTICE([    Install libtls from SlackBuilds.org]) ;;
        *)
            AC_MSG_NOTICE([    Install libretls or libressl from your package manager.]) ;;
        esac
    elif test "$(uname)" = "FreeBSD"; then
        AC_MSG_NOTICE([    pkg install libretls])
    elif test "$(uname)" = "OpenBSD"; then
        AC_MSG_NOTICE([    libtls is part of base OpenBSD — it should already be available.])
    elif test "$(uname)" = "NetBSD"; then
        AC_MSG_NOTICE([    pkg_add libretls])
    elif test "$(uname)" = "Darwin"; then
        AC_MSG_NOTICE([    brew install libressl])
    else
        AC_MSG_NOTICE([    Install libressl or libretls from your package manager.])
    fi
    AC_MSG_NOTICE([])
    AC_MSG_NOTICE([  Then re-run ./configure. To suppress this hint: ./configure --without-libtls])
    AC_MSG_NOTICE([])
fi

# Header / type checks
AC_CHECK_HEADERS([stdlib.h string.h unistd.h])
AC_TYPE_SIZE_T
AC_TYPE_UINT8_T
AC_TYPE_UINT32_T

# Where reports of unknown models go (tuya_report(3)), only on the user's yes: https://HOST/PATH.
# None by default (the author's host: details tbd); a program may set one (seatuya-report -u).
AC_ARG_WITH([report-url],
  [AS_HELP_STRING([--with-report-url=URL],
     [the https:// address reports of unknown models are sent to (default: none)])],
  [REPORT_URL=$withval], [REPORT_URL=])
AS_IF([test "x$REPORT_URL" = xno || test "x$REPORT_URL" = xyes], [REPORT_URL=])
AS_CASE([$REPORT_URL],
  [''], [],
  [*[[\\\"\ ]]*], [AC_MSG_ERROR([--with-report-url: no quote, backslash or blank allowed])],
  [https://?*/*], [],
  [AC_MSG_ERROR([--with-report-url: give https://HOST/PATH])])
AC_SUBST([REPORT_URL])
AC_CONFIG_FILES([src/cloud/report_url.c])
AC_CONFIG_FILES([Makefile
                 bindings/Makefile
                 bindings/node/Makefile
                 bindings/ada/Makefile
                 bindings/csharp/Makefile
                 bindings/lua/Makefile
                 bindings/perl/Makefile
                 bindings/python/Makefile
                 bindings/cpp/Makefile
                 bindings/java/Makefile
                 bindings/go/Makefile
                 bindings/ruby/Makefile
                 bindings/dart/Makefile
                 bindings/rust/Makefile
                 bindings/swift/Makefile
                 bindings/r/Makefile
                 bindings/php/Makefile
                 bindings/haskell/Makefile
                 bindings/ocaml/Makefile
                 bindings/tcl/Makefile
                 bindings/guile/Makefile
                 bindings/fsharp/Makefile
                 bindings/fortran/Makefile
                 bindings/d/Makefile
                 bindings/objc/Makefile
                 bindings/common-lisp/Makefile
                 bindings/erlang/Makefile
                 bindings/elixir/Makefile
                 bindings/clojure/Makefile
                 bindings/scala/Makefile
                 bindings/crystal/Makefile
                 bindings/pascal/Makefile
                 bindings/vala/Makefile
                 bindings/racket/Makefile
                 src/Makefile
                 include/Makefile
                 tests/Makefile
                 examples/Makefile])
# The device catalogue (POLICIES 4.1): tools/gencat turns db/ into one C file per device, compiled
# into libseatuya_catalog.a, from which the linker pulls only the devices a program names.
#   --disable-catalog          omit it
#   --enable-catalog=grouped   one object per category (about 46% smaller, category-granular linking)
#   --with-catalog-devices="stem stem ..."   only those models (default: all)
AC_ARG_ENABLE([catalog],
  [AS_HELP_STRING([--disable-catalog], [omit the device catalogue])],
  [], [enable_catalog=yes])
AC_ARG_WITH([catalog-devices],
  [AS_HELP_STRING([--with-catalog-devices=LIST], [space-separated model stems to include (default: all)])],
  [CATALOG_DEVICES="$withval"], [CATALOG_DEVICES=])
AS_IF([test x$enable_catalog = xgrouped], [CATALOG_MODE=grouped], [CATALOG_MODE=perdev])
AM_CONDITIONAL([CATALOG], [test x$enable_catalog != xno])
AC_SUBST([CATALOG_MODE])
AC_SUBST([CATALOG_DEVICES])

AC_SEARCH_LIBS([nearbyint], [m])
AC_OUTPUT
