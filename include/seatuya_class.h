/*
 * seatuya device classes -- the semantic/helper layer.
 *
 * A tuya_obj binds a live device (tuya_device_t, the runtime
 * connection) to its catalogue entry (tuya_cat_device_t, the static
 * role->dp / scale / range / unit / enum metadata compiled from
 * tuya-local).  On top of that binding sit role-based helpers that
 * hide dp numbers: turn_on(), set_temperature(), etc.  This mirrors
 * tinytuya's OutletDevice/BulbDevice/CoverDevice wrappers, but the
 * mappings are data-driven from 1657 device definitions rather than
 * hard-coded, so it covers the whole tuya-local roster and its 22
 * Home Assistant categories instead of three bulb/outlet archetypes.
 *
 * Layering, as in the project README: raw protocol -> device comms ->
 * catalogue -> classes.  Every helper here is sugar over the layers
 * below; drop to whatever level you want.
 */
#ifndef SEATUYA_CLASS_H
#define SEATUYA_CLASS_H

#include "seatuya.h"
#include "seatuya_catalog.h"
#include "seatuya_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The 22 device classes, named after tinytuya where an equivalent
 * exists (BulbDevice, OutletDevice, CoverDevice from core;
 * ClimateDevice, IRRemoteControlDevice from Contrib) and in the same
 * style otherwise.  Resolved from the catalogue entry's primary
 * entity category.
 */
typedef enum {
	TUYA_CLASS_UNKNOWN = 0,
	TUYA_CLASS_OUTLET,          /* switch   -> tinytuya OutletDevice   */
	TUYA_CLASS_BULB,            /* light    -> tinytuya BulbDevice      */
	TUYA_CLASS_COVER,           /* cover    -> tinytuya CoverDevice     */
	TUYA_CLASS_CLIMATE,         /* climate  -> tinytuya ClimateDevice   */
	TUYA_CLASS_IR_REMOTE,       /* remote   -> IRRemoteControlDevice    */
	TUYA_CLASS_FAN,
	TUYA_CLASS_SENSOR,
	TUYA_CLASS_HUMIDIFIER,
	TUYA_CLASS_VACUUM,
	TUYA_CLASS_WATER_HEATER,
	TUYA_CLASS_VALVE,
	TUYA_CLASS_LOCK,
	TUYA_CLASS_BUTTON,
	TUYA_CLASS_SIREN,
	TUYA_CLASS_NUMBER,
	TUYA_CLASS_SELECT,
	TUYA_CLASS_TEXT,
	TUYA_CLASS_EVENT,
	TUYA_CLASS_BINARY_SENSOR,
	TUYA_CLASS_ALARM,
	TUYA_CLASS_LAWN_MOWER,
	TUYA_CLASS_CAMERA           /* camera   -> DoorbellDevice (partial) */
} tuya_class_t;

/*
 * Operation selectors for the per-device override dispatch.  A device
 * that deviates from its class's generic behaviour registers one
 * dispatch function; helpers consult it first and fall through to the
 * generic data-driven path on TUYA_OP_NOT_HANDLED.  Almost every
 * device leaves the dispatch NULL and rides the generic path.
 */
enum {
	TUYA_OP_NOT_HANDLED = -1000,
	TUYA_OP_TURN_ON = 1,
	TUYA_OP_TURN_OFF,
	TUYA_OP_SET_TEMP,
	TUYA_OP_GET_TEMP,
	TUYA_OP_SET_MODE,
	TUYA_OP_SET_BRIGHTNESS,
	TUYA_OP_SET_ROLE,       /* any generic role write */
	TUYA_OP_GET_ROLE,       /* any generic role read  */
	TUYA_OP_DECODE_PAYLOAD
};

typedef struct tuya_obj tuya_obj_t;

/*
 * Typed argument for each override op, so a special-case author can
 * cast `arg` without guessing.  The op -> arg-type mapping:
 *
 *   TUYA_OP_TURN_ON / TURN_OFF      arg == NULL
 *   TUYA_OP_SET_TEMP                tuya_arg_temp_t *   (Celsius)
 *   TUYA_OP_GET_TEMP                tuya_arg_temp_t *   (fill ->celsius)
 *   TUYA_OP_SET_MODE               tuya_arg_text_t *   (mode label)
 *   TUYA_OP_SET_BRIGHTNESS         tuya_arg_pct_t  *   (0..100)
 *   TUYA_OP_SET_ROLE               tuya_arg_role_t *   (any role write)
 *   TUYA_OP_GET_ROLE               tuya_arg_role_t *   (fill ->value)
 *   TUYA_OP_DECODE_PAYLOAD         tuya_arg_payload_t *
 *
 * Every op returns TUYA_OP_NOT_HANDLED to fall through to the generic
 * data-driven path, or a normal result (TUYA_OK / negative error) that
 * the caller returns directly.
 */
typedef struct { double celsius; }              tuya_arg_temp_t;
typedef struct { const char *text; }            tuya_arg_text_t;
typedef struct { int percent; }                 tuya_arg_pct_t;
typedef struct { const char *role;
                 tuya_value_t value; }          tuya_arg_role_t;
typedef struct { const char *raw;    /* wire */
                 tuya_value_t *out; }            tuya_arg_payload_t;

/* Bind a runtime device to a catalogue entry.  The class is inferred
 * from the catalogue entry's primary category.  If the catalogue entry
 * carries a quirk pointer (see below) it is consulted automatically.
 * Neither pointer is owned; both must outlive the object. */
tuya_obj_t  *tuya_obj_new(tuya_device_t *dev, const tuya_cat_device_t *cat);
void         tuya_obj_free(tuya_obj_t *o);
tuya_class_t tuya_obj_class(const tuya_obj_t *o);
const char  *tuya_class_name(tuya_class_t c);   /* "OutletDevice" etc. */

/* Reach the underlying device / catalogue from inside an override, so
 * a special case can drop to any lower layer. */
tuya_device_t           *tuya_obj_device(const tuya_obj_t *o);
const tuya_cat_device_t *tuya_obj_cat(const tuya_obj_t *o);

/* ================================================================
 *  Special-casing -- the escape hatch.
 *
 *  Most devices are fully data-driven; a few need a hand.  A device's
 *  override is a single function whose address sits in the device's
 *  catalogue struct (the `quirk` field).  If it is non-NULL the helpers
 *  consult it first and fall through on TUYA_OP_NOT_HANDLED, so you
 *  override only the operations you must and inherit the rest.  There
 *  is no table and no registration step: the pointer is either set or
 *  it is NULL.
 *
 *  The override lives in its own hand-written file, apart from the
 *  generated data file so a YAML resync never clobbers it:
 *
 *      device_isv300w.c         <- GENERATED data (sets .quirk if the
 *                                  quirks file below exists)
 *      device_isv300w_quirks.c  <- hand-written override function
 *
 *  The quirks file defines one function named for the device:
 *
 *      int tuya_quirk_isv300w(tuya_obj_t *o, int op, void *arg) { ... }
 *
 *  The generator, seeing that file, emits `.quirk = tuya_quirk_isv300w`
 *  in device_isv300w.c and links the two by that symbol -- no macros,
 *  no constructors, no global state.  See device_example_quirks.c.
 *
 *  Inside your override you have the whole library: tuya_obj_device(),
 *  tuya_obj_cat(), the generic tuya_obj_*_raw() below (which do NOT
 *  re-enter the override, so no recursion), and every tuya_set_ and
 *  tuya_cat_ primitive.  Op args are typed above.
 *
 *  For a case that touches only ONE helper on a FEW devices, prefer
 *  embedding tuya_is() in that helper instead of a whole override file.
 * ================================================================ */   /* defined by the generated aggregator */

/* Resolve a role name to its dp id for this device, -1 if absent. */
int tuya_obj_role_dp(const tuya_obj_t *o, const char *role);
int tuya_obj_has_role(const tuya_obj_t *o, const char *role);

/* Identity test for embedding a per-device special case inside a
 * helper (see quirks.c for when to embed vs use the escape hatch). */
int tuya_is(const tuya_obj_t *o, const char *stem);

/* ---- generic role API (the engine's public face) ----------------
 * Every class verb below is thin sugar over these three.  encode
 * resolves the role and runs the codec without any I/O (testable and
 * inspectable); set encodes and writes; get reads and decodes. */
int tuya_obj_encode(const tuya_obj_t *o, const char *role,
                    tuya_value_t v, tuya_wire_t *out);
int tuya_obj_set(tuya_obj_t *o, const char *role, tuya_value_t v);
int tuya_obj_get(tuya_obj_t *o, const char *role, tuya_value_t *out);
/* raw = same, but never consult the override (for use INSIDE an
 * override, so composing generic steps can't recurse). */
int tuya_obj_set_raw(tuya_obj_t *o, const char *role, tuya_value_t v);
int tuya_obj_get_raw(tuya_obj_t *o, const char *role, tuya_value_t *out);
int tuya_climate_set_temp_raw(tuya_obj_t *o, double celsius);
/* convenience readers */
double      tuya_obj_get_num(tuya_obj_t *o, const char *role); /* NAN if absent */
const char *tuya_obj_get_text(tuya_obj_t *o, const char *role);
int         tuya_obj_get_bool(tuya_obj_t *o, const char *role); /* -1 unknown */

/* ---- Mixins: cross-class behaviours ------------------------------
 * A device "has" a mixin when it carries the mixin's role.  These are
 * the same verbs regardless of class -- a valve, a bulb and a siren
 * are all Switchable. */

/* Switchable: on/off role (switch / power). */
int tuya_switchable_on(tuya_obj_t *o);
int tuya_switchable_off(tuya_obj_t *o);
int tuya_switchable_toggle(tuya_obj_t *o);
int tuya_switchable_is_on(tuya_obj_t *o);        /* 1/0, -1 unknown */

/* Dimmable: brightness as 0..100 %, mapped onto the dp's raw range. */
int tuya_dimmable_set_percent(tuya_obj_t *o, int pct);
int tuya_dimmable_get_percent(tuya_obj_t *o);    /* -1 unknown */

/* ModeSettable: a named mode/preset (enum). */
int tuya_mode_set(tuya_obj_t *o, const char *role, const char *mode);

/* ---- ClimateDevice ---------------------------------------------- */
int    tuya_climate_encode_temp(const tuya_obj_t *o, double celsius,
                                uint16_t *dp_out, int32_t *raw_out);
int    tuya_climate_set_temp(tuya_obj_t *o, double celsius);
double tuya_climate_get_temp(tuya_obj_t *o);     /* current, in Celsius */
int    tuya_climate_set_mode(tuya_obj_t *o, const char *mode);
int    tuya_climate_set_preset(tuya_obj_t *o, const char *preset);

/* ---- BulbDevice -------------------------------------------------- */
int tuya_bulb_on(tuya_obj_t *o);
int tuya_bulb_off(tuya_obj_t *o);
int tuya_bulb_set_brightness(tuya_obj_t *o, int pct);    /* 0..100 */
int tuya_bulb_set_color_temp(tuya_obj_t *o, int pct);    /* 0..100 warm..cool */

/* ---- OutletDevice ----------------------------------------------- */
int    tuya_outlet_on(tuya_obj_t *o);
int    tuya_outlet_off(tuya_obj_t *o);
double tuya_outlet_power_w(tuya_obj_t *o);       /* instantaneous W, NAN */
double tuya_outlet_energy_kwh(tuya_obj_t *o);

/* ---- CoverDevice ------------------------------------------------- */
int tuya_cover_open(tuya_obj_t *o);
int tuya_cover_close(tuya_obj_t *o);
int tuya_cover_stop(tuya_obj_t *o);
int tuya_cover_set_position(tuya_obj_t *o, int pct);     /* 0..100 */
int tuya_cover_get_position(tuya_obj_t *o);              /* -1 unknown */

/* ---- FanDevice --------------------------------------------------- */
int tuya_fan_on(tuya_obj_t *o);
int tuya_fan_off(tuya_obj_t *o);
int tuya_fan_set_speed(tuya_obj_t *o, int pct);          /* 0..100 */
int tuya_fan_set_preset(tuya_obj_t *o, const char *preset);

/* ---- HumidifierDevice ------------------------------------------- */
int tuya_humidifier_on(tuya_obj_t *o);
int tuya_humidifier_off(tuya_obj_t *o);
int tuya_humidifier_set_target(tuya_obj_t *o, int rh);   /* target %RH */
int tuya_humidifier_set_mode(tuya_obj_t *o, const char *mode);

/* ---- VacuumDevice ----------------------------------------------- */
int tuya_vacuum_start(tuya_obj_t *o);
int tuya_vacuum_stop(tuya_obj_t *o);
int tuya_vacuum_return_to_base(tuya_obj_t *o);
const char *tuya_vacuum_status(tuya_obj_t *o);

/* ---- LockDevice -------------------------------------------------- */
int tuya_lock_unlock(tuya_obj_t *o);
int tuya_lock_is_locked(tuya_obj_t *o);          /* 1/0, -1 unknown */

/* ---- WaterHeaterDevice ------------------------------------------ */
int    tuya_water_heater_on(tuya_obj_t *o);
int    tuya_water_heater_off(tuya_obj_t *o);
int    tuya_water_heater_set_temp(tuya_obj_t *o, double celsius);
double tuya_water_heater_get_temp(tuya_obj_t *o);

/* ---- ValveDevice ------------------------------------------------- */
int tuya_valve_open(tuya_obj_t *o);
int tuya_valve_close(tuya_obj_t *o);

/* ---- SirenDevice ------------------------------------------------- */
int tuya_siren_on(tuya_obj_t *o);
int tuya_siren_off(tuya_obj_t *o);
int tuya_siren_set_volume(tuya_obj_t *o, int pct);
int tuya_siren_set_tone(tuya_obj_t *o, const char *tone);

/* ---- Bitfields --------------------------------------------------
 * Fault codes and flag registers.  tuya-local names each bit, so
 * these read the mapping table -- get/set by bit POSITION or by NAME,
 * for a single bit or the decoded whole.  See bitfield.c.
 *
 * Pure (value in hand):                                             */
int         tuya_bit_get(uint32_t value, int pos);
uint32_t    tuya_bit_set(uint32_t value, int pos, int on);
uint32_t    tuya_bitfield_mask(const tuya_cat_device_t *d, const char *role, const char *name);
const char *tuya_bitfield_name_at(const tuya_cat_device_t *d, const char *role, int pos);
int         tuya_bitfield_test(const tuya_cat_device_t *d, const char *role, uint32_t value, const char *name);
uint32_t    tuya_bitfield_set(const tuya_cat_device_t *d, const char *role, uint32_t value, const char *name, int on);
int         tuya_bitfield_decode(const tuya_cat_device_t *d, const char *role, uint32_t value, const char **names, int max);
/* Live (read/modify/write a bitfield role on a device):            */
int tuya_obj_flags(tuya_obj_t *o, const char *role, const char **names, int max);
int tuya_obj_flag(tuya_obj_t *o, const char *role, const char *name);   /* 1/0/-1 */
int tuya_obj_set_flag(tuya_obj_t *o, const char *role, const char *name, int on);

#ifdef __cplusplus
}
#endif
#endif /* SEATUYA_CLASS_H */
