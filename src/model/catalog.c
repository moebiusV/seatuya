/*
 * seatuya catalogue accessors.  Generic: one implementation walks
 * any generated device, so adding a device adds no code.
 *
 * No allocation, no recursion.  Mapping trees were flattened at
 * generation time, so lookups are array scans over records that are
 * small enough to stay in cache -- the corpus median is 13 data
 * points per device.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_catalog.h"
#include <string.h>

const char *tuya_cat_str(const tuya_cat_device_t *d, tuya_off_t off)
{
	if (!d || !d->strings) return NULL;
	return off ? d->strings + off : NULL;
}

int tuya_cat_dp_index(const tuya_cat_device_t *d, uint16_t dp_id)
{
	int i;
	if (!d) return -1;
	for (i = 0; i < (int)d->n_dps; i++)
		if (d->dps[i].id == dp_id) return i;
	return -1;
}

uint16_t tuya_cat_dp_by_name(const tuya_cat_device_t *d, const char *name)
{
	int i;
	if (!d || !name) return 0;
	for (i = 0; i < (int)d->n_dps; i++) {
		const char *n = tuya_cat_str(d, d->dps[i].name);
		if (n && strcmp(n, name) == 0) return d->dps[i].id;
	}
	return 0;                    /* 0 is never a valid dp id */
}

static const tuya_cat_dp_t *dp_of(const tuya_cat_device_t *d, uint16_t id)
{
	int i = tuya_cat_dp_index(d, id);
	return (i < 0) ? NULL : &d->dps[i];
}

const char *tuya_cat_dp_unit(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	return p ? tuya_cat_str(d, p->unit) : NULL;
}

int tuya_cat_dp_type(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	return p ? (int)p->type : -1;
}

int tuya_cat_dp_flags(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	return p ? (int)p->flags : 0;
}

int tuya_cat_dp_range(const tuya_cat_device_t *d, uint16_t dp_id,
                      int32_t *min, int32_t *max)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);

	if (!p || !(p->flags & TUYA_DPF_HAS_RANGE)) return -1;
	if (min) *min = p->min;
	if (max) *max = p->max;
	return 0;
}

/*
 * Scale lives in the mapping, not on the dp, and is the difference
 * between reading 550 and reading 55.0 C.  Returns 1 rather than 0
 * when absent, so a caller can divide unconditionally.
 */
int tuya_cat_dp_scale(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	int i;

	if (!p || !d->maps) return 1;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if ((m->flags & TUYA_MAPF_HAS_SCALE) && m->scale > 0)
			return m->scale;
	}
	return 1;
}

const char *tuya_cat_map_to_value(const tuya_cat_device_t *d, uint16_t dp_id,
                                  int32_t raw)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	int i;

	if (!p || !d->maps) return NULL;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if (!(m->flags & TUYA_MAPF_DPSVAL_INT)) continue;
		if (m->dps_val_i != raw) continue;
		if (m->value) return tuya_cat_str(d, m->value);
		return NULL;
	}
	return NULL;
}

int tuya_cat_map_from_value(const tuya_cat_device_t *d, uint16_t dp_id,
                            const char *value, int32_t *raw)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	int i;

	if (!p || !d->maps || !value) return -1;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		const char *v = tuya_cat_str(d, m->value);
		if (!v || strcmp(v, value) != 0) continue;
		if (!(m->flags & TUYA_MAPF_DPSVAL_INT)) continue;
		if (raw) *raw = m->dps_val_i;
		return 0;
	}
	return -1;
}

/*
 * DP-level packed-payload decode parameters.  These describe how to
 * interpret a base64/bitfield dp's raw payload: mask selects the
 * relevant bytes, nbytes is the field width, endianness the byte
 * order.  A generic decoder reads these rather than hard-coding a
 * layout per device.
 */
const char *tuya_cat_dp_mask(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	if (!p || !(p->flags & TUYA_DPF_HAS_MASK)) return NULL;
	return tuya_cat_str(d, p->mask);
}

int tuya_cat_dp_bytes(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	return p ? (int)p->nbytes : 0;
}

int tuya_cat_dp_little_endian(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	return (p && (p->flags & TUYA_DPF_LITTLE_END)) ? 1 : 0;
}

/*
 * value_redirect target for a dp's mappings, or NULL.  When set, a
 * write to this role is redirected to the named role instead -- the
 * helper resolves the target and writes there.
 */
const char *tuya_cat_dp_redirect(const tuya_cat_device_t *d, uint16_t dp_id)
{
	const tuya_cat_dp_t *p = dp_of(d, dp_id);
	int i;
	if (!p || !d->maps) return NULL;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if (m->flags & TUYA_MAPF_HAS_REDIRECT)
			return tuya_cat_str(d, m->redirect);
	}
	return NULL;
}

static int val_matches(const tuya_cat_device_t *d, uint16_t flags, int32_t i,
                       tuya_off_t s, int have_i, int32_t raw_i, const char *raw_s)
{
	const char *v;
	if (flags & TUYA_MAPF_DPSVAL_INT)
		return have_i && i == raw_i;
	if (flags & TUYA_MAPF_DPSVAL_NULL)
		return !have_i && !raw_s;
	v = tuya_cat_str(d, s);
	return v && raw_s && strcmp(v, raw_s) == 0;
}

int tuya_cat_map_matches(const tuya_cat_device_t *d, const tuya_cat_map_t *m,
                         int have_i, int32_t raw_i, const char *raw_s)
{
	int k;
	if (!d || !m) return 0;
	if (m->flags & TUYA_MAPF_DPSVAL_LIST) {
		for (k = 0; k < (int)m->list_count; k++) {
			const tuya_cat_val_t *v = &d->vals[m->list_first + k];
			if (val_matches(d, v->flags, v->i, v->s, have_i, raw_i, raw_s))
				return 1;
		}
		return 0;
	}
	if (!(m->flags & (TUYA_MAPF_DPSVAL_INT | TUYA_MAPF_DPSVAL_NULL)) && !m->dps_val)
		return 0;   /* no dps_val: a mapping that matches no raw value */
	return val_matches(d, m->flags, m->dps_val_i, m->dps_val, have_i, raw_i, raw_s);
}
