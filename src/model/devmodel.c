/*
 * devmodel.c -- the device model in memory, and its canonical text
 * (seatuya-device(5)).  See devmodel.h.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "devmodel.h"
#include "vendor/sha256.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---------------------------------------------------------------- */
/* strings, memory, files                                            */
/* ---------------------------------------------------------------- */

int
tuya_read_file(const char *path, tuya_sa_t *a)
{
	FILE *f = fopen(path, "rb");
	if (!f)
		return -1;
	a->len = 0;
	tuya_sa_ready(a, 0);
	a->s[0] = '\0';
	char buf[65536];
	size_t n;
	while ((n = fread(buf, 1, sizeof buf, f)) > 0)
		tuya_sa_catb(a, buf, n);
	int bad = ferror(f);
	fclose(f);
	return bad ? -1 : 0;
}

/* ---------------------------------------------------------------- */
/* values                                                            */
/* ---------------------------------------------------------------- */

const char *const tuya_device_types[] = { "string", "integer", "boolean", "bitfield", "base64",
	"utf16b64", "hex", "json", "unixtime", 0 };

int
tuya_dval_present(const tuya_dval_t *v)
{
	return v->k != V_NONE && v->k != V_NULL;
}

int
tuya_dval_int_like(const tuya_dval_t *v)
{
	return v->k == V_INT || v->k == V_FLOAT || v->k == V_BIG || v->k == V_TRUE
	    || v->k == V_FALSE;
}

long long
tuya_dval_num(const tuya_dval_t *v)
{
	long long n = 0;
	switch (v->k) {
	case V_TRUE: return 1;
	case V_INT: n = v->i; break;
	case V_BIG: n = v->i < 0 ? LLONG_MIN : LLONG_MAX; break;
	case V_FLOAT:
		if (isnan(v->f))
			n = 0;
		else if (v->f >= 9223372036854775807.0)
			n = LLONG_MAX;
		else if (v->f <= -9223372036854775808.0)
			n = LLONG_MIN;
		else
			n = (long long)v->f;
		break;
	case V_STR: {
		/* a number written as a string: base 10, as far as it goes */
		const char *s = v->text;
		while (isspace((unsigned char)*s))
			s++;
		n = strtoll(s, NULL, 10);
		break;
	}
	default: n = 0;
	}
	if (n > 2147483647)
		return 2147483647;
	if (n < -2147483648LL)
		return -2147483648LL;
	return n;
}

tuya_dval_t
tuya_dval_number(const char *s, size_t n)
{
	tuya_dval_t v = { V_INT, tuya_xstrndup(s, n), 0, 0 };
	if (memchr(s, '.', n) || memchr(s, 'e', n) || memchr(s, 'E', n)) {
		v.k = V_FLOAT;
		v.f = tuya_strtod(v.text, NULL);
		return v;
	}
	errno = 0;
	v.i = strtoll(v.text, NULL, 10);
	if (errno == ERANGE) {
		v.k = V_BIG;
		v.i = v.text[0] == '-' ? -1 : 1;
	}
	return v;
}

tuya_dval_t
tuya_dval_copy(const tuya_dval_t *v)
{
	tuya_dval_t c = *v;
	c.text = tuya_xstrdup(v->text);
	return c;
}

void
tuya_dval_free(tuya_dval_t *v)
{
	free(v->text);
	v->text = NULL;
	v->k = V_NONE;
}

/* ---------------------------------------------------------------- */
/* lists                                                             */
/* ---------------------------------------------------------------- */

tuya_dmap_t *
tuya_dmap_add(tuya_dmap_t **v, size_t *n, size_t *cap)
{
	*v = tuya_grow(*v, cap, *n, sizeof **v);
	memset(&(*v)[*n], 0, sizeof **v);
	return &(*v)[(*n)++];
}

tuya_ddp_t *
tuya_ddp_add(tuya_dent_t *e)
{
	e->dps = tuya_grow(e->dps, &e->capdps, e->ndps, sizeof *e->dps);
	memset(&e->dps[e->ndps], 0, sizeof *e->dps);
	return &e->dps[e->ndps++];
}

tuya_dent_t *
tuya_dent_add(tuya_dmodel_t *m)
{
	m->ents = tuya_grow(m->ents, &m->capents, m->nents, sizeof *m->ents);
	memset(&m->ents[m->nents], 0, sizeof *m->ents);
	return &m->ents[m->nents++];
}

tuya_dprod_t *
tuya_dprod_add(tuya_dmodel_t *m)
{
	m->prods = tuya_grow(m->prods, &m->capprods, m->nprods, sizeof *m->prods);
	memset(&m->prods[m->nprods], 0, sizeof *m->prods);
	return &m->prods[m->nprods++];
}

tuya_dfield_t *
tuya_dfield_add(tuya_ddp_t *d)
{
	d->fields = tuya_grow(d->fields, &d->capfields, d->nfields, sizeof *d->fields);
	memset(&d->fields[d->nfields], 0, sizeof *d->fields);
	return &d->fields[d->nfields++];
}

void
tuya_strlist_add(char ***v, size_t *n, size_t *cap, const char *s)
{
	*v = tuya_grow(*v, cap, *n, sizeof **v);
	(*v)[(*n)++] = tuya_xstrdup(s);
}

static void
strlist_free(char **v, size_t n)
{
	for (size_t i = 0; i < n; i++)
		free(v[i]);
	free(v);
}

void
tuya_dmap_free(tuya_dmap_t *m)
{
	tuya_dval_free(&m->raw);
	for (size_t i = 0; i < m->nlist; i++)
		tuya_dval_free(&m->list[i]);
	free(m->list);
	tuya_dval_free(&m->value);
	tuya_dval_free(&m->scale);
	tuya_dval_free(&m->step);
	tuya_dval_free(&m->rmin);
	tuya_dval_free(&m->rmax);
	tuya_dval_free(&m->tmin);
	tuya_dval_free(&m->tmax);
	free(m->redirect);
	free(m->constraint);
	free(m->available);
	free(m->mirror);
	free(m->icon);
	tuya_dval_free(&m->icon_priority);
	strlist_free(m->sources, m->nsources);
	for (size_t i = 0; i < m->nconds; i++)
		tuya_dmap_free(&m->conds[i]);
	free(m->conds);
	for (size_t i = 0; i < m->nmaps; i++)
		tuya_dmap_free(&m->maps[i]);
	free(m->maps);
}

void
tuya_dmodel_free(tuya_dmodel_t *m)
{
	free(m->stem); free(m->name); free(m->legacy); free(m->origin);
	free(m->origin_ver); free(m->checksum);
	for (size_t i = 0; i < m->nprods; i++) {
		tuya_dprod_t *p = &m->prods[i];
		free(p->id); free(p->manufacturer); free(p->model); free(p->model_id);
	}
	free(m->prods);
	for (size_t i = 0; i < m->nents; i++) {
		tuya_dent_t *e = &m->ents[i];
		free(e->kind); free(e->name); free(e->class_); free(e->category);
		free(e->tkey); free(e->tonly); free(e->depr); free(e->icon);
		tuya_dval_free(&e->icon_priority);
		strlist_free(e->phk, e->nph);
		strlist_free(e->phv, e->nph);
		for (size_t j = 0; j < e->ndps; j++) {
			tuya_ddp_t *d = &e->dps[j];
			tuya_dval_free(&d->id); tuya_dval_free(&d->min); tuya_dval_free(&d->max);
			tuya_dval_free(&d->bytes); tuya_dval_free(&d->precision);
			free(d->name); free(d->unit); free(d->class_); free(d->mask);
			for (size_t k = 0; k < d->nfields; k++) {
				free(d->fields[k].name);
				tuya_dval_free(&d->fields[k].bytes);
				tuya_dval_free(&d->fields[k].min);
				tuya_dval_free(&d->fields[k].max);
			}
			free(d->fields);
			for (size_t k = 0; k < d->nmaps; k++)
				tuya_dmap_free(&d->maps[k]);
			free(d->maps);
		}
		free(e->dps);
	}
	free(m->ents);
	memset(m, 0, sizeof *m);
}

void
tuya_damend_free(tuya_damend_t *a)
{
	free(a->stem);
	strlist_free(a->sources, a->nsources);
	for (size_t i = 0; i < a->ndps; i++) {
		tuya_damend_dp_t *d = &a->dps[i];
		tuya_dval_free(&d->id);
		free(d->name);
		strlist_free(d->sources, d->nsources);
		for (size_t k = 0; k < d->nmaps; k++)
			tuya_dmap_free(&d->maps[k]);
		free(d->maps);
	}
	free(a->dps);
	memset(a, 0, sizeof *a);
}

/* ---------------------------------------------------------------- */
/* the canonical text                                                */
/* ---------------------------------------------------------------- */

static int
is_ident(const char *s)
{
	if (!(isalpha((unsigned char)*s) || *s == '_'))
		return 0;
	for (s++; *s; s++)
		if (!(isalnum((unsigned char)*s) || *s == '_' || *s == '-' || *s == '.'))
			return 0;
	return 1;
}

/* a number token: -?digits(.digits)?([eE][+-]?digits)? */
static int
is_number(const char *s)
{
	if (*s == '-')
		s++;
	if (!isdigit((unsigned char)*s))
		return 0;
	while (isdigit((unsigned char)*s))
		s++;
	if (*s == '.') {
		s++;
		if (!isdigit((unsigned char)*s))
			return 0;
		while (isdigit((unsigned char)*s))
			s++;
	}
	if (*s == 'e' || *s == 'E') {
		s++;
		if (*s == '+' || *s == '-')
			s++;
		if (!isdigit((unsigned char)*s))
			return 0;
		while (isdigit((unsigned char)*s))
			s++;
	}
	return *s == '\0';
}

static void
w_str(tuya_sa_t *o, const char *s)
{
	tuya_sa_catc(o, '"');
	for (; *s; s++) {
		unsigned char c = (unsigned char)*s;
		if (c == '"' || c == '\\')
			tuya_sa_printf(o, "\\%c", c);
		else if (c == '\n')
			tuya_sa_cats(o, "\\n");
		else if (c == '\t')
			tuya_sa_cats(o, "\\t");
		else if (c == '\r')
			tuya_sa_cats(o, "\\r");
		else if (c < 0x20 || c == 0x7f)
			tuya_sa_printf(o, "\\x%02x", c);
		else
			tuya_sa_catc(o, (char)c);
	}
	tuya_sa_catc(o, '"');
}

/* a text: a word when it is one, else a string */
static void
w_text(tuya_sa_t *o, const char *s)
{
	if (!s)
		s = "";
	if (is_ident(s))
		tuya_sa_cats(o, s);
	else
		w_str(o, s);
}

/* a number statement's argument */
static void
w_num(tuya_sa_t *o, const tuya_dval_t *v)
{
	if ((v->k == V_FLOAT || v->k == V_BIG) && v->text && is_number(v->text))
		tuya_sa_cats(o, v->text);
	else if (v->k == V_FLOAT && isfinite(v->f))
		tuya_sa_printf(o, "%.17g", v->f);
	else if (v->k == V_INT)
		tuya_sa_printf(o, "%lld", v->i);
	else
		tuya_sa_printf(o, "%lld", tuya_dval_num(v));
}

static void
w_val(tuya_sa_t *o, const tuya_dval_t *v)
{
	switch (v->k) {
	case V_NONE: case V_NULL: tuya_sa_cats(o, "null"); break;
	case V_TRUE: tuya_sa_cats(o, "true"); break;
	case V_FALSE: tuya_sa_cats(o, "false"); break;
	case V_STR: w_str(o, v->text); break;
	default: w_num(o, v);
	}
}

static void
tabs(tuya_sa_t *o, int n)
{
	while (n-- > 0)
		tuya_sa_catc(o, '\t');
}

static void
w_map(tuya_sa_t *o, const tuya_dmap_t *m, const char *kw, int ind)
{
	tabs(o, ind);
	tuya_sa_printf(o, "%s {", kw);
	if (m->has_raw) {
		tuya_sa_cats(o, " raw ");
		if (m->is_list) {
			tuya_sa_catc(o, '[');
			for (size_t i = 0; i < m->nlist; i++) {
				if (i)
					tuya_sa_catc(o, ' ');
				w_val(o, &m->list[i]);
			}
			tuya_sa_catc(o, ']');
		} else {
			w_val(o, &m->raw);
		}
	}
	if (m->value.k != V_NONE) {
		tuya_sa_cats(o, " value ");
		w_val(o, &m->value);
	}
	if (tuya_dval_present(&m->scale)) {
		tuya_sa_cats(o, " scale ");
		w_num(o, &m->scale);
	}
	if (tuya_dval_present(&m->step)) {
		tuya_sa_cats(o, " step ");
		w_num(o, &m->step);
	}
	if (m->invert)
		tuya_sa_cats(o, " invert");
	if (m->redirect) {
		tuya_sa_cats(o, " redirect ");
		w_text(o, m->redirect);
	}
	if (m->invalid)
		tuya_sa_cats(o, " invalid");
	if (m->hidden)
		tuya_sa_cats(o, " hidden");
	if (m->deflt)
		tuya_sa_cats(o, " default");
	if (m->has_range) {
		tuya_sa_cats(o, " range ");
		w_num(o, &m->rmin);
		tuya_sa_catc(o, ' ');
		w_num(o, &m->rmax);
	}
	if (m->has_trange) {
		tuya_sa_cats(o, " target-range ");
		w_num(o, &m->tmin);
		tuya_sa_catc(o, ' ');
		w_num(o, &m->tmax);
	}
	if (m->constraint) {
		tuya_sa_cats(o, " constraint ");
		w_text(o, m->constraint);
	}
	if (m->available) {
		tuya_sa_cats(o, " available ");
		w_text(o, m->available);
	}
	if (m->mirror) {
		tuya_sa_cats(o, " mirror ");
		w_text(o, m->mirror);
	}
	if (m->icon) {
		tuya_sa_cats(o, " icon ");
		w_text(o, m->icon);
	}
	if (tuya_dval_present(&m->icon_priority)) {
		tuya_sa_cats(o, " icon-priority ");
		w_num(o, &m->icon_priority);
	}
	if (!m->nconds && !m->nmaps && !m->nsources) {
		tuya_sa_cats(o, " }\n");
		return;
	}
	tuya_sa_catc(o, '\n');
	for (size_t i = 0; i < m->nsources; i++) {
		tabs(o, ind + 1);
		tuya_sa_cats(o, "source ");
		w_text(o, m->sources[i]);
		tuya_sa_catc(o, '\n');
	}
	for (size_t i = 0; i < m->nconds; i++)
		w_map(o, &m->conds[i], "condition", ind + 1);
	for (size_t i = 0; i < m->nmaps; i++)
		w_map(o, &m->maps[i], "map", ind + 1);
	tabs(o, ind);
	tuya_sa_cats(o, "}\n");
}

static void
line_text(tuya_sa_t *o, int ind, const char *kw, const char *s)
{
	if (!s)
		return;
	tabs(o, ind);
	tuya_sa_printf(o, "%s ", kw);
	w_text(o, s);
	tuya_sa_catc(o, '\n');
}

static void
w_dp(tuya_sa_t *o, const tuya_ddp_t *d)
{
	static const struct { int bit; const char *kw; } fl[] = {
		{ DP_OPTIONAL, "optional" }, { DP_HIDDEN, "hidden" }, { DP_READONLY, "readonly" },
		{ DP_NOPERSIST, "no-persist" }, { DP_SENSITIVE, "sensitive" }, { DP_FORCE, "force" },
	};
	tuya_sa_cats(o, "\t\tdp ");
	w_num(o, &d->id);
	tuya_sa_printf(o, " %s ", tuya_device_types[d->type]);
	w_text(o, d->name);
	tuya_sa_t b = { 0 };
	line_text(&b, 3, "unit", d->unit);
	line_text(&b, 3, "class", d->class_);
	for (size_t i = 0; i < sizeof fl / sizeof fl[0]; i++)
		if (d->flags & fl[i].bit) {
			tabs(&b, 3);
			tuya_sa_printf(&b, "%s\n", fl[i].kw);
		}
	if (d->has_range) {
		tabs(&b, 3);
		tuya_sa_cats(&b, "range ");
		w_num(&b, &d->min);
		tuya_sa_catc(&b, ' ');
		w_num(&b, &d->max);
		tuya_sa_catc(&b, '\n');
	}
	if (d->has_mask)
		line_text(&b, 3, "mask", d->mask ? d->mask : "");
	if (d->mask_signed)
		tuya_sa_cats(&b, "\t\t\tmask-signed\n");
	if (d->little)
		tuya_sa_cats(&b, "\t\t\tlittle-endian\n");
	if (tuya_dval_present(&d->bytes)) {
		tuya_sa_cats(&b, "\t\t\tbytes ");
		w_num(&b, &d->bytes);
		tuya_sa_catc(&b, '\n');
	}
	if (tuya_dval_present(&d->precision)) {
		tuya_sa_cats(&b, "\t\t\tprecision ");
		w_num(&b, &d->precision);
		tuya_sa_catc(&b, '\n');
	}
	for (size_t i = 0; i < d->nfields; i++) {
		const tuya_dfield_t *f = &d->fields[i];
		tuya_sa_cats(&b, "\t\t\tfield ");
		w_text(&b, f->name);
		tuya_sa_catc(&b, ' ');
		w_num(&b, &f->bytes);
		if (f->has_range) {
			tuya_sa_cats(&b, " range ");
			w_num(&b, &f->min);
			tuya_sa_catc(&b, ' ');
			w_num(&b, &f->max);
		}
		tuya_sa_catc(&b, '\n');
	}
	for (size_t i = 0; i < d->nmaps; i++)
		w_map(&b, &d->maps[i], "map", 3);
	if (b.len) {
		tuya_sa_cats(o, " {\n");
		tuya_sa_catb(o, b.s, b.len);
		tuya_sa_cats(o, "\t\t}\n");
	} else {
		tuya_sa_catc(o, '\n');
	}
	tuya_sa_free(&b);
}

static void
w_model(const tuya_dmodel_t *m, const char *checksum, tuya_sa_t *o)
{
	tuya_sa_cats(o, "model ");
	w_text(o, m->stem);
	tuya_sa_cats(o, " {\n");
	line_text(o, 1, "name", m->name);
	if (m->origin) {
		tuya_sa_cats(o, "\torigin ");
		w_text(o, m->origin);
		if (m->origin_ver) {
			tuya_sa_catc(o, ' ');
			w_str(o, m->origin_ver);
		}
		tuya_sa_catc(o, '\n');
	}
	if (checksum) {
		tuya_sa_cats(o, "\tchecksum ");
		w_str(o, checksum);
		tuya_sa_catc(o, '\n');
	}
	line_text(o, 1, "legacy", m->legacy);
	for (size_t i = 0; i < m->nprods; i++) {
		const tuya_dprod_t *p = &m->prods[i];
		tuya_sa_cats(o, "\tproduct ");
		w_text(o, p->id);
		if (p->manufacturer || p->model || p->model_id) {
			tuya_sa_cats(o, " {\n");
			line_text(o, 2, "manufacturer", p->manufacturer);
			line_text(o, 2, "model", p->model);
			line_text(o, 2, "model-id", p->model_id);
			tuya_sa_cats(o, "\t}");
		}
		tuya_sa_catc(o, '\n');
	}
	for (size_t i = 0; i < m->nents; i++) {
		const tuya_dent_t *e = &m->ents[i];
		tuya_sa_cats(o, "\tentity ");
		w_text(o, e->kind);
		tuya_sa_cats(o, " {\n");
		line_text(o, 2, "name", e->name);
		line_text(o, 2, "class", e->class_);
		line_text(o, 2, "category", e->category);
		line_text(o, 2, "translation", e->tkey);
		line_text(o, 2, "translation-only", e->tonly);
		for (size_t k = 0; k < e->nph; k++) {
			tuya_sa_cats(o, "\t\tplaceholder ");
			w_text(o, e->phk[k]);
			tuya_sa_catc(o, ' ');
			w_str(o, e->phv[k]);
			tuya_sa_catc(o, '\n');
		}
		if (e->hidden == ENT_HIDDEN)
			tuya_sa_cats(o, "\t\thidden\n");
		else if (e->hidden == ENT_UNAVAILABLE)
			tuya_sa_cats(o, "\t\thidden unavailable\n");
		if (e->deprecated) {
			tuya_sa_cats(o, "\t\tdeprecated");
			if (e->depr) {
				tuya_sa_catc(o, ' ');
				w_text(o, e->depr);
			}
			tuya_sa_catc(o, '\n');
		}
		if (e->mode == MODE_BOX)
			tuya_sa_cats(o, "\t\tmode box\n");
		else if (e->mode == MODE_SLIDER)
			tuya_sa_cats(o, "\t\tmode slider\n");
		line_text(o, 2, "icon", e->icon);
		if (tuya_dval_present(&e->icon_priority)) {
			tuya_sa_cats(o, "\t\ticon-priority ");
			w_num(o, &e->icon_priority);
			tuya_sa_catc(o, '\n');
		}
		for (size_t k = 0; k < e->ndps; k++)
			w_dp(o, &e->dps[k]);
		tuya_sa_cats(o, "\t}\n");
	}
	tuya_sa_cats(o, "}\n");
}

void
tuya_text_checksum(const char *text, size_t len, tuya_sa_t *out)
{
	/* the text without its checksum line */
	SHA256_CTX c;
	BC_BYTE h[32];
	const char *p = text, *end = text + len;
	sha256_init(&c);
	while (p < end) {
		const char *nl = memchr(p, '\n', (size_t)(end - p));
		const char *e = nl ? nl + 1 : end;
		if (!((size_t)(e - p) > 10 && memcmp(p, "\tchecksum ", 10) == 0))
			sha256_update(&c, (const BC_BYTE *)p, (size_t)(e - p));
		p = e;
	}
	sha256_final(&c, h);
	out->len = 0;
	tuya_sa_cats(out, "sha256:");
	for (int i = 0; i < 32; i++)
		tuya_sa_printf(out, "%02x", h[i]);
}

void
tuya_dmodel_write(const tuya_dmodel_t *m, int checksum, tuya_sa_t *out)
{
	tuya_sa_t body = { 0 }, sum = { 0 };
	out->len = 0;
	tuya_sa_cats(out, "");
	tuya_sa_printf(out, "# %s: seatuya-device(5)\n", m->stem);
	w_model(m, checksum == DW_KEEP ? m->checksum : NULL, &body);
	if (checksum != DW_COMPUTE) {
		tuya_sa_catb(out, body.s, body.len);
	} else {
		tuya_sa_t whole = { 0 };
		tuya_sa_catb(&whole, out->s, out->len);
		tuya_sa_catb(&whole, body.s, body.len);
		tuya_text_checksum(whole.s, whole.len, &sum);
		body.len = 0;
		w_model(m, sum.s, &body);
		tuya_sa_catb(out, body.s, body.len);
		tuya_sa_free(&whole);
	}
	tuya_sa_free(&body);
	tuya_sa_free(&sum);
}

void
tuya_damend_write(const tuya_damend_t *a, tuya_sa_t *out)
{
	tuya_sa_cats(out, "amend ");
	w_text(out, a->stem);
	tuya_sa_cats(out, " {\n");
	for (size_t i = 0; i < a->nsources; i++)
		line_text(out, 1, "source", a->sources[i]);
	for (size_t i = 0; i < a->ndps; i++) {
		const tuya_damend_dp_t *d = &a->dps[i];
		tuya_sa_cats(out, "\tdp ");
		w_num(out, &d->id);
		tuya_sa_catc(out, ' ');
		w_text(out, d->name);
		tuya_sa_cats(out, " {\n");
		for (size_t k = 0; k < d->nsources; k++)
			line_text(out, 2, "source", d->sources[k]);
		for (size_t k = 0; k < d->nmaps; k++)
			w_map(out, &d->maps[k], "map", 2);
		tuya_sa_cats(out, "\t}\n");
	}
	tuya_sa_cats(out, "}\n");
}
