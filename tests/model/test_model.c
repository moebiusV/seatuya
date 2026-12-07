/*
 * test_model.c -- the registry of models (model.c) and the run-time
 * builder (catbuild.c).
 *
 * 1. Every compiled model is found by its stem and by each product, and
 *    the tables the library builds from db/ at run time are, field for
 *    field, the tables gencat compiled from the same files.
 * 2. Models in $XDG_DATA_HOME and $XDG_DATA_DIRS: found by stem and
 *    product, the user's over the system's over the compiled, a file that
 *    does not parse skipped and named, tuya_model_load over everything.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "catbuild.h"
#include "devfile.h"
#include "entity_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int ran, failed;

static void
ck(const char *what, int ok)
{
	ran++;
	if (!ok) {
		failed++;
		printf("  FAIL %s\n", what);
	}
}

static int
streq(const char *a, const char *b)
{
	return a && b && strcmp(a, b) == 0;
}

/* ---------------------------------------------------------------- */
/* 1. compiled == built at run time                                   */
/* ---------------------------------------------------------------- */

static int
str_eq(const tuya_cat_device_t *a, tuya_off_t x, const tuya_cat_device_t *b, tuya_off_t y)
{
	const char *s = tuya_cat_str(a, x), *t = tuya_cat_str(b, y);
	return x == y && (s == t || (s && t && strcmp(s, t) == 0));
}

static int
same_model(const tuya_cat_device_t *a, const tuya_cat_device_t *b, const char **why)
{
	*why = "counts";
	if (a->n_ents != b->n_ents || a->n_dps != b->n_dps || a->n_maps != b->n_maps
	    || a->n_vals != b->n_vals || a->n_fmts != b->n_fmts || a->n_prods != b->n_prods)
		return 0;
	*why = "stem, name or legacy";
	if (strcmp(a->config, b->config) || strcmp(a->name, b->name)
	    || !str_eq(a, a->legacy_type, b, b->legacy_type) || a->quirk != b->quirk)
		return 0;
	*why = "map";
	for (int i = 0; i < a->n_maps; i++) {
		const tuya_cat_map_t *x = &a->maps[i], *y = &b->maps[i];
		if (!str_eq(a, x->dps_val, b, y->dps_val) || !str_eq(a, x->value, b, y->value)
		    || x->dps_val_i != y->dps_val_i || x->value_i != y->value_i
		    || x->scale != y->scale || x->step != y->step || x->parent != y->parent
		    || !str_eq(a, x->redirect, b, y->redirect) || x->flags != y->flags
		    || !str_eq(a, x->constraint, b, y->constraint)
		    || !str_eq(a, x->available, b, y->available)
		    || !str_eq(a, x->mirror, b, y->mirror) || x->list_first != y->list_first
		    || x->list_count != y->list_count || x->min != y->min || x->max != y->max
		    || x->tmin != y->tmin || x->tmax != y->tmax
		    || x->dps_val_k != y->dps_val_k || x->value_k != y->value_k
		    || !str_eq(a, x->dps_val_t, b, y->dps_val_t)
		    || !str_eq(a, x->value_t, b, y->value_t)
		    || !str_eq(a, x->scale_t, b, y->scale_t) || !str_eq(a, x->step_t, b, y->step_t)
		    || !str_eq(a, x->min_t, b, y->min_t) || !str_eq(a, x->max_t, b, y->max_t)
		    || !str_eq(a, x->tmin_t, b, y->tmin_t) || !str_eq(a, x->tmax_t, b, y->tmax_t))
			return 0;
	}
	*why = "dp";
	for (int i = 0; i < a->n_dps; i++) {
		const tuya_cat_dp_t *x = &a->dps[i], *y = &b->dps[i];
		if (x->id != y->id || x->type != y->type || x->flags != y->flags
		    || !str_eq(a, x->name, b, y->name) || !str_eq(a, x->unit, b, y->unit)
		    || !str_eq(a, x->class_, b, y->class_) || x->min != y->min || x->max != y->max
		    || x->map_first != y->map_first || x->map_count != y->map_count
		    || !str_eq(a, x->mask, b, y->mask) || x->fmt != y->fmt
		    || x->nbytes != y->nbytes || x->precision != y->precision
		    || x->fmt_count != y->fmt_count)
			return 0;
	}
	*why = "entity";
	for (int i = 0; i < a->n_ents; i++) {
		const tuya_cat_ent_t *x = &a->ents[i], *y = &b->ents[i];
		if (!str_eq(a, x->type, b, y->type) || !str_eq(a, x->name, b, y->name)
		    || !str_eq(a, x->class_, b, y->class_) || !str_eq(a, x->category, b, y->category)
		    || x->dp_first != y->dp_first || x->dp_count != y->dp_count
		    || !str_eq(a, x->key, b, y->key) || !str_eq(a, x->tkey, b, y->tkey)
		    || !str_eq(a, x->tonly, b, y->tonly)
		    || !str_eq(a, x->placeholders, b, y->placeholders)
		    || !str_eq(a, x->deprecated, b, y->deprecated) || x->flags != y->flags)
			return 0;
	}
	*why = "list value";
	for (int i = 0; i < a->n_vals; i++) {
		const tuya_cat_val_t *x = &a->vals[i], *y = &b->vals[i];
		if (!str_eq(a, x->s, b, y->s) || x->i != y->i || x->flags != y->flags
		    || x->k != y->k || !str_eq(a, x->t, b, y->t))
			return 0;
	}
	*why = "field";
	for (int i = 0; i < a->n_fmts; i++) {
		const tuya_cat_fmt_t *x = &a->fmts[i], *y = &b->fmts[i];
		if (!str_eq(a, x->name, b, y->name) || x->bytes != y->bytes
		    || x->has_range != y->has_range || x->min != y->min || x->max != y->max)
			return 0;
	}
	*why = "product";
	for (int i = 0; i < a->n_prods; i++) {
		const tuya_cat_product_t *x = &a->prodinfo[i], *y = &b->prodinfo[i];
		if (!str_eq(a, x->id, b, y->id) || !str_eq(a, x->manufacturer, b, y->manufacturer)
		    || !str_eq(a, x->model, b, y->model) || !str_eq(a, x->model_id, b, y->model_id)
		    || a->products[i] != b->products[i])
			return 0;
	}
	if (a->products[a->n_prods] != 0 || b->products[b->n_prods] != 0)
		return 0;
	*why = NULL;
	return 1;
}

static void
compiled_vs_runtime(const char *srcdir)
{
	tuya_dfile_t amends = { 0 };
	tuya_sa_t p = { 0 }, err = { 0 };
	int ncomp = 0, nsame = 0, nfound = 0, nprod = 0, nprodok = 0;

	tuya_sa_printf(&p, "%s/db/amend/inkbird_sousvide_cooker.device", srcdir);
	ck("db/amend reads", tuya_dfile_read(&amends, p.s, &err) == 0);

	for (int c = 0; tuya_cat_compiled[c]; c++) {
		const tuya_cat_device_t *m = tuya_cat_compiled[c];
		ncomp++;
		if (tuya_mi_find(m->config) == m)
			nfound++;
		for (int j = 0; j < m->n_prods; j++) {
			const char *id = tuya_cat_str(m, m->prodinfo[j].id);
			const tuya_model_t *q;
			nprod++;
			for (int k = 0; (q = tuya_mi_for_product(id, k)); k++)
				if (q == m) {
					nprodok++;
					break;
				}
		}

		tuya_dfile_t df = { 0 };
		p.len = 0;
		tuya_sa_printf(&p, "%s/db/%s.device", srcdir, m->config);
		if (tuya_dfile_read(&df, p.s, &err) != 0 || df.nmodels != 1) {
			printf("  FAIL %s: %s\n", p.s, err.s ? err.s : "not one model");
			failed++;
			tuya_dfile_free(&df);
			continue;
		}
		size_t nam = 0;
		tuya_damend_t *mine = tuya_xrealloc(NULL, (amends.namends + 1) * sizeof *mine);
		for (size_t k = 0; k < amends.namends; k++)
			if (strcmp(amends.amends[k].stem, m->config) == 0)
				mine[nam++] = amends.amends[k];
		tuya_catrows_t rows;
		tuya_cat_device_t *d = NULL;
		if (tuya_catrows_build(&rows, &df.models[0], mine, nam, &err) == 0)
			d = tuya_catrows_device(&rows, &err);
		tuya_catrows_free(&rows);
		const char *why = "not built";
		if (d)
			d->quirk = m->quirk;   /* code: the one thing a file cannot hold */
		if (d && same_model(m, d, &why))
			nsame++;
		else
			printf("  FAIL %s: %s differs (%s)\n", m->config, why, err.s ? err.s : "");
		tuya_cat_device_free(d);
		free(mine);
		tuya_dfile_free(&df);
	}
	printf("  %d compiled models: %d found by stem, %d of %d products found,"
	    " %d the same built at run time\n", ncomp, nfound, nprodok, nprod, nsame);
	ck("some models are compiled in", ncomp > 0);
	ck("every compiled model found by its stem", nfound == ncomp);
	ck("every product finds its model", nprodok == nprod);
	ck("every model built at run time equals the compiled one", nsame == ncomp);
	ck("count is the compiled models (no run-time ones yet)", tuya_model_count() == ncomp);
	ck("models in the order of their stems",
	    ncomp < 2 || strcmp(tuya_mi_info(tuya_mi_at(0), "stem"),
	    tuya_mi_info(tuya_mi_at(1), "stem")) < 0);
	ck("past the end", !tuya_mi_at(ncomp) && !tuya_mi_at(-1));
	ck("an unknown stem", !tuya_mi_find("no_such_model"));
	ck("an unknown product", !tuya_mi_for_product("no-such-product", 0));
	tuya_dfile_free(&amends);
	free(p.s);
	free(err.s);
}

/* ---------------------------------------------------------------- */
/* 2. models at run time                                              */
/* ---------------------------------------------------------------- */

static char made[24][512];
static int nmade;

static void
put(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");
	if (!f || fputs(text, f) == EOF || fclose(f) != 0) {
		printf("  cannot write %s\n", path);
		exit(1);
	}
	snprintf(made[nmade++], sizeof made[0], "%s", path);
}

static void
dir(const char *path)
{
	if (mkdir(path, 0700) != 0) {
		printf("  cannot make %s\n", path);
		exit(1);
	}
	snprintf(made[nmade++], sizeof made[0], "%s", path);
}

static const char FAKE_HOME[] =
	"model zz_test_fake {\n"
	"\tname \"Fake, the user's\"\n"
	"\torigin cloud\n"
	"\tproduct \"zztestproduct01\"\n"
	"\tentity switch {\n"
	"\t\tdp 1 boolean switch\n"
	"\t}\n"
	"}\n"
	"model inkbird_sousvide_cooker {\n"
	"\tname \"Sous vide, the user's\"\n"
	"\torigin cloud\n"
	"\tproduct \"ljrmmds82n6kln4u\"\n"
	"\tentity climate {\n"
	"\t\tdp 101 boolean hvac_mode\n"
	"\t}\n"
	"}\n";

static const char FAKE_SYS[] =
	"model zz_test_fake {\n"
	"\tname \"Fake, the system's\"\n"
	"\tproduct \"zztestproduct01\"\n"
	"\tproduct \"zztestproduct02\"\n"
	"\tentity switch {\n"
	"\t\tdp 1 boolean switch\n"
	"\t}\n"
	"}\n";

/* the cooker's fault code, as a model fetched from the cloud would say it */
static const char FAKE_COOKER[] =
	"model zz_test_isv300w {\n"
	"\tname \"Sous vide, from the cloud\"\n"
	"\torigin cloud\n"
	"\tproduct \"zztestisv300w01\"\n"
	"\tentity binary_sensor {\n"
	"\t\tclass problem\n"
	"\t\tdp 107 bitfield fault_code {\n"
	"\t\t\tmap { raw 0 value \"OK\" }\n"
	"\t\t\tmap { raw 2 value \"E2 water-level probe\" }\n"
	"\t\t}\n"
	"\t}\n"
	"}\n";

static const char FAKE_LOADED[] =
	"model zz_test_fake {\n"
	"\tname \"Fake, loaded\"\n"
	"\tentity switch {\n"
	"\t\tdp 1 boolean switch\n"
	"\t}\n"
	"}\n";

static void
runtime(void)
{
	char base[] = "test_model.XXXXXX", p[512], home[512], sys[512];
	if (!mkdtemp(base)) {
		printf("  cannot make a directory here\n");
		exit(1);
	}
	snprintf(made[nmade++], sizeof made[0], "%s", base);
	char cwd[256];
	if (!getcwd(cwd, sizeof cwd))
		exit(1);
	snprintf(p, sizeof p, "%s/home", base); dir(p);
	snprintf(p, sizeof p, "%s/home/seatuya", base); dir(p);
	snprintf(p, sizeof p, "%s/home/seatuya/devices", base); dir(p);
	snprintf(p, sizeof p, "%s/sys", base); dir(p);
	snprintf(p, sizeof p, "%s/sys/seatuya", base); dir(p);
	snprintf(p, sizeof p, "%s/sys/seatuya/devices", base); dir(p);
	snprintf(p, sizeof p, "%s/home/seatuya/devices/a.device", base); put(p, FAKE_HOME);
	snprintf(p, sizeof p, "%s/sys/seatuya/devices/a.device", base); put(p, FAKE_SYS);
	snprintf(p, sizeof p, "%s/sys/seatuya/devices/b.device", base);
	put(p, "model broken {\n\tname\n");
	snprintf(p, sizeof p, "%s/sys/seatuya/devices/notes.txt", base); put(p, "not a model");
	snprintf(p, sizeof p, "%s/loaded.device", base); put(p, FAKE_LOADED);
	snprintf(p, sizeof p, "%s/home/seatuya/devices/isv300w.device", base); put(p, FAKE_COOKER);
	snprintf(home, sizeof home, "%s/%s/home", cwd, base);
	snprintf(sys, sizeof sys, "relative/is/ignored:%s/%s/sys", cwd, base);
	setenv("XDG_DATA_HOME", home, 1);
	setenv("XDG_DATA_DIRS", sys, 1);

	int ncomp = 0;
	while (tuya_cat_compiled[ncomp])
		ncomp++;
	const tuya_model_t *fake = tuya_mi_find("zz_test_fake");
	ck("a model in $XDG_DATA_HOME is found by stem", fake != NULL);
	ck("  the user's wins over the system's",
	    streq(tuya_mi_info(fake, "name"), "Fake, the user's"));
	ck("  its source is its file", fake && strstr(tuya_mi_info(fake, "source"),
	    "/home/seatuya/devices/a.device") != NULL);
	ck("  found by its product", tuya_mi_for_product("zztestproduct01", 0) == fake);
	ck("  one model for that product", !tuya_mi_for_product("zztestproduct01", 1));
	ck("  the system's, shadowed, lists no product found",
	    !tuya_mi_for_product("zztestproduct02", 0));
	ck("  products", streq(tuya_mi_info(fake, "products"), "zztestproduct01\n"));

	const tuya_model_t *cook = tuya_mi_find("inkbird_sousvide_cooker");
	ck("a run-time model wins over the compiled one of its stem",
	    streq(tuya_mi_info(cook, "name"), "Sous vide, the user's"));
	ck("  the compiled one still says it is compiled",
	    streq(tuya_mi_info(tuya_cat_compiled[0], "source"), "compiled"));
	ck("  the product finds the run-time one first",
	    tuya_mi_for_product("ljrmmds82n6kln4u", 0) == cook);
	ck("two models more than the compiled", tuya_model_count() == ncomp + 2);
	ck("the file that does not parse is named",
	    tuya_mi_error() && strstr(tuya_mi_error(), "b.device"));
	ck("  and its model is not there", !tuya_mi_find("broken"));

	snprintf(p, sizeof p, "%s/loaded.device", base);
	ck("tuya_model_load loads one model", tuya_model_load(p) == 1);
	ck("  with no error", tuya_mi_error() == NULL);
	ck("  over every other", streq(tuya_mi_info(tuya_mi_find("zz_test_fake"),
	    "name"), "Fake, loaded"));
	snprintf(p, sizeof p, "%s/sys/seatuya/devices", base);
	ck("a directory: one model (b.device fails)", tuya_model_load(p) == 1);
	ck("  and it now wins", streq(tuya_mi_info(tuya_mi_find("zz_test_fake"),
	    "name"), "Fake, the system's"));
	ck("  the error names b.device", tuya_mi_error()
	    && strstr(tuya_mi_error(), "b.device"));
	snprintf(p, sizeof p, "%s/no-such-file.device", base);
	ck("a missing file", tuya_model_load(p) == TUYA_ERR_IO && tuya_mi_error());
	ck("an unknown key", tuya_mi_info(fake, "colour") == NULL);

	/* a model loaded at run time, used by a device */
	tuya_device_t *dev;
	ck("a device", tuya_new(&dev, "3.3") == TUYA_OK);
	ck("its model by product, from $XDG_DATA_HOME",
	    tuya_set_model(dev, "zztestisv300w01") == TUYA_OK);
	ck("  the right one", streq(tuya_mi_info(tuya_mi_device(dev), "stem"),
	    "zz_test_isv300w"));
	tuya_entity_put(dev, 107, "i:2");
	ck("fault_code 2 reads as E2", streq(tuya_ei_get(dev, "binary_sensor_problem", "fault_code"),
	    "E2 water-level probe"));
	tuya_entity_put(dev, 107, "i:0");
	ck("fault_code 0 reads as OK", streq(tuya_ei_get(dev, "binary_sensor_problem", "fault_code"),
	    "OK"));
	ck("an unknown entity", tuya_ei_get(dev, "climate", "fault_code") == NULL
	    && tuya_errno(dev) == TUYA_ERR_INVAL);
	tuya_free(dev);

	for (int i = nmade - 1; i >= 0; i--)
		if (remove(made[i]) != 0)
			printf("  could not remove %s\n", made[i]);
}

int
main(void)
{
	const char *srcdir = getenv("srcdir");
	if (!srcdir || !*srcdir)
		srcdir = ".";
	/* nothing at run time for part 1 */
	setenv("XDG_DATA_HOME", "/nonexistent-seatuya-test", 1);
	setenv("XDG_DATA_DIRS", "/nonexistent-seatuya-test", 1);
	printf("compiled models\n");
	compiled_vs_runtime(srcdir);
	tuya_model_registry_free();
	printf("models at run time\n");
	runtime();
	tuya_model_registry_free();
	printf("%d checks, %d failures\n", ran, failed);
	return failed != 0;
}
