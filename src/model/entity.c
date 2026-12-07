/*
 * entity.c -- models, entities and their properties: the values of a
 * device read and written by the rules of tuya-local.  See seatuya.h,
 * "Entities and their values".
 *
 * The rules are a port of tuya-local's helpers/device_config.py (class
 * TuyaDpsConfig), function for function; each C function names the one
 * it follows.  Python's values are modelled (pv_t: None, bool, int,
 * float, str, bytes) because the rules turn on them: str(True) is
 * "True", 1 == True, 55 / 10 is the float 5.5, round() rounds half to
 * even, bool is a Number.  Where a rule raises in Python, the call here
 * fails with TUYA_ERR_INVAL and a message.
 *
 * Kept on purpose where tuya-local differs:
 * - a unixtime value is its integer, not a datetime;
 * - "stringify" (an integer that a device sends as a string is written
 *   back as a string) is not kept between calls: tuya-local keeps it in
 *   an object Home Assistant holds, so it depends on what was read last.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 * The rules follow tuya-local (MIT), by Jason Rumney and contributors.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "seatuya_catalog.h"
#include "device_link.h"
#include "devmodel.h"
#include "entity_internal.h"

#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- */
/* Python's values                                                   */
/* ---------------------------------------------------------------- */

enum { PV_NONE, PV_BOOL, PV_INT, PV_FLOAT, PV_STR, PV_BYTES, PV_LIST };

typedef struct {
	int k;
	long long i;          /* PV_BOOL (0, 1), PV_INT */
	double f;             /* PV_FLOAT */
	const char *s;        /* PV_STR, PV_BYTES: not NUL-ended for bytes */
	size_t n;             /* PV_STR, PV_BYTES: length; PV_LIST: members */
	const tuya_cat_device_t *ld;   /* PV_LIST: the model ... */
	const tuya_cat_val_t *lv;      /* ... and its members */
} pv_t;

static const pv_t NONE = { PV_NONE, 0, 0, NULL, 0, NULL, NULL };

static pv_t
pv_bool(int b)
{
	pv_t v = NONE;
	v.k = PV_BOOL;
	v.i = b != 0;
	return v;
}

static pv_t
pv_int(long long i)
{
	pv_t v = NONE;
	v.k = PV_INT;
	v.i = i;
	return v;
}

static pv_t
pv_float(double f)
{
	pv_t v = NONE;
	v.k = PV_FLOAT;
	v.f = f;
	return v;
}

static pv_t
pv_str(const char *s, size_t n)
{
	pv_t v = NONE;
	v.k = PV_STR;
	v.s = s;
	v.n = n;
	return v;
}

static int
is_number(pv_t v)   /* isinstance(v, Number): bool is one */
{
	return v.k == PV_BOOL || v.k == PV_INT || v.k == PV_FLOAT;
}

static int
is_int(pv_t v)      /* isinstance(v, int): bool is one */
{
	return v.k == PV_BOOL || v.k == PV_INT;
}

static double
as_double(pv_t v)
{
	return v.k == PV_FLOAT ? v.f : (double)v.i;
}

static int
truthy(pv_t v)
{
	switch (v.k) {
	case PV_BOOL: case PV_INT: return v.i != 0;
	case PV_FLOAT: return v.f != 0;
	case PV_STR: case PV_BYTES: case PV_LIST: return v.n != 0;
	}
	return 0;
}

/* repr(float): the shortest text that reads back as the same double, in
   Python's form (fixed from 1e-4 to below 1e16, else d.ddde+XX) */
static void
float_repr(double x, tuya_sa_t *o)
{
	if (isnan(x)) {
		tuya_sa_cats(o, "nan");
		return;
	}
	if (isinf(x)) {
		tuya_sa_cats(o, x < 0 ? "-inf" : "inf");
		return;
	}
	char buf[40];
	int p;
	for (p = 1; p <= 17; p++) {
		tuya_snprintf_e(buf, sizeof buf, p - 1, x);
		if (tuya_strtod(buf, NULL) == x)
			break;
	}
	/* buf: [-]d[.ddd]e[+-]XX */
	char digits[24];
	size_t nd = 0;
	const char *q = buf;
	int neg = 0;
	if (*q == '-') {
		neg = 1;
		q++;
	}
	for (; *q && *q != 'e'; q++)
		if (*q != '.')
			digits[nd++] = *q;
	int exp = atoi(q + 1);
	while (nd > 1 && digits[nd - 1] == '0')
		nd--;
	if (neg)
		tuya_sa_catc(o, '-');
	if (exp >= -5 + 1 && exp < 16) {   /* -4 <= exp < 16 */
		if (exp < 0) {
			tuya_sa_cats(o, "0.");
			for (int z = 0; z < -exp - 1; z++)
				tuya_sa_catc(o, '0');
			tuya_sa_catb(o, digits, nd);
		} else {
			for (int k = 0; k <= exp; k++)
				tuya_sa_catc(o, (size_t)k < nd ? digits[k] : '0');
			tuya_sa_catc(o, '.');
			if ((size_t)exp + 1 < nd)
				tuya_sa_catb(o, digits + exp + 1, nd - (size_t)exp - 1);
			else
				tuya_sa_catc(o, '0');
		}
	} else {
		tuya_sa_catc(o, digits[0]);
		if (nd > 1) {
			tuya_sa_catc(o, '.');
			tuya_sa_catb(o, digits + 1, nd - 1);
		}
		tuya_sa_printf(o, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
	}
}

/* a double as the text tuya_set reads back exactly */
void
tuya_ei_float_text(double x, tuya_sa_t *o)
{
	float_repr(x, o);
}

static void pv_append_str(pv_t v, tuya_sa_t *o);

/* str(v), as Python has it */
static void
pv_append_str(pv_t v, tuya_sa_t *o)
{
	switch (v.k) {
	case PV_NONE: tuya_sa_cats(o, "None"); break;
	case PV_BOOL: tuya_sa_cats(o, v.i ? "True" : "False"); break;
	case PV_INT: tuya_sa_printf(o, "%lld", v.i); break;
	case PV_FLOAT: float_repr(v.f, o); break;
	case PV_STR: tuya_sa_catb(o, v.s, v.n); break;
	case PV_BYTES:
		tuya_sa_cats(o, "b'");
		for (size_t j = 0; j < v.n; j++) {
			unsigned char c = (unsigned char)v.s[j];
			if (c == '\\' || c == '\'')
				tuya_sa_printf(o, "\\%c", c);
			else if (c >= 32 && c < 127)
				tuya_sa_catc(o, (char)c);
			else
				tuya_sa_printf(o, "\\x%02x", c);
		}
		tuya_sa_catc(o, '\'');
		break;
	case PV_LIST:
		tuya_sa_catc(o, '[');
		for (size_t j = 0; j < v.n; j++) {
			/* repr of the members: strings quoted */
			const tuya_cat_val_t *m = &v.lv[j];
			if (j)
				tuya_sa_cats(o, ", ");
			const char *t = m->t ? tuya_cat_str(v.ld, m->t) : "";
			switch (m->k) {
			case TUYA_K_NULL: tuya_sa_cats(o, "None"); break;
			case TUYA_K_FALSE: tuya_sa_cats(o, "False"); break;
			case TUYA_K_TRUE: tuya_sa_cats(o, "True"); break;
			case TUYA_K_STR: tuya_sa_printf(o, "'%s'", t); break;
			default: tuya_sa_cats(o, t); break;
			}
		}
		tuya_sa_catc(o, ']');
		break;
	}
}

/* str(a) == str(b) */
static int
str_eq(pv_t a, pv_t b)
{
	if (a.k == PV_STR && b.k == PV_STR)
		return a.n == b.n && memcmp(a.s, b.s, a.n) == 0;
	tuya_sa_t x = { 0 }, y = { 0 };
	pv_append_str(a, &x);
	pv_append_str(b, &y);
	int r = x.len == y.len && (x.len == 0 || memcmp(x.s, y.s, x.len) == 0);
	free(x.s);
	free(y.s);
	return r;
}

static pv_t list_at(pv_t l, size_t j);

/* a == b */
static int
py_eq(pv_t a, pv_t b)
{
	if (a.k == PV_NONE || b.k == PV_NONE)
		return a.k == b.k;
	if (is_number(a) && is_number(b)) {
		if (is_int(a) && is_int(b))
			return a.i == b.i;
		return as_double(a) == as_double(b);
	}
	if ((a.k == PV_STR && b.k == PV_STR) || (a.k == PV_BYTES && b.k == PV_BYTES))
		return a.n == b.n && memcmp(a.s, b.s, a.n) == 0;
	if (a.k == PV_LIST && b.k == PV_LIST) {
		if (a.n != b.n)
			return 0;
		for (size_t j = 0; j < a.n; j++)
			if (!py_eq(list_at(a, j), list_at(b, j)))
				return 0;
		return 1;
	}
	return 0;
}

/* _equal_or_in: value1 == values2, or value1 in values2 (a list) */
static int
equal_or_in(pv_t v, pv_t vals)
{
	if (vals.k == PV_LIST) {
		for (size_t j = 0; j < vals.n; j++)
			if (py_eq(v, list_at(vals, j)))
				return 1;
		return 0;
	}
	return py_eq(v, vals);
}

/* int(text) for a str: blanks around, a sign, digits with single _ between */
static int
parse_pyint(const char *s, size_t n, long long *out)
{
	size_t a = 0, b = n;
	while (a < b && (s[a] == ' ' || (s[a] >= '\t' && s[a] <= '\r')))
		a++;
	while (b > a && (s[b - 1] == ' ' || (s[b - 1] >= '\t' && s[b - 1] <= '\r')))
		b--;
	int neg = 0;
	if (a < b && (s[a] == '+' || s[a] == '-'))
		neg = s[a++] == '-';
	if (a == b)
		return -1;
	unsigned long long v = 0;
	int prev_digit = 0;
	for (size_t k = a; k < b; k++) {
		char c = s[k];
		if (c == '_' && prev_digit && k + 1 < b && s[k + 1] >= '0' && s[k + 1] <= '9') {
			prev_digit = 0;
			continue;
		}
		if (c < '0' || c > '9')
			return -1;
		if (v > (ULLONG_MAX - 9) / 10)
			return -1;   /* beyond what is modelled */
		v = v * 10 + (unsigned)(c - '0');
		prev_digit = 1;
	}
	if (v > (unsigned long long)LLONG_MAX)
		return -1;
	*out = neg ? -(long long)v : (long long)v;
	return 0;
}

/* int(v): 0, or -1 when Python raises */
static int
py_toint(pv_t v, long long *out)
{
	switch (v.k) {
	case PV_BOOL: case PV_INT: *out = v.i; return 0;
	case PV_FLOAT:
		if (!isfinite(v.f) || fabs(v.f) >= 9.2e18)
			return -1;
		*out = (long long)v.f;   /* toward zero, as int() */
		return 0;
	case PV_STR: return parse_pyint(v.s, v.n, out);
	}
	return -1;
}

/* round(x) to an integer, half to even, as Python 3 */
static int
py_round(pv_t v, long long *out)
{
	if (is_int(v)) {
		*out = v.i;
		return 0;
	}
	if (v.k != PV_FLOAT || !isfinite(v.f) || fabs(v.f) >= 9.2e18)
		return -1;
	double r = nearbyint(v.f);   /* the default rounding: to nearest, ties to even */
	*out = (long long)r;
	return 0;
}

/* a number written in a model (a scale, a step, a range): int or float */
static pv_t
num_text(const char *t)
{
	if (!t || !*t)
		return NONE;
	if (strpbrk(t, ".eEn")) {   /* 1.5, 1e3, inf, nan */
		return pv_float(tuya_strtod(t, NULL));
	}
	long long i;
	if (parse_pyint(t, strlen(t), &i) == 0)
		return pv_int(i);
	return pv_float(tuya_strtod(t, NULL));
}

/* a value of kind K and text T, as tuya-local's YAML gave it */
static pv_t
kind_value(const tuya_cat_device_t *d, int k, tuya_off_t t)
{
	const char *s = t ? tuya_cat_str(d, t) : "";
	switch (k) {
	case TUYA_K_FALSE: return pv_bool(0);
	case TUYA_K_TRUE: return pv_bool(1);
	case TUYA_K_INT: case TUYA_K_FLOAT: return num_text(s);
	case TUYA_K_STR: return pv_str(s, strlen(s));
	}
	return NONE;
}

static pv_t
list_at(pv_t l, size_t j)
{
	return kind_value(l.ld, l.lv[j].k, l.lv[j].t);
}

/* ---------------------------------------------------------------- */
/* the state: each dp's last value                                   */
/* ---------------------------------------------------------------- */

typedef struct {
	uint16_t id;
	pv_t v;
	char *buf;            /* owns v.s */
} slot_t;

struct tuya_entity_state {
	slot_t *slots;
	size_t n, cap;
	tuya_sa_t out;        /* the last string returned */
	tuya_sa_t err;        /* the last error's message */
	char **scratch;       /* strings made during one call */
	size_t nscratch, capscratch;
};

static void
scratch_free(struct tuya_entity_state *es)
{
	for (size_t i = 0; i < es->nscratch; i++)
		free(es->scratch[i]);
	es->nscratch = 0;
}

/* a copy of N bytes that lasts until the end of the call */
static const char *
keep(struct tuya_entity_state *es, const char *s, size_t n)
{
	char *c = tuya_xrealloc(NULL, n + 1);
	if (n)
		memcpy(c, s, n);
	c[n] = '\0';
	es->scratch = tuya_grow(es->scratch, &es->capscratch, es->nscratch, sizeof *es->scratch);
	es->scratch[es->nscratch++] = c;
	return c;
}

static void
state_free(struct tuya_entity_state *es)
{
	if (!es)
		return;
	for (size_t i = 0; i < es->n; i++)
		free(es->slots[i].buf);
	free(es->slots);
	free(es->out.s);
	free(es->err.s);
	scratch_free(es);
	free(es->scratch);
	free(es);
}

static slot_t *
slot(struct tuya_entity_state *es, uint16_t id, int make)
{
	for (size_t i = 0; i < es->n; i++)
		if (es->slots[i].id == id)
			return &es->slots[i];
	if (!make)
		return NULL;
	es->slots = tuya_grow(es->slots, &es->cap, es->n, sizeof *es->slots);
	slot_t *s = &es->slots[es->n++];
	memset(s, 0, sizeof *s);
	s->id = id;
	s->v = NONE;
	return s;
}

static void
put(struct tuya_entity_state *es, uint16_t id, pv_t v)
{
	slot_t *s = slot(es, id, 1);
	free(s->buf);
	s->buf = NULL;
	if (v.k == PV_STR || v.k == PV_BYTES) {
		s->buf = tuya_xrealloc(NULL, v.n + 1);
		if (v.n)
			memcpy(s->buf, v.s, v.n);
		s->buf[v.n] = '\0';
		v.s = s->buf;
	}
	s->v = v;
}

/* the result set the device just gave, over what was known */
static void
merge(tuya_device_t *dev)
{
	struct tuya_entity_state *es = tuya_device_link(dev)->es;
	if (!es)
		return;
	for (int i = 0; i < tuya_dp_count(dev); i++) {
		uint16_t id = tuya_dp_id_at(dev, i);
		const char *s;
		switch (tuya_dp_type_at(dev, i)) {
		case TUYA_VAL_BOOL: put(es, id, pv_bool(tuya_dp_int_at(dev, i))); break;
		case TUYA_VAL_INT: put(es, id, pv_int(tuya_dp_int_at(dev, i))); break;
		case TUYA_VAL_STR: case TUYA_VAL_JSON:
			s = "";
			tuya_dp_str_at(dev, i, &s);
			put(es, id, pv_str(s, strlen(s)));
			break;
		default: put(es, id, NONE); break;
		}
	}
}

/* ---------------------------------------------------------------- */
/* a call's context                                                  */
/* ---------------------------------------------------------------- */

typedef struct {
	const tuya_cat_device_t *d;
	const tuya_cat_ent_t *e;
	struct tuya_entity_state *es;
	int depth;            /* of redirects, mirrors, availability */
	int failed;           /* Python would have raised */
} cx_t;

enum { MAX_DEPTH = 32, NOMAP = -1 };

static void
py_raise(cx_t *c, const char *fmt, const char *a)
{
	if (c->failed)
		return;
	c->failed = 1;
	c->es->err.len = 0;
	tuya_sa_printf(&c->es->err, fmt, a);
}

static const tuya_cat_dp_t *
DP(cx_t *c, int row)
{
	return &c->d->dps[row];
}

static const tuya_cat_map_t *
MAP(cx_t *c, int m)
{
	return &c->d->maps[m];
}

static const char *
S(cx_t *c, tuya_off_t off)
{
	const char *s = off ? tuya_cat_str(c->d, off) : NULL;
	return s ? s : "";
}

/* device.get_property(dp id) */
static pv_t
get_property(cx_t *c, int row)
{
	const slot_t *s = slot(c->es, DP(c, row)->id, 0);
	return s ? s->v : NONE;
}

/* TuyaEntityConfig.find_dps: the first dp of the entity with this name */
static int
find_dps(cx_t *c, const char *name)
{
	for (int k = 0; k < c->e->dp_count; k++) {
		int row = c->e->dp_first + k;
		if (strcmp(S(c, DP(c, row)->name), name) == 0)
			return row;
	}
	return -1;
}

static int
rawtype(cx_t *c, int row)
{
	return DP(c, row)->type;
}

/* the Python type of a dp (TuyaDpsConfig.type) */
enum { T_BOOL, T_INT, T_STR };
static int
pytype(cx_t *c, int row)
{
	switch (rawtype(c, row)) {
	case TUYA_DPT_BOOLEAN: return T_BOOL;
	case TUYA_DPT_INTEGER: case TUYA_DPT_BITFIELD: case TUYA_DPT_UNIXTIME: return T_INT;
	}
	return T_STR;
}

/* the dp's own range (_config["range"]) */
static int
dp_range(cx_t *c, int row, pv_t *mn, pv_t *mx)
{
	const tuya_cat_dp_t *dp = DP(c, row);
	if (!(dp->flags & TUYA_DPF_HAS_RANGE))
		return 0;
	*mn = pv_int(dp->min);
	*mx = pv_int(dp->max);
	return 1;
}

/* the mappings of a dp, and the children of a mapping */
static int
first_map(cx_t *c, int row)
{
	return DP(c, row)->map_count ? DP(c, row)->map_first : NOMAP;
}

static int
end_map(cx_t *c, int row)
{
	return DP(c, row)->map_first + DP(c, row)->map_count;
}

/* the next of the dp's mappings after M with PARENT (0xffff: the top) */
static int
next_child(cx_t *c, int row, int m, int parent, int cond)
{
	for (int j = m + 1; j < end_map(c, row); j++)
		if (MAP(c, j)->parent == parent && !!(MAP(c, j)->flags & TUYA_MAPF_CONDITION) == cond)
			return j;
	return NOMAP;
}

static int
first_child(cx_t *c, int row, int parent, int cond)
{
	int f = first_map(c, row);
	if (f == NOMAP)
		return NOMAP;
	return next_child(c, row, f - 1, parent, cond);
}

static int
top_first(cx_t *c, int row)
{
	return first_child(c, row, 0xffff, 0);
}

static int
top_next(cx_t *c, int row, int m)
{
	return next_child(c, row, m, 0xffff, 0);
}

static int
has_conditions(cx_t *c, int row, int m)
{
	return first_child(c, row, m, 1) != NOMAP;
}

/* "dps_val" in m, and m["dps_val"] */
static int
has_dps_val(cx_t *c, int m)
{
	return (MAP(c, m)->flags & TUYA_MAPF_DPSVAL_LIST) || MAP(c, m)->dps_val_k != TUYA_K_NONE;
}

static pv_t
dps_val(cx_t *c, int m)
{
	const tuya_cat_map_t *p = MAP(c, m);
	if (p->flags & TUYA_MAPF_DPSVAL_LIST) {
		pv_t l = NONE;
		l.k = PV_LIST;
		l.n = p->list_count;
		l.ld = c->d;
		l.lv = c->d->vals + p->list_first;
		return l;
	}
	return kind_value(c->d, p->dps_val_k, p->dps_val_t);
}

static int
has_value(cx_t *c, int m)
{
	return MAP(c, m)->value_k != TUYA_K_NONE;
}

static pv_t
map_value(cx_t *c, int m)
{
	return kind_value(c->d, MAP(c, m)->value_k, MAP(c, m)->value_t);
}

static int
flag(cx_t *c, int m, int f)
{
	return m != NOMAP && (MAP(c, m)->flags & f) != 0;
}

/* m.get("scale"), m.get("step"): NONE when not given */
static pv_t
map_scale(cx_t *c, int m)
{
	return flag(c, m, TUYA_MAPF_HAS_SCALE) ? num_text(S(c, MAP(c, m)->scale_t)) : NONE;
}

static pv_t
map_step(cx_t *c, int m)
{
	return flag(c, m, TUYA_MAPF_HAS_STEP) ? num_text(S(c, MAP(c, m)->step_t)) : NONE;
}

static const char *
map_name(cx_t *c, tuya_off_t off)   /* a redirect, mirror, constraint... */
{
	return off ? S(c, off) : NULL;
}

/* ---------------------------------------------------------------- */
/* the rules                                                         */
/* ---------------------------------------------------------------- */

static pv_t get_value(cx_t *c, int row);
static int active_condition(cx_t *c, int row, int m, const pv_t *value);

/* mapping_available */
static int
mapping_available(cx_t *c, int row, int m)
{
	(void)row;
	const char *a = map_name(c, MAP(c, m)->available);
	if (a) {
		int r = find_dps(c, a);
		if (r >= 0)
			return truthy(get_value(c, r));
	}
	return 1;
}

/* should_show_mapping */
static int
should_show_mapping(cx_t *c, int row, int m)
{
	if (!has_value(c, m) || flag(c, m, TUYA_MAPF_HIDDEN))
		return 0;
	return mapping_available(c, row, m);
}

/* _match */
static int
match(cx_t *c, int row, pv_t matchdata, pv_t value)
{
	if (rawtype(c, row) == TUYA_DPT_BITFIELD && truthy(matchdata)) {
		long long a, b;
		if (py_toint(value, &a) != 0 || py_toint(matchdata, &b) != 0)
			return 0;
		return (a & b) != 0;
	}
	return str_eq(value, matchdata);
}

/* _find_map_for_dps */
static int
find_map_for_dps(cx_t *c, int row, pv_t value)
{
	int deflt = NOMAP;
	for (int m = top_first(c, row); m != NOMAP; m = top_next(c, row, m)) {
		if (!mapping_available(c, row, m) && !has_conditions(c, row, m))
			continue;
		if (!has_dps_val(c, m))
			deflt = m;
		else if (match(c, row, dps_val(c, m), value))
			return m;
	}
	return deflt;
}

/* scale */
static pv_t
scale_of(cx_t *c, int row)
{
	pv_t scale = pv_int(1);
	int m = find_map_for_dps(c, row, get_property(c, row));
	if (m != NOMAP) {
		pv_t s = map_scale(c, m);
		scale = s.k == PV_NONE ? pv_int(1) : s;
		int cond = active_condition(c, row, m, NULL);
		if (cond != NOMAP) {
			pv_t cs = map_scale(c, cond);
			if (cs.k != PV_NONE)
				scale = cs;
		}
	}
	return scale;
}

static int
is_one(pv_t v)   /* v != 1 is false */
{
	return is_number(v) && as_double(v) == 1.0;
}

/* _active_condition */
static int
active_condition(cx_t *c, int row, int m, const pv_t *value)
{
	const char *constraint = map_name(c, MAP(c, m)->constraint);
	if (!constraint)
		constraint = S(c, DP(c, row)->name);
	int first = first_child(c, row, m, 1);
	if (!*constraint || first == NOMAP)
		return NOMAP;
	int cdp = find_dps(c, constraint);
	pv_t cval = NONE;
	if (cdp >= 0)
		cval = rawtype(c, cdp) == TUYA_DPT_BASE64 || rawtype(c, cdp) == TUYA_DPT_HEX
		    ? get_value(c, cdp) : get_property(c, cdp);
	int cmatch = NOMAP;
	for (int cond = first; cond != NOMAP; cond = next_child(c, row, cond, m, 1)) {
		if (!mapping_available(c, row, cond))
			continue;
		pv_t cdv = dps_val(c, cond);
		if (cval.k != PV_NONE && equal_or_in(cval, cdv)) {
			cmatch = cond;
		} else if (cval.k == PV_NONE && cdp >= 0 && cdv.k == PV_NONE && has_dps_val(c, cond)) {
			cmatch = cond;
		} else if (cval.k != PV_NONE && cdv.k != PV_NONE && rawtype(c, cdp) == TUYA_DPT_BITFIELD) {
			long long a, b;
			if (py_toint(cval, &a) != 0 || py_toint(cdv, &b) != 0) {
				py_raise(c, "%s: a bitfield condition on a value that is not an integer",
				    constraint);
				return NOMAP;
			}
			if ((a & b) == b)
				cmatch = cond;
		}
		if (value && value->k != PV_NONE && py_eq(*value, map_value(c, cond)))
			return cond;
	}
	return cmatch;
}

/* ---- bytes: hex, base64, and the masks of packed values ---- */

static int
hexval(int ch)
{
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	if (ch >= 'a' && ch <= 'f')
		return ch - 'a' + 10;
	if (ch >= 'A' && ch <= 'F')
		return ch - 'A' + 10;
	return -1;
}

/* bytes.fromhex (with tuya-local's "0" before an odd length); -1: invalid */
static int
from_hex(cx_t *c, pv_t v, pv_t *out)
{
	tuya_sa_t b = { 0 };
	const char *s = v.s;
	size_t n = v.n;
	int pending = -1;
	if (n % 2)
		pending = 0;   /* the "0" put before */
	for (size_t k = 0; k < n; k++) {
		if (s[k] == ' ' && pending < 0)
			continue;   /* fromhex skips blanks between bytes */
		int h = hexval((unsigned char)s[k]);
		if (h < 0) {
			free(b.s);
			return -1;
		}
		if (pending < 0) {
			pending = h;
		} else {
			tuya_sa_catc(&b, (char)(pending * 16 + h));
			pending = -1;
		}
	}
	if (pending >= 0) {
		free(b.s);
		return -1;
	}
	pv_t r = NONE;
	r.k = PV_BYTES;
	r.s = keep(c->es, b.s ? b.s : "", b.len);
	r.n = b.len;
	free(b.s);
	*out = r;
	return 0;
}

static int
b64val(int ch)
{
	if (ch >= 'A' && ch <= 'Z')
		return ch - 'A';
	if (ch >= 'a' && ch <= 'z')
		return ch - 'a' + 26;
	if (ch >= '0' && ch <= '9')
		return ch - '0' + 52;
	if (ch == '+')
		return 62;
	if (ch == '/')
		return 63;
	return -1;
}

/* b64decode, not strict: other characters are skipped; -1 on bad padding */
static int
b64decode(const char *s, size_t n, tuya_sa_t *b)
{
	unsigned acc = 0;
	int bits = 0, quad = 0, pads = 0;
	for (size_t k = 0; k < n; k++) {
		if (s[k] == '=') {
			if (quad >= 2) {
				pads++;
				if (quad + pads == 4) {
					quad = 0;
					pads = 0;
					acc = 0;
					bits = 0;
					break;   /* binascii stops at a complete padded quad */
				}
			}
			continue;
		}
		int v = b64val((unsigned char)s[k]);
		if (v < 0)
			continue;
		if (pads)
			return -1;   /* data after padding */
		acc = (acc << 6) | (unsigned)v;
		bits += 6;
		quad = (quad + 1) % 4;
		if (bits >= 8) {
			bits -= 8;
			tuya_sa_catc(b, (char)((acc >> bits) & 0xff));
		}
	}
	if (quad != 0)
		return -1;   /* "Incorrect padding" (or one char left over) */
	return 0;
}

static int
b64_text(cx_t *c, pv_t v, pv_t *out)
{
	tuya_sa_t b = { 0 };
	if (b64decode(v.s, v.n, &b) != 0) {
		free(b.s);
		return -1;
	}
	pv_t r = NONE;
	r.k = PV_BYTES;
	r.s = keep(c->es, b.s ? b.s : "", b.len);
	r.n = b.len;
	free(b.s);
	*out = r;
	return 0;
}

static void
b64encode(const unsigned char *p, size_t n, tuya_sa_t *o)
{
	static const char A[] =
	    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	for (size_t k = 0; k < n; k += 3) {
		unsigned v = (unsigned)p[k] << 16;
		if (k + 1 < n)
			v |= (unsigned)p[k + 1] << 8;
		if (k + 2 < n)
			v |= p[k + 2];
		tuya_sa_catc(o, A[(v >> 18) & 63]);
		tuya_sa_catc(o, A[(v >> 12) & 63]);
		tuya_sa_catc(o, k + 1 < n ? A[(v >> 6) & 63] : '=');
		tuya_sa_catc(o, k + 2 < n ? A[v & 63] : '=');
	}
}

/* decode_value */
static pv_t
decode_value(cx_t *c, int row, pv_t v)
{
	pv_t r;
	if (rawtype(c, row) == TUYA_DPT_HEX && v.k == PV_STR)
		return from_hex(c, v, &r) == 0 ? r : NONE;
	if (rawtype(c, row) == TUYA_DPT_BASE64 && v.k == PV_STR)
		return b64_text(c, v, &r) == 0 ? r : NONE;
	return v;
}

/*
 * Big unsigned integers, little-endian bytes, for the masks: a mask may
 * be 115 bytes long.  Negative numbers (int(result * scale) below zero)
 * are two's complement, extended by the sign byte S.
 */
enum { BIGN = 160 };
typedef struct {
	unsigned char b[BIGN];
	unsigned char s;      /* 0, or 0xff: the bytes above b */
} big_t;

static void
big_from_bytes(big_t *x, const unsigned char *p, size_t n, int little)
{
	memset(x, 0, sizeof *x);
	for (size_t k = 0; k < n && k < BIGN; k++)
		x->b[k] = little ? p[k] : p[n - 1 - k];
}

static int
big_from_hex(big_t *x, const char *h)
{
	memset(x, 0, sizeof *x);
	size_t n = strlen(h);
	for (size_t k = 0; k < n; k++) {
		int v = hexval((unsigned char)h[n - 1 - k]);
		if (v < 0 || k / 2 >= BIGN)
			return -1;
		x->b[k / 2] |= (unsigned char)(k % 2 ? v << 4 : v);
	}
	return 0;
}

static void
big_from_ll(big_t *x, long long v)
{
	memset(x, v < 0 ? 0xff : 0, sizeof *x);
	x->s = v < 0 ? 0xff : 0;
	unsigned long long u = (unsigned long long)v;
	for (int k = 0; k < 8; k++)
		x->b[k] = (unsigned char)(u >> (8 * k));
}

/* x << n, the bits shifted out of the top lost (the caller checks) */
static void
big_shl(big_t *x, int n)
{
	big_t r;
	memset(&r, 0, sizeof r);
	r.s = x->s;
	for (int bit = 8 * BIGN - 1; bit >= 0; bit--) {
		int from = bit - n;
		int on = from < 0 ? 0 : x->b[from / 8] >> (from % 8) & 1;
		if (on)
			r.b[bit / 8] |= (unsigned char)(1u << (bit % 8));
	}
	*x = r;
}

/* -x, two's complement */
static void
big_neg(big_t *x)
{
	unsigned carry = 1;
	for (int k = 0; k < BIGN; k++) {
		unsigned v = (unsigned)(unsigned char)~x->b[k] + carry;
		x->b[k] = (unsigned char)v;
		carry = v >> 8;
	}
	x->s = (unsigned char)~x->s;
}

/*
 * int(v * 2**n), as Python computes it for a mask's scale: v an int or
 * a float (a float times a power of two is exact; int() cuts toward 0).
 * -1 when it does not fit.
 */
static int
big_scaled(pv_t v, int n, big_t *out)
{
	if (is_int(v)) {
		if (v.i == LLONG_MIN || n + 64 > 8 * BIGN)
			return -1;
		big_from_ll(out, v.i < 0 ? -v.i : v.i);
		big_shl(out, n);
		if (v.i < 0)
			big_neg(out);
		return 0;
	}
	if (v.k != PV_FLOAT || !isfinite(v.f))
		return -1;
	double x = trunc(ldexp(fabs(v.f), n));
	if (x < 9.0e15) {   /* below 2**53: exact as an integer */
		big_from_ll(out, (long long)x);
	} else {
		int e;
		double mant = frexp(x, &e);   /* x = mant * 2**e, 0.5 <= mant < 1 */
		if (e - 53 + 64 > 8 * BIGN)
			return -1;
		big_from_ll(out, (long long)ldexp(mant, 53));
		big_shl(out, e - 53);
	}
	if (v.f < 0)
		big_neg(out);
	return 0;
}

static int
big_lowbit(const big_t *m)   /* the lowest set bit's number, -1 for 0 */
{
	for (int k = 0; k < BIGN; k++)
		if (m->b[k])
			for (int j = 0; j < 8; j++)
				if (m->b[k] >> j & 1)
					return 8 * k + j;
	return -1;
}

static int
big_bits(const big_t *m)     /* bit_count() */
{
	int n = 0;
	for (int k = 0; k < BIGN; k++)
		for (int j = 0; j < 8; j++)
			n += m->b[k] >> j & 1;
	return n;
}

/* (x & m) >> shift as a long long; -1 when it does not fit */
static int
big_extract(const big_t *x, const big_t *m, int shift, long long *out)
{
	unsigned long long r = 0;
	for (int bit = shift; bit < 8 * BIGN; bit++) {
		int on = (x->b[bit / 8] & m->b[bit / 8]) >> (bit % 8) & 1;
		if (!on)
			continue;
		if (bit - shift >= 63)
			return -1;
		r |= 1ull << (bit - shift);
	}
	*out = (long long)r;
	return 0;
}

/* get_value */
static pv_t map_from_dps(cx_t *c, int row, pv_t val);

static pv_t
get_value(cx_t *c, int row)
{
	if (c->failed)
		return NONE;
	if (++c->depth > MAX_DEPTH) {
		py_raise(c, "%s: the redirects or mirrors go round in a loop", S(c, DP(c, row)->name));
		c->depth--;
		return NONE;
	}
	const tuya_cat_dp_t *dp = DP(c, row);
	pv_t raw = get_property(c, row);
	pv_t r;
	if (dp->flags & TUYA_DPF_HAS_MASK && dp->mask) {
		big_t m, x;
		pv_t bv = decode_value(c, row, raw);
		int little = (dp->flags & TUYA_DPF_LITTLE_END) != 0;
		long long res;
		if (big_from_hex(&m, S(c, dp->mask)) != 0 || big_lowbit(&m) < 0) {
			r = map_from_dps(c, row, raw);
		} else if (bv.k == PV_BYTES || is_int(bv)) {
			if (bv.k == PV_BYTES)
				big_from_bytes(&x, (const unsigned char *)bv.s, bv.n, little);
			else
				big_from_ll(&x, bv.i);
			if (big_extract(&x, &m, big_lowbit(&m), &res) != 0) {
				py_raise(c, "%s: a masked value too big to hold", S(c, dp->name));
				res = 0;
			}
			if (bv.k == PV_BYTES && (dp->flags & TUYA_DPF_MASK_SIGNED)) {
				int bits = big_bits(&m);
				if (bits > 0 && bits < 63 && (res >> (bits - 1) & 1))
					res -= 1ll << bits;
			}
			r = map_from_dps(c, row, pv_int(res));
		} else {
			r = map_from_dps(c, row, raw);
		}
	} else {
		r = map_from_dps(c, row, raw);
	}
	c->depth--;
	return r;
}

/* the text of a UTF-16BE string as UTF-8; -1 when it is not UTF-16 */
static int
utf16be_to_utf8(const unsigned char *p, size_t n, tuya_sa_t *o)
{
	if (n % 2)
		return -1;
	for (size_t k = 0; k < n; k += 2) {
		unsigned u = (unsigned)p[k] << 8 | p[k + 1];
		if (u >= 0xd800 && u <= 0xdbff) {
			if (k + 3 >= n)
				return -1;
			unsigned l = (unsigned)p[k + 2] << 8 | p[k + 3];
			if (l < 0xdc00 || l > 0xdfff)
				return -1;
			u = 0x10000 + ((u - 0xd800) << 10) + (l - 0xdc00);
			k += 2;
		} else if (u >= 0xdc00 && u <= 0xdfff) {
			return -1;
		}
		if (u < 0x80) {
			tuya_sa_catc(o, (char)u);
		} else if (u < 0x800) {
			tuya_sa_catc(o, (char)(0xc0 | u >> 6));
			tuya_sa_catc(o, (char)(0x80 | (u & 63)));
		} else if (u < 0x10000) {
			tuya_sa_catc(o, (char)(0xe0 | u >> 12));
			tuya_sa_catc(o, (char)(0x80 | (u >> 6 & 63)));
			tuya_sa_catc(o, (char)(0x80 | (u & 63)));
		} else {
			tuya_sa_catc(o, (char)(0xf0 | u >> 18));
			tuya_sa_catc(o, (char)(0x80 | (u >> 12 & 63)));
			tuya_sa_catc(o, (char)(0x80 | (u >> 6 & 63)));
			tuya_sa_catc(o, (char)(0x80 | (u & 63)));
		}
	}
	return 0;
}

/* UTF-8 to UTF-16BE; -1 when it is not UTF-8 */
static int
utf8_to_utf16be(const unsigned char *p, size_t n, tuya_sa_t *o)
{
	for (size_t k = 0; k < n;) {
		unsigned u, c0 = p[k];
		size_t len = c0 < 0x80 ? 1 : (c0 >> 5) == 6 ? 2 : (c0 >> 4) == 14 ? 3 : (c0 >> 3) == 30 ? 4 : 0;
		if (!len || k + len > n)
			return -1;
		u = len == 1 ? c0 : c0 & (0x7f >> len);
		for (size_t j = 1; j < len; j++) {
			if ((p[k + j] & 0xc0) != 0x80)
				return -1;
			u = u << 6 | (p[k + j] & 63);
		}
		k += len;
		if (u >= 0x10000) {
			u -= 0x10000;
			unsigned hi = 0xd800 + (u >> 10), lo = 0xdc00 + (u & 0x3ff);
			tuya_sa_catc(o, (char)(hi >> 8));
			tuya_sa_catc(o, (char)(hi & 0xff));
			tuya_sa_catc(o, (char)(lo >> 8));
			tuya_sa_catc(o, (char)(lo & 0xff));
		} else {
			tuya_sa_catc(o, (char)(u >> 8));
			tuya_sa_catc(o, (char)(u & 0xff));
		}
	}
	return 0;
}

/*
 * Arithmetic as Python does it: int op int is int, else float.  Python's
 * ints have no bound; one that leaves 64 bits becomes a float here.
 */
static int
fits_ll(double x)
{
	return fabs(x) < 9.2e18;
}

static pv_t
add(pv_t a, pv_t b)
{
	if (is_int(a) && is_int(b) && fits_ll((double)a.i + (double)b.i))
		return pv_int(a.i + b.i);
	return pv_float(as_double(a) + as_double(b));
}

static pv_t
sub(pv_t a, pv_t b)
{
	if (is_int(a) && is_int(b) && fits_ll((double)a.i - (double)b.i))
		return pv_int(a.i - b.i);
	return pv_float(as_double(a) - as_double(b));
}

static pv_t
mul(pv_t a, pv_t b)
{
	if (is_int(a) && is_int(b) && fits_ll((double)a.i * (double)b.i))
		return pv_int(a.i * b.i);
	return pv_float(as_double(a) * as_double(b));
}

static pv_t
truediv(cx_t *c, pv_t a, pv_t b)
{
	if (as_double(b) == 0) {
		py_raise(c, "%s", "division by zero");
		return NONE;
	}
	/* two ints below 2**53 are exact as doubles, and their quotient is
	   rounded once, as Python's int / int is */
	return pv_float(as_double(a) / as_double(b));
}

/* _map_from_dps */
static pv_t
map_from_dps(cx_t *c, int row, pv_t val)
{
	if (c->failed)
		return NONE;
	if (val.k == PV_STR && pytype(c, row) != T_STR) {
		long long i;
		if (pytype(c, row) == T_BOOL)
			val = pv_bool(val.n != 0);
		else if (parse_pyint(val.s, val.n, &i) == 0)
			val = pv_int(i);
	}
	if (rawtype(c, row) == TUYA_DPT_UTF16B64 && val.k == PV_STR) {
		tuya_sa_t b = { 0 }, u = { 0 };
		if (b64decode(val.s, val.n, &b) == 0
		    && utf16be_to_utf8((const unsigned char *)b.s, b.len, &u) == 0)
			val = pv_str(keep(c->es, u.s ? u.s : "", u.len), u.len);
		free(b.s);
		free(u.s);
	}

	pv_t result = val;
	pv_t scale = scale_of(c, row);
	int m = find_map_for_dps(c, row, val);
	if (m != NOMAP) {
		int invert = flag(c, m, TUYA_MAPF_INVERT);
		const char *redirect = flag(c, m, TUYA_MAPF_HAS_REDIRECT)
		    ? map_name(c, MAP(c, m)->redirect) : NULL;
		const char *mirror = map_name(c, MAP(c, m)->mirror);
		if (has_value(c, m))
			result = map_value(c, m);
		int tr = flag(c, m, TUYA_MAPF_HAS_TARGET_RANGE) ? m : NOMAP;

		int cond = active_condition(c, row, m, NULL);
		if (cond != NOMAP) {
			if (flag(c, cond, TUYA_MAPF_INVALID))
				return NONE;
			if (has_value(c, cond))
				result = map_value(c, cond);
			if (flag(c, cond, TUYA_MAPF_INVERT))
				invert = 1;
			if (flag(c, cond, TUYA_MAPF_HAS_REDIRECT) && MAP(c, cond)->redirect)
				redirect = map_name(c, MAP(c, cond)->redirect);
			if (MAP(c, cond)->mirror)
				mirror = map_name(c, MAP(c, cond)->mirror);
			if (flag(c, cond, TUYA_MAPF_HAS_TARGET_RANGE))
				tr = cond;
			for (int k = first_child(c, row, cond, 0); k != NOMAP;
			    k = next_child(c, row, k, cond, 0))
				if (str_eq(dps_val(c, k), result)) {
					if (has_value(c, k))
						result = map_value(c, k);
				}
		}
		if (redirect && *redirect) {
			int r = find_dps(c, redirect);
			if (r >= 0)
				return get_value(c, r);
		}
		if (mirror && *mirror) {
			int r = find_dps(c, mirror);
			if (r >= 0)
				return get_value(c, r);
		}
		pv_t mn, mx;
		if (invert && is_number(result) && dp_range(c, row, &mn, &mx))
			result = add(add(mul(pv_int(-1), result), mn), mx);
		if (tr != NOMAP && is_number(result) && dp_range(c, row, &mn, &mx)) {
			pv_t to_min = num_text(S(c, MAP(c, tr)->tmin_t));
			pv_t to_max = num_text(S(c, MAP(c, tr)->tmax_t));
			if (to_min.k == PV_NONE)
				to_min = pv_int(0);
			result = add(to_min, truediv(c, mul(sub(result, mn), sub(to_max, to_min)),
			    sub(mx, mn)));
		}
		if (!is_one(scale) && is_number(result))
			result = truediv(c, result, scale);
	}
	return result;
}

/* _find_map_for_value */
static int
find_map_for_value(cx_t *c, int row, pv_t value)
{
	int deflt = NOMAP, nearest = NOMAP;
	double distance = INFINITY;
	for (int m = top_first(c, row); m != NOMAP; m = top_next(c, row, m)) {
		int ignore = flag(c, m, TUYA_MAPF_HIDDEN) || !mapping_available(c, row, m);
		if (!has_dps_val(c, m) && !ignore)
			deflt = m;
		if (dps_val(c, m).k == PV_NONE)
			ignore = 1;
		if (has_value(c, m) && str_eq(map_value(c, m), value) && !ignore)
			return m;
		if (has_value(c, m) && is_number(map_value(c, m)) && is_number(value) && !ignore) {
			double d = fabs(as_double(map_value(c, m)) - as_double(value));
			if (d < distance) {
				distance = d;
				nearest = m;
			}
		}
		const char *mir = map_name(c, MAP(c, m)->mirror);
		if (!has_value(c, m) && mir && !ignore) {
			int r = find_dps(c, mir);
			if (r >= 0 && str_eq(get_value(c, r), value))
				return m;
		}
		for (int cd = first_child(c, row, m, 1); cd != NOMAP; cd = next_child(c, row, cd, m, 1)) {
			if (flag(c, cd, TUYA_MAPF_HIDDEN) || !mapping_available(c, row, cd))
				continue;
			if (has_value(c, cd) && str_eq(map_value(c, cd), value)) {
				const char *cn = map_name(c, MAP(c, m)->constraint);
				int cdp = find_dps(c, cn ? cn : S(c, DP(c, row)->name));
				if (cdp < 0) {
					py_raise(c, "%s: a condition's constraint is not a dp of the entity",
					    S(c, DP(c, row)->name));
					return NOMAP;
				}
				if ((DP(c, cdp)->id != DP(c, row)->id
				    && !(DP(c, cdp)->flags & TUYA_DPF_READONLY))
				    || equal_or_in(get_property(c, cdp), dps_val(c, cd)))
					return m;
			}
			const char *cm = map_name(c, MAP(c, cd)->mirror);
			if (!has_value(c, cd) && cm) {
				int r = find_dps(c, cm);
				if (r >= 0 && str_eq(get_value(c, r), value))
					return m;
			}
		}
	}
	if (nearest != NOMAP)
		return nearest;
	return deflt;
}

/* range(device, scaled): 0 when there is none */
static int
range_of(cx_t *c, int row, int scaled, pv_t *mn, pv_t *mx)
{
	pv_t scale = scaled ? scale_of(c, row) : pv_int(1);
	int m = find_map_for_dps(c, row, get_property(c, row));
	int have = dp_range(c, row, mn, mx);
	if (m != NOMAP) {
		if (flag(c, m, TUYA_MAPF_HAS_RANGE)) {
			*mn = num_text(S(c, MAP(c, m)->min_t));
			*mx = num_text(S(c, MAP(c, m)->max_t));
			have = 1;
		}
		if (scaled && flag(c, m, TUYA_MAPF_HAS_TARGET_RANGE)) {
			*mn = num_text(S(c, MAP(c, m)->tmin_t));
			*mx = num_text(S(c, MAP(c, m)->tmax_t));
			have = 1;
			scale = pv_int(1);
		}
		int cond = active_condition(c, row, m, NULL);
		if (cond != NOMAP) {
			if (flag(c, cond, TUYA_MAPF_HAS_RANGE)) {
				*mn = num_text(S(c, MAP(c, cond)->min_t));
				*mx = num_text(S(c, MAP(c, cond)->max_t));
				have = 1;
			}
			if (scaled && flag(c, cond, TUYA_MAPF_HAS_TARGET_RANGE)) {
				*mn = num_text(S(c, MAP(c, cond)->tmin_t));
				*mx = num_text(S(c, MAP(c, cond)->tmax_t));
				have = 1;
				scale = pv_int(1);
			}
		}
	}
	if (!have)
		return 0;
	/* _scale_range: min / s, max / s, always true division */
	*mn = truediv(c, *mn, scale);
	*mx = truediv(c, *mx, scale);
	return 1;
}

/* step(device, scaled) */
static pv_t
step_of(cx_t *c, int row, int scaled)
{
	pv_t step = pv_int(1);
	pv_t scale = scaled ? scale_of(c, row) : pv_int(1);
	int m = find_map_for_dps(c, row, get_property(c, row));
	if (m != NOMAP) {
		pv_t s = map_step(c, m);
		step = s.k == PV_NONE ? pv_int(1) : s;
		int cond = active_condition(c, row, m, NULL);
		if (cond != NOMAP && map_step(c, cond).k != PV_NONE)
			step = map_step(c, cond);
	}
	return scaled ? truediv(c, step, scale) : step;
}

/* the dps to write, in the order Python's dict would keep them */
typedef struct {
	uint16_t id[16];
	int row[16];
	pv_t v[16];
	int n;
} dpsmap_t;

static void
dpsmap_set(cx_t *c, dpsmap_t *dm, int row, pv_t v)
{
	for (int k = 0; k < dm->n; k++)
		if (dm->id[k] == DP(c, row)->id) {
			dm->v[k] = v;
			dm->row[k] = row;
			return;
		}
	if (dm->n == 16) {
		py_raise(c, "%s", "too many dps to write at once");
		return;
	}
	dm->id[dm->n] = DP(c, row)->id;
	dm->row[dm->n] = row;
	dm->v[dm->n++] = v;
}

/* _correct_type */
static pv_t
correct_type(cx_t *c, int row, pv_t result)
{
	long long i;
	switch (pytype(c, row)) {
	case T_INT:
		if (py_round(result, &i) != 0) {
			py_raise(c, "%s: the value is not a number", S(c, DP(c, row)->name));
			return NONE;
		}
		return pv_int(i);
	case T_BOOL:
		return pv_bool(truthy(result));
	}
	tuya_sa_t s = { 0 };
	pv_append_str(result, &s);
	pv_t r;
	if (rawtype(c, row) == TUYA_DPT_UTF16B64) {
		tuya_sa_t u = { 0 }, b = { 0 };
		if (utf8_to_utf16be((const unsigned char *)(s.s ? s.s : ""), s.len, &u) != 0)
			py_raise(c, "%s: the text is not UTF-8", S(c, DP(c, row)->name));
		b64encode((const unsigned char *)(u.s ? u.s : ""), u.len, &b);
		r = pv_str(keep(c->es, b.s ? b.s : "", b.len), b.len);
		free(u.s);
		free(b.s);
	} else {
		r = pv_str(keep(c->es, s.s ? s.s : "", s.len), s.len);
	}
	free(s.s);
	return r;
}

static void get_values_to_set(cx_t *c, int row, pv_t value, dpsmap_t *dm, const dpsmap_t *pending);

/* the remap after scaling or stepping */
static pv_t
remap(cx_t *c, int row, int mapping, pv_t result)
{
	int rm = find_map_for_value(c, row, result);
	if (rm != NOMAP && has_dps_val(c, rm) && !has_dps_val(c, mapping)
	    && !flag(c, rm, TUYA_MAPF_HIDDEN))
		return dps_val(c, rm);
	return result;
}

/* get_values_to_set */
static void
get_values_to_set(cx_t *c, int row, pv_t value, dpsmap_t *dm, const dpsmap_t *pending)
{
	if (c->failed)
		return;
	if (++c->depth > MAX_DEPTH) {
		py_raise(c, "%s: the redirects go round in a loop", S(c, DP(c, row)->name));
		return;
	}
	const tuya_cat_dp_t *dp = DP(c, row);
	pv_t result = value;
	if (dp->flags & TUYA_DPF_READONLY) {
		c->depth--;
		return;
	}
	pv_t current = get_property(c, row);
	int cur_map = find_map_for_dps(c, row, current);
	int mapping = find_map_for_value(c, row, value);
	if (cur_map != NOMAP && mapping == NOMAP && flag(c, cur_map, TUYA_MAPF_HAS_REDIRECT)
	    && MAP(c, cur_map)->redirect) {
		int r = find_dps(c, map_name(c, MAP(c, cur_map)->redirect));
		if (r < 0) {
			py_raise(c, "%s: a redirect to a dp the entity lacks", S(c, dp->name));
		} else {
			dpsmap_t fresh = { 0 };
			get_values_to_set(c, r, value, &fresh, NULL);
			*dm = fresh;
		}
		c->depth--;
		return;
	}
	pv_t scale = scale_of(c, row);
	if (mapping != NOMAP) {
		const char *redirect = flag(c, mapping, TUYA_MAPF_HAS_REDIRECT)
		    ? map_name(c, MAP(c, mapping)->redirect) : NULL;
		int invert = flag(c, mapping, TUYA_MAPF_INVERT);
		int tr = flag(c, mapping, TUYA_MAPF_HAS_TARGET_RANGE) ? mapping : NOMAP;
		pv_t step = map_step(c, mapping);
		if (!is_number(step))
			step = NONE;
		if (has_dps_val(c, mapping))
			result = dps_val(c, mapping);
		int cond = active_condition(c, row, mapping, &value);
		if (cond != NOMAP) {
			pv_t cval = map_value(c, cond);
			if (cval.k == PV_NONE && MAP(c, cond)->mirror) {
				int r = find_dps(c, map_name(c, MAP(c, cond)->mirror));
				if (r >= 0)
					cval = get_value(c, r);
			}
			if (py_eq(cval, value)) {
				const char *cn = map_name(c, MAP(c, mapping)->constraint);
				int cdp = find_dps(c, cn ? cn : S(c, dp->name));
				pv_t cdv = dps_val(c, cond);
				int single = cdv.k != PV_LIST;
				if (cdp >= 0 && DP(c, cdp)->id != dp->id && single) {
					pv_t cv = map_from_dps(c, cdp,
					    has_dps_val(c, cond) ? cdv : get_property(c, cdp));
					get_values_to_set(c, cdp, cv, dm, pending);
				}
			}
			for (int k = first_child(c, row, cond, 0); k != NOMAP;
			    k = next_child(c, row, k, cond, 0))
				if (py_eq(map_value(c, k), value) && !flag(c, k, TUYA_MAPF_HIDDEN)) {
					if (has_dps_val(c, k))
						result = dps_val(c, k);
				}
			if (map_step(c, cond).k != PV_NONE)
				step = map_step(c, cond);
			if (flag(c, cond, TUYA_MAPF_HAS_REDIRECT) && MAP(c, cond)->redirect)
				redirect = map_name(c, MAP(c, cond)->redirect);
			if (flag(c, cond, TUYA_MAPF_HAS_TARGET_RANGE))
				tr = cond;
			if (flag(c, cond, TUYA_MAPF_INVERT))
				invert = 1;
		}
		if (redirect && *redirect) {
			int r = find_dps(c, redirect);
			if (r >= 0) {
				dpsmap_t fresh = { 0 };
				get_values_to_set(c, r, value, &fresh, NULL);
				*dm = fresh;   /* Python returns this alone */
				c->depth--;
				return;
			}
		}
		if (!is_one(scale) && is_number(result)) {
			result = mul(result, scale);
			result = remap(c, row, mapping, result);
		}
		pv_t mn, mx;
		if (tr != NOMAP && is_number(result) && dp_range(c, row, &mn, &mx)) {
			pv_t from_min = num_text(S(c, MAP(c, tr)->tmin_t));
			pv_t from_max = num_text(S(c, MAP(c, tr)->tmax_t));
			if (from_min.k == PV_NONE)
				from_min = pv_int(0);
			result = add(mn, truediv(c, mul(sub(result, from_min), sub(mx, mn)),
			    sub(from_max, from_min)));
		}
		if (invert && dp_range(c, row, &mn, &mx)) {
			if (!is_number(result)) {
				py_raise(c, "%s: cannot invert a value that is not a number", S(c, dp->name));
				c->depth--;
				return;
			}
			result = add(add(mul(pv_int(-1), result), mn), mx);
		}
		if (step.k != PV_NONE && truthy(step) && is_number(result)) {
			long long q;
			pv_t ratio = truediv(c, pv_float(as_double(result)), step);
			if (py_round(ratio, &q) != 0) {
				py_raise(c, "%s: cannot round the value to a step", S(c, dp->name));
				c->depth--;
				return;
			}
			result = mul(step, pv_int(q));
			result = remap(c, row, mapping, result);
		}
	}
	pv_t mn, mx;
	if (is_number(result) && range_of(c, row, 0, &mn, &mx)) {
		long long rr;
		if (py_round(result, &rr) != 0) {
			py_raise(c, "%s: the value is not a number", S(c, dp->name));
			c->depth--;
			return;
		}
		if ((double)rr < as_double(mn) || (double)rr > as_double(mx)) {
			tuya_sa_t a = { 0 }, b = { 0 };
			range_of(c, row, 1, &mn, &mx);
			pv_append_str(mn, &a);
			pv_append_str(mx, &b);
			c->es->err.len = 0;
			c->failed = 1;
			tuya_sa_printf(&c->es->err, "%s must be between %s and %s", S(c, dp->name),
			    a.s, b.s);
			free(a.s);
			free(b.s);
			c->depth--;
			return;
		}
	}
	if (dp->flags & TUYA_DPF_HAS_MASK && dp->mask && result.k == PV_BOOL)
		result = pv_int(result.i);
	if (dp->flags & TUYA_DPF_HAS_MASK && dp->mask && is_number(result)) {
		const char *hm = S(c, dp->mask);
		size_t length = strlen(hm) / 2;
		int little = (dp->flags & TUYA_DPF_LITTLE_END) != 0;
		big_t m, cur, v;
		if (big_from_hex(&m, hm) != 0 || length > BIGN) {
			py_raise(c, "%s: a mask too long to hold", S(c, dp->name));
			c->depth--;
			return;
		}
		pv_t raw = get_property(c, row);
		if (pending)
			for (int k = 0; k < pending->n; k++)
				if (pending->id[k] == dp->id)
					raw = pending->v[k];
		pv_t dec = decode_value(c, row, raw);
		if (dec.k == PV_NONE) {
			py_raise(c, "%s", "Cannot mask unknown current value");
			c->depth--;
			return;
		}
		/* int(result * mask_scale) */
		int low = big_lowbit(&m);
		if (low < 0 || big_scaled(result, low, &v) != 0) {
			py_raise(c, "%s: the value is too big for its mask", S(c, dp->name));
			c->depth--;
			return;
		}
		if (dec.k == PV_BYTES)
			big_from_bytes(&cur, (const unsigned char *)dec.s, dec.n, little);
		else if (is_int(dec))
			big_from_ll(&cur, dec.i);
		else {
			py_raise(c, "%s: the current value cannot be masked", S(c, dp->name));
			c->depth--;
			return;
		}
		big_t out;
		for (int k = 0; k < BIGN; k++)
			out.b[k] = (unsigned char)((cur.b[k] & ~m.b[k]) | (m.b[k] & v.b[k]));
		out.s = cur.s;
		int as_bytes = dec.k == PV_BYTES || rawtype(c, row) == TUYA_DPT_HEX
		    || rawtype(c, row) == TUYA_DPT_BASE64 || rawtype(c, row) == TUYA_DPT_UTF16B64;
		if (as_bytes) {
			/* to_bytes(length): what does not fit is an OverflowError */
			for (size_t k = length; k < BIGN; k++)
				if (out.b[k]) {
					py_raise(c, "%s: the value does not fit its bytes", S(c, dp->name));
					c->depth--;
					return;
				}
			unsigned char bytes[BIGN];
			for (size_t k = 0; k < length; k++)
				bytes[k] = little ? out.b[k] : out.b[length - 1 - k];
			tuya_sa_t t = { 0 };
			if (rawtype(c, row) == TUYA_DPT_HEX) {
				for (size_t k = 0; k < length; k++)
					tuya_sa_printf(&t, "%02x", bytes[k]);
			} else {
				b64encode(bytes, length, &t);
			}
			result = pv_str(keep(c->es, t.s ? t.s : "", t.len), t.len);
			free(t.s);
		} else {
			long long r;
			big_t all;
			memset(&all, 0xff, sizeof all);
			if (big_extract(&out, &all, 0, &r) != 0) {
				py_raise(c, "%s: the value is too big", S(c, dp->name));
				c->depth--;
				return;
			}
			result = pv_int(r);
		}
	}
	dpsmap_set(c, dm, row, correct_type(c, row, result));
	c->depth--;
}

/* values(device): the labels a person may choose now */
static void
values_of(cx_t *c, int row, tuya_sa_t *o, int depth);

static void
add_value(cx_t *c, pv_t v, pv_t *seen, size_t *nseen, size_t cap)
{
	(void)c;
	for (size_t k = 0; k < *nseen; k++)
		if (py_eq(seen[k], v) && (seen[k].k == PV_STR) == (v.k == PV_STR))
			return;
	if (*nseen < cap)
		seen[(*nseen)++] = v;
}

static void
values_list(cx_t *c, int row, pv_t *val, size_t *nval, size_t cap, int depth)
{
	if (depth > 8)
		return;
	for (int m = top_first(c, row); m != NOMAP; m = top_next(c, row, m)) {
		const char *mir = map_name(c, MAP(c, m)->mirror);
		if (should_show_mapping(c, row, m)) {
			add_value(c, map_value(c, m), val, nval, cap);
		} else if (mir) {
			int r = find_dps(c, mir);
			if (r >= 0)
				values_list(c, r, val, nval, cap, depth + 1);
		}
		for (int cd = first_child(c, row, m, 1); cd != NOMAP; cd = next_child(c, row, cd, m, 1)) {
			const char *cm = map_name(c, MAP(c, cd)->mirror);
			if (should_show_mapping(c, row, cd)) {
				add_value(c, map_value(c, cd), val, nval, cap);
			} else if (cm) {
				int r = find_dps(c, cm);
				if (r >= 0)
					values_list(c, r, val, nval, cap, depth + 1);
			}
		}
		int cond = active_condition(c, row, m, NULL);
		if (cond != NOMAP && first_child(c, row, cond, 0) != NOMAP) {
			pv_t cval[256];
			size_t nc = 0;
			for (int k = first_child(c, row, cond, 0); k != NOMAP;
			    k = next_child(c, row, k, cond, 0)) {
				if (should_show_mapping(c, row, k)) {
					add_value(c, map_value(c, k), cval, &nc, 256);
				} else if (mir) {
					int r = find_dps(c, mir);
					if (r >= 0)
						values_list(c, r, cval, &nc, 256, depth + 1);
				}
			}
			if (nc) {
				*nval = 0;
				for (size_t k = 0; k < nc; k++)
					add_value(c, cval[k], val, nval, cap);
				break;
			}
		}
	}
}

static void
values_of(cx_t *c, int row, tuya_sa_t *o, int depth)
{
	pv_t val[256];
	size_t n = 0;
	values_list(c, row, val, &n, 256, depth);
	for (size_t k = 0; k < n; k++) {
		if (val[k].k == PV_BOOL)
			tuya_sa_cats(o, val[k].i ? "true" : "false");
		else if (val[k].k == PV_NONE)
			tuya_sa_cats(o, "null");
		else
			pv_append_str(val[k], o);
		tuya_sa_catc(o, '\n');
	}
}

/* ---------------------------------------------------------------- */
/* the API                                                           */
/* ---------------------------------------------------------------- */

static struct tuya_entity_state *
state_of(tuya_device_t *dev)
{
	tuya_link_t *l = tuya_device_link(dev);
	if (!l->es) {
		l->es = tuya_xrealloc(NULL, sizeof *l->es);
		memset(l->es, 0, sizeof *l->es);
		l->free_es = state_free;
		l->on_result = merge;
	}
	return l->es;
}

int
tuya_use_model(tuya_device_t *dev, const tuya_model_t *m)
{
	if (!dev || !m)
		return dev ? tuya_device_fail(dev, TUYA_ERR_INVAL) : TUYA_ERR_INVAL;
	tuya_device_link(dev)->model = m;
	state_of(dev);
	merge(dev);   /* what the device said before */
	return tuya_device_fail(dev, TUYA_OK);
}

const tuya_model_t *
tuya_mi_device(tuya_device_t *dev)
{
	return dev ? tuya_device_link(dev)->model : NULL;
}

/* the start of a call: the model, a clean slate */
static int
begin(tuya_device_t *dev, cx_t *c)
{
	memset(c, 0, sizeof *c);
	if (!dev)
		return TUYA_ERR_INVAL;
	c->d = tuya_device_link(dev)->model;
	if (!c->d) {
		struct tuya_entity_state *es = state_of(dev);
		es->err.len = 0;
		tuya_sa_cats(&es->err, "no model set (tuya_set_model)");
		return tuya_device_fail(dev, TUYA_ERR_STATE);
	}
	c->es = state_of(dev);
	scratch_free(c->es);
	c->es->err.len = 0;
	return TUYA_OK;
}

static const tuya_cat_ent_t *
entity(cx_t *c, const char *key)
{
	if (!key)
		return NULL;
	for (int i = 0; i < c->d->n_ents; i++)
		if (strcmp(S(c, c->d->ents[i].key), key) == 0)
			return &c->d->ents[i];
	return NULL;
}

static const char *
out(cx_t *c, const char *s, size_t n)
{
	c->es->out.len = 0;
	tuya_sa_catb(&c->es->out, s, n);
	return c->es->out.s ? c->es->out.s : "";
}

static const char *
outs(cx_t *c, const char *s)
{
	return out(c, s, strlen(s));
}

/* begin, then the entity ENT and (with PROP) its dp ROW */
static int
locate(tuya_device_t *dev, cx_t *c, const char *ent, const char *prop, int *row)
{
	int rc = begin(dev, c);
	if (rc != TUYA_OK)
		return rc;
	c->e = entity(c, ent);
	if (!c->e) {
		tuya_sa_printf(&c->es->err, "no entity %s", ent ? ent : "(null)");
		return tuya_device_fail(dev, TUYA_ERR_INVAL);
	}
	if (prop) {
		*row = find_dps(c, prop);
		if (*row < 0) {
			tuya_sa_printf(&c->es->err, "entity %s has no property %s", ent, prop);
			return tuya_device_fail(dev, TUYA_ERR_INVAL);
		}
	}
	return TUYA_OK;
}

const char *
tuya_ei_error(tuya_device_t *dev)
{
	if (!dev || !tuya_device_link(dev)->es)
		return NULL;
	const tuya_sa_t *e = &tuya_device_link(dev)->es->err;
	return e->len ? e->s : NULL;
}

int
tuya_ei_count(tuya_device_t *dev)
{
	cx_t c;
	if (begin(dev, &c) != TUYA_OK)
		return 0;
	return c.d->n_ents;
}

const char *
tuya_ei_at(tuya_device_t *dev, int i)
{
	cx_t c;
	if (begin(dev, &c) != TUYA_OK || i < 0 || i >= c.d->n_ents)
		return NULL;
	return outs(&c, S(&c, c.d->ents[i].key));
}

const char *
tuya_ei_info(tuya_device_t *dev, const char *ent, const char *key)
{
	cx_t c;
	if (locate(dev, &c, ent, NULL, NULL) != TUYA_OK || !key)
		return NULL;
	const tuya_cat_ent_t *e = c.e;
	if (strcmp(key, "kind") == 0)
		return outs(&c, S(&c, e->type));
	if (strcmp(key, "name") == 0)
		return outs(&c, S(&c, e->name));
	if (strcmp(key, "class") == 0)
		return outs(&c, S(&c, e->class_));
	if (strcmp(key, "category") == 0)
		return outs(&c, S(&c, e->category));
	if (strcmp(key, "translation") == 0)
		return outs(&c, S(&c, e->tkey));
	if (strcmp(key, "translation-only") == 0)
		return outs(&c, S(&c, e->tonly));
	if (strcmp(key, "hidden") == 0)
		return outs(&c, e->flags & TUYA_ENTF_HIDDEN ? "true"
		    : e->flags & TUYA_ENTF_UNAVAILABLE ? "unavailable" : "false");
	if (strcmp(key, "deprecated") == 0)
		return outs(&c, e->flags & TUYA_ENTF_DEPRECATED ? S(&c, e->deprecated) : "");
	if (strcmp(key, "mode") == 0)
		return outs(&c, e->flags & TUYA_ENTF_MODE_BOX ? "box"
		    : e->flags & TUYA_ENTF_MODE_SLIDER ? "slider" : "");
	return NULL;
}

int
tuya_ei_prop_count(tuya_device_t *dev, const char *ent)
{
	cx_t c;
	if (locate(dev, &c, ent, NULL, NULL) != TUYA_OK)
		return 0;
	return c.e->dp_count;
}

const char *
tuya_ei_prop_at(tuya_device_t *dev, const char *ent, int i)
{
	cx_t c;
	if (locate(dev, &c, ent, NULL, NULL) != TUYA_OK || i < 0 || i >= c.e->dp_count)
		return NULL;
	return outs(&c, S(&c, DP(&c, c.e->dp_first + i)->name));
}

static const char *const RAWTYPES[] = { "string", "integer", "boolean", "bitfield", "base64",
	"utf16b64", "hex", "json", "unixtime" };

static const char *
pv_out(cx_t *c, pv_t v)
{
	tuya_sa_t t = { 0 };
	if (v.k == PV_BOOL)
		tuya_sa_cats(&t, v.i ? "true" : "false");
	else
		pv_append_str(v, &t);
	const char *r = out(c, t.s ? t.s : "", t.len);
	free(t.s);
	return r;
}

const char *
tuya_ei_prop_info(tuya_device_t *dev, const char *ent, const char *prop, const char *key)
{
	cx_t c;
	int row;
	if (locate(dev, &c, ent, prop, &row) != TUYA_OK || !key)
		return NULL;
	const tuya_cat_dp_t *dp = DP(&c, row);
	pv_t mn, mx;
	if (strcmp(key, "dp") == 0) {
		char b[8];
		snprintf(b, sizeof b, "%u", dp->id);
		return outs(&c, b);
	}
	if (strcmp(key, "type") == 0)
		return outs(&c, dp->type < sizeof RAWTYPES / sizeof RAWTYPES[0]
		    ? RAWTYPES[dp->type] : "");
	if (strcmp(key, "unit") == 0)
		return outs(&c, S(&c, dp->unit));
	if (strcmp(key, "class") == 0)
		return outs(&c, S(&c, dp->class_));
	if (strcmp(key, "readonly") == 0)
		return outs(&c, dp->flags & TUYA_DPF_READONLY ? "true" : "false");
	if (strcmp(key, "optional") == 0)
		return outs(&c, dp->flags & TUYA_DPF_OPTIONAL ? "true" : "false");
	if (strcmp(key, "hidden") == 0)
		return outs(&c, dp->flags & TUYA_DPF_HIDDEN ? "true" : "false");
	if (strcmp(key, "min") == 0 || strcmp(key, "max") == 0) {
		if (!range_of(&c, row, 1, &mn, &mx) || c.failed)
			return outs(&c, "");
		return pv_out(&c, key[1] == 'i' ? mn : mx);
	}
	if (strcmp(key, "step") == 0) {
		pv_t s = step_of(&c, row, 1);
		return c.failed ? outs(&c, "") : pv_out(&c, s);
	}
	if (strcmp(key, "scale") == 0)
		return pv_out(&c, scale_of(&c, row));
	if (strcmp(key, "precision") == 0) {
		char b[8] = "";
		if (dp->flags & TUYA_DPF_HAS_PRECISION)
			snprintf(b, sizeof b, "%u", dp->precision);
		return outs(&c, b);
	}
	if (strcmp(key, "values") == 0) {
		tuya_sa_t t = { 0 };
		values_of(&c, row, &t, 0);
		const char *r = out(&c, t.s ? t.s : "", t.len);
		free(t.s);
		return r;
	}
	return NULL;
}

const char *
tuya_ei_get(tuya_device_t *dev, const char *ent, const char *prop)
{
	cx_t c;
	int row;
	if (locate(dev, &c, ent, prop, &row) != TUYA_OK)
		return NULL;
	pv_t v = get_value(&c, row);
	if (c.failed) {
		tuya_device_fail(dev, TUYA_ERR_INVAL);
		return NULL;
	}
	if (v.k == PV_NONE) {
		tuya_sa_cats(&c.es->err, "no value");
		tuya_device_fail(dev, TUYA_ERR_STATE);
		return NULL;
	}
	tuya_device_fail(dev, TUYA_OK);
	return pv_out(&c, v);
}

/*
 * A person's text as the Python value tuya-local would be given: a value
 * of the dp's maps that is a string and is this text stays a string;
 * else true, false, an integer or a number are what they say; else it
 * is a string.
 */
static int
string_value_of(cx_t *c, int row, const char *text)
{
	for (int m = first_map(c, row); m != NOMAP && m < end_map(c, row); m++)
		if (MAP(c, m)->value_k == TUYA_K_STR && strcmp(S(c, MAP(c, m)->value_t), text) == 0)
			return 1;
	return 0;
}

static pv_t
from_text(cx_t *c, int row, const char *text)
{
	size_t n = strlen(text);
	if (string_value_of(c, row, text))
		return pv_str(text, n);
	if (strcmp(text, "true") == 0)
		return pv_bool(1);
	if (strcmp(text, "false") == 0)
		return pv_bool(0);
	long long i;
	const char *p = text;
	if (*p == '-' || *p == '+')
		p++;
	int digits = *p != '\0';
	for (const char *q = p; *q; q++)
		digits &= *q >= '0' && *q <= '9';
	if (digits && parse_pyint(text, n, &i) == 0)
		return pv_int(i);
	char *end;
	errno = 0;
	double f = tuya_strtod(text, &end);
	if (n && *end == '\0' && errno == 0 && (strchr(text, '.') || strpbrk(text, "eE")))
		return pv_float(f);
	return pv_str(text, n);
}

/* the dps as JSON values, "ID=VALUE" lines */
static void
json_value(pv_t v, tuya_sa_t *o)
{
	switch (v.k) {
	case PV_NONE: tuya_sa_cats(o, "null"); return;
	case PV_BOOL: tuya_sa_cats(o, v.i ? "true" : "false"); return;
	case PV_INT: tuya_sa_printf(o, "%lld", v.i); return;
	case PV_FLOAT:
		if (isnan(v.f))
			tuya_sa_cats(o, "NaN");
		else if (isinf(v.f))
			tuya_sa_cats(o, v.f < 0 ? "-Infinity" : "Infinity");
		else
			float_repr(v.f, o);
		return;
	}
	/* a string, with json.dumps' escapes (ensure_ascii) */
	tuya_sa_catc(o, '"');
	const unsigned char *p = (const unsigned char *)v.s;
	for (size_t k = 0; k < v.n;) {
		unsigned ch = p[k];
		if (ch == '"' || ch == '\\') {
			tuya_sa_printf(o, "\\%c", ch);
			k++;
		} else if (ch == '\n') {
			tuya_sa_cats(o, "\\n");
			k++;
		} else if (ch == '\r') {
			tuya_sa_cats(o, "\\r");
			k++;
		} else if (ch == '\t') {
			tuya_sa_cats(o, "\\t");
			k++;
		} else if (ch == '\b') {
			tuya_sa_cats(o, "\\b");
			k++;
		} else if (ch == '\f') {
			tuya_sa_cats(o, "\\f");
			k++;
		} else if (ch < 0x20) {
			tuya_sa_printf(o, "\\u%04x", ch);
			k++;
		} else if (ch < 0x80) {
			tuya_sa_catc(o, (char)ch);
			k++;
		} else {
			tuya_sa_t u = { 0 };
			size_t len = (ch >> 5) == 6 ? 2 : (ch >> 4) == 14 ? 3 : (ch >> 3) == 30 ? 4 : 1;
			if (k + len > v.n)
				len = v.n - k;
			if (utf8_to_utf16be(p + k, len, &u) == 0) {
				for (size_t j = 0; j + 1 < u.len; j += 2)
					tuya_sa_printf(o, "\\u%02x%02x", (unsigned char)u.s[j],
					    (unsigned char)u.s[j + 1]);
			} else {
				tuya_sa_printf(o, "\\u%04x", ch);   /* not UTF-8: as Latin-1 */
				len = 1;
			}
			free(u.s);
			k += len;
		}
	}
	tuya_sa_catc(o, '"');
}

static int
compute_set(tuya_device_t *dev, cx_t *c, const char *ent, const char *prop, const char *value,
    dpsmap_t *dm, int checks)
{
	int row;
	int rc = locate(dev, c, ent, prop, &row);
	if (rc != TUYA_OK)
		return rc;
	if (!value) {
		tuya_sa_cats(&c->es->err, "no value");
		return tuya_device_fail(dev, TUYA_ERR_INVAL);
	}
	pv_t v = from_text(c, row, value);
	if (checks) {
		/* async_set_value */
		if (DP(c, row)->flags & TUYA_DPF_READONLY) {
			tuya_sa_printf(&c->es->err, "%s is read only", prop);
			return tuya_device_fail(dev, TUYA_ERR_INVAL);
		}
		int m = find_map_for_value(c, row, v);
		if (m != NOMAP) {
			int cond = active_condition(c, row, m, NULL);
			if (cond != NOMAP && flag(c, cond, TUYA_MAPF_INVALID)) {
				tuya_sa_printf(&c->es->err, "%s cannot be set at this time", prop);
				return tuya_device_fail(dev, TUYA_ERR_INVAL);
			}
		}
	}
	memset(dm, 0, sizeof *dm);
	get_values_to_set(c, row, v, dm, NULL);
	if (c->failed)
		return tuya_device_fail(dev, TUYA_ERR_INVAL);
	return TUYA_OK;
}

const char *
tuya_ei_set_preview(tuya_device_t *dev, const char *ent, const char *prop, const char *value)
{
	cx_t c;
	dpsmap_t dm;
	if (compute_set(dev, &c, ent, prop, value, &dm, 0) != TUYA_OK)
		return NULL;
	tuya_sa_t t = { 0 };
	for (int k = 0; k < dm.n; k++) {
		tuya_sa_printf(&t, "%u=", dm.id[k]);
		json_value(dm.v[k], &t);
		tuya_sa_catc(&t, '\n');
	}
	tuya_device_fail(dev, TUYA_OK);
	const char *r = out(&c, t.s ? t.s : "", t.len);
	free(t.s);
	return r;
}

int
tuya_set(tuya_device_t *dev, const char *ent, const char *prop, const char *value)
{
	cx_t c;
	dpsmap_t dm;
	int rc = compute_set(dev, &c, ent, prop, value, &dm, 1);
	if (rc != TUYA_OK)
		return rc;
	if (dm.n == 0)
		return tuya_device_fail(dev, TUYA_OK);
	rc = tuya_write_begin(dev);
	for (int k = 0; rc == TUYA_OK && k < dm.n; k++) {
		pv_t v = dm.v[k];
		switch (v.k) {
		case PV_BOOL:
			rc = tuya_write_bool(dev, dm.id[k], (int)v.i);
			break;
		case PV_INT:
			if (v.i < INT32_MIN || v.i > INT32_MAX) {
				tuya_sa_printf(&c.es->err, "dp %u: %lld does not fit 32 bits", dm.id[k], v.i);
				rc = TUYA_ERR_INVAL;
			} else {
				rc = tuya_write_int(dev, dm.id[k], (int32_t)v.i);
			}
			break;
		case PV_STR: {
			const char *s = keep(c.es, v.s, v.n);
			rc = tuya_write_str(dev, dm.id[k], s);
			break;
		}
		default:
			tuya_sa_printf(&c.es->err, "dp %u: no value to write", dm.id[k]);
			rc = TUYA_ERR_INVAL;
			break;
		}
	}
	if (rc != TUYA_OK) {
		tuya_write_abort(dev);
		return tuya_device_fail(dev, rc);
	}
	return tuya_write_commit(dev);
}

/* ---------------------------------------------------------------- */
/* for tests and for model.c (entity_internal.h)                     */
/* ---------------------------------------------------------------- */

int
tuya_entity_put(tuya_device_t *dev, unsigned id, const char *tagged)
{
	if (!dev || !tagged || id > 0xffff || tagged[0] == '\0' || tagged[1] != ':')
		return TUYA_ERR_INVAL;
	struct tuya_entity_state *es = state_of(dev);
	const char *t = tagged + 2;
	long long i;
	switch (tagged[0]) {
	case 'n': put(es, (uint16_t)id, NONE); break;
	case 'b': put(es, (uint16_t)id, pv_bool(strcmp(t, "1") == 0)); break;
	case 'i':
		if (parse_pyint(t, strlen(t), &i) != 0)
			return TUYA_ERR_INVAL;
		put(es, (uint16_t)id, pv_int(i));
		break;
	case 'f': put(es, (uint16_t)id, pv_float(tuya_strtod(t, NULL))); break;
	case 's': put(es, (uint16_t)id, pv_str(t, strlen(t))); break;
	case '-': {   /* forget it */
		slot_t *s = slot(es, (uint16_t)id, 0);
		if (s) {
			free(s->buf);
			*s = es->slots[--es->n];
		}
		break;
	}
	default: return TUYA_ERR_INVAL;
	}
	return TUYA_OK;
}

const char *
tuya_entity_get_tagged(tuya_device_t *dev, const char *ent, const char *prop)
{
	cx_t c;
	int row;
	if (locate(dev, &c, ent, prop, &row) != TUYA_OK)
		return NULL;
	pv_t v = get_value(&c, row);
	if (c.failed)
		return outs(&c, "E");
	tuya_sa_t t = { 0 };
	switch (v.k) {
	case PV_NONE: tuya_sa_cats(&t, "n:"); break;
	case PV_BOOL: tuya_sa_cats(&t, v.i ? "b:1" : "b:0"); break;
	case PV_INT: tuya_sa_printf(&t, "i:%lld", v.i); break;
	case PV_FLOAT: tuya_sa_cats(&t, "f:"); float_repr(v.f, &t); break;
	case PV_STR: tuya_sa_cats(&t, "s:"); tuya_sa_catb(&t, v.s, v.n); break;
	default: tuya_sa_cats(&t, "?:"); pv_append_str(v, &t); break;
	}
	const char *r = out(&c, t.s, t.len);
	free(t.s);
	return r;
}

void
tuya_entity_merge(tuya_device_t *dev)
{
	if (!dev)
		return;
	state_of(dev);
	merge(dev);
}

void
tuya_entity_forget(tuya_device_t *dev)
{
	struct tuya_entity_state *es = state_of(dev);
	for (size_t i = 0; i < es->n; i++)
		free(es->slots[i].buf);
	es->n = 0;
}

int
tuya_entity_state_type(tuya_device_t *dev, unsigned id)
{
	struct tuya_entity_state *es = tuya_device_link(dev)->es;
	const slot_t *s = es ? slot(es, (uint16_t)id, 0) : NULL;
	if (!s)
		return -1;
	switch (s->v.k) {
	case PV_BOOL: return TUYA_VAL_BOOL;
	case PV_INT: return TUYA_VAL_INT;
	case PV_FLOAT: return TUYA_VAL_INT;   /* a number */
	case PV_STR: return TUYA_VAL_STR;
	}
	return TUYA_VAL_NONE;
}

const char *
tuya_entity_state_str(tuya_device_t *dev, unsigned id)
{
	struct tuya_entity_state *es = tuya_device_link(dev)->es;
	const slot_t *s = es ? slot(es, (uint16_t)id, 0) : NULL;
	return s && s->v.k == PV_STR ? s->v.s : NULL;
}

int
tuya_entity_state_ids(tuya_device_t *dev, unsigned *ids, int cap)
{
	struct tuya_entity_state *es = tuya_device_link(dev)->es;
	int n = 0;
	for (size_t i = 0; es && i < es->n; i++)
		if (n < cap)
			ids[n++] = es->slots[i].id;
	return n;
}
