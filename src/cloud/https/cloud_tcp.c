/*
 * cloud_tcp.c -- a TCP connection for the cloud transports of
 * libseatuya_cloud (cloud_https_libtls.c, cloud_https_openssl.c), with a
 * time limit on connecting, sending and receiving.  POSIX.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

/* connect, waiting at most SECS */
static int
connect_within(int fd, const struct sockaddr *a, socklen_t n, int secs)
{
	int fl = fcntl(fd, F_GETFL);
	if (fl < 0 || fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0)
		return -1;
	if (connect(fd, a, n) != 0) {
		struct pollfd p = { fd, POLLOUT, 0 };
		int e = 0;
		socklen_t el = sizeof e;
		if (errno != EINPROGRESS || poll(&p, 1, secs * 1000) != 1
		    || getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &el) != 0 || e != 0)
			return -1;
	}
	return fcntl(fd, F_SETFL, fl);
}

int
tuya_cloud_tcp(const char *host, const char *port, int secs)
{
	struct addrinfo hints, *res, *ai;
	struct timeval tv = { secs, 0 };
	int fd = -1;

	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(host, port, &hints, &res) != 0)
		return TUYA_ERR_RESOLVE;
	for (ai = res; ai; ai = ai->ai_next) {
		fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
		if (fd < 0)
			continue;
		if (connect_within(fd, ai->ai_addr, ai->ai_addrlen, secs) == 0)
			break;
		close(fd);
		fd = -1;
	}
	freeaddrinfo(res);
	if (fd < 0)
		return TUYA_ERR_CONNECT;
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
	return fd;
}

/* the transport of libseatuya_cloud, set by a plain call: a binding passes no function
   pointer (POLICIES 3.2) */
int
tuya_cloud_use_https(tuya_cloud_t *c)
{
	if (!c)
		return TUYA_ERR_INVAL;
	tuya_cloud_set_transport(c, tuya_cloud_https, NULL);
	return TUYA_OK;
}
