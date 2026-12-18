/*
 * seatuya codec -- implementation.  See seatuya_codec.h.
 *
 * Encode and decode run the same dp program in opposite directions.
 * The mapping table is the transition table; scale/clamp/invert are
 * datapath ops; constraint/conditions are guards evaluated against the
 * current device state.  The map array is walked directly here (its
 * layout is public in seatuya_catalog.h) so the codec can see the
 * dps_val string form, which the scalar accessors don't expose.
 */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_codec.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* value constructors (real functions -> visible to dlsym) */
tuya_value_t tuya_v_bool(int b)       { tuya_value_t v; v.t=TUYA_V_BOOL;  v.u.b=!!b; return v; }
tuya_value_t tuya_v_int(int32_t i)    { tuya_value_t v; v.t=TUYA_V_INT;   v.u.i=i;   return v; }
tuya_value_t tuya_v_float(double f)   { tuya_value_t v; v.t=TUYA_V_FLOAT; v.u.f=f;   return v; }
tuya_value_t tuya_v_str(const char*s) { tuya_value_t v; v.t=TUYA_V_STR;   v.u.s=s;   return v; }
tuya_value_t tuya_v_none(void)        { tuya_value_t v; v.t=TUYA_V_NONE;  v.u.i=0;   return v; }

static const tuya_cat_dp_t *dp_of(const tuya_cat_device_t *d, uint16_t id)
{
	int i;
	if (!d) return NULL;
	for (i = 0; i < (int)d->n_dps; i++)
		if (d->dps[i].id == id) return &d->dps[i];
	return NULL;
}

/* parse a raw wire token: bool literals ("true"/"false") or base-10 integers */
static void parse_raw_token(const char *raw, int *is_int, int32_t *raw_i)
{
	*is_int = 0;
	*raw_i = 0;
	if (!raw) return;
	if (strcmp(raw, "true") == 0) { *raw_i = 1; *is_int = 1; }
	else if (strcmp(raw, "false") == 0) { *raw_i = 0; *is_int = 1; }
	else {
		char *end;
		long l = strtol(raw, &end, 10);
		if (end != raw && *end == '\0') { *raw_i = (int32_t)l; *is_int = 1; }
	}
}

/* ---- guard evaluation (the finite-state control layer) ----------
 * A mapping may carry a constraint: its applicability depends on
 * another dp's current value, expressed as flattened child mappings
 * linked by `parent` (a global index into d->maps).  With no guard
 * state, or a mapping with no matching child, mi stands.  With state,
 * a child whose dps_val matches the constrained dp's current value
 * (or a default child when none matches) overrides the parent. */
static int resolve_guard(const tuya_cat_device_t *d, const tuya_cat_dp_t *p,
                         int mi, const tuya_guard_state_t *st)
{
	uint16_t parent_idx;
	const tuya_cat_map_t *pm;
	const char *cname, *craw;
	uint16_t cdp;
	int c_is_int = 0, def_i = -1, i;
	int32_t c_raw_i = 0;

	if (!st || !st->get) return mi;
	parent_idx = (uint16_t)(p->map_first + mi);
	pm = &d->maps[parent_idx];
	cname = pm->constraint ? tuya_cat_str(d, pm->constraint) : tuya_cat_str(d, p->name);
	cdp = (cname && *cname) ? tuya_cat_dp_by_name(d, cname) : 0;
	if (!cdp) return mi;
	craw = st->get(st->ctx, cdp);
	if (!craw) return mi;
	parse_raw_token(craw, &c_is_int, &c_raw_i);

	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *c = &d->maps[p->map_first + i];
		if (c->parent != parent_idx) continue;
		if (c->flags & TUYA_MAPF_DEFAULT) {
			if (def_i < 0) def_i = i;
			continue;
		}
		if (!(c->flags & TUYA_MAPF_DPSVAL_NULL)
		    && tuya_cat_map_matches(d, c, c_is_int, c_raw_i, craw))
			return i;
	}
	return def_i >= 0 ? def_i : mi;
}

/* find the mapping index whose raw (dps_val) matches `raw_i`/`raw_s` */
static int map_by_raw(const tuya_cat_device_t *d, const tuya_cat_dp_t *p,
                      int have_i, int32_t raw_i, const char *raw_s)
{
	int i;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		if (m->parent != 0xffff) continue;          /* skip child rows */
		if (!(m->flags & TUYA_MAPF_DPSVAL_NULL)
		    && tuya_cat_map_matches(d, m, have_i, raw_i, raw_s)) return i;
	}
	return -1;
}

/* find the mapping whose human value (label) matches */
static int map_by_value(const tuya_cat_device_t *d, const tuya_cat_dp_t *p,
                        const char *label)
{
	int i;
	for (i = 0; i < (int)p->map_count; i++) {
		const tuya_cat_map_t *m = &d->maps[p->map_first + i];
		const char *v;
		if (m->parent != 0xffff) continue;
		v = tuya_cat_str(d, m->value);
		if (v && label && strcmp(v, label) == 0) return i;
	}
	return -1;
}

int tuya_codec_encode(const tuya_cat_device_t *cat, uint16_t dp_id,
                      tuya_value_t in, tuya_wire_t *out)
{
	const tuya_cat_dp_t *p = dp_of(cat, dp_id);
	int dptype;
	if (!p || !out) return -1;
	dptype = p->type;

	/* enum path: a string label that matches a mapping's value */
	if (in.t == TUYA_V_STR) {
		int mi = map_by_value(cat, p, in.u.s);
		if (mi >= 0) {
			const tuya_cat_map_t *m = &cat->maps[p->map_first + mi];
			if (m->flags & TUYA_MAPF_DPSVAL_INT) {
				if (dptype == TUYA_DPT_BOOLEAN) { out->k=TUYA_W_BOOL; out->b = m->dps_val_i != 0; }
				else { out->k=TUYA_W_INT; out->i = m->dps_val_i; }
			} else {
				/* string dps_val: write the raw token, not the label */
				out->k = TUYA_W_STR;
				out->s = m->dps_val ? tuya_cat_str(cat, m->dps_val) : in.u.s;
			}
			return 0;
		}
		/* no mapping: pass the string through (or a bool literal) */
		if (dptype == TUYA_DPT_BOOLEAN) {
			out->k = TUYA_W_BOOL;
			out->b = (strcmp(in.u.s,"true")==0 || strcmp(in.u.s,"on")==0 ||
			          strcmp(in.u.s,"1")==0);
			return 0;
		}
		out->k = TUYA_W_STR; out->s = in.u.s; return 0;
	}

	if (in.t == TUYA_V_BOOL) {
		if (dptype == TUYA_DPT_INTEGER) { out->k=TUYA_W_INT; out->i = in.u.b?1:0; }
		else { out->k=TUYA_W_BOOL; out->b = in.u.b; }
		return 0;
	}

	if (in.t == TUYA_V_INT || in.t == TUYA_V_FLOAT) {
		double v = (in.t==TUYA_V_INT) ? (double)in.u.i : in.u.f;
		int scale = tuya_cat_dp_scale(cat, dp_id);   /* >= 1 */
		int lo, hi;
		long raw;
		if (scale < 1) scale = 1;
		raw = lround(v * (double)scale);
		if (tuya_cat_dp_range(cat, dp_id, &lo, &hi) == 0) {
			if (raw < lo) raw = lo;
			if (raw > hi) raw = hi;
		}
		if (dptype == TUYA_DPT_BOOLEAN) { out->k=TUYA_W_BOOL; out->b = raw!=0; }
		else { out->k=TUYA_W_INT; out->i = (int32_t)raw; }
		return 0;
	}
	return -1;
}

int tuya_codec_decode(const tuya_cat_device_t *cat, uint16_t dp_id,
                      const char *raw, const tuya_guard_state_t *st,
                      tuya_value_t *out)
{
	const tuya_cat_dp_t *p = dp_of(cat, dp_id);
	int dptype, mi, is_int = 0;
	int32_t raw_i = 0;
	if (!p || !raw || !out) return -1;
	dptype = p->type;

	/* parse the raw wire value: bool tokens, then integers */
	parse_raw_token(raw, &is_int, &raw_i);

	/* enum path: raw -> label via the mapping (guard-selected) */
	mi = map_by_raw(cat, p, is_int, raw_i, raw);
	if (mi >= 0) {
		int gi = resolve_guard(cat, p, mi, st);
		const tuya_cat_map_t *m = &cat->maps[p->map_first + gi];
		const char *label = tuya_cat_str(cat, m->value);
		if (!label && gi != mi)
			label = tuya_cat_str(cat, cat->maps[p->map_first + mi].value);
		if (label) { out->t = TUYA_V_STR; out->u.s = label; return 0; }
	}

	/* numeric path: unscale to float */
	if (is_int && dptype == TUYA_DPT_INTEGER) {
		int scale = tuya_cat_dp_scale(cat, dp_id);
		if (scale < 1) scale = 1;
		out->t = TUYA_V_FLOAT;
		out->u.f = (double)raw_i / (double)scale;
		return 0;
	}
	if (dptype == TUYA_DPT_BOOLEAN) {
		out->t = TUYA_V_BOOL; out->u.b = raw_i != 0; return 0;
	}
	/* fall back to the raw string */
	out->t = TUYA_V_STR; out->u.s = raw;
	return 0;
}
