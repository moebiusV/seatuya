/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Platform variant for any other POSIX system (illumos, Solaris, ...): the
 * most conservative one, with no SO_REUSEPORT (not every system has it) and
 * /dev/urandom for random bytes.  No conditional compilation: configure
 * selects this file.
 */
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

int tuya_plat_native_kind(void) { return TUYA_PLAT_POSIX; }

void tuya_plat_set_reuseport(intptr_t sock)
{
	(void)sock;       /* SO_REUSEADDR, set where the socket is made, is all there is */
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

/* /dev/urandom: every POSIX system we know of has it */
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
