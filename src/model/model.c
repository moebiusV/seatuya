/*
 * model.c -- the registry of models: those compiled in and those loaded
 * from .device files at run time.  See seatuya.h, "Models of device".
 *
 * It is archived in libseatuya_catalog.a, beside catalog.d/registry.c
 * (tuya_cat_compiled, the list gencat writes), so that only a program
 * that calls it links every compiled model.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "seatuya_plat.h"
#include "catbuild.h"
#include "devfile.h"
#include "device_link.h"
#include "entity_internal.h"

#include <dirent.h>
#include <stdlib.h>
#include <string.h>

/* a model and where it came from */
typedef struct {
	const tuya_cat_device_t *m;
	char *source;           /* the file; NULL when compiled in */
	tuya_cat_device_t *own; /* loaded here: freed with the registry */
	size_t rank;            /* lower wins */
} entry_t;

typedef struct {
	const char *id;
	size_t e;               /* index in R.all */
} prod_t;

static struct {
	int ready;
	entry_t *rt;            /* run-time models, in the order loaded */
	size_t nrt, caprt;
	size_t next_front;      /* rank of the next tuya_model_load: falls */
	size_t next_back;       /* rank of the next model from the dirs: rises */
	entry_t *all;           /* every model that wins, by stem */
	size_t nall;
	prod_t *prods;          /* (product, model), by product then rank */
	size_t nprods;
	tuya_sa_t err;
	tuya_sa_t out;          /* the last string returned */
} R;

/* ranks: explicit loads count down from the middle, the directories
   count up from it, compiled models come after both */
enum { RANK_MID = (size_t)1 << 30 };

static const char *
stem_of(const tuya_cat_device_t *m)
{
	return m->config;
}

static int
cmp_entry(const void *a, const void *b)
{
	const entry_t *x = a, *y = b;
	int c = strcmp(stem_of(x->m), stem_of(y->m));
	if (c)
		return c;
	return x->rank < y->rank ? -1 : x->rank > y->rank;
}

static int
cmp_prod(const void *a, const void *b)
{
	const prod_t *x = a, *y = b;
	int c = strcmp(x->id, y->id);
	if (c)
		return c;
	size_t rx = R.all[x->e].rank, ry = R.all[y->e].rank;
	return rx < ry ? -1 : rx > ry;
}

/* the indexes: every stem once (the lowest rank), every product */
static void
reindex(void)
{
	size_t nc = 0;
	while (tuya_cat_compiled[nc])
		nc++;
	free(R.all);
	R.all = tuya_xrealloc(NULL, (R.nrt + nc + 1) * sizeof *R.all);
	size_t n = 0;
	for (size_t i = 0; i < R.nrt; i++)
		R.all[n++] = R.rt[i];
	for (size_t i = 0; i < nc; i++)
		R.all[n++] = (entry_t){ tuya_cat_compiled[i], NULL, NULL, 2 * (size_t)RANK_MID + i };
	qsort(R.all, n, sizeof *R.all, cmp_entry);
	size_t k = 0;
	for (size_t i = 0; i < n; i++)
		if (k == 0 || strcmp(stem_of(R.all[k - 1].m), stem_of(R.all[i].m)) != 0)
			R.all[k++] = R.all[i];
	R.nall = k;

	size_t np = 0;
	for (size_t i = 0; i < R.nall; i++)
		np += R.all[i].m->n_prods;
	free(R.prods);
	R.prods = tuya_xrealloc(NULL, (np + 1) * sizeof *R.prods);
	R.nprods = 0;
	for (size_t i = 0; i < R.nall; i++) {
		const tuya_cat_device_t *m = R.all[i].m;
		for (size_t j = 0; j < m->n_prods; j++)
			R.prods[R.nprods++] = (prod_t){ tuya_cat_str(m, m->prodinfo[j].id), i };
	}
	qsort(R.prods, R.nprods, sizeof *R.prods, cmp_prod);
}

static void
error(const char *fmt, const char *a, const char *b)
{
	R.err.len = 0;
	tuya_sa_printf(&R.err, fmt, a, b);
}

/* the models of one file; -1 when it cannot be read */
static int
load_file(const char *path, int front)
{
	tuya_dfile_t df = { 0 };
	tuya_sa_t e = { 0 }, text = { 0 };
	int n = 0;
	if (tuya_read_file(path, &text) != 0) {
		free(text.s);
		return -1;
	}
	if (tuya_dfile_parse(&df, path, text.s ? text.s : "", text.len, &e) != 0) {
		error("%s", e.s ? e.s : path, "");
		goto out;
	}
	for (size_t i = 0; i < df.nmodels; i++) {
		tuya_catrows_t rows;
		int rc = tuya_catrows_build(&rows, &df.models[i], NULL, 0, &e);
		tuya_cat_device_t *d = NULL;
		if (rc == -2)
			error("%s: %s", path, e.s);
		else if (rc == 0 && !(d = tuya_catrows_device(&rows, &e)))
			error("%s: %s", path, e.s);
		tuya_catrows_free(&rows);
		if (!d)
			continue;
		/* a quirk is code, kept by stem: a model loaded over a compiled
		   one keeps its quirk */
		for (size_t c = 0; tuya_cat_compiled[c]; c++)
			if (strcmp(tuya_cat_compiled[c]->config, d->config) == 0)
				d->quirk = tuya_cat_compiled[c]->quirk;
		R.rt = tuya_grow(R.rt, &R.caprt, R.nrt, sizeof *R.rt);
		R.rt[R.nrt++] = (entry_t){ d, tuya_xstrdup(path), d,
			front ? R.next_front-- : R.next_back++ };
		n++;
	}
out:
	tuya_dfile_free(&df);
	free(e.s);
	free(text.s);
	return n;
}

static int
cmp_str(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

/*
 * PATH's models: a directory's *.device files in the order of their
 * names, or the file.  -1 when PATH cannot be opened.  FRONT: over
 * every model held (tuya_model_load); else under them (the directories).
 * The files of a directory loaded to the front go in reverse, so that
 * the first by name still wins.
 */
static int
load_path(const char *path, int front)
{
	DIR *d = opendir(path);
	if (!d)
		return load_file(path, front);
	char **names = NULL;
	size_t n = 0, cap = 0;
	struct dirent *de;
	while ((de = readdir(d))) {
		size_t l = strlen(de->d_name);
		if (l <= 7 || de->d_name[0] == '.' || strcmp(de->d_name + l - 7, ".device") != 0)
			continue;
		names = tuya_grow(names, &cap, n, sizeof *names);
		tuya_sa_t p = { 0 };
		tuya_sa_printf(&p, "%s/%s", path, de->d_name);
		names[n++] = p.s;
	}
	closedir(d);
	if (n)
		qsort(names, n, sizeof *names, cmp_str);
	int got = 0;
	for (size_t i = 0; i < n; i++) {
		size_t k = front ? n - 1 - i : i;
		int r = load_file(names[k], front);
		if (r < 0)
			error("%s: cannot be read", names[k], "");
		else
			got += r;
	}
	for (size_t i = 0; i < n; i++)
		free(names[i]);
	free(names);
	return got;
}

static void
ready(void)
{
	if (R.ready)
		return;
	R.ready = 1;
	R.next_front = RANK_MID - 1;
	R.next_back = RANK_MID;
	tuya_sa_t dirs = { 0 };
	tuya_plat_model_dirs(&dirs);
	for (char *p = dirs.s; p && *p;) {
		char *nl = strchr(p, '\n');
		*nl = '\0';
		load_path(p, 0);   /* a directory that is not there is no error */
		p = nl + 1;
	}
	free(dirs.s);
	reindex();
}

int
tuya_model_load(const char *path)
{
	ready();
	R.err.len = 0;
	if (!path) {
		error("%s%s", "no path", "");
		return TUYA_ERR_INVAL;
	}
	int n = load_path(path, 1);
	if (n < 0) {
		error("%s: cannot be read", path, "");
		return TUYA_ERR_IO;
	}
	reindex();
	return n;
}

const char *
tuya_mi_error(void)
{
	return R.err.len ? R.err.s : NULL;
}

int
tuya_model_count(void)
{
	ready();
	return (int)R.nall;
}

const tuya_model_t *
tuya_mi_at(int i)
{
	ready();
	return i >= 0 && (size_t)i < R.nall ? R.all[i].m : NULL;
}

static const entry_t *
find(const char *stem)
{
	ready();
	if (!stem)
		return NULL;
	size_t lo = 0, hi = R.nall;
	while (lo < hi) {
		size_t mid = lo + (hi - lo) / 2;
		int c = strcmp(stem, stem_of(R.all[mid].m));
		if (c == 0)
			return &R.all[mid];
		if (c < 0)
			hi = mid;
		else
			lo = mid + 1;
	}
	return NULL;
}

const tuya_model_t *
tuya_mi_find(const char *stem)
{
	const entry_t *e = find(stem);
	return e ? e->m : NULL;
}

const tuya_model_t *
tuya_mi_for_product(const char *product, int i)
{
	ready();
	if (!product || i < 0)
		return NULL;
	size_t lo = 0, hi = R.nprods;
	while (lo < hi) {   /* the first with this id */
		size_t mid = lo + (hi - lo) / 2;
		if (strcmp(R.prods[mid].id, product) < 0)
			lo = mid + 1;
		else
			hi = mid;
	}
	size_t k = lo + (size_t)i;
	if (k < R.nprods && strcmp(R.prods[k].id, product) == 0)
		return R.all[R.prods[k].e].m;
	return NULL;
}

const char *
tuya_mi_info(const tuya_model_t *m, const char *key)
{
	if (!m || !key)
		return NULL;
	if (strcmp(key, "stem") == 0)
		return m->config;
	if (strcmp(key, "name") == 0)
		return m->name;
	if (strcmp(key, "legacy") == 0)
		return m->legacy_type ? tuya_cat_str(m, m->legacy_type) : "";
	R.out.len = 0;
	if (strcmp(key, "products") == 0) {
		for (size_t j = 0; j < m->n_prods; j++) {
			tuya_sa_cats(&R.out, tuya_cat_str(m, m->prodinfo[j].id));
			tuya_sa_catc(&R.out, '\n');
		}
		return R.out.s ? R.out.s : "";
	}
	if (strcmp(key, "source") == 0) {
		const entry_t *e = find(m->config);
		/* a model shadowed by another of its stem is still found by
		   its pointer among the run-time ones */
		if (!e || e->m != m) {
			e = NULL;
			for (size_t i = 0; i < R.nrt; i++)
				if (R.rt[i].m == m)
					e = &R.rt[i];
		}
		return e && e->source ? e->source : "compiled";
	}
	return NULL;
}

void
tuya_model_registry_free(void)
{
	for (size_t i = 0; i < R.nrt; i++) {
		tuya_cat_device_free(R.rt[i].own);
		free(R.rt[i].source);
	}
	free(R.rt);
	free(R.all);
	free(R.prods);
	free(R.err.s);
	free(R.out.s);
	memset(&R, 0, sizeof R);
}

/* ---------------------------------------------------------------- */
/* a device's model                                                  */
/* ---------------------------------------------------------------- */

/*
 * _typematch: whether a value the device reported fits a dp's type.
 * bool is not an int here; a string fits an int when it reads as one.
 */
static int
typematch(int dptype, int vtype, const char *s)
{
	switch (dptype) {
	case TUYA_DPT_BOOLEAN:
		return vtype == TUYA_VAL_BOOL;
	case TUYA_DPT_INTEGER: case TUYA_DPT_BITFIELD: case TUYA_DPT_UNIXTIME:
		if (vtype == TUYA_VAL_INT)
			return 1;
		if (vtype == TUYA_VAL_STR && s) {
			char *end;
			while (*s == ' ' || (*s >= '\t' && *s <= '\r'))
				s++;
			if (*s == '+' || *s == '-')
				s++;
			if (*s < '0' || *s > '9')
				return 0;
			strtoll(s, &end, 10);
			while (*end == ' ' || (*end >= '\t' && *end <= '\r'))
				end++;
			return *end == '\0';
		}
		return 0;
	}
	return vtype == TUYA_VAL_STR || vtype == TUYA_VAL_JSON;
}

/*
 * TuyaDeviceConfig.match_quality for a model that lists the product:
 * 101, or 0 when a dp it has was reported with another type.
 */
static int
match_quality(tuya_device_t *dev, const tuya_cat_device_t *m)
{
	unsigned ids[256];
	int n = tuya_entity_state_ids(dev, ids, 256);
	for (int k = 0; k < n; k++) {
		int vt = tuya_entity_state_type(dev, ids[k]);
		if (vt < 0 || vt == TUYA_VAL_NONE)
			continue;
		for (int r = 0; r < m->n_dps; r++)
			if (m->dps[r].id == ids[k]
			    && !typematch(m->dps[r].type, vt, tuya_entity_state_str(dev, ids[k])))
				return 0;
	}
	return 101;
}

const char *
tuya_mi_match(tuya_device_t *dev, const char *product)
{
	if (!dev || !product)
		return NULL;
	tuya_entity_merge(dev);
	const tuya_cat_device_t *best = NULL;
	int bestq = 0;
	const tuya_cat_device_t *m;
	for (int i = 0; (m = tuya_mi_for_product(product, i)); i++) {
		int q = match_quality(dev, m);
		if (q > bestq) {
			bestq = q;
			best = m;
		}
	}
	return best ? best->config : NULL;
}

int
tuya_set_model(tuya_device_t *dev, const char *stem_or_product)
{
	if (!dev || !stem_or_product)
		return dev ? tuya_device_fail(dev, TUYA_ERR_INVAL) : TUYA_ERR_INVAL;
	const tuya_cat_device_t *m = tuya_mi_find(stem_or_product);
	if (!m) {
		const char *stem = tuya_mi_match(dev, stem_or_product);
		m = stem ? tuya_mi_find(stem) : NULL;
	}
	if (!m)
		return tuya_device_fail(dev, TUYA_ERR_INVAL);
	return tuya_use_model(dev, m);
}
