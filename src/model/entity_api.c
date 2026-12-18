/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * entity_api.c -- the calls of seatuya.h for models and entities, made of
 * the layers' own functions (entity.c, model.c) on the rules of the API:
 * an int status, every string through a const char ** output that is
 * always set ("" when there is nothing), no model pointer crossing, a
 * model named by its stem.
 *
 * The layers keep the pointer-returning form of the version-2 tree, which
 * their tests use; here NULL becomes a code: why a call has nothing is
 * the handle's last error (tuya_errno).
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "device_link.h"
#include "entity_internal.h"

#include <errno.h>
#include <stdio.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* the code for a call that gave NULL: no value now is ABSENT, no model is
   STATE, anything else the call's own */
static int
why(tuya_device_t *dev)
{
	if (!dev)
		return TUYA_ERR_STATE;
	int e = tuya_errno(dev);
	if (e == TUYA_ERR_STATE && tuya_mi_device(dev))
		return TUYA_ERR_ABSENT;
	return e < 0 ? e : TUYA_ERR_ABSENT;
}

static int
give(tuya_device_t *dev, const char *s, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = s ? s : "";
	return s ? TUYA_OK : why(dev);
}

int
tuya_entity_count(tuya_device_t *dev)
{
	int n = tuya_ei_count(dev);
	return n > 0 ? n : (tuya_mi_device(dev) ? 0 : why(dev));
}

int
tuya_entity_at(tuya_device_t *dev, int i, const char **out)
{
	return give(dev, tuya_ei_at(dev, i), out);
}

int
tuya_entity_info(tuya_device_t *dev, const char *ent, const char *key, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const char *s = tuya_ei_info(dev, ent, key);
	*out = s ? s : "";
	if (s)
		return TUYA_OK;
	return dev && tuya_mi_device(dev) && tuya_errno(dev) == TUYA_OK ? TUYA_ERR_INVAL : why(dev);
}

int
tuya_prop_count(tuya_device_t *dev, const char *ent)
{
	int n = tuya_ei_prop_count(dev, ent);
	if (n > 0)
		return n;
	return dev && tuya_errno(dev) < 0 ? tuya_errno(dev) : 0;
}

int
tuya_prop_at(tuya_device_t *dev, const char *ent, int i, const char **out)
{
	return give(dev, tuya_ei_prop_at(dev, ent, i), out);
}

int
tuya_prop_info(tuya_device_t *dev, const char *ent, const char *prop, const char *key,
    const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const char *s = tuya_ei_prop_info(dev, ent, prop, key);
	*out = s ? s : "";
	if (s)
		return TUYA_OK;
	return dev && tuya_mi_device(dev) && tuya_errno(dev) == TUYA_OK ? TUYA_ERR_INVAL : why(dev);
}

int
tuya_get(tuya_device_t *dev, const char *ent, const char *prop, const char **out)
{
	return give(dev, tuya_ei_get(dev, ent, prop), out);
}

int
tuya_set_preview(tuya_device_t *dev, const char *ent, const char *prop, const char *value,
    const char **out)
{
	return give(dev, tuya_ei_set_preview(dev, ent, prop, value), out);
}

int
tuya_entity_error(tuya_device_t *dev, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const char *s = dev ? tuya_ei_error(dev) : NULL;
	*out = s ? s : "";
	return s ? TUYA_OK : TUYA_ERR_ABSENT;
}

/* ---- a property as the type it has ---- */

/* the text of a value as a double, or a code: a number, or True and False as 1 and 0 */
static int
value_number(tuya_device_t *dev, const char *ent, const char *prop, double *x, int *integral)
{
	const char *s = tuya_ei_get(dev, ent, prop);
	if (!s)
		return why(dev);
	if (strcmp(s, "True") == 0 || strcmp(s, "true") == 0 || strcmp(s, "False") == 0
	    || strcmp(s, "false") == 0) {
		*x = (s[0] == 'T' || s[0] == 't') ? 1.0 : 0.0;
		*integral = 1;
		return TUYA_OK;
	}
	char *end = NULL;
	errno = 0;
	double v = tuya_strtod(s, &end);
	if (end == s || *end != '\0' || errno != 0 || !isfinite(v))
		return TUYA_ERR_INVAL;
	*x = v;
	*integral = strpbrk(s, ".eEn") == NULL;
	return TUYA_OK;
}

int
tuya_prop_has_value(tuya_device_t *dev, const char *ent, const char *prop)
{
	const char *s = tuya_ei_get(dev, ent, prop);
	return s ? TUYA_OK : why(dev);
}

double
tuya_prop_float(tuya_device_t *dev, const char *ent, const char *prop)
{
	double x = 0.0;
	int integral;
	return value_number(dev, ent, prop, &x, &integral) == TUYA_OK ? x : 0.0;
}

int32_t
tuya_prop_int(tuya_device_t *dev, const char *ent, const char *prop)
{
	double x = tuya_prop_float(dev, ent, prop);
	if (x >= (double)INT32_MAX)
		return INT32_MAX;
	if (x <= (double)INT32_MIN)
		return INT32_MIN;
	return (int32_t)lround(x);
}

int
tuya_prop_bool(tuya_device_t *dev, const char *ent, const char *prop)
{
	return tuya_prop_float(dev, ent, prop) != 0.0;
}

int
tuya_prop_set_float(tuya_device_t *dev, const char *ent, const char *prop, double value)
{
	if (!isfinite(value))
		return dev ? tuya_set(dev, ent, prop, "nan") : TUYA_ERR_STATE;   /* the layer refuses it */
	tuya_sa_t t = { 0 };
	tuya_ei_float_text(value, &t);
	int rc = tuya_set(dev, ent, prop, t.s ? t.s : "0.0");
	tuya_sa_free(&t);
	return rc;
}

int
tuya_prop_set_int(tuya_device_t *dev, const char *ent, const char *prop, int32_t value)
{
	char b[24];
	snprintf(b, sizeof b, "%ld", (long)value);
	return tuya_set(dev, ent, prop, b);
}

int
tuya_prop_set_bool(tuya_device_t *dev, const char *ent, const char *prop, int value)
{
	return tuya_set(dev, ent, prop, value ? "true" : "false");
}

/* ---- the registry, by stem ---- */

int
tuya_model_at(int i, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const tuya_model_t *m = tuya_mi_at(i);
	const char *s = m ? tuya_mi_info(m, "stem") : NULL;
	*out = s ? s : "";
	return s ? TUYA_OK : TUYA_ERR_INVAL;
}

int
tuya_model_for_product(const char *product, int i, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const tuya_model_t *m = product ? tuya_mi_for_product(product, i) : NULL;
	const char *s = m ? tuya_mi_info(m, "stem") : NULL;
	*out = s ? s : "";
	return s ? TUYA_OK : TUYA_ERR_ABSENT;
}

int
tuya_model_info(const char *stem, const char *key, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const tuya_model_t *m = stem ? tuya_mi_find(stem) : NULL;
	*out = "";
	if (!m)
		return TUYA_ERR_ABSENT;
	const char *s = key ? tuya_mi_info(m, key) : NULL;
	if (!s)
		return TUYA_ERR_INVAL;
	*out = s;
	return TUYA_OK;
}

int
tuya_model_error(const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const char *s = tuya_mi_error();
	*out = s ? s : "";
	return s ? TUYA_OK : TUYA_ERR_ABSENT;
}

int
tuya_match_model(tuya_device_t *dev, const char *product, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const char *s = dev ? tuya_mi_match(dev, product) : NULL;
	*out = s ? s : "";
	return s ? TUYA_OK : (dev ? TUYA_ERR_ABSENT : TUYA_ERR_STATE);
}

int
tuya_device_model(tuya_device_t *dev, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	const tuya_model_t *m = dev ? tuya_mi_device(dev) : NULL;
	const char *s = m ? tuya_mi_info(m, "stem") : NULL;
	*out = s ? s : "";
	return s ? TUYA_OK : (dev ? TUYA_ERR_ABSENT : TUYA_ERR_STATE);
}
