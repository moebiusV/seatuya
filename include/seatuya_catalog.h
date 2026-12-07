#ifndef SEATUYA_CATALOG_H
#define SEATUYA_CATALOG_H

#include <stdint.h>

/*
 * seatuya device catalogue.
 *
 * Generated from tuya-local (MIT) by tools/gencat, one C
 * file per device so a link pulls in only the devices referenced.
 * Independent of <seatuya.h>: catalogue lookups need no socket and
 * device control needs no catalogue.
 *
 * Everything here is const and position-independent: records address
 * strings by OFFSET into a per-device blob rather than by pointer,
 * so the tables are pure .rodata with no load-time relocations, and
 * a device is one self-contained object file.
 *
 * What this carries that a bare dp table cannot: the mapping layer.
 * 11390 of 26644 data points across 1591 of 1657 devices have one.
 * Without it you can read dp 103 on a sous vide cooker and get 550,
 * with no way to know that means 55.0 C -- the scale of 10 lives in
 * the mapping, and so does every enum translation such as
 * dps_val:true -> "heat".
 */

/* ---- value and entity types ---- */

enum tuya_cat_dptype {
	TUYA_DPT_STRING = 0, TUYA_DPT_INTEGER, TUYA_DPT_BOOLEAN,
	TUYA_DPT_BITFIELD, TUYA_DPT_BASE64, TUYA_DPT_UTF16B64,
	TUYA_DPT_HEX, TUYA_DPT_JSON, TUYA_DPT_UNIXTIME, TUYA_DPT_COUNT
};

/* dp flags */
enum {
	TUYA_DPF_OPTIONAL  = 1 << 0,
	TUYA_DPF_HIDDEN    = 1 << 1,
	TUYA_DPF_READONLY  = 1 << 2,
	TUYA_DPF_PERSIST   = 1 << 3,
	TUYA_DPF_SENSITIVE = 1 << 4,
	TUYA_DPF_FORCE     = 1 << 5,
	TUYA_DPF_HAS_RANGE = 1 << 6,
	TUYA_DPF_HAS_MASK  = 1 << 7,  /* base64/bitfield payload has a mask */
	TUYA_DPF_LITTLE_END= 1 << 8,  /* packed payload is little-endian    */
	TUYA_DPF_HAS_FORMAT= 1 << 9,  /* packed payload has a sub-format     */
	TUYA_DPF_HAS_PRECISION = 1 << 10, /* `precision` is set              */
	TUYA_DPF_MASK_SIGNED   = 1 << 11  /* the masked value is signed       */
};

/*
 * String-blob offset type.  Narrow (uint16_t) by default keeps records
 * compact for per-device and chunked builds -- their pools stay under
 * 64 KB.  Define SEATUYA_CATALOG_WIDE for the all-in-one / interned
 * build, whose single shared pool exceeds 64 KB, to widen offsets to
 * 32 bits.  Index and count fields stay 16-bit either way: the corpus
 * has fewer than 65535 unique dps/maps/ents even pooled globally.
 */
/* Offsets are DEVICE-RELATIVE: the largest device string region is
 * under 6 KB, so uint16 suffices even when many devices share one
 * pool -- each device's `strings` base pointer carries the pool
 * position, the offset only indexes within the device's own slice. */
typedef uint16_t tuya_off_t;

/*
 * What a raw value or a value of a map is, as tuya-local (Python) has
 * it: not given, null, false, true, an integer, a float, a string.  The
 * text of an integer or a float is the number as written.
 */
enum tuya_cat_kind {
	TUYA_K_NONE = 0, TUYA_K_NULL, TUYA_K_FALSE, TUYA_K_TRUE,
	TUYA_K_INT, TUYA_K_FLOAT, TUYA_K_STR
};

/* mapping flags */
enum {
	TUYA_MAPF_DPSVAL_INT  = 1 << 0,
	TUYA_MAPF_VALUE_INT   = 1 << 1,
	TUYA_MAPF_DPSVAL_NULL = 1 << 2,
	TUYA_MAPF_HAS_SCALE   = 1 << 3,
	TUYA_MAPF_HAS_STEP    = 1 << 4,
	TUYA_MAPF_INVERT      = 1 << 5,  /* value is inverted (100-x etc)   */
	TUYA_MAPF_HAS_REDIRECT= 1 << 6,  /* redirect target is significant  */
	TUYA_MAPF_DPSVAL_LIST = 1 << 7,  /* dps_val is any of vals[list_first
	                                  * .. list_first + list_count - 1]  */
	TUYA_MAPF_INVALID     = 1 << 8,  /* the value is not allowed here     */
	TUYA_MAPF_HIDDEN      = 1 << 9,  /* not offered as a choice           */
	TUYA_MAPF_DEFAULT     = 1 << 10, /* the value when none matches       */
	TUYA_MAPF_HAS_RANGE   = 1 << 11, /* min, max override the dp's range  */
	TUYA_MAPF_HAS_TARGET_RANGE = 1 << 12, /* tmin, tmax: a target range  */
	TUYA_MAPF_CONDITION   = 1 << 13  /* a condition of its parent, not a
	                                  * mapping (both are flattened)      */
};

/* One raw value of a list-valued dps_val ("any of these"). */
typedef struct {
	tuya_off_t s;          /* string offset, when not an integer      */
	int32_t  i;
	uint16_t flags;        /* TUYA_MAPF_DPSVAL_INT, TUYA_MAPF_DPSVAL_NULL */
	uint8_t  k;            /* enum tuya_cat_kind: exactly what it is   */
	tuya_off_t t;          /* string offset: its text, as written      */
} tuya_cat_val_t;

/*
 * One mapping entry.  String fields are offsets into the device's
 * string blob; offset 0 is the empty string and means "absent".
 *
 * conditions and nested mappings in the source YAML are FLATTENED by
 * the generator -- measured maximum nesting depth across the corpus
 * is 3 -- so there is no recursion at runtime and no decode stack.
 * `parent` links a flattened child back to its owner, or is 0xffff.
 */
typedef struct {
	tuya_off_t dps_val;    /* string offset                          */
	tuya_off_t value;      /* string offset                          */
	int32_t  dps_val_i;
	int32_t  value_i;
	int16_t  scale;
	int16_t  step;
	uint16_t parent;
	tuya_off_t redirect;   /* string offset: value_redirect target
	                        * (a role name); mapping-level per data.  */
	uint16_t flags;        /* see TUYA_MAPF_* (incl INVERT, REDIRECT)  */
	tuya_off_t constraint; /* the dp (by name) whose value this
	                        * mapping's children test with dps_val    */
	tuya_off_t available;  /* the dp (by name) saying if it applies    */
	tuya_off_t mirror;     /* value_mirror: the dp whose value it takes */
	uint16_t list_first;   /* TUYA_MAPF_DPSVAL_LIST: in vals          */
	uint16_t list_count;
	int32_t  min, max;     /* TUYA_MAPF_HAS_RANGE                     */
	int32_t  tmin, tmax;   /* TUYA_MAPF_HAS_TARGET_RANGE              */
	/*
	 * The same, exactly (the fields above keep the integer part of a
	 * float, and true as 1, as they always have).  A kind is enum
	 * tuya_cat_kind; each *_t is the string offset of the number or
	 * string as written in the model, 0 when not given.
	 */
	uint8_t  dps_val_k, value_k;
	tuya_off_t dps_val_t, value_t;
	tuya_off_t scale_t, step_t;
	tuya_off_t min_t, max_t, tmin_t, tmax_t;
} tuya_cat_map_t;

/* One field of a packed payload (a dp's `format`), in order. */
typedef struct {
	tuya_off_t name;
	uint8_t  bytes;
	uint8_t  has_range;
	int32_t  min, max;
} tuya_cat_fmt_t;

typedef struct {
	uint16_t id;           /* data point id on the wire              */
	uint8_t  type;         /* enum tuya_cat_dptype                   */
	uint16_t flags;        /* widened: see TUYA_DPF_* (now 10 bits)  */
	tuya_off_t name;       /* string offset                          */
	tuya_off_t unit;       /* string offset                          */
	tuya_off_t class_;     /* string offset                          */
	int32_t  min, max;
	uint16_t map_first;
	uint16_t map_count;
	tuya_off_t mask;       /* string offset: hex mask for a packed
	                        * base64/bitfield payload (dp-level;
	                        * up to 24+ bytes, so a string; dedups)  */
	uint16_t fmt;          /* 1 + the first of its fields in fmts
	                        * (0 = no format)                        */
	uint8_t  nbytes;       /* byte width of the packed payload       */
	uint8_t  precision;    /* TUYA_DPF_HAS_PRECISION: decimal places  */
	uint16_t fmt_count;    /* how many fields in fmts                 */
} tuya_cat_dp_t;

/* entity flags */
enum {
	TUYA_ENTF_HIDDEN      = 1 << 0,  /* hidden: true                      */
	TUYA_ENTF_UNAVAILABLE = 1 << 1,  /* hidden: unavailable -- hidden
	                                  * while its dps are not reported    */
	TUYA_ENTF_DEPRECATED  = 1 << 2,  /* `deprecated` names a replacement */
	TUYA_ENTF_MODE_BOX    = 1 << 3,  /* number entered in a box           */
	TUYA_ENTF_MODE_SLIDER = 1 << 4   /* ... or on a slider                */
};

typedef struct {
	tuya_off_t type;       /* string offset: "climate", "sensor"...  */
	tuya_off_t name;       /* string offset                          */
	tuya_off_t class_;
	tuya_off_t category;
	uint16_t dp_first;
	uint16_t dp_count;
	tuya_off_t key;        /* tuya-local's id for the entity, unique in
	                        * the device: "switch_outlet_2", "climate" */
	tuya_off_t tkey;       /* translation_key                         */
	tuya_off_t tonly;      /* translation_only_key (not in the key)   */
	tuya_off_t placeholders; /* translation_placeholders, "k=v" lines */
	tuya_off_t deprecated; /* TUYA_ENTF_DEPRECATED: the replacement   */
	uint16_t flags;        /* TUYA_ENTF_*                             */
} tuya_cat_ent_t;

/* One product the model covers. */
typedef struct {
	tuya_off_t id;         /* Tuya product id                         */
	tuya_off_t manufacturer;
	tuya_off_t model;
	tuya_off_t model_id;
} tuya_cat_product_t;

/* A per-device override.  It operates on the runtime object (class
 * layer), so we only forward-declare it here -- the catalogue stays
 * data, and this field is just a pointer that is either set or NULL. */
struct tuya_obj;
typedef int (*tuya_quirk_fn)(struct tuya_obj *o, int op, void *arg);

typedef struct tuya_cat_device {
	const char           *config;   /* tuya-local file stem          */
	const char           *strings;  /* NUL-separated blob            */
	const char           *name;
	const tuya_cat_ent_t *ents;
	const tuya_cat_dp_t  *dps;
	const tuya_cat_map_t *maps;
	const tuya_off_t     *products; /* string offsets, 0-terminated  */
	uint16_t              n_ents, n_dps, n_maps;
	tuya_quirk_fn         quirk;    /* NULL, or this device's override */
	const tuya_cat_val_t     *vals;    /* list-valued dps_val          */
	const tuya_cat_fmt_t     *fmts;    /* packed-payload fields         */
	const tuya_cat_product_t *prodinfo;
	uint16_t              n_vals, n_fmts, n_prods;
	tuya_off_t            legacy_type;
} tuya_cat_device_t;

/* ---- accessors ---- */

const char *tuya_cat_str(const tuya_cat_device_t *d, tuya_off_t off);

int tuya_cat_dp_index(const tuya_cat_device_t *d, uint16_t dp_id);

/* By name across all entities; returns the dp id, or 0 (never valid). */
uint16_t tuya_cat_dp_by_name(const tuya_cat_device_t *d, const char *name);

const char *tuya_cat_dp_unit(const tuya_cat_device_t *d, uint16_t dp_id);
int         tuya_cat_dp_type(const tuya_cat_device_t *d, uint16_t dp_id);
int         tuya_cat_dp_flags(const tuya_cat_device_t *d, uint16_t dp_id);

/* Returns 0 and fills min and max, or -1 if the dp declares no range. */
int tuya_cat_dp_range(const tuya_cat_device_t *d, uint16_t dp_id,
                      int32_t *min, int32_t *max);

/* Scale factor, or 1 when none is declared.  Never 0. */
int tuya_cat_dp_scale(const tuya_cat_device_t *d, uint16_t dp_id);

/*
 * Enum translation, both directions.  raw is the value on the wire.
 * to_value returns the label or NULL; from_value returns 0 and fills
 * *raw, or -1 if the label is unknown.
 */
const char *tuya_cat_map_to_value(const tuya_cat_device_t *d, uint16_t dp_id,
                                  int32_t raw);
int         tuya_cat_map_from_value(const tuya_cat_device_t *d, uint16_t dp_id,
                                    const char *value, int32_t *raw);

/*
 * DP-level packed-payload decode parameters (base64/bitfield dps).
 * mask returns the hex mask string or NULL; bytes the payload width;
 * little_endian is nonzero for little-endian packed payloads.
 */
const char *tuya_cat_dp_mask(const tuya_cat_device_t *d, uint16_t dp_id);
int         tuya_cat_dp_bytes(const tuya_cat_device_t *d, uint16_t dp_id);
int         tuya_cat_dp_little_endian(const tuya_cat_device_t *d, uint16_t dp_id);

/*
 * Does mapping M match the raw value (an integer when have_i, and/or
 * the string raw_s)?  A list-valued dps_val matches any of its values.
 */
int tuya_cat_map_matches(const tuya_cat_device_t *d, const tuya_cat_map_t *m,
                         int have_i, int32_t raw_i, const char *raw_s);

/* value_redirect target role for a dp, or NULL. */
const char *tuya_cat_dp_redirect(const tuya_cat_device_t *d, uint16_t dp_id);

#endif /* SEATUYA_CATALOG_H */
