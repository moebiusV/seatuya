/*
 * seatuya bitfield helpers.
 *
 * Fault codes and flag registers.  tuya-local names each bit in the
 * mapping table -- dps_val is the bit's mask (1,2,4,8,...), value is
 * its meaning ("low_water_fault") -- so decoding needs no new data,
 * just the dp's existing mappings.
 *
 * Everything is addressed by ROLE NAME (which bitfield) and, for a
 * single bit, by BIT NAME or BIT POSITION.  Addressing by role name
 * also disambiguates the common case where several entities share one
 * wire dp (a "fault_code" and a "description" both on dp 28): the name
 * picks the entry whose mappings you want.  No DFA, no dispatch.
 */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_class.h"
#include <string.h>
#include <stdlib.h>

/* data point IDX's text, or NULL when the call has none (tuya_dp_str_at gives a status) */
static const char *
dp_text(const tuya_device_t *dev, int idx)
{
	const char *s = "";
	return tuya_dp_str_at(dev, idx, &s) == TUYA_OK ? s : NULL;
}

/* the catalogue dp ENTRY for a role name (not just its id), so we get
 * the right mapping set when several entities share a wire dp */
static const tuya_cat_dp_t *bf_entry(const tuya_cat_device_t *d, const char *role)
{
	int i;
	if (!d || !role) return NULL;
	for (i = 0; i < (int)d->n_dps; i++) {
		const char *n = tuya_cat_str(d, d->dps[i].name);
		if (n && strcmp(n, role) == 0) return &d->dps[i];
	}
	return NULL;
}

/* ---- position-level: pure bit arithmetic (no catalogue) --------- */

int tuya_bit_get(uint32_t value, int pos)
{ return pos >= 0 && pos < 32 ? (int)((value >> pos) & 1u) : 0; }

uint32_t tuya_bit_set(uint32_t value, int pos, int on)
{
	if (pos < 0 || pos >= 32) return value;
	return on ? (value | (1u << pos)) : (value & ~(1u << pos));
}

/* a named bit is active when its mask bits are all set; the mask-0
 * entry ("ok"/"none") is active only when value is zero */
static int bit_active(uint32_t value, uint32_t mask)
{ return mask == 0 ? (value == 0) : ((value & mask) == mask); }

/* ---- name-level: read the dp's bit->meaning mappings ------------ */

/* mask for a named bit within a role's bitfield, 0 if not found */
uint32_t tuya_bitfield_mask(const tuya_cat_device_t *d, const char *role,
                            const char *name)
{
	const tuya_cat_dp_t *p = bf_entry(d, role);
	int i;
	if (!p || !name) return 0;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		const char *v = tuya_cat_str(d, m->value);
		if (v && strcmp(v, name) == 0 && (m->flags & TUYA_MAPF_DPSVAL_INT))
			return (uint32_t)m->dps_val_i;
	}
	return 0;
}

/* meaning of the bit at position `pos`, or NULL if unnamed */
const char *tuya_bitfield_name_at(const tuya_cat_device_t *d, const char *role,
                                  int pos)
{
	const tuya_cat_dp_t *p = bf_entry(d, role);
	uint32_t want = (pos >= 0 && pos < 32) ? (1u << pos) : 0;
	int i;
	if (!p) return NULL;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if ((m->flags & TUYA_MAPF_DPSVAL_INT) &&
		    (uint32_t)m->dps_val_i == want)
			return tuya_cat_str(d, m->value);
	}
	return NULL;
}

/* is the named bit set in `value`?  1 / 0, or -1 if the name is unknown */
int tuya_bitfield_test(const tuya_cat_device_t *d, const char *role,
                       uint32_t value, const char *name)
{
	const tuya_cat_dp_t *p = bf_entry(d, role);
	int i;
	if (!p || !name) return -1;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		const char *v = tuya_cat_str(d, m->value);
		if (v && strcmp(v, name) == 0 && (m->flags & TUYA_MAPF_DPSVAL_INT))
			return bit_active(value, (uint32_t)m->dps_val_i);
	}
	return -1;
}

/* set/clear the named bit in `value`, returning the new value */
uint32_t tuya_bitfield_set(const tuya_cat_device_t *d, const char *role,
                           uint32_t value, const char *name, int on)
{
	uint32_t mask = tuya_bitfield_mask(d, role, name);
	if (mask == 0) return value;
	return on ? (value | mask) : (value & ~mask);
}

/* decode `value` into active bit meanings; returns the count, writing
 * up to `max` name pointers (into .rodata) into names[] */
int tuya_bitfield_decode(const tuya_cat_device_t *d, const char *role,
                         uint32_t value, const char **names, int max)
{
	const tuya_cat_dp_t *p = bf_entry(d, role);
	int i, n = 0;
	if (!p) return 0;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if (!(m->flags & TUYA_MAPF_DPSVAL_INT)) continue;
		if ((uint32_t)m->dps_val_i == 0) continue;      /* skip "none" */
		if (bit_active(value, (uint32_t)m->dps_val_i)) {
			const char *v = tuya_cat_str(d, m->value);
			if (v && n < max) names[n] = v;
			n++;
		}
	}
	return n;
}

/* ---- live: read/modify/write a bitfield role on a device -------- */

static int role_value(tuya_obj_t *o, const char *role, uint32_t *value)
{
	const tuya_cat_device_t *cat = tuya_obj_cat(o);
	tuya_device_t *dev = tuya_obj_device(o);
	const tuya_cat_dp_t *p = bf_entry(cat, role);
	int idx; const char *s;
	if (!p || !dev) return -1;
	idx = tuya_dp_index(dev, p->id);
	if (idx < 0) return -1;
	s = dp_text(dev, idx);
	if (value) *value = s ? (uint32_t)strtoul(s, NULL, 10) : 0;
	return p->id;
}

int tuya_obj_flags(tuya_obj_t *o, const char *role, const char **names, int max)
{
	uint32_t v;
	if (role_value(o, role, &v) < 0) return 0;
	return tuya_bitfield_decode(tuya_obj_cat(o), role, v, names, max);
}
int tuya_obj_flag(tuya_obj_t *o, const char *role, const char *name)
{
	uint32_t v;
	if (role_value(o, role, &v) < 0) return -1;
	return tuya_bitfield_test(tuya_obj_cat(o), role, v, name);
}
int tuya_obj_set_flag(tuya_obj_t *o, const char *role, const char *name, int on)
{
	uint32_t v, nv; int dp = role_value(o, role, &v);
	if (dp < 0) return TUYA_ERR_INVAL;
	nv = tuya_bitfield_set(tuya_obj_cat(o), role, v, name, on);
	return tuya_set_int(tuya_obj_device(o), (uint16_t)dp, (int32_t)nv);
}
