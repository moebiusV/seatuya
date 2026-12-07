/*
 * tuyalocal2dev -- import tuya-local's device files into seatuya's device
 * database (tuyalocal2dev(1), seatuya-device(5)).
 *
 *     tuyalocal2dev [-n] -r VERSION DEVDIR DBDIR [STEM ...]
 *
 * Reads DEVDIR/<stem>.yaml (with STEMs, only those) and writes
 * DBDIR/<stem>.device in canonical form, "origin tuya-local VERSION", with
 * a checksum of what it wrote.  A file already in DBDIR is replaced only
 * when it is as the last import wrote it (its checksum matches its text);
 * one edited by hand since is kept and named, for a merge by hand.  -n
 * writes nothing and says what would change.
 *
 * Every key of the YAML is either carried over or refused: an unknown key,
 * or a value of a kind the format has no place for, stops the import with
 * the file and the key, so that nothing is dropped unseen.  The keys that
 * only Home Assistant's interface uses are carried too (icon,
 * icon_priority); the catalogue ignores them.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 * The files it writes derive from tuya-local (MIT).
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "tool.h"
#include "devfile.h"
#include "yamldoc.c"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ---- what the YAML may hold ---- */

static const char *const top_keys[] = { "name", "products", "entities", "legacy_type", 0 };
static const char *const prod_keys[] = { "id", "manufacturer", "model", "model_id", 0 };
static const char *const ent_keys[] = { "entity", "name", "class", "category", "translation_key",
	"translation_only_key", "translation_placeholders", "hidden", "deprecated", "mode", "icon",
	"icon_priority", "dps", 0 };
static const char *const dp_keys[] = { "id", "type", "name", "unit", "class", "optional", "hidden",
	"readonly", "persist", "sensitive", "force", "range", "mask", "mask_signed", "endianness",
	"bytes", "precision", "format", "mapping", 0 };
static const char *const map_keys[] = { "dps_val", "value", "scale", "step", "invert",
	"value_redirect", "invalid", "hidden", "default", "range", "target_range", "constraint",
	"available", "value_mirror", "icon", "icon_priority", "conditions", "mapping", 0 };
static const char *const field_keys[] = { "name", "bytes", "range", 0 };
static const char *const range_keys[] = { "min", "max", 0 };

static void
only(const doc_t *d, size_t m, const char *const *keys, const char *where)
{
	if (m == NONE)
		return;
	if (d->node[m].kind != K_MAP)
		die("%s: %s is not a mapping", cur_file, where);
	for (size_t i = 0; i < d->node[m].nkid; i += 2) {
		size_t k = d->kids[d->node[m].kid + i];
		const char *s = d->node[k].kind == K_NULL ? "(null)" : str_of(d, k);
		int ok = 0;
		for (size_t j = 0; keys[j]; j++)
			if (strcmp(s, keys[j]) == 0)
				ok = 1;
		if (!ok)
			die("%s: %s: unknown key \"%s\"", cur_file, where, s);
	}
}

/* ---- values ---- */

static tuya_dval_t
val_of(const doc_t *d, size_t v, const char *where)
{
	tuya_dval_t r = { V_NONE, NULL, 0, 0 };
	if (v == NONE)
		return r;
	const node_t *n = &d->node[v];
	switch (n->kind) {
	case K_NULL: r.k = V_NULL; break;
	case K_STR: r.k = V_STR; r.text = tuya_xstrndup(str_of(d, v), n->len); break;
	case K_TRUE: r.k = V_TRUE; break;
	case K_INT: {
		/* YAML 1.1's false is read as 0: tell it from a number by its text */
		char c = str_of(d, v)[0];
		if (n->i == 0 && !(c >= '0' && c <= '9') && c != '+' && c != '-' && c != '.') {
			r.k = V_FALSE;
			break;
		}
		r.k = V_INT;
		r.i = n->i;
		r.text = tuya_xstrndup(str_of(d, v), n->len);
		break;
	}
	case K_FLOAT: r.k = V_FLOAT; r.f = n->f; r.text = tuya_xstrndup(str_of(d, v), n->len); break;
	case K_BIG: r.k = V_BIG; r.i = n->i; r.text = tuya_xstrndup(str_of(d, v), n->len); break;
	default: die("%s: %s: a list or mapping where a value was wanted", cur_file, where);
	}
	return r;
}

/* a number statement: a number (or true or false), or absent */
static tuya_dval_t
num_val(const doc_t *d, size_t v, const char *where)
{
	tuya_dval_t r = val_of(d, v, where);
	if (r.k == V_NULL)
		r.k = V_NONE;
	if (r.k != V_NONE && !tuya_dval_int_like(&r))
		die("%s: %s is not a number", cur_file, where);
	if (r.k == V_TRUE || r.k == V_FALSE) {
		long long i = r.k == V_TRUE;
		r.k = V_INT;
		r.i = i;
	}
	return r;
}

/* a text statement: NULL when absent or null */
static char *
text_val(const doc_t *d, size_t v, const char *where)
{
	static tuya_sa_t t;
	if (v == NONE || d->node[v].kind == K_NULL)
		return NULL;
	if (is_list(d, v))
		die("%s: %s is a list or mapping, not a text", cur_file, where);
	text_of(d, v, &t);
	return tuya_xstrdup(t.s);
}

/* a flag: true, or false/absent (the default); anything else refused */
static int
flag_val(const doc_t *d, size_t v, const char *where)
{
	tuya_dval_t r = val_of(d, v, where);
	int f = r.k == V_TRUE;
	if (r.k != V_NONE && r.k != V_NULL && r.k != V_TRUE && r.k != V_FALSE)
		die("%s: %s is not true or false", cur_file, where);
	tuya_dval_free(&r);
	return f;
}

static int
range_of(const doc_t *d, size_t r, tuya_dval_t *min, tuya_dval_t *max, const char *where)
{
	if (r == NONE || d->node[r].kind == K_NULL)
		return 0;
	only(d, r, range_keys, where);
	*min = num_val(d, get(d, r, "min"), where);
	*max = num_val(d, get(d, r, "max"), where);
	if (min->k == V_NONE || max->k == V_NONE)
		die("%s: %s: a range needs min and max", cur_file, where);
	return 1;
}

static void
list_check(const doc_t *d, size_t l, const char *where)
{
	if (l != NONE && d->node[l].kind != K_SEQ && d->node[l].kind != K_NULL)
		die("%s: %s is not a list", cur_file, where);
}

/* ---- the model ---- */

static void
read_map(const doc_t *d, size_t e, tuya_dmap_t *m)
{
	only(d, e, map_keys, "a mapping");
	size_t dv = get(d, e, "dps_val");
	if (has(d, e, "dps_val")) {
		m->has_raw = 1;
		if (dv != NONE && d->node[dv].kind == K_SEQ) {
			m->is_list = 1;
			for (size_t k = 0; k < list_n(d, dv); k++) {
				m->list = tuya_grow(m->list, &m->caplist, m->nlist, sizeof *m->list);
				m->list[m->nlist++] = val_of(d, list_at(d, dv, k), "dps_val");
			}
		} else {
			m->raw = val_of(d, dv, "dps_val");
		}
	}
	if (has(d, e, "value"))
		m->value = val_of(d, get(d, e, "value"), "value");
	m->scale = num_val(d, get(d, e, "scale"), "scale");
	m->step = num_val(d, get(d, e, "step"), "step");
	m->invert = flag_val(d, get(d, e, "invert"), "invert");
	m->redirect = text_val(d, get(d, e, "value_redirect"), "value_redirect");
	m->invalid = flag_val(d, get(d, e, "invalid"), "invalid");
	m->hidden = flag_val(d, get(d, e, "hidden"), "hidden");
	m->deflt = flag_val(d, get(d, e, "default"), "default");
	m->has_range = range_of(d, get(d, e, "range"), &m->rmin, &m->rmax, "range");
	m->has_trange = range_of(d, get(d, e, "target_range"), &m->tmin, &m->tmax, "target_range");
	m->constraint = text_val(d, get(d, e, "constraint"), "constraint");
	m->available = text_val(d, get(d, e, "available"), "available");
	m->mirror = text_val(d, get(d, e, "value_mirror"), "value_mirror");
	m->icon = text_val(d, get(d, e, "icon"), "icon");
	m->icon_priority = num_val(d, get(d, e, "icon_priority"), "icon_priority");

	size_t c = get(d, e, "conditions"), mp = get(d, e, "mapping");
	list_check(d, c, "conditions");
	list_check(d, mp, "mapping");
	for (size_t i = 0; i < list_n(d, c); i++)
		read_map(d, list_at(d, c, i), tuya_dmap_add(&m->conds, &m->nconds, &m->capconds));
	for (size_t i = 0; i < list_n(d, mp); i++)
		read_map(d, list_at(d, mp, i), tuya_dmap_add(&m->maps, &m->nmaps, &m->capmaps));
}

static void
read_dp(const doc_t *d, size_t x, tuya_ddp_t *p)
{
	only(d, x, dp_keys, "a dp");
	p->id = num_val(d, get(d, x, "id"), "dp id");
	if (p->id.k == V_NONE)
		die("%s: a dp without an id", cur_file);
	char *type = text_val(d, get(d, x, "type"), "dp type");
	if (!type)
		die("%s: dp %lld has no type", cur_file, p->id.i);
	for (p->type = 0; tuya_device_types[p->type] && strcmp(tuya_device_types[p->type], type); p->type++)
		;
	if (!tuya_device_types[p->type])
		die("%s: dp %lld: unknown type %s", cur_file, p->id.i, type);
	free(type);
	p->name = text_val(d, get(d, x, "name"), "dp name");
	if (!p->name)
		die("%s: dp %lld has no name", cur_file, p->id.i);
	p->unit = text_val(d, get(d, x, "unit"), "unit");
	p->class_ = text_val(d, get(d, x, "class"), "dp class");
	if (flag_val(d, get(d, x, "optional"), "optional"))
		p->flags |= DP_OPTIONAL;
	if (flag_val(d, get(d, x, "hidden"), "dp hidden"))
		p->flags |= DP_HIDDEN;
	if (flag_val(d, get(d, x, "readonly"), "readonly"))
		p->flags |= DP_READONLY;
	size_t ps = get(d, x, "persist");
	if (ps != NONE) {
		tuya_dval_t v = val_of(d, ps, "persist");
		if (v.k == V_FALSE)
			p->flags |= DP_NOPERSIST;
		else if (v.k != V_TRUE)
			die("%s: persist is not true or false", cur_file);
	}
	if (flag_val(d, get(d, x, "sensitive"), "sensitive"))
		p->flags |= DP_SENSITIVE;
	if (flag_val(d, get(d, x, "force"), "force"))
		p->flags |= DP_FORCE;
	p->has_range = range_of(d, get(d, x, "range"), &p->min, &p->max, "dp range");
	if (has(d, x, "mask")) {
		p->mask = text_val(d, get(d, x, "mask"), "mask");
		p->has_mask = p->mask != NULL;
	}
	p->mask_signed = flag_val(d, get(d, x, "mask_signed"), "mask_signed");
	char *end = text_val(d, get(d, x, "endianness"), "endianness");
	if (end && strcmp(end, "little") == 0)
		p->little = 1;
	else if (end && strcmp(end, "big") != 0)
		die("%s: endianness %s", cur_file, end);
	free(end);
	p->bytes = num_val(d, get(d, x, "bytes"), "bytes");
	p->precision = num_val(d, get(d, x, "precision"), "precision");
	size_t fmt = get(d, x, "format");
	list_check(d, fmt, "format");
	for (size_t i = 0; i < list_n(d, fmt); i++) {
		size_t f = list_at(d, fmt, i);
		only(d, f, field_keys, "a format field");
		tuya_dfield_t *df = tuya_dfield_add(p);
		df->name = text_val(d, get(d, f, "name"), "field name");
		if (!df->name)
			die("%s: a format field without a name", cur_file);
		df->bytes = num_val(d, get(d, f, "bytes"), "field bytes");
		if (df->bytes.k == V_NONE)
			die("%s: field %s has no bytes", cur_file, df->name);
		df->has_range = range_of(d, get(d, f, "range"), &df->min, &df->max, "field range");
	}
	size_t mp = get(d, x, "mapping");
	list_check(d, mp, "mapping");
	for (size_t i = 0; i < list_n(d, mp); i++)
		read_map(d, list_at(d, mp, i), tuya_dmap_add(&p->maps, &p->nmaps, &p->capmaps));
}

static void
read_entity(const doc_t *d, size_t x, tuya_dent_t *e)
{
	only(d, x, ent_keys, "an entity");
	e->kind = text_val(d, get(d, x, "entity"), "entity");
	if (!e->kind)
		die("%s: an entity without a kind", cur_file);
	e->name = text_val(d, get(d, x, "name"), "entity name");
	e->class_ = text_val(d, get(d, x, "class"), "entity class");
	e->category = text_val(d, get(d, x, "category"), "category");
	e->tkey = text_val(d, get(d, x, "translation_key"), "translation_key");
	e->tonly = text_val(d, get(d, x, "translation_only_key"), "translation_only_key");
	size_t ph = get(d, x, "translation_placeholders");
	if (ph != NONE && d->node[ph].kind == K_MAP) {
		for (size_t i = 0; i < d->node[ph].nkid; i += 2) {
			size_t cap = e->capph;
			e->phk = tuya_grow(e->phk, &cap, e->nph, sizeof *e->phk);
			e->phv = tuya_grow(e->phv, &e->capph, e->nph, sizeof *e->phv);
			e->phk[e->nph] = text_val(d, list_at(d, ph, i), "placeholder");
			e->phv[e->nph] = text_val(d, list_at(d, ph, i + 1), "placeholder");
			if (!e->phk[e->nph])
				die("%s: a null placeholder name", cur_file);
			if (!e->phv[e->nph])
				e->phv[e->nph] = tuya_xstrdup("");
			e->nph++;
		}
	} else if (ph != NONE && d->node[ph].kind != K_NULL) {
		die("%s: translation_placeholders is not a mapping", cur_file);
	}
	size_t h = get(d, x, "hidden");
	if (h != NONE && d->node[h].kind == K_STR) {
		if (strcmp(str_of(d, h), "unavailable") != 0)
			die("%s: hidden: %s", cur_file, str_of(d, h));
		e->hidden = ENT_UNAVAILABLE;
	} else if (flag_val(d, h, "hidden")) {
		e->hidden = ENT_HIDDEN;
	}
	size_t dep = get(d, x, "deprecated");
	if (dep != NONE && d->node[dep].kind != K_NULL) {
		tuya_dval_t v = val_of(d, dep, "deprecated");
		if (v.k == V_TRUE) {
			e->deprecated = 1;
		} else if (v.k != V_FALSE) {
			e->deprecated = 1;
			e->depr = text_val(d, dep, "deprecated");
		}
		tuya_dval_free(&v);
	}
	char *mode = text_val(d, get(d, x, "mode"), "mode");
	if (mode) {
		if (strcmp(mode, "box") == 0)
			e->mode = MODE_BOX;
		else if (strcmp(mode, "slider") == 0)
			e->mode = MODE_SLIDER;
		else
			die("%s: mode %s", cur_file, mode);
		free(mode);
	}
	e->icon = text_val(d, get(d, x, "icon"), "entity icon");
	e->icon_priority = num_val(d, get(d, x, "icon_priority"), "entity icon_priority");
	size_t dps = get(d, x, "dps");
	list_check(d, dps, "dps");
	for (size_t i = 0; i < list_n(d, dps); i++)
		read_dp(d, list_at(d, dps, i), tuya_ddp_add(e));
}

/* 0, or -1 when the file does not parse or has no entities (as gencat skips it) */
static int
import(const char *path, const char *stem, const char *version, tuya_dmodel_t *m)
{
	static doc_t d;
	static tuya_sa_t buf;
	cur_file = path;
	if (doc_load(&d, path, &buf) != 0)
		return -1;
	size_t ents = get(&d, d.root, "entities");
	if (!truthy(&d, ents) || !is_list(&d, ents))
		return -1;
	only(&d, d.root, top_keys, "the device");
	m->stem = tuya_xstrdup(stem);
	m->name = text_val(&d, get(&d, d.root, "name"), "name");
	m->legacy = text_val(&d, get(&d, d.root, "legacy_type"), "legacy_type");
	m->origin = tuya_xstrdup("tuya-local");
	m->origin_ver = tuya_xstrdup(version);
	size_t pr = get(&d, d.root, "products");
	list_check(&d, pr, "products");
	for (size_t i = 0; i < list_n(&d, pr); i++) {
		size_t x = list_at(&d, pr, i);
		only(&d, x, prod_keys, "a product");
		tuya_dprod_t *p = tuya_dprod_add(m);
		p->id = text_val(&d, get(&d, x, "id"), "product id");
		if (!p->id)
			die("%s: a product without an id", cur_file);
		p->manufacturer = text_val(&d, get(&d, x, "manufacturer"), "manufacturer");
		p->model = text_val(&d, get(&d, x, "model"), "model");
		p->model_id = text_val(&d, get(&d, x, "model_id"), "model_id");
	}
	list_check(&d, ents, "entities");
	for (size_t i = 0; i < list_n(&d, ents); i++)
		read_entity(&d, list_at(&d, ents, i), tuya_dent_add(m));
	return 0;
}

static int
cmp_str(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

int
main(int argc, char **argv)
{
	const char *version = NULL;
	int dry = 0, i = 1;
	for (; i < argc && argv[i][0] == '-'; i++) {
		if (strcmp(argv[i], "-n") == 0)
			dry = 1;
		else if (strcmp(argv[i], "-r") == 0 && i + 1 < argc)
			version = argv[++i];
		else
			break;
	}
	if (!version || argc - i < 2) {
		fputs("usage: tuyalocal2dev [-n] -r VERSION DEVDIR DBDIR [STEM ...]\n", stderr);
		return 2;
	}
	const char *devdir = argv[i], *dbdir = argv[i + 1];
	char **stems = NULL;
	size_t ns = 0, caps = 0;
	if (argc - i > 2) {
		for (int k = i + 2; k < argc; k++)
			tuya_strlist_add(&stems, &ns, &caps, argv[k]);
	} else {
		DIR *dir = opendir(devdir);
		if (!dir)
			die("%s: cannot be read", devdir);
		struct dirent *de;
		while ((de = readdir(dir))) {
			size_t n = strlen(de->d_name);
			if (n > 5 && strcmp(de->d_name + n - 5, ".yaml") == 0) {
				char *s = tuya_xstrndup(de->d_name, n - 5);
				tuya_strlist_add(&stems, &ns, &caps, s);
				free(s);
			}
		}
		closedir(dir);
	}
	qsort(stems, ns, sizeof *stems, cmp_str);

	size_t written = 0, same = 0, kept = 0, skipped = 0;
	tuya_sa_t path = { 0 }, out = { 0 }, old = { 0 }, sum = { 0 }, err = { 0 };
	for (size_t k = 0; k < ns; k++) {
		tuya_dmodel_t m = { 0 };
		path.len = 0;
		tuya_sa_printf(&path, "%s/%s.yaml", devdir, stems[k]);
		if (import(path.s, stems[k], version, &m) != 0) {
			printf("skipped (no entities, or does not parse): %s\n", path.s);
			skipped++;
			continue;
		}
		tuya_dmodel_write(&m, DW_COMPUTE, &out);
		path.len = 0;
		tuya_sa_printf(&path, "%s/%s.device", dbdir, stems[k]);
		if (tuya_read_file(path.s, &old) == 0) {
			if (old.len == out.len && memcmp(old.s, out.s, out.len) == 0) {
				same++;
				tuya_dmodel_free(&m);
				continue;
			}
			/* replaced only when as the last import wrote it */
			tuya_dfile_t f = { 0 };
			int edited = 1;
			if (tuya_dfile_parse(&f, path.s, old.s, old.len, &err) == 0 && f.nmodels == 1
			    && f.models[0].checksum) {
				tuya_text_checksum(old.s, old.len, &sum);
				edited = strcmp(sum.s, f.models[0].checksum) != 0;
			}
			tuya_dfile_free(&f);
			if (edited) {
				printf("kept (edited since the last import, merge by hand): %s\n", path.s);
				kept++;
				tuya_dmodel_free(&m);
				continue;
			}
		}
		if (dry)
			printf("would write %s\n", path.s);
		else
			write_file(path.s, &out);
		written++;
		tuya_dmodel_free(&m);
	}
	printf("%zu written, %zu unchanged, %zu kept, %zu skipped\n", written, same, kept, skipped);
	for (size_t k = 0; k < ns; k++)
		free(stems[k]);
	free(stems);
	tuya_sa_free(&path); tuya_sa_free(&out); tuya_sa_free(&old); tuya_sa_free(&sum); tuya_sa_free(&err);
	return 0;
}
