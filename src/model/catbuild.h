/*
 * catbuild.h -- a model of seatuya-device(5) made into the tables of
 * seatuya_catalog.h.  Internal to the library (not installed).
 *
 * One builder for both uses: gencat prints the rows as C initializers
 * (the compiled catalogue), and the library makes them into a
 * tuya_cat_device_t in memory (a model loaded at run time).  Each row is
 * the record's fields as numbers, in the order of seatuya_catalog.h, so
 * the C compiler's conversion of an initializer and tuya_catrows_device's
 * conversion of a row are the same.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef CATBUILD_H
#define CATBUILD_H

#include "devmodel.h"
#include "seatuya_catalog.h"

enum { TUYA_MAPW = 28, TUYA_DPW = 15, TUYA_ENTW = 12, TUYA_VALW = 5, TUYA_FMTW = 5,
	TUYA_PRODW = 4 };
typedef struct { long long f[TUYA_MAPW]; } tuya_maprow_t;
typedef struct { long long f[TUYA_DPW]; } tuya_dprow_t;
typedef struct { long long f[TUYA_ENTW]; } tuya_entrow_t;
typedef struct { long long f[TUYA_VALW]; } tuya_valrow_t;
typedef struct { long long f[TUYA_FMTW]; } tuya_fmtrow_t;
typedef struct { long long f[TUYA_PRODW]; } tuya_prodrow_t;

typedef struct {
	char *stem;
	char *csym;
	char *category;   /* the first entity's kind */
	tuya_sa_t blob;   /* the strings, each ended by NUL; offset 0 is "" */
	size_t name_off, legacy_off;
	tuya_maprow_t *maps;
	size_t nmaps, capmaps;
	tuya_dprow_t *dps;
	size_t ndps, capdps;
	tuya_entrow_t *ents;
	size_t nents, capents;
	tuya_valrow_t *vals;
	size_t nvals, capvals;
	tuya_fmtrow_t *fmts;
	size_t nfmts, capfmts;
	tuya_prodrow_t *prods;
	size_t nprods, capprods;
} tuya_catrows_t;

/*
 * The rows of model MO with the NAM amends AM applied (their maps added
 * after those of the dp with the same id and name).  0; -1 when the model
 * has no entities (it is skipped); -2 on an error, said in ERR (two
 * entities with one key, a name whose slug would need transliteration).
 */
int tuya_catrows_build(tuya_catrows_t *rows, const tuya_dmodel_t *mo,
    const tuya_damend_t *am, size_t nam, tuya_sa_t *err);
void tuya_catrows_free(tuya_catrows_t *rows);

/* a stem as a C identifier: [^A-Za-z0-9_] made _, and _ before a digit */
char *tuya_cat_symbol(const char *stem);

/*
 * The rows as a model in memory, each part allocated; NULL, with the
 * reason in ERR, when a field does not fit its record (the strings over
 * 64 KiB, more than 65535 rows, a number too big for its field), which
 * the compiled catalogue leaves to the C compiler.  Freed with
 * tuya_cat_device_free (only a model made here).
 */
tuya_cat_device_t *tuya_catrows_device(const tuya_catrows_t *rows, tuya_sa_t *err);
void tuya_cat_device_free(tuya_cat_device_t *d);

/* every model of the compiled catalogue, NULL-ended (catalog.d/registry.c,
   written by gencat) */
extern const tuya_cat_device_t *const tuya_cat_compiled[];

/* model.c: forget every run-time model and the registry's indexes (for
   tests and leak checkers; not thread-safe, no model may be in use) */
void tuya_model_registry_free(void);

#endif /* CATBUILD_H */
