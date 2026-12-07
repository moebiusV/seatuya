/*
 * seatuya device classes -- implementation.  See seatuya_class.h.
 *
 * A tuya_obj binds a live device to its catalogue entry.  The generic
 * role API (encode/set/get) runs the codec transducer; every class
 * verb is thin sugar over it -- turn_on is set("switch", true),
 * set_temperature is a unit-convert plus set("temperature", ...).  A
 * per-device dispatch override is consulted first and falls through on
 * TUYA_OP_NOT_HANDLED, so the generic path serves the common case and
 * a non-regular device special-cases only what it must.
 */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_class.h"
#include "sa.h"
#include "device_link.h"
#include "entity_internal.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* data point IDX's text, or NULL when the call has none (tuya_dp_str_at gives a status) */
static const char *
dp_text(const tuya_device_t *dev, int idx)
{
	const char *s = "";
	return tuya_dp_str_at(dev, idx, &s) == TUYA_OK ? s : NULL;
}

struct tuya_obj {
	int                       retained;   /* holds a use of the device: tuya_obj_open */
	tuya_device_t            *dev;
	const tuya_cat_device_t  *cat;
	tuya_class_t              cls;
};

/* ---- class inference & naming ----------------------------------- */

static const struct { const char *cat; tuya_class_t cls; const char *name; }
CLASS_TABLE[] = {
	{ "switch",      TUYA_CLASS_OUTLET,        "OutletDevice"          },
	{ "light",       TUYA_CLASS_BULB,          "BulbDevice"            },
	{ "cover",       TUYA_CLASS_COVER,         "CoverDevice"           },
	{ "climate",     TUYA_CLASS_CLIMATE,       "ClimateDevice"         },
	{ "remote",      TUYA_CLASS_IR_REMOTE,     "IRRemoteControlDevice" },
	{ "fan",         TUYA_CLASS_FAN,           "FanDevice"             },
	{ "sensor",      TUYA_CLASS_SENSOR,        "SensorDevice"          },
	{ "humidifier",  TUYA_CLASS_HUMIDIFIER,    "HumidifierDevice"      },
	{ "vacuum",      TUYA_CLASS_VACUUM,        "VacuumDevice"          },
	{ "water_heater",TUYA_CLASS_WATER_HEATER,  "WaterHeaterDevice"     },
	{ "valve",       TUYA_CLASS_VALVE,         "ValveDevice"           },
	{ "lock",        TUYA_CLASS_LOCK,          "LockDevice"            },
	{ "button",      TUYA_CLASS_BUTTON,        "ButtonDevice"          },
	{ "siren",       TUYA_CLASS_SIREN,         "SirenDevice"           },
	{ "number",      TUYA_CLASS_NUMBER,        "NumberDevice"          },
	{ "select",      TUYA_CLASS_SELECT,        "SelectDevice"          },
	{ "text",        TUYA_CLASS_TEXT,          "TextDevice"            },
	{ "event",       TUYA_CLASS_EVENT,         "EventDevice"           },
	{ "binary_sensor",TUYA_CLASS_BINARY_SENSOR,"BinarySensorDevice"    },
	{ "alarm_control_panel", TUYA_CLASS_ALARM, "AlarmControlPanelDevice"},
	{ "lawn_mower",  TUYA_CLASS_LAWN_MOWER,    "LawnMowerDevice"       },
	{ "camera",      TUYA_CLASS_CAMERA,        "DoorbellDevice"        },
	{ NULL, TUYA_CLASS_UNKNOWN, "UnknownDevice" }
};

static tuya_class_t class_of(const tuya_cat_device_t *cat)
{
	const char *c; int i;
	if (!cat || cat->n_ents == 0) return TUYA_CLASS_UNKNOWN;
	c = tuya_cat_str(cat, cat->ents[0].type);
	if (!c) return TUYA_CLASS_UNKNOWN;
	for (i = 0; CLASS_TABLE[i].cat; i++)
		if (strcmp(CLASS_TABLE[i].cat, c) == 0) return CLASS_TABLE[i].cls;
	return TUYA_CLASS_UNKNOWN;
}

const char *tuya_class_name(tuya_class_t c)
{
	int i;
	for (i = 0; CLASS_TABLE[i].cat; i++)
		if (CLASS_TABLE[i].cls == c) return CLASS_TABLE[i].name;
	return "UnknownDevice";
}

/* ---- lifecycle -------------------------------------------------- */

tuya_obj_t *tuya_obj_new(tuya_device_t *dev, const tuya_cat_device_t *cat)
{
	tuya_obj_t *o = calloc(1, sizeof *o);
	if (!o) return NULL;
	o->dev = dev; o->cat = cat; o->cls = class_of(cat);
	return o;
}
void tuya_obj_free(tuya_obj_t *o)
{
	if (!o) return;
	if (o->retained) tuya_free(o->dev);
	free(o);
}

/* the object of a device that has a model (tuya_set_model, tuya_use_model): the FFI way,
 * no catalogue pointer; the model is the registry's and outlives the object */
int tuya_obj_open(tuya_device_t *dev, tuya_obj_t **out)
{
	const tuya_model_t *m;
	if (!out) return TUYA_ERR_INVAL;
	*out = NULL;
	if (!dev) return TUYA_ERR_STATE;
	m = tuya_mi_device(dev);
	if (!m) return TUYA_ERR_STATE;
	*out = tuya_obj_new(dev, m);
	if (!*out) return TUYA_ERR_NOMEM;
	(*out)->retained = 1;
	tuya_device_retain(dev);   /* the object may outlive the handle the caller frees */
	return TUYA_OK;
}
tuya_class_t tuya_obj_class(const tuya_obj_t *o) { return o ? o->cls : TUYA_CLASS_UNKNOWN; }
tuya_device_t *tuya_obj_device(const tuya_obj_t *o) { return o ? o->dev : NULL; }
const tuya_cat_device_t *tuya_obj_cat(const tuya_obj_t *o) { return o ? o->cat : NULL; }

/* Consult the device's override (a pointer in its catalogue struct,
 * set by the generator when a device_<stem>_quirks.c exists).  If it is
 * NULL, or returns TUYA_OP_NOT_HANDLED, the generic path runs. */
static int try_override(tuya_obj_t *o, int op, void *arg, int *out)
{
	int r;
	if (!o || !o->cat || !o->cat->quirk) return 0;
	r = o->cat->quirk(o, op, arg);
	if (r == TUYA_OP_NOT_HANDLED) return 0;
	*out = r; return 1;
}

/* ---- role resolution -------------------------------------------- */

int tuya_obj_role_dp(const tuya_obj_t *o, const char *role)
{
	int dp;
	if (!o || !o->cat || !role) return -1;
	dp = tuya_cat_dp_by_name(o->cat, role);
	return dp ? dp : -1;
}
int tuya_obj_has_role(const tuya_obj_t *o, const char *role)
{ return tuya_obj_role_dp(o, role) > 0; }

/* Is this the named device?  For embedding a special case directly in
 * a helper when only a few devices need it:
 *     if (tuya_is(o, "weird_heater")) return ... special ...;
 * Clear and local -- no override function, no table.  Reserve the
 * escape-hatch override (quirks.c) for devices needing MANY special
 * cases, where grouping them in one function reads better. */
int tuya_is(const tuya_obj_t *o, const char *stem)
{
	return o && o->cat && o->cat->config && stem &&
	       strcmp(o->cat->config, stem) == 0;
}

/* first matching role from a NULL-terminated alias list, 0 if none */
static int first_role(const tuya_obj_t *o, const char *const *aliases)
{
	int i, dp;
	for (i = 0; aliases[i]; i++)
		if ((dp = tuya_cat_dp_by_name(o->cat, aliases[i])) != 0) return dp;
	return 0;
}

/* ---- generic role API (codec-backed) ---------------------------- */

int tuya_obj_encode(const tuya_obj_t *o, const char *role,
                    tuya_value_t v, tuya_wire_t *out)
{
	int dp;
	if (!o || !o->cat || !role || !out) return TUYA_ERR_INVAL;
	dp = tuya_cat_dp_by_name(o->cat, role);
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_codec_encode(o->cat, (uint16_t)dp, v, out) == 0
	       ? 0 : TUYA_ERR_INVAL;
}

static int write_wire(tuya_device_t *dev, uint16_t dp, const tuya_wire_t *w)
{
	switch (w->k) {
	case TUYA_W_BOOL: return tuya_set_bool(dev, dp, w->b);
	case TUYA_W_INT:  return tuya_set_int(dev, dp, w->i);
	case TUYA_W_STR:  return tuya_set_str(dev, dp, w->s);
	}
	return TUYA_ERR_INVAL;
}

int tuya_obj_set_raw(tuya_obj_t *o, const char *role, tuya_value_t v)
{
	int dp; tuya_wire_t w;
	if (!o || !o->cat || !role) return TUYA_ERR_INVAL;
	dp = tuya_cat_dp_by_name(o->cat, role);
	if (!dp) return TUYA_ERR_INVAL;
	if (tuya_codec_encode(o->cat, (uint16_t)dp, v, &w) != 0) return TUYA_ERR_INVAL;
	return write_wire(o->dev, (uint16_t)dp, &w);
}

int tuya_obj_set(tuya_obj_t *o, const char *role, tuya_value_t v)
{
	int ov;
	tuya_arg_role_t arg; arg.role = role; arg.value = v;
	if (try_override(o, TUYA_OP_SET_ROLE, &arg, &ov)) return ov;
	return tuya_obj_set_raw(o, role, v);
}

/* set a value on an already-resolved dp (avoids a name round-trip) */
static int set_dp(tuya_obj_t *o, int dp, tuya_value_t v)
{
	tuya_wire_t w;
	if (tuya_codec_encode(o->cat, (uint16_t)dp, v, &w) != 0) return TUYA_ERR_INVAL;
	return write_wire(o->dev, (uint16_t)dp, &w);
}

/* guard state: current raw value of a dp, from the device's last status */
static const char *obj_raw(void *ctx, uint16_t dp_id)
{
	tuya_obj_t *o = ctx;
	int idx = tuya_dp_index(o->dev, dp_id);
	return idx < 0 ? NULL : dp_text(o->dev, idx);
}

int tuya_obj_get_raw(tuya_obj_t *o, const char *role, tuya_value_t *out)
{
	int dp, idx; const char *raw;
	tuya_guard_state_t st;
	if (!o || !o->cat || !role || !out) return TUYA_ERR_INVAL;
	dp = tuya_cat_dp_by_name(o->cat, role);
	if (!dp) return TUYA_ERR_INVAL;
	idx = tuya_dp_index(o->dev, (uint16_t)dp);
	if (idx < 0) return TUYA_ERR_INVAL;
	raw = dp_text(o->dev, idx);
	if (!raw) return TUYA_ERR_INVAL;
	st.get = obj_raw; st.ctx = o;
	return tuya_codec_decode(o->cat, (uint16_t)dp, raw, &st, out) == 0
	       ? 0 : TUYA_ERR_INVAL;
}

int tuya_obj_get(tuya_obj_t *o, const char *role, tuya_value_t *out)
{
	int ov;
	tuya_arg_role_t arg; arg.role = role; arg.value = tuya_v_none();
	if (try_override(o, TUYA_OP_GET_ROLE, &arg, &ov)) {
		if (ov == 0 && out) *out = arg.value;   /* override filled it */
		return ov;
	}
	return tuya_obj_get_raw(o, role, out);
}

double tuya_obj_get_num(tuya_obj_t *o, const char *role)
{
	tuya_value_t v;
	if (tuya_obj_get(o, role, &v) != 0) return NAN;
	if (v.t == TUYA_V_FLOAT) return v.u.f;
	if (v.t == TUYA_V_INT)   return (double)v.u.i;
	if (v.t == TUYA_V_BOOL)  return v.u.b;
	return NAN;
}
const char *tuya_obj_get_text(tuya_obj_t *o, const char *role)
{
	static tuya_value_t v;           /* borrowed .rodata string */
	if (tuya_obj_get(o, role, &v) != 0) return NULL;
	return v.t == TUYA_V_STR ? v.u.s : NULL;
}
int tuya_obj_get_bool(tuya_obj_t *o, const char *role)
{
	tuya_value_t v;
	if (tuya_obj_get(o, role, &v) != 0) return -1;
	if (v.t == TUYA_V_BOOL) return v.u.b;
	if (v.t == TUYA_V_INT)  return v.u.i != 0;
	return -1;
}

/* ---- Switchable mixin ------------------------------------------- */

static const char *const SWITCH_ROLES[] = { "switch","switch_1","power",NULL };

static int switch_write(tuya_obj_t *o, int on)
{
	int ov, dp;
	if (try_override(o, on?TUYA_OP_TURN_ON:TUYA_OP_TURN_OFF, NULL, &ov)) return ov;
	dp = first_role(o, SWITCH_ROLES);
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_bool(o->dev, (uint16_t)dp, on?1:0);
}
int tuya_switchable_on(tuya_obj_t *o)  { return switch_write(o,1); }
int tuya_switchable_off(tuya_obj_t *o) { return switch_write(o,0); }
int tuya_switchable_is_on(tuya_obj_t *o)
{
	int dp = first_role(o, SWITCH_ROLES), idx;
	if (!dp) return -1;
	idx = tuya_dp_index(o->dev, (uint16_t)dp);
	if (idx < 0 || tuya_dp_type_at(o->dev, idx) != TUYA_VAL_BOOL) return -1;
	return tuya_dp_int_at(o->dev, idx) ? 1 : 0;
}
int tuya_switchable_toggle(tuya_obj_t *o)
{
	int on = tuya_switchable_is_on(o);
	if (on < 0) return TUYA_ERR_INVAL;
	return switch_write(o, !on);
}

/* ---- Dimmable mixin (percent <-> raw range) --------------------- */

static const char *const BRIGHT_ROLES[] = { "brightness","brightness_1",NULL };

static int pct_to_range(const tuya_obj_t *o, int dp, int pct)
{
	int lo, hi;
	if (pct < 0) pct = 0;
	if (pct > 100) pct = 100;
	if (tuya_cat_dp_range(o->cat, (uint16_t)dp, &lo, &hi) != 0) { lo = 0; hi = 100; }
	return lo + (int)lround((hi - lo) * (pct / 100.0));
}
static int range_to_pct(const tuya_obj_t *o, int dp, long raw)
{
	int lo, hi;
	if (tuya_cat_dp_range(o->cat, (uint16_t)dp, &lo, &hi) != 0) { lo = 0; hi = 100; }
	if (hi == lo) return 0;
	return (int)lround((raw - lo) * 100.0 / (hi - lo));
}
int tuya_dimmable_set_percent(tuya_obj_t *o, int pct)
{
	int ov, dp = first_role(o, BRIGHT_ROLES);
	tuya_arg_pct_t arg; arg.percent = pct;
	if (try_override(o, TUYA_OP_SET_BRIGHTNESS, &arg, &ov)) return ov;
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_int(o->dev, (uint16_t)dp, pct_to_range(o, dp, pct));
}
int tuya_dimmable_get_percent(tuya_obj_t *o)
{
	int dp = first_role(o, BRIGHT_ROLES), idx;
	if (!dp) return -1;
	idx = tuya_dp_index(o->dev, (uint16_t)dp);
	if (idx < 0) return -1;
	return range_to_pct(o, dp, tuya_dp_int_at(o->dev, idx));
}

/* ---- ModeSettable ----------------------------------------------- */

int tuya_mode_set(tuya_obj_t *o, const char *role, const char *mode)
{ return tuya_obj_set(o, role, tuya_v_str(mode)); }

/* ---- ClimateDevice ---------------------------------------------- */

static int unit_is_fahrenheit(const char *u)
{ if (!u) return 0; while (*u && *u < 'A') u++; return *u=='F' || *u=='f'; }

int tuya_climate_encode_temp(const tuya_obj_t *o, double celsius,
                             uint16_t *dp_out, int32_t *raw_out)
{
	int dp; const char *unit; double v; tuya_wire_t w;
	if (!o || !o->cat) return TUYA_ERR_INVAL;
	dp = tuya_cat_dp_by_name(o->cat, "temperature");
	if (!dp) return TUYA_ERR_INVAL;
	unit = tuya_cat_dp_unit(o->cat, (uint16_t)dp);
	v = unit_is_fahrenheit(unit) ? celsius*9.0/5.0+32.0 : celsius;
	if (tuya_codec_encode(o->cat, (uint16_t)dp, tuya_v_float(v), &w) != 0)
		return TUYA_ERR_INVAL;
	if (dp_out)  *dp_out  = (uint16_t)dp;
	if (raw_out) *raw_out = (w.k==TUYA_W_INT) ? w.i : (w.b?1:0);
	return 0;
}
int tuya_climate_set_temp_raw(tuya_obj_t *o, double celsius)
{
	uint16_t dp; int32_t raw; int rc;
	rc = tuya_climate_encode_temp(o, celsius, &dp, &raw);
	if (rc) return rc;
	return tuya_set_int(o->dev, dp, raw);
}
int tuya_climate_set_temp(tuya_obj_t *o, double celsius)
{
	int ov;
	tuya_arg_temp_t arg; arg.celsius = celsius;
	if (try_override(o, TUYA_OP_SET_TEMP, &arg, &ov)) return ov;
	return tuya_climate_set_temp_raw(o, celsius);
}
double tuya_climate_get_temp(tuya_obj_t *o)
{
	static const char *const R[] = { "current_temperature","temperature",NULL };
	int dp = first_role(o, R), idx; const char *s, *unit; double v; int scale;
	if (!dp) return NAN;
	idx = tuya_dp_index(o->dev, (uint16_t)dp);
	if (idx < 0) return NAN;
	s = dp_text(o->dev, idx);
	if (!s) return NAN;
	scale = tuya_cat_dp_scale(o->cat, (uint16_t)dp);
	v = strtod(s, NULL) / (scale < 1 ? 1 : scale);
	unit = tuya_cat_dp_unit(o->cat, (uint16_t)dp);
	if (unit_is_fahrenheit(unit)) v = (v - 32.0) * 5.0 / 9.0;
	return v;
}
int tuya_climate_set_mode(tuya_obj_t *o, const char *mode)
{
	static const char *const R[] = { "hvac_mode","mode","operation_mode",NULL };
	int dp = first_role(o, R), ov;
	tuya_arg_text_t arg; arg.text = mode;
	if (try_override(o, TUYA_OP_SET_MODE, &arg, &ov)) return ov;
	if (!dp || !mode) return TUYA_ERR_INVAL;
	return set_dp(o, dp, tuya_v_str(mode));
}
int tuya_climate_set_preset(tuya_obj_t *o, const char *preset)
{ return tuya_obj_set(o, "preset_mode", tuya_v_str(preset)); }

/* ---- BulbDevice -------------------------------------------------- */
int tuya_bulb_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_bulb_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
int tuya_bulb_set_brightness(tuya_obj_t *o, int pct) { return tuya_dimmable_set_percent(o, pct); }
int tuya_bulb_set_color_temp(tuya_obj_t *o, int pct)
{
	int dp = tuya_cat_dp_by_name(o->cat, "color_temp");
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_int(o->dev, (uint16_t)dp, pct_to_range(o, dp, pct));
}

/* ---- OutletDevice ----------------------------------------------- */
int tuya_outlet_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_outlet_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
double tuya_outlet_power_w(tuya_obj_t *o)
{ double v = tuya_obj_get_num(o, "cur_power"); return isnan(v) ? tuya_obj_get_num(o,"power") : v; }
double tuya_outlet_energy_kwh(tuya_obj_t *o)
{ return tuya_obj_get_num(o, "add_ele"); }

/* ---- CoverDevice ------------------------------------------------- */
static const char *const COVER_CTL[] = { "control","switch",NULL };
static int cover_cmd(tuya_obj_t *o, const char *cmd)
{
	int dp = first_role(o, COVER_CTL);
	if (!dp) return TUYA_ERR_INVAL;
	return set_dp(o, dp, tuya_v_str(cmd));
}
int tuya_cover_open(tuya_obj_t *o)  { return cover_cmd(o, "open"); }
int tuya_cover_close(tuya_obj_t *o) { return cover_cmd(o, "close"); }
int tuya_cover_stop(tuya_obj_t *o)  { return cover_cmd(o, "stop"); }
int tuya_cover_set_position(tuya_obj_t *o, int pct)
{
	int dp = tuya_cat_dp_by_name(o->cat, "position");
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_int(o->dev, (uint16_t)dp, pct_to_range(o, dp, pct));
}
int tuya_cover_get_position(tuya_obj_t *o)
{
	static const char *const R[] = { "current_position","position",NULL };
	int dp = first_role(o, R), idx;
	if (!dp) return -1;
	idx = tuya_dp_index(o->dev, (uint16_t)dp);
	if (idx < 0) return -1;
	return range_to_pct(o, dp, tuya_dp_int_at(o->dev, idx));
}

/* ---- FanDevice --------------------------------------------------- */
int tuya_fan_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_fan_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
int tuya_fan_set_speed(tuya_obj_t *o, int pct)
{
	static const char *const R[] = { "speed","fan_speed",NULL };
	int dp = first_role(o, R);
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_int(o->dev, (uint16_t)dp, pct_to_range(o, dp, pct));
}
int tuya_fan_set_preset(tuya_obj_t *o, const char *preset)
{ return tuya_obj_set(o, "preset_mode", tuya_v_str(preset)); }

/* ---- HumidifierDevice ------------------------------------------- */
int tuya_humidifier_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_humidifier_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
int tuya_humidifier_set_target(tuya_obj_t *o, int rh)
{ return tuya_obj_set(o, "humidity", tuya_v_int(rh)); }
int tuya_humidifier_set_mode(tuya_obj_t *o, const char *mode)
{ return tuya_obj_set(o, "mode", tuya_v_str(mode)); }

/* ---- VacuumDevice ----------------------------------------------- */
static const char *const VAC_CMD[] = { "command","mode",NULL };
int tuya_vacuum_start(tuya_obj_t *o)
{ int dp=first_role(o,VAC_CMD); return dp?set_dp(o, dp, tuya_v_str("start")):TUYA_ERR_INVAL; }
int tuya_vacuum_stop(tuya_obj_t *o)
{ int dp=first_role(o,VAC_CMD); return dp?set_dp(o, dp, tuya_v_str("stop")):TUYA_ERR_INVAL; }
int tuya_vacuum_return_to_base(tuya_obj_t *o)
{ int dp=first_role(o,VAC_CMD); return dp?set_dp(o, dp, tuya_v_str("return_home")):TUYA_ERR_INVAL; }
const char *tuya_vacuum_status(tuya_obj_t *o) { return tuya_obj_get_text(o, "status"); }

/* ---- LockDevice -------------------------------------------------- */
int tuya_lock_unlock(tuya_obj_t *o)
{
	static const char *const R[] = { "unlock_app","unlock_request","switch",NULL };
	int dp = first_role(o, R);
	if (!dp) return TUYA_ERR_INVAL;
	return tuya_set_bool(o->dev, (uint16_t)dp, 1);
}
int tuya_lock_is_locked(tuya_obj_t *o)
{
	int b = tuya_obj_get_bool(o, "lock_motor_state");
	return b < 0 ? -1 : b;
}

/* ---- WaterHeaterDevice ------------------------------------------ */
int tuya_water_heater_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_water_heater_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
int tuya_water_heater_set_temp(tuya_obj_t *o, double c) { return tuya_climate_set_temp(o, c); }
double tuya_water_heater_get_temp(tuya_obj_t *o) { return tuya_climate_get_temp(o); }

/* ---- ValveDevice ------------------------------------------------- */
static const char *const VALVE_ROLES[] = { "valve","switch",NULL };
int tuya_valve_open(tuya_obj_t *o)
{ int dp=first_role(o,VALVE_ROLES); return dp?tuya_set_bool(o->dev,(uint16_t)dp,1):TUYA_ERR_INVAL; }
int tuya_valve_close(tuya_obj_t *o)
{ int dp=first_role(o,VALVE_ROLES); return dp?tuya_set_bool(o->dev,(uint16_t)dp,0):TUYA_ERR_INVAL; }

/* ---- SirenDevice ------------------------------------------------- */
int tuya_siren_on(tuya_obj_t *o)  { return tuya_switchable_on(o); }
int tuya_siren_off(tuya_obj_t *o) { return tuya_switchable_off(o); }
int tuya_siren_set_volume(tuya_obj_t *o, int pct)
{ return tuya_obj_set(o, "volume_level", tuya_v_int(pct)); }
int tuya_siren_set_tone(tuya_obj_t *o, const char *tone)
{ return tuya_obj_set(o, "tone", tuya_v_str(tone)); }
