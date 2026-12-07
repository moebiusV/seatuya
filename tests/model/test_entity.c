/*
 * test_entity.c -- the entity layer against tuya-local itself.
 *
 *     test_entity [TABLE]      (default: $srcdir/tests/entity/expected.txt)
 *
 * TABLE is what research/2026-12-03-entity/oracle.py printed: tuya-local's
 * own device_config.py run on made-up states (see there for the format).
 * Each model is built from db/STEM.device without amends (the oracle
 * reads tuya-local's YAML, which has none), the state put, and tuya_get
 * (typed) or tuya_set_preview compared with what tuya-local gave.  Every
 * difference is a failure; the first ones are printed.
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

static int
hex(int c)
{
	return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10
	    : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 0;
}

/* undo the oracle's %-escapes, in place */
static char *
unesc(char *s)
{
	char *o = s;
	for (const char *p = s; *p; p++) {
		if (*p == '%' && p[1] && p[2]) {
			*o++ = (char)(hex(p[1]) * 16 + hex(p[2]));
			p += 2;
		} else {
			*o++ = *p;
		}
	}
	*o = '\0';
	return s;
}

/* split S on SEP into at most N fields; how many */
static int
split(char *s, char sep, char **f, int n)
{
	int k = 0;
	if (!*s)
		return 0;
	f[k++] = s;
	for (; *s && k < n; s++)
		if (*s == sep) {
			*s = '\0';
			f[k++] = s + 1;
		}
	return k;
}

static tuya_cat_device_t *
build(const char *srcdir, const char *stem)
{
	tuya_sa_t p = { 0 }, err = { 0 };
	tuya_dfile_t df = { 0 };
	tuya_cat_device_t *d = NULL;
	tuya_sa_printf(&p, "%s/db/%s.device", srcdir, stem);
	if (tuya_dfile_read(&df, p.s, &err) == 0 && df.nmodels == 1) {
		tuya_catrows_t rows;
		if (tuya_catrows_build(&rows, &df.models[0], NULL, 0, &err) == 0)
			d = tuya_catrows_device(&rows, &err);
		tuya_catrows_free(&rows);
	}
	if (!d)
		printf("  cannot build %s: %s\n", stem, err.s ? err.s : "?");
	tuya_dfile_free(&df);
	free(p.s);
	free(err.s);
	return d;
}

int
main(int argc, char **argv)
{
	const char *srcdir = getenv("srcdir");
	if (!srcdir || !*srcdir)
		srcdir = ".";
	tuya_sa_t tp = { 0 };
	if (argc > 1)
		tuya_sa_cats(&tp, argv[1]);
	else
		tuya_sa_printf(&tp, "%s/tests/entity/expected.txt", srcdir);
	FILE *f = fopen(tp.s, "r");
	if (!f) {
		printf("cannot read %s\n", tp.s);
		return 1;
	}
	tuya_device_t *dev;
	if (tuya_new(&dev, "3.3") != TUYA_OK)
		return 1;

	char stem[256] = "";
	tuya_cat_device_t *model = NULL;
	long ran = 0, failed = 0, gets = 0, sets = 0, models = 0;
	char *line = NULL;
	size_t cap = 0;
	ssize_t len;
	tuya_sa_t want = { 0 };
	while ((len = getline(&line, &cap, f)) > 0) {
		if (line[len - 1] == '\n')
			line[--len] = '\0';
		if (line[0] == '#' || !line[0])
			continue;
		char *fl[8];
		int nf = split(line, '\t', fl, 8);
		int is_set = fl[0][0] == 'S';
		if (nf != (is_set ? 7 : 6)) {
			printf("  a bad line: %s\n", line);
			failed++;
			continue;
		}
		if (strcmp(stem, fl[1]) != 0) {
			tuya_cat_device_free(model);
			snprintf(stem, sizeof stem, "%s", fl[1]);
			model = build(srcdir, stem);
			models++;
			if (model)
				tuya_use_model(dev, model);
		}
		ran++;
		if (!model) {
			failed++;
			continue;
		}
		int ei = atoi(fl[2]);
		const char *ent = tuya_ei_at(dev, ei);
		char entkey[256];
		snprintf(entkey, sizeof entkey, "%s", ent ? ent : "?");
		const char *prop = unesc(fl[3]);

		/* the state */
		char shown[1024];
		snprintf(shown, sizeof shown, "%s", fl[4]);
		tuya_entity_forget(dev);
		char *st[64];
		int ns = split(fl[4], '|', st, 64);
		for (int k = 0; k < ns; k++) {
			char *eq = strchr(st[k], '=');
			if (eq) {
				*eq = '\0';
				tuya_entity_put(dev, (unsigned)atoi(st[k]), unesc(eq + 1));
			}
		}

		const char *got;
		want.len = 0;
		if (!is_set) {
			gets++;
			got = tuya_entity_get_tagged(dev, entkey, prop);
			tuya_sa_cats(&want, unesc(fl[5]));
		} else {
			sets++;
			const char *text = unesc(fl[5]);
			got = tuya_ei_set_preview(dev, entkey, prop, text);
			if (!got)
				got = "E";
			/* "ID=JSON;..." as the preview writes it, "ID=JSON\n..." */
			if (strcmp(fl[6], "E") == 0) {
				tuya_sa_cats(&want, "E");
			} else {
				char *pr[32];
				int np = split(fl[6], ';', pr, 32);
				for (int k = 0; k < np; k++) {
					tuya_sa_cats(&want, unesc(pr[k]));
					tuya_sa_catc(&want, '\n');
				}
			}
		}
		tuya_sa_catb(&want, "", 0);   /* ends it, even when empty */
		if (!got || strcmp(got, want.s) != 0) {
			failed++;
			if (failed <= 40)
				printf("  FAIL %s %s %s.%s state [%s]%s%s:\n       got  %s\n       want %s\n",
				    is_set ? "set" : "get", stem, entkey, prop, shown,
				    is_set ? " value " : "", is_set ? fl[5] : "",
				    got ? got : "(null)", want.s);
		}
	}
	fclose(f);
	free(line);
	free(want.s);
	free(tp.s);
	tuya_cat_device_free(model);
	tuya_free(dev);
	printf("%ld models, %ld reads, %ld writes\n", models, gets, sets);
	printf("%ld checks, %ld failures\n", ran, failed);
	return failed != 0;
}
