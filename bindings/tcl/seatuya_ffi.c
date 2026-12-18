/*
 * seatuya_ffi.c -- the raw layer of seatuya's Tcl binding: the package
 * seatuya_ffi, a Tcl extension.
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * ::seatuya_ffi::NAME calls NAME of libseatuya (seatuya(3)), and
 * $::seatuya_ffi::NAME is each constant.  A handle is a name in a table
 * of the interpreter's, until its free call forgets it.  Built against
 * Tcl's stubs (-DUSE_TCL_STUBS, -ltclstub8.6) with -lseatuya, and
 * loaded with: load ./libseatuya_ffi.so Seatuya_ffi
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <tcl.h>

#include <seatuya/seatuya.h>

/* a handle: the C pointer (NULL when the call gave none), and the
   callback's command prefix and interpreter while one is set */
struct entry {
	void *p;
	const char *type;
	Tcl_Interp *interp;
	Tcl_Obj *cb;
};

/* the handles of an interpreter, by name, and the next number */
struct table {
	Tcl_HashTable names;
	unsigned long next;
};

static struct table *
table_of(Tcl_Interp *interp)
{
	return Tcl_GetAssocData(interp, "seatuya_ffi", NULL);
}

/* a new name for P, of the type TYPE; "" for NULL */
static Tcl_Obj *
name_of(Tcl_Interp *interp, const char *type, void *p)
{
	struct table *t = table_of(interp);
	struct entry *e;
	Tcl_HashEntry *h;
	char name[64];
	int isnew;

	if (!p)
		return Tcl_NewObj();
	snprintf(name, sizeof name, "%s%lu", type, ++t->next);
	e = (struct entry *)ckalloc(sizeof *e);
	e->p = p;
	e->type = type;
	e->interp = interp;
	e->cb = NULL;
	h = Tcl_CreateHashEntry(&t->names, name, &isnew);
	Tcl_SetHashValue(h, e);
	return Tcl_NewStringObj(name, -1);
}

/* the entry named by O, of the type TYPE; NULL, with an error, when
   there is none (unless MAY_BE_FREED, when the name may be gone) */
static struct entry *
entry_of(Tcl_Interp *interp, Tcl_Obj *o, const char *type, int may_be_freed)
{
	static struct entry gone;
	Tcl_HashEntry *h = Tcl_FindHashEntry(&table_of(interp)->names, Tcl_GetString(o));
	struct entry *e = h ? Tcl_GetHashValue(h) : NULL;

	if (e && strcmp(e->type, type) == 0)
		return e;
	if (may_be_freed && !e)
		return &gone;
	Tcl_SetObjResult(interp, Tcl_ObjPrintf("seatuya: \"%s\" is not a %s (or is freed)",
	    Tcl_GetString(o), type));
	Tcl_SetErrorCode(interp, "SEATUYA", "HANDLE", NULL);
	return NULL;
}

/* the entry named by O, forgotten */
static void
forget(Tcl_Interp *interp, Tcl_Obj *o)
{
	Tcl_HashEntry *h = Tcl_FindHashEntry(&table_of(interp)->names, Tcl_GetString(o));
	struct entry *e;

	if (!h)
		return;
	e = Tcl_GetHashValue(h);
	if (e->cb)
		Tcl_DecrRefCount(e->cb);
	ckfree((char *)e);
	Tcl_DeleteHashEntry(h);
}

/* a string argument for C: NULL when it is empty */
static const char *
str_of(Tcl_Obj *o)
{
	int n;
	const char *s = Tcl_GetStringFromObj(o, &n);
	return n ? s : NULL;
}

/* the list O as uint16_t values, allocated, and how many */
static int
array_of(Tcl_Interp *interp, Tcl_Obj *o, uint16_t **out, int *count)
{
	Tcl_Obj **v;
	int i, n, x;

	if (Tcl_ListObjGetElements(interp, o, &n, &v) != TCL_OK)
		return TCL_ERROR;
	*out = (uint16_t *)ckalloc((unsigned)((n > 0 ? n : 1) * (int)sizeof **out));
	for (i = 0; i < n; i++) {
		if (Tcl_GetIntFromObj(interp, v[i], &x) != TCL_OK || x < 0 || x > 65535) {
			ckfree((char *)*out);
			Tcl_SetObjResult(interp, Tcl_NewStringObj("seatuya: a data point is from 0 to 65535", -1));
			return TCL_ERROR;
		}
		(*out)[i] = (uint16_t)x;
	}
	*count = n;
	return TCL_OK;
}

/* E with the command prefix CB kept, or none when CB is empty; E, the
   callback's ctx, or NULL for none */
static struct entry *
keep(struct entry *e, Tcl_Interp *interp, Tcl_Obj *cb)
{
	int n;

	if (e->cb)
		Tcl_DecrRefCount(e->cb);
	e->cb = NULL;
	if (Tcl_ListObjLength(NULL, cb, &n) != TCL_OK || n == 0)
		return NULL;
	e->cb = cb;
	e->interp = interp;
	Tcl_IncrRefCount(cb);
	return e;
}

/* told of each frame sent or received: the command prefix, with
   the arguments appended; an error goes to the background handler */
static void
trampoline_tuya_trace_fn(void *ctx, int tx, const unsigned char *buf, int len)
{
	struct entry *e = ctx;
	Tcl_Obj *c = Tcl_DuplicateObj(e->cb);
	Tcl_Interp *interp = e->interp;

	Tcl_IncrRefCount(c);
	Tcl_ListObjAppendElement(NULL, c, Tcl_NewIntObj((int)tx));
	Tcl_ListObjAppendElement(NULL, c, Tcl_NewByteArrayObj(buf, len));
	Tcl_Preserve(interp);
	if (Tcl_EvalObjEx(interp, c, TCL_EVAL_GLOBAL) != TCL_OK)
		Tcl_BackgroundException(interp, TCL_ERROR);
	Tcl_Release(interp);
	Tcl_DecrRefCount(c);
}

/* ---- Version ---- */

/* tuya_version -- the library's version, "0.2.0" */
static int
cmd_tuya_version(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 1) {
		Tcl_WrongNumArgs(interp, 1, objv, "");
		return TCL_ERROR;
	}
	const char *rv = tuya_version();
	Tcl_SetObjResult(interp, Tcl_NewStringObj(rv ? rv : "", -1));
	return TCL_OK;
}

/* tuya_abi_version -- the ABI generation, raised only when a symbol changes meaning or goes */
static int
cmd_tuya_abi_version(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 1) {
		Tcl_WrongNumArgs(interp, 1, objv, "");
		return TCL_ERROR;
	}
	int rv = tuya_abi_version();
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- Status codes ---- */

/* tuya_errstr -- the words for a status code */
static int
cmd_tuya_errstr(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "err");
		return TCL_ERROR;
	}
	int i_err;
	if (Tcl_GetIntFromObj(interp, objv[1], &i_err) != TCL_OK)
		return TCL_ERROR;
	int c_err = (int)i_err;
	const char *rv = tuya_errstr(c_err);
	Tcl_SetObjResult(interp, Tcl_NewStringObj(rv ? rv : "", -1));
	return TCL_OK;
}

/* ---- Rules ---- */

/* ---- Tuya command types ---- */

/* ---- Protocol versions ---- */

/* ---- Session state ---- */

/* ---- Socket state ---- */

/* ---- Opaque device handle ---- */

/* ---- Constants ---- */

/* ---- Protocol names ---- */

/* tuya_protocol_parse -- a protocol version from its name, "3.1" to "3.5" */
static int
cmd_tuya_protocol_parse(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "s");
		return TCL_ERROR;
	}
	const char *c_s = str_of(objv[1]);
	enum tuya_protocol c_out = 0;
	int rv = tuya_protocol_parse(c_s, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_protocol_name -- the name of a protocol version, "3.3", into *out */
static int
cmd_tuya_protocol_name(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "p");
		return TCL_ERROR;
	}
	int i_p;
	if (Tcl_GetIntFromObj(interp, objv[1], &i_p) != TCL_OK)
		return TCL_ERROR;
	enum tuya_protocol c_p = (enum tuya_protocol)i_p;
	const char *c_out = NULL;
	int rv = tuya_protocol_name(c_p, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* ---- Handles ---- */

/* tuya_new -- a new handle, not connected, into *out */
static int
cmd_tuya_new(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "version");
		return TCL_ERROR;
	}
	tuya_device_t *c_out = NULL;
	const char *c_version = str_of(objv[1]);
	int rv = tuya_new(&c_out, c_version);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_device_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_open -- a new handle into *out, its credentials set, connected and negotiated */
static int
cmd_tuya_open(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "device_id host local_key version");
		return TCL_ERROR;
	}
	tuya_device_t *c_out = NULL;
	const char *c_device_id = str_of(objv[1]);
	const char *c_host = str_of(objv[2]);
	const char *c_local_key = str_of(objv[3]);
	const char *c_version = str_of(objv[4]);
	int rv = tuya_open(&c_out, c_device_id, c_host, c_local_key, c_version);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_device_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_free -- disconnect and free a handle */
static int
cmd_tuya_free(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 1);
	if (!e_dev)
		return TCL_ERROR;
	if (e_dev->p)
		tuya_free(e_dev->p);
	forget(interp, objv[1]);
	return TCL_OK;
}

/* tuya_set_protocol -- change the protocol of a handle that is not connected */
static int
cmd_tuya_set_protocol(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev version");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_version = str_of(objv[2]);
	int rv = tuya_set_protocol(c_dev, c_version);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_overlay_apply -- set a handle's protocol and device22 from what is known of the product */
static int
cmd_tuya_overlay_apply(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev product_id config_stem");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_product_id = str_of(objv[2]);
	const char *c_config_stem = str_of(objv[3]);
	int rv = tuya_overlay_apply(c_dev, c_product_id, c_config_stem);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_credentials -- set the device id and local key */
static int
cmd_tuya_set_credentials(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev device_id local_key");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_device_id = str_of(objv[2]);
	const char *c_local_key = str_of(objv[3]);
	int rv = tuya_set_credentials(c_dev, c_device_id, c_local_key);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_device_id -- the device id, into *out */
static int
cmd_tuya_device_id(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_device_id(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_local_key -- the local key, into *out */
static int
cmd_tuya_local_key(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_local_key(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_host -- the host it connects to, into *out */
static int
cmd_tuya_host(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_host(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_protocol -- the protocol version */
static int
cmd_tuya_protocol(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	enum tuya_protocol rv = tuya_protocol(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_session -- the state of the session */
static int
cmd_tuya_session(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	enum tuya_session_state rv = tuya_session(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_socket -- the state of the socket */
static int
cmd_tuya_socket(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	enum tuya_socket_state rv = tuya_socket(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_errno -- the status code of the handle's last failing call, TUYA_OK when it succeeded */
static int
cmd_tuya_errno(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_errno(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- Connection ---- */

/* tuya_connect -- connect to a host and port and negotiate the session */
static int
cmd_tuya_connect(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev host port");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_host = str_of(objv[2]);
	int i_port;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_port) != TCL_OK)
		return TCL_ERROR;
	int c_port = (int)i_port;
	int rv = tuya_connect(c_dev, c_host, c_port);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_connect_resume -- carry on a non-blocking connect */
static int
cmd_tuya_connect_resume(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_connect_resume(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_disconnect -- close the connection */
static int
cmd_tuya_disconnect(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	tuya_disconnect(c_dev);
	return TCL_OK;
}

/* tuya_reconnect -- reconnect to the same host, with a status code */
static int
cmd_tuya_reconnect(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_reconnect(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_fd -- the socket, for an event loop; -1 when not connected */
static int
cmd_tuya_fd(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	intptr_t rv = tuya_fd(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewWideIntObj((Tcl_WideInt)rv));
	return TCL_OK;
}

/* ---- Timing and retry ---- */

/* tuya_set_timeout -- the deadline of a round trip, in milliseconds */
static int
cmd_tuya_set_timeout(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ms");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_ms;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_ms) != TCL_OK)
		return TCL_ERROR;
	int c_ms = (int)i_ms;
	int rv = tuya_set_timeout(c_dev, c_ms);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_retry -- how often, and how far apart, a failed exchange is retried */
static int
cmd_tuya_set_retry(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev limit delay_ms");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_limit;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_limit) != TCL_OK)
		return TCL_ERROR;
	int c_limit = (int)i_limit;
	int i_delay_ms;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_delay_ms) != TCL_OK)
		return TCL_ERROR;
	int c_delay_ms = (int)i_delay_ms;
	int rv = tuya_set_retry(c_dev, c_limit, c_delay_ms);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_timeout -- the deadline of a round trip, in milliseconds */
static int
cmd_tuya_timeout(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_timeout(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_retry_limit -- how often a failed exchange is retried */
static int
cmd_tuya_retry_limit(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_retry_limit(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_retry_delay -- the milliseconds between retries */
static int
cmd_tuya_retry_delay(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_retry_delay(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_nonblocking -- non-blocking mode on (1) or off (0) */
static int
cmd_tuya_set_nonblocking(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev enable");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_enable;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_enable) != TCL_OK)
		return TCL_ERROR;
	int c_enable = (int)i_enable;
	int rv = tuya_set_nonblocking(c_dev, c_enable);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- device22 ---- */

/* tuya_set_poll_dps -- the data points a device22 status query asks for */
static int
cmd_tuya_set_poll_dps(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dps");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_n;
	uint16_t *c_dps;
	if (array_of(interp, objv[2], &c_dps, &c_n) != TCL_OK)
		return TCL_ERROR;
	int rv = tuya_set_poll_dps(c_dev, c_dps, c_n);
	ckfree((char *)c_dps);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_device22 -- poll the data points named (device22 mode), or stop with NULL */
static int
cmd_tuya_set_device22(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev null_dps_json");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_null_dps_json = str_of(objv[2]);
	tuya_set_device22(c_dev, c_null_dps_json);
	return TCL_OK;
}

/* tuya_is_device22 -- whether device22 mode is on */
static int
cmd_tuya_is_device22(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	bool rv = tuya_is_device22(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewBooleanObj(rv));
	return TCL_OK;
}

/* ---- Data points ---- */

/* tuya_refresh -- ask the device for its data points and keep them on the handle */
static int
cmd_tuya_refresh(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_refresh(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_ping -- a heartbeat: whether the device answers */
static int
cmd_tuya_ping(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_ping(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_count -- how many data points the handle holds */
static int
cmd_tuya_dp_count(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_dp_count(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_index -- the position of data point dp, or -1 */
static int
cmd_tuya_dp_index(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	int rv = tuya_dp_index(c_dev, c_dp);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_id_at -- the id of the data point at position i */
static int
cmd_tuya_dp_id_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	uint16_t rv = tuya_dp_id_at(c_dev, c_i);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_type_at -- the kind of the value at position i, enum tuya_value_type */
static int
cmd_tuya_dp_type_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	int rv = tuya_dp_type_at(c_dev, c_i);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_int_at -- the value at position i, a bool or int */
static int
cmd_tuya_dp_int_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	int32_t rv = tuya_dp_int_at(c_dev, c_i);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dp_str_at -- the value at position i as text, into *out */
static int
cmd_tuya_dp_str_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_out = NULL;
	int rv = tuya_dp_str_at(c_dev, c_i, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_status_json -- the data points as the device sent them, JSON, into *out */
static int
cmd_tuya_status_json(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_status_json(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* ---- Writing data points ---- */

/* tuya_write_begin -- open a batch of writes */
static int
cmd_tuya_write_begin(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_write_begin(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_bool -- add a bool (0 or 1) to the batch */
static int
cmd_tuya_write_bool(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_value) != TCL_OK)
		return TCL_ERROR;
	int c_value = (int)i_value;
	int rv = tuya_write_bool(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_int -- add an integer to the batch */
static int
cmd_tuya_write_int(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_value) != TCL_OK)
		return TCL_ERROR;
	int32_t c_value = (int32_t)i_value;
	int rv = tuya_write_int(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_str -- add a string to the batch */
static int
cmd_tuya_write_str(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	const char *c_value = str_of(objv[3]);
	int rv = tuya_write_str(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_number -- add a number, given as text, to the batch */
static int
cmd_tuya_write_number(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp text");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	const char *c_text = str_of(objv[3]);
	int rv = tuya_write_number(c_dev, c_dp, c_text);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_commit -- send the batch in one frame and keep the answer */
static int
cmd_tuya_write_commit(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_write_commit(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_write_abort -- drop the batch */
static int
cmd_tuya_write_abort(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	tuya_write_abort(c_dev);
	return TCL_OK;
}

/* tuya_set_bool -- write one bool (0 or 1) */
static int
cmd_tuya_set_bool(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_value) != TCL_OK)
		return TCL_ERROR;
	int c_value = (int)i_value;
	int rv = tuya_set_bool(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_int -- write one integer */
static int
cmd_tuya_set_int(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_value) != TCL_OK)
		return TCL_ERROR;
	int32_t c_value = (int32_t)i_value;
	int rv = tuya_set_int(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_str -- write one string */
static int
cmd_tuya_set_str(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	const char *c_value = str_of(objv[3]);
	int rv = tuya_set_str(c_dev, c_dp, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_number -- write one number, given as text */
static int
cmd_tuya_set_number(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev dp text");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_dp;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_dp) != TCL_OK)
		return TCL_ERROR;
	uint16_t c_dp = (uint16_t)i_dp;
	const char *c_text = str_of(objv[3]);
	int rv = tuya_set_number(c_dev, c_dp, c_text);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- Raw frames ---- */

/* tuya_frame_build -- an encrypted frame for a command, into the caller's buffer */
static int
cmd_tuya_frame_build(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev cmd payload cap");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_cmd;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_cmd) != TCL_OK)
		return TCL_ERROR;
	enum tuya_command c_cmd = (enum tuya_command)i_cmd;
	const char *c_payload = str_of(objv[3]);
	int c_cap;
	if (Tcl_GetIntFromObj(interp, objv[4], &c_cap) != TCL_OK)
		return TCL_ERROR;
	unsigned char *c_out = (unsigned char *)ckalloc((unsigned)(c_cap > 0 ? c_cap : 1));
	int rv = tuya_frame_build(c_dev, c_cmd, c_payload, c_out, c_cap);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewByteArrayObj(c_out, rv > 0 ? rv : 0));
	ckfree((char *)c_out);
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_frame_decode -- decrypt a received frame and keep its data points */
static int
cmd_tuya_frame_decode(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev in");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_len;
	const unsigned char *c_in = Tcl_GetByteArrayFromObj(objv[2], &c_len);
	int rv = tuya_frame_decode(c_dev, c_in, c_len);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_send -- send bytes as they are */
static int
cmd_tuya_send(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev buf");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_len;
	const unsigned char *c_buf = Tcl_GetByteArrayFromObj(objv[2], &c_len);
	int rv = tuya_send(c_dev, c_buf, c_len);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_recv -- receive what bytes there are */
static int
cmd_tuya_recv(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev cap");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_cap;
	if (Tcl_GetIntFromObj(interp, objv[2], &c_cap) != TCL_OK)
		return TCL_ERROR;
	unsigned char *c_buf = (unsigned char *)ckalloc((unsigned)(c_cap > 0 ? c_cap : 1));
	int rv = tuya_recv(c_dev, c_buf, c_cap);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewByteArrayObj(c_buf, rv > 0 ? rv : 0));
	ckfree((char *)c_buf);
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_recv_frame -- receive one whole frame */
static int
cmd_tuya_recv_frame(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev cap minsize");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_cap;
	if (Tcl_GetIntFromObj(interp, objv[2], &c_cap) != TCL_OK)
		return TCL_ERROR;
	unsigned char *c_buf = (unsigned char *)ckalloc((unsigned)(c_cap > 0 ? c_cap : 1));
	int i_minsize;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_minsize) != TCL_OK)
		return TCL_ERROR;
	int c_minsize = (int)i_minsize;
	int rv = tuya_recv_frame(c_dev, c_buf, c_cap, c_minsize);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewByteArrayObj(c_buf, rv > 0 ? rv : 0));
	ckfree((char *)c_buf);
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_readable -- 1 when a receive would not wait */
static int
cmd_tuya_readable(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_readable(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_writable -- 1 when a send would not wait */
static int
cmd_tuya_writable(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_writable(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_trace -- a function told of every frame, for debugging */
static int
cmd_tuya_set_trace(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev cb");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	Tcl_Obj *o_cb = objv[2];
	struct entry *e_cb = keep(e_dev, interp, o_cb);
	tuya_set_trace(c_dev, e_cb ? trampoline_tuya_trace_fn : NULL, e_cb);
	return TCL_OK;
}

/* ---- The handshake, step by step ---- */

/* tuya_connect_tcp -- connect to a host and port without the handshake */
static int
cmd_tuya_connect_tcp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev host port");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_host = str_of(objv[2]);
	int i_port;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_port) != TCL_OK)
		return TCL_ERROR;
	int c_port = (int)i_port;
	int rv = tuya_connect_tcp(c_dev, c_host, c_port);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_session_begin -- send the handshake's opening frame */
static int
cmd_tuya_session_begin(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_session_begin(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_session_end -- check the device's answer and send the closing frame */
static int
cmd_tuya_session_end(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev in");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int c_len;
	const unsigned char *c_in = Tcl_GetByteArrayFromObj(objv[2], &c_len);
	int rv = tuya_session_end(c_dev, c_in, c_len);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- Configuration files ---- */

/* tuya_conf_load -- read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
static int
cmd_tuya_conf_load(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "path");
		return TCL_ERROR;
	}
	const char *c_path = str_of(objv[1]);
	tuya_conf_t *c_out = NULL;
	int rv = tuya_conf_load(c_path, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_conf_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_conf_load_tinytuya -- read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
static int
cmd_tuya_conf_load_tinytuya(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "path");
		return TCL_ERROR;
	}
	const char *c_path = str_of(objv[1]);
	tuya_conf_t *c_out = NULL;
	int rv = tuya_conf_load_tinytuya(c_path, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_conf_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_conf_error -- why the file was not read: the code, and the words into *out */
static int
cmd_tuya_conf_error(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "conf");
		return TCL_ERROR;
	}
	struct entry *e_conf = entry_of(interp, objv[1], "tuya_conf_t", 0);
	if (!e_conf)
		return TCL_ERROR;
	tuya_conf_t *c_conf = e_conf->p;
	const char *c_out = NULL;
	int rv = tuya_conf_error(c_conf, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_conf_get -- the value of KEY in [TABLE], into *out */
static int
cmd_tuya_conf_get(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "conf table key");
		return TCL_ERROR;
	}
	struct entry *e_conf = entry_of(interp, objv[1], "tuya_conf_t", 0);
	if (!e_conf)
		return TCL_ERROR;
	tuya_conf_t *c_conf = e_conf->p;
	const char *c_table = str_of(objv[2]);
	const char *c_key = str_of(objv[3]);
	const char *c_out = NULL;
	int rv = tuya_conf_get(c_conf, c_table, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_conf_set -- write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
static int
cmd_tuya_conf_set(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "path table key value");
		return TCL_ERROR;
	}
	const char *c_path = str_of(objv[1]);
	const char *c_table = str_of(objv[2]);
	const char *c_key = str_of(objv[3]);
	const char *c_value = str_of(objv[4]);
	int rv = tuya_conf_set(c_path, c_table, c_key, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_conf_free -- free the handle */
static int
cmd_tuya_conf_free(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "conf");
		return TCL_ERROR;
	}
	struct entry *e_conf = entry_of(interp, objv[1], "tuya_conf_t", 1);
	if (!e_conf)
		return TCL_ERROR;
	if (e_conf->p)
		tuya_conf_free(e_conf->p);
	forget(interp, objv[1]);
	return TCL_OK;
}

/* ---- Models and entities ---- */

/* tuya_model_count -- how many models there are */
static int
cmd_tuya_model_count(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 1) {
		Tcl_WrongNumArgs(interp, 1, objv, "");
		return TCL_ERROR;
	}
	int rv = tuya_model_count();
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_model_at -- the stem of the Ith model (0 up, in the order of the stems), into *out */
static int
cmd_tuya_model_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "i");
		return TCL_ERROR;
	}
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[1], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_out = NULL;
	int rv = tuya_model_at(c_i, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_model_for_product -- the stem of the Ith model that lists the product id (run-time models first), into *out */
static int
cmd_tuya_model_for_product(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "product_id i");
		return TCL_ERROR;
	}
	const char *c_product_id = str_of(objv[1]);
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_out = NULL;
	int rv = tuya_model_for_product(c_product_id, c_i, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_model_info -- a fact about the model of STEM, into *out */
static int
cmd_tuya_model_info(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "stem key");
		return TCL_ERROR;
	}
	const char *c_stem = str_of(objv[1]);
	const char *c_key = str_of(objv[2]);
	const char *c_out = NULL;
	int rv = tuya_model_info(c_stem, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_model_load -- load the models of a .device file, or of every one in a directory, over those held: how many */
static int
cmd_tuya_model_load(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "path");
		return TCL_ERROR;
	}
	const char *c_path = str_of(objv[1]);
	int rv = tuya_model_load(c_path);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_model_error -- what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
static int
cmd_tuya_model_error(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 1) {
		Tcl_WrongNumArgs(interp, 1, objv, "");
		return TCL_ERROR;
	}
	const char *c_out = NULL;
	int rv = tuya_model_error(&c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_set_model -- set a device's model, by stem or product id */
static int
cmd_tuya_set_model(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev stem_or_product");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_stem_or_product = str_of(objv[2]);
	int rv = tuya_set_model(c_dev, c_stem_or_product);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_match_model -- the stem of the model a product id would get on this device, into *out */
static int
cmd_tuya_match_model(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev product_id");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_product_id = str_of(objv[2]);
	const char *c_out = NULL;
	int rv = tuya_match_model(c_dev, c_product_id, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_device_model -- the stem of a device's model, into *out */
static int
cmd_tuya_device_model(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_device_model(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_entity_count -- how many entities a device's model has */
static int
cmd_tuya_entity_count(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int rv = tuya_entity_count(c_dev);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_entity_at -- the key of the Ith entity, into *out */
static int
cmd_tuya_entity_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_out = NULL;
	int rv = tuya_entity_at(c_dev, c_i, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_entity_info -- a fact about an entity, into *out */
static int
cmd_tuya_entity_info(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent key");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_key = str_of(objv[3]);
	const char *c_out = NULL;
	int rv = tuya_entity_info(c_dev, c_ent, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_prop_count -- how many properties an entity has */
static int
cmd_tuya_prop_count(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	int rv = tuya_prop_count(c_dev, c_ent);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_at -- the name of the Ith property of an entity, into *out */
static int
cmd_tuya_prop_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent i");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[3], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_out = NULL;
	int rv = tuya_prop_at(c_dev, c_ent, c_i, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_prop_info -- a fact about a property, into *out */
static int
cmd_tuya_prop_info(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop key");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	const char *c_key = str_of(objv[4]);
	const char *c_out = NULL;
	int rv = tuya_prop_info(c_dev, c_ent, c_prop, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_get -- the value of a property, into *out */
static int
cmd_tuya_get(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	const char *c_out = NULL;
	int rv = tuya_get(c_dev, c_ent, c_prop, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_set -- set a property to a value, by the rules of the model */
static int
cmd_tuya_set(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	const char *c_value = str_of(objv[4]);
	int rv = tuya_set(c_dev, c_ent, c_prop, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_set_preview -- the ID=JSON lines tuya_set would write, into *out; writes nothing */
static int
cmd_tuya_set_preview(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	const char *c_value = str_of(objv[4]);
	const char *c_out = NULL;
	int rv = tuya_set_preview(c_dev, c_ent, c_prop, c_value, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_entity_error -- why the last entity call failed, into *out */
static int
cmd_tuya_entity_error(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_out = NULL;
	int rv = tuya_entity_error(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_prop_has_value -- TUYA_OK when a property has a value now */
static int
cmd_tuya_prop_has_value(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	int rv = tuya_prop_has_value(c_dev, c_ent, c_prop);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_int -- a property's value as an int (0 when it has none) */
static int
cmd_tuya_prop_int(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	int32_t rv = tuya_prop_int(c_dev, c_ent, c_prop);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_float -- a property's value as a double (0 when it has none) */
static int
cmd_tuya_prop_float(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	double rv = tuya_prop_float(c_dev, c_ent, c_prop);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_prop_bool -- a property's value as 0 or 1 (0 when it has none) */
static int
cmd_tuya_prop_bool(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	int rv = tuya_prop_bool(c_dev, c_ent, c_prop);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_set_int -- set a property to an int, by the rules of the model */
static int
cmd_tuya_prop_set_int(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[4], &i_value) != TCL_OK)
		return TCL_ERROR;
	int32_t c_value = (int32_t)i_value;
	int rv = tuya_prop_set_int(c_dev, c_ent, c_prop, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_set_float -- set a property to a double, by the rules of the model */
static int
cmd_tuya_prop_set_float(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	double c_value;
	if (Tcl_GetDoubleFromObj(interp, objv[4], &c_value) != TCL_OK)
		return TCL_ERROR;
	int rv = tuya_prop_set_float(c_dev, c_ent, c_prop, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_prop_set_bool -- set a property to 0 or 1, by the rules of the model */
static int
cmd_tuya_prop_set_bool(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev ent prop value");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	const char *c_ent = str_of(objv[2]);
	const char *c_prop = str_of(objv[3]);
	int i_value;
	if (Tcl_GetIntFromObj(interp, objv[4], &i_value) != TCL_OK)
		return TCL_ERROR;
	int c_value = (int)i_value;
	int rv = tuya_prop_set_bool(c_dev, c_ent, c_prop, c_value);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- Device classes ---- */

/* tuya_obj_open -- an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
static int
cmd_tuya_obj_open(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "dev");
		return TCL_ERROR;
	}
	struct entry *e_dev = entry_of(interp, objv[1], "tuya_device_t", 0);
	if (!e_dev)
		return TCL_ERROR;
	tuya_device_t *c_dev = e_dev->p;
	tuya_obj_t *c_out = NULL;
	int rv = tuya_obj_open(c_dev, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_obj_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_obj_free -- free the handle */
static int
cmd_tuya_obj_free(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 1);
	if (!e_o)
		return TCL_ERROR;
	if (e_o->p)
		tuya_obj_free(e_o->p);
	forget(interp, objv[1]);
	return TCL_OK;
}

/* tuya_obj_role_dp -- obj role dp (seatuya_class(3)) */
static int
cmd_tuya_obj_role_dp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o role");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_role = str_of(objv[2]);
	int rv = tuya_obj_role_dp(c_o, c_role);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_obj_has_role -- obj has role (seatuya_class(3)) */
static int
cmd_tuya_obj_has_role(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o role");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_role = str_of(objv[2]);
	int rv = tuya_obj_has_role(c_o, c_role);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_is -- is (seatuya_class(3)) */
static int
cmd_tuya_is(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o stem");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_stem = str_of(objv[2]);
	int rv = tuya_is(c_o, c_stem);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_obj_get_num -- obj get num (seatuya_class(3)) */
static int
cmd_tuya_obj_get_num(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o role");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_role = str_of(objv[2]);
	double rv = tuya_obj_get_num(c_o, c_role);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_obj_get_bool -- obj get bool (seatuya_class(3)) */
static int
cmd_tuya_obj_get_bool(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o role");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_role = str_of(objv[2]);
	int rv = tuya_obj_get_bool(c_o, c_role);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_switchable_on -- switchable on (seatuya_class(3)) */
static int
cmd_tuya_switchable_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_switchable_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_switchable_off -- switchable off (seatuya_class(3)) */
static int
cmd_tuya_switchable_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_switchable_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_switchable_toggle -- switchable toggle (seatuya_class(3)) */
static int
cmd_tuya_switchable_toggle(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_switchable_toggle(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_switchable_is_on -- switchable is on (seatuya_class(3)) */
static int
cmd_tuya_switchable_is_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_switchable_is_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dimmable_set_percent -- dimmable set percent (seatuya_class(3)) */
static int
cmd_tuya_dimmable_set_percent(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_dimmable_set_percent(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_dimmable_get_percent -- dimmable get percent (seatuya_class(3)) */
static int
cmd_tuya_dimmable_get_percent(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_dimmable_get_percent(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_mode_set -- mode set (seatuya_class(3)) */
static int
cmd_tuya_mode_set(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "o role mode");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_role = str_of(objv[2]);
	const char *c_mode = str_of(objv[3]);
	int rv = tuya_mode_set(c_o, c_role, c_mode);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_climate_set_temp -- climate set temp (seatuya_class(3)) */
static int
cmd_tuya_climate_set_temp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o celsius");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double c_celsius;
	if (Tcl_GetDoubleFromObj(interp, objv[2], &c_celsius) != TCL_OK)
		return TCL_ERROR;
	int rv = tuya_climate_set_temp(c_o, c_celsius);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_climate_get_temp -- climate get temp (seatuya_class(3)) */
static int
cmd_tuya_climate_get_temp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double rv = tuya_climate_get_temp(c_o);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_climate_set_mode -- climate set mode (seatuya_class(3)) */
static int
cmd_tuya_climate_set_mode(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o mode");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_mode = str_of(objv[2]);
	int rv = tuya_climate_set_mode(c_o, c_mode);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_climate_set_preset -- climate set preset (seatuya_class(3)) */
static int
cmd_tuya_climate_set_preset(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o preset");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_preset = str_of(objv[2]);
	int rv = tuya_climate_set_preset(c_o, c_preset);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_bulb_on -- bulb on (seatuya_class(3)) */
static int
cmd_tuya_bulb_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_bulb_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_bulb_off -- bulb off (seatuya_class(3)) */
static int
cmd_tuya_bulb_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_bulb_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_bulb_set_brightness -- bulb set brightness (seatuya_class(3)) */
static int
cmd_tuya_bulb_set_brightness(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_bulb_set_brightness(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_bulb_set_color_temp -- bulb set color temp (seatuya_class(3)) */
static int
cmd_tuya_bulb_set_color_temp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_bulb_set_color_temp(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_outlet_on -- outlet on (seatuya_class(3)) */
static int
cmd_tuya_outlet_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_outlet_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_outlet_off -- outlet off (seatuya_class(3)) */
static int
cmd_tuya_outlet_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_outlet_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_outlet_power_w -- outlet power w (seatuya_class(3)) */
static int
cmd_tuya_outlet_power_w(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double rv = tuya_outlet_power_w(c_o);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_outlet_energy_kwh -- outlet energy kwh (seatuya_class(3)) */
static int
cmd_tuya_outlet_energy_kwh(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double rv = tuya_outlet_energy_kwh(c_o);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_cover_open -- cover open (seatuya_class(3)) */
static int
cmd_tuya_cover_open(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_cover_open(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cover_close -- cover close (seatuya_class(3)) */
static int
cmd_tuya_cover_close(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_cover_close(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cover_stop -- cover stop (seatuya_class(3)) */
static int
cmd_tuya_cover_stop(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_cover_stop(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cover_set_position -- cover set position (seatuya_class(3)) */
static int
cmd_tuya_cover_set_position(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_cover_set_position(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cover_get_position -- cover get position (seatuya_class(3)) */
static int
cmd_tuya_cover_get_position(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_cover_get_position(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_fan_on -- fan on (seatuya_class(3)) */
static int
cmd_tuya_fan_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_fan_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_fan_off -- fan off (seatuya_class(3)) */
static int
cmd_tuya_fan_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_fan_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_fan_set_speed -- fan set speed (seatuya_class(3)) */
static int
cmd_tuya_fan_set_speed(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_fan_set_speed(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_fan_set_preset -- fan set preset (seatuya_class(3)) */
static int
cmd_tuya_fan_set_preset(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o preset");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_preset = str_of(objv[2]);
	int rv = tuya_fan_set_preset(c_o, c_preset);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_humidifier_on -- humidifier on (seatuya_class(3)) */
static int
cmd_tuya_humidifier_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_humidifier_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_humidifier_off -- humidifier off (seatuya_class(3)) */
static int
cmd_tuya_humidifier_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_humidifier_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_humidifier_set_target -- humidifier set target (seatuya_class(3)) */
static int
cmd_tuya_humidifier_set_target(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o rh");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_rh;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_rh) != TCL_OK)
		return TCL_ERROR;
	int c_rh = (int)i_rh;
	int rv = tuya_humidifier_set_target(c_o, c_rh);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_humidifier_set_mode -- humidifier set mode (seatuya_class(3)) */
static int
cmd_tuya_humidifier_set_mode(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o mode");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_mode = str_of(objv[2]);
	int rv = tuya_humidifier_set_mode(c_o, c_mode);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_vacuum_start -- vacuum start (seatuya_class(3)) */
static int
cmd_tuya_vacuum_start(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_vacuum_start(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_vacuum_stop -- vacuum stop (seatuya_class(3)) */
static int
cmd_tuya_vacuum_stop(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_vacuum_stop(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_vacuum_return_to_base -- vacuum return to base (seatuya_class(3)) */
static int
cmd_tuya_vacuum_return_to_base(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_vacuum_return_to_base(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_lock_unlock -- lock unlock (seatuya_class(3)) */
static int
cmd_tuya_lock_unlock(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_lock_unlock(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_lock_is_locked -- lock is locked (seatuya_class(3)) */
static int
cmd_tuya_lock_is_locked(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_lock_is_locked(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_water_heater_on -- water heater on (seatuya_class(3)) */
static int
cmd_tuya_water_heater_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_water_heater_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_water_heater_off -- water heater off (seatuya_class(3)) */
static int
cmd_tuya_water_heater_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_water_heater_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_water_heater_set_temp -- water heater set temp (seatuya_class(3)) */
static int
cmd_tuya_water_heater_set_temp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o celsius");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double c_celsius;
	if (Tcl_GetDoubleFromObj(interp, objv[2], &c_celsius) != TCL_OK)
		return TCL_ERROR;
	int rv = tuya_water_heater_set_temp(c_o, c_celsius);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_water_heater_get_temp -- water heater get temp (seatuya_class(3)) */
static int
cmd_tuya_water_heater_get_temp(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	double rv = tuya_water_heater_get_temp(c_o);
	Tcl_SetObjResult(interp, Tcl_NewDoubleObj(rv));
	return TCL_OK;
}

/* tuya_valve_open -- valve open (seatuya_class(3)) */
static int
cmd_tuya_valve_open(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_valve_open(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_valve_close -- valve close (seatuya_class(3)) */
static int
cmd_tuya_valve_close(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_valve_close(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_siren_on -- siren on (seatuya_class(3)) */
static int
cmd_tuya_siren_on(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_siren_on(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_siren_off -- siren off (seatuya_class(3)) */
static int
cmd_tuya_siren_off(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "o");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int rv = tuya_siren_off(c_o);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_siren_set_volume -- siren set volume (seatuya_class(3)) */
static int
cmd_tuya_siren_set_volume(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o pct");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	int i_pct;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_pct) != TCL_OK)
		return TCL_ERROR;
	int c_pct = (int)i_pct;
	int rv = tuya_siren_set_volume(c_o, c_pct);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_siren_set_tone -- siren set tone (seatuya_class(3)) */
static int
cmd_tuya_siren_set_tone(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "o tone");
		return TCL_ERROR;
	}
	struct entry *e_o = entry_of(interp, objv[1], "tuya_obj_t", 0);
	if (!e_o)
		return TCL_ERROR;
	tuya_obj_t *c_o = e_o->p;
	const char *c_tone = str_of(objv[2]);
	int rv = tuya_siren_set_tone(c_o, c_tone);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* ---- The Tuya cloud ---- */

/* tuya_cloud_new -- a client of the Tuya cloud's OpenAPI, a handle into *out */
static int
cmd_tuya_cloud_new(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "region key secret");
		return TCL_ERROR;
	}
	const char *c_region = str_of(objv[1]);
	const char *c_key = str_of(objv[2]);
	const char *c_secret = str_of(objv[3]);
	tuya_cloud_t *c_out = NULL;
	int rv = tuya_cloud_new(c_region, c_key, c_secret, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, name_of(interp, "tuya_cloud_t", c_out));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_cloud_free -- free the handle */
static int
cmd_tuya_cloud_free(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "c");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 1);
	if (!e_c)
		return TCL_ERROR;
	if (e_c->p)
		tuya_cloud_free(e_c->p);
	forget(interp, objv[1]);
	return TCL_OK;
}

/* tuya_cloud_use_https -- use the HTTPS transport of libseatuya_cloud */
static int
cmd_tuya_cloud_use_https(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "c");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	int rv = tuya_cloud_use_https(c_c);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cloud_call -- a signed call of the OpenAPI, the result as JSON into *out */
static int
cmd_tuya_cloud_call(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "c method path body");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_method = str_of(objv[2]);
	const char *c_path = str_of(objv[3]);
	const char *c_body = str_of(objv[4]);
	const char *c_out = NULL;
	int rv = tuya_cloud_call(c_c, c_method, c_path, c_body, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_cloud_device_info -- a fact of a device (local_key, name, ...) into *out */
static int
cmd_tuya_cloud_device_info(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "c device_id key");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_device_id = str_of(objv[2]);
	const char *c_key = str_of(objv[3]);
	const char *c_out = NULL;
	int rv = tuya_cloud_device_info(c_c, c_device_id, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_cloud_devices -- the devices of the account of a device: how many, or a negative code */
static int
cmd_tuya_cloud_devices(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c device_id");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_device_id = str_of(objv[2]);
	int rv = tuya_cloud_devices(c_c, c_device_id);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_cloud_device_at -- a fact of the I-th device listed by tuya_cloud_devices into *out */
static int
cmd_tuya_cloud_device_at(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 4) {
		Tcl_WrongNumArgs(interp, 1, objv, "c i key");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	int i_i;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_i) != TCL_OK)
		return TCL_ERROR;
	int c_i = (int)i_i;
	const char *c_key = str_of(objv[3]);
	const char *c_out = NULL;
	int rv = tuya_cloud_device_at(c_c, c_i, c_key, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_cloud_thing_model -- a device's thing model, as JSON text into *out */
static int
cmd_tuya_cloud_thing_model(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c device_id");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_device_id = str_of(objv[2]);
	const char *c_out = NULL;
	int rv = tuya_cloud_thing_model(c_c, c_device_id, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_thing2dev -- a thing model to the text of a .device file into *out */
static int
cmd_tuya_thing2dev(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 5) {
		Tcl_WrongNumArgs(interp, 1, objv, "c model_json product_id product_name");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_model_json = str_of(objv[2]);
	const char *c_product_id = str_of(objv[3]);
	const char *c_product_name = str_of(objv[4]);
	const char *c_out = NULL;
	int rv = tuya_thing2dev(c_c, c_model_json, c_product_id, c_product_name, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_cloud_error -- why the last call failed: the code, and the words into *out */
static int
cmd_tuya_cloud_error(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "c");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_out = NULL;
	int rv = tuya_cloud_error(c_c, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_report_make -- make the report of a device product, the text of its .device into *out */
static int
cmd_tuya_report_make(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c device_id");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_device_id = str_of(objv[2]);
	const char *c_out = NULL;
	int rv = tuya_report_make(c_c, c_device_id, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_report_install -- write the report made where tuya_model_load finds it, the path into *out */
static int
cmd_tuya_report_install(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "c");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_out = NULL;
	int rv = tuya_report_install(c_c, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* tuya_report_state -- the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
static int
cmd_tuya_report_state(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c product_id");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_product_id = str_of(objv[2]);
	int rv = tuya_report_state(c_c, c_product_id);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_report_answer -- record the user's answer (1 yes, 0 no) for the report last made */
static int
cmd_tuya_report_answer(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c yes");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	int i_yes;
	if (Tcl_GetIntFromObj(interp, objv[2], &i_yes) != TCL_OK)
		return TCL_ERROR;
	int c_yes = (int)i_yes;
	int rv = tuya_report_answer(c_c, c_yes);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_report_send -- send the kept report of a product after a yes */
static int
cmd_tuya_report_send(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c product_id");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_product_id = str_of(objv[2]);
	int rv = tuya_report_send(c_c, c_product_id);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_report_set_url -- the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
static int
cmd_tuya_report_set_url(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 3) {
		Tcl_WrongNumArgs(interp, 1, objv, "c url");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_url = str_of(objv[2]);
	int rv = tuya_report_set_url(c_c, c_url);
	Tcl_SetObjResult(interp, Tcl_NewIntObj((int)rv));
	return TCL_OK;
}

/* tuya_report_url -- the address reports go to, into *out (empty when there is none) */
static int
cmd_tuya_report_url(ClientData cd, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
	(void)cd;
	if (objc != 2) {
		Tcl_WrongNumArgs(interp, 1, objv, "c");
		return TCL_ERROR;
	}
	struct entry *e_c = entry_of(interp, objv[1], "tuya_cloud_t", 0);
	if (!e_c)
		return TCL_ERROR;
	tuya_cloud_t *c_c = e_c->p;
	const char *c_out = NULL;
	int rv = tuya_report_url(c_c, &c_out);
	Tcl_Obj *l = Tcl_NewListObj(0, NULL);
	Tcl_ListObjAppendElement(interp, l, Tcl_NewIntObj((int)rv));
	Tcl_ListObjAppendElement(interp, l, Tcl_NewStringObj(c_out ? c_out : "", -1));
	Tcl_SetObjResult(interp, l);
	return TCL_OK;
}

/* the interpreter is deleted: its handles are freed, then the table */
static void
table_free(ClientData cd, Tcl_Interp *interp)
{
	struct table *t = cd;
	Tcl_HashSearch s;
	Tcl_HashEntry *h;

	(void)interp;
	for (h = Tcl_FirstHashEntry(&t->names, &s); h; h = Tcl_NextHashEntry(&s)) {
		struct entry *e = Tcl_GetHashValue(h);
		if (e->p && strcmp(e->type, "tuya_device_t") == 0)
			tuya_free(e->p);
		if (e->p && strcmp(e->type, "tuya_conf_t") == 0)
			tuya_conf_free(e->p);
		if (e->p && strcmp(e->type, "tuya_obj_t") == 0)
			tuya_obj_free(e->p);
		if (e->p && strcmp(e->type, "tuya_cloud_t") == 0)
			tuya_cloud_free(e->p);
		if (e->cb)
			Tcl_DecrRefCount(e->cb);
		ckfree((char *)e);
	}
	Tcl_DeleteHashTable(&t->names);
	ckfree((char *)t);
}

/* load ./libseatuya_ffi.so Seatuya_ffi: the commands and constants */
int
Seatuya_ffi_Init(Tcl_Interp *interp)
{
	struct table *t;

	if (!Tcl_InitStubs(interp, "8.6", 0))
		return TCL_ERROR;
	t = (struct table *)ckalloc(sizeof *t);
	Tcl_InitHashTable(&t->names, TCL_STRING_KEYS);
	t->next = 0;
	Tcl_SetAssocData(interp, "seatuya_ffi", table_free, t);
	if (!Tcl_CreateNamespace(interp, "::seatuya_ffi", NULL, NULL))
		return TCL_ERROR;
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_version", cmd_tuya_version, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_abi_version", cmd_tuya_abi_version, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_OK", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_INVAL", NULL, Tcl_NewIntObj(-1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_NOMEM", NULL, Tcl_NewIntObj(-2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_STATE", NULL, Tcl_NewIntObj(-3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_RESOLVE", NULL, Tcl_NewIntObj(-4), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_CONNECT", NULL, Tcl_NewIntObj(-5), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_TIMEOUT", NULL, Tcl_NewIntObj(-6), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_IO", NULL, Tcl_NewIntObj(-7), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_PROTOCOL", NULL, Tcl_NewIntObj(-8), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_CRYPTO", NULL, Tcl_NewIntObj(-9), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_SESSION", NULL, Tcl_NewIntObj(-10), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_DEVICE", NULL, Tcl_NewIntObj(-11), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_NOSPACE", NULL, Tcl_NewIntObj(-12), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_AGAIN", NULL, Tcl_NewIntObj(-13), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_ERR_ABSENT", NULL, Tcl_NewIntObj(-14), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_errstr", cmd_tuya_errstr, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_UDP", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_AP_CONFIG", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_ACTIVE", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_BIND", NULL, Tcl_NewIntObj(3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_RENAME_GW", NULL, Tcl_NewIntObj(4), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_RENAME_DEVICE", NULL, Tcl_NewIntObj(5), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_UNBIND", NULL, Tcl_NewIntObj(6), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_CONTROL", NULL, Tcl_NewIntObj(7), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_STATUS", NULL, Tcl_NewIntObj(8), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_HEART_BEAT", NULL, Tcl_NewIntObj(9), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_DP_QUERY", NULL, Tcl_NewIntObj(10), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_QUERY_WIFI", NULL, Tcl_NewIntObj(11), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_TOKEN_BIND", NULL, Tcl_NewIntObj(12), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_CONTROL_NEW", NULL, Tcl_NewIntObj(13), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_ENABLE_WIFI", NULL, Tcl_NewIntObj(14), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_DP_QUERY_NEW", NULL, Tcl_NewIntObj(16), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_SCENE_EXECUTE", NULL, Tcl_NewIntObj(17), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_UPDATEDPS", NULL, Tcl_NewIntObj(18), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_UDP_NEW", NULL, Tcl_NewIntObj(19), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_AP_CONFIG_NEW", NULL, Tcl_NewIntObj(20), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_GET_LOCAL_TIME", NULL, Tcl_NewIntObj(28), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_WEATHER_OPEN", NULL, Tcl_NewIntObj(32), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_WEATHER_DATA", NULL, Tcl_NewIntObj(33), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_STATE_UPLOAD_SYN", NULL, Tcl_NewIntObj(34), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_STATE_UPLOAD_SYN_RECV", NULL, Tcl_NewIntObj(35), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_HEART_BEAT_STOP", NULL, Tcl_NewIntObj(37), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_STREAM_TRANS", NULL, Tcl_NewIntObj(38), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_GET_WIFI_STATUS", NULL, Tcl_NewIntObj(43), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_WIFI_CONNECT_TEST", NULL, Tcl_NewIntObj(44), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_GET_MAC", NULL, Tcl_NewIntObj(45), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_GET_IR_STATUS", NULL, Tcl_NewIntObj(46), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_IR_TX_RX_TEST", NULL, Tcl_NewIntObj(47), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_GW_ACTIVE", NULL, Tcl_NewIntObj(240), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_SUB_DEV_REQUEST", NULL, Tcl_NewIntObj(241), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_DELETE_SUB_DEV", NULL, Tcl_NewIntObj(242), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_REPORT_SUB_DEV", NULL, Tcl_NewIntObj(243), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_SCENE", NULL, Tcl_NewIntObj(244), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG", NULL, Tcl_NewIntObj(245), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_PUBLISH_APP_CONFIG", NULL, Tcl_NewIntObj(246), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_EXPORT_APP_CONFIG", NULL, Tcl_NewIntObj(247), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_PUBLISH_SCENE_PANEL", NULL, Tcl_NewIntObj(248), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_REMOVE_GW", NULL, Tcl_NewIntObj(249), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_CHECK_GW_UPDATE", NULL, Tcl_NewIntObj(250), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_GW_UPDATE", NULL, Tcl_NewIntObj(251), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_CMD_LAN_SET_GW_CHANNEL", NULL, Tcl_NewIntObj(252), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_PROTO_V31", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_PROTO_V33", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_PROTO_V34", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_PROTO_V35", NULL, Tcl_NewIntObj(3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SESSION_INVALID", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SESSION_STARTING", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SESSION_FINALIZING", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SESSION_ESTABLISHED", NULL, Tcl_NewIntObj(3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_NO_SUCH_HOST", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_NO_SOCK_AVAIL", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_FAILED", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_DISCONNECTED", NULL, Tcl_NewIntObj(3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_CONNECTING", NULL, Tcl_NewIntObj(4), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_CONNECTED", NULL, Tcl_NewIntObj(5), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_READY", NULL, Tcl_NewIntObj(6), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_SOCK_RECEIVING", NULL, Tcl_NewIntObj(7), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_DEFAULT_PORT", NULL, Tcl_NewIntObj(6668), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_DEFAULT_RETRY_LIMIT", NULL, Tcl_NewIntObj(5), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_DEFAULT_RETRY_DELAY_MS", NULL, Tcl_NewIntObj(100), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_protocol_parse", cmd_tuya_protocol_parse, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_protocol_name", cmd_tuya_protocol_name, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_new", cmd_tuya_new, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_open", cmd_tuya_open, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_free", cmd_tuya_free, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_protocol", cmd_tuya_set_protocol, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_overlay_apply", cmd_tuya_overlay_apply, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_credentials", cmd_tuya_set_credentials, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_device_id", cmd_tuya_device_id, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_local_key", cmd_tuya_local_key, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_host", cmd_tuya_host, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_protocol", cmd_tuya_protocol, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_session", cmd_tuya_session, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_socket", cmd_tuya_socket, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_errno", cmd_tuya_errno, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_connect", cmd_tuya_connect, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_connect_resume", cmd_tuya_connect_resume, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_disconnect", cmd_tuya_disconnect, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_reconnect", cmd_tuya_reconnect, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_fd", cmd_tuya_fd, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_DEFAULT_TIMEOUT_MS", NULL, Tcl_NewIntObj(1000), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_timeout", cmd_tuya_set_timeout, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_retry", cmd_tuya_set_retry, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_timeout", cmd_tuya_timeout, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_retry_limit", cmd_tuya_retry_limit, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_retry_delay", cmd_tuya_retry_delay, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_nonblocking", cmd_tuya_set_nonblocking, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_poll_dps", cmd_tuya_set_poll_dps, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_device22", cmd_tuya_set_device22, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_is_device22", cmd_tuya_is_device22, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_NONE", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_BOOL", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_INT", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_STR", NULL, Tcl_NewIntObj(3), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_JSON", NULL, Tcl_NewIntObj(4), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_VAL_NUMBER", NULL, Tcl_NewIntObj(5), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_refresh", cmd_tuya_refresh, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_ping", cmd_tuya_ping, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_count", cmd_tuya_dp_count, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_index", cmd_tuya_dp_index, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_id_at", cmd_tuya_dp_id_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_type_at", cmd_tuya_dp_type_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_int_at", cmd_tuya_dp_int_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dp_str_at", cmd_tuya_dp_str_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_status_json", cmd_tuya_status_json, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_begin", cmd_tuya_write_begin, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_bool", cmd_tuya_write_bool, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_int", cmd_tuya_write_int, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_str", cmd_tuya_write_str, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_number", cmd_tuya_write_number, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_commit", cmd_tuya_write_commit, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_write_abort", cmd_tuya_write_abort, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_bool", cmd_tuya_set_bool, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_int", cmd_tuya_set_int, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_str", cmd_tuya_set_str, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_number", cmd_tuya_set_number, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_MAX_FRAME", NULL, Tcl_NewIntObj(4096), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_frame_build", cmd_tuya_frame_build, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_frame_decode", cmd_tuya_frame_decode, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_send", cmd_tuya_send, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_recv", cmd_tuya_recv, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_recv_frame", cmd_tuya_recv_frame, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_readable", cmd_tuya_readable, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_writable", cmd_tuya_writable, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_trace", cmd_tuya_set_trace, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_connect_tcp", cmd_tuya_connect_tcp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_session_begin", cmd_tuya_session_begin, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_session_end", cmd_tuya_session_end, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_load", cmd_tuya_conf_load, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_load_tinytuya", cmd_tuya_conf_load_tinytuya, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_error", cmd_tuya_conf_error, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_get", cmd_tuya_conf_get, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_set", cmd_tuya_conf_set, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_conf_free", cmd_tuya_conf_free, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_count", cmd_tuya_model_count, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_at", cmd_tuya_model_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_for_product", cmd_tuya_model_for_product, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_info", cmd_tuya_model_info, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_load", cmd_tuya_model_load, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_model_error", cmd_tuya_model_error, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_model", cmd_tuya_set_model, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_match_model", cmd_tuya_match_model, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_device_model", cmd_tuya_device_model, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_entity_count", cmd_tuya_entity_count, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_entity_at", cmd_tuya_entity_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_entity_info", cmd_tuya_entity_info, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_count", cmd_tuya_prop_count, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_at", cmd_tuya_prop_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_info", cmd_tuya_prop_info, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_get", cmd_tuya_get, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set", cmd_tuya_set, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_set_preview", cmd_tuya_set_preview, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_entity_error", cmd_tuya_entity_error, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_has_value", cmd_tuya_prop_has_value, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_int", cmd_tuya_prop_int, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_float", cmd_tuya_prop_float, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_bool", cmd_tuya_prop_bool, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_set_int", cmd_tuya_prop_set_int, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_set_float", cmd_tuya_prop_set_float, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_prop_set_bool", cmd_tuya_prop_set_bool, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_open", cmd_tuya_obj_open, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_free", cmd_tuya_obj_free, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_role_dp", cmd_tuya_obj_role_dp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_has_role", cmd_tuya_obj_has_role, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_is", cmd_tuya_is, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_get_num", cmd_tuya_obj_get_num, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_obj_get_bool", cmd_tuya_obj_get_bool, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_switchable_on", cmd_tuya_switchable_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_switchable_off", cmd_tuya_switchable_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_switchable_toggle", cmd_tuya_switchable_toggle, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_switchable_is_on", cmd_tuya_switchable_is_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dimmable_set_percent", cmd_tuya_dimmable_set_percent, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_dimmable_get_percent", cmd_tuya_dimmable_get_percent, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_mode_set", cmd_tuya_mode_set, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_climate_set_temp", cmd_tuya_climate_set_temp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_climate_get_temp", cmd_tuya_climate_get_temp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_climate_set_mode", cmd_tuya_climate_set_mode, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_climate_set_preset", cmd_tuya_climate_set_preset, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_bulb_on", cmd_tuya_bulb_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_bulb_off", cmd_tuya_bulb_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_bulb_set_brightness", cmd_tuya_bulb_set_brightness, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_bulb_set_color_temp", cmd_tuya_bulb_set_color_temp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_outlet_on", cmd_tuya_outlet_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_outlet_off", cmd_tuya_outlet_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_outlet_power_w", cmd_tuya_outlet_power_w, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_outlet_energy_kwh", cmd_tuya_outlet_energy_kwh, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cover_open", cmd_tuya_cover_open, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cover_close", cmd_tuya_cover_close, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cover_stop", cmd_tuya_cover_stop, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cover_set_position", cmd_tuya_cover_set_position, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cover_get_position", cmd_tuya_cover_get_position, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_fan_on", cmd_tuya_fan_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_fan_off", cmd_tuya_fan_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_fan_set_speed", cmd_tuya_fan_set_speed, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_fan_set_preset", cmd_tuya_fan_set_preset, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_humidifier_on", cmd_tuya_humidifier_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_humidifier_off", cmd_tuya_humidifier_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_humidifier_set_target", cmd_tuya_humidifier_set_target, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_humidifier_set_mode", cmd_tuya_humidifier_set_mode, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_vacuum_start", cmd_tuya_vacuum_start, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_vacuum_stop", cmd_tuya_vacuum_stop, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_vacuum_return_to_base", cmd_tuya_vacuum_return_to_base, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_lock_unlock", cmd_tuya_lock_unlock, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_lock_is_locked", cmd_tuya_lock_is_locked, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_water_heater_on", cmd_tuya_water_heater_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_water_heater_off", cmd_tuya_water_heater_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_water_heater_set_temp", cmd_tuya_water_heater_set_temp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_water_heater_get_temp", cmd_tuya_water_heater_get_temp, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_valve_open", cmd_tuya_valve_open, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_valve_close", cmd_tuya_valve_close, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_siren_on", cmd_tuya_siren_on, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_siren_off", cmd_tuya_siren_off, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_siren_set_volume", cmd_tuya_siren_set_volume, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_siren_set_tone", cmd_tuya_siren_set_tone, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_new", cmd_tuya_cloud_new, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_free", cmd_tuya_cloud_free, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_use_https", cmd_tuya_cloud_use_https, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_call", cmd_tuya_cloud_call, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_device_info", cmd_tuya_cloud_device_info, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_devices", cmd_tuya_cloud_devices, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_device_at", cmd_tuya_cloud_device_at, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_thing_model", cmd_tuya_cloud_thing_model, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_thing2dev", cmd_tuya_thing2dev, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_cloud_error", cmd_tuya_cloud_error, NULL, NULL);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_REPORT_UNASKED", NULL, Tcl_NewIntObj(0), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_REPORT_DECLINED", NULL, Tcl_NewIntObj(1), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_REPORT_ACCEPTED", NULL, Tcl_NewIntObj(2), 0);
	Tcl_SetVar2Ex(interp, "::seatuya_ffi::TUYA_REPORT_SENT", NULL, Tcl_NewIntObj(3), 0);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_make", cmd_tuya_report_make, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_install", cmd_tuya_report_install, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_state", cmd_tuya_report_state, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_answer", cmd_tuya_report_answer, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_send", cmd_tuya_report_send, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_set_url", cmd_tuya_report_set_url, NULL, NULL);
	Tcl_CreateObjCommand(interp, "::seatuya_ffi::tuya_report_url", cmd_tuya_report_url, NULL, NULL);
	return Tcl_PkgProvide(interp, "seatuya_ffi", tuya_version());
}
