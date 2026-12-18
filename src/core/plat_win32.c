/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * seatuya platform layer -- Winsock implementation.
 *
 * Winsock is a different API from BSD sockets, not a variant of it:
 * different handle type (SOCKET is UINT_PTR, not int), different
 * error retrieval (WSAGetLastError, not errno), different lifecycle
 * (WSAStartup), different close (closesocket).  So it is a separate
 * file rather than a set of #ifdefs, and contains none.
 *
 * There is only one Windows, so the variant hooks that POSIX splits
 * across var_linux.c / var_bsd.c / var_qnx.c all live here.
 */

/* _WIN32_WINNT=0x0600 (WSAPoll, GetTickCount64) comes from configure. */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_plat.h"
#include "seatuya_core.h"
#include "sa.h"
#include "seatuya_crypto.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <bcrypt.h>

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static SOCKET
sock_of(tuya_sock_t s)
{
	return (SOCKET)s;
}

static int map_err(int e)
{
	if (e == WSAEWOULDBLOCK)  return TUYA_ERR_AGAIN;
	if (e == WSAETIMEDOUT)    return TUYA_ERR_TIMEOUT;
	if (e == WSAECONNREFUSED || e == WSAEHOSTUNREACH || e == WSAENETUNREACH)
		return TUYA_ERR_CONNECT;
	return TUYA_ERR_IO;
}

/* ------------------------------------------------------------------ */
/*  variant hooks                                                     */
/* ------------------------------------------------------------------ */

int tuya_plat_native_kind(void) { return TUYA_PLAT_WIN32; }

void tuya_plat_set_reuseport(intptr_t sock)
{
	/* No equivalent on Windows, and none needed: SO_REUSEADDR there
	 * already permits the multiple-bind case this exists for. */
	(void)sock;
}

int tuya_plat_prefix_for(uint32_t addr_be)
{
	IP_ADAPTER_INFO *info = NULL, *p;
	ULONG len = 0;
	int bits = 24;

	if (GetAdaptersInfo(NULL, &len) != ERROR_BUFFER_OVERFLOW) return bits;
	info = (IP_ADAPTER_INFO *)malloc(len);
	if (!info) return bits;

	if (GetAdaptersInfo(info, &len) == NO_ERROR) {
		for (p = info; p; p = p->Next) {
			IP_ADDR_STRING *a;
			for (a = &p->IpAddressList; a; a = a->Next) {
				if (inet_addr(a->IpAddress.String) != addr_be) continue;
				{
					uint32_t mask = ntohl(inet_addr(a->IpMask.String));
					bits = 0;
					while (mask & 0x80000000u) { bits++; mask <<= 1; }
				}
				free(info);
				return bits;
			}
		}
	}
	free(info);
	return bits;
}

int tuya_random(uint8_t *buf, int len)
{
	if (!buf || len < 0) return -1;
	if (len == 0) return 0;
	return BCryptGenRandom(NULL, buf, (ULONG)len,
	                       BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0 ? 0 : -1;
}

/* ------------------------------------------------------------------ */
/*  init / identification / time                                      */
/* ------------------------------------------------------------------ */

static int plat_refs = 0;

int tuya_plat_init(void)
{
	if (plat_refs++ == 0) {
		WSADATA wsa;
		if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
			plat_refs = 0;
			return TUYA_ERR_STATE;
		}
	}
	return TUYA_OK;
}

void tuya_plat_cleanup(void)
{
	if (plat_refs > 0 && --plat_refs == 0) WSACleanup();
}

enum tuya_plat_kind tuya_plat_kind(void) { return TUYA_PLAT_WIN32; }
const char *tuya_plat_name(void)         { return "win32"; }
int tuya_wsl_interop(void)               { return 0; }

int64_t tuya_now_ms(void) { return (int64_t)GetTickCount64(); }
void tuya_sleep_ms(int ms) { if (ms > 0) Sleep((DWORD)ms); }

/* ------------------------------------------------------------------ */
/*  sockets                                                           */
/* ------------------------------------------------------------------ */

int tuya_sock_nonblocking(tuya_sock_t s, int on)
{
	u_long mode = on ? 1u : 0u;
	return ioctlsocket(sock_of(s), (long)FIONBIO, &mode) == 0
	       ? TUYA_OK : TUYA_ERR_IO;
}

int tuya_sock_wait(tuya_sock_t s, int want_write, int timeout_ms)
{
	WSAPOLLFD p;
	int r;

	memset(&p, 0, sizeof p);
	p.fd = sock_of(s);
	p.events = (short)(want_write ? POLLOUT : POLLIN);

	r = WSAPoll(&p, 1, timeout_ms);
	if (r < 0)  return map_err(WSAGetLastError());
	if (r == 0) return 0;
	if (p.revents & (POLLERR | POLLNVAL)) return TUYA_ERR_IO;
	return 1;
}

void tuya_sock_close(tuya_sock_t s)
{
	if (s != TUYA_SOCK_INVALID) closesocket(sock_of(s));
}

int tuya_sock_send(tuya_sock_t s, const void *buf, int len)
{
	int n = send(sock_of(s), (const char *)buf, len, 0);
	return (n < 0) ? map_err(WSAGetLastError()) : n;
}

int tuya_sock_recv(tuya_sock_t s, void *buf, int cap)
{
	int n = recv(sock_of(s), (char *)buf, cap, 0);
	return (n < 0) ? map_err(WSAGetLastError()) : n;
}

int tuya_tcp_connect(const char *host, int port, int timeout_ms,
                     int nonblock, tuya_sock_t *out)
{
	struct addrinfo hints, *res = NULL, *ai;
	char portstr[16];
	int rc, err = TUYA_ERR_CONNECT, tried = 0;

	if (!host || !out) return TUYA_ERR_INVAL;
	*out = TUYA_SOCK_INVALID;

	snprintf(portstr, sizeof portstr, "%d", port ? port : TUYA_DEFAULT_PORT);

	memset(&hints, 0, sizeof hints);
	hints.ai_family   = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

	if (getaddrinfo(host, portstr, &hints, &res) != 0 || !res)
		return TUYA_ERR_RESOLVE;

	for (ai = res; ai; ai = ai->ai_next) {
		tuya_sock_t s = (tuya_sock_t)socket(ai->ai_family, ai->ai_socktype,
		                                    ai->ai_protocol);
		int one = 1;

		if (sock_of(s) == INVALID_SOCKET) continue;
		tried = 1;
		setsockopt(sock_of(s), IPPROTO_TCP, TCP_NODELAY,
		           (const char *)&one, sizeof one);

		if (tuya_sock_nonblocking(s, 1) != TUYA_OK) {
			tuya_sock_close(s);
			continue;
		}

		rc = connect(sock_of(s), ai->ai_addr, (int)ai->ai_addrlen);
		if (rc == 0) {
			if (!nonblock) tuya_sock_nonblocking(s, 0);
			*out = s;
			freeaddrinfo(res);
			return TUYA_OK;
		}
		if (WSAGetLastError() != WSAEWOULDBLOCK) {
			err = map_err(WSAGetLastError());
			tuya_sock_close(s);
			continue;
		}
		if (nonblock) {
			*out = s;
			freeaddrinfo(res);
			return TUYA_ERR_AGAIN;
		}

		rc = tuya_sock_wait(s, 1, timeout_ms);
		if (rc == 1 && tuya_tcp_connect_finish(s) == TUYA_OK) {
			tuya_sock_nonblocking(s, 0);
			*out = s;
			freeaddrinfo(res);
			return TUYA_OK;
		}
		err = (rc == 0) ? TUYA_ERR_TIMEOUT : TUYA_ERR_CONNECT;
		tuya_sock_close(s);
	}

	freeaddrinfo(res);
	return tried ? err : TUYA_ERR_NOMEM;   /* no socket could be made */
}

int tuya_tcp_connect_finish(tuya_sock_t s)
{
	int soerr = 0, len = (int)sizeof soerr;

	if (getsockopt(sock_of(s), SOL_SOCKET, SO_ERROR, (char *)&soerr, &len) != 0)
		return TUYA_ERR_IO;
	return soerr ? map_err(soerr) : TUYA_OK;
}

int tuya_udp_listen(int port, tuya_sock_t *out)
{
	struct sockaddr_in sa;
	tuya_sock_t s;
	int one = 1;

	if (!out) return TUYA_ERR_INVAL;
	*out = TUYA_SOCK_INVALID;

	s = (tuya_sock_t)socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_of(s) == INVALID_SOCKET) return TUYA_ERR_IO;

	setsockopt(sock_of(s), SOL_SOCKET, SO_REUSEADDR,
	           (const char *)&one, sizeof one);
	setsockopt(sock_of(s), SOL_SOCKET, SO_BROADCAST,
	           (const char *)&one, sizeof one);
	tuya_plat_set_reuseport((intptr_t)s);

	memset(&sa, 0, sizeof sa);
	sa.sin_family      = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_ANY);
	sa.sin_port        = htons((unsigned short)port);

	if (bind(sock_of(s), (struct sockaddr *)&sa, sizeof sa) != 0) {
		int e = map_err(WSAGetLastError());
		tuya_sock_close(s);
		return e;
	}
	*out = s;
	return TUYA_OK;
}

int tuya_udp_recv(tuya_sock_t s, void *buf, int cap,
                  char *from, int fromcap, int timeout_ms)
{
	struct sockaddr_in sa;
	int slen = (int)sizeof sa;
	int rc, n;

	rc = tuya_sock_wait(s, 0, timeout_ms);
	if (rc <= 0) return rc;

	memset(&sa, 0, sizeof sa);
	n = recvfrom(sock_of(s), (char *)buf, cap, 0, (struct sockaddr *)&sa, &slen);
	if (n < 0) return map_err(WSAGetLastError());

	if (from && fromcap > 0) {
		if (!inet_ntop(AF_INET, &sa.sin_addr, from, (size_t)fromcap))
			from[0] = '\0';
	}
	return n;
}

int tuya_local_subnet(char *addr, int addrcap, int *prefix_len)
{
	struct sockaddr_in probe, local;
	int len = (int)sizeof local;
	tuya_sock_t s;

	if (!addr || addrcap < 16) return TUYA_ERR_INVAL;
	if (prefix_len) *prefix_len = 24;

	s = (tuya_sock_t)socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_of(s) == INVALID_SOCKET) return TUYA_ERR_IO;

	memset(&probe, 0, sizeof probe);
	probe.sin_family      = AF_INET;
	probe.sin_port        = htons(53);
	probe.sin_addr.s_addr = inet_addr("192.0.2.1");

	if (connect(sock_of(s), (struct sockaddr *)&probe, sizeof probe) != 0 ||
	    getsockname(sock_of(s), (struct sockaddr *)&local, &len) != 0) {
		tuya_sock_close(s);
		return TUYA_ERR_IO;
	}
	tuya_sock_close(s);

	if (!inet_ntop(AF_INET, &local.sin_addr, addr, (size_t)addrcap))
		return TUYA_ERR_IO;
	if (prefix_len)
		*prefix_len = tuya_plat_prefix_for(local.sin_addr.s_addr);
	return TUYA_OK;
}


uint32_t tuya_ipv4_parse(const char *dotted)
{
	struct in_addr ia;
	if (!dotted || inet_pton(AF_INET, dotted, &ia) != 1) return 0;
	return (uint32_t)ia.s_addr;
}

int tuya_ipv4_format(uint32_t addr_be, char *out, int cap)
{
	struct in_addr ia;
	ia.s_addr = addr_be;
	return inet_ntop(AF_INET, &ia, out, (size_t)cap) ? TUYA_OK : TUYA_ERR_IO;
}

/* ------------------------------------------------------------------ */
/*  helper subprocess                                                 */
/* ------------------------------------------------------------------ */

int tuya_run_helper(const char *exe, const char *const *argv,
                    char *out, int cap, int timeout_ms)
{
	/* A native build has no reason to call out to itself. */
	(void)exe; (void)argv; (void)out; (void)cap; (void)timeout_ms;
	return TUYA_ERR_STATE;
}

int tuya_find_helper(char *path, int cap)
{
	(void)path; (void)cap;
	return TUYA_ERR_STATE;
}

/* ------------------------------------------------------------------ */
/*  Where models are loaded from at run time (model.c)                */
/* ------------------------------------------------------------------ */

void
tuya_plat_model_dirs(tuya_sa_t *out)
{
	const char *app = getenv("APPDATA");
	if (app && app[0]) {
		tuya_sa_cats(out, app);
		tuya_sa_cats(out, "\\seatuya\\devices\n");
	}
}

void
tuya_plat_state_dir(tuya_sa_t *out)
{
	const char *s = getenv("LOCALAPPDATA");
	if (s && s[0]) {
		tuya_sa_cats(out, s);
		tuya_sa_cats(out, "\\seatuya");
	}
}

int
tuya_plat_mkdirs(const char *path)
{
	tuya_sa_t p = { 0 };
	int rc = 0;
	if (!path || !*path)
		return -1;
	tuya_sa_cats(&p, path);
	for (char *q = p.s + 1; ; q++) {
		if (*q == '\\' || *q == '/' || *q == 0) {
			char c = *q;
			*q = 0;
			if (!(q - p.s == 2 && p.s[1] == ':') && !CreateDirectoryA(p.s, NULL)
			    && GetLastError() != ERROR_ALREADY_EXISTS)
				rc = -1;
			*q = c;
			if (!c || rc)
				break;
		}
	}
	tuya_sa_free(&p);
	return rc;
}

int
tuya_plat_write_file(const char *path, const char *data, size_t len)
{
	tuya_sa_t tmp = { 0 };
	unsigned char r[8];
	int rc = -1;
	HANDLE h;
	DWORD w;
	if (tuya_random(r, (int)sizeof r) != 0)
		return -1;
	tuya_sa_printf(&tmp, "%s.%02x%02x%02x%02x%02x%02x%02x%02x", path, r[0], r[1], r[2], r[3],
	    r[4], r[5], r[6], r[7]);
	h = CreateFileA(tmp.s, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h == INVALID_HANDLE_VALUE)
		goto out;
	if (len > 0xFFFFFFFFu || !WriteFile(h, data, (DWORD)len, &w, NULL) || w != len
	    || !FlushFileBuffers(h)) {
		CloseHandle(h);
		DeleteFileA(tmp.s);
		goto out;
	}
	CloseHandle(h);
	if (MoveFileExA(tmp.s, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		rc = 0;
	else
		DeleteFileA(tmp.s);
out:
	tuya_sa_free(&tmp);
	return rc;
}
