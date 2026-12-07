/*
 * cloud_https_none.c -- tuya_cloud_https where configure found no TLS
 * (or --with-tls=no): every call fails, and says so.  A program still
 * links, and what needs no network (tuya_thing2dev) still works.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

int
tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len)
{
	(void)arg;
	(void)c;
	(void)host;
	(void)request;
	(void)len;
	return TUYA_ERR_CONNECT;   /* seatuya was built without TLS: ./configure --with-tls */
}
