/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * The calls of seatuya.h for models and entities, as a program that has
 * only the header sees them: stems and strings, a status for every call,
 * every output set, no pointer to a model.  The rules themselves are
 * tested by test_entity (against tuya-local) and test_model.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "sa.h"
#include "entity_internal.h"
#include "seatuya_class.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ran, failed;

static void
ci(const char *what, long got, long want)
{
	ran++;
	if (got != want) {
		failed++;
		printf("  FAIL %-46s got %ld want %ld\n", what, got, want);
	}
}

static void
cs(const char *what, const char *got, const char *want)
{
	ran++;
	if (strcmp(got, want) != 0) {
		failed++;
		printf("  FAIL %-46s got \"%s\" want \"%s\"\n", what, got, want);
	}
}

int
main(void)
{
	const char *srcdir = getenv("srcdir");
	char path[512];
	const char *s = NULL;
	tuya_device_t *dev = NULL;

	if (!srcdir || !*srcdir)
		srcdir = ".";
	snprintf(path, sizeof path, "%s/db/inkbird_sousvide_cooker.device", srcdir);

	/* no model yet: every call says so, and every output is "" */
	ci("new", tuya_new(&dev, "3.5"), TUYA_OK);
	ci("no model: count", tuya_entity_count(dev), TUYA_ERR_STATE);
	ci("no model: at", tuya_entity_at(dev, 0, &s), TUYA_ERR_STATE);
	cs("  output set", s, "");
	ci("no model: get", tuya_get(dev, "climate", "temperature", &s), TUYA_ERR_STATE);
	ci("no model: device_model", tuya_device_model(dev, &s), TUYA_ERR_ABSENT);
	ci("no handle: count", tuya_entity_count(NULL), TUYA_ERR_STATE);
	ci("no handle: get", tuya_get(NULL, "a", "b", &s), TUYA_ERR_STATE);
	cs("  output set", s, "");

	/* the registry, loaded from a file */
	ci("load a file", tuya_model_load(path), 1);
	ci("load a missing file", tuya_model_load("/nonexistent/x.device"), TUYA_ERR_IO);
	ci("a stem is found", tuya_model_info("inkbird_sousvide_cooker", "name", &s), TUYA_OK);
	cs("  its name", s, "Sous vide");
	ci("an unknown stem", tuya_model_info("nope", "name", &s), TUYA_ERR_ABSENT);
	ci("an unknown key", tuya_model_info("inkbird_sousvide_cooker", "nope", &s), TUYA_ERR_INVAL);
	ci("a product finds its model", tuya_model_for_product("ljrmmds82n6kln4u", 0, &s), TUYA_OK);
	cs("  its stem", s, "inkbird_sousvide_cooker");
	ci("one past the last", tuya_model_for_product("ljrmmds82n6kln4u", 99, &s), TUYA_ERR_ABSENT);
	ci("at, past the end", tuya_model_at(1000000, &s), TUYA_ERR_INVAL);
	ci("at 0", tuya_model_at(0, &s), TUYA_OK);
	ci("count is not negative", tuya_model_count() >= 1, 1);
	ci("the missing file is what went wrong", tuya_model_error(&s), TUYA_OK);

	/* a device with that model */
	ci("set the model", tuya_set_model(dev, "inkbird_sousvide_cooker"), TUYA_OK);
	ci("set an unknown model", tuya_set_model(dev, "no-such-model"), TUYA_ERR_INVAL);
	ci("the model of the device", tuya_device_model(dev, &s), TUYA_OK);
	cs("  its stem", s, "inkbird_sousvide_cooker");
	ci("entities", tuya_entity_count(dev), 7);
	ci("an entity's key", tuya_entity_at(dev, 0, &s), TUYA_OK);
	ci("past the last entity", tuya_entity_at(dev, 7, &s), TUYA_ERR_INVAL);
	cs("  output set", s, "");
	ci("no entity of that key", tuya_entity_info(dev, "nope", "kind", &s), TUYA_ERR_INVAL);
	ci("an unknown info key", tuya_entity_info(dev, "climate", "nope", &s), TUYA_ERR_INVAL);
	ci("a known info key", tuya_entity_info(dev, "climate", "kind", &s), TUYA_OK);
	ci("properties", tuya_prop_count(dev, "climate") > 0, 1);
	ci("a value never reported", tuya_get(dev, "climate", "temperature", &s), TUYA_ERR_ABSENT);
	cs("  output set", s, "");
	ci("no property of that name", tuya_get(dev, "climate", "nope", &s), TUYA_ERR_INVAL);
	/* typed values */
	ci("no value: has_value", tuya_prop_has_value(dev, "climate", "temperature"), TUYA_ERR_ABSENT);
	ci("  float is 0", tuya_prop_float(dev, "climate", "temperature") == 0.0, 1);
	ci("  int is 0", tuya_prop_int(dev, "climate", "temperature"), 0);
	ci("  bool is 0", tuya_prop_bool(dev, "climate", "temperature"), 0);
	ci("no model entity: has_value", tuya_prop_has_value(dev, "nope", "x"), TUYA_ERR_INVAL);
	ci("no handle: has_value", tuya_prop_has_value(NULL, "a", "b"), TUYA_ERR_STATE);
	ci("entity_put", tuya_entity_put(dev, 103, "i:555"), TUYA_OK);
	ci("has_value now", tuya_prop_has_value(dev, "climate", "temperature"), TUYA_OK);
	ci("float", tuya_prop_float(dev, "climate", "temperature") == 55.5, 1);
	ci("int rounds", tuya_prop_int(dev, "climate", "temperature"), 56);
	ci("bool", tuya_prop_bool(dev, "climate", "temperature"), 1);
	ci("set_float (not connected)", tuya_prop_set_float(dev, "climate", "temperature", 60.5), tuya_set(dev, "climate", "temperature", "60.5"));
	ci("set_int (not connected)", tuya_prop_set_int(dev, "climate", "temperature", 61), tuya_set(dev, "climate", "temperature", "61"));
	ci("set_bool no such", tuya_prop_set_bool(dev, "climate", "nope", 1), TUYA_ERR_INVAL);
	ci("why", tuya_entity_error(dev, &s), TUYA_OK);
	ci("  says something", *s != '\0', 1);
	/* an object by role, over the model read at run time */
	{
		tuya_obj_t *o = NULL;
		ci("obj_open", tuya_obj_open(dev, &o), TUYA_OK);
		ci("  a handle", o != NULL, 1);
		ci("has_role", tuya_obj_has_role(o, "hvac_mode"), 1);
		ci("no such role", tuya_obj_has_role(o, "nope"), 0);
		ci("set_temp offline", tuya_climate_set_temp(o, 60.5), TUYA_ERR_STATE);
		/* the object keeps the device: the caller's free does not end it */
		tuya_free(dev);
		ci("after the device handle is freed", tuya_switchable_is_on(o), -1);
		tuya_obj_free(o);
		dev = NULL;
		ci("no handle: obj_open", tuya_obj_open(NULL, &o), TUYA_ERR_STATE);
		ci("  out is NULL", o == NULL, 1);
	}
	tuya_free(dev);

	printf("%d checks, %d failures\n", ran, failed);
	return failed != 0;
}
