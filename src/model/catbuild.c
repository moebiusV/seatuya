/*
 * catbuild.c -- a model of seatuya-device(5) made into the tables of
 * seatuya_catalog.h: see catbuild.h.  It was gencat's own until step E
 * of the device-database plan, and must give the same bytes: the order
 * in which strings are interned decides every offset.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "catbuild.h"
#include "devfile.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- */
/* the per-device string pool: offset 0 is the empty string          */
/* ---------------------------------------------------------------- */

typedef struct {
	tuya_sa_t blob;            /* the strings, each ended by NUL */
	size_t *offs;         /* offsets of the distinct strings */
	size_t n, cap;
} pool_t;

static void
pool_reset(pool_t *p)
{
	p->blob.len = 0;
	tuya_sa_catc(&p->blob, '\0');
	p->n = 0;
}

static size_t
pool_add(pool_t *p, const char *s, size_t len)
{
	for (size_t i = 0; i < p->n; i++) {
		size_t o = p->offs[i];
		size_t end = i + 1 < p->n ? p->offs[i + 1] : p->blob.len;
		if (end - o - 1 == len && memcmp(p->blob.s + o, s, len) == 0)
			return o;
	}
	if (p->n == p->cap) {
		p->cap = p->cap ? p->cap * 2 : 64;
		p->offs = tuya_xrealloc(p->offs, p->cap * sizeof *p->offs);
	}
	size_t o = p->blob.len;
	p->offs[p->n++] = o;
	tuya_sa_catb(&p->blob, s, len);
	tuya_sa_catc(&p->blob, '\0');
	return o;
}

static size_t
intern_s(pool_t *p, const char *s)
{
	return *s ? pool_add(p, s, strlen(s)) : 0;
}

/* stem -> a C identifier: [^A-Za-z0-9_] -> _, and _ before a digit */
char *
tuya_cat_symbol(const char *s)
{
	tuya_sa_t t = { 0 };
	if (isdigit((unsigned char)s[0]))
		tuya_sa_catc(&t, '_');
	for (; *s; s++)
		tuya_sa_catc(&t, isalnum((unsigned char)*s) && (unsigned char)*s < 128 ? *s : '_');
	if (!t.s)
		tuya_sa_cats(&t, "");
	return t.s;
}

/*
 * Home Assistant's slugify (homeassistant.util.slugify, python-slugify with
 * "_" as the separator) for ASCII text: lower case; apostrophes dropped;
 * a comma between two digits dropped; every run of characters outside
 * [-a-z0-9] one separator, and "-" a separator too; separators at the ends
 * dropped; "unknown" when nothing is left.  Text that is not ASCII, or
 * holds an HTML entity, would need python-slugify's transliteration: it is
 * refused, so a slug can never come out different from tuya-local's.
 */
static int
slugify(const char *s, size_t n, tuya_sa_t *out, tuya_sa_t *err)
{
	tuya_sa_t t = { 0 };
	for (size_t i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];
		if (c >= 128 || (c == '&' && memchr(s + i, ';', n - i))) {
			err->len = 0;
			tuya_sa_printf(err, "\"%.*s\": not ASCII, or an HTML entity: the slug would"
			    " need transliteration", (int)n, s);
			free(t.s);
			return -1;
		}
		if (c == '\'')
			continue;
		if (c == ',' && i > 0 && i + 1 < n && isdigit((unsigned char)s[i - 1])
		    && isdigit((unsigned char)s[i + 1]))
			continue;
		c = (unsigned char)tolower(c);
		if (isdigit(c) || (c >= 'a' && c <= 'z')) {
			tuya_sa_catc(&t, (char)c);
		} else if (t.len && t.s[t.len - 1] != '_') {
			tuya_sa_catc(&t, '_');
		}
	}
	while (t.len && t.s[t.len - 1] == '_')
		t.len--;
	if (t.len == 0)
		tuya_sa_cats(out, "unknown");
	else
		tuya_sa_catb(out, t.s, t.len);
	free(t.s);
	return 0;
}

void
tuya_catrows_free(tuya_catrows_t *dev)
{
	free(dev->stem);
	free(dev->csym);
	free(dev->category);
	free(dev->blob.s);
	free(dev->maps);
	free(dev->dps);
	free(dev->ents);
	free(dev->vals);
	free(dev->fmts);
	free(dev->prods);
}

/* ---------------------------------------------------------------- */
/* one device from seatuya's database (db/, seatuya-device(5))       */
/* ---------------------------------------------------------------- */

/*
 * A device's tables from its model and the amends of its stem.  The
 * order in which strings are interned decides the pool's bytes and every
 * offset: it is the order the YAML generator had (research/2026-12-03-db),
 * and changing it changes every catalogue file.
 */

/* a value's string: 0 for nothing, null, true or "" */
static size_t
intern_v(pool_t *p, const tuya_dval_t *v)
{
	if (v->k == V_NONE || v->k == V_NULL || v->k == V_TRUE || !v->text || !*v->text)
		return 0;
	return pool_add(p, v->text, strlen(v->text));
}

static size_t
intern_t(pool_t *p, const char *s)
{
	return s ? intern_s(p, s) : 0;
}

static void
db_raw(pool_t *p, const tuya_dval_t *v, long long *s, long long *i, long long *flags)
{
	*flags = 0;
	if (tuya_dval_int_like(v))
		*flags |= 1;
	else if (v->k == V_NONE || v->k == V_NULL)
		*flags |= 4;
	*s = tuya_dval_int_like(v) ? 0 : (long long)intern_v(p, v);
	*i = tuya_dval_num(v);
}

/* a value's kind, as tuya-local has it (enum tuya_cat_kind); GIVEN: the
   statement was there (raw null and no raw differ) */
static long long
kind(const tuya_dval_t *v, int given)
{
	switch (v->k) {
	case V_NONE: return given ? TUYA_K_NULL : TUYA_K_NONE;
	case V_NULL: return TUYA_K_NULL;
	case V_FALSE: return TUYA_K_FALSE;
	case V_TRUE: return TUYA_K_TRUE;
	case V_INT: case V_BIG: return TUYA_K_INT;
	case V_FLOAT: return TUYA_K_FLOAT;
	case V_STR: return TUYA_K_STR;
	}
	return TUYA_K_NONE;
}

/* the text of a number or a string as written; 0 for the others */
static long long
text_of(pool_t *p, const tuya_dval_t *v)
{
	if ((v->k == V_INT || v->k == V_BIG || v->k == V_FLOAT || v->k == V_STR) && v->text)
		return (long long)intern_s(p, v->text);
	return 0;
}

static size_t
db_map(tuya_catrows_t *dev, pool_t *p, const tuya_dmap_t *m, long long parent, int is_cond)
{
	long long flags = 0;
	size_t idx = dev->nmaps;
	tuya_maprow_t r;
	memset(&r, 0, sizeof r);

	if (m->is_list) {
		flags |= 1 << 7;
		r.f[12] = (long long)dev->nvals;
		for (size_t k = 0; k < m->nlist; k++) {
			tuya_valrow_t vr;
			db_raw(p, &m->list[k], &vr.f[0], &vr.f[1], &vr.f[2]);
			vr.f[3] = kind(&m->list[k], 1);
			vr.f[4] = text_of(p, &m->list[k]);
			dev->vals = tuya_grow(dev->vals, &dev->capvals, dev->nvals, sizeof *dev->vals);
			dev->vals[dev->nvals++] = vr;
		}
		r.f[13] = (long long)m->nlist;
	} else {
		long long rf;
		if (tuya_dval_int_like(&m->raw))
			flags |= 1;
		if (m->has_raw && (m->raw.k == V_NONE || m->raw.k == V_NULL))
			flags |= 4;
		db_raw(p, &m->raw, &r.f[0], &r.f[2], &rf);
	}
	if (tuya_dval_int_like(&m->value))
		flags |= 2;
	if (tuya_dval_present(&m->scale))
		flags |= 8;
	if (tuya_dval_present(&m->step))
		flags |= 16;
	if (m->invert)
		flags |= 32;
	if (m->redirect)
		flags |= 64;
	if (m->invalid)
		flags |= 1 << 8;
	if (m->hidden)
		flags |= 1 << 9;
	if (m->deflt)
		flags |= 1 << 10;
	if (m->has_range) {
		flags |= 1 << 11;
		r.f[14] = tuya_dval_num(&m->rmin);
		r.f[15] = tuya_dval_num(&m->rmax);
	}
	if (m->has_trange) {
		flags |= 1 << 12;
		r.f[16] = tuya_dval_num(&m->tmin);
		r.f[17] = tuya_dval_num(&m->tmax);
	}
	r.f[1] = tuya_dval_int_like(&m->value) ? 0 : (long long)intern_v(p, &m->value);
	r.f[3] = tuya_dval_num(&m->value);
	r.f[4] = tuya_dval_num(&m->scale);
	r.f[5] = tuya_dval_num(&m->step);
	r.f[6] = parent;
	r.f[7] = (long long)intern_t(p, m->redirect);
	r.f[8] = flags;
	r.f[9] = (long long)intern_t(p, m->constraint);
	r.f[10] = (long long)intern_t(p, m->available);
	r.f[11] = (long long)intern_t(p, m->mirror);
	if (is_cond)
		r.f[8] |= TUYA_MAPF_CONDITION;
	/* the same, exactly */
	r.f[18] = m->is_list ? TUYA_K_NONE : kind(&m->raw, m->has_raw);
	r.f[19] = m->value.k == V_NONE ? TUYA_K_NONE : kind(&m->value, 1);
	r.f[20] = m->is_list ? 0 : text_of(p, &m->raw);
	r.f[21] = text_of(p, &m->value);
	r.f[22] = text_of(p, &m->scale);
	r.f[23] = text_of(p, &m->step);
	if (m->has_range) {
		r.f[24] = text_of(p, &m->rmin);
		r.f[25] = text_of(p, &m->rmax);
	}
	if (m->has_trange) {
		r.f[26] = text_of(p, &m->tmin);
		r.f[27] = text_of(p, &m->tmax);
	}
	dev->maps = tuya_grow(dev->maps, &dev->capmaps, dev->nmaps, sizeof *dev->maps);
	dev->maps[dev->nmaps++] = r;

	for (size_t i = 0; i < m->nconds; i++)
		db_map(dev, p, &m->conds[i], (long long)idx, 1);
	for (size_t i = 0; i < m->nmaps; i++)
		db_map(dev, p, &m->maps[i], (long long)idx, 0);
	return idx;
}

/*
 * tuya-local's id for an entity (helpers/device_config.py, config_id, and
 * unique_id, which slugifies it once more): KIND_slug(name); else
 * KIND_translation_key with each placeholder's name replaced, wherever it
 * occurs, by the slug of its value (or "_value" added when the name does
 * not occur, "None" for an empty value); else KIND_class; else KIND.
 */
static int
db_entity_key(const tuya_dent_t *e, const char *kind, tuya_sa_t *out, tuya_sa_t *err)
{
	tuya_sa_t id = { 0 };
	tuya_sa_cats(&id, "");
	if (e->name && *e->name) {
		tuya_sa_printf(&id, "%s_", kind);
		if (slugify(e->name, strlen(e->name), &id, err) != 0) {
			free(id.s);
			return -1;
		}
	} else if (e->tkey && *e->tkey) {
		tuya_sa_printf(&id, "%s_%s", kind, e->tkey);
		for (size_t i = 0; i < e->nph; i++) {
			const char *key = e->phk[i], *val = e->phv[i];
			if (*key && strstr(id.s, key)) {
				tuya_sa_t slug = { 0 }, next = { 0 };
				if (slugify(val, strlen(val), &slug, err) != 0) {
					free(slug.s);
					free(id.s);
					return -1;
				}
				for (const char *q = id.s; *q;) {
					const char *hit = strstr(q, key);
					if (!hit) {
						tuya_sa_cats(&next, q);
						break;
					}
					tuya_sa_catb(&next, q, (size_t)(hit - q));
					tuya_sa_catb(&next, slug.s, slug.len);
					q = hit + strlen(key);
				}
				id.len = 0;
				tuya_sa_catb(&id, next.s ? next.s : "", next.len);
				free(slug.s);
				free(next.s);
			} else {
				tuya_sa_printf(&id, "_%s", *val ? val : "None");
			}
		}
	} else if (e->class_ && *e->class_) {
		tuya_sa_printf(&id, "%s_%s", kind, e->class_);
	} else {
		tuya_sa_cats(&id, kind);
	}
	out->len = 0;
	int r = slugify(id.s, id.len, out, err);
	free(id.s);
	return r;
}

/*
 * The fields the records hold as integers only: a float there would be
 * cut to its integer part, so it is refused.  (The numbers of a map are
 * kept exactly; see tuya_cat_map_t.)
 */
static int
integers_only(const tuya_dmodel_t *mo, tuya_sa_t *err)
{
	for (size_t ei = 0; ei < mo->nents; ei++)
		for (size_t di = 0; di < mo->ents[ei].ndps; di++) {
			const tuya_ddp_t *dp = &mo->ents[ei].dps[di];
			const tuya_dval_t *v[] = { &dp->id, &dp->min, &dp->max, &dp->bytes,
				&dp->precision };
			int bad = 0;
			for (size_t k = 0; k < sizeof v / sizeof v[0]; k++)
				bad |= v[k]->k == V_FLOAT || v[k]->k == V_BIG;
			for (size_t f = 0; f < dp->nfields; f++) {
				const tuya_dfield_t *fd = &dp->fields[f];
				bad |= fd->bytes.k == V_FLOAT || fd->min.k == V_FLOAT
				    || fd->max.k == V_FLOAT || fd->bytes.k == V_BIG
				    || fd->min.k == V_BIG || fd->max.k == V_BIG;
			}
			if (bad) {
				err->len = 0;
				tuya_sa_printf(err, "dp %s: its id, range, bytes, precision and fields"
				    " must be integers that fit in 32 bits", dp->name);
				return -1;
			}
		}
	return 0;
}

int
tuya_catrows_build(tuya_catrows_t *dev, const tuya_dmodel_t *mo, const tuya_damend_t *am,
    size_t nam, tuya_sa_t *err)
{
	pool_t p = { 0 };
	tuya_sa_t t = { 0 };
	int rc = 0;

	memset(dev, 0, sizeof *dev);
	if (mo->nents == 0)
		return -1;
	if (integers_only(mo, err) != 0)
		return -2;
	dev->stem = tuya_xstrdup(mo->stem);
	dev->csym = tuya_cat_symbol(dev->stem);

	char **keys = tuya_xrealloc(NULL, (mo->nents + 1) * sizeof *keys);
	memset(keys, 0, (mo->nents + 1) * sizeof *keys);
	pool_reset(&p);
	for (size_t ei = 0; ei < mo->nents; ei++) {
		const tuya_dent_t *e = &mo->ents[ei];
		size_t d0 = dev->ndps;
		for (size_t di = 0; di < e->ndps; di++) {
			const tuya_ddp_t *dp = &e->dps[di];
			size_t m0 = dev->nmaps;
			for (size_t mi = 0; mi < dp->nmaps; mi++)
				db_map(dev, &p, &dp->maps[mi], 65535, 0);
			/* the amends' maps for this dp (same id and name) */
			for (size_t a = 0; a < nam; a++)
				for (size_t k = 0; k < am[a].ndps; k++) {
					const tuya_damend_dp_t *x = &am[a].dps[k];
					if (tuya_dval_num(&x->id) != tuya_dval_num(&dp->id) || strcmp(x->name, dp->name))
						continue;
					for (size_t mi = 0; mi < x->nmaps; mi++)
						db_map(dev, &p, &x->maps[mi], 65535, 0);
				}
			size_t f0 = dev->nfmts;
			for (size_t fi = 0; fi < dp->nfields; fi++) {
				const tuya_dfield_t *f = &dp->fields[fi];
				tuya_fmtrow_t row;
				row.f[0] = (long long)intern_t(&p, f->name);
				row.f[1] = tuya_dval_num(&f->bytes);
				row.f[2] = f->has_range;
				row.f[3] = f->has_range ? tuya_dval_num(&f->min) : 0;
				row.f[4] = f->has_range ? tuya_dval_num(&f->max) : 0;
				dev->fmts = tuya_grow(dev->fmts, &dev->capfmts, dev->nfmts, sizeof *dev->fmts);
				dev->fmts[dev->nfmts++] = row;
			}
			long long fl = (dp->flags & DP_OPTIONAL ? 1 : 0)
			    + (dp->flags & DP_HIDDEN ? 2 : 0)
			    + (dp->flags & DP_READONLY ? 4 : 0)
			    /* 8, TUYA_DPF_PERSIST: never set (see NEWS: tuya-local writes only persist: false) */
			    + (dp->flags & DP_SENSITIVE ? 16 : 0)
			    + (dp->flags & DP_FORCE ? 32 : 0)
			    + (dp->has_range ? 64 : 0)
			    + (dp->has_mask ? 128 : 0)
			    + (dp->little ? 256 : 0)
			    + (dp->nfields ? 512 : 0)
			    + (tuya_dval_present(&dp->precision) ? 1024 : 0)
			    + (dp->mask_signed ? 2048 : 0);
			tuya_dprow_t row;
			row.f[0] = tuya_dval_num(&dp->id);
			row.f[1] = dp->type;
			row.f[2] = fl;
			row.f[3] = (long long)intern_t(&p, dp->name);
			row.f[4] = (long long)intern_t(&p, dp->unit);
			row.f[5] = (long long)intern_t(&p, dp->class_);
			row.f[6] = dp->has_range ? tuya_dval_num(&dp->min) : 0;
			row.f[7] = dp->has_range ? tuya_dval_num(&dp->max) : 0;
			row.f[8] = (long long)m0;
			row.f[9] = (long long)(dev->nmaps - m0);
			row.f[10] = (long long)intern_t(&p, dp->mask);
			row.f[11] = dev->nfmts > f0 ? (long long)f0 + 1 : 0;
			row.f[12] = tuya_dval_present(&dp->bytes) ? tuya_dval_num(&dp->bytes) : 0;
			row.f[13] = tuya_dval_num(&dp->precision);
			row.f[14] = (long long)(dev->nfmts - f0);
			dev->dps = tuya_grow(dev->dps, &dev->capdps, dev->ndps, sizeof *dev->dps);
			dev->dps[dev->ndps++] = row;
		}
		const char *ks = e->kind ? e->kind : "unknown";
		tuya_sa_t key = { 0 };
		if (db_entity_key(e, ks, &key, err) != 0) {
			free(key.s);
			rc = -2;
			goto out_keys;
		}
		for (size_t q = 0; q < ei; q++)
			if (strcmp(keys[q], key.s) == 0) {
				err->len = 0;
				tuya_sa_printf(err, "two entities have the key %s", key.s);
				free(key.s);
				rc = -2;
				goto out_keys;
			}
		keys[ei] = key.s;

		long long ef = 0;
		if (e->hidden == ENT_HIDDEN)
			ef |= 1;
		else if (e->hidden == ENT_UNAVAILABLE)
			ef |= 2;
		if (e->deprecated)
			ef |= 4;
		if (e->mode == MODE_BOX)
			ef |= 8;
		else if (e->mode == MODE_SLIDER)
			ef |= 16;
		t.len = 0;
		tuya_sa_cats(&t, "");
		for (size_t k = 0; k < e->nph; k++)
			tuya_sa_printf(&t, "%s%s=%s", t.len ? "\n" : "", e->phk[k], e->phv[k]);
		tuya_entrow_t er;
		er.f[0] = (long long)intern_s(&p, ks);
		er.f[1] = (long long)intern_t(&p, e->name);
		er.f[2] = (long long)intern_t(&p, e->class_);
		er.f[3] = (long long)intern_t(&p, e->category);
		er.f[4] = (long long)d0;
		er.f[5] = (long long)(dev->ndps - d0);
		er.f[6] = (long long)intern_s(&p, key.s);
		er.f[7] = (long long)intern_t(&p, e->tkey);
		er.f[8] = (long long)intern_t(&p, e->tonly);
		er.f[9] = (long long)intern_s(&p, t.s);
		er.f[10] = (long long)intern_t(&p, e->depr);
		er.f[11] = ef;
		dev->ents = tuya_grow(dev->ents, &dev->capents, dev->nents, sizeof *dev->ents);
		dev->ents[dev->nents++] = er;
	}
out_keys:
	for (size_t q = 0; q < mo->nents; q++)
		free(keys[q]);
	free(keys);
	if (rc != 0) {
		free(t.s);
		free(p.blob.s);
		free(p.offs);
		return rc;
	}

	for (size_t i = 0; i < mo->nprods; i++) {
		const tuya_dprod_t *pr = &mo->prods[i];
		if (!pr->id || !*pr->id)
			continue;
		tuya_prodrow_t row;
		row.f[0] = (long long)intern_t(&p, pr->id);
		row.f[1] = (long long)intern_t(&p, pr->manufacturer);
		row.f[2] = (long long)intern_t(&p, pr->model);
		row.f[3] = (long long)intern_t(&p, pr->model_id);
		dev->prods = tuya_grow(dev->prods, &dev->capprods, dev->nprods, sizeof *dev->prods);
		dev->prods[dev->nprods++] = row;
	}
	dev->name_off = mo->name ? intern_s(&p, mo->name) : intern_s(&p, dev->stem);
	dev->legacy_off = intern_t(&p, mo->legacy);
	dev->category = tuya_xstrdup(mo->ents[0].kind ? mo->ents[0].kind : "other");
	tuya_sa_catb(&dev->blob, p.blob.s, p.blob.len);
	free(t.s);
	free(p.blob.s);
	free(p.offs);
	return 0;
}


/* ---------------------------------------------------------------- */
/* the rows as a model in memory                                     */
/* ---------------------------------------------------------------- */

/*
 * Each record's fields, in order, as the kind of integer each is: the
 * conversion an initializer would get, checked instead of truncated.
 */
enum { U8, U16, I16, I32 };
static const unsigned char MAP_K[TUYA_MAPW] = { U16, U16, I32, I32, I16, I16, U16, U16, U16,
	U16, U16, U16, U16, U16, I32, I32, I32, I32, U8, U8, U16, U16, U16, U16, U16, U16, U16,
	U16 };
static const unsigned char DP_K[TUYA_DPW] = { U16, U8, U16, U16, U16, U16, I32, I32, U16, U16,
	U16, U16, U8, U8, U16 };
static const unsigned char ENT_K[TUYA_ENTW] = { U16, U16, U16, U16, U16, U16, U16, U16, U16,
	U16, U16, U16 };
static const unsigned char VAL_K[TUYA_VALW] = { U16, I32, U16, U8, U16 };
static const unsigned char FMT_K[TUYA_FMTW] = { U16, U8, U8, I32, I32 };
static const unsigned char PROD_K[TUYA_PRODW] = { U16, U16, U16, U16 };

static int
fits(const long long *f, const unsigned char *k, size_t n, const char *what, size_t row,
    tuya_sa_t *err)
{
	static const long long lo[] = { 0, 0, INT16_MIN, INT32_MIN };
	static const long long hi[] = { UINT8_MAX, UINT16_MAX, INT16_MAX, INT32_MAX };
	for (size_t i = 0; i < n; i++)
		if (f[i] < lo[k[i]] || f[i] > hi[k[i]]) {
			err->len = 0;
			tuya_sa_printf(err, "%s %zu, field %zu: %lld does not fit", what, row, i, f[i]);
			return 0;
		}
	return 1;
}

static void *
alloc0(size_t n, size_t size)
{
	void *p = tuya_xrealloc(NULL, n * size);
	memset(p, 0, n ? n * size : 1);
	return p;
}

tuya_cat_device_t *
tuya_catrows_device(const tuya_catrows_t *r, tuya_sa_t *err)
{
	if (r->blob.len > (size_t)UINT16_MAX + 1 || r->nmaps > UINT16_MAX || r->ndps > UINT16_MAX
	    || r->nents > UINT16_MAX || r->nvals > UINT16_MAX || r->nfmts > UINT16_MAX
	    || r->nprods > UINT16_MAX) {
		err->len = 0;
		tuya_sa_printf(err, "%s: too big for the catalogue (strings %zu bytes, %zu maps)",
		    r->stem, r->blob.len, r->nmaps);
		return NULL;
	}
	for (size_t i = 0; i < r->nmaps; i++)
		if (!fits(r->maps[i].f, MAP_K, TUYA_MAPW, "map", i, err))
			return NULL;
	for (size_t i = 0; i < r->ndps; i++)
		if (!fits(r->dps[i].f, DP_K, TUYA_DPW, "dp", i, err))
			return NULL;
	for (size_t i = 0; i < r->nents; i++)
		if (!fits(r->ents[i].f, ENT_K, TUYA_ENTW, "entity", i, err))
			return NULL;
	for (size_t i = 0; i < r->nvals; i++)
		if (!fits(r->vals[i].f, VAL_K, TUYA_VALW, "value", i, err))
			return NULL;
	for (size_t i = 0; i < r->nfmts; i++)
		if (!fits(r->fmts[i].f, FMT_K, TUYA_FMTW, "field", i, err))
			return NULL;
	for (size_t i = 0; i < r->nprods; i++)
		if (!fits(r->prods[i].f, PROD_K, TUYA_PRODW, "product", i, err))
			return NULL;

	tuya_cat_map_t *maps = alloc0(r->nmaps, sizeof *maps);
	for (size_t i = 0; i < r->nmaps; i++) {
		const long long *f = r->maps[i].f;
		maps[i] = (tuya_cat_map_t){ (tuya_off_t)f[0], (tuya_off_t)f[1], (int32_t)f[2],
			(int32_t)f[3], (int16_t)f[4], (int16_t)f[5], (uint16_t)f[6], (tuya_off_t)f[7],
			(uint16_t)f[8], (tuya_off_t)f[9], (tuya_off_t)f[10], (tuya_off_t)f[11],
			(uint16_t)f[12], (uint16_t)f[13], (int32_t)f[14], (int32_t)f[15],
			(int32_t)f[16], (int32_t)f[17], (uint8_t)f[18], (uint8_t)f[19],
			(tuya_off_t)f[20], (tuya_off_t)f[21], (tuya_off_t)f[22], (tuya_off_t)f[23],
			(tuya_off_t)f[24], (tuya_off_t)f[25], (tuya_off_t)f[26], (tuya_off_t)f[27] };
	}
	tuya_cat_dp_t *dps = alloc0(r->ndps, sizeof *dps);
	for (size_t i = 0; i < r->ndps; i++) {
		const long long *f = r->dps[i].f;
		dps[i] = (tuya_cat_dp_t){ (uint16_t)f[0], (uint8_t)f[1], (uint16_t)f[2],
			(tuya_off_t)f[3], (tuya_off_t)f[4], (tuya_off_t)f[5], (int32_t)f[6],
			(int32_t)f[7], (uint16_t)f[8], (uint16_t)f[9], (tuya_off_t)f[10],
			(uint16_t)f[11], (uint8_t)f[12], (uint8_t)f[13], (uint16_t)f[14] };
	}
	tuya_cat_ent_t *ents = alloc0(r->nents, sizeof *ents);
	for (size_t i = 0; i < r->nents; i++) {
		const long long *f = r->ents[i].f;
		ents[i] = (tuya_cat_ent_t){ (tuya_off_t)f[0], (tuya_off_t)f[1], (tuya_off_t)f[2],
			(tuya_off_t)f[3], (uint16_t)f[4], (uint16_t)f[5], (tuya_off_t)f[6],
			(tuya_off_t)f[7], (tuya_off_t)f[8], (tuya_off_t)f[9], (tuya_off_t)f[10],
			(uint16_t)f[11] };
	}
	tuya_cat_val_t *vals = alloc0(r->nvals, sizeof *vals);
	for (size_t i = 0; i < r->nvals; i++) {
		const long long *f = r->vals[i].f;
		vals[i] = (tuya_cat_val_t){ (tuya_off_t)f[0], (int32_t)f[1], (uint16_t)f[2],
			(uint8_t)f[3], (tuya_off_t)f[4] };
	}
	tuya_cat_fmt_t *fmts = alloc0(r->nfmts, sizeof *fmts);
	for (size_t i = 0; i < r->nfmts; i++) {
		const long long *f = r->fmts[i].f;
		fmts[i] = (tuya_cat_fmt_t){ (tuya_off_t)f[0], (uint8_t)f[1], (uint8_t)f[2],
			(int32_t)f[3], (int32_t)f[4] };
	}
	tuya_cat_product_t *prods = alloc0(r->nprods, sizeof *prods);
	tuya_off_t *pids = alloc0(r->nprods + 1, sizeof *pids);
	for (size_t i = 0; i < r->nprods; i++) {
		const long long *f = r->prods[i].f;
		prods[i] = (tuya_cat_product_t){ (tuya_off_t)f[0], (tuya_off_t)f[1],
			(tuya_off_t)f[2], (tuya_off_t)f[3] };
		pids[i] = (tuya_off_t)f[0];
	}
	char *strings = tuya_xrealloc(NULL, r->blob.len + 1);
	memcpy(strings, r->blob.s, r->blob.len);
	strings[r->blob.len] = '\0';

	tuya_cat_device_t *d = alloc0(1, sizeof *d);
	*d = (tuya_cat_device_t){
		.config = tuya_xstrdup(r->stem), .strings = strings,
		.name = strings + r->name_off,
		.ents = ents, .dps = r->ndps ? dps : NULL, .maps = r->nmaps ? maps : NULL,
		.products = pids,
		.n_ents = (uint16_t)r->nents, .n_dps = (uint16_t)r->ndps,
		.n_maps = (uint16_t)r->nmaps, .quirk = NULL,
		.vals = r->nvals ? vals : NULL, .fmts = r->nfmts ? fmts : NULL,
		.prodinfo = r->nprods ? prods : NULL,
		.n_vals = (uint16_t)r->nvals, .n_fmts = (uint16_t)r->nfmts,
		.n_prods = (uint16_t)r->nprods, .legacy_type = (tuya_off_t)r->legacy_off,
	};
	/* the arrays left out above (none of their kind) still go */
	if (!r->ndps)
		free(dps);
	if (!r->nmaps)
		free(maps);
	if (!r->nvals)
		free(vals);
	if (!r->nfmts)
		free(fmts);
	if (!r->nprods)
		free(prods);
	return d;
}

void
tuya_cat_device_free(tuya_cat_device_t *d)
{
	if (!d)
		return;
	/* every part was allocated by tuya_catrows_device: the const is the
	   catalogue's promise to its readers, not to this */
	free((void *)d->config);
	free((void *)d->strings);
	free((void *)d->ents);
	free((void *)d->dps);
	free((void *)d->maps);
	free((void *)d->products);
	free((void *)d->vals);
	free((void *)d->fmts);
	free((void *)d->prodinfo);
	free(d);
}
