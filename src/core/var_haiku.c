/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Platform variants for Haiku (the BeOS-compatible open-source OS).
 * No conditional compilation: configure selects this file.
 *
 * Haiku is POSIX enough that plat_posix.c serves it unchanged; only
 * these three variant hooks differ, and they mostly match the BSD
 * shape.  The one BeOS heritage that matters here: getifaddrs exists
 * (libnetwork), SO_REUSEPORT exists, and the CSPRNG is arc4random,
 * inherited from the BSD-derived network stack.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_plat.h"
#include "seatuya_crypto.h"

#include <stdlib.h>                /* arc4random_buf */
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <string.h>

/*
 * Haiku reports as its own kind.  It is not BeOS -- BeOS proper is
 * unmaintained since 2001 and has no modern toolchain -- but it is
 * the living continuation of that lineage, so callers that special-
 * case desktop latency behaviour can recognise it.
 */
int tuya_plat_native_kind(void) { return TUYA_PLAT_HAIKU; }

void tuya_plat_set_reuseport(intptr_t sock)
{
	int one = 1;
	setsockopt((int)sock, SOL_SOCKET, SO_REUSEPORT, &one, sizeof one);
}

int tuya_plat_prefix_for(uint32_t addr_be)
{
	struct ifaddrs *ifa, *p;
	int bits = 24;

	if (getifaddrs(&ifa) != 0) return bits;
	for (p = ifa; p; p = p->ifa_next) {
		struct sockaddr_in *a, *m;
		if (!p->ifa_addr || p->ifa_addr->sa_family != AF_INET) continue;
		a = (struct sockaddr_in *)p->ifa_addr;
		if (a->sin_addr.s_addr != addr_be) continue;
		m = (struct sockaddr_in *)p->ifa_netmask;
		if (m) {
			uint32_t mask = ntohl(m->sin_addr.s_addr);
			bits = 0;
			while (mask & 0x80000000u) { bits++; mask <<= 1; }
		}
		break;
	}
	freeifaddrs(ifa);
	return bits;
}

int tuya_random(uint8_t *buf, int len)
{
	if (!buf || len < 0) return -1;
	if (len == 0) return 0;
	arc4random_buf(buf, (size_t)len);   /* BSD-derived stack; present */
	return 0;
}
