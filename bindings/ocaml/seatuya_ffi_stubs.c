/*
 * seatuya_ffi_stubs.c -- the raw layer of seatuya's OCaml binding: the
 * C stubs of the module Seatuya_ffi (seatuya_ffi.ml).
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * seatuya_ffi_NAME calls NAME of libseatuya (seatuya(3)).  A handle is a
 * custom block holding the pointer and, while a callback is set on it,
 * the root that keeps the OCaml function; its finalizer frees it unless
 * its free call has.  Strings and bytes are copied out of the OCaml
 * heap before the call, for a callback may run the GC, which moves them.
 * ocamlopt builds it with the program, with -cclib -lseatuya.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <caml/alloc.h>
#include <caml/callback.h>
#include <caml/custom.h>
#include <caml/fail.h>
#include <caml/memory.h>
#include <caml/mlvalues.h>

#include <seatuya/seatuya.h>

/* a handle: the C pointer (NULL once freed) and the callback's root */
struct box {
	void *p;
	value *root;
};

/* the callback's root, dropped */
static void
drop(struct box *b)
{
	if (b->root) {
		caml_remove_generational_global_root(b->root);
		caml_stat_free(b->root);
		b->root = NULL;
	}
}

/* the handle in V, of the type TYPE; Failure when it is freed */
static void *
ptr_of(value v, const char *type)
{
	struct box *b = Data_custom_val(v);
	if (!b->p)
		caml_failwith(type);
	return b->p;
}

/* a copy of the string V for C, or NULL when it is empty */
static char *
str_dup(value v)
{
	return caml_string_length(v) ? caml_stat_strdup(String_val(v)) : NULL;
}

/* a copy of the bytes of V; its length into LEN */
static unsigned char *
bytes_dup(value v, int *len)
{
	size_t n = caml_string_length(v);
	unsigned char *p = caml_stat_alloc(n > 0 ? n : 1);
	memcpy(p, String_val(v), n);
	*len = (int)n;
	return p;
}

/* the int array V as uint16_t values; how many into COUNT */
static uint16_t *
array_dup(value v, int *count)
{
	mlsize_t i, n = Wosize_val(v);
	uint16_t *p = caml_stat_alloc((n > 0 ? n : 1) * sizeof *p);
	for (i = 0; i < n; i++) {
		long x = Long_val(Field(v, i));
		if (x < 0 || x > 65535) {
			caml_stat_free(p);
			caml_invalid_argument("seatuya: a data point is from 0 to 65535");
		}
		p[i] = (uint16_t)x;
	}
	*count = (int)n;
	return p;
}

/* the function in the option F kept in V's root, and the root (the
   callback's ctx); NULL for None (the root is dropped after the call) */
static void *
keep(value v, value f)
{
	struct box *b = Data_custom_val(v);
	if (!b->p)
		caml_failwith("seatuya: the handle is freed");
	if (!Is_some(f))
		return NULL;
	if (!b->root) {
		b->root = caml_stat_alloc(sizeof *b->root);
		*b->root = Some_val(f);
		caml_register_generational_global_root(b->root);
	} else
		caml_modify_generational_global_root(b->root, Some_val(f));
	return b->root;
}

/* a tuya_device_t: freed by the GC unless tuya_free has freed it */
static void
fin_tuya_device_t(value v)
{
	struct box *b = Data_custom_val(v);
	if (b->p)
		tuya_free(b->p);
	b->p = NULL;
	drop(b);
}

static struct custom_operations ops_tuya_device_t = {
	"seatuya.tuya_device_t", fin_tuya_device_t, custom_compare_default,
	custom_hash_default, custom_serialize_default, custom_deserialize_default,
	custom_compare_ext_default, custom_fixed_length_default,
};

static value
wrap_tuya_device_t(tuya_device_t *p)
{
	value v = caml_alloc_custom(&ops_tuya_device_t, sizeof(struct box), 0, 1);
	struct box *b = Data_custom_val(v);
	b->p = p;
	b->root = NULL;
	return v;
}

/* a tuya_conf_t: freed by the GC unless tuya_conf_free has freed it */
static void
fin_tuya_conf_t(value v)
{
	struct box *b = Data_custom_val(v);
	if (b->p)
		tuya_conf_free(b->p);
	b->p = NULL;
	drop(b);
}

static struct custom_operations ops_tuya_conf_t = {
	"seatuya.tuya_conf_t", fin_tuya_conf_t, custom_compare_default,
	custom_hash_default, custom_serialize_default, custom_deserialize_default,
	custom_compare_ext_default, custom_fixed_length_default,
};

static value
wrap_tuya_conf_t(tuya_conf_t *p)
{
	value v = caml_alloc_custom(&ops_tuya_conf_t, sizeof(struct box), 0, 1);
	struct box *b = Data_custom_val(v);
	b->p = p;
	b->root = NULL;
	return v;
}

/* a tuya_obj_t: freed by the GC unless tuya_obj_free has freed it */
static void
fin_tuya_obj_t(value v)
{
	struct box *b = Data_custom_val(v);
	if (b->p)
		tuya_obj_free(b->p);
	b->p = NULL;
	drop(b);
}

static struct custom_operations ops_tuya_obj_t = {
	"seatuya.tuya_obj_t", fin_tuya_obj_t, custom_compare_default,
	custom_hash_default, custom_serialize_default, custom_deserialize_default,
	custom_compare_ext_default, custom_fixed_length_default,
};

static value
wrap_tuya_obj_t(tuya_obj_t *p)
{
	value v = caml_alloc_custom(&ops_tuya_obj_t, sizeof(struct box), 0, 1);
	struct box *b = Data_custom_val(v);
	b->p = p;
	b->root = NULL;
	return v;
}

/* a tuya_cloud_t: freed by the GC unless tuya_cloud_free has freed it */
static void
fin_tuya_cloud_t(value v)
{
	struct box *b = Data_custom_val(v);
	if (b->p)
		tuya_cloud_free(b->p);
	b->p = NULL;
	drop(b);
}

static struct custom_operations ops_tuya_cloud_t = {
	"seatuya.tuya_cloud_t", fin_tuya_cloud_t, custom_compare_default,
	custom_hash_default, custom_serialize_default, custom_deserialize_default,
	custom_compare_ext_default, custom_fixed_length_default,
};

static value
wrap_tuya_cloud_t(tuya_cloud_t *p)
{
	value v = caml_alloc_custom(&ops_tuya_cloud_t, sizeof(struct box), 0, 1);
	struct box *b = Data_custom_val(v);
	b->p = p;
	b->root = NULL;
	return v;
}

/* told of each frame sent or received: calls the OCaml function;
   an exception it raises goes no further */
static void
trampoline_tuya_trace_fn(void *ctx, int tx, const unsigned char *buf, int len)
{
	CAMLparam0();
	CAMLlocal3(a0, a1, a2);
	a0 = Val_long((long)tx);
	a1 = caml_alloc_initialized_string((mlsize_t)(len > 0 ? len : 0), (const char *)buf);
	(void)caml_callback2_exn(*(value *)ctx, a0, a1);
	CAMLreturn0;
}

/* ---- Version ---- */

/* the library's version, "0.2.0" */
CAMLprim value
seatuya_ffi_tuya_version(value v_unit)
{
	CAMLparam1(v_unit);
	CAMLlocal3(res, ov, sv);
	const char *rv = tuya_version();
	res = caml_copy_string(rv ? rv : "");
	CAMLreturn(res);
}

/* the ABI generation, raised only when a symbol changes meaning or goes */
CAMLprim value
seatuya_ffi_tuya_abi_version(value v_unit)
{
	CAMLparam1(v_unit);
	CAMLlocal3(res, ov, sv);
	int rv = tuya_abi_version();
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Status codes ---- */

/* the words for a status code */
CAMLprim value
seatuya_ffi_tuya_errstr(value v_err)
{
	CAMLparam1(v_err);
	CAMLlocal3(res, ov, sv);
	int c_err = (int)Long_val(v_err);
	const char *rv = tuya_errstr(c_err);
	res = caml_copy_string(rv ? rv : "");
	CAMLreturn(res);
}

/* ---- Rules ---- */

/* ---- Tuya command types ---- */

/* ---- Protocol versions ---- */

/* ---- Session state ---- */

/* ---- Socket state ---- */

/* ---- Opaque device handle ---- */

/* ---- Constants ---- */

/* ---- Protocol names ---- */

/* a protocol version from its name, "3.1" to "3.5" */
CAMLprim value
seatuya_ffi_tuya_protocol_parse(value v_s)
{
	CAMLparam1(v_s);
	CAMLlocal3(res, ov, sv);
	char *c_s = str_dup(v_s);
	enum tuya_protocol c_out = 0;
	int rv = tuya_protocol_parse(c_s, &c_out);
	if (c_s)
		caml_stat_free(c_s);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = Val_long((long)c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the name of a protocol version, "3.3", into *out */
CAMLprim value
seatuya_ffi_tuya_protocol_name(value v_p)
{
	CAMLparam1(v_p);
	CAMLlocal3(res, ov, sv);
	enum tuya_protocol c_p = (enum tuya_protocol)Long_val(v_p);
	const char *c_out = NULL;
	int rv = tuya_protocol_name(c_p, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* ---- Handles ---- */

/* a new handle, not connected, into *out */
CAMLprim value
seatuya_ffi_tuya_new(value v_version)
{
	CAMLparam1(v_version);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_out = NULL;
	char *c_version = str_dup(v_version);
	int rv = tuya_new(&c_out, c_version);
	if (c_version)
		caml_stat_free(c_version);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_device_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a new handle into *out, its credentials set, connected and negotiated */
CAMLprim value
seatuya_ffi_tuya_open(value v_device_id, value v_host, value v_local_key, value v_version)
{
	CAMLparam4(v_device_id, v_host, v_local_key, v_version);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_out = NULL;
	char *c_device_id = str_dup(v_device_id);
	char *c_host = str_dup(v_host);
	char *c_local_key = str_dup(v_local_key);
	char *c_version = str_dup(v_version);
	int rv = tuya_open(&c_out, c_device_id, c_host, c_local_key, c_version);
	if (c_device_id)
		caml_stat_free(c_device_id);
	if (c_host)
		caml_stat_free(c_host);
	if (c_local_key)
		caml_stat_free(c_local_key);
	if (c_version)
		caml_stat_free(c_version);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_device_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* disconnect and free a handle */
CAMLprim value
seatuya_ffi_tuya_free(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	struct box *b_dev = Data_custom_val(v_dev);
	if (!b_dev->p)
		CAMLreturn(Val_unit);
	tuya_free(b_dev->p);
	b_dev->p = NULL;
	drop(b_dev);
	CAMLreturn(Val_unit);
}

/* change the protocol of a handle that is not connected */
CAMLprim value
seatuya_ffi_tuya_set_protocol(value v_dev, value v_version)
{
	CAMLparam2(v_dev, v_version);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_version = str_dup(v_version);
	int rv = tuya_set_protocol(c_dev, c_version);
	if (c_version)
		caml_stat_free(c_version);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* set a handle's protocol and device22 from what is known of the product */
CAMLprim value
seatuya_ffi_tuya_overlay_apply(value v_dev, value v_product_id, value v_config_stem)
{
	CAMLparam3(v_dev, v_product_id, v_config_stem);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_product_id = str_dup(v_product_id);
	char *c_config_stem = str_dup(v_config_stem);
	int rv = tuya_overlay_apply(c_dev, c_product_id, c_config_stem);
	if (c_product_id)
		caml_stat_free(c_product_id);
	if (c_config_stem)
		caml_stat_free(c_config_stem);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* set the device id and local key */
CAMLprim value
seatuya_ffi_tuya_set_credentials(value v_dev, value v_device_id, value v_local_key)
{
	CAMLparam3(v_dev, v_device_id, v_local_key);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_device_id = str_dup(v_device_id);
	char *c_local_key = str_dup(v_local_key);
	int rv = tuya_set_credentials(c_dev, c_device_id, c_local_key);
	if (c_device_id)
		caml_stat_free(c_device_id);
	if (c_local_key)
		caml_stat_free(c_local_key);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the device id, into *out */
CAMLprim value
seatuya_ffi_tuya_device_id(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_device_id(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the local key, into *out */
CAMLprim value
seatuya_ffi_tuya_local_key(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_local_key(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the host it connects to, into *out */
CAMLprim value
seatuya_ffi_tuya_host(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_host(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the protocol version */
CAMLprim value
seatuya_ffi_tuya_protocol(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	enum tuya_protocol rv = tuya_protocol(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the state of the session */
CAMLprim value
seatuya_ffi_tuya_session(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	enum tuya_session_state rv = tuya_session(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the state of the socket */
CAMLprim value
seatuya_ffi_tuya_socket(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	enum tuya_socket_state rv = tuya_socket(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the status code of the handle's last failing call, TUYA_OK when it succeeded */
CAMLprim value
seatuya_ffi_tuya_errno(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_errno(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Connection ---- */

/* connect to a host and port and negotiate the session */
CAMLprim value
seatuya_ffi_tuya_connect(value v_dev, value v_host, value v_port)
{
	CAMLparam3(v_dev, v_host, v_port);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_host = str_dup(v_host);
	int c_port = (int)Long_val(v_port);
	int rv = tuya_connect(c_dev, c_host, c_port);
	if (c_host)
		caml_stat_free(c_host);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* carry on a non-blocking connect */
CAMLprim value
seatuya_ffi_tuya_connect_resume(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_connect_resume(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* close the connection */
CAMLprim value
seatuya_ffi_tuya_disconnect(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	tuya_disconnect(c_dev);
	res = Val_unit;
	CAMLreturn(res);
}

/* reconnect to the same host, with a status code */
CAMLprim value
seatuya_ffi_tuya_reconnect(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_reconnect(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the socket, for an event loop; -1 when not connected */
CAMLprim value
seatuya_ffi_tuya_fd(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	intptr_t rv = tuya_fd(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Timing and retry ---- */

/* the deadline of a round trip, in milliseconds */
CAMLprim value
seatuya_ffi_tuya_set_timeout(value v_dev, value v_ms)
{
	CAMLparam2(v_dev, v_ms);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_ms = (int)Long_val(v_ms);
	int rv = tuya_set_timeout(c_dev, c_ms);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* how often, and how far apart, a failed exchange is retried */
CAMLprim value
seatuya_ffi_tuya_set_retry(value v_dev, value v_limit, value v_delay_ms)
{
	CAMLparam3(v_dev, v_limit, v_delay_ms);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_limit = (int)Long_val(v_limit);
	int c_delay_ms = (int)Long_val(v_delay_ms);
	int rv = tuya_set_retry(c_dev, c_limit, c_delay_ms);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the deadline of a round trip, in milliseconds */
CAMLprim value
seatuya_ffi_tuya_timeout(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_timeout(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* how often a failed exchange is retried */
CAMLprim value
seatuya_ffi_tuya_retry_limit(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_retry_limit(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the milliseconds between retries */
CAMLprim value
seatuya_ffi_tuya_retry_delay(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_retry_delay(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* non-blocking mode on (1) or off (0) */
CAMLprim value
seatuya_ffi_tuya_set_nonblocking(value v_dev, value v_enable)
{
	CAMLparam2(v_dev, v_enable);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_enable = (int)Long_val(v_enable);
	int rv = tuya_set_nonblocking(c_dev, c_enable);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- device22 ---- */

/* the data points a device22 status query asks for */
CAMLprim value
seatuya_ffi_tuya_set_poll_dps(value v_dev, value v_dps)
{
	CAMLparam2(v_dev, v_dps);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_n = 0;
	uint16_t *c_dps = array_dup(v_dps, &c_n);
	int rv = tuya_set_poll_dps(c_dev, c_dps, c_n);
	if (c_dps)
		caml_stat_free(c_dps);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* poll the data points named (device22 mode), or stop with NULL */
CAMLprim value
seatuya_ffi_tuya_set_device22(value v_dev, value v_null_dps_json)
{
	CAMLparam2(v_dev, v_null_dps_json);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_null_dps_json = str_dup(v_null_dps_json);
	tuya_set_device22(c_dev, c_null_dps_json);
	if (c_null_dps_json)
		caml_stat_free(c_null_dps_json);
	res = Val_unit;
	CAMLreturn(res);
}

/* whether device22 mode is on */
CAMLprim value
seatuya_ffi_tuya_is_device22(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	bool rv = tuya_is_device22(c_dev);
	res = Val_bool(rv);
	CAMLreturn(res);
}

/* ---- Data points ---- */

/* ask the device for its data points and keep them on the handle */
CAMLprim value
seatuya_ffi_tuya_refresh(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_refresh(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a heartbeat: whether the device answers */
CAMLprim value
seatuya_ffi_tuya_ping(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_ping(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* how many data points the handle holds */
CAMLprim value
seatuya_ffi_tuya_dp_count(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_dp_count(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the position of data point dp, or -1 */
CAMLprim value
seatuya_ffi_tuya_dp_index(value v_dev, value v_dp)
{
	CAMLparam2(v_dev, v_dp);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	int rv = tuya_dp_index(c_dev, c_dp);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the id of the data point at position i */
CAMLprim value
seatuya_ffi_tuya_dp_id_at(value v_dev, value v_i)
{
	CAMLparam2(v_dev, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_i = (int)Long_val(v_i);
	uint16_t rv = tuya_dp_id_at(c_dev, c_i);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the kind of the value at position i, enum tuya_value_type */
CAMLprim value
seatuya_ffi_tuya_dp_type_at(value v_dev, value v_i)
{
	CAMLparam2(v_dev, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_i = (int)Long_val(v_i);
	int rv = tuya_dp_type_at(c_dev, c_i);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the value at position i, a bool or int */
CAMLprim value
seatuya_ffi_tuya_dp_int_at(value v_dev, value v_i)
{
	CAMLparam2(v_dev, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_i = (int)Long_val(v_i);
	int32_t rv = tuya_dp_int_at(c_dev, c_i);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the value at position i as text, into *out */
CAMLprim value
seatuya_ffi_tuya_dp_str_at(value v_dev, value v_i)
{
	CAMLparam2(v_dev, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_i = (int)Long_val(v_i);
	const char *c_out = NULL;
	int rv = tuya_dp_str_at(c_dev, c_i, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the data points as the device sent them, JSON, into *out */
CAMLprim value
seatuya_ffi_tuya_status_json(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_status_json(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* ---- Writing data points ---- */

/* open a batch of writes */
CAMLprim value
seatuya_ffi_tuya_write_begin(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_write_begin(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* add a bool (0 or 1) to the batch */
CAMLprim value
seatuya_ffi_tuya_write_bool(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	int c_value = (int)Long_val(v_value);
	int rv = tuya_write_bool(c_dev, c_dp, c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* add an integer to the batch */
CAMLprim value
seatuya_ffi_tuya_write_int(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	int32_t c_value = (int32_t)Long_val(v_value);
	int rv = tuya_write_int(c_dev, c_dp, c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* add a string to the batch */
CAMLprim value
seatuya_ffi_tuya_write_str(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	char *c_value = str_dup(v_value);
	int rv = tuya_write_str(c_dev, c_dp, c_value);
	if (c_value)
		caml_stat_free(c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* add a number, given as text, to the batch */
CAMLprim value
seatuya_ffi_tuya_write_number(value v_dev, value v_dp, value v_text)
{
	CAMLparam3(v_dev, v_dp, v_text);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	char *c_text = str_dup(v_text);
	int rv = tuya_write_number(c_dev, c_dp, c_text);
	if (c_text)
		caml_stat_free(c_text);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* send the batch in one frame and keep the answer */
CAMLprim value
seatuya_ffi_tuya_write_commit(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_write_commit(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* drop the batch */
CAMLprim value
seatuya_ffi_tuya_write_abort(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	tuya_write_abort(c_dev);
	res = Val_unit;
	CAMLreturn(res);
}

/* write one bool (0 or 1) */
CAMLprim value
seatuya_ffi_tuya_set_bool(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	int c_value = (int)Long_val(v_value);
	int rv = tuya_set_bool(c_dev, c_dp, c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* write one integer */
CAMLprim value
seatuya_ffi_tuya_set_int(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	int32_t c_value = (int32_t)Long_val(v_value);
	int rv = tuya_set_int(c_dev, c_dp, c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* write one string */
CAMLprim value
seatuya_ffi_tuya_set_str(value v_dev, value v_dp, value v_value)
{
	CAMLparam3(v_dev, v_dp, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	char *c_value = str_dup(v_value);
	int rv = tuya_set_str(c_dev, c_dp, c_value);
	if (c_value)
		caml_stat_free(c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* write one number, given as text */
CAMLprim value
seatuya_ffi_tuya_set_number(value v_dev, value v_dp, value v_text)
{
	CAMLparam3(v_dev, v_dp, v_text);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	uint16_t c_dp = (uint16_t)Long_val(v_dp);
	char *c_text = str_dup(v_text);
	int rv = tuya_set_number(c_dev, c_dp, c_text);
	if (c_text)
		caml_stat_free(c_text);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Raw frames ---- */

/* an encrypted frame for a command, into the caller's buffer */
CAMLprim value
seatuya_ffi_tuya_frame_build(value v_dev, value v_cmd, value v_payload, value v_cap)
{
	CAMLparam4(v_dev, v_cmd, v_payload, v_cap);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	enum tuya_command c_cmd = (enum tuya_command)Long_val(v_cmd);
	char *c_payload = str_dup(v_payload);
	int c_cap = Int_val(v_cap);
	unsigned char *c_out = caml_stat_alloc((size_t)(c_cap > 0 ? c_cap : 1));
	int rv = tuya_frame_build(c_dev, c_cmd, c_payload, c_out, c_cap);
	if (c_payload)
		caml_stat_free(c_payload);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_alloc_initialized_string((mlsize_t)(rv > 0 ? rv : 0), (const char *)c_out);
	caml_stat_free(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* decrypt a received frame and keep its data points */
CAMLprim value
seatuya_ffi_tuya_frame_decode(value v_dev, value v_in)
{
	CAMLparam2(v_dev, v_in);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_len = 0;
	unsigned char *c_in = bytes_dup(v_in, &c_len);
	int rv = tuya_frame_decode(c_dev, c_in, c_len);
	if (c_in)
		caml_stat_free(c_in);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* send bytes as they are */
CAMLprim value
seatuya_ffi_tuya_send(value v_dev, value v_buf)
{
	CAMLparam2(v_dev, v_buf);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_len = 0;
	unsigned char *c_buf = bytes_dup(v_buf, &c_len);
	int rv = tuya_send(c_dev, c_buf, c_len);
	if (c_buf)
		caml_stat_free(c_buf);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* receive what bytes there are */
CAMLprim value
seatuya_ffi_tuya_recv(value v_dev, value v_cap)
{
	CAMLparam2(v_dev, v_cap);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_cap = Int_val(v_cap);
	unsigned char *c_buf = caml_stat_alloc((size_t)(c_cap > 0 ? c_cap : 1));
	int rv = tuya_recv(c_dev, c_buf, c_cap);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_alloc_initialized_string((mlsize_t)(rv > 0 ? rv : 0), (const char *)c_buf);
	caml_stat_free(c_buf);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* receive one whole frame */
CAMLprim value
seatuya_ffi_tuya_recv_frame(value v_dev, value v_cap, value v_minsize)
{
	CAMLparam3(v_dev, v_cap, v_minsize);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_cap = Int_val(v_cap);
	unsigned char *c_buf = caml_stat_alloc((size_t)(c_cap > 0 ? c_cap : 1));
	int c_minsize = (int)Long_val(v_minsize);
	int rv = tuya_recv_frame(c_dev, c_buf, c_cap, c_minsize);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_alloc_initialized_string((mlsize_t)(rv > 0 ? rv : 0), (const char *)c_buf);
	caml_stat_free(c_buf);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* 1 when a receive would not wait */
CAMLprim value
seatuya_ffi_tuya_readable(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_readable(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* 1 when a send would not wait */
CAMLprim value
seatuya_ffi_tuya_writable(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_writable(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a function told of every frame, for debugging */
CAMLprim value
seatuya_ffi_tuya_set_trace(value v_dev, value v_cb)
{
	CAMLparam2(v_dev, v_cb);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	tuya_trace_fn c_cb = Is_some(v_cb) ? trampoline_tuya_trace_fn : NULL;
	void *c_ctx = keep(v_dev, v_cb);
	tuya_set_trace(c_dev, c_cb, c_ctx);
	if (!c_ctx)
		drop(Data_custom_val(v_dev));
	res = Val_unit;
	CAMLreturn(res);
}

/* ---- The handshake, step by step ---- */

/* connect to a host and port without the handshake */
CAMLprim value
seatuya_ffi_tuya_connect_tcp(value v_dev, value v_host, value v_port)
{
	CAMLparam3(v_dev, v_host, v_port);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_host = str_dup(v_host);
	int c_port = (int)Long_val(v_port);
	int rv = tuya_connect_tcp(c_dev, c_host, c_port);
	if (c_host)
		caml_stat_free(c_host);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* send the handshake's opening frame */
CAMLprim value
seatuya_ffi_tuya_session_begin(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_session_begin(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* check the device's answer and send the closing frame */
CAMLprim value
seatuya_ffi_tuya_session_end(value v_dev, value v_in)
{
	CAMLparam2(v_dev, v_in);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_len = 0;
	unsigned char *c_in = bytes_dup(v_in, &c_len);
	int rv = tuya_session_end(c_dev, c_in, c_len);
	if (c_in)
		caml_stat_free(c_in);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Configuration files ---- */

/* read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
CAMLprim value
seatuya_ffi_tuya_conf_load(value v_path)
{
	CAMLparam1(v_path);
	CAMLlocal3(res, ov, sv);
	char *c_path = str_dup(v_path);
	tuya_conf_t *c_out = NULL;
	int rv = tuya_conf_load(c_path, &c_out);
	if (c_path)
		caml_stat_free(c_path);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_conf_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
CAMLprim value
seatuya_ffi_tuya_conf_load_tinytuya(value v_path)
{
	CAMLparam1(v_path);
	CAMLlocal3(res, ov, sv);
	char *c_path = str_dup(v_path);
	tuya_conf_t *c_out = NULL;
	int rv = tuya_conf_load_tinytuya(c_path, &c_out);
	if (c_path)
		caml_stat_free(c_path);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_conf_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* why the file was not read: the code, and the words into *out */
CAMLprim value
seatuya_ffi_tuya_conf_error(value v_conf)
{
	CAMLparam1(v_conf);
	CAMLlocal3(res, ov, sv);
	tuya_conf_t *c_conf = ptr_of(v_conf, "tuya_conf_t");
	const char *c_out = NULL;
	int rv = tuya_conf_error(c_conf, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the value of KEY in [TABLE], into *out */
CAMLprim value
seatuya_ffi_tuya_conf_get(value v_conf, value v_table, value v_key)
{
	CAMLparam3(v_conf, v_table, v_key);
	CAMLlocal3(res, ov, sv);
	tuya_conf_t *c_conf = ptr_of(v_conf, "tuya_conf_t");
	char *c_table = str_dup(v_table);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_conf_get(c_conf, c_table, c_key, &c_out);
	if (c_table)
		caml_stat_free(c_table);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
CAMLprim value
seatuya_ffi_tuya_conf_set(value v_path, value v_table, value v_key, value v_value)
{
	CAMLparam4(v_path, v_table, v_key, v_value);
	CAMLlocal3(res, ov, sv);
	char *c_path = str_dup(v_path);
	char *c_table = str_dup(v_table);
	char *c_key = str_dup(v_key);
	char *c_value = str_dup(v_value);
	int rv = tuya_conf_set(c_path, c_table, c_key, c_value);
	if (c_path)
		caml_stat_free(c_path);
	if (c_table)
		caml_stat_free(c_table);
	if (c_key)
		caml_stat_free(c_key);
	if (c_value)
		caml_stat_free(c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* free the handle */
CAMLprim value
seatuya_ffi_tuya_conf_free(value v_conf)
{
	CAMLparam1(v_conf);
	CAMLlocal3(res, ov, sv);
	struct box *b_conf = Data_custom_val(v_conf);
	if (!b_conf->p)
		CAMLreturn(Val_unit);
	tuya_conf_free(b_conf->p);
	b_conf->p = NULL;
	drop(b_conf);
	CAMLreturn(Val_unit);
}

/* ---- Models and entities ---- */

/* how many models there are */
CAMLprim value
seatuya_ffi_tuya_model_count(value v_unit)
{
	CAMLparam1(v_unit);
	CAMLlocal3(res, ov, sv);
	int rv = tuya_model_count();
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the stem of the Ith model (0 up, in the order of the stems), into *out */
CAMLprim value
seatuya_ffi_tuya_model_at(value v_i)
{
	CAMLparam1(v_i);
	CAMLlocal3(res, ov, sv);
	int c_i = (int)Long_val(v_i);
	const char *c_out = NULL;
	int rv = tuya_model_at(c_i, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the stem of the Ith model that lists the product id (run-time models first), into *out */
CAMLprim value
seatuya_ffi_tuya_model_for_product(value v_product_id, value v_i)
{
	CAMLparam2(v_product_id, v_i);
	CAMLlocal3(res, ov, sv);
	char *c_product_id = str_dup(v_product_id);
	int c_i = (int)Long_val(v_i);
	const char *c_out = NULL;
	int rv = tuya_model_for_product(c_product_id, c_i, &c_out);
	if (c_product_id)
		caml_stat_free(c_product_id);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a fact about the model of STEM, into *out */
CAMLprim value
seatuya_ffi_tuya_model_info(value v_stem, value v_key)
{
	CAMLparam2(v_stem, v_key);
	CAMLlocal3(res, ov, sv);
	char *c_stem = str_dup(v_stem);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_model_info(c_stem, c_key, &c_out);
	if (c_stem)
		caml_stat_free(c_stem);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* load the models of a .device file, or of every one in a directory, over those held: how many */
CAMLprim value
seatuya_ffi_tuya_model_load(value v_path)
{
	CAMLparam1(v_path);
	CAMLlocal3(res, ov, sv);
	char *c_path = str_dup(v_path);
	int rv = tuya_model_load(c_path);
	if (c_path)
		caml_stat_free(c_path);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
CAMLprim value
seatuya_ffi_tuya_model_error(value v_unit)
{
	CAMLparam1(v_unit);
	CAMLlocal3(res, ov, sv);
	const char *c_out = NULL;
	int rv = tuya_model_error(&c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* set a device's model, by stem or product id */
CAMLprim value
seatuya_ffi_tuya_set_model(value v_dev, value v_stem_or_product)
{
	CAMLparam2(v_dev, v_stem_or_product);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_stem_or_product = str_dup(v_stem_or_product);
	int rv = tuya_set_model(c_dev, c_stem_or_product);
	if (c_stem_or_product)
		caml_stat_free(c_stem_or_product);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the stem of the model a product id would get on this device, into *out */
CAMLprim value
seatuya_ffi_tuya_match_model(value v_dev, value v_product_id)
{
	CAMLparam2(v_dev, v_product_id);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_product_id = str_dup(v_product_id);
	const char *c_out = NULL;
	int rv = tuya_match_model(c_dev, c_product_id, &c_out);
	if (c_product_id)
		caml_stat_free(c_product_id);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the stem of a device's model, into *out */
CAMLprim value
seatuya_ffi_tuya_device_model(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_device_model(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* how many entities a device's model has */
CAMLprim value
seatuya_ffi_tuya_entity_count(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int rv = tuya_entity_count(c_dev);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the key of the Ith entity, into *out */
CAMLprim value
seatuya_ffi_tuya_entity_at(value v_dev, value v_i)
{
	CAMLparam2(v_dev, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	int c_i = (int)Long_val(v_i);
	const char *c_out = NULL;
	int rv = tuya_entity_at(c_dev, c_i, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a fact about an entity, into *out */
CAMLprim value
seatuya_ffi_tuya_entity_info(value v_dev, value v_ent, value v_key)
{
	CAMLparam3(v_dev, v_ent, v_key);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_entity_info(c_dev, c_ent, c_key, &c_out);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* how many properties an entity has */
CAMLprim value
seatuya_ffi_tuya_prop_count(value v_dev, value v_ent)
{
	CAMLparam2(v_dev, v_ent);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	int rv = tuya_prop_count(c_dev, c_ent);
	if (c_ent)
		caml_stat_free(c_ent);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the name of the Ith property of an entity, into *out */
CAMLprim value
seatuya_ffi_tuya_prop_at(value v_dev, value v_ent, value v_i)
{
	CAMLparam3(v_dev, v_ent, v_i);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	int c_i = (int)Long_val(v_i);
	const char *c_out = NULL;
	int rv = tuya_prop_at(c_dev, c_ent, c_i, &c_out);
	if (c_ent)
		caml_stat_free(c_ent);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a fact about a property, into *out */
CAMLprim value
seatuya_ffi_tuya_prop_info(value v_dev, value v_ent, value v_prop, value v_key)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_key);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_prop_info(c_dev, c_ent, c_prop, c_key, &c_out);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the value of a property, into *out */
CAMLprim value
seatuya_ffi_tuya_get(value v_dev, value v_ent, value v_prop)
{
	CAMLparam3(v_dev, v_ent, v_prop);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	const char *c_out = NULL;
	int rv = tuya_get(c_dev, c_ent, c_prop, &c_out);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* set a property to a value, by the rules of the model */
CAMLprim value
seatuya_ffi_tuya_set(value v_dev, value v_ent, value v_prop, value v_value)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	char *c_value = str_dup(v_value);
	int rv = tuya_set(c_dev, c_ent, c_prop, c_value);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	if (c_value)
		caml_stat_free(c_value);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the ID=JSON lines tuya_set would write, into *out; writes nothing */
CAMLprim value
seatuya_ffi_tuya_set_preview(value v_dev, value v_ent, value v_prop, value v_value)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	char *c_value = str_dup(v_value);
	const char *c_out = NULL;
	int rv = tuya_set_preview(c_dev, c_ent, c_prop, c_value, &c_out);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	if (c_value)
		caml_stat_free(c_value);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* why the last entity call failed, into *out */
CAMLprim value
seatuya_ffi_tuya_entity_error(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	const char *c_out = NULL;
	int rv = tuya_entity_error(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* TUYA_OK when a property has a value now */
CAMLprim value
seatuya_ffi_tuya_prop_has_value(value v_dev, value v_ent, value v_prop)
{
	CAMLparam3(v_dev, v_ent, v_prop);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	int rv = tuya_prop_has_value(c_dev, c_ent, c_prop);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a property's value as an int (0 when it has none) */
CAMLprim value
seatuya_ffi_tuya_prop_int(value v_dev, value v_ent, value v_prop)
{
	CAMLparam3(v_dev, v_ent, v_prop);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	int32_t rv = tuya_prop_int(c_dev, c_ent, c_prop);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a property's value as a double (0 when it has none) */
CAMLprim value
seatuya_ffi_tuya_prop_float(value v_dev, value v_ent, value v_prop)
{
	CAMLparam3(v_dev, v_ent, v_prop);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	double rv = tuya_prop_float(c_dev, c_ent, c_prop);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* a property's value as 0 or 1 (0 when it has none) */
CAMLprim value
seatuya_ffi_tuya_prop_bool(value v_dev, value v_ent, value v_prop)
{
	CAMLparam3(v_dev, v_ent, v_prop);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	int rv = tuya_prop_bool(c_dev, c_ent, c_prop);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* set a property to an int, by the rules of the model */
CAMLprim value
seatuya_ffi_tuya_prop_set_int(value v_dev, value v_ent, value v_prop, value v_value)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	int32_t c_value = (int32_t)Long_val(v_value);
	int rv = tuya_prop_set_int(c_dev, c_ent, c_prop, c_value);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* set a property to a double, by the rules of the model */
CAMLprim value
seatuya_ffi_tuya_prop_set_float(value v_dev, value v_ent, value v_prop, value v_value)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	double c_value = Double_val(v_value);
	int rv = tuya_prop_set_float(c_dev, c_ent, c_prop, c_value);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* set a property to 0 or 1, by the rules of the model */
CAMLprim value
seatuya_ffi_tuya_prop_set_bool(value v_dev, value v_ent, value v_prop, value v_value)
{
	CAMLparam4(v_dev, v_ent, v_prop, v_value);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	char *c_ent = str_dup(v_ent);
	char *c_prop = str_dup(v_prop);
	int c_value = (int)Long_val(v_value);
	int rv = tuya_prop_set_bool(c_dev, c_ent, c_prop, c_value);
	if (c_ent)
		caml_stat_free(c_ent);
	if (c_prop)
		caml_stat_free(c_prop);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- Device classes ---- */

/* an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
CAMLprim value
seatuya_ffi_tuya_obj_open(value v_dev)
{
	CAMLparam1(v_dev);
	CAMLlocal3(res, ov, sv);
	tuya_device_t *c_dev = ptr_of(v_dev, "tuya_device_t");
	tuya_obj_t *c_out = NULL;
	int rv = tuya_obj_open(c_dev, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_obj_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* free the handle */
CAMLprim value
seatuya_ffi_tuya_obj_free(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	struct box *b_o = Data_custom_val(v_o);
	if (!b_o->p)
		CAMLreturn(Val_unit);
	tuya_obj_free(b_o->p);
	b_o->p = NULL;
	drop(b_o);
	CAMLreturn(Val_unit);
}

/* obj role dp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_obj_role_dp(value v_o, value v_role)
{
	CAMLparam2(v_o, v_role);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_role = str_dup(v_role);
	int rv = tuya_obj_role_dp(c_o, c_role);
	if (c_role)
		caml_stat_free(c_role);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* obj has role (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_obj_has_role(value v_o, value v_role)
{
	CAMLparam2(v_o, v_role);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_role = str_dup(v_role);
	int rv = tuya_obj_has_role(c_o, c_role);
	if (c_role)
		caml_stat_free(c_role);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* is (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_is(value v_o, value v_stem)
{
	CAMLparam2(v_o, v_stem);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_stem = str_dup(v_stem);
	int rv = tuya_is(c_o, c_stem);
	if (c_stem)
		caml_stat_free(c_stem);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* obj get num (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_obj_get_num(value v_o, value v_role)
{
	CAMLparam2(v_o, v_role);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_role = str_dup(v_role);
	double rv = tuya_obj_get_num(c_o, c_role);
	if (c_role)
		caml_stat_free(c_role);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* obj get bool (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_obj_get_bool(value v_o, value v_role)
{
	CAMLparam2(v_o, v_role);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_role = str_dup(v_role);
	int rv = tuya_obj_get_bool(c_o, c_role);
	if (c_role)
		caml_stat_free(c_role);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* switchable on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_switchable_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_switchable_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* switchable off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_switchable_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_switchable_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* switchable toggle (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_switchable_toggle(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_switchable_toggle(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* switchable is on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_switchable_is_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_switchable_is_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* dimmable set percent (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_dimmable_set_percent(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_dimmable_set_percent(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* dimmable get percent (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_dimmable_get_percent(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_dimmable_get_percent(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* mode set (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_mode_set(value v_o, value v_role, value v_mode)
{
	CAMLparam3(v_o, v_role, v_mode);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_role = str_dup(v_role);
	char *c_mode = str_dup(v_mode);
	int rv = tuya_mode_set(c_o, c_role, c_mode);
	if (c_role)
		caml_stat_free(c_role);
	if (c_mode)
		caml_stat_free(c_mode);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* climate set temp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_climate_set_temp(value v_o, value v_celsius)
{
	CAMLparam2(v_o, v_celsius);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double c_celsius = Double_val(v_celsius);
	int rv = tuya_climate_set_temp(c_o, c_celsius);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* climate get temp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_climate_get_temp(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double rv = tuya_climate_get_temp(c_o);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* climate set mode (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_climate_set_mode(value v_o, value v_mode)
{
	CAMLparam2(v_o, v_mode);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_mode = str_dup(v_mode);
	int rv = tuya_climate_set_mode(c_o, c_mode);
	if (c_mode)
		caml_stat_free(c_mode);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* climate set preset (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_climate_set_preset(value v_o, value v_preset)
{
	CAMLparam2(v_o, v_preset);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_preset = str_dup(v_preset);
	int rv = tuya_climate_set_preset(c_o, c_preset);
	if (c_preset)
		caml_stat_free(c_preset);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* bulb on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_bulb_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_bulb_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* bulb off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_bulb_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_bulb_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* bulb set brightness (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_bulb_set_brightness(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_bulb_set_brightness(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* bulb set color temp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_bulb_set_color_temp(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_bulb_set_color_temp(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* outlet on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_outlet_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_outlet_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* outlet off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_outlet_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_outlet_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* outlet power w (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_outlet_power_w(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double rv = tuya_outlet_power_w(c_o);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* outlet energy kwh (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_outlet_energy_kwh(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double rv = tuya_outlet_energy_kwh(c_o);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* cover open (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_cover_open(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_cover_open(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* cover close (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_cover_close(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_cover_close(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* cover stop (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_cover_stop(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_cover_stop(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* cover set position (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_cover_set_position(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_cover_set_position(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* cover get position (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_cover_get_position(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_cover_get_position(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* fan on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_fan_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_fan_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* fan off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_fan_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_fan_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* fan set speed (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_fan_set_speed(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_fan_set_speed(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* fan set preset (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_fan_set_preset(value v_o, value v_preset)
{
	CAMLparam2(v_o, v_preset);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_preset = str_dup(v_preset);
	int rv = tuya_fan_set_preset(c_o, c_preset);
	if (c_preset)
		caml_stat_free(c_preset);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* humidifier on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_humidifier_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_humidifier_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* humidifier off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_humidifier_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_humidifier_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* humidifier set target (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_humidifier_set_target(value v_o, value v_rh)
{
	CAMLparam2(v_o, v_rh);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_rh = (int)Long_val(v_rh);
	int rv = tuya_humidifier_set_target(c_o, c_rh);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* humidifier set mode (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_humidifier_set_mode(value v_o, value v_mode)
{
	CAMLparam2(v_o, v_mode);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_mode = str_dup(v_mode);
	int rv = tuya_humidifier_set_mode(c_o, c_mode);
	if (c_mode)
		caml_stat_free(c_mode);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* vacuum start (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_vacuum_start(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_vacuum_start(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* vacuum stop (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_vacuum_stop(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_vacuum_stop(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* vacuum return to base (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_vacuum_return_to_base(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_vacuum_return_to_base(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* lock unlock (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_lock_unlock(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_lock_unlock(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* lock is locked (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_lock_is_locked(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_lock_is_locked(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* water heater on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_water_heater_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_water_heater_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* water heater off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_water_heater_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_water_heater_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* water heater set temp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_water_heater_set_temp(value v_o, value v_celsius)
{
	CAMLparam2(v_o, v_celsius);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double c_celsius = Double_val(v_celsius);
	int rv = tuya_water_heater_set_temp(c_o, c_celsius);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* water heater get temp (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_water_heater_get_temp(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	double rv = tuya_water_heater_get_temp(c_o);
	res = caml_copy_double(rv);
	CAMLreturn(res);
}

/* valve open (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_valve_open(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_valve_open(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* valve close (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_valve_close(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_valve_close(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* siren on (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_siren_on(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_siren_on(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* siren off (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_siren_off(value v_o)
{
	CAMLparam1(v_o);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int rv = tuya_siren_off(c_o);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* siren set volume (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_siren_set_volume(value v_o, value v_pct)
{
	CAMLparam2(v_o, v_pct);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	int c_pct = (int)Long_val(v_pct);
	int rv = tuya_siren_set_volume(c_o, c_pct);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* siren set tone (seatuya_class(3)) */
CAMLprim value
seatuya_ffi_tuya_siren_set_tone(value v_o, value v_tone)
{
	CAMLparam2(v_o, v_tone);
	CAMLlocal3(res, ov, sv);
	tuya_obj_t *c_o = ptr_of(v_o, "tuya_obj_t");
	char *c_tone = str_dup(v_tone);
	int rv = tuya_siren_set_tone(c_o, c_tone);
	if (c_tone)
		caml_stat_free(c_tone);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* ---- The Tuya cloud ---- */

/* a client of the Tuya cloud's OpenAPI, a handle into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_new(value v_region, value v_key, value v_secret)
{
	CAMLparam3(v_region, v_key, v_secret);
	CAMLlocal3(res, ov, sv);
	char *c_region = str_dup(v_region);
	char *c_key = str_dup(v_key);
	char *c_secret = str_dup(v_secret);
	tuya_cloud_t *c_out = NULL;
	int rv = tuya_cloud_new(c_region, c_key, c_secret, &c_out);
	if (c_region)
		caml_stat_free(c_region);
	if (c_key)
		caml_stat_free(c_key);
	if (c_secret)
		caml_stat_free(c_secret);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = wrap_tuya_cloud_t(c_out);
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* free the handle */
CAMLprim value
seatuya_ffi_tuya_cloud_free(value v_c)
{
	CAMLparam1(v_c);
	CAMLlocal3(res, ov, sv);
	struct box *b_c = Data_custom_val(v_c);
	if (!b_c->p)
		CAMLreturn(Val_unit);
	tuya_cloud_free(b_c->p);
	b_c->p = NULL;
	drop(b_c);
	CAMLreturn(Val_unit);
}

/* use the HTTPS transport of libseatuya_cloud */
CAMLprim value
seatuya_ffi_tuya_cloud_use_https(value v_c)
{
	CAMLparam1(v_c);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	int rv = tuya_cloud_use_https(c_c);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a signed call of the OpenAPI, the result as JSON into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_call(value v_c, value v_method, value v_path, value v_body)
{
	CAMLparam4(v_c, v_method, v_path, v_body);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_method = str_dup(v_method);
	char *c_path = str_dup(v_path);
	char *c_body = str_dup(v_body);
	const char *c_out = NULL;
	int rv = tuya_cloud_call(c_c, c_method, c_path, c_body, &c_out);
	if (c_method)
		caml_stat_free(c_method);
	if (c_path)
		caml_stat_free(c_path);
	if (c_body)
		caml_stat_free(c_body);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a fact of a device (local_key, name, ...) into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_device_info(value v_c, value v_device_id, value v_key)
{
	CAMLparam3(v_c, v_device_id, v_key);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_device_id = str_dup(v_device_id);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_cloud_device_info(c_c, c_device_id, c_key, &c_out);
	if (c_device_id)
		caml_stat_free(c_device_id);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the devices of the account of a device: how many, or a negative code */
CAMLprim value
seatuya_ffi_tuya_cloud_devices(value v_c, value v_device_id)
{
	CAMLparam2(v_c, v_device_id);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_device_id = str_dup(v_device_id);
	int rv = tuya_cloud_devices(c_c, c_device_id);
	if (c_device_id)
		caml_stat_free(c_device_id);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* a fact of the I-th device listed by tuya_cloud_devices into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_device_at(value v_c, value v_i, value v_key)
{
	CAMLparam3(v_c, v_i, v_key);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	int c_i = (int)Long_val(v_i);
	char *c_key = str_dup(v_key);
	const char *c_out = NULL;
	int rv = tuya_cloud_device_at(c_c, c_i, c_key, &c_out);
	if (c_key)
		caml_stat_free(c_key);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a device's thing model, as JSON text into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_thing_model(value v_c, value v_device_id)
{
	CAMLparam2(v_c, v_device_id);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_device_id = str_dup(v_device_id);
	const char *c_out = NULL;
	int rv = tuya_cloud_thing_model(c_c, c_device_id, &c_out);
	if (c_device_id)
		caml_stat_free(c_device_id);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* a thing model to the text of a .device file into *out */
CAMLprim value
seatuya_ffi_tuya_thing2dev(value v_c, value v_model_json, value v_product_id, value v_product_name)
{
	CAMLparam4(v_c, v_model_json, v_product_id, v_product_name);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_model_json = str_dup(v_model_json);
	char *c_product_id = str_dup(v_product_id);
	char *c_product_name = str_dup(v_product_name);
	const char *c_out = NULL;
	int rv = tuya_thing2dev(c_c, c_model_json, c_product_id, c_product_name, &c_out);
	if (c_model_json)
		caml_stat_free(c_model_json);
	if (c_product_id)
		caml_stat_free(c_product_id);
	if (c_product_name)
		caml_stat_free(c_product_name);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* why the last call failed: the code, and the words into *out */
CAMLprim value
seatuya_ffi_tuya_cloud_error(value v_c)
{
	CAMLparam1(v_c);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	const char *c_out = NULL;
	int rv = tuya_cloud_error(c_c, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* make the report of a device product, the text of its .device into *out */
CAMLprim value
seatuya_ffi_tuya_report_make(value v_c, value v_device_id)
{
	CAMLparam2(v_c, v_device_id);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_device_id = str_dup(v_device_id);
	const char *c_out = NULL;
	int rv = tuya_report_make(c_c, c_device_id, &c_out);
	if (c_device_id)
		caml_stat_free(c_device_id);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* write the report made where tuya_model_load finds it, the path into *out */
CAMLprim value
seatuya_ffi_tuya_report_install(value v_c)
{
	CAMLparam1(v_c);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	const char *c_out = NULL;
	int rv = tuya_report_install(c_c, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}

/* the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
CAMLprim value
seatuya_ffi_tuya_report_state(value v_c, value v_product_id)
{
	CAMLparam2(v_c, v_product_id);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_product_id = str_dup(v_product_id);
	int rv = tuya_report_state(c_c, c_product_id);
	if (c_product_id)
		caml_stat_free(c_product_id);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* record the user's answer (1 yes, 0 no) for the report last made */
CAMLprim value
seatuya_ffi_tuya_report_answer(value v_c, value v_yes)
{
	CAMLparam2(v_c, v_yes);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	int c_yes = (int)Long_val(v_yes);
	int rv = tuya_report_answer(c_c, c_yes);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* send the kept report of a product after a yes */
CAMLprim value
seatuya_ffi_tuya_report_send(value v_c, value v_product_id)
{
	CAMLparam2(v_c, v_product_id);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_product_id = str_dup(v_product_id);
	int rv = tuya_report_send(c_c, c_product_id);
	if (c_product_id)
		caml_stat_free(c_product_id);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
CAMLprim value
seatuya_ffi_tuya_report_set_url(value v_c, value v_url)
{
	CAMLparam2(v_c, v_url);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	char *c_url = str_dup(v_url);
	int rv = tuya_report_set_url(c_c, c_url);
	if (c_url)
		caml_stat_free(c_url);
	res = Val_long((long)rv);
	CAMLreturn(res);
}

/* the address reports go to, into *out (empty when there is none) */
CAMLprim value
seatuya_ffi_tuya_report_url(value v_c)
{
	CAMLparam1(v_c);
	CAMLlocal3(res, ov, sv);
	tuya_cloud_t *c_c = ptr_of(v_c, "tuya_cloud_t");
	const char *c_out = NULL;
	int rv = tuya_report_url(c_c, &c_out);
	res = caml_alloc_tuple(2);
	sv = Val_long((long)rv);
	Store_field(res, 0, sv);
	ov = caml_copy_string(c_out ? c_out : "");
	Store_field(res, 1, ov);
	CAMLreturn(res);
}
