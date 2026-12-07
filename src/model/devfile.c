/*
 * devfile.c -- read seatuya-device(5) files.  See devfile.h.
 *
 * The generated parser (device_parse.c, included below; it is compiled
 * with -Dparse_text=tuya_device_parse_text so that a program may hold other
 * hbnf parsers too) checks the syntax and writes a tape: each keyword as
 * a T_KW word holding its code (device_kw.h), each argument as its kind
 * and the offset of its text, each { } block and [ ] list as an opener
 * that links to the word after its end.  This file walks the tape and
 * checks what the grammar cannot: that a statement is not given twice
 * where it holds one thing, that an amend's dp names a dp, and so on.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "devfile.h"
#include "device_parse.c"

#include <ctype.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	const char *path, *in;
	size_t t, end;        /* the word read next, and the end of this block */
	size_t at;            /* the offset of the last text read, for messages */
	tuya_sa_t *err;
	jmp_buf fail;
} rd_t;

static void
rd_fail(rd_t *r, const char *msg, const char *arg)
{
	size_t line = 1, col = 1;
	for (size_t i = 0; i < r->at && r->in[i]; i++)
		if (r->in[i] == '\n') {
			line++;
			col = 1;
		} else {
			col++;
		}
	r->err->len = 0;
	tuya_sa_printf(r->err, "%s:%zu:%zu: ", r->path, line, col);
	tuya_sa_printf(r->err, msg, arg ? arg : "");
	longjmp(r->fail, 1);
}

static unsigned
tag_at(const rd_t *r)
{
	return r->t < r->end ? (unsigned)(tape[r->t] >> 56) : 0;
}

static unsigned
kw_at(const rd_t *r)
{
	return tag_at(r) == T_KW ? (unsigned)(tape[r->t] & 0xFFFF) : K_NONE;
}

static unsigned
take_kw(rd_t *r)
{
	unsigned k = kw_at(r);
	if (k == K_NONE)
		rd_fail(r, "a statement was expected%s", NULL);
	r->t++;
	return k;
}

/* the raw text of an argument, and its tag */
static const char *
take_raw(rd_t *r, unsigned *tag, size_t *n)
{
	uint64_t w = tape[r->t++];
	*tag = (unsigned)(w >> 56);
	*n = (size_t)(w >> 40 & 0xFFFF);
	if (*n == TAPE_LONG)
		*n = (size_t)tape[r->t++];
	r->at = (size_t)(w & ((1ull << 40) - 1));
	return r->in + r->at;
}

static char *
unquote(rd_t *r, const char *s, size_t n)
{
	tuya_sa_t a = { 0 };
	tuya_sa_cats(&a, "");
	for (size_t i = 1; i + 1 < n; i++) {
		if (s[i] != '\\') {
			tuya_sa_catc(&a, s[i]);
			continue;
		}
		char c = s[++i];
		switch (c) {
		case 'n': tuya_sa_catc(&a, '\n'); break;
		case 't': tuya_sa_catc(&a, '\t'); break;
		case 'r': tuya_sa_catc(&a, '\r'); break;
		case 'x': {
			char h[3] = { s[i + 1], s[i + 2], 0 };
			int v = (int)strtol(h, NULL, 16);
			if (v == 0) {
				tuya_sa_free(&a);
				rd_fail(r, "\\x00 is not allowed in a string%s", NULL);
			}
			tuya_sa_catc(&a, (char)v);
			i += 2;
			break;
		}
		default: tuya_sa_catc(&a, c);
		}
	}
	return a.s;
}

static char *
take_text(rd_t *r)
{
	unsigned tag;
	size_t n;
	if (tag_at(r) != T_WORD && tag_at(r) != T_STR)
		rd_fail(r, "a word or a string was expected%s", NULL);
	const char *s = take_raw(r, &tag, &n);
	return tag == T_STR ? unquote(r, s, n) : tuya_xstrndup(s, n);
}

static tuya_dval_t
take_num(rd_t *r)
{
	unsigned tag;
	size_t n;
	if (tag_at(r) != T_NUM)
		rd_fail(r, "a number was expected%s", NULL);
	const char *s = take_raw(r, &tag, &n);
	return tuya_dval_number(s, n);
}

static tuya_dval_t
take_val(rd_t *r)
{
	tuya_dval_t v = { V_NONE, NULL, 0, 0 };
	switch (tag_at(r)) {
	case T_NUM: return take_num(r);
	case T_STR: {
		unsigned tag;
		size_t n;
		const char *s = take_raw(r, &tag, &n);
		v.k = V_STR;
		v.text = unquote(r, s, n);
		return v;
	}
	case T_TRUE: v.k = V_TRUE; break;
	case T_FALSE: v.k = V_FALSE; break;
	case T_NULL: v.k = V_NULL; break;
	default: rd_fail(r, "a value was expected%s", NULL);
	}
	r->t++;
	return v;
}

/* enter a { } block or [ ] list: the end of the one around it */
static size_t
enter(rd_t *r, unsigned tag)
{
	size_t outer = r->end;
	if (tag_at(r) != tag)
		rd_fail(r, "a block was expected%s", NULL);
	r->end = (size_t)(tape[r->t] & ((1ull << 40) - 1));
	r->t++;
	return outer;
}

static void
leave(rd_t *r, size_t outer)
{
	r->t = r->end;
	r->end = outer;
}

static void
once(rd_t *r, int given, const char *what)
{
	if (given)
		rd_fail(r, "%s is given twice", what);
}

static void
set_text(rd_t *r, char **dst, const char *what)
{
	once(r, *dst != NULL, what);
	*dst = take_text(r);
}

static void
set_num(rd_t *r, tuya_dval_t *dst, const char *what)
{
	once(r, dst->k != V_NONE, what);
	*dst = take_num(r);
}

static void
set_flag(rd_t *r, int *dst, const char *what)
{
	once(r, *dst, what);
	*dst = 1;
}

/* the inside of a map or condition block */
static void
read_map(rd_t *r, tuya_dmap_t *m)
{
	size_t outer = enter(r, T_BLK);
	while (r->t < r->end) {
		unsigned k = take_kw(r);
		switch (k) {
		case K_RAW:
			once(r, m->has_raw, "raw");
			m->has_raw = 1;
			if (tag_at(r) == T_LIST) {
				size_t o = enter(r, T_LIST);
				m->is_list = 1;
				while (r->t < r->end) {
					m->list = tuya_grow(m->list, &m->caplist, m->nlist, sizeof *m->list);
					m->list[m->nlist++] = take_val(r);
				}
				leave(r, o);
			} else {
				m->raw = take_val(r);
			}
			break;
		case K_VALUE:
			once(r, m->value.k != V_NONE, "value");
			m->value = take_val(r);
			break;
		case K_SCALE: set_num(r, &m->scale, "scale"); break;
		case K_STEP: set_num(r, &m->step, "step"); break;
		case K_INVERT: set_flag(r, &m->invert, "invert"); break;
		case K_REDIRECT: set_text(r, &m->redirect, "redirect"); break;
		case K_INVALID: set_flag(r, &m->invalid, "invalid"); break;
		case K_HIDDEN: set_flag(r, &m->hidden, "hidden"); break;
		case K_DEFAULT: set_flag(r, &m->deflt, "default"); break;
		case K_RANGE:
			set_flag(r, &m->has_range, "range");
			m->rmin = take_num(r);
			m->rmax = take_num(r);
			break;
		case K_TARGET_RANGE:
			set_flag(r, &m->has_trange, "target-range");
			m->tmin = take_num(r);
			m->tmax = take_num(r);
			break;
		case K_CONSTRAINT: set_text(r, &m->constraint, "constraint"); break;
		case K_AVAILABLE: set_text(r, &m->available, "available"); break;
		case K_MIRROR: set_text(r, &m->mirror, "mirror"); break;
		case K_ICON: set_text(r, &m->icon, "icon"); break;
		case K_ICON_PRIORITY: set_num(r, &m->icon_priority, "icon-priority"); break;
		case K_SOURCE: {
			char *s = take_text(r);
			tuya_strlist_add(&m->sources, &m->nsources, &m->capsources, s);
			free(s);
			break;
		}
		case K_CONDITION:
			if (m->nmaps)
				rd_fail(r, "a condition comes before the maps of its block%s", NULL);
			read_map(r, tuya_dmap_add(&m->conds, &m->nconds, &m->capconds));
			break;
		case K_MAP:
			read_map(r, tuya_dmap_add(&m->maps, &m->nmaps, &m->capmaps));
			break;
		default:
			rd_fail(r, "this statement does not belong in a map%s", NULL);
		}
	}
	leave(r, outer);
}

static void
read_dp(rd_t *r, tuya_ddp_t *d)
{
	d->id = take_num(r);
	char *type = take_text(r);
	for (d->type = 0; tuya_device_types[d->type] && strcmp(tuya_device_types[d->type], type); d->type++)
		;
	if (!tuya_device_types[d->type]) {
		d->type = 0;
		d->name = type;   /* freed with the model */
		rd_fail(r, "unknown dp type %s", type);
	}
	free(type);
	d->name = take_text(r);
	if (tag_at(r) != T_BLK)
		return;
	size_t outer = enter(r, T_BLK);
	while (r->t < r->end) {
		unsigned k = take_kw(r);
		switch (k) {
		case K_UNIT: set_text(r, &d->unit, "unit"); break;
		case K_CLASS: set_text(r, &d->class_, "class"); break;
		case K_OPTIONAL: once(r, d->flags & DP_OPTIONAL, "optional"); d->flags |= DP_OPTIONAL; break;
		case K_HIDDEN: once(r, d->flags & DP_HIDDEN, "hidden"); d->flags |= DP_HIDDEN; break;
		case K_READONLY: once(r, d->flags & DP_READONLY, "readonly"); d->flags |= DP_READONLY; break;
		case K_PERSIST: once(r, d->flags & DP_NOPERSIST, "no-persist"); d->flags |= DP_NOPERSIST; break;
		case K_SENSITIVE: once(r, d->flags & DP_SENSITIVE, "sensitive"); d->flags |= DP_SENSITIVE; break;
		case K_FORCE: once(r, d->flags & DP_FORCE, "force"); d->flags |= DP_FORCE; break;
		case K_RANGE:
			set_flag(r, &d->has_range, "range");
			d->min = take_num(r);
			d->max = take_num(r);
			break;
		case K_MASK:
			set_flag(r, &d->has_mask, "mask");
			d->mask = take_text(r);
			break;
		case K_MASK_SIGNED: set_flag(r, &d->mask_signed, "mask-signed"); break;
		case K_LITTLE: set_flag(r, &d->little, "little-endian"); break;
		case K_BYTES: set_num(r, &d->bytes, "bytes"); break;
		case K_PRECISION: set_num(r, &d->precision, "precision"); break;
		case K_FIELD: {
			tuya_dfield_t *f = tuya_dfield_add(d);
			f->name = take_text(r);
			f->bytes = take_num(r);
			if (kw_at(r) == K_RANGE) {
				r->t++;
				f->has_range = 1;
				f->min = take_num(r);
				f->max = take_num(r);
			}
			break;
		}
		case K_MAP:
			read_map(r, tuya_dmap_add(&d->maps, &d->nmaps, &d->capmaps));
			break;
		default:
			rd_fail(r, "this statement does not belong in a dp%s", NULL);
		}
	}
	leave(r, outer);
}

static void
read_entity(rd_t *r, tuya_dent_t *e)
{
	e->kind = take_text(r);
	if (tag_at(r) != T_BLK)
		return;
	size_t outer = enter(r, T_BLK);
	while (r->t < r->end) {
		unsigned k = take_kw(r);
		switch (k) {
		case K_NAME: set_text(r, &e->name, "name"); break;
		case K_CLASS: set_text(r, &e->class_, "class"); break;
		case K_CATEGORY: set_text(r, &e->category, "category"); break;
		case K_TRANSLATION: set_text(r, &e->tkey, "translation"); break;
		case K_TONLY: set_text(r, &e->tonly, "translation-only"); break;
		case K_PLACEHOLDER: {
			char *key = take_text(r), *val = take_text(r);
			for (size_t i = 0; i < e->nph; i++)
				if (strcmp(e->phk[i], key) == 0)
					rd_fail(r, "placeholder %s is given twice", key);
			size_t cap = e->capph;
			e->phk = tuya_grow(e->phk, &cap, e->nph, sizeof *e->phk);
			e->phv = tuya_grow(e->phv, &e->capph, e->nph, sizeof *e->phv);
			e->phk[e->nph] = key;
			e->phv[e->nph++] = val;
			break;
		}
		case K_HIDDEN:
			once(r, e->hidden, "hidden");
			e->hidden = ENT_HIDDEN;
			if (kw_at(r) == K_UNAVAILABLE) {
				r->t++;
				e->hidden = ENT_UNAVAILABLE;
			}
			break;
		case K_DEPRECATED:
			set_flag(r, &e->deprecated, "deprecated");
			if (tag_at(r) == T_WORD || tag_at(r) == T_STR)
				e->depr = take_text(r);
			break;
		case K_MODE:
			once(r, e->mode, "mode");
			e->mode = take_kw(r) == K_BOX ? MODE_BOX : MODE_SLIDER;
			break;
		case K_ICON: set_text(r, &e->icon, "icon"); break;
		case K_ICON_PRIORITY: set_num(r, &e->icon_priority, "icon-priority"); break;
		case K_DP:
			read_dp(r, tuya_ddp_add(e));
			break;
		default:
			rd_fail(r, "this statement does not belong in an entity%s", NULL);
		}
	}
	leave(r, outer);
}

static void
read_model(rd_t *r, tuya_dmodel_t *m)
{
	m->stem = take_text(r);
	size_t outer = enter(r, T_BLK);
	while (r->t < r->end) {
		unsigned k = take_kw(r);
		switch (k) {
		case K_NAME: set_text(r, &m->name, "name"); break;
		case K_ORIGIN:
			set_text(r, &m->origin, "origin");
			if (tag_at(r) == T_WORD || tag_at(r) == T_STR)
				m->origin_ver = take_text(r);
			break;
		case K_CHECKSUM: set_text(r, &m->checksum, "checksum"); break;
		case K_LEGACY: set_text(r, &m->legacy, "legacy"); break;
		case K_PRODUCT: {
			tuya_dprod_t *p = tuya_dprod_add(m);
			p->id = take_text(r);
			if (tag_at(r) != T_BLK)
				break;
			size_t o = enter(r, T_BLK);
			while (r->t < r->end) {
				switch (take_kw(r)) {
				case K_MANUFACTURER: set_text(r, &p->manufacturer, "manufacturer"); break;
				case K_MODEL: set_text(r, &p->model, "model"); break;
				case K_MODEL_ID: set_text(r, &p->model_id, "model-id"); break;
				default: rd_fail(r, "this statement does not belong in a product%s", NULL);
				}
			}
			leave(r, o);
			break;
		}
		case K_ENTITY:
			read_entity(r, tuya_dent_add(m));
			break;
		default:
			rd_fail(r, "this statement does not belong in a model%s", NULL);
		}
	}
	leave(r, outer);
}

static void
read_amend(rd_t *r, tuya_damend_t *a)
{
	a->stem = take_text(r);
	size_t outer = enter(r, T_BLK);
	while (r->t < r->end) {
		unsigned k = take_kw(r);
		if (k == K_SOURCE) {
			char *s = take_text(r);
			tuya_strlist_add(&a->sources, &a->nsources, &a->capsources, s);
			free(s);
			continue;
		}
		if (k != K_DP)
			rd_fail(r, "this statement does not belong in an amend%s", NULL);
		a->dps = tuya_grow(a->dps, &a->capdps, a->ndps, sizeof *a->dps);
		tuya_damend_dp_t *d = &a->dps[a->ndps++];
		memset(d, 0, sizeof *d);
		d->id = take_num(r);
		d->name = take_text(r);
		size_t o = enter(r, T_BLK);
		while (r->t < r->end) {
			unsigned k2 = take_kw(r);
			if (k2 == K_SOURCE) {
				char *s = take_text(r);
				tuya_strlist_add(&d->sources, &d->nsources, &d->capsources, s);
				free(s);
			} else {
				read_map(r, tuya_dmap_add(&d->maps, &d->nmaps, &d->capmaps));
			}
		}
		leave(r, o);
	}
	leave(r, outer);
}

int
tuya_dfile_parse(tuya_dfile_t *f, const char *path, const char *text, size_t len, tuya_sa_t *err)
{
	char perr[512];
	size_t line = 0, col = 0;
	file_t v = 0;

	/* the parser reads ahead: a copy with room after the end */
	tuya_sa_t buf = { 0 };
	tuya_sa_catb(&buf, text, len);
	tuya_sa_ready(&buf, 17);
	memset(buf.s + buf.len, 0, 17);
	if (memchr(text, '\0', len)) {
		err->len = 0;
		tuya_sa_printf(err, "%s: the file holds a NUL byte", path);
		tuya_sa_free(&buf);
		return -1;
	}
	tape_n = 0;
	if (!parse_text(buf.s, &v, perr, sizeof perr, &line, &col)) {
		err->len = 0;
		tuya_sa_printf(err, "%s:%s", path, perr);   /* perr begins with its line and column */
		tuya_sa_free(&buf);
		return -1;
	}
	free_arena();

	rd_t r;
	r.path = path;
	r.in = buf.s;
	r.t = 0;
	r.end = tape_n;
	r.at = 0;
	r.err = err;
	/* rd_fail jumps here; what was read so far stays in F, freed by tuya_dfile_free */
	if (setjmp(r.fail)) {
		tuya_sa_free(&buf);
		return -1;
	}
	while (r.t < r.end) {
		unsigned k = take_kw(&r);
		if (k == K_MODEL) {
			f->models = tuya_grow(f->models, &f->capmodels, f->nmodels, sizeof *f->models);
			memset(&f->models[f->nmodels], 0, sizeof *f->models);
			read_model(&r, &f->models[f->nmodels++]);
		} else {
			f->amends = tuya_grow(f->amends, &f->capamends, f->namends, sizeof *f->amends);
			memset(&f->amends[f->namends], 0, sizeof *f->amends);
			read_amend(&r, &f->amends[f->namends++]);
		}
	}
	tuya_sa_free(&buf);
	return 0;
}

int
tuya_dfile_read(tuya_dfile_t *f, const char *path, tuya_sa_t *err)
{
	tuya_sa_t text = { 0 };
	if (tuya_read_file(path, &text) != 0) {
		err->len = 0;
		tuya_sa_printf(err, "%s: cannot be read", path);
		tuya_sa_free(&text);
		return -1;
	}
	int rc = tuya_dfile_parse(f, path, text.s, text.len, err);
	tuya_sa_free(&text);
	return rc;
}

void
tuya_dfile_free(tuya_dfile_t *f)
{
	for (size_t i = 0; i < f->nmodels; i++)
		tuya_dmodel_free(&f->models[i]);
	free(f->models);
	for (size_t i = 0; i < f->namends; i++)
		tuya_damend_free(&f->amends[i]);
	free(f->amends);
	memset(f, 0, sizeof *f);
}
