/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * overlay.c -- what is known of a device that tuya-local's files do not
 * say: the protocol it speaks, whether it needs device22, the data points
 * a device22 status query names.  See overlay.h.
 *
 * Ported from seatuya2's overlay.c on 2026-12-06 with its x-macro table
 * turned into a plain table (POLICIES 2.3).  Details tbd: these facts
 * belong in db/ as attributes of a model (POLICIES 4.6, 4.8), which needs
 * a keyword in seatuya-device(5) first.
 *
 * Add a row only when a device has actually been observed.  A guess is
 * worse than a blank: a blank fails visibly, a wrong row misconfigures
 * silently.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_core.h"
#include "overlay.h"
#include "sa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	int kind;
	const char *key;
	const char *version;
	int device22;
	const char *poll;
} row_t;

/*
 * ljrmmds82n6kln4u / inkbird_sousvide_cooker: Inkbird ISV-300W.  Protocol
 * 3.5 (0x00006699 framing with AES-GCM), not the more common 3.3.  Source:
 * the sousctl defaults, and the unboxing notes that every other Tuya tool
 * defaults to 3.3 and gets complete silence from this device.  No device22.
 *
 * tuya-local's "3.22" does not appear: it is 3.3 plus device22.
 */
static const row_t table[] = {
	{ TUYA_OVERLAY_PRODUCT, "ljrmmds82n6kln4u", "3.5", 0, NULL },
	{ TUYA_OVERLAY_CONFIG, "inkbird_sousvide_cooker", "3.5", 0, NULL },
};

enum { NROWS = (int)(sizeof table / sizeof table[0]) };

const char tuya_overlay_default_version[] = "3.3";
const char tuya_overlay_default_poll[] = "1,2,9,20,60,101,148,201";

int
tuya_overlay_count(void)
{
	return NROWS;
}

static const row_t *
find(int kind, const char *key)
{
	if (!key || !*key)
		return NULL;
	for (int i = 0; i < NROWS; i++)
		if (table[i].kind == kind && strcmp(table[i].key, key) == 0)
			return &table[i];
	return NULL;
}

int
tuya_overlay_lookup(const char *device_id, const char *product_id,
    const char *config_stem, tuya_overlay_t *out)
{
	const row_t *r;

	if (!out)
		return TUYA_ERR_INVAL;
	out->version = tuya_overlay_default_version;
	out->device22 = 0;
	out->poll = NULL;
	out->matched = NULL;
	out->kind = -1;
	/* most specific first: a note on one unit beats one on its product,
	   which beats one on the whole family */
	r = find(TUYA_OVERLAY_DEVICE, device_id);
	if (!r)
		r = find(TUYA_OVERLAY_PRODUCT, product_id);
	if (!r)
		r = find(TUYA_OVERLAY_CONFIG, config_stem);
	if (!r)
		return TUYA_ERR_ABSENT;   /* the defaults stand */
	enum tuya_protocol p;
	if (tuya_protocol_parse(r->version, &p) != TUYA_OK)
		return TUYA_ERR_INVAL;   /* a malformed row */
	out->version = r->version;
	out->device22 = r->device22;
	out->poll = r->poll;
	out->matched = r->key;
	out->kind = r->kind;
	return TUYA_OK;
}

int
tuya_overlay_parse_dps(const char *list, uint16_t *out, int cap)
{
	int n = 0;
	const char *p = list;

	if (!out || cap <= 0)
		return TUYA_ERR_INVAL;
	if (!list)
		return 0;
	while (*p) {
		char *end;
		long v;

		while (*p == ' ' || *p == ',')
			p++;
		if (!*p)
			break;
		v = strtol(p, &end, 10);
		if (end == p || v < 0 || v > 0xffff)
			return TUYA_ERR_INVAL;
		if (n >= cap)
			return TUYA_ERR_NOSPACE;
		out[n++] = (uint16_t)v;
		p = end;
	}
	return n;
}

int
tuya_overlay_apply(tuya_device_t *dev, const char *product_id, const char *config_stem)
{
	tuya_overlay_t ov;
	const char *id = NULL;
	uint16_t dps[64];

	if (!dev)
		return TUYA_ERR_STATE;
	tuya_device_id(dev, &id);   /* "" when not set */
	int rc = tuya_overlay_lookup(id, product_id, config_stem, &ov);
	if (rc == TUYA_ERR_INVAL)
		return rc;
	/* a miss is not an error: the defaults are a valid configuration */
	int st = tuya_set_protocol(dev, ov.version);
	if (st != TUYA_OK)
		return st;
	if (ov.device22) {
		const char *list = ov.poll ? ov.poll : tuya_overlay_default_poll;
		int n = tuya_overlay_parse_dps(list, dps, (int)(sizeof dps / sizeof *dps));
		if (n < 0)
			return n;
		st = tuya_set_poll_dps(dev, dps, n);
		if (st != TUYA_OK)
			return st;
		/* the all-null map device22 sends, from the same list */
		tuya_sa_t json = { 0 };
		tuya_sa_catc(&json, '{');
		for (int i = 0; i < n; i++) {
			if (i)
				tuya_sa_catc(&json, ',');
			tuya_sa_catc(&json, '"');
			tuya_sa_catu(&json, dps[i]);
			tuya_sa_cats(&json, "\":null");
		}
		tuya_sa_catc(&json, '}');
		tuya_set_device22(dev, json.s);
		tuya_sa_free(&json);
	}
	return rc;
}
