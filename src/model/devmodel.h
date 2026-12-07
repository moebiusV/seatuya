/*
 * devmodel.h -- a model of seatuya's device database in memory: what one
 * file of db/ (seatuya-device(5)) holds.  Internal to the library (not
 * installed): the library reads models at run time with it, and the
 * build's tools share it (tuyalocal2dev writes db/, gencat makes the C
 * catalogue from it).  Every global is tuya_-prefixed, as the library's
 * are; out of memory aborts, every other error is returned.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef DEVMODEL_H
#define DEVMODEL_H

#include <stddef.h>

#include "sa.h"

/* ---- counted strings that grow (sa.h), files, errors ---- */

int tuya_read_file(const char *path, tuya_sa_t *a);

/* ---- values ---- */

/* a raw value or a number as written: kind, and its text */
enum vkind { V_NONE, V_NULL, V_INT, V_FLOAT, V_BIG, V_TRUE, V_FALSE, V_STR };

typedef struct {
	enum vkind k;
	char *text;      /* V_STR: the string; V_INT, V_FLOAT, V_BIG: the number as written */
	long long i;     /* V_INT; V_BIG: its sign, 1 or -1 */
	double f;        /* V_FLOAT */
} tuya_dval_t;

int tuya_dval_present(const tuya_dval_t *v);      /* not absent, not null */
int tuya_dval_int_like(const tuya_dval_t *v);     /* a number, true or false */
long long tuya_dval_num(const tuya_dval_t *v);    /* as the catalogue holds it: 32 bits */
/* a number token of seatuya-device(5) as a value */
tuya_dval_t tuya_dval_number(const char *s, size_t n);
tuya_dval_t tuya_dval_copy(const tuya_dval_t *v);
void tuya_dval_free(tuya_dval_t *v);

/* ---- the model ---- */

typedef struct tuya_dmap {
	int has_raw;               /* raw given, even null */
	tuya_dval_t raw;
	int is_list;               /* raw [ ... ]: any of these */
	tuya_dval_t *list;
	size_t nlist, caplist;
	tuya_dval_t value;
	tuya_dval_t scale, step;
	int invert, invalid, hidden, deflt;
	char *redirect, *constraint, *available, *mirror;   /* NULL: absent */
	char *icon;
	tuya_dval_t icon_priority;
	int has_range, has_trange;
	tuya_dval_t rmin, rmax, tmin, tmax;
	char **sources;
	size_t nsources, capsources;
	struct tuya_dmap *conds, *maps;  /* children: conditions, then mappings */
	size_t nconds, capconds, nmaps, capmaps;
} tuya_dmap_t;

typedef struct {
	char *name;
	tuya_dval_t bytes;
	int has_range;
	tuya_dval_t min, max;
} tuya_dfield_t;

/* DP_NOPERSIST: tuya-local's persist: false (its default is true) */
enum { DP_OPTIONAL = 1, DP_HIDDEN = 2, DP_READONLY = 4, DP_NOPERSIST = 8,
	DP_SENSITIVE = 16, DP_FORCE = 32 };

typedef struct {
	tuya_dval_t id;
	int type;                  /* index in tuya_device_types[] */
	char *name, *unit, *class_;
	int flags;                 /* DP_* */
	int has_range;
	tuya_dval_t min, max;
	int has_mask;
	char *mask;
	int mask_signed, little;
	tuya_dval_t bytes, precision;
	tuya_dfield_t *fields;
	size_t nfields, capfields;
	tuya_dmap_t *maps;
	size_t nmaps, capmaps;
} tuya_ddp_t;

enum { ENT_HIDDEN = 1, ENT_UNAVAILABLE = 2 };
enum { MODE_NONE, MODE_BOX, MODE_SLIDER };

typedef struct {
	char *kind, *name, *class_, *category, *tkey, *tonly, *icon;
	char **phk, **phv;         /* translation placeholders, in order */
	size_t nph, capph;
	int hidden;                /* 0, ENT_HIDDEN or ENT_UNAVAILABLE */
	int deprecated;
	char *depr;                /* the replacement, or NULL */
	int mode;
	tuya_dval_t icon_priority;
	tuya_ddp_t *dps;
	size_t ndps, capdps;
} tuya_dent_t;

typedef struct {
	char *id, *manufacturer, *model, *model_id;
} tuya_dprod_t;

typedef struct {
	char *stem;
	char *name, *legacy, *origin, *origin_ver, *checksum;
	tuya_dprod_t *prods;
	size_t nprods, capprods;
	tuya_dent_t *ents;
	size_t nents, capents;
} tuya_dmodel_t;

/* amend STEM { dp ID NAME { map ... } }: maps added to a model's dp */
typedef struct {
	tuya_dval_t id;
	char *name;
	char **sources;
	size_t nsources, capsources;
	tuya_dmap_t *maps;
	size_t nmaps, capmaps;
} tuya_damend_dp_t;

typedef struct {
	char *stem;
	char **sources;
	size_t nsources, capsources;
	tuya_damend_dp_t *dps;
	size_t ndps, capdps;
} tuya_damend_t;

extern const char *const tuya_device_types[];   /* "string" ... "unixtime", 0 */

void tuya_dmap_free(tuya_dmap_t *m);
void tuya_dmodel_free(tuya_dmodel_t *m);
void tuya_damend_free(tuya_damend_t *a);

/* new items, zeroed, at the end of each list */
tuya_dmap_t *tuya_dmap_add(tuya_dmap_t **v, size_t *n, size_t *cap);
tuya_ddp_t *tuya_ddp_add(tuya_dent_t *e);
tuya_dent_t *tuya_dent_add(tuya_dmodel_t *m);
tuya_dprod_t *tuya_dprod_add(tuya_dmodel_t *m);
tuya_dfield_t *tuya_dfield_add(tuya_ddp_t *d);
void tuya_strlist_add(char ***v, size_t *n, size_t *cap, const char *s);

/*
 * The text of a model in its one canonical form.  Its line "checksum"
 * is left out (DW_NONE), holds the SHA-256 of the rest of the text
 * (DW_COMPUTE: what an importer writes), or holds m->checksum as it was
 * read (DW_KEEP: a reformatted file still shows that it was edited).
 * tuya_text_checksum is the checksum of a file's text as it is, its checksum
 * line left out, "sha256:<hex>": equal to the one written in it when the
 * file is as the importer wrote it.
 */
enum { DW_NONE, DW_COMPUTE, DW_KEEP };
void tuya_dmodel_write(const tuya_dmodel_t *m, int checksum, tuya_sa_t *out);
void tuya_damend_write(const tuya_damend_t *a, tuya_sa_t *out);
void tuya_text_checksum(const char *text, size_t len, tuya_sa_t *out);

#endif /* DEVMODEL_H */
