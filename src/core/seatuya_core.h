#ifndef SEATUYA_H
#define SEATUYA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * seatuya - local control of Tuya protocol devices
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * Protocol versions 3.1, 3.3, 3.4, 3.5, plus the "device22" firmware
 * variant.  Device catalogue lives in <seatuya_catalog.h> and is
 * independent of this header: neither needs the other.
 */


/* ==================================================================
 *  ABI contract
 *
 *  These rules hold for every function below.  A binding that obeys
 *  them needs no knowledge of any internal layout.
 *
 *  1. Five types cross this boundary and no others:
 *
 *         int              status codes, counts, indices, booleans
 *         uint16_t         data point identifiers (wire-sized)
 *         int32_t          data point integer values (wire-sized)
 *         const char *     NUL-terminated UTF-8, never owned by caller
 *         tuya_device_t *  opaque handle
 *
 *     plus unsigned char *, confined to the raw frame section at the
 *     end, which exists to move opaque bytes and cannot avoid it.
 *
 *     No struct is ever passed, returned, or dereferenced by a
 *     caller.  No sizeof() or offsetof() is ever required.  There is
 *     deliberately no bool, no size_t, and no floating point: those
 *     are the types that make bindings in Fortran, Ada, COBOL, Forth
 *     and the array languages awkward, and none of them buys anything
 *     here.  Booleans are int, 0 or 1.  Scaled physical values are a
 *     catalogue concern, not a wire concern.
 *
 *  2. Ownership never crosses this boundary.  Every const char *
 *     returned points into storage owned by the handle (or, for
 *     tuya_errstr(), into static storage).  The caller must copy it
 *     if it is to outlive the next call.  There is no free function
 *     because nothing is ever handed over.
 *
 *  3. Invalidation rule: any call that takes a given tuya_device_t *
 *     invalidates every const char * previously returned for that
 *     handle, EXCEPT calls in the accessor family, which are pure
 *     reads of current state and invalidate nothing.  The accessor
 *     family is exactly:
 *
 *         tuya_dp_count   tuya_dp_index    tuya_dp_id_at
 *         tuya_dp_type_at tuya_dp_int_at   tuya_dp_str_at
 *         tuya_device_id  tuya_local_key   tuya_host
 *         tuya_protocol   tuya_session     tuya_socket
 *         tuya_fd         tuya_errno       tuya_status_json
 *
 *  4. Functions that can fail return int: 0 on success, a negative
 *     TUYA_ERR_* on failure.  Values come back through out-parameters
 *     or through the accessor family.  No function conflates "failed"
 *     with "succeeded and found nothing".
 *
 *  5. Accessors indexed by position are total on 0 <= i < count.
 *     Out of range is not an error condition; it yields a documented
 *     zero value.  Callers that index correctly need no error checks.
 *
 *  6. A handle is not thread-safe.  One thread at a time per handle;
 *     rule 3 depends on it.  Distinct handles are independent, and
 *     the library holds no global mutable state.
 * ================================================================== */


/* ------------------------------------------------------------------ */
/*  Version                                                           */
/* ------------------------------------------------------------------ */

/*
 * Library version as a string, e.g. "0.3.0".  Static storage.
 */
const char *tuya_version(void);

/*
 * ABI generation.  Incremented only when an existing symbol changes
 * meaning or disappears; adding symbols does not bump it.  A binding
 * may assert this at load time.
 */
int tuya_abi_version(void);


/* ------------------------------------------------------------------ */
/*  Status codes                                                      */
/* ------------------------------------------------------------------ */

enum tuya_err {
	TUYA_OK              =   0,

	TUYA_ERR_INVAL       =  -1,  /* bad argument from the caller     */
	TUYA_ERR_NOMEM       =  -2,
	TUYA_ERR_STATE       =  -3,  /* wrong state, e.g. not connected  */
	TUYA_ERR_RESOLVE     =  -4,  /* host did not resolve             */
	TUYA_ERR_CONNECT     =  -5,  /* TCP connect failed               */
	TUYA_ERR_TIMEOUT     =  -6,  /* no reply within the timeout      */
	TUYA_ERR_IO          =  -7,  /* send/recv failed mid-exchange    */
	TUYA_ERR_PROTOCOL    =  -8,  /* frame did not parse              */
	TUYA_ERR_CRYPTO      =  -9,  /* decrypt failed; usually the key  */
	TUYA_ERR_SESSION     = -10,  /* 3.4/3.5 negotiation failed       */
	TUYA_ERR_DEVICE      = -11,  /* device answered with an error    */
	TUYA_ERR_NOSPACE     = -12,  /* caller buffer too small          */
	TUYA_ERR_AGAIN       = -13   /* non-blocking, retry later        */
};

/*
 * Human-readable form of a TUYA_ERR_* code.  Static storage; never
 * NULL, including for unrecognised values.
 */
const char *tuya_errstr(int err);


/* ------------------------------------------------------------------ */
/*  Protocol versions                                                 */
/* ------------------------------------------------------------------ */

/*
 * Note that the "device22" quirk is NOT a protocol version and does
 * not appear here.  It changes which command carries a status query
 * (CONTROL_NEW with an all-null dps map instead of DP_QUERY) and
 * nothing about framing, so it is orthogonal to the version and is
 * set with v1's tuya_set_device22(dev, null_dps_json).  tinytuya
 * models it the same way, as a dev_type attribute; tuya-local instead
 * folds it into its version list as "3.22", which conflates two
 * independent axes.
 */
enum tuya_protocol {
	TUYA_PROTO_V31 = 0,
	TUYA_PROTO_V33,
	TUYA_PROTO_V34,
	TUYA_PROTO_V35
};


/*
 * Parse "3.1", "3.3", "3.4" or "3.5" into *out.  Provided so config
 * files and command lines stay stringly-typed without the string
 * form leaking into the protocol path.
 *
 * Wire versions only.  The device22 quirk is orthogonal to the
 * version and is carried separately, by tuya_set_device22(); it is
 * never encoded into a version token.  tuya-local's "3.22" is that
 * project's own shorthand and is resolved away when its YAML is
 * read, so it does not appear in this API.
 *
 * Returns TUYA_OK or TUYA_ERR_INVAL.
 */
int tuya_protocol_parse(const char *s, enum tuya_protocol *out);

/*
 * Canonical string for a protocol enum.  Static storage; NULL if the
 * value is not a valid enumerator.
 */
const char *tuya_protocol_name(enum tuya_protocol p);


/* ------------------------------------------------------------------ */
/*  Session and socket state                                          */
/* ------------------------------------------------------------------ */

enum tuya_session_state {
	TUYA_SESSION_INVALID = 0,
	TUYA_SESSION_STARTING,
	TUYA_SESSION_FINALIZING,
	TUYA_SESSION_ESTABLISHED
};

/*
 * v1's states, with v1's values (seatuya.h; tuyapp's Tuya::TCP::Socket):
 * NO_SUCH_HOST and NO_SOCK_AVAIL when a connect failed to resolve the host
 * or to make a socket, FAILED when it failed otherwise, while still
 * connecting it was dropped, or the line was lost; DISCONNECTED before a
 * connect and after a disconnect; CONNECTED after a connect; READY after
 * v1's tuya_set_session_ready, RECEIVING from a send until a whole frame
 * has come back, then READY again.
 */
enum tuya_socket_state {
	TUYA_SOCK_NO_SUCH_HOST,
	TUYA_SOCK_NO_SOCK_AVAIL,
	TUYA_SOCK_FAILED,
	TUYA_SOCK_DISCONNECTED,
	TUYA_SOCK_CONNECTING,
	TUYA_SOCK_CONNECTED,
	TUYA_SOCK_READY,
	TUYA_SOCK_RECEIVING
};


/* ------------------------------------------------------------------ */
/*  Data point value types                                            */
/* ------------------------------------------------------------------ */

/*
 * The wire distinguishes only these.  Everything richer -- bitfields,
 * base64 blobs, enum labels, scale factors, units -- is catalogue
 * metadata applied on top of a raw value, not a property of the
 * frame.  See <seatuya_catalog.h>.
 */
enum tuya_value_type {
	TUYA_VAL_NONE = 0,   /* absent, or index out of range           */
	TUYA_VAL_BOOL,       /* read with tuya_dp_int_at(), 0 or 1      */
	TUYA_VAL_INT,        /* read with tuya_dp_int_at()              */
	TUYA_VAL_STR,        /* read with tuya_dp_str_at()              */
	TUYA_VAL_JSON        /* nested object; tuya_dp_str_at() is raw  */
};


/* ------------------------------------------------------------------ */
/*  Opaque handle                                                     */
/* ------------------------------------------------------------------ */

typedef struct tuya_device tuya_device_t;


/* ------------------------------------------------------------------ */
/*  Models of device: the registry                                    */
/* ------------------------------------------------------------------ */

/*
 * A model is what seatuya knows of one kind of device (seatuya-device(5)):
 * its products, entities and data points.  The registry holds every model
 * compiled into the program (libseatuya_catalog.a) and every model found
 * at run time in a .device file under $XDG_DATA_HOME/seatuya/devices,
 * then each $XDG_DATA_DIRS/seatuya/devices (%APPDATA%\seatuya\devices on
 * Windows).  A model given to tuya_model_load(), or found in an earlier
 * directory of that list, wins over one of the same stem found later,
 * and a model loaded at run time wins over a compiled one: the user's
 * files override the system's.  The directories are read on the first
 * call.
 *
 * The registry is filled on the first call and by tuya_model_load(); it
 * is not safe to do either from two threads at once: call
 * tuya_model_count() once before starting threads.  A model stays valid
 * until the program ends.  The strings returned belong to the registry
 * and last until the next call that returns a string.
 *
 * These are in libseatuya_catalog.a: a program that calls them links
 * every compiled model; one that names a single model by symbol
 * (tuya_cat_dev_STEM) links only that one.
 */
typedef struct tuya_cat_device tuya_model_t;

/* the model of stem STEM, or NULL */
const tuya_model_t *tuya_model_find(const char *stem);
/* the Ith model (0 up) that lists product id PRODUCT, run-time models
   first, or NULL past the last: one product may be several models */
const tuya_model_t *tuya_model_for_product(const char *product, int i);
/* how many models there are; the Ith, in the order of their stems */
int                 tuya_model_count(void);
const tuya_model_t *tuya_model_at(int i);
/*
 * A fact about model M: "stem", "name", "legacy" (tuya-local's
 * legacy_type), "products" (its product ids, each ended by a newline),
 * "source" ("compiled", or the file it was loaded from).  NULL for
 * another key.
 */
const char *tuya_model_info(const tuya_model_t *m, const char *key);
/*
 * Load the models of a .device file, or of every *.device file in a
 * directory, over those held.  The number of models loaded, or
 * TUYA_ERR_IO when PATH cannot be read; a file that does not parse is
 * skipped.  tuya_model_error() says what went wrong last in the call
 * ("FILE:LINE:COL: why"), or is NULL.  amend blocks are not applied:
 * they are for db/, the source of the compiled catalogue.
 */
int         tuya_model_load(const char *path);
const char *tuya_model_error(void);

/*
 * A device's model.  tuya_set_model() takes a stem or a product id; a
 * product listed by several models is decided as tuya-local decides it,
 * by the types of the dps the device has reported (tuya_match_model()
 * says which it would take, or NULL).  Both are in libseatuya_catalog.a,
 * as the registry is; tuya_use_model() takes a model by pointer, such as
 * &tuya_cat_dev_STEM, and needs no registry.  The model is the device's
 * until another is set.
 */
int tuya_set_model(tuya_device_t *dev, const char *stem_or_product);
const char *tuya_match_model(tuya_device_t *dev, const char *product);
int tuya_use_model(tuya_device_t *dev, const tuya_model_t *m);
const tuya_model_t *tuya_device_model(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Entities and their values                                         */
/* ------------------------------------------------------------------ */

/*
 * A model's entities are named by tuya-local's keys ("climate",
 * "switch_outlet_2", "sensor_temperature"), and each entity's properties
 * by the names of its dps ("temperature", "hvac_mode").  Values are text:
 * "55.5", "heat", "true".  They are read and written by tuya-local's
 * rules (its helpers/device_config.py): maps, conditions, redirects,
 * mirrors, scales, steps, ranges, inversions, masks of packed values.
 *
 * The device keeps the last value of every dp it has reported (every
 * frame is merged into it, from the moment a model is set), and the
 * rules read that: a condition on one dp, a redirect to another.
 *
 * tuya_get() is NULL when there is no value (TUYA_ERR_STATE: never
 * reported, or not valid now) or on an error (TUYA_ERR_INVAL);
 * tuya_entity_error() says why.  tuya_set() writes every dp the rules
 * ask for (a condition may set a second one) in one frame;
 * tuya_set_preview() says which, as "ID=JSON" lines, writing nothing.
 *
 * The *_info keys.  Entity: "kind", "name", "class", "category",
 * "translation", "translation-only", "hidden" (true, false, unavailable),
 * "deprecated" (what replaces it), "mode" (box, slider).  Property:
 * "dp", "type", "unit", "class", "readonly", "optional", "hidden",
 * "min", "max", "step", "scale" (as they are now: they may depend on
 * another dp), "precision", "values" (the labels a person may choose
 * now, each ended by a newline).  "" when a key has no value, NULL for
 * an unknown key.
 *
 * Every string returned belongs to the device and lasts until the next
 * call of this section on it.
 */
int         tuya_entity_count(tuya_device_t *dev);
const char *tuya_entity_at(tuya_device_t *dev, int i);
const char *tuya_entity_info(tuya_device_t *dev, const char *ent, const char *key);
int         tuya_prop_count(tuya_device_t *dev, const char *ent);
const char *tuya_prop_at(tuya_device_t *dev, const char *ent, int i);
const char *tuya_prop_info(tuya_device_t *dev, const char *ent, const char *prop,
                           const char *key);
const char *tuya_get(tuya_device_t *dev, const char *ent, const char *prop);
int         tuya_set(tuya_device_t *dev, const char *ent, const char *prop,
                     const char *value);
const char *tuya_set_preview(tuya_device_t *dev, const char *ent, const char *prop,
                             const char *value);
const char *tuya_entity_error(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Lifecycle                                                         */
/* ------------------------------------------------------------------ */

/*
 * Allocate a handle.  Does not touch the network.
 * On success *out receives the handle and TUYA_OK is returned.
 * On failure *out is set to NULL.
 */
int tuya_new(tuya_device_t **out, enum tuya_protocol proto);

/*
 * Allocate, set credentials, connect, and negotiate in one call.
 * Equivalent to tuya_new() + tuya_set_credentials() + tuya_connect_port().
 * On failure *out is NULL and nothing is left allocated.
 */
int tuya_open(tuya_device_t **out,
              const char *device_id,
              const char *host,
              const char *local_key,
              enum tuya_protocol proto);

/*
 * Disconnect if connected, then release the handle.
 * Safe on NULL.  All const char * obtained from this handle become
 * invalid.
 */
void tuya_free(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Credentials                                                       */
/* ------------------------------------------------------------------ */

/*
 * Copy device id and local key onto the handle.  Both are required
 * before any exchange.  The key is held here and is NOT an argument
 * to the frame, session, or write functions: there is exactly one
 * place a key can be wrong.
 */
int tuya_set_credentials(tuya_device_t *dev,
                         const char *device_id,
                         const char *local_key);

/*
 * Accessor family.  Return handle-owned strings, or NULL if unset.
 */
const char *tuya_device_id(const tuya_device_t *dev);
const char *tuya_local_key(const tuya_device_t *dev);
const char *tuya_host(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

enum { TUYA_DEFAULT_PORT = 6668 };

/*
 * Resolve host, connect (port defaults to TUYA_DEFAULT_PORT when 0),
 * and for 3.4/3.5 negotiate the session.  The host is retained for
 * tuya_reconnect_rc().
 *
 * In non-blocking mode this may return TUYA_ERR_AGAIN; poll
 * tuya_fd() for writability and call tuya_connect_resume().
 */
int tuya_connect_port(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);

/*
 * Reconnect to the retained host, re-negotiating if the protocol
 * requires it.  TUYA_ERR_STATE if no host has been set.
 */
int tuya_reconnect_rc(tuya_device_t *dev);

void tuya_disconnect(tuya_device_t *dev);

/*
 * Accessor family.
 *
 * tuya_fd() returns the underlying socket descriptor for select(),
 * poll(), kqueue() or epoll(), or -1 when not connected.  It is
 * intptr_t rather than int because a Win64 SOCKET is UINT_PTR and
 * Microsoft documents that it must not be assumed to fit in 32 bits.  It is
 * owned by the handle: do not close it, and do not read or write it
 * directly.  It exists so a caller can integrate with an event loop
 * instead of the library sleeping on the caller's behalf.
 *
 * tuya_errno() returns the code from the most recent failing call on
 * this handle, or TUYA_OK if the last call succeeded.
 */
intptr_t tuya_fd(const tuya_device_t *dev);
enum tuya_protocol tuya_protocol(const tuya_device_t *dev);
enum tuya_session_state tuya_session(const tuya_device_t *dev);
enum tuya_socket_state tuya_socket(const tuya_device_t *dev);
int tuya_errno(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Timing and retry                                                  */
/* ------------------------------------------------------------------ */

enum {
	TUYA_DEFAULT_TIMEOUT_MS  = 1000,
	TUYA_DEFAULT_RETRY_LIMIT = 5,
	TUYA_DEFAULT_RETRY_DELAY_MS = 100
};

/*
 * Round-trip timeout in milliseconds.  A call that would otherwise
 * block longer than this returns TUYA_ERR_TIMEOUT.  This is a real
 * deadline enforced against the socket, not a fixed sleep: a device
 * that answers in 8 ms costs 8 ms.
 */
int tuya_set_timeout(tuya_device_t *dev, int ms);

/*
 * On TUYA_ERR_IO or TUYA_ERR_TIMEOUT mid-exchange, disconnect and
 * retry up to limit times with delay_ms between attempts.  Set limit
 * to 0 to fail immediately, which is what an event-loop caller
 * driving its own retry policy wants.
 */
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);

/*
 * What tuya_set_timeout() and tuya_set_retry() set, or the defaults above;
 * TUYA_ERR_INVAL for a NULL handle.
 */
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);

/*
 * Non-blocking mode.  When enabled, calls that would block return
 * TUYA_ERR_AGAIN and the caller resumes them after polling
 * tuya_fd().  Default is blocking.
 */
int tuya_set_nonblocking(tuya_device_t *dev, int enable);


/* ------------------------------------------------------------------ */
/*  Poll set (required by TUYA_PROTO_V33_DEV22)                       */
/* ------------------------------------------------------------------ */

/*
 * The data points to request in a refresh under device22 firmware,
 * which has no "give me everything" query.  Copied; the caller's
 * array need not persist.
 *
 * This takes an array of ids rather than the JSON fragment
 * {"101":null,"102":null} that tinytuya and tuya-local use, because
 * an ABI that accepts JSON forces every binding to build JSON.  The
 * null-map is generated internally.
 *
 * Ignored by the other protocols.  Passing NULL with n == 0 clears
 * the set.
 */
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);

/*
 * device22 command remapping (status queries go out as CONTROL_NEW with
 * an all-null dps map instead of DP_QUERY, and writes use CONTROL_NEW
 * instead of CONTROL) is switched on and off by v1's
 * tuya_set_device22(dev, null_dps_json), which gives the dps too.  The
 * int form that stood here is internal (device_link.h:
 * tuya_device22_enable), by the author's decision of 2026-12-03 (POLICIES
 * 3.10).
 */

/*
 * Change the protocol version on an existing handle, reinitialising
 * the frame codec.  Refused while connected: the version cannot
 * change mid-session.  Paired with tuya_protocol_parse() so a config
 * string can be applied to a handle in two calls.
 */
int tuya_set_protocol(tuya_device_t *dev, enum tuya_protocol proto);


/* ------------------------------------------------------------------ */
/*  Reading state                                                     */
/* ------------------------------------------------------------------ */

/*
 * Query the device and replace the handle's result set.
 *
 * Returns TUYA_OK even when the device reports no data points; the
 * distinction from failure is the return code, and the count is read
 * with tuya_dp_count().  A device22 device acknowledges CONTROL_NEW
 * with an empty payload and pushes state as a separate STATUS frame;
 * that is handled internally within the timeout.
 */
int tuya_refresh(tuya_device_t *dev);

/*
 * Send a heartbeat.  Useful as a liveness and key check: a wrong key
 * yields TUYA_ERR_CRYPTO rather than silence.
 */
int tuya_ping(tuya_device_t *dev);

/*
 * Accessor family.  Read the result set left by the most recent
 * tuya_refresh(), tuya_write_commit(), or tuya_frame_decode().
 *
 * All are total on 0 <= i < tuya_dp_count().  Out of range yields 0,
 * TUYA_VAL_NONE, or NULL as appropriate -- not an error.
 */
int      tuya_dp_count(const tuya_device_t *dev);
int      tuya_dp_index(const tuya_device_t *dev, uint16_t dp);  /* -1 if absent */
uint16_t tuya_dp_id_at(const tuya_device_t *dev, int i);
int      tuya_dp_type_at(const tuya_device_t *dev, int i);      /* enum tuya_value_type */
int32_t  tuya_dp_int_at(const tuya_device_t *dev, int i);
const char *tuya_dp_str_at(const tuya_device_t *dev, int i);

/*
 * The whole result set as a JSON object, for callers that already
 * have a JSON parser and would rather use it.  Convenience only:
 * nothing in this API requires it, and no binding needs to parse it
 * to reach a value.  Handle-owned; NULL if there is no result set.
 */
const char *tuya_status_json(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Writing state                                                     */
/* ------------------------------------------------------------------ */

/*
 * Batched write.  Tuya accepts multiple data points in one CONTROL
 * frame, and setting them one at a time is both slower and racy --
 * a device can act on a half-applied set.  Sequence:
 *
 *     tuya_write_begin(dev);
 *     tuya_write_int(dev, 106, 5500);
 *     tuya_write_bool(dev, 1, 1);
 *     tuya_write_commit(dev);
 *
 * tuya_write_commit() sends one frame and replaces the result set
 * with the device's reply, so the accessor family reads back what
 * the device acknowledged.  tuya_write_abort() discards a pending
 * batch.  A begin with a batch already open discards the old one.
 */
int tuya_write_begin(tuya_device_t *dev);
int tuya_write_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_write_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_write_str(tuya_device_t *dev, uint16_t dp, const char *value);
/* a number with a fraction, written as v1's tuya_set_value_float wrote it
   ("%g", six significant digits, a point in every locale); a value that
   is not finite is refused, TUYA_ERR_INVAL */
int tuya_write_double(tuya_device_t *dev, uint16_t dp, double value);
int tuya_write_commit(tuya_device_t *dev);
void tuya_write_abort(tuya_device_t *dev);

/*
 * Single-value convenience: begin, write, commit.
 */
int tuya_set_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_set_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_set_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_set_double(tuya_device_t *dev, uint16_t dp, double value);


/* ------------------------------------------------------------------ */
/*  Raw frame access                                                  */
/* ------------------------------------------------------------------ */

/*
 * Escape hatch for commands this API does not model, for replaying
 * captures, and for testing.  Kept deliberately small.  The local key
 * is taken from the handle in every case.
 */

enum tuya_command {
	TUYA_CMD_UDP                      = 0,
	TUYA_CMD_AP_CONFIG                = 1,
	TUYA_CMD_ACTIVE                   = 2,
	TUYA_CMD_BIND                     = 3,
	TUYA_CMD_RENAME_GW                = 4,
	TUYA_CMD_RENAME_DEVICE            = 5,
	TUYA_CMD_UNBIND                   = 6,
	TUYA_CMD_CONTROL                  = 7,
	TUYA_CMD_STATUS                   = 8,
	TUYA_CMD_HEART_BEAT               = 9,
	TUYA_CMD_DP_QUERY                 = 10,
	TUYA_CMD_QUERY_WIFI               = 11,
	TUYA_CMD_TOKEN_BIND               = 12,
	TUYA_CMD_CONTROL_NEW              = 13,
	TUYA_CMD_ENABLE_WIFI              = 14,
	TUYA_CMD_DP_QUERY_NEW             = 16,
	TUYA_CMD_SCENE_EXECUTE            = 17,
	TUYA_CMD_UPDATEDPS                = 18,
	TUYA_CMD_UDP_NEW                  = 19,
	TUYA_CMD_AP_CONFIG_NEW            = 20,
	TUYA_CMD_GET_LOCAL_TIME           = 28,
	TUYA_CMD_WEATHER_OPEN             = 32,
	TUYA_CMD_WEATHER_DATA             = 33,
	TUYA_CMD_STATE_UPLOAD_SYN         = 34,
	TUYA_CMD_STATE_UPLOAD_SYN_RECV    = 35,
	TUYA_CMD_HEART_BEAT_STOP          = 37,
	TUYA_CMD_STREAM_TRANS             = 38,
	TUYA_CMD_GET_WIFI_STATUS          = 43,
	TUYA_CMD_WIFI_CONNECT_TEST        = 44,
	TUYA_CMD_GET_MAC                  = 45,
	TUYA_CMD_GET_IR_STATUS            = 46,
	TUYA_CMD_IR_TX_RX_TEST            = 47,
	TUYA_CMD_LAN_GW_ACTIVE            = 240,
	TUYA_CMD_LAN_SUB_DEV_REQUEST      = 241,
	TUYA_CMD_LAN_DELETE_SUB_DEV       = 242,
	TUYA_CMD_LAN_REPORT_SUB_DEV       = 243,
	TUYA_CMD_LAN_SCENE                = 244,
	TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245,
	TUYA_CMD_LAN_PUBLISH_APP_CONFIG   = 246,
	TUYA_CMD_LAN_EXPORT_APP_CONFIG    = 247,
	TUYA_CMD_LAN_PUBLISH_SCENE_PANEL  = 248,
	TUYA_CMD_LAN_REMOVE_GW            = 249,
	TUYA_CMD_LAN_CHECK_GW_UPDATE      = 250,
	TUYA_CMD_LAN_GW_UPDATE            = 251,
	TUYA_CMD_LAN_SET_GW_CHANNEL       = 252
};

/*
 * Build an encrypted frame into a caller buffer.  payload may be
 * NULL, in which case the standard payload for cmd is generated from
 * the handle's device id.  Returns the frame length in bytes, or a
 * negative TUYA_ERR_* -- TUYA_ERR_NOSPACE if cap is too small.
 */
int tuya_frame_build(tuya_device_t *dev,
                     enum tuya_command cmd,
                     const char *payload,
                     unsigned char *out, int cap);

/*
 * Decrypt and parse a received frame, replacing the result set.
 * Returns TUYA_OK, or TUYA_ERR_CRYPTO / TUYA_ERR_PROTOCOL.
 */
int tuya_frame_decode(tuya_device_t *dev,
                      const unsigned char *in, int len);

/*
 * Raw socket I/O.  Return bytes transferred, or a negative
 * TUYA_ERR_*.  A short read is not an error; TUYA_ERR_AGAIN in
 * non-blocking mode means no data yet.  tuya_recv_raw() first gives
 * back any bytes an exchange read beyond the frame it wanted.
 */
/* Optional wire trace for debugging: cb is called with each frame as it
 * is sent (tx=1) or received (tx=0), buffer and length -- the raw
 * on-wire bytes (encrypted for 3.x).  Pass NULL to disable. */
void tuya_set_trace(tuya_device_t *dev,
        void (*cb)(void *ctx, int tx, const unsigned char *buf, int len),
        void *ctx);

int tuya_send_raw(tuya_device_t *dev, const unsigned char *buf, int len);
int tuya_recv_raw(tuya_device_t *dev, unsigned char *buf, int cap);

/*
 * Receive one whole frame into buf, joining it from as many reads as it
 * takes, and passing over frames shorter than minsize (an empty ack is 28
 * bytes in 3.1 and 3.3; v1's tuya_receive skipped reads under 30).
 * Returns the frame's length; TUYA_ERR_TIMEOUT when none came within the
 * timeout, or at once TUYA_ERR_AGAIN in non-blocking mode;
 * TUYA_ERR_NOSPACE when it is longer than cap, and then it stays for the
 * next call.  Frames after it in the same read wait for the next call.
 */
int tuya_recv_frame(tuya_device_t *dev, unsigned char *buf, int cap,
                    int minsize);

/*
 * 1 when a receive would find something at once (bytes already read
 * count), or a send would not wait; 0 otherwise, and when not connected.
 * They never wait.
 */
int tuya_readable(const tuya_device_t *dev);
int tuya_writable(const tuya_device_t *dev);

/*
 * Largest frame the library will build or accept.  A caller sizing a
 * buffer with this cannot receive TUYA_ERR_NOSPACE.
 */
enum { TUYA_MAX_FRAME = 4096 };


/* ------------------------------------------------------------------ */
/*  Configuration files                                               */
/* ------------------------------------------------------------------ */

/*
 * The files a person writes: seatuya.conf (TOML, seatuya.conf(5)), the
 * devices' credentials, and tinytuya.json (JSON, tinytuya.json(5)), the
 * Tuya cloud credentials.  Their parsers are generated by hbnf from
 * grammars/seatuya.conf.hbnf and grammars/tinytuya.json.hbnf.
 *
 * A load always returns a handle (NULL only when memory runs out), to be
 * freed with tuya_conf_free().  tuya_conf_error() is NULL when the file
 * was read, else "FILE:LINE:COL: why" or "FILE: why".  tuya_conf_get()
 * gives the value of KEY in [TABLE] (TABLE NULL for tinytuya.json), or
 * NULL when it is not given or the file was not read; the string belongs
 * to the handle.
 */
typedef struct tuya_conf tuya_conf_t;

tuya_conf_t *tuya_conf_load(const char *path);
tuya_conf_t *tuya_conf_load_tinytuya(const char *path);
const char *tuya_conf_error(const tuya_conf_t *conf);
const char *tuya_conf_get(const tuya_conf_t *conf, const char *table,
    const char *key);
void tuya_conf_free(tuya_conf_t *conf);


/* ------------------------------------------------------------------ */
/*  The Tuya cloud                                                    */
/* ------------------------------------------------------------------ */

/*
 * A client of the Tuya cloud's OpenAPI (an IoT platform project's access
 * id and secret, as tinytuya.json holds them): signed calls, the token
 * and its renewal, a device's facts, the account's devices, a device's
 * thing model; and tuya_thing2dev(), a thing model to the text of a
 * .device file (seatuya-device(5)), which tuya_model_load() reads.
 * tuya_cloud(3) says it all.
 *
 * The library makes the requests and reads the replies; the bytes go
 * through a transport: tuya_cloud_use_https() sets the one in
 * libseatuya_cloud (TLS by libtls or OpenSSL); a C program may give its
 * own with tuya_cloud_set_transport().  A transport
 * sends REQUEST (LEN bytes, a whole HTTP/1.1 request) to HOST, port 443,
 * over TLS, hands every byte of the response to tuya_cloud_reply(), and
 * returns TUYA_OK or a TUYA_ERR_*.
 *
 * REGION is a data centre ("us", "us-e", "eu", "eu-w", "cn", "in", "sg")
 * or a host name; KEY and SECRET may be NULL for a handle that only runs
 * tuya_thing2dev().  The strings returned belong to the handle and last
 * until its next call that returns a string; NULL is a failure, and
 * tuya_cloud_error() says why (NULL when the last call succeeded).
 * tuya_cloud_device_info(c, id, "local_key") is a device's local key:
 * a secret.
 */
typedef struct tuya_cloud tuya_cloud_t;

typedef int (*tuya_cloud_send_t)(void *arg, tuya_cloud_t *c, const char *host,
    const char *request, int len);

int tuya_cloud_new(tuya_cloud_t **out, const char *region, const char *key,
    const char *secret);
void tuya_cloud_free(tuya_cloud_t *c);
void tuya_cloud_set_transport(tuya_cloud_t *c, tuya_cloud_send_t send, void *arg);
int tuya_cloud_reply(tuya_cloud_t *c, const char *bytes, int len);

const char *tuya_cloud_call(tuya_cloud_t *c, const char *method, const char *path,
    const char *body);
const char *tuya_cloud_device_info(tuya_cloud_t *c, const char *device_id,
    const char *key);
int tuya_cloud_devices(tuya_cloud_t *c, const char *device_id);
const char *tuya_cloud_device_at(tuya_cloud_t *c, int i, const char *key);
const char *tuya_cloud_thing_model(tuya_cloud_t *c, const char *device_id);
const char *tuya_thing2dev(tuya_cloud_t *c, const char *model_json,
    const char *product, const char *product_name);
const char *tuya_cloud_error(tuya_cloud_t *c);

/*
 * Reports of models seatuya does not know (tuya_report(3)).  A report is
 * the text of a .device made from a device's thing model, with seatuya's
 * version and the product's category: no device id, local key, address,
 * account or token, nor the name the user gave the device.  It is sent
 * only after the user's yes, given to tuya_report_answer(), and only by
 * tuya_report_send().  Every answer and every send is kept in an
 * append-only journal, $XDG_STATE_HOME/seatuya/report.journal
 * (seatuya-report.journal(5)), so a product is asked about once.
 *
 * tuya_report_make() makes the report of a device's product and keeps it
 * on the handle; tuya_report_install() writes its model where
 * tuya_model_load() finds it, and gives the file's path.
 * tuya_report_state() is TUYA_REPORT_* for a product, or a TUYA_ERR_*.
 * tuya_report_answer() records the user's answer for the report last
 * made (a yes keeps the report to send); tuya_report_send() sends a kept
 * report by HTTPS POST to tuya_report_url(), which configure
 * --with-report-url gives, or tuya_report_set_url() (https://HOST/PATH).
 */
enum {
	TUYA_REPORT_UNASKED  = 0,   /* never asked */
	TUYA_REPORT_DECLINED = 1,   /* the user said no */
	TUYA_REPORT_ACCEPTED = 2,   /* the user said yes; not sent yet */
	TUYA_REPORT_SENT     = 3
};

const char *tuya_report_make(tuya_cloud_t *c, const char *device_id);
const char *tuya_report_install(tuya_cloud_t *c);
int tuya_report_state(tuya_cloud_t *c, const char *product);
int tuya_report_answer(tuya_cloud_t *c, int yes);
int tuya_report_send(tuya_cloud_t *c, const char *product);
int tuya_report_set_url(tuya_cloud_t *c, const char *url);
const char *tuya_report_url(tuya_cloud_t *c);

/*
 * In libseatuya_cloud: HTTPS by libtls or OpenSSL (ARG is unused), and
 * tuya_cloud_use_https(c), which makes it C's transport: what a binding
 * calls, passing no function pointer.
 */
int tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host,
    const char *request, int len);
int tuya_cloud_use_https(tuya_cloud_t *c);


#ifdef __cplusplus
}
#endif

#endif /* SEATUYA_H */
