/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Platform variants for macOS, FreeBSD, OpenBSD, NetBSD, DragonFly.
 * No conditional compilation: configure selects this file.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_plat.h"
#include "seatuya_crypto.h"

#include <sys/socket.h>
#include <stdlib.h>            /* arc4random_buf */
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

int tuya_plat_native_kind(void) { return TUYA_PLAT_POSIX; }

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
	/* Documented as infallible on every BSD and on macOS. */
	arc4random_buf(buf, (size_t)len);
	return 0;
}
