/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Platform variants for QNX Neutrino 7.0 and later.
 * No conditional compilation: configure selects this file.
 */
#define _QNX_SOURCE

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_plat.h"
#include "seatuya_crypto.h"

#include <sys/socket.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

int tuya_plat_native_kind(void) { return TUYA_PLAT_QNX; }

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

/*
 * Neutrino has no getrandom(2), and arc4random_buf availability
 * varies by release, so /dev/urandom -- which QNX has always
 * provided -- is the dependable choice rather than the fallback.
 */
int tuya_random(uint8_t *buf, int len)
{
	int fd, got = 0;

	if (!buf || len < 0) return -1;
	if (len == 0) return 0;

	fd = open("/dev/urandom", O_RDONLY);
	if (fd < 0) return -1;
	while (got < len) {
		ssize_t n = read(fd, buf + got, (size_t)(len - got));
		if (n <= 0) { close(fd); return -1; }
		got += (int)n;
	}
	close(fd);
	return 0;
}
