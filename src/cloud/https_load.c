/*
 * https_load.c -- tuya_cloud_use_https: the HTTPS transport is in libseatuya_cloud
 * (src/cloud/https), a library of its own so that libseatuya needs no TLS; it is
 * found when it is first used.  SEATUYA_CLOUD_LIB names it (a path), for a tree
 * that is not installed; else the soname the system's loader knows.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <stdlib.h>

#ifdef HAVE_DLFCN_H
#include <dlfcn.h>

static tuya_cloud_send_t
find_transport(void)
{
	static tuya_cloud_send_t found;
	static const char *const names[] = { "libseatuya_cloud.so.2", "libseatuya_cloud.2.dylib",
	    "libseatuya_cloud.so", "libseatuya_cloud.dylib" };
	const char *env = getenv("SEATUYA_CLOUD_LIB");
	void *h = NULL;

	if (found)
		return found;
	if (env && *env)
		h = dlopen(env, RTLD_NOW | RTLD_LOCAL);
	for (size_t i = 0; !h && !(env && *env) && i < sizeof names / sizeof *names; i++)
		h = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
	if (!h)
		return NULL;
	/* a function pointer from dlsym: the one conversion C leaves to the system */
	*(void **)(&found) = dlsym(h, "tuya_cloud_https");
	return found;
}
#else
static tuya_cloud_send_t
find_transport(void)
{
	return NULL;
}
#endif

int
tuya_cloud_use_https(tuya_cloud_t *c)
{
	tuya_cloud_send_t send;

	if (!c)
		return TUYA_ERR_STATE;
	send = find_transport();
	if (!send) {
		tuya_cloud_failc(c, TUYA_ERR_STATE, "no HTTPS transport: libseatuya_cloud is not "
		    "installed (it is made when configure finds libtls or OpenSSL), or not found");
		return TUYA_ERR_STATE;
	}
	tuya_cloud_set_transport(c, send, NULL);
	return TUYA_OK;
}
