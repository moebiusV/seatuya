/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * overlay.h -- the protocol overlay: what is known of a device that
 * tuya-local's files do not say.  Internal to the library (not installed);
 * the public call is tuya_overlay_apply (seatuya.h).
 *
 * tuya-local records no protocol version in its device files; the same
 * model can ship on different firmware.  "This product speaks 3.5" or
 * "needs the device22 remapping" is knowledge that comes from talking to
 * the hardware, and overlay.c is where it is kept.  The columns are
 * independent: a wire version ("3.1" "3.3" "3.4" "3.5") and a separate
 * device22 flag, as they are separate facts.
 */
#ifndef OVERLAY_H
#define OVERLAY_H

#include <stdint.h>

#include "seatuya_core.h"

enum { TUYA_OVERLAY_DEVICE = 0, TUYA_OVERLAY_PRODUCT, TUYA_OVERLAY_CONFIG };

typedef struct {
	const char *version;   /* "3.5": always a valid version string */
	int device22;
	const char *poll;      /* "101,102,...", or NULL */
	const char *matched;   /* the key of the row that matched, or NULL */
	int kind;              /* TUYA_OVERLAY_*, or -1 */
} tuya_overlay_t;

/* what a device with no row gets: 3.3 and tuya-local's probe list */
extern const char tuya_overlay_default_version[];
extern const char tuya_overlay_default_poll[];

/*
 * The row for a device, by its id, then its product id, then its model's
 * stem (any may be NULL).  TUYA_OK on a hit; TUYA_ERR_ABSENT on a miss,
 * with the defaults in *out; TUYA_ERR_INVAL for a malformed row.
 */
int tuya_overlay_lookup(const char *device_id, const char *product_id,
    const char *config_stem, tuya_overlay_t *out);
/* "1,2,101" into ids: the count, TUYA_ERR_INVAL or TUYA_ERR_NOSPACE */
int tuya_overlay_parse_dps(const char *list, uint16_t *out, int cap);
int tuya_overlay_count(void);

#endif /* OVERLAY_H */
