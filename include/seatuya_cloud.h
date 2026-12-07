/*
 * seatuya_cloud.h -- the Tuya cloud client's calls that are C only: a
 * transport is a function, which the FFI interface does not take (POLICIES
 * 3.2).  The rest of the client is in seatuya.h (tuya_cloud_new, tuya_cloud_call,
 * tuya_thing2dev, ...), and tuya_cloud_use_https(c) is the call a binding
 * makes to have HTTPS.  tuya_cloud(3) says it all.
 *
 * A transport sends REQUEST (LEN bytes, a whole HTTP/1.1 request) to HOST,
 * port 443, over TLS, hands every byte of the response to tuya_cloud_reply(),
 * and returns TUYA_OK or a TUYA_ERR_*.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef SEATUYA_CLOUD_H
#define SEATUYA_CLOUD_H

#include "seatuya.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*tuya_cloud_send_t)(void *arg, tuya_cloud_t *c, const char *host,
    const char *request, int len);

void tuya_cloud_set_transport(tuya_cloud_t *c, tuya_cloud_send_t send, void *arg);
int tuya_cloud_reply(tuya_cloud_t *c, const char *bytes, int len);

/* libseatuya_cloud's transport (HTTPS by libtls or OpenSSL; ARG is unused) */
int tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len);

#ifdef __cplusplus
}
#endif
#endif /* SEATUYA_CLOUD_H */
