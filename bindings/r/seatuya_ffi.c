/*
 * seatuya_ffi.c -- the raw layer of seatuya's R binding: the .Call glue.
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * seatuya_ffi_NAME calls NAME of libseatuya (seatuya(3)); seatuya_ffi.R
 * holds the R functions that call these.  A handle is an external
 * pointer tagged with its type, freed by its finalizer unless its free
 * call has cleared it; a string the caller must free is copied and
 * freed here; bytes and buffers are raw vectors.  R CMD SHLIB, with
 * -lseatuya, builds it.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <R.h>
#include <Rinternals.h>

#include <seatuya/seatuya.h>

static int
int_of(SEXP s, const char *what)
{
	int v = Rf_asInteger(s);
	if (v == NA_INTEGER)
		Rf_error("seatuya: %s must be a whole number", what);
	return v;
}

static double
real_of(SEXP s, const char *what)
{
	double v = Rf_asReal(s);
	if (ISNA(v))
		Rf_error("seatuya: %s must be a number", what);
	return v;
}

/* a string, or NULL for NULL or NA */
static const char *
str_of(SEXP s, const char *what)
{
	if (Rf_isNull(s))
		return NULL;
	if (!Rf_isString(s) || LENGTH(s) != 1)
		Rf_error("seatuya: %s must be one string", what);
	if (STRING_ELT(s, 0) == NA_STRING)
		return NULL;
	return Rf_translateCharUTF8(STRING_ELT(s, 0));
}

/* a raw vector (or one string) as bytes, copied; NULL is none */
static unsigned char *
bytes_of(SEXP s, int *len, const char *what)
{
	unsigned char *p;
	const char *t;

	*len = 0;
	if (Rf_isNull(s))
		return NULL;
	if (TYPEOF(s) == RAWSXP) {
		*len = LENGTH(s);
		p = (unsigned char *)R_alloc((size_t)*len + 1, 1);
		memcpy(p, RAW(s), (size_t)*len);
		return p;
	}
	if ((t = str_of(s, what)) == NULL)
		return NULL;
	*len = (int)strlen(t);
	p = (unsigned char *)R_alloc((size_t)*len + 1, 1);
	memcpy(p, t, (size_t)*len);
	return p;
}

/* an integer vector as uint16_t values */
static uint16_t *
array_of(SEXP s, int *count, const char *what)
{
	uint16_t *p;
	int i;

	*count = 0;
	if (Rf_isNull(s))
		return NULL;
	s = PROTECT(Rf_coerceVector(s, INTSXP));
	*count = LENGTH(s);
	p = (uint16_t *)R_alloc((size_t)(*count > 0 ? *count : 1), sizeof *p);
	for (i = 0; i < *count; i++) {
		if (INTEGER(s)[i] == NA_INTEGER || INTEGER(s)[i] < 0 || INTEGER(s)[i] > 65535) {
			UNPROTECT(1);
			Rf_error("seatuya: %s must hold numbers from 0 to 65535", what);
		}
		p[i] = (uint16_t)INTEGER(s)[i];
	}
	UNPROTECT(1);
	return p;
}

/* the first N bytes of P as a raw vector (none when N < 1) */
static SEXP
raw_of(const unsigned char *p, int n)
{
	SEXP r = Rf_allocVector(RAWSXP, n > 0 ? n : 0);
	if (n > 0)
		memcpy(RAW(r), p, (size_t)n);
	return r;
}

/* the handle in S, of the type TYPE; NULL only when MAY_BE_FREED */
static void *
handle_of(SEXP s, const char *type, int may_be_freed)
{
	void *p;
	SEXP tag;

	if (TYPEOF(s) != EXTPTRSXP)
		Rf_error("seatuya: a %s handle was expected", type);
	tag = R_ExternalPtrTag(s);
	if (tag != R_NilValue && (TYPEOF(tag) != SYMSXP || strcmp(CHAR(PRINTNAME(tag)), type) != 0))
		Rf_error("seatuya: a %s handle was expected", type);
	p = R_ExternalPtrAddr(s);
	if (!p && !may_be_freed)
		Rf_error("seatuya: the %s handle is freed", type);
	return p;
}

/* P as an external pointer tagged TYPE, freed by FIN; NULL is NULL */
static SEXP
wrap(void *p, const char *type, R_CFinalizer_t fin)
{
	SEXP r;
	if (!p)
		return R_NilValue;
	r = PROTECT(R_MakeExternalPtr(p, Rf_install(type), R_NilValue));
	R_RegisterCFinalizerEx(r, fin, TRUE);
	UNPROTECT(1);
	return r;
}

static void
fin_tuya_free(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_free(p);
}

static void
fin_tuya_conf_free(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_conf_free(p);
}

static void
fin_tuya_obj_free(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_obj_free(p);
}

static void
fin_tuya_cloud_free(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_cloud_free(p);
}

/* told of each frame sent or received: calls the R function;
   an error in it is reported and goes no further */
static void
trampoline_tuya_trace_fn(void *ctx, int tx, const unsigned char *buf, int len)
{
	SEXP call = PROTECT(Rf_allocList(3));
	SEXP p = call;
	int bad = 0;

	SET_TYPEOF(call, LANGSXP);
	SETCAR(p, (SEXP)ctx);
	p = CDR(p);
	SETCAR(p, Rf_ScalarInteger((int)tx));
	p = CDR(p);
	SETCAR(p, raw_of(buf, len));
	R_tryEval(call, R_GlobalEnv, &bad);
	UNPROTECT(1);
}

/* ---- Version ---- */

/* the library's version, "0.2.0" */
SEXP seatuya_ffi_tuya_version(void)
{
	const char *r = tuya_version();
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the ABI generation, raised only when a symbol changes meaning or goes */
SEXP seatuya_ffi_tuya_abi_version(void)
{
	int r = tuya_abi_version();
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Status codes ---- */

/* the words for a status code */
SEXP seatuya_ffi_tuya_errstr(SEXP s_err)
{
	int c_err = (int)int_of(s_err, "err");
	const char *r = tuya_errstr(c_err);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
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
SEXP seatuya_ffi_tuya_protocol_parse(SEXP s_s)
{
	const char *c_s = str_of(s_s, "s");
	enum tuya_protocol c_out = 0;
	int r = tuya_protocol_parse(c_s, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, Rf_ScalarInteger((int)c_out));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the name of a protocol version, "3.3", into *out */
SEXP seatuya_ffi_tuya_protocol_name(SEXP s_p)
{
	enum tuya_protocol c_p = (enum tuya_protocol)int_of(s_p, "p");
	const char *c_out = NULL;
	int r = tuya_protocol_name(c_p, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* ---- Handles ---- */

/* a new handle, not connected, into *out */
SEXP seatuya_ffi_tuya_new(SEXP s_version)
{
	tuya_device_t *c_out = NULL;
	const char *c_version = str_of(s_version, "version");
	int r = tuya_new(&c_out, c_version);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_device_t", fin_tuya_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a new handle into *out, its credentials set, connected and negotiated */
SEXP seatuya_ffi_tuya_open(SEXP s_device_id, SEXP s_host, SEXP s_local_key, SEXP s_version)
{
	tuya_device_t *c_out = NULL;
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_host = str_of(s_host, "host");
	const char *c_local_key = str_of(s_local_key, "local_key");
	const char *c_version = str_of(s_version, "version");
	int r = tuya_open(&c_out, c_device_id, c_host, c_local_key, c_version);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_device_t", fin_tuya_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* disconnect and free a handle */
SEXP seatuya_ffi_tuya_free(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 1);
	if (!c_dev)
		return R_NilValue;
	tuya_free(c_dev);
	R_ClearExternalPtr(s_dev);
	R_SetExternalPtrProtected(s_dev, R_NilValue);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* change the protocol of a handle that is not connected */
SEXP seatuya_ffi_tuya_set_protocol(SEXP s_dev, SEXP s_version)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_version = str_of(s_version, "version");
	int r = tuya_set_protocol(c_dev, c_version);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* set a handle's protocol and device22 from what is known of the product */
SEXP seatuya_ffi_tuya_overlay_apply(SEXP s_dev, SEXP s_product_id, SEXP s_config_stem)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_product_id = str_of(s_product_id, "product_id");
	const char *c_config_stem = str_of(s_config_stem, "config_stem");
	int r = tuya_overlay_apply(c_dev, c_product_id, c_config_stem);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* set the device id and local key */
SEXP seatuya_ffi_tuya_set_credentials(SEXP s_dev, SEXP s_device_id, SEXP s_local_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_local_key = str_of(s_local_key, "local_key");
	int r = tuya_set_credentials(c_dev, c_device_id, c_local_key);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the device id, into *out */
SEXP seatuya_ffi_tuya_device_id(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_device_id(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the local key, into *out */
SEXP seatuya_ffi_tuya_local_key(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_local_key(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the host it connects to, into *out */
SEXP seatuya_ffi_tuya_host(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_host(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the protocol version */
SEXP seatuya_ffi_tuya_protocol(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_protocol r = tuya_protocol(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the state of the session */
SEXP seatuya_ffi_tuya_session(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_session_state r = tuya_session(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the state of the socket */
SEXP seatuya_ffi_tuya_socket(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_socket_state r = tuya_socket(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the status code of the handle's last failing call, TUYA_OK when it succeeded */
SEXP seatuya_ffi_tuya_errno(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_errno(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Connection ---- */

/* connect to a host and port and negotiate the session */
SEXP seatuya_ffi_tuya_connect(SEXP s_dev, SEXP s_host, SEXP s_port)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_host = str_of(s_host, "host");
	int c_port = (int)int_of(s_port, "port");
	int r = tuya_connect(c_dev, c_host, c_port);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* carry on a non-blocking connect */
SEXP seatuya_ffi_tuya_connect_resume(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_connect_resume(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* close the connection */
SEXP seatuya_ffi_tuya_disconnect(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	tuya_disconnect(c_dev);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* reconnect to the same host, with a status code */
SEXP seatuya_ffi_tuya_reconnect(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_reconnect(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the socket, for an event loop; -1 when not connected */
SEXP seatuya_ffi_tuya_fd(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	intptr_t r = tuya_fd(c_dev);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* ---- Timing and retry ---- */

/* the deadline of a round trip, in milliseconds */
SEXP seatuya_ffi_tuya_set_timeout(SEXP s_dev, SEXP s_ms)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_ms = (int)int_of(s_ms, "ms");
	int r = tuya_set_timeout(c_dev, c_ms);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* how often, and how far apart, a failed exchange is retried */
SEXP seatuya_ffi_tuya_set_retry(SEXP s_dev, SEXP s_limit, SEXP s_delay_ms)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_limit = (int)int_of(s_limit, "limit");
	int c_delay_ms = (int)int_of(s_delay_ms, "delay_ms");
	int r = tuya_set_retry(c_dev, c_limit, c_delay_ms);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the deadline of a round trip, in milliseconds */
SEXP seatuya_ffi_tuya_timeout(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_timeout(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* how often a failed exchange is retried */
SEXP seatuya_ffi_tuya_retry_limit(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_retry_limit(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the milliseconds between retries */
SEXP seatuya_ffi_tuya_retry_delay(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_retry_delay(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* non-blocking mode on (1) or off (0) */
SEXP seatuya_ffi_tuya_set_nonblocking(SEXP s_dev, SEXP s_enable)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_enable = (int)int_of(s_enable, "enable");
	int r = tuya_set_nonblocking(c_dev, c_enable);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- device22 ---- */

/* the data points a device22 status query asks for */
SEXP seatuya_ffi_tuya_set_poll_dps(SEXP s_dev, SEXP s_dps)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_n = 0;
	uint16_t *c_dps = array_of(s_dps, &c_n, "dps");
	int r = tuya_set_poll_dps(c_dev, c_dps, c_n);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* poll the data points named (device22 mode), or stop with NULL */
SEXP seatuya_ffi_tuya_set_device22(SEXP s_dev, SEXP s_null_dps_json)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_null_dps_json = str_of(s_null_dps_json, "null_dps_json");
	tuya_set_device22(c_dev, c_null_dps_json);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* whether device22 mode is on */
SEXP seatuya_ffi_tuya_is_device22(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_is_device22(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* ---- Data points ---- */

/* ask the device for its data points and keep them on the handle */
SEXP seatuya_ffi_tuya_refresh(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_refresh(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a heartbeat: whether the device answers */
SEXP seatuya_ffi_tuya_ping(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_ping(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* how many data points the handle holds */
SEXP seatuya_ffi_tuya_dp_count(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_dp_count(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the position of data point dp, or -1 */
SEXP seatuya_ffi_tuya_dp_index(SEXP s_dev, SEXP s_dp)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	int r = tuya_dp_index(c_dev, c_dp);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the id of the data point at position i */
SEXP seatuya_ffi_tuya_dp_id_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	uint16_t r = tuya_dp_id_at(c_dev, c_i);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the kind of the value at position i, enum tuya_value_type */
SEXP seatuya_ffi_tuya_dp_type_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	int r = tuya_dp_type_at(c_dev, c_i);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the value at position i, a bool or int */
SEXP seatuya_ffi_tuya_dp_int_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	int32_t r = tuya_dp_int_at(c_dev, c_i);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the value at position i as text, into *out */
SEXP seatuya_ffi_tuya_dp_str_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	const char *c_out = NULL;
	int r = tuya_dp_str_at(c_dev, c_i, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the data points as the device sent them, JSON, into *out */
SEXP seatuya_ffi_tuya_status_json(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_status_json(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* ---- Writing data points ---- */

/* open a batch of writes */
SEXP seatuya_ffi_tuya_write_begin(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_write_begin(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* add a bool (0 or 1) to the batch */
SEXP seatuya_ffi_tuya_write_bool(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	int c_value = (int)int_of(s_value, "value");
	int r = tuya_write_bool(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* add an integer to the batch */
SEXP seatuya_ffi_tuya_write_int(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	int32_t c_value = (int32_t)int_of(s_value, "value");
	int r = tuya_write_int(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* add a string to the batch */
SEXP seatuya_ffi_tuya_write_str(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	const char *c_value = str_of(s_value, "value");
	int r = tuya_write_str(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* add a number, given as text, to the batch */
SEXP seatuya_ffi_tuya_write_number(SEXP s_dev, SEXP s_dp, SEXP s_text)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	const char *c_text = str_of(s_text, "text");
	int r = tuya_write_number(c_dev, c_dp, c_text);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* send the batch in one frame and keep the answer */
SEXP seatuya_ffi_tuya_write_commit(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_write_commit(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* drop the batch */
SEXP seatuya_ffi_tuya_write_abort(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	tuya_write_abort(c_dev);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* write one bool (0 or 1) */
SEXP seatuya_ffi_tuya_set_bool(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	int c_value = (int)int_of(s_value, "value");
	int r = tuya_set_bool(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* write one integer */
SEXP seatuya_ffi_tuya_set_int(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	int32_t c_value = (int32_t)int_of(s_value, "value");
	int r = tuya_set_int(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* write one string */
SEXP seatuya_ffi_tuya_set_str(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	const char *c_value = str_of(s_value, "value");
	int r = tuya_set_str(c_dev, c_dp, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* write one number, given as text */
SEXP seatuya_ffi_tuya_set_number(SEXP s_dev, SEXP s_dp, SEXP s_text)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	const char *c_text = str_of(s_text, "text");
	int r = tuya_set_number(c_dev, c_dp, c_text);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Raw frames ---- */

/* an encrypted frame for a command, into the caller's buffer */
SEXP seatuya_ffi_tuya_frame_build(SEXP s_dev, SEXP s_cmd, SEXP s_payload, SEXP s_cap)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_command c_cmd = (enum tuya_command)int_of(s_cmd, "cmd");
	const char *c_payload = str_of(s_payload, "payload");
	int c_cap = int_of(s_cap, "cap");
	unsigned char *c_out = (unsigned char *)R_alloc((size_t)(c_cap > 1 ? c_cap : 1), 1);
	int r = tuya_frame_build(c_dev, c_cmd, c_payload, c_out, c_cap);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, raw_of(c_out, r));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* decrypt a received frame and keep its data points */
SEXP seatuya_ffi_tuya_frame_decode(SEXP s_dev, SEXP s_in)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_len = 0;
	unsigned char *c_in = bytes_of(s_in, &c_len, "in");
	int r = tuya_frame_decode(c_dev, c_in, c_len);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* send bytes as they are */
SEXP seatuya_ffi_tuya_send(SEXP s_dev, SEXP s_buf)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_len = 0;
	unsigned char *c_buf = bytes_of(s_buf, &c_len, "buf");
	int r = tuya_send(c_dev, c_buf, c_len);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* receive what bytes there are */
SEXP seatuya_ffi_tuya_recv(SEXP s_dev, SEXP s_cap)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_cap = int_of(s_cap, "cap");
	unsigned char *c_buf = (unsigned char *)R_alloc((size_t)(c_cap > 1 ? c_cap : 1), 1);
	int r = tuya_recv(c_dev, c_buf, c_cap);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, raw_of(c_buf, r));
	SET_STRING_ELT(nm, 1, Rf_mkChar("buf"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* receive one whole frame */
SEXP seatuya_ffi_tuya_recv_frame(SEXP s_dev, SEXP s_cap, SEXP s_minsize)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_cap = int_of(s_cap, "cap");
	unsigned char *c_buf = (unsigned char *)R_alloc((size_t)(c_cap > 1 ? c_cap : 1), 1);
	int c_minsize = (int)int_of(s_minsize, "minsize");
	int r = tuya_recv_frame(c_dev, c_buf, c_cap, c_minsize);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, raw_of(c_buf, r));
	SET_STRING_ELT(nm, 1, Rf_mkChar("buf"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* 1 when a receive would not wait */
SEXP seatuya_ffi_tuya_readable(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_readable(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* 1 when a send would not wait */
SEXP seatuya_ffi_tuya_writable(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_writable(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a function told of every frame, for debugging */
SEXP seatuya_ffi_tuya_set_trace(SEXP s_dev, SEXP s_cb)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	tuya_trace_fn c_cb = Rf_isNull(s_cb) ? NULL : trampoline_tuya_trace_fn;
	tuya_set_trace(c_dev, c_cb, Rf_isNull(s_cb) ? NULL : (void *)s_cb);
	/* the function is kept while it is set */
	R_SetExternalPtrProtected(s_dev, s_cb);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* ---- The handshake, step by step ---- */

/* connect to a host and port without the handshake */
SEXP seatuya_ffi_tuya_connect_tcp(SEXP s_dev, SEXP s_host, SEXP s_port)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_host = str_of(s_host, "host");
	int c_port = (int)int_of(s_port, "port");
	int r = tuya_connect_tcp(c_dev, c_host, c_port);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* send the handshake's opening frame */
SEXP seatuya_ffi_tuya_session_begin(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_session_begin(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* check the device's answer and send the closing frame */
SEXP seatuya_ffi_tuya_session_end(SEXP s_dev, SEXP s_in)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_len = 0;
	unsigned char *c_in = bytes_of(s_in, &c_len, "in");
	int r = tuya_session_end(c_dev, c_in, c_len);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Configuration files ---- */

/* read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
SEXP seatuya_ffi_tuya_conf_load(SEXP s_path)
{
	const char *c_path = str_of(s_path, "path");
	tuya_conf_t *c_out = NULL;
	int r = tuya_conf_load(c_path, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_conf_t", fin_tuya_conf_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
SEXP seatuya_ffi_tuya_conf_load_tinytuya(SEXP s_path)
{
	const char *c_path = str_of(s_path, "path");
	tuya_conf_t *c_out = NULL;
	int r = tuya_conf_load_tinytuya(c_path, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_conf_t", fin_tuya_conf_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* why the file was not read: the code, and the words into *out */
SEXP seatuya_ffi_tuya_conf_error(SEXP s_conf)
{
	tuya_conf_t *c_conf = handle_of(s_conf, "tuya_conf_t", 0);
	const char *c_out = NULL;
	int r = tuya_conf_error(c_conf, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the value of KEY in [TABLE], into *out */
SEXP seatuya_ffi_tuya_conf_get(SEXP s_conf, SEXP s_table, SEXP s_key)
{
	tuya_conf_t *c_conf = handle_of(s_conf, "tuya_conf_t", 0);
	const char *c_table = str_of(s_table, "table");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_conf_get(c_conf, c_table, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
SEXP seatuya_ffi_tuya_conf_set(SEXP s_path, SEXP s_table, SEXP s_key, SEXP s_value)
{
	const char *c_path = str_of(s_path, "path");
	const char *c_table = str_of(s_table, "table");
	const char *c_key = str_of(s_key, "key");
	const char *c_value = str_of(s_value, "value");
	int r = tuya_conf_set(c_path, c_table, c_key, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* free the handle */
SEXP seatuya_ffi_tuya_conf_free(SEXP s_conf)
{
	tuya_conf_t *c_conf = handle_of(s_conf, "tuya_conf_t", 1);
	if (!c_conf)
		return R_NilValue;
	tuya_conf_free(c_conf);
	R_ClearExternalPtr(s_conf);
	R_SetExternalPtrProtected(s_conf, R_NilValue);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* ---- Models and entities ---- */

/* how many models there are */
SEXP seatuya_ffi_tuya_model_count(void)
{
	int r = tuya_model_count();
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the stem of the Ith model (0 up, in the order of the stems), into *out */
SEXP seatuya_ffi_tuya_model_at(SEXP s_i)
{
	int c_i = (int)int_of(s_i, "i");
	const char *c_out = NULL;
	int r = tuya_model_at(c_i, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the stem of the Ith model that lists the product id (run-time models first), into *out */
SEXP seatuya_ffi_tuya_model_for_product(SEXP s_product_id, SEXP s_i)
{
	const char *c_product_id = str_of(s_product_id, "product_id");
	int c_i = (int)int_of(s_i, "i");
	const char *c_out = NULL;
	int r = tuya_model_for_product(c_product_id, c_i, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a fact about the model of STEM, into *out */
SEXP seatuya_ffi_tuya_model_info(SEXP s_stem, SEXP s_key)
{
	const char *c_stem = str_of(s_stem, "stem");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_model_info(c_stem, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* load the models of a .device file, or of every one in a directory, over those held: how many */
SEXP seatuya_ffi_tuya_model_load(SEXP s_path)
{
	const char *c_path = str_of(s_path, "path");
	int r = tuya_model_load(c_path);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
SEXP seatuya_ffi_tuya_model_error(void)
{
	const char *c_out = NULL;
	int r = tuya_model_error(&c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* set a device's model, by stem or product id */
SEXP seatuya_ffi_tuya_set_model(SEXP s_dev, SEXP s_stem_or_product)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_stem_or_product = str_of(s_stem_or_product, "stem_or_product");
	int r = tuya_set_model(c_dev, c_stem_or_product);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the stem of the model a product id would get on this device, into *out */
SEXP seatuya_ffi_tuya_match_model(SEXP s_dev, SEXP s_product_id)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_product_id = str_of(s_product_id, "product_id");
	const char *c_out = NULL;
	int r = tuya_match_model(c_dev, c_product_id, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the stem of a device's model, into *out */
SEXP seatuya_ffi_tuya_device_model(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_device_model(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* how many entities a device's model has */
SEXP seatuya_ffi_tuya_entity_count(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_entity_count(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the key of the Ith entity, into *out */
SEXP seatuya_ffi_tuya_entity_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	const char *c_out = NULL;
	int r = tuya_entity_at(c_dev, c_i, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a fact about an entity, into *out */
SEXP seatuya_ffi_tuya_entity_info(SEXP s_dev, SEXP s_ent, SEXP s_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_entity_info(c_dev, c_ent, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* how many properties an entity has */
SEXP seatuya_ffi_tuya_prop_count(SEXP s_dev, SEXP s_ent)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	int r = tuya_prop_count(c_dev, c_ent);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the name of the Ith property of an entity, into *out */
SEXP seatuya_ffi_tuya_prop_at(SEXP s_dev, SEXP s_ent, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	int c_i = (int)int_of(s_i, "i");
	const char *c_out = NULL;
	int r = tuya_prop_at(c_dev, c_ent, c_i, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a fact about a property, into *out */
SEXP seatuya_ffi_tuya_prop_info(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_prop_info(c_dev, c_ent, c_prop, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the value of a property, into *out */
SEXP seatuya_ffi_tuya_get(SEXP s_dev, SEXP s_ent, SEXP s_prop)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	const char *c_out = NULL;
	int r = tuya_get(c_dev, c_ent, c_prop, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* set a property to a value, by the rules of the model */
SEXP seatuya_ffi_tuya_set(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	const char *c_value = str_of(s_value, "value");
	int r = tuya_set(c_dev, c_ent, c_prop, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the ID=JSON lines tuya_set would write, into *out; writes nothing */
SEXP seatuya_ffi_tuya_set_preview(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	const char *c_value = str_of(s_value, "value");
	const char *c_out = NULL;
	int r = tuya_set_preview(c_dev, c_ent, c_prop, c_value, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* why the last entity call failed, into *out */
SEXP seatuya_ffi_tuya_entity_error(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_out = NULL;
	int r = tuya_entity_error(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* TUYA_OK when a property has a value now */
SEXP seatuya_ffi_tuya_prop_has_value(SEXP s_dev, SEXP s_ent, SEXP s_prop)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	int r = tuya_prop_has_value(c_dev, c_ent, c_prop);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a property's value as an int (0 when it has none) */
SEXP seatuya_ffi_tuya_prop_int(SEXP s_dev, SEXP s_ent, SEXP s_prop)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	int32_t r = tuya_prop_int(c_dev, c_ent, c_prop);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a property's value as a double (0 when it has none) */
SEXP seatuya_ffi_tuya_prop_float(SEXP s_dev, SEXP s_ent, SEXP s_prop)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	double r = tuya_prop_float(c_dev, c_ent, c_prop);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* a property's value as 0 or 1 (0 when it has none) */
SEXP seatuya_ffi_tuya_prop_bool(SEXP s_dev, SEXP s_ent, SEXP s_prop)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	int r = tuya_prop_bool(c_dev, c_ent, c_prop);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* set a property to an int, by the rules of the model */
SEXP seatuya_ffi_tuya_prop_set_int(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	int32_t c_value = (int32_t)int_of(s_value, "value");
	int r = tuya_prop_set_int(c_dev, c_ent, c_prop, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* set a property to a double, by the rules of the model */
SEXP seatuya_ffi_tuya_prop_set_float(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	double c_value = real_of(s_value, "value");
	int r = tuya_prop_set_float(c_dev, c_ent, c_prop, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* set a property to 0 or 1, by the rules of the model */
SEXP seatuya_ffi_tuya_prop_set_bool(SEXP s_dev, SEXP s_ent, SEXP s_prop, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_ent = str_of(s_ent, "ent");
	const char *c_prop = str_of(s_prop, "prop");
	int c_value = (int)int_of(s_value, "value");
	int r = tuya_prop_set_bool(c_dev, c_ent, c_prop, c_value);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Device classes ---- */

/* an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
SEXP seatuya_ffi_tuya_obj_open(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	tuya_obj_t *c_out = NULL;
	int r = tuya_obj_open(c_dev, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_obj_t", fin_tuya_obj_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* free the handle */
SEXP seatuya_ffi_tuya_obj_free(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 1);
	if (!c_o)
		return R_NilValue;
	tuya_obj_free(c_o);
	R_ClearExternalPtr(s_o);
	R_SetExternalPtrProtected(s_o, R_NilValue);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* obj role dp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_obj_role_dp(SEXP s_o, SEXP s_role)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_role = str_of(s_role, "role");
	int r = tuya_obj_role_dp(c_o, c_role);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* obj has role (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_obj_has_role(SEXP s_o, SEXP s_role)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_role = str_of(s_role, "role");
	int r = tuya_obj_has_role(c_o, c_role);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* is (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_is(SEXP s_o, SEXP s_stem)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_stem = str_of(s_stem, "stem");
	int r = tuya_is(c_o, c_stem);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* obj get num (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_obj_get_num(SEXP s_o, SEXP s_role)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_role = str_of(s_role, "role");
	double r = tuya_obj_get_num(c_o, c_role);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* obj get bool (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_obj_get_bool(SEXP s_o, SEXP s_role)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_role = str_of(s_role, "role");
	int r = tuya_obj_get_bool(c_o, c_role);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* switchable on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_switchable_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_switchable_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* switchable off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_switchable_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_switchable_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* switchable toggle (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_switchable_toggle(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_switchable_toggle(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* switchable is on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_switchable_is_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_switchable_is_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* dimmable set percent (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_dimmable_set_percent(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_dimmable_set_percent(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* dimmable get percent (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_dimmable_get_percent(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_dimmable_get_percent(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* mode set (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_mode_set(SEXP s_o, SEXP s_role, SEXP s_mode)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_role = str_of(s_role, "role");
	const char *c_mode = str_of(s_mode, "mode");
	int r = tuya_mode_set(c_o, c_role, c_mode);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* climate set temp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_climate_set_temp(SEXP s_o, SEXP s_celsius)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double c_celsius = real_of(s_celsius, "celsius");
	int r = tuya_climate_set_temp(c_o, c_celsius);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* climate get temp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_climate_get_temp(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double r = tuya_climate_get_temp(c_o);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* climate set mode (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_climate_set_mode(SEXP s_o, SEXP s_mode)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_mode = str_of(s_mode, "mode");
	int r = tuya_climate_set_mode(c_o, c_mode);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* climate set preset (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_climate_set_preset(SEXP s_o, SEXP s_preset)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_preset = str_of(s_preset, "preset");
	int r = tuya_climate_set_preset(c_o, c_preset);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* bulb on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_bulb_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_bulb_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* bulb off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_bulb_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_bulb_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* bulb set brightness (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_bulb_set_brightness(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_bulb_set_brightness(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* bulb set color temp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_bulb_set_color_temp(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_bulb_set_color_temp(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* outlet on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_outlet_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_outlet_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* outlet off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_outlet_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_outlet_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* outlet power w (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_outlet_power_w(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double r = tuya_outlet_power_w(c_o);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* outlet energy kwh (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_outlet_energy_kwh(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double r = tuya_outlet_energy_kwh(c_o);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* cover open (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_cover_open(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_cover_open(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* cover close (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_cover_close(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_cover_close(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* cover stop (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_cover_stop(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_cover_stop(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* cover set position (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_cover_set_position(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_cover_set_position(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* cover get position (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_cover_get_position(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_cover_get_position(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* fan on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_fan_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_fan_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* fan off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_fan_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_fan_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* fan set speed (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_fan_set_speed(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_fan_set_speed(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* fan set preset (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_fan_set_preset(SEXP s_o, SEXP s_preset)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_preset = str_of(s_preset, "preset");
	int r = tuya_fan_set_preset(c_o, c_preset);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* humidifier on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_humidifier_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_humidifier_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* humidifier off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_humidifier_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_humidifier_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* humidifier set target (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_humidifier_set_target(SEXP s_o, SEXP s_rh)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_rh = (int)int_of(s_rh, "rh");
	int r = tuya_humidifier_set_target(c_o, c_rh);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* humidifier set mode (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_humidifier_set_mode(SEXP s_o, SEXP s_mode)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_mode = str_of(s_mode, "mode");
	int r = tuya_humidifier_set_mode(c_o, c_mode);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* vacuum start (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_vacuum_start(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_vacuum_start(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* vacuum stop (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_vacuum_stop(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_vacuum_stop(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* vacuum return to base (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_vacuum_return_to_base(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_vacuum_return_to_base(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* lock unlock (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_lock_unlock(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_lock_unlock(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* lock is locked (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_lock_is_locked(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_lock_is_locked(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* water heater on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_water_heater_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_water_heater_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* water heater off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_water_heater_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_water_heater_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* water heater set temp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_water_heater_set_temp(SEXP s_o, SEXP s_celsius)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double c_celsius = real_of(s_celsius, "celsius");
	int r = tuya_water_heater_set_temp(c_o, c_celsius);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* water heater get temp (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_water_heater_get_temp(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	double r = tuya_water_heater_get_temp(c_o);
	SEXP v = PROTECT(Rf_ScalarReal((double)r));
	UNPROTECT(1);
	return v;
}

/* valve open (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_valve_open(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_valve_open(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* valve close (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_valve_close(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_valve_close(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* siren on (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_siren_on(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_siren_on(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* siren off (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_siren_off(SEXP s_o)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int r = tuya_siren_off(c_o);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* siren set volume (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_siren_set_volume(SEXP s_o, SEXP s_pct)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	int c_pct = (int)int_of(s_pct, "pct");
	int r = tuya_siren_set_volume(c_o, c_pct);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* siren set tone (seatuya_class(3)) */
SEXP seatuya_ffi_tuya_siren_set_tone(SEXP s_o, SEXP s_tone)
{
	tuya_obj_t *c_o = handle_of(s_o, "tuya_obj_t", 0);
	const char *c_tone = str_of(s_tone, "tone");
	int r = tuya_siren_set_tone(c_o, c_tone);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- The Tuya cloud ---- */

/* a client of the Tuya cloud's OpenAPI, a handle into *out */
SEXP seatuya_ffi_tuya_cloud_new(SEXP s_region, SEXP s_key, SEXP s_secret)
{
	const char *c_region = str_of(s_region, "region");
	const char *c_key = str_of(s_key, "key");
	const char *c_secret = str_of(s_secret, "secret");
	tuya_cloud_t *c_out = NULL;
	int r = tuya_cloud_new(c_region, c_key, c_secret, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, wrap(c_out, "tuya_cloud_t", fin_tuya_cloud_free));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* free the handle */
SEXP seatuya_ffi_tuya_cloud_free(SEXP s_c)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 1);
	if (!c_c)
		return R_NilValue;
	tuya_cloud_free(c_c);
	R_ClearExternalPtr(s_c);
	R_SetExternalPtrProtected(s_c, R_NilValue);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* use the HTTPS transport of libseatuya_cloud */
SEXP seatuya_ffi_tuya_cloud_use_https(SEXP s_c)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	int r = tuya_cloud_use_https(c_c);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a signed call of the OpenAPI, the result as JSON into *out */
SEXP seatuya_ffi_tuya_cloud_call(SEXP s_c, SEXP s_method, SEXP s_path, SEXP s_body)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_method = str_of(s_method, "method");
	const char *c_path = str_of(s_path, "path");
	const char *c_body = str_of(s_body, "body");
	const char *c_out = NULL;
	int r = tuya_cloud_call(c_c, c_method, c_path, c_body, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a fact of a device (local_key, name, ...) into *out */
SEXP seatuya_ffi_tuya_cloud_device_info(SEXP s_c, SEXP s_device_id, SEXP s_key)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_cloud_device_info(c_c, c_device_id, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the devices of the account of a device: how many, or a negative code */
SEXP seatuya_ffi_tuya_cloud_devices(SEXP s_c, SEXP s_device_id)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_device_id = str_of(s_device_id, "device_id");
	int r = tuya_cloud_devices(c_c, c_device_id);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* a fact of the I-th device listed by tuya_cloud_devices into *out */
SEXP seatuya_ffi_tuya_cloud_device_at(SEXP s_c, SEXP s_i, SEXP s_key)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	int c_i = (int)int_of(s_i, "i");
	const char *c_key = str_of(s_key, "key");
	const char *c_out = NULL;
	int r = tuya_cloud_device_at(c_c, c_i, c_key, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a device's thing model, as JSON text into *out */
SEXP seatuya_ffi_tuya_cloud_thing_model(SEXP s_c, SEXP s_device_id)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_out = NULL;
	int r = tuya_cloud_thing_model(c_c, c_device_id, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* a thing model to the text of a .device file into *out */
SEXP seatuya_ffi_tuya_thing2dev(SEXP s_c, SEXP s_model_json, SEXP s_product_id, SEXP s_product_name)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_model_json = str_of(s_model_json, "model_json");
	const char *c_product_id = str_of(s_product_id, "product_id");
	const char *c_product_name = str_of(s_product_name, "product_name");
	const char *c_out = NULL;
	int r = tuya_thing2dev(c_c, c_model_json, c_product_id, c_product_name, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* why the last call failed: the code, and the words into *out */
SEXP seatuya_ffi_tuya_cloud_error(SEXP s_c)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_out = NULL;
	int r = tuya_cloud_error(c_c, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* make the report of a device product, the text of its .device into *out */
SEXP seatuya_ffi_tuya_report_make(SEXP s_c, SEXP s_device_id)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_out = NULL;
	int r = tuya_report_make(c_c, c_device_id, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* write the report made where tuya_model_load finds it, the path into *out */
SEXP seatuya_ffi_tuya_report_install(SEXP s_c)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_out = NULL;
	int r = tuya_report_install(c_c, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}

/* the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
SEXP seatuya_ffi_tuya_report_state(SEXP s_c, SEXP s_product_id)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_product_id = str_of(s_product_id, "product_id");
	int r = tuya_report_state(c_c, c_product_id);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* record the user's answer (1 yes, 0 no) for the report last made */
SEXP seatuya_ffi_tuya_report_answer(SEXP s_c, SEXP s_yes)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	int c_yes = (int)int_of(s_yes, "yes");
	int r = tuya_report_answer(c_c, c_yes);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* send the kept report of a product after a yes */
SEXP seatuya_ffi_tuya_report_send(SEXP s_c, SEXP s_product_id)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_product_id = str_of(s_product_id, "product_id");
	int r = tuya_report_send(c_c, c_product_id);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
SEXP seatuya_ffi_tuya_report_set_url(SEXP s_c, SEXP s_url)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_url = str_of(s_url, "url");
	int r = tuya_report_set_url(c_c, c_url);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the address reports go to, into *out (empty when there is none) */
SEXP seatuya_ffi_tuya_report_url(SEXP s_c)
{
	tuya_cloud_t *c_c = handle_of(s_c, "tuya_cloud_t", 0);
	const char *c_out = NULL;
	int r = tuya_report_url(c_c, &c_out);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	SEXP l = PROTECT(Rf_allocVector(VECSXP, 2));
	SEXP nm = PROTECT(Rf_allocVector(STRSXP, 2));
	SET_VECTOR_ELT(l, 0, v);
	SET_STRING_ELT(nm, 0, Rf_mkChar("value"));
	SET_VECTOR_ELT(l, 1, (c_out ? Rf_mkString(c_out) : R_NilValue));
	SET_STRING_ELT(nm, 1, Rf_mkChar("out"));
	Rf_setAttrib(l, R_NamesSymbol, nm);
	UNPROTECT(3);
	return l;
}
