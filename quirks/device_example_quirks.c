/*
 * device_example_quirks.c -- worked example of a device override.
 * ====================================================================
 *
 * The TEMPLATE for special-casing one device.  Copy it to
 * device_<yourstem>_quirks.c, keep it beside the generated
 * device_<yourstem>.c, and link both.  A YAML resync regenerates the
 * data file but never this one; the generator, seeing this file, wires
 * its function into device_<yourstem>.c's .quirk field by name.
 *
 * The function MUST be named tuya_quirk_<yourstem> and be non-static,
 * so the generated file can point at it.  There is no registration and
 * no table -- the pointer is either in the struct or it is NULL.
 *
 * Use a file like this when ONE device needs MANY special cases; embed
 * tuya_is() in a helper when only a few devices tweak one helper.
 *
 * The example device (a) must be in manual mode before it accepts a
 * setpoint, and (b) reads temperature 2 C low.  Both are handled by
 * intercepting two ops and composing with the generic raw path.
 * ====================================================================
 */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_class.h"

int tuya_quirk_example(tuya_obj_t *o, int op, void *arg)
{
	switch (op) {
	case TUYA_OP_SET_TEMP: {
		tuya_arg_temp_t *a = arg;
		tuya_obj_set_raw(o, "mode", tuya_v_str("manual"));   /* prep   */
		return tuya_climate_set_temp_raw(o, a->celsius);     /* finish */
	}
	case TUYA_OP_GET_TEMP: {
		tuya_arg_temp_t *a = arg;
		a->celsius = tuya_climate_get_temp(o) + 2.0;         /* calibrate */
		return 0;
	}
	default:
		return TUYA_OP_NOT_HANDLED;   /* inherit generic behaviour */
	}
}
