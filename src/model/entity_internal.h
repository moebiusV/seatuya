/*
 * entity_internal.h -- the entity layer's state, for tests and for
 * model.c (not installed).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef ENTITY_INTERNAL_H
#define ENTITY_INTERNAL_H

#include "seatuya.h"
#include "sa.h"

/*
 * Put the last value of dp ID, as if the device had said it.  TAGGED is
 * "n:" (null), "b:1" or "b:0", "i:INTEGER", "f:NUMBER", "s:TEXT", or "-:"
 * to forget it.  TUYA_OK or TUYA_ERR_INVAL.
 */
int tuya_entity_put(tuya_device_t *dev, unsigned id, const char *tagged);
/*
 * tuya_get as a tagged value, its Python type kept: "n:" (None), "b:1",
 * "i:5", "f:5.5", "s:text"; "E" when tuya-local would raise; NULL when no
 * model, entity or property.  For test_entity.
 */
const char *tuya_entity_get_tagged(tuya_device_t *dev, const char *ent, const char *prop);
/* make the state if need be, and merge the result set into it */
void tuya_entity_merge(tuya_device_t *dev);
/* forget every dp's last value */
void tuya_entity_forget(tuya_device_t *dev);
/* the dps whose last value is known, up to CAP of them; how many */
int tuya_entity_state_ids(tuya_device_t *dev, unsigned *ids, int cap);
/* dp ID's last value: its enum tuya_value_type (-1: unknown), its string */
int tuya_entity_state_type(tuya_device_t *dev, unsigned id);
const char *tuya_entity_state_str(tuya_device_t *dev, unsigned id);


/* ---- the layers' own names; seatuya.h's calls are made of these (entity_api.c) ---- */

typedef struct tuya_cat_device tuya_model_t;

/* the registry (model.c) */
const char *tuya_mi_error(void);                       /* what went wrong last, or NULL */
const tuya_model_t *tuya_mi_at(int i);
const tuya_model_t *tuya_mi_find(const char *stem);
const tuya_model_t *tuya_mi_for_product(const char *product, int i);
const char *tuya_mi_info(const tuya_model_t *m, const char *key);
const char *tuya_mi_match(tuya_device_t *dev, const char *product);
int tuya_use_model(tuya_device_t *dev, const tuya_model_t *m);   /* a model by pointer: C only */
const tuya_model_t *tuya_mi_device(tuya_device_t *dev);

/* the entity layer (entity.c): NULL where the call has nothing to say; why: tuya_errno */
const char *tuya_ei_error(tuya_device_t *dev);
void tuya_ei_float_text(double x, tuya_sa_t *o);   /* the shortest text that reads back as X */
int tuya_ei_count(tuya_device_t *dev);
const char *tuya_ei_at(tuya_device_t *dev, int i);
const char *tuya_ei_info(tuya_device_t *dev, const char *ent, const char *key);
int tuya_ei_prop_count(tuya_device_t *dev, const char *ent);
const char *tuya_ei_prop_at(tuya_device_t *dev, const char *ent, int i);
const char *tuya_ei_prop_info(tuya_device_t *dev, const char *ent, const char *prop, const char *key);
const char *tuya_ei_get(tuya_device_t *dev, const char *ent, const char *prop);
const char *tuya_ei_set_preview(tuya_device_t *dev, const char *ent, const char *prop, const char *value);

#endif /* ENTITY_INTERNAL_H */
