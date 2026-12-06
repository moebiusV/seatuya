#ifndef SEATUYA_CORE_H
#define SEATUYA_CORE_H

#include <stdint.h>

/* the public types and calls */
#include "seatuya.h"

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

/* tuya_abi_version, enum tuya_err, tuya_errstr: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Protocol versions                                                 */
/* ------------------------------------------------------------------ */

/*
 * Note that the "device22" quirk is NOT a protocol version and does
 * not appear here.  It changes which command carries a status query
 * (CONTROL_NEW with an all-null dps map instead of DP_QUERY) and
 * nothing about framing, so it is orthogonal to the version and is
 * set with tuya_set_device22(dev, null_dps_json).  tinytuya
 * models it the same way, as a dev_type attribute; tuya-local instead
 * folds it into its version list as "3.22", which conflates two
 * independent axes.
 */
/* enum tuya_protocol: seatuya.h */


/* tuya_protocol_parse, tuya_protocol_name: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Session and socket state                                          */
/* ------------------------------------------------------------------ */

/* enum tuya_session_state: seatuya.h */

/*
 * The states, with the values tuyapp's Tuya::TCP::Socket gave them (seatuya.h):
 * NO_SUCH_HOST and NO_SOCK_AVAIL when a connect failed to resolve the host
 * or to make a socket, FAILED when it failed otherwise, while still
 * connecting it was dropped, or the line was lost; DISCONNECTED before a
 * connect and after a disconnect; CONNECTED after a connect; READY after
 * a negotiated session, RECEIVING from a send until a whole frame
 * has come back, then READY again.
 */
/* enum tuya_socket_state: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Data point value types                                            */
/* ------------------------------------------------------------------ */

/* enum tuya_value_type: seatuya.h */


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

/* tuya_new, tuya_open, tuya_free: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Credentials                                                       */
/* ------------------------------------------------------------------ */

/* tuya_set_credentials, tuya_device_id, tuya_local_key, tuya_host: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

/* TUYA_DEFAULT_PORT: seatuya.h */

/* tuya_connect, tuya_connect_resume, tuya_reconnect,
   tuya_disconnect, tuya_fd, tuya_protocol, tuya_session, tuya_socket,
   tuya_errno: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Timing and retry                                                  */
/* ------------------------------------------------------------------ */

/* TUYA_DEFAULT_RETRY_LIMIT and TUYA_DEFAULT_RETRY_DELAY_MS: seatuya.h */
/* TUYA_DEFAULT_TIMEOUT_MS, tuya_set_timeout, tuya_set_retry, tuya_timeout,
   tuya_retry_limit, tuya_retry_delay, tuya_set_nonblocking: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Poll set (required by TUYA_PROTO_V33_DEV22)                       */
/* ------------------------------------------------------------------ */

/* tuya_set_poll_dps: seatuya.h */

/*
 * device22 command remapping (status queries go out as CONTROL_NEW with
 * an all-null dps map instead of DP_QUERY, and writes use CONTROL_NEW
 * instead of CONTROL) is switched on and off by
 * tuya_set_device22(dev, null_dps_json), which gives the dps too.  The
 * int form is internal (device_link.h: tuya_device22_enable), by the
 * author's decision of 2026-12-03 (POLICIES 3.10).
 */

/* tuya_set_protocol: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Reading state                                                     */
/* ------------------------------------------------------------------ */

/* tuya_refresh, tuya_ping, the tuya_dp_* accessors, tuya_status_json:
   seatuya.h */


/* ------------------------------------------------------------------ */
/*  Writing state                                                     */
/* ------------------------------------------------------------------ */

/* tuya_write_begin ... tuya_write_abort, tuya_set_bool ... tuya_set_number:
   seatuya.h */


/* ------------------------------------------------------------------ */
/*  Raw frame access                                                  */
/* ------------------------------------------------------------------ */

/* TUYA_MAX_FRAME, tuya_frame_build, tuya_frame_decode, tuya_send,
   tuya_recv, tuya_recv_frame, tuya_readable, tuya_writable,
   tuya_trace_fn, tuya_set_trace: seatuya.h */


/* ------------------------------------------------------------------ */
/*  Configuration files                                               */
/* ------------------------------------------------------------------ */

/*
 * The files a person writes: seatuya.conf (TOML, seatuya.conf(5)), the
 * devices' credentials, and tinytuya.json (JSON, tinytuya.json(5)), the
 * Tuya cloud credentials.  Their parsers are generated by hbnf from
 * grammars/seatuya.conf.hbnf and grammars/tinytuya.json.hbnf.
 *
 * A load puts a handle into *out, to be freed with tuya_conf_free(), and
 * returns TUYA_OK when the file was read, TUYA_ERR_IO when it could not
 * be, TUYA_ERR_PROTOCOL when it is not good, TUYA_ERR_NOMEM (*out NULL)
 * when memory ran out.  tuya_conf_error() gives that code and, in *out,
 * "FILE:LINE:COL: why" or "FILE: why" ("" when the file was read).
 * tuya_conf_get() puts the value of KEY in [TABLE] (TABLE NULL for
 * tinytuya.json) into *out: TUYA_OK, or TUYA_ERR_ABSENT (with *out "")
 * when it is not given or the file was not read; the string belongs to
 * the handle.
 */
typedef struct tuya_conf tuya_conf_t;

int tuya_conf_load(const char *path, tuya_conf_t **out);
int tuya_conf_load_tinytuya(const char *path, tuya_conf_t **out);
int tuya_conf_error(const tuya_conf_t *conf, const char **out);
int tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key,
    const char **out);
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

#endif /* SEATUYA_CORE_H */
