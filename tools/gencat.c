/*
 * gencat -- generate the device catalogue from seatuya's device database.
 *
 *     gencat [--by-category] DBDIR OUTDIR [STEM ...]
 *
 * Reads DBDIR/<stem>.device (seatuya-device(5): one model a file; with
 * STEMs, only those) and the amends of DBDIR/amend/, and writes the C
 * tables of seatuya_catalog.h: OUTDIR/device_<symbol>.c, one per device,
 * or with --by-category OUTDIR/cat_<category>.c, one per kind of first
 * entity.  The library's catbuild.c makes a device's tables from its
 * model (the same tables a model loaded at run time gets); gencat prints
 * them as C.
 *
 * Until 2026-12-03 it read tuya-local's YAML (and device_extra/); the
 * commit that switched the build to db/ could read both, and both gave
 * byte for byte the same catalogue (research/2026-12-03-db).  tuya-local's
 * YAML is now read only by tuyalocal2dev (make import-tuya-local).
 *
 * It replaced tools/gen-catalog.lsp (newLISP) on 2026-12-03, first making
 * byte for byte the same catalogue (research/2026-12-03-gencat), then
 * keeping what that one dropped: lists of raw values, conditions' targets,
 * ranges and flags, packed-payload fields, entity identity (tuya-local's
 * entity key, translation keys, hidden, deprecated) and product details.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 * The generated tables derive from tuya-local (MIT).
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "tool.h" /* strings, files, die */
#include "devfile.h"   /* seatuya-device(5) files */
#include "catbuild.h"  /* a model to the catalogue's rows */

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>


static void
emit_blob(tuya_sa_t *out, const tuya_sa_t *blob)
{
	size_t col = 0;
	for (size_t j = 0; j < blob->len; j++) {
		unsigned char b = (unsigned char)blob->s[j];
		if (col == 0)
			tuya_sa_cats(out, " ");
		if (b == 0)
			tuya_sa_cats(out, " 0,");
		else if (b >= 32 && b <= 126 && b != '\'' && b != '\\')
			tuya_sa_printf(out, "'%c',", b);
		else
			tuya_sa_printf(out, "'\\%03o',", b);
		col++;
		if (b == 0 || col >= 16) {
			tuya_sa_catc(out, '\n');
			col = 0;
		}
	}
	if (col)
		tuya_sa_catc(out, '\n');
}

static size_t key_clashes;

/* ---------------------------------------------------------------- */
/* writing                                                           */
/* ---------------------------------------------------------------- */

static void
rows(tuya_sa_t *o, const long long *f, size_t n, size_t width)
{
	for (size_t i = 0; i < n; i++) {
		tuya_sa_cats(o, "  {");
		for (size_t j = 0; j < width; j++)
			tuya_sa_printf(o, j ? ",%lld" : "%lld", f[i * width + j]);
		tuya_sa_cats(o, "},\n");
	}
}

/* a hand-written OUTDIR/device_<symbol>_quirks.c is wired into .quirk */
static int
has_quirk(const char *outdir, const char *csym)
{
	tuya_sa_t p = { 0 };
	struct stat st;
	tuya_sa_printf(&p, "%s/device_%s_quirks.c", outdir, csym);
	int r = stat(p.s, &st) == 0;
	free(p.s);
	return r;
}

/* the tables of devices DEVS[0..N-1] in one unit; each device a named
   extern pointing at its slice of every table (string offsets stay
   relative to the device's own slice of the pool) */
static void
write_unit(tuya_catrows_t *devs, size_t n, const char *comment, const char *outfile, const char *outdir)
{
	tuya_sa_t o = { 0 }, S = { 0 }, M = { 0 }, D = { 0 }, E = { 0 }, V = { 0 }, F = { 0 };
	tuya_sa_t R = { 0 }, Q = { 0 }, P = { 0 }, ST = { 0 };
	size_t bb = 0, mb = 0, pb = 0, eb = 0, vb = 0, fb = 0, rb = 0;
	for (size_t i = 0; i < n; i++) {
		const tuya_catrows_t *dv = &devs[i];
		emit_blob(&S, &dv->blob);
		if (dv->nmaps)
			rows(&M, dv->maps[0].f, dv->nmaps, TUYA_MAPW);
		if (dv->ndps)
			rows(&D, dv->dps[0].f, dv->ndps, TUYA_DPW);
		rows(&E, dv->ents[0].f, dv->nents, TUYA_ENTW);
		if (dv->nvals)
			rows(&V, dv->vals[0].f, dv->nvals, TUYA_VALW);
		if (dv->nfmts)
			rows(&F, dv->fmts[0].f, dv->nfmts, TUYA_FMTW);
		if (dv->nprods)
			rows(&R, dv->prods[0].f, dv->nprods, TUYA_PRODW);
		tuya_sa_printf(&P, "static const tuya_off_t P_%zu[] = {", i);
		for (size_t k = 0; k < dv->nprods; k++)
			tuya_sa_printf(&P, "%lld,", dv->prods[k].f[0]);
		tuya_sa_cats(&P, "0};\n");
		int q = has_quirk(outdir, dv->csym);
		if (q)
			tuya_sa_printf(&Q, "int tuya_quirk_%s(struct tuya_obj *, int, void *);\n", dv->csym);
		tuya_sa_printf(&ST, "const tuya_cat_device_t tuya_cat_dev_%s = {\n"
		    "  \"%s\", S + %zu, S + %zu,\n  E + %zu, ",
		    dv->csym, dv->stem, bb, bb + dv->name_off, eb);
		if (dv->ndps)
			tuya_sa_printf(&ST, "D + %zu, ", pb);
		else
			tuya_sa_cats(&ST, "0, ");
		if (dv->nmaps)
			tuya_sa_printf(&ST, "M + %zu, ", mb);
		else
			tuya_sa_cats(&ST, "0, ");
		tuya_sa_printf(&ST, "P_%zu,\n  %zu, %zu, %zu,\n  %s%s,\n", i,
		    dv->nents, dv->ndps, dv->nmaps, q ? "tuya_quirk_" : "0", q ? dv->csym : "");
		if (dv->nvals)
			tuya_sa_printf(&ST, "  V + %zu, ", vb);
		else
			tuya_sa_cats(&ST, "  0, ");
		if (dv->nfmts)
			tuya_sa_printf(&ST, "F + %zu, ", fb);
		else
			tuya_sa_cats(&ST, "0, ");
		if (dv->nprods)
			tuya_sa_printf(&ST, "R + %zu,\n", rb);
		else
			tuya_sa_cats(&ST, "0,\n");
		tuya_sa_printf(&ST, "  %zu, %zu, %zu, %zu\n};\n", dv->nvals, dv->nfmts, dv->nprods,
		    dv->legacy_off);
		bb += dv->blob.len;
		mb += dv->nmaps;
		pb += dv->ndps;
		eb += dv->nents;
		vb += dv->nvals;
		fb += dv->nfmts;
		rb += dv->nprods;
	}
	tuya_sa_printf(&o, "/* GENERATED from tuya-local (MIT) by tools/gencat.\n"
	    " * %s\n"
	    " * Do not edit; regenerate after an upstream resync. */\n\n"
	    "#include \"seatuya_catalog.h\"\n\n"
	    "static const char S[] = {\n", comment);
	tuya_sa_catb(&o, S.s, S.len);
	tuya_sa_cats(&o, "};\n\n");
	static const struct { const char *type, *name; tuya_sa_t *body; } tab[] = {
		{ "tuya_cat_map_t", "M", 0 }, { "tuya_cat_dp_t", "D", 0 },
		{ "tuya_cat_ent_t", "E", 0 }, { "tuya_cat_val_t", "V", 0 },
		{ "tuya_cat_fmt_t", "F", 0 }, { "tuya_cat_product_t", "R", 0 },
	};
	tuya_sa_t *bodies[] = { &M, &D, &E, &V, &F, &R };
	for (size_t k = 0; k < sizeof bodies / sizeof bodies[0]; k++) {
		if (!bodies[k]->len)
			continue;
		tuya_sa_printf(&o, "static const %s %s[] = {\n", tab[k].type, tab[k].name);
		tuya_sa_catb(&o, bodies[k]->s, bodies[k]->len);
		tuya_sa_cats(&o, "};\n\n");
	}
	if (Q.len) {
		tuya_sa_catb(&o, Q.s, Q.len);
		tuya_sa_cats(&o, "\n");
	}
	tuya_sa_catb(&o, P.s, P.len);
	tuya_sa_cats(&o, "\n");
	tuya_sa_catb(&o, ST.s, ST.len);
	write_file(outfile, &o);
	free(o.s); free(S.s); free(M.s); free(D.s); free(E.s); free(V.s); free(F.s);
	free(R.s); free(Q.s); free(P.s); free(ST.s);
}

/* ---------------------------------------------------------------- */

static int
cmp_str(const void *a, const void *b)
{
	return strcmp(*(char *const *)a, *(char *const *)b);
}

static void
usage(void)
{
	fprintf(stderr, "usage: gencat [--by-category] DBDIR OUTDIR [STEM ...]\n");
	exit(2);
}

int
main(int argc, char **argv)
{
	int bycat = 0, a = 1;
	for (; a < argc && argv[a][0] == '-'; a++) {
		if (strcmp(argv[a], "--by-category") == 0)
			bycat = 1;
		else
			usage();
	}
	if (argc - a < 2)
		usage();
	const char *devdir = argv[a], *outdir = argv[a + 1];
	char **want = argv + a + 2;
	int nwant = argc - a - 2;

	const char *ext = ".device";
	size_t el = strlen(ext);
	DIR *dir = opendir(devdir);
	if (!dir)
		die("%s: %s", devdir, strerror(errno));
	char **files = NULL;
	size_t nf = 0, cf = 0;
	struct dirent *de;
	while ((de = readdir(dir)) != NULL) {
		size_t l = strlen(de->d_name);
		if (l <= el || strcmp(de->d_name + l - el, ext) != 0)
			continue;
		if (nwant) {
			int ok = 0;
			for (int i = 0; i < nwant && !ok; i++)
				ok = strlen(want[i]) == l - el && strncmp(want[i], de->d_name, l - el) == 0;
			if (!ok)
				continue;
		}
		files = tuya_grow(files, &cf, nf, sizeof *files);
		if (!(files[nf++] = strdup(de->d_name)))
			die("out of memory");
	}
	closedir(dir);
	qsort(files, nf, sizeof *files, cmp_str);

	/* two stems must never give one C symbol */
	char **syms = calloc(nf + 1, sizeof *syms);
	for (size_t i = 0; i < nf; i++) {
		char *stem = strndup(files[i], strlen(files[i]) - el);
		syms[i] = tuya_cat_symbol(stem);
		free(stem);
	}
	char **sorted = malloc((nf + 1) * sizeof *sorted);
	memcpy(sorted, syms, nf * sizeof *sorted);
	qsort(sorted, nf, sizeof *sorted, cmp_str);
	for (size_t i = 1; i < nf; i++)
		if (strcmp(sorted[i - 1], sorted[i]) == 0)
			die("two device files give the C symbol %s", sorted[i]);

	/* db/amend/: seatuya's additions, each applied to the model of its stem */
	tuya_dfile_t amends = { 0 };
	size_t *amend_used = NULL;
	{
		tuya_sa_t ap = { 0 }, err = { 0 };
		tuya_sa_printf(&ap, "%s/amend", devdir);
		DIR *ad = opendir(ap.s);
		char **af = NULL;
		size_t naf = 0, caf = 0;
		while (ad && (de = readdir(ad)) != NULL) {
			size_t l = strlen(de->d_name);
			if (l > 7 && strcmp(de->d_name + l - 7, ".device") == 0)
				tuya_strlist_add(&af, &naf, &caf, de->d_name);
		}
		if (ad)
			closedir(ad);
		qsort(af, naf, sizeof *af, cmp_str);
		for (size_t i = 0; i < naf; i++) {
			tuya_sa_t f = { 0 };
			tuya_sa_printf(&f, "%s/%s", ap.s, af[i]);
			if (tuya_dfile_read(&amends, f.s, &err) != 0)
				die("%s", err.s);
			free(f.s);
			free(af[i]);
		}
		free(af);
		if (amends.nmodels)
			die("%s: a model in amend/", ap.s);
		amend_used = calloc(amends.namends + 1, sizeof *amend_used);
		free(ap.s);
		free(err.s);
	}

	clock_t t0 = clock();
	size_t done = 0, tdps = 0, tmaps = 0;
	tuya_sa_t regx = { 0 }, regl = { 0 };   /* registry.c: the externs, the list */
	tuya_catrows_t *devs = bycat ? calloc(nf + 1, sizeof *devs) : NULL;
	for (size_t i = 0; i < nf; i++) {
		tuya_catrows_t dv;
		int rc;
		{
			tuya_dfile_t df = { 0 };
			tuya_sa_t f = { 0 }, err = { 0 };
			tuya_sa_printf(&f, "%s/%s", devdir, files[i]);
			if (tuya_dfile_read(&df, f.s, &err) != 0)
				die("%s", err.s);
			if (df.nmodels != 1 || df.namends)
				die("%s: a file of db/ holds one model and nothing else", f.s);
			const tuya_dmodel_t *mo = &df.models[0];
			if (strncmp(files[i], mo->stem, strlen(files[i]) - el) != 0
			    || strlen(mo->stem) != strlen(files[i]) - el)
				die("%s: the model is named %s", f.s, mo->stem);
			tuya_damend_t *mine = calloc(amends.namends + 1, sizeof *mine);
			size_t nm = 0;
			for (size_t k = 0; k < amends.namends; k++) {
				const tuya_damend_t *x = &amends.amends[k];
				if (strcmp(x->stem, mo->stem) != 0)
					continue;
				amend_used[k] = 1;
				/* every dp it names is a dp of the model */
				for (size_t j = 0; j < x->ndps; j++) {
					int found = 0;
					for (size_t ei = 0; ei < mo->nents && !found; ei++)
						for (size_t di = 0; di < mo->ents[ei].ndps && !found; di++)
							found = tuya_dval_num(&mo->ents[ei].dps[di].id) == tuya_dval_num(&x->dps[j].id)
							    && strcmp(mo->ents[ei].dps[di].name, x->dps[j].name) == 0;
					if (!found)
						die("amend %s: the model has no dp %lld %s", x->stem,
						    tuya_dval_num(&x->dps[j].id), x->dps[j].name);
				}
				mine[nm++] = *x;
			}
			tuya_sa_t berr = { 0 };
			rc = tuya_catrows_build(&dv, mo, mine, nm, &berr);
			if (rc == -2) {
				fprintf(stderr, "gencat: %s: %s\n", mo->stem, berr.s);
				key_clashes++;
			}
			free(berr.s);
			free(mine);
			tuya_dfile_free(&df);
			free(f.s);
			free(err.s);
		}
		if (rc != 0) {
			tuya_catrows_free(&dv);
			continue;
		}
		done++;
		tuya_sa_printf(&regx, "extern const tuya_cat_device_t tuya_cat_dev_%s;\n", dv.csym);
		tuya_sa_printf(&regl, "\t&tuya_cat_dev_%s,\n", dv.csym);
		tdps += dv.ndps;
		tmaps += dv.nmaps;
		if (bycat) {
			devs[done - 1] = dv;
		} else {
			tuya_sa_t c = { 0 }, f = { 0 };
			tuya_sa_printf(&c, "Device: %s", dv.stem);
			tuya_sa_printf(&f, "%s/device_%s.c", outdir, dv.csym);
			write_unit(&dv, 1, c.s, f.s, outdir);
			free(c.s);
			free(f.s);
			tuya_catrows_free(&dv);
		}
	}
	if (bycat) {
		/* categories in order of first appearance; one unit each */
		char **cats = calloc(done + 1, sizeof *cats);
		size_t nc = 0;
		for (size_t i = 0; i < done; i++) {
			size_t c = 0;
			while (c < nc && strcmp(cats[c], devs[i].category) != 0)
				c++;
			if (c == nc)
				cats[nc++] = devs[i].category;
		}
		tuya_catrows_t *g = calloc(done + 1, sizeof *g);
		for (size_t c = 0; c < nc; c++) {
			size_t ng = 0;
			for (size_t i = 0; i < done; i++)
				if (strcmp(devs[i].category, cats[c]) == 0)
					g[ng++] = devs[i];
			char *cs = tuya_cat_symbol(cats[c]);
			tuya_sa_t name = { 0 }, file = { 0 };
			tuya_sa_printf(&name, "Category %s: %zu devices, each a named extern.", cats[c], ng);
			tuya_sa_printf(&file, "%s/cat_%s.c", outdir, cs);
			write_unit(g, ng, name.s, file.s, outdir);
			printf("  %-20s %4zu devices\n", cats[c], ng);
			free(cs); free(name.s); free(file.s);
		}
		printf("by-category: %zu devices in %zu categories -> %zu files, %.1f s\n",
		    done, nc, nc, (double)(clock() - t0) / CLOCKS_PER_SEC);
		for (size_t i = 0; i < done; i++)
			tuya_catrows_free(&devs[i]);
		free(devs);
		free(cats);
		free(g);
	} else {
		printf("devices  : %zu in %.1f s\n", done, (double)(clock() - t0) / CLOCKS_PER_SEC);
		printf("dps      : %zu   mappings: %zu\n", tdps, tmaps);
	}
	if (key_clashes)
		die("%zu models could not be made (said above)", key_clashes);
	/* the list of every model made, for the registry (model.c): a unit of
	   its own, so that only a program that looks models up links them all */
	{
		tuya_sa_t o = { 0 }, f = { 0 };
		tuya_sa_cats(&o, "/* GENERATED by tools/gencat: every model in this catalogue,"
		    " for model.c.\n * Do not edit. */\n\n#include \"seatuya_catalog.h\"\n\n");
		tuya_sa_catb(&o, regx.s ? regx.s : "", regx.len);
		tuya_sa_cats(&o, "\nconst tuya_cat_device_t *const tuya_cat_compiled[] = {\n");
		tuya_sa_catb(&o, regl.s ? regl.s : "", regl.len);
		tuya_sa_cats(&o, "\t0\n};\n");
		tuya_sa_printf(&f, "%s/registry.c", outdir);
		write_file(f.s, &o);
		free(o.s);
		free(f.s);
		free(regx.s);
		free(regl.s);
	}
	for (size_t k = 0; k < amends.namends && !nwant; k++)
		if (!amend_used[k])
			die("amend %s: there is no such model", amends.amends[k].stem);
	tuya_dfile_free(&amends);
	free(amend_used);
	for (size_t i = 0; i < nf; i++) {
		free(files[i]);
		free(syms[i]);
	}
	free(files);
	free(syms);
	free(sorted);
	return 0;
}
