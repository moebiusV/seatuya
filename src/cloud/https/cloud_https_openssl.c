/*
 * cloud_https_openssl.c -- tuya_cloud_https by OpenSSL, in
 * libseatuya_cloud, where libtls is not found.  The certificate is
 * checked against the system's CAs and the host name.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <openssl/ssl.h>
#include <unistd.h>

int
tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len)
{
	SSL_CTX *ctx = NULL;
	SSL *s = NULL;
	char buf[8192];
	int fd, rc = TUYA_ERR_IO;

	(void)arg;
	if ((fd = tuya_cloud_tcp(host, "443", 15)) < 0)
		return fd;
	if (!(ctx = SSL_CTX_new(TLS_client_method())) || SSL_CTX_set_default_verify_paths(ctx) != 1
	    || SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION) != 1) {
		rc = TUYA_ERR_CONNECT;
		goto out;
	}
	SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
	if (!(s = SSL_new(ctx)) || SSL_set_fd(s, fd) != 1 || SSL_set_tlsext_host_name(s, host) != 1
	    || SSL_set1_host(s, host) != 1 || SSL_connect(s) != 1) {
		rc = TUYA_ERR_CONNECT;
		goto out;
	}
	for (int off = 0; off < len;) {
		int w = SSL_write(s, request + off, len - off);
		if (w <= 0)
			goto out;
		off += w;
	}
	for (;;) {
		int r = SSL_read(s, buf, (int)sizeof buf);
		if (r <= 0) {
			int e = SSL_get_error(s, r);
			if (e == SSL_ERROR_ZERO_RETURN || (e == SSL_ERROR_SYSCALL && r == 0))
				break;   /* closed: a server that does not send close_notify too */
			goto out;
		}
		if ((rc = tuya_cloud_reply(c, buf, r)) != TUYA_OK)
			goto out;
	}
	rc = TUYA_OK;
out:
	if (s) {
		SSL_shutdown(s);
		SSL_free(s);
	}
	SSL_CTX_free(ctx);
	close(fd);
	return rc;
}
