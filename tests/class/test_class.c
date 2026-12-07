/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * The class layer (seatuya_class.h) without a wire: a device handle bound to
 * the Inkbird ISV-300W's catalogue entry, the roles it resolves, and what the
 * codec makes of a temperature.  The layers under it are tested by
 * test_catalog, test_codec and test_bf; writing to a device is the examples'.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "seatuya_class.h"

#include <stdio.h>
#include <string.h>

extern const tuya_cat_device_t tuya_cat_dev_inkbird_sousvide_cooker;

static int ran, failed;

static void
ci(const char *what, long got, long want)
{
	ran++;
	if (got != want) {
		failed++;
		printf("  FAIL %-44s got %ld want %ld\n", what, got, want);
	}
}

int
main(void)
{
	tuya_device_t *dev = NULL;
	uint16_t dp = 0;
	int32_t raw = 0;

	ci("new", tuya_new(&dev, "3.5"), TUYA_OK);
	tuya_obj_t *o = tuya_obj_new(dev, &tuya_cat_dev_inkbird_sousvide_cooker);
	ci("an object", o != NULL, 1);
	ci("its device", tuya_obj_device(o) == dev, 1);
	ci("its catalogue entry", tuya_obj_cat(o) == &tuya_cat_dev_inkbird_sousvide_cooker, 1);
	ci("it is a climate device", tuya_obj_class(o), TUYA_CLASS_CLIMATE);
	ci("the class has a name", strcmp(tuya_class_name(TUYA_CLASS_CLIMATE), "ClimateDevice"), 0);
	ci("a role that exists", tuya_obj_has_role(o, "temperature"), 1);
	ci("a role that does not", tuya_obj_has_role(o, "no_such_role"), 0);
	ci("its dp", tuya_obj_role_dp(o, "temperature") > 0, 1);
	ci("it is that device", tuya_is(o, "inkbird_sousvide_cooker"), 1);
	ci("it is not another", tuya_is(o, "arlec_pb88uha_s2_switch"), 0);

	ci("55.5 C encodes", tuya_climate_encode_temp(o, 55.5, &dp, &raw), 0);
	ci("  to the temperature dp", dp, tuya_obj_role_dp(o, "temperature"));
	ci("  at the scale of the catalogue", raw, 555);

	ci("no object", tuya_climate_encode_temp(NULL, 55.5, &dp, &raw), TUYA_ERR_INVAL);
	ci("no handle: a role reads as invalid", tuya_obj_role_dp(NULL, "temperature") < 0, 1);
	tuya_obj_free(o);
	tuya_free(dev);

	printf("%d checks, %d failures\n", ran, failed);
	return failed != 0;
}
