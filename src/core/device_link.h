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
} tuya_link_t;

tuya_link_t *tuya_device_link(tuya_device_t *dev);
/* device22 remapping on (ENABLE nonzero) or off; tuya_set_device22 is
   the public way */
int tuya_device22_enable(tuya_device_t *dev, int enable);
/* CONNECTED becomes READY: 1, else nothing changes: 0 (tuyapp's
   setSessionReady; the core's own tests use it) */
int tuya_sock_set_ready(tuya_device_t *dev);
/* 1 when device22 remapping is on, else 0 (and for NULL) */
int tuya_device22_enabled(const tuya_device_t *dev);
/* tuya_negotiate negotiates on a handle connected by tuya_connect_tcp
   (3.4 and 3.5; the others are ESTABLISHED at once), disconnecting if it
   fails.  tuya_connect_tcp, tuya_session_begin and tuya_session_end are
   public (seatuya.h, "The handshake, step by step"). */
int tuya_negotiate(tuya_device_t *dev);

/* record ERR as the handle's last error (tuya_errno); returns ERR */
int tuya_device_fail(tuya_device_t *dev, int err);

/* a handle more uses the device (an object made by tuya_obj_open): the device is freed when the last lets go */
void tuya_device_retain(tuya_device_t *d);

#endif /* DEVICE_LINK_H */
