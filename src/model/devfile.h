/*
 * devfile.h -- read a file of seatuya's device database (seatuya-device(5))
 * into the models of devmodel.h, through the parser that hbnf generated
 * from grammars/seatuya-device.hbnf (device_parse.c).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef DEVFILE_H
#define DEVFILE_H

#include "devmodel.h"

typedef struct {
	tuya_dmodel_t *models;
	size_t nmodels, capmodels;
	tuya_damend_t *amends;
	size_t namends, capamends;
} tuya_dfile_t;

/*
 * Read TEXT (LEN bytes; the name PATH is for messages) into F, adding
 * to what F holds.  0, or -1 with the reason in ERR ("PATH:LINE:COL:
 * ...").
 */
int tuya_dfile_parse(tuya_dfile_t *f, const char *path, const char *text, size_t len, tuya_sa_t *err);
int tuya_dfile_read(tuya_dfile_t *f, const char *path, tuya_sa_t *err);
void tuya_dfile_free(tuya_dfile_t *f);

#endif /* DEVFILE_H */
