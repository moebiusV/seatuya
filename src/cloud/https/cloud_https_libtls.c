/*
 * cloud_https_libtls.c -- tuya_cloud_https by libtls (LibreSSL's API;
 * libretls on OpenSSL), in libseatuya_cloud.  The certificate is checked
 * against the system's CAs and the host name (libtls's defaults).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <tls.h>
#include <unistd.h>

int
tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len)
{
	struct tls_config *cfg = NULL;
	struct tls *t = NULL;
	char buf[8192];
	int fd, rc = TUYA_ERR_IO;

	(void)arg;
	if ((fd = tuya_cloud_tcp(host, "443", 15)) < 0)
		return fd;
	if (!(cfg = tls_config_new()) || !(t = tls_client()) || tls_configure(t, cfg) != 0
	    || tls_connect_socket(t, fd, host) != 0 || tls_handshake(t) != 0) {
		rc = TUYA_ERR_CONNECT;
		goto out;
	}
	for (int off = 0; off < len;) {
		ssize_t w = tls_write(t, request + off, (size_t)(len - off));
		if (w == TLS_WANT_POLLIN || w == TLS_WANT_POLLOUT)
			continue;
		if (w <= 0)
			goto out;
		off += (int)w;
	}
	for (;;) {
		ssize_t r = tls_read(t, buf, sizeof buf);
		if (r == TLS_WANT_POLLIN || r == TLS_WANT_POLLOUT)
			continue;
		if (r < 0)
			goto out;
		if (r == 0)
			break;
		if ((rc = tuya_cloud_reply(c, buf, (int)r)) != TUYA_OK)
			goto out;
	}
	rc = TUYA_OK;
out:
	if (t) {
		tls_close(t);
		tls_free(t);
	}
	tls_config_free(cfg);
	close(fd);
	return rc;
}
