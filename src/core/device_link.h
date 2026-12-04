/*
 * device_link.h -- what the entity layer (entity.c) keeps in a device
 * handle, which device.c holds without knowing.  Internal (not installed).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef DEVICE_LINK_H
#define DEVICE_LINK_H

#include "seatuya_core.h"

struct tuya_cat_device;
struct tuya_entity_state;

typedef struct {
	const struct tuya_cat_device *model;   /* NULL: none set */
	struct tuya_entity_state *es;          /* entity.c's: the dps' last values */
	/* called by device.c each time a frame fills the result set */
	void (*on_result)(tuya_device_t *dev);
	/* called by tuya_free() */
	void (*free_es)(struct tuya_entity_state *es);
	/* v1's tuya_set_async_mode (compat.c): its tuya_receive returns at
	   once when nothing is there */
	int v1_async;
} tuya_link_t;

tuya_link_t *tuya_device_link(tuya_device_t *dev);
/* device22 remapping on (ENABLE nonzero) or off; tuya_set_device22, v1's
   call, is the public way (POLICIES 3.10) */
int tuya_device22_enable(tuya_device_t *dev, int enable);
/* CONNECTED becomes READY: 1, else nothing changes: 0 (v1's
   tuya_set_session_ready, tuyapp's setSessionReady) */
int tuya_sock_set_ready(tuya_device_t *dev);
/* 1 when device22 remapping is on, else 0 (and for NULL) */
int tuya_device22_enabled(const tuya_device_t *dev);
/* For v1's calls (compat.c), which connect and negotiate apart:
   tuya_connect_tcp is tuya_connect_port without the negotiation, the
   session left INVALID; tuya_negotiate negotiates on a connected handle
   (3.4 and 3.5; the others are ESTABLISHED at once), disconnecting if it
   fails; tuya_session_begin sends the opening frame, tuya_session_end
   takes the device's reply (IN, LEN) and sends the closing one. */
int tuya_connect_tcp(tuya_device_t *dev, const char *host, int port);
int tuya_negotiate(tuya_device_t *dev);
int tuya_session_begin(tuya_device_t *dev);
int tuya_session_end(tuya_device_t *dev, const unsigned char *in, int len);

/* record ERR as the handle's last error (tuya_errno); returns ERR */
int tuya_device_fail(tuya_device_t *dev, int err);

#endif /* DEVICE_LINK_H */
