/*
 * seatuya codec -- the data-driven transducer.
 *
 * David's framing: the catalogue is a program for a finite-state
 * transducer, and this is its executor.  Encoding (human value ->
 * wire) and decoding (wire -> human value) run the same dp "program":
 * enum mapping (label <-> raw), scale, clamp-to-range, invert, and --
 * for dps with constraint/conditions -- guard evaluation against the
 * current device state to pick the applicable mapping.  The datapath
 * ops (scale/clamp/invert/mask) are arithmetic; the guards and the
 * transitions between them are the finite-state control layer.
 *
 * The codec is pure: it transforms values against catalogue metadata
 * and never touches the wire or a socket, so it is fully testable
 * without a device.  The class layer wires it to real I/O.
 */
#ifndef SEATUYA_CODEC_H
#define SEATUYA_CODEC_H

#include "seatuya_catalog.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A typed value crossing the human boundary. */
typedef enum {
	TUYA_V_NONE = 0,
	TUYA_V_BOOL,
	TUYA_V_INT,
	TUYA_V_FLOAT,
	TUYA_V_STR
} tuya_vtype_t;

typedef struct {
	tuya_vtype_t t;
	union { int b; int32_t i; double f; const char *s; } u;
} tuya_value_t;

/* Constructors (real functions, so they are visible to dlsym; strings
 * are borrowed, not copied). */
tuya_value_t tuya_v_bool(int b);
tuya_value_t tuya_v_int(int32_t i);
tuya_value_t tuya_v_float(double f);
tuya_value_t tuya_v_str(const char *s);
tuya_value_t tuya_v_none(void);

/* A value in its wire form -- what actually gets written to a dp. */
typedef struct {
	enum { TUYA_W_BOOL, TUYA_W_INT, TUYA_W_STR } k;
	int      b;
	int32_t  i;
	const char *s;   /* borrowed */
} tuya_wire_t;

/*
 * Guard state: the current values of the device's dps, needed to
 * evaluate constraint/conditions.  `get` returns the raw string value
 * of dp `id` (as it appears on the wire) or NULL if unknown; `ctx` is
 * opaque.  Pass a NULL state to skip guard evaluation (the common
 * case -- 76% of devices have no constraints).
 */
typedef struct {
	const char *(*get)(void *ctx, uint16_t dp_id);
	void *ctx;
} tuya_guard_state_t;

/*
 * Encode a human value for dp `dp_id`: apply enum label->raw, or
 * scale+clamp for a numeric, or pass a bool/string through.  Returns 0
 * and fills *out on success, negative on error.
 */
int tuya_codec_encode(const tuya_cat_device_t *cat, uint16_t dp_id,
                      tuya_value_t in, tuya_wire_t *out);

/*
 * Decode a raw wire value (as a string, e.g. from status JSON) for dp
 * `dp_id` into a human value: raw->enum label, or unscale to float, or
 * bool/string.  If `st` is non-NULL and the dp is guarded, the guard
 * selects the applicable mapping.  *out's string, if any, points into
 * the catalogue's .rodata and is valid for the device's lifetime.
 */
int tuya_codec_decode(const tuya_cat_device_t *cat, uint16_t dp_id,
                      const char *raw, const tuya_guard_state_t *st,
                      tuya_value_t *out);

#ifdef __cplusplus
}
#endif
#endif /* SEATUYA_CODEC_H */
