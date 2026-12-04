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
 * -lseatuya, builds it (with seatuya_r.c, v1's glue, beside it).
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

static bool
bool_of(SEXP s, const char *what)
{
	int v = Rf_asLogical(s);
	if (v == NA_LOGICAL)
		Rf_error("seatuya: %s must be TRUE or FALSE", what);
	return v != 0;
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

/* a string the caller frees: copied, then freed */
static SEXP
take(char *s)
{
	SEXP r;
	if (!s)
		return R_NilValue;
	r = PROTECT(Rf_mkString(s));
	tuya_free_string(s);
	UNPROTECT(1);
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
fin_tuya_destroy(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_destroy(p);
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
fin_tuya_free(SEXP s)
{
	void *p = R_ExternalPtrAddr(s);
	if (!p)
		return;
	R_ClearExternalPtr(s);
	R_SetExternalPtrProtected(s, R_NilValue);
	tuya_free(p);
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

/* ---- Tuya command types ---- */

/* ---- Protocol versions ---- */

/* ---- Session state ---- */

/* ---- Socket state ---- */

/* ---- Opaque device handle ---- */

/* ---- Lifecycle ---- */

/* a handle for a device, connected and its session negotiated */
SEXP seatuya_ffi_tuya_create(SEXP s_device_id, SEXP s_address, SEXP s_local_key, SEXP s_version)
{
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_address = str_of(s_address, "address");
	const char *c_local_key = str_of(s_local_key, "local_key");
	const char *c_version = str_of(s_version, "version");
	tuya_device_t *r = tuya_create(c_device_id, c_address, c_local_key, c_version);
	SEXP v = PROTECT(wrap(r, "tuya_device_t", fin_tuya_destroy));
	UNPROTECT(1);
	return v;
}

/* a handle for a device that speaks VERSION, not connected */
SEXP seatuya_ffi_tuya_alloc(SEXP s_version)
{
	const char *c_version = str_of(s_version, "version");
	tuya_device_t *r = tuya_alloc(c_version);
	SEXP v = PROTECT(wrap(r, "tuya_device_t", fin_tuya_destroy));
	UNPROTECT(1);
	return v;
}

/* disconnect and free the handle */
SEXP seatuya_ffi_tuya_destroy(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 1);
	if (!c_dev)
		return R_NilValue;
	tuya_destroy(c_dev);
	R_ClearExternalPtr(s_dev);
	R_SetExternalPtrProtected(s_dev, R_NilValue);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* ---- Credentials ---- */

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

/* the device id set */
SEXP seatuya_ffi_tuya_get_device_id(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_get_device_id(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the local key set */
SEXP seatuya_ffi_tuya_get_local_key(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_get_local_key(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the address connected to */
SEXP seatuya_ffi_tuya_get_ip(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_get_ip(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* ---- Connection ---- */

/* connect to the device at HOSTNAME, port 6668 */
SEXP seatuya_ffi_tuya_connect(SEXP s_dev, SEXP s_hostname)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_hostname = str_of(s_hostname, "hostname");
	bool r = tuya_connect(c_dev, c_hostname);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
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

/* whether it is connected */
SEXP seatuya_ffi_tuya_is_connected(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_is_connected(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* connect again, and negotiate the session again in 3.4 and 3.5 */
SEXP seatuya_ffi_tuya_reconnect(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_reconnect(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* how many times a round trip retries */
SEXP seatuya_ffi_tuya_set_retry_limit(SEXP s_dev, SEXP s_limit)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_limit = (int)int_of(s_limit, "limit");
	tuya_set_retry_limit(c_dev, c_limit);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the milliseconds between retries */
SEXP seatuya_ffi_tuya_set_retry_delay(SEXP s_dev, SEXP s_delay_ms)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_delay_ms = (int)int_of(s_delay_ms, "delay_ms");
	tuya_set_retry_delay(c_dev, c_delay_ms);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* how many times a round trip retries */
SEXP seatuya_ffi_tuya_get_retry_limit(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_get_retry_limit(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the milliseconds between retries */
SEXP seatuya_ffi_tuya_get_retry_delay(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_get_retry_delay(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* ---- Session negotiation (required for protocol 3.4+) ---- */

/* negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3) */
SEXP seatuya_ffi_tuya_negotiate_session(SEXP s_dev, SEXP s_local_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_local_key = str_of(s_local_key, "local_key");
	bool r = tuya_negotiate_session(c_dev, c_local_key);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* send the first message of the negotiation */
SEXP seatuya_ffi_tuya_negotiate_session_start(SEXP s_dev, SEXP s_local_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_local_key = str_of(s_local_key, "local_key");
	bool r = tuya_negotiate_session_start(c_dev, c_local_key);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* finish the negotiation with the device's answer */
SEXP seatuya_ffi_tuya_negotiate_session_finalize(SEXP s_dev, SEXP s_buf, SEXP s_local_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_size = 0;
	unsigned char *c_buf = bytes_of(s_buf, &c_size, "buf");
	const char *c_local_key = str_of(s_local_key, "local_key");
	bool r = tuya_negotiate_session_finalize(c_dev, c_buf, c_size, c_local_key);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* ---- State queries ---- */

/* the protocol version */
SEXP seatuya_ffi_tuya_get_protocol(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_protocol r = tuya_get_protocol(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the state of the session */
SEXP seatuya_ffi_tuya_get_session_state(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_session_state r = tuya_get_session_state(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the state of the connection */
SEXP seatuya_ffi_tuya_get_socket_state(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_socket_state r = tuya_get_socket_state(c_dev);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the last error of the connection, an errno value */
SEXP seatuya_ffi_tuya_get_last_error(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_get_last_error(c_dev);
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

/* ---- Async mode ---- */

/* make receives return at once when nothing is waiting */
SEXP seatuya_ffi_tuya_set_async_mode(SEXP s_dev, SEXP s_async)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool c_async = bool_of(s_async, "async");
	tuya_set_async_mode(c_dev, c_async);
	SEXP v = PROTECT(R_NilValue);
	UNPROTECT(1);
	return v;
}

/* whether something is waiting to be read */
SEXP seatuya_ffi_tuya_is_socket_readable(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_is_socket_readable(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* whether the connection can be written */
SEXP seatuya_ffi_tuya_is_socket_writable(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_is_socket_writable(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* mark the session ready (async use, 3.4 and 3.5) */
SEXP seatuya_ffi_tuya_set_session_ready(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	bool r = tuya_set_session_ready(c_dev);
	SEXP v = PROTECT(Rf_ScalarLogical(r ? TRUE : FALSE));
	UNPROTECT(1);
	return v;
}

/* ---- Message building and decoding ---- */

/* a frame for CMD carrying PAYLOAD, into BUF */
SEXP seatuya_ffi_tuya_build_message(SEXP s_dev, SEXP s_cmd, SEXP s_payload, SEXP s_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	unsigned char *c_buf = (unsigned char *)R_alloc(1024, 1);
	enum tuya_command c_cmd = (enum tuya_command)int_of(s_cmd, "cmd");
	const char *c_payload = str_of(s_payload, "payload");
	const char *c_key = str_of(s_key, "key");
	int r = tuya_build_message(c_dev, c_buf, c_cmd, c_payload, c_key);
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

/* the payload of the frames in BUF */
SEXP seatuya_ffi_tuya_decode_message(SEXP s_dev, SEXP s_buf, SEXP s_key)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_size = 0;
	unsigned char *c_buf = bytes_of(s_buf, &c_size, "buf");
	const char *c_key = str_of(s_key, "key");
	char *r = tuya_decode_message(c_dev, c_buf, c_size, c_key);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* the JSON payload of CMD for a device */
SEXP seatuya_ffi_tuya_generate_payload(SEXP s_dev, SEXP s_cmd, SEXP s_device_id, SEXP s_datapoints)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_command c_cmd = (enum tuya_command)int_of(s_cmd, "cmd");
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_datapoints = str_of(s_datapoints, "datapoints");
	char *r = tuya_generate_payload(c_dev, c_cmd, c_device_id, c_datapoints);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* ---- Raw send/receive ---- */

/* send bytes as they are */
SEXP seatuya_ffi_tuya_send(SEXP s_dev, SEXP s_buf)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_size = 0;
	unsigned char *c_buf = bytes_of(s_buf, &c_size, "buf");
	int r = tuya_send(c_dev, c_buf, c_size);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* receive bytes as they come */
SEXP seatuya_ffi_tuya_receive(SEXP s_dev, SEXP s_maxsize, SEXP s_minsize)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_maxsize = int_of(s_maxsize, "maxsize");
	unsigned char *c_buf = (unsigned char *)R_alloc((size_t)(c_maxsize > 1 ? c_maxsize : 1), 1);
	int c_minsize = (int)int_of(s_minsize, "minsize");
	int r = tuya_receive(c_dev, c_buf, c_maxsize, c_minsize);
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

/* ---- High-level round-trip operations ---- */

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

/* set data point DP to a boolean */
SEXP seatuya_ffi_tuya_set_value_bool(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_dp = (int)int_of(s_dp, "dp");
	bool c_value = bool_of(s_value, "value");
	char *r = tuya_set_value_bool(c_dev, c_dp, c_value);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* set data point DP to an integer */
SEXP seatuya_ffi_tuya_set_value_int(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_dp = (int)int_of(s_dp, "dp");
	int c_value = (int)int_of(s_value, "value");
	char *r = tuya_set_value_int(c_dev, c_dp, c_value);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* set data point DP to a string */
SEXP seatuya_ffi_tuya_set_value_string(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_dp = (int)int_of(s_dp, "dp");
	const char *c_value = str_of(s_value, "value");
	char *r = tuya_set_value_string(c_dev, c_dp, c_value);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* set data point DP to a number */
SEXP seatuya_ffi_tuya_set_value_float(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_dp = (int)int_of(s_dp, "dp");
	double c_value = real_of(s_value, "value");
	char *r = tuya_set_value_float(c_dev, c_dp, c_value);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* set the switch data point to true */
SEXP seatuya_ffi_tuya_turn_on(SEXP s_dev, SEXP s_switch_dp)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_switch_dp = (int)int_of(s_switch_dp, "switch_dp");
	char *r = tuya_turn_on(c_dev, c_switch_dp);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* set the switch data point to false */
SEXP seatuya_ffi_tuya_turn_off(SEXP s_dev, SEXP s_switch_dp)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_switch_dp = (int)int_of(s_switch_dp, "switch_dp");
	char *r = tuya_turn_off(c_dev, c_switch_dp);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* the device's data points */
SEXP seatuya_ffi_tuya_status(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	char *r = tuya_status(c_dev);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* send a heartbeat */
SEXP seatuya_ffi_tuya_heartbeat(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	char *r = tuya_heartbeat(c_dev);
	SEXP v = PROTECT(take(r));
	UNPROTECT(1);
	return v;
}

/* ---- Memory management ---- */

/* free a string the library returned to the caller */
SEXP seatuya_ffi_tuya_free_string(SEXP s_str)
{
	(void)s_str;
	/* the strings R holds are copies, freed already */
	return R_NilValue;
}

/* ---- Configuration files ---- */

/* read seatuya.conf at PATH */
SEXP seatuya_ffi_tuya_conf_load(SEXP s_path)
{
	const char *c_path = str_of(s_path, "path");
	tuya_conf_t *r = tuya_conf_load(c_path);
	SEXP v = PROTECT(wrap(r, "tuya_conf_t", fin_tuya_conf_free));
	UNPROTECT(1);
	return v;
}

/* read tinytuya.json at PATH */
SEXP seatuya_ffi_tuya_conf_load_tinytuya(SEXP s_path)
{
	const char *c_path = str_of(s_path, "path");
	tuya_conf_t *r = tuya_conf_load_tinytuya(c_path);
	SEXP v = PROTECT(wrap(r, "tuya_conf_t", fin_tuya_conf_free));
	UNPROTECT(1);
	return v;
}

/* why the file was not read, or NULL */
SEXP seatuya_ffi_tuya_conf_error(SEXP s_conf)
{
	tuya_conf_t *c_conf = handle_of(s_conf, "tuya_conf_t", 0);
	const char *r = tuya_conf_error(c_conf);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the value of KEY in [TABLE] */
SEXP seatuya_ffi_tuya_conf_get(SEXP s_conf, SEXP s_table, SEXP s_key)
{
	tuya_conf_t *c_conf = handle_of(s_conf, "tuya_conf_t", 0);
	const char *c_table = str_of(s_table, "table");
	const char *c_key = str_of(s_key, "key");
	const char *r = tuya_conf_get(c_conf, c_table, c_key);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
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

/* ---- Constants ---- */

/* ---- The 0.2.0 interface: rules ---- */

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

/* the name of a protocol version, "3.3" */
SEXP seatuya_ffi_tuya_protocol_name(SEXP s_p)
{
	enum tuya_protocol c_p = (enum tuya_protocol)int_of(s_p, "p");
	const char *r = tuya_protocol_name(c_p);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* ---- Handles ---- */

/* a new handle, not connected, into *out */
SEXP seatuya_ffi_tuya_new(SEXP s_proto)
{
	tuya_device_t *c_out = NULL;
	enum tuya_protocol c_proto = (enum tuya_protocol)int_of(s_proto, "proto");
	int r = tuya_new(&c_out, c_proto);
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
SEXP seatuya_ffi_tuya_open(SEXP s_device_id, SEXP s_host, SEXP s_local_key, SEXP s_proto)
{
	tuya_device_t *c_out = NULL;
	const char *c_device_id = str_of(s_device_id, "device_id");
	const char *c_host = str_of(s_host, "host");
	const char *c_local_key = str_of(s_local_key, "local_key");
	enum tuya_protocol c_proto = (enum tuya_protocol)int_of(s_proto, "proto");
	int r = tuya_open(&c_out, c_device_id, c_host, c_local_key, c_proto);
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
SEXP seatuya_ffi_tuya_set_protocol(SEXP s_dev, SEXP s_proto)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	enum tuya_protocol c_proto = (enum tuya_protocol)int_of(s_proto, "proto");
	int r = tuya_set_protocol(c_dev, c_proto);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* the device id */
SEXP seatuya_ffi_tuya_device_id(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_device_id(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the local key */
SEXP seatuya_ffi_tuya_local_key(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_local_key(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the host it connects to */
SEXP seatuya_ffi_tuya_host(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_host(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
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

/* ---- Connection ---- */

/* connect to a host and port and negotiate the session */
SEXP seatuya_ffi_tuya_connect_port(SEXP s_dev, SEXP s_host, SEXP s_port)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *c_host = str_of(s_host, "host");
	int c_port = (int)int_of(s_port, "port");
	int r = tuya_connect_port(c_dev, c_host, c_port);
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

/* reconnect to the same host, with a status code */
SEXP seatuya_ffi_tuya_reconnect_rc(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int r = tuya_reconnect_rc(c_dev);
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

/* ---- Poll set (device22) ---- */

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

/* the value at position i as text */
SEXP seatuya_ffi_tuya_dp_str_at(SEXP s_dev, SEXP s_i)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_i = (int)int_of(s_i, "i");
	const char *r = tuya_dp_str_at(c_dev, c_i);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
}

/* the data points as the device sent them, JSON */
SEXP seatuya_ffi_tuya_status_json(SEXP s_dev)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	const char *r = tuya_status_json(c_dev);
	SEXP v = PROTECT(r ? Rf_mkString(r) : R_NilValue);
	UNPROTECT(1);
	return v;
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

/* add a number with a fraction to the batch */
SEXP seatuya_ffi_tuya_write_double(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	double c_value = real_of(s_value, "value");
	int r = tuya_write_double(c_dev, c_dp, c_value);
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

/* write one number with a fraction */
SEXP seatuya_ffi_tuya_set_double(SEXP s_dev, SEXP s_dp, SEXP s_value)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	uint16_t c_dp = (uint16_t)int_of(s_dp, "dp");
	double c_value = real_of(s_value, "value");
	int r = tuya_set_double(c_dev, c_dp, c_value);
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
SEXP seatuya_ffi_tuya_send_raw(SEXP s_dev, SEXP s_buf)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_len = 0;
	unsigned char *c_buf = bytes_of(s_buf, &c_len, "buf");
	int r = tuya_send_raw(c_dev, c_buf, c_len);
	SEXP v = PROTECT(Rf_ScalarInteger((int)r));
	UNPROTECT(1);
	return v;
}

/* receive what bytes there are */
SEXP seatuya_ffi_tuya_recv_raw(SEXP s_dev, SEXP s_cap)
{
	tuya_device_t *c_dev = handle_of(s_dev, "tuya_device_t", 0);
	int c_cap = int_of(s_cap, "cap");
	unsigned char *c_buf = (unsigned char *)R_alloc((size_t)(c_cap > 1 ? c_cap : 1), 1);
	int r = tuya_recv_raw(c_dev, c_buf, c_cap);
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
