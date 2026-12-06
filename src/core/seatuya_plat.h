/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef SEATUYA_PLAT_H
#define SEATUYA_PLAT_H

#include <stddef.h>
#include <stdint.h>

/*
 * seatuya platform layer.  Internal; not exported from the shared
 * object and not part of any binding's surface.
 *
 * Supported: Linux, macOS, FreeBSD, OpenBSD, NetBSD, QNX Neutrino
 * (7.0+), WSL2, Win32.
 *
 * Everything platform-conditional in seatuya lives here.  The
 * protocol, crypto, and catalogue code is plain C17 with no
 * conditional compilation.
 *
 * WSL2 is a Linux build in every respect except discovery.  Its
 * network is NAT'd behind a virtual switch, so UDP broadcast from the
 * LAN never reaches the VM and a broadcast listener there hears
 * nothing.  WSL1 shares the Windows stack and does not have this
 * problem; WSL2 with networkingMode=mirrored does not either.  The
 * fallbacks are, in order: listen natively; call out to a native
 * Win32 helper over interop; sweep the subnet over TCP.  See
 * tuya_plat_kind() and tuya_run_helper().
 */

/* ------------------------------------------------------------------ */
/*  Variant hooks                                                     */
/*                                                                    */
/*  Three things differ WITHIN the POSIX family, so each is a         */
/*  separate definition in a var_*.c chosen by configure rather than  */
/*  an #ifdef inside plat_posix.c:                                    */
/*                                                                    */
/*    var_linux.c   getrandom(2), getifaddrs, SO_REUSEPORT            */
/*    var_bsd.c     arc4random_buf, getifaddrs, SO_REUSEPORT          */
/*                  (macOS, FreeBSD, OpenBSD, NetBSD, DragonFly)      */
/*    var_qnx.c     /dev/urandom, getifaddrs on 7.0+                  */
/*                                                                    */
/*  Win32 supplies all of them from plat_win32.c, since there is      */
/*  only one Windows.                                                 */
/* ------------------------------------------------------------------ */

/* TUYA_PLAT_POSIX or TUYA_PLAT_QNX; WSL is detected on top of this. */
int tuya_plat_native_kind(void);

/* Best-effort; a system without SO_REUSEPORT simply does nothing. */
void tuya_plat_set_reuseport(intptr_t sock);

/* Netmask prefix length for a local IPv4 address, or 24 if unknown. */
int tuya_plat_prefix_for(uint32_t addr_be);

/* ------------------------------------------------------------------ */
/*  Socket handle                                                     */
/* ------------------------------------------------------------------ */

/*
 * Win64 SOCKET is UINT_PTR, so a socket does not fit in an int.
 * intptr_t holds both that and a POSIX descriptor, and is the type
 * the public tuya_fd() returns for the same reason.
 */
typedef intptr_t tuya_sock_t;

enum { TUYA_SOCK_INVALID = -1 };     /* no socket */

/* WSAStartup on Win32, no-op elsewhere.  Refcounted; safe to nest. */
int  tuya_plat_init(void);
void tuya_plat_cleanup(void);

/* ------------------------------------------------------------------ */
/*  Platform identification                                           */
/* ------------------------------------------------------------------ */

enum tuya_plat_kind {
	TUYA_PLAT_POSIX = 0,   /* Linux, macOS, *BSD                     */
	TUYA_PLAT_WSL1,        /* shares the Windows network stack       */
	TUYA_PLAT_WSL2,        /* NAT'd VM; broadcast does not arrive    */
	TUYA_PLAT_WIN32,       /* native                                 */
	TUYA_PLAT_QNX,         /* Neutrino microkernel RTOS              */
	TUYA_PLAT_HAIKU        /* BeOS-compatible open-source OS         */
};

/*
 * Detected once and cached.  WSL is identified from
 * /proc/sys/kernel/osrelease, which carries "microsoft" in both
 * versions and "WSL2" in the second.  A mirrored-networking WSL2
 * still reports TUYA_PLAT_WSL2: it cannot be distinguished reliably,
 * so discovery attempts a native listen first regardless and only
 * falls back when that yields nothing.
 */
enum tuya_plat_kind tuya_plat_kind(void);

/* Human-readable, static storage. */
const char *tuya_plat_name(void);

/*
 * Whether this WSL2 instance can launch Windows executables, i.e.
 * whether binfmt_misc has the interop handler registered.  0 on any
 * non-WSL platform.
 */
int tuya_wsl_interop(void);

/* ------------------------------------------------------------------ */
/*  TCP                                                               */
/* ------------------------------------------------------------------ */

/*
 * Resolve and connect.  timeout_ms is a real deadline enforced with
 * poll(), not a fixed sleep.
 *
 * With nonblock, may return TUYA_ERR_AGAIN with *out set to a socket
 * whose connect is still in flight; poll it for writability and call
 * tuya_tcp_connect_finish().
 *
 * Returns TUYA_OK, or a negative TUYA_ERR_* from <seatuya.h>:
 * TUYA_ERR_RESOLVE when the host has no address, TUYA_ERR_NOMEM when no
 * socket could be made for any of its addresses.
 */
int tuya_tcp_connect(const char *host, int port, int timeout_ms,
                     int nonblock, tuya_sock_t *out);
int tuya_tcp_connect_finish(tuya_sock_t s);

int tuya_sock_nonblocking(tuya_sock_t s, int on);

/*
 * Wait for readability (want_write == 0) or writability.
 * Returns 1 ready, 0 timed out, negative TUYA_ERR_* on failure.
 * timeout_ms < 0 blocks indefinitely.
 */
int tuya_sock_wait(tuya_sock_t s, int want_write, int timeout_ms);

/* Bytes transferred, or negative TUYA_ERR_*.  TUYA_ERR_AGAIN when
 * non-blocking and the operation would block. */
int tuya_sock_send(tuya_sock_t s, const void *buf, int len);
int tuya_sock_recv(tuya_sock_t s, void *buf, int cap);

void tuya_sock_close(tuya_sock_t s);

/* ------------------------------------------------------------------ */
/*  UDP (discovery)                                                   */
/* ------------------------------------------------------------------ */

/*
 * Bind a UDP socket for receiving broadcasts, with SO_REUSEADDR (and
 * SO_REUSEPORT where it exists, which the BSDs and macOS need in
 * order to share ports 6666/6667 with another listener).
 */
int tuya_udp_listen(int port, tuya_sock_t *out);

/*
 * Receive one datagram.  from receives the sender's address as text.
 * Returns the payload length, 0 on timeout, or negative TUYA_ERR_*.
 */
int tuya_udp_recv(tuya_sock_t s, void *buf, int cap,
                  char *from, int fromcap, int timeout_ms);

/*
 * The local IPv4 address and prefix length of the interface that
 * would be used to reach the default gateway, for the TCP sweep
 * fallback.  Returns TUYA_OK or negative.
 */
int tuya_local_subnet(char *addr, int addrcap, int *prefix_len);

/*
 * Address <-> string, wrapping the platform's inet_* so callers above
 * the platform layer (discovery's sweep) need no socket headers and
 * stay free of AF_INET / byte-order specifics.  addr_be is an IPv4
 * address in network byte order.
 */
uint32_t tuya_ipv4_parse(const char *dotted);            /* -> net order */
int      tuya_ipv4_format(uint32_t addr_be, char *out, int cap);

/* ------------------------------------------------------------------ */
/*  Time                                                              */
/* ------------------------------------------------------------------ */

/* Monotonic milliseconds; unaffected by wall-clock changes. */
int64_t tuya_now_ms(void);

void tuya_sleep_ms(int ms);

/* ------------------------------------------------------------------ */
/*  Subprocess (WSL2 -> Win32 call-out)                               */
/* ------------------------------------------------------------------ */

/*
 * Run a helper and capture stdout.  Used only on WSL2, to invoke a
 * native Win32 scanner that can see LAN broadcast traffic.
 *
 * argv is NULL-terminated and does not include the program name.
 * out receives at most cap-1 bytes plus a NUL.  Returns the number of
 * bytes captured, or negative TUYA_ERR_*.  No shell is involved, so
 * no quoting rules apply and no metacharacter can be interpreted.
 *
 * Not implemented on Win32 (returns TUYA_ERR_STATE): a native build
 * has no reason to call out.
 */
int tuya_run_helper(const char *exe, const char *const *argv,
                    char *out, int cap, int timeout_ms);

/*
 * Locate the Win32 helper from WSL2.  Search order: $SEATUYA_SCAN_EXE,
 * a seatuya-scan.exe beside the running binary, then PATH.  Writes an
 * executable path and returns TUYA_OK, or TUYA_ERR_STATE if none is
 * found.
 */
int tuya_find_helper(char *path, int cap);

/*
 * The directories where models are loaded from at run time, most
 * important first, each ended by a newline, appended to OUT (a
 * tuya_sa_t, devmodel.h).  POSIX: $XDG_DATA_HOME (or ~/.local/share),
 * then each of $XDG_DATA_DIRS (or /usr/local/share:/usr/share), each
 * followed by /seatuya/devices; relative entries are ignored, as the XDG
 * Base Directory specification says.  Win32: %APPDATA%\seatuya\devices.
 */
struct tuya_sa;
void tuya_plat_model_dirs(struct tuya_sa *out);

/*
 * Where seatuya keeps its state, appended to OUT: POSIX
 * $XDG_STATE_HOME/seatuya (or ~/.local/state/seatuya); Win32
 * %LOCALAPPDATA%\seatuya.  Nothing is appended when neither is known.
 * tuya_plat_mkdirs makes a directory and its parents (POSIX mode 700);
 * tuya_plat_write_file writes a file through a new temporary name beside
 * it, renamed into place.  Both return 0 or -1.
 */
void tuya_plat_state_dir(struct tuya_sa *out);
int tuya_plat_mkdirs(const char *path);
int tuya_plat_write_file(const char *path, const char *data, size_t len);

#endif /* SEATUYA_PLAT_H */
