/*
 * seatuya_nif.c -- the raw layer of seatuya's Erlang binding (and so of
 * its Elixir binding): the NIF library of the module seatuya_nif.
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * seatuya_nif:NAME calls NAME of libseatuya (seatuya(3)).  A handle is
 * a resource with a mutex, held through every call on it; its free call
 * frees it, and the garbage collector frees one that was forgotten.
 * Every call runs on a dirty I/O scheduler.  A callback is a pid, sent a
 * message for each call of it.  Built with -fPIC -shared, the include
 * directory of erts (erl_nif.h) and -lseatuya.
 */
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <erl_nif.h>

#include <seatuya/seatuya.h>

/* a handle: the C pointer (NULL once freed), its free call, its
   mutex, the environment of the call that holds it, and the pid a
   callback is sent to while one is set */
struct res {
	void *p;
	void (*free)(void *);
	ErlNifMutex *mu;
	ErlNifEnv *env;
	ErlNifPid pid;
	int has_pid;
};

/* what a call allocated, freed when it returns */
struct scratch {
	void *p[8];
	int n;
};

/* P, kept to be freed; NULL when P is NULL or there is no room */
static void *
keep(struct scratch *s, void *p)
{
	if (!p)
		return NULL;
	if (s->n == (int)(sizeof s->p / sizeof *s->p)) {
		enif_free(p);
		return NULL;
	}
	s->p[s->n++] = p;
	return p;
}

static void
drop(struct scratch *s)
{
	while (s->n > 0)
		enif_free(s->p[--s->n]);
}

/* a string argument: a binary or an iolist, NULL for undefined or
   <<>>; 0 when it is neither or holds a NUL */
static int
str_of(ErlNifEnv *env, ERL_NIF_TERM t, struct scratch *s, const char **out)
{
	ErlNifBinary b;
	char *c;

	*out = NULL;
	if (enif_is_identical(t, enif_make_atom(env, "undefined")))
		return 1;
	if (!enif_inspect_iolist_as_binary(env, t, &b) || memchr(b.data, 0, b.size))
		return 0;
	if (b.size == 0)
		return 1;
	if (!(c = keep(s, enif_alloc(b.size + 1))))
		return 0;
	memcpy(c, b.data, b.size);
	c[b.size] = '\0';
	*out = c;
	return 1;
}

/* a string result: a binary, <<>> for NULL */
static ERL_NIF_TERM
str_term(ErlNifEnv *env, const char *c)
{
	ERL_NIF_TERM t;
	size_t n;

	n = c ? strlen(c) : 0;
	if (n)
		memcpy(enif_make_new_binary(env, n, &t), c, n);
	else
		enif_make_new_binary(env, 0, &t);
	return t;
}

/* N bytes at P as a binary (none for N < 1) */
static ERL_NIF_TERM
bin_term(ErlNifEnv *env, const unsigned char *p, int n)
{
	ERL_NIF_TERM t;
	unsigned char *d = enif_make_new_binary(env, n > 0 ? (size_t)n : 0, &t);

	if (n > 0 && p)
		memcpy(d, p, (size_t)n);
	return t;
}

/* a new resource for P of the type RT, freed by F; undefined for NULL */
static ERL_NIF_TERM
res_new(ErlNifEnv *env, ErlNifResourceType *rt, void *p, void (*f)(void *))
{
	struct res *r;
	ERL_NIF_TERM t;

	if (!p)
		return enif_make_atom(env, "undefined");
	if (!(r = enif_alloc_resource(rt, sizeof *r))) {
		f(p);
		return enif_raise_exception(env, enif_make_atom(env, "enomem"));
	}
	r->p = p;
	r->free = f;
	r->env = NULL;
	r->has_pid = 0;
	if (!(r->mu = enif_mutex_create("seatuya"))) {
		r->p = NULL;
		enif_release_resource(r);
		f(p);
		return enif_raise_exception(env, enif_make_atom(env, "enomem"));
	}
	t = enif_make_resource(env, r);
	enif_release_resource(r);
	return t;
}

/* the garbage collector frees a handle its program did not */
static void
res_dtor(ErlNifEnv *env, void *obj)
{
	struct res *r = obj;

	(void)env;
	if (r->p)
		r->free(r->p);
	r->p = NULL;
	if (r->mu)
		enif_mutex_destroy(r->mu);
}

/* a float, or an integer as one */
static int
double_of(ErlNifEnv *env, ERL_NIF_TERM t, double *out)
{
	ErlNifSInt64 i;

	if (enif_get_double(env, t, out))
		return 1;
	if (!enif_get_int64(env, t, &i))
		return 0;
	*out = (double)i;
	return 1;
}

/* a list of integers from 0 to 65535 as uint16_t values, and how many */
static int
array_of(ErlNifEnv *env, ERL_NIF_TERM t, struct scratch *s, uint16_t **out, int *count)
{
	unsigned n;
	ERL_NIF_TERM h;
	int i = 0, x;

	if (!enif_get_list_length(env, t, &n) || n > INT_MAX
	    || !(*out = keep(s, enif_alloc((n ? n : 1) * sizeof **out))))
		return 0;
	while (enif_get_list_cell(env, t, &h, &t)) {
		if (!enif_get_int(env, h, &x) || x < 0 || x > 65535)
			return 0;
		(*out)[i++] = (uint16_t)x;
	}
	*count = i;
	return 1;
}

/* a callback's pid: HAS 0 for undefined */
static int
pid_of(ErlNifEnv *env, ERL_NIF_TERM t, ErlNifPid *pid, int *has)
{
	*has = 0;
	if (enif_is_identical(t, enif_make_atom(env, "undefined")))
		return 1;
	if (!enif_get_local_pid(env, t, pid))
		return 0;
	*has = 1;
	return 1;
}

static ErlNifResourceType *rt_tuya_device_t;

static void
free_tuya_device_t(void *p)
{
	tuya_free(p);
}

static ErlNifResourceType *rt_tuya_conf_t;

static void
free_tuya_conf_t(void *p)
{
	tuya_conf_free(p);
}

static ErlNifResourceType *rt_tuya_obj_t;

static void
free_tuya_obj_t(void *p)
{
	tuya_obj_free(p);
}

static ErlNifResourceType *rt_tuya_cloud_t;

static void
free_tuya_cloud_t(void *p)
{
	tuya_cloud_free(p);
}

/* told of each frame sent or received: {tuya_trace_fn, Handle, Args...} to the pid,
   from within the call that holds the handle */
static void
trampoline_tuya_trace_fn(void *ctx, int tx, const unsigned char *buf, int len)
{
	struct res *r = ctx;
	ErlNifEnv *m;
	ERL_NIF_TERM v[4];

	if (!r || !r->has_pid || !r->env || !(m = enif_alloc_env()))
		return;
	v[0] = enif_make_atom(m, "tuya_trace_fn");
	v[1] = enif_make_resource(m, r);
	v[2] = enif_make_int(m, (int)tx);
	v[3] = bin_term(m, buf, len);
	enif_send(r->env, &r->pid, m, enif_make_tuple_from_array(m, v, 4));
	enif_free_env(m);
}

/* ---- Version ---- */

/* tuya_version -- the library's version, "0.2.0" */
static ERL_NIF_TERM
nif_tuya_version(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *rv;

	(void)argc;
	(void)argv;
	rv = tuya_version();
	result = str_term(env, rv);
	goto done;
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_abi_version -- the ABI generation, raised only when a symbol changes meaning or goes */
static ERL_NIF_TERM
nif_tuya_abi_version(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	int rv;

	(void)argc;
	(void)argv;
	rv = tuya_abi_version();
	result = enif_make_int(env, (int)rv);
	goto done;
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Status codes ---- */

/* tuya_errstr -- the words for a status code */
static ERL_NIF_TERM
nif_tuya_errstr(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	int i_err = 0;
	const char *rv;

	(void)argc;
	if (!enif_get_int(env, argv[0], &i_err))
		goto bad;
	rv = tuya_errstr((int)i_err);
	result = str_term(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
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
static ERL_NIF_TERM
nif_tuya_protocol_parse(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_s = NULL;
	enum tuya_protocol c_out = 0;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_s))
		goto bad;
	rv = tuya_protocol_parse(c_s, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = enif_make_int(env, (int)c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_protocol_name -- the name of a protocol version, "3.3", into *out */
static ERL_NIF_TERM
nif_tuya_protocol_name(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	int i_p = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_int(env, argv[0], &i_p))
		goto bad;
	rv = tuya_protocol_name((enum tuya_protocol)i_p, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Handles ---- */

/* tuya_new -- a new handle, not connected, into *out */
static ERL_NIF_TERM
nif_tuya_new(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	tuya_device_t *c_out = NULL;
	const char *c_version = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_version))
		goto bad;
	rv = tuya_new(&c_out, c_version);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_device_t, c_out, free_tuya_device_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_open -- a new handle into *out, its credentials set, connected and negotiated */
static ERL_NIF_TERM
nif_tuya_open(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	tuya_device_t *c_out = NULL;
	const char *c_device_id = NULL;
	const char *c_host = NULL;
	const char *c_local_key = NULL;
	const char *c_version = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_device_id))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_host))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_local_key))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_version))
		goto bad;
	rv = tuya_open(&c_out, c_device_id, c_host, c_local_key, c_version);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_device_t, c_out, free_tuya_device_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_free -- disconnect and free a handle */
static ERL_NIF_TERM
nif_tuya_free(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (locked->p)
		tuya_free(locked->p);
	locked->p = NULL;
	locked->has_pid = 0;
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_protocol -- change the protocol of a handle that is not connected */
static ERL_NIF_TERM
nif_tuya_set_protocol(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_version = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_version))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_protocol(c_dev, c_version);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_overlay_apply -- set a handle's protocol and device22 from what is known of the product */
static ERL_NIF_TERM
nif_tuya_overlay_apply(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_product_id = NULL;
	const char *c_config_stem = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_product_id))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_config_stem))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_overlay_apply(c_dev, c_product_id, c_config_stem);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_credentials -- set the device id and local key */
static ERL_NIF_TERM
nif_tuya_set_credentials(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_device_id = NULL;
	const char *c_local_key = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_device_id))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_local_key))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_credentials(c_dev, c_device_id, c_local_key);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_device_id -- the device id, into *out */
static ERL_NIF_TERM
nif_tuya_device_id(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_device_id(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_local_key -- the local key, into *out */
static ERL_NIF_TERM
nif_tuya_local_key(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_local_key(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_host -- the host it connects to, into *out */
static ERL_NIF_TERM
nif_tuya_host(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_host(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_protocol -- the protocol version */
static ERL_NIF_TERM
nif_tuya_protocol(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	enum tuya_protocol rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_protocol(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_session -- the state of the session */
static ERL_NIF_TERM
nif_tuya_session(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	enum tuya_session_state rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_session(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_socket -- the state of the socket */
static ERL_NIF_TERM
nif_tuya_socket(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	enum tuya_socket_state rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_socket(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_errno -- the status code of the handle's last failing call, TUYA_OK when it succeeded */
static ERL_NIF_TERM
nif_tuya_errno(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_errno(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Connection ---- */

/* tuya_connect -- connect to a host and port and negotiate the session */
static ERL_NIF_TERM
nif_tuya_connect(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_host = NULL;
	int i_port = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_host))
		goto bad;
	if (!enif_get_int(env, argv[2], &i_port))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_connect(c_dev, c_host, (int)i_port);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_connect_resume -- carry on a non-blocking connect */
static ERL_NIF_TERM
nif_tuya_connect_resume(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_connect_resume(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_disconnect -- close the connection */
static ERL_NIF_TERM
nif_tuya_disconnect(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	tuya_disconnect(c_dev);
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_reconnect -- reconnect to the same host, with a status code */
static ERL_NIF_TERM
nif_tuya_reconnect(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_reconnect(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_fd -- the socket, for an event loop; -1 when not connected */
static ERL_NIF_TERM
nif_tuya_fd(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	intptr_t rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_fd(c_dev);
	result = enif_make_int64(env, (ErlNifSInt64)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Timing and retry ---- */

/* tuya_set_timeout -- the deadline of a round trip, in milliseconds */
static ERL_NIF_TERM
nif_tuya_set_timeout(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_ms = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_ms))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_timeout(c_dev, (int)i_ms);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_retry -- how often, and how far apart, a failed exchange is retried */
static ERL_NIF_TERM
nif_tuya_set_retry(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_limit = 0;
	int i_delay_ms = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_limit))
		goto bad;
	if (!enif_get_int(env, argv[2], &i_delay_ms))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_retry(c_dev, (int)i_limit, (int)i_delay_ms);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_timeout -- the deadline of a round trip, in milliseconds */
static ERL_NIF_TERM
nif_tuya_timeout(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_timeout(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_retry_limit -- how often a failed exchange is retried */
static ERL_NIF_TERM
nif_tuya_retry_limit(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_retry_limit(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_retry_delay -- the milliseconds between retries */
static ERL_NIF_TERM
nif_tuya_retry_delay(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_retry_delay(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_nonblocking -- non-blocking mode on (1) or off (0) */
static ERL_NIF_TERM
nif_tuya_set_nonblocking(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_enable = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_enable))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_nonblocking(c_dev, (int)i_enable);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- device22 ---- */

/* tuya_set_poll_dps -- the data points a device22 status query asks for */
static ERL_NIF_TERM
nif_tuya_set_poll_dps(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	uint16_t *c_dps = NULL;
	int c_n = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!array_of(env, argv[1], &s, &c_dps, &c_n))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_poll_dps(c_dev, c_dps, c_n);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_device22 -- poll the data points named (device22 mode), or stop with NULL */
static ERL_NIF_TERM
nif_tuya_set_device22(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_null_dps_json = NULL;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_null_dps_json))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	tuya_set_device22(c_dev, c_null_dps_json);
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_is_device22 -- whether device22 mode is on */
static ERL_NIF_TERM
nif_tuya_is_device22(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	bool rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_is_device22(c_dev);
	result = enif_make_atom(env, rv ? "true" : "false");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Data points ---- */

/* tuya_refresh -- ask the device for its data points and keep them on the handle */
static ERL_NIF_TERM
nif_tuya_refresh(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_refresh(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_ping -- a heartbeat: whether the device answers */
static ERL_NIF_TERM
nif_tuya_ping(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_ping(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_count -- how many data points the handle holds */
static ERL_NIF_TERM
nif_tuya_dp_count(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_count(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_index -- the position of data point dp, or -1 */
static ERL_NIF_TERM
nif_tuya_dp_index(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_index(c_dev, (uint16_t)i_dp);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_id_at -- the id of the data point at position i */
static ERL_NIF_TERM
nif_tuya_dp_id_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_i = 0;
	uint16_t rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_id_at(c_dev, (int)i_i);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_type_at -- the kind of the value at position i, enum tuya_value_type */
static ERL_NIF_TERM
nif_tuya_dp_type_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_i = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_type_at(c_dev, (int)i_i);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_int_at -- the value at position i, a bool or int */
static ERL_NIF_TERM
nif_tuya_dp_int_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_i = 0;
	int32_t rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_int_at(c_dev, (int)i_i);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dp_str_at -- the value at position i as text, into *out */
static ERL_NIF_TERM
nif_tuya_dp_str_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_i = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_dp_str_at(c_dev, (int)i_i, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_status_json -- the data points as the device sent them, JSON, into *out */
static ERL_NIF_TERM
nif_tuya_status_json(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_status_json(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Writing data points ---- */

/* tuya_write_begin -- open a batch of writes */
static ERL_NIF_TERM
nif_tuya_write_begin(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_begin(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_bool -- add a bool (0 or 1) to the batch */
static ERL_NIF_TERM
nif_tuya_write_bool(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!enif_get_int(env, argv[2], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_bool(c_dev, (uint16_t)i_dp, (int)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_int -- add an integer to the batch */
static ERL_NIF_TERM
nif_tuya_write_int(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!enif_get_int(env, argv[2], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_int(c_dev, (uint16_t)i_dp, (int32_t)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_str -- add a string to the batch */
static ERL_NIF_TERM
nif_tuya_write_str(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	const char *c_value = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!str_of(env, argv[2], &s, &c_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_str(c_dev, (uint16_t)i_dp, c_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_number -- add a number, given as text, to the batch */
static ERL_NIF_TERM
nif_tuya_write_number(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	const char *c_text = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!str_of(env, argv[2], &s, &c_text))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_number(c_dev, (uint16_t)i_dp, c_text);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_commit -- send the batch in one frame and keep the answer */
static ERL_NIF_TERM
nif_tuya_write_commit(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_write_commit(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_write_abort -- drop the batch */
static ERL_NIF_TERM
nif_tuya_write_abort(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	tuya_write_abort(c_dev);
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_bool -- write one bool (0 or 1) */
static ERL_NIF_TERM
nif_tuya_set_bool(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!enif_get_int(env, argv[2], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_bool(c_dev, (uint16_t)i_dp, (int)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_int -- write one integer */
static ERL_NIF_TERM
nif_tuya_set_int(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!enif_get_int(env, argv[2], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_int(c_dev, (uint16_t)i_dp, (int32_t)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_str -- write one string */
static ERL_NIF_TERM
nif_tuya_set_str(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	const char *c_value = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!str_of(env, argv[2], &s, &c_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_str(c_dev, (uint16_t)i_dp, c_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_number -- write one number, given as text */
static ERL_NIF_TERM
nif_tuya_set_number(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_dp = 0;
	const char *c_text = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_dp) || i_dp < 0 || i_dp > 65535)
		goto bad;
	if (!str_of(env, argv[2], &s, &c_text))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_number(c_dev, (uint16_t)i_dp, c_text);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Raw frames ---- */

/* tuya_frame_build -- an encrypted frame for a command, into the caller's buffer */
static ERL_NIF_TERM
nif_tuya_frame_build(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_cmd = 0;
	const char *c_payload = NULL;
	unsigned char *c_out = NULL;
	int c_cap = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_cmd))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_payload))
		goto bad;
	if (!enif_get_int(env, argv[3], &c_cap) || c_cap < 0
	    || !(c_out = keep(&s, enif_alloc((size_t)(c_cap > 0 ? c_cap : 1)))))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_frame_build(c_dev, (enum tuya_command)i_cmd, c_payload, c_out, c_cap);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = bin_term(env, c_out, rv);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_frame_decode -- decrypt a received frame and keep its data points */
static ERL_NIF_TERM
nif_tuya_frame_decode(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	ErlNifBinary b_in;
	const unsigned char *c_in;
	int c_len = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_inspect_iolist_as_binary(env, argv[1], &b_in) || b_in.size > INT_MAX)
		goto bad;
	c_in = b_in.data;
	c_len = (int)b_in.size;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_frame_decode(c_dev, c_in, c_len);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_send -- send bytes as they are */
static ERL_NIF_TERM
nif_tuya_send(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	ErlNifBinary b_buf;
	const unsigned char *c_buf;
	int c_len = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_inspect_iolist_as_binary(env, argv[1], &b_buf) || b_buf.size > INT_MAX)
		goto bad;
	c_buf = b_buf.data;
	c_len = (int)b_buf.size;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_send(c_dev, c_buf, c_len);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_recv -- receive what bytes there are */
static ERL_NIF_TERM
nif_tuya_recv(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	unsigned char *c_buf = NULL;
	int c_cap = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &c_cap) || c_cap < 0
	    || !(c_buf = keep(&s, enif_alloc((size_t)(c_cap > 0 ? c_cap : 1)))))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_recv(c_dev, c_buf, c_cap);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = bin_term(env, c_buf, rv);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_recv_frame -- receive one whole frame */
static ERL_NIF_TERM
nif_tuya_recv_frame(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	unsigned char *c_buf = NULL;
	int c_cap = 0;
	int i_minsize = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &c_cap) || c_cap < 0
	    || !(c_buf = keep(&s, enif_alloc((size_t)(c_cap > 0 ? c_cap : 1)))))
		goto bad;
	if (!enif_get_int(env, argv[2], &i_minsize))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_recv_frame(c_dev, c_buf, c_cap, (int)i_minsize);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = bin_term(env, c_buf, rv);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_readable -- 1 when a receive would not wait */
static ERL_NIF_TERM
nif_tuya_readable(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_readable(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_writable -- 1 when a send would not wait */
static ERL_NIF_TERM
nif_tuya_writable(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_writable(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_trace -- a function told of every frame, for debugging */
static ERL_NIF_TERM
nif_tuya_set_trace(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	ErlNifPid pid_cb;
	int has_cb = 0;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!pid_of(env, argv[1], &pid_cb, &has_cb))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	locked->pid = pid_cb;
	locked->has_pid = has_cb;
	tuya_set_trace(c_dev, has_cb ? trampoline_tuya_trace_fn : NULL, has_cb ? (void *)locked : NULL);
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- The handshake, step by step ---- */

/* tuya_connect_tcp -- connect to a host and port without the handshake */
static ERL_NIF_TERM
nif_tuya_connect_tcp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_host = NULL;
	int i_port = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_host))
		goto bad;
	if (!enif_get_int(env, argv[2], &i_port))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_connect_tcp(c_dev, c_host, (int)i_port);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_session_begin -- send the handshake's opening frame */
static ERL_NIF_TERM
nif_tuya_session_begin(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_session_begin(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_session_end -- check the device's answer and send the closing frame */
static ERL_NIF_TERM
nif_tuya_session_end(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	ErlNifBinary b_in;
	const unsigned char *c_in;
	int c_len = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_inspect_iolist_as_binary(env, argv[1], &b_in) || b_in.size > INT_MAX)
		goto bad;
	c_in = b_in.data;
	c_len = (int)b_in.size;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_session_end(c_dev, c_in, c_len);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Configuration files ---- */

/* tuya_conf_load -- read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
static ERL_NIF_TERM
nif_tuya_conf_load(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_path = NULL;
	tuya_conf_t *c_out = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_path))
		goto bad;
	rv = tuya_conf_load(c_path, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_conf_t, c_out, free_tuya_conf_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_conf_load_tinytuya -- read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
static ERL_NIF_TERM
nif_tuya_conf_load_tinytuya(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_path = NULL;
	tuya_conf_t *c_out = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_path))
		goto bad;
	rv = tuya_conf_load_tinytuya(c_path, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_conf_t, c_out, free_tuya_conf_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_conf_error -- why the file was not read: the code, and the words into *out */
static ERL_NIF_TERM
nif_tuya_conf_error(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_conf;
	tuya_conf_t *c_conf = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_conf_t, (void **)&r_conf))
		goto bad;
	enif_mutex_lock(r_conf->mu);
	locked = r_conf;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_conf = locked->p;
	rv = tuya_conf_error(c_conf, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_conf_get -- the value of KEY in [TABLE], into *out */
static ERL_NIF_TERM
nif_tuya_conf_get(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_conf;
	tuya_conf_t *c_conf = NULL;
	const char *c_table = NULL;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_conf_t, (void **)&r_conf))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_table))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_key))
		goto bad;
	enif_mutex_lock(r_conf->mu);
	locked = r_conf;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_conf = locked->p;
	rv = tuya_conf_get(c_conf, c_table, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_conf_set -- write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
static ERL_NIF_TERM
nif_tuya_conf_set(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_path = NULL;
	const char *c_table = NULL;
	const char *c_key = NULL;
	const char *c_value = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_path))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_table))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_key))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_value))
		goto bad;
	rv = tuya_conf_set(c_path, c_table, c_key, c_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_conf_free -- free the handle */
static ERL_NIF_TERM
nif_tuya_conf_free(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_conf;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_conf_t, (void **)&r_conf))
		goto bad;
	enif_mutex_lock(r_conf->mu);
	locked = r_conf;
	locked->env = env;
	if (locked->p)
		tuya_conf_free(locked->p);
	locked->p = NULL;
	locked->has_pid = 0;
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Models and entities ---- */

/* tuya_model_count -- how many models there are */
static ERL_NIF_TERM
nif_tuya_model_count(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	int rv;

	(void)argc;
	(void)argv;
	rv = tuya_model_count();
	result = enif_make_int(env, (int)rv);
	goto done;
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_model_at -- the stem of the Ith model (0 up, in the order of the stems), into *out */
static ERL_NIF_TERM
nif_tuya_model_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	int i_i = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_int(env, argv[0], &i_i))
		goto bad;
	rv = tuya_model_at((int)i_i, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_model_for_product -- the stem of the Ith model that lists the product id (run-time models first), into *out */
static ERL_NIF_TERM
nif_tuya_model_for_product(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_product_id = NULL;
	int i_i = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_product_id))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	rv = tuya_model_for_product(c_product_id, (int)i_i, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_model_info -- a fact about the model of STEM, into *out */
static ERL_NIF_TERM
nif_tuya_model_info(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_stem = NULL;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_stem))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_key))
		goto bad;
	rv = tuya_model_info(c_stem, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_model_load -- load the models of a .device file, or of every one in a directory, over those held: how many */
static ERL_NIF_TERM
nif_tuya_model_load(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_path = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_path))
		goto bad;
	rv = tuya_model_load(c_path);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_model_error -- what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
static ERL_NIF_TERM
nif_tuya_model_error(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	(void)argv;
	rv = tuya_model_error(&c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_model -- set a device's model, by stem or product id */
static ERL_NIF_TERM
nif_tuya_set_model(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_stem_or_product = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_stem_or_product))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_model(c_dev, c_stem_or_product);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_match_model -- the stem of the model a product id would get on this device, into *out */
static ERL_NIF_TERM
nif_tuya_match_model(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_product_id = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_product_id))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_match_model(c_dev, c_product_id, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_device_model -- the stem of a device's model, into *out */
static ERL_NIF_TERM
nif_tuya_device_model(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_device_model(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_entity_count -- how many entities a device's model has */
static ERL_NIF_TERM
nif_tuya_entity_count(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_entity_count(c_dev);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_entity_at -- the key of the Ith entity, into *out */
static ERL_NIF_TERM
nif_tuya_entity_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	int i_i = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_entity_at(c_dev, (int)i_i, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_entity_info -- a fact about an entity, into *out */
static ERL_NIF_TERM
nif_tuya_entity_info(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_key))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_entity_info(c_dev, c_ent, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_count -- how many properties an entity has */
static ERL_NIF_TERM
nif_tuya_prop_count(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_count(c_dev, c_ent);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_at -- the name of the Ith property of an entity, into *out */
static ERL_NIF_TERM
nif_tuya_prop_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	int i_i = 0;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!enif_get_int(env, argv[2], &i_i))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_at(c_dev, c_ent, (int)i_i, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_info -- a fact about a property, into *out */
static ERL_NIF_TERM
nif_tuya_prop_info(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_key))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_info(c_dev, c_ent, c_prop, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_get -- the value of a property, into *out */
static ERL_NIF_TERM
nif_tuya_get(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_get(c_dev, c_ent, c_prop, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set -- set a property to a value, by the rules of the model */
static ERL_NIF_TERM
nif_tuya_set(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	const char *c_value = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set(c_dev, c_ent, c_prop, c_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_set_preview -- the ID=JSON lines tuya_set would write, into *out; writes nothing */
static ERL_NIF_TERM
nif_tuya_set_preview(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	const char *c_value = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_set_preview(c_dev, c_ent, c_prop, c_value, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_entity_error -- why the last entity call failed, into *out */
static ERL_NIF_TERM
nif_tuya_entity_error(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_entity_error(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_has_value -- TUYA_OK when a property has a value now */
static ERL_NIF_TERM
nif_tuya_prop_has_value(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_has_value(c_dev, c_ent, c_prop);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_int -- a property's value as an int (0 when it has none) */
static ERL_NIF_TERM
nif_tuya_prop_int(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	int32_t rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_int(c_dev, c_ent, c_prop);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_float -- a property's value as a double (0 when it has none) */
static ERL_NIF_TERM
nif_tuya_prop_float(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_float(c_dev, c_ent, c_prop);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_bool -- a property's value as 0 or 1 (0 when it has none) */
static ERL_NIF_TERM
nif_tuya_prop_bool(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_bool(c_dev, c_ent, c_prop);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_set_int -- set a property to an int, by the rules of the model */
static ERL_NIF_TERM
nif_tuya_prop_set_int(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!enif_get_int(env, argv[3], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_set_int(c_dev, c_ent, c_prop, (int32_t)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_set_float -- set a property to a double, by the rules of the model */
static ERL_NIF_TERM
nif_tuya_prop_set_float(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	double c_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!double_of(env, argv[3], &c_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_set_float(c_dev, c_ent, c_prop, c_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_prop_set_bool -- set a property to 0 or 1, by the rules of the model */
static ERL_NIF_TERM
nif_tuya_prop_set_bool(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	const char *c_ent = NULL;
	const char *c_prop = NULL;
	int i_value = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_ent))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_prop))
		goto bad;
	if (!enif_get_int(env, argv[3], &i_value))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_prop_set_bool(c_dev, c_ent, c_prop, (int)i_value);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- Device classes ---- */

/* tuya_obj_open -- an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
static ERL_NIF_TERM
nif_tuya_obj_open(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_dev;
	tuya_device_t *c_dev = NULL;
	tuya_obj_t *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_device_t, (void **)&r_dev))
		goto bad;
	enif_mutex_lock(r_dev->mu);
	locked = r_dev;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_dev = locked->p;
	rv = tuya_obj_open(c_dev, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_obj_t, c_out, free_tuya_obj_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_obj_free -- free the handle */
static ERL_NIF_TERM
nif_tuya_obj_free(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (locked->p)
		tuya_obj_free(locked->p);
	locked->p = NULL;
	locked->has_pid = 0;
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_obj_role_dp -- obj role dp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_obj_role_dp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_role = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_role))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_obj_role_dp(c_o, c_role);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_obj_has_role -- obj has role (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_obj_has_role(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_role = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_role))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_obj_has_role(c_o, c_role);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_is -- is (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_is(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_stem = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_stem))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_is(c_o, c_stem);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_obj_get_num -- obj get num (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_obj_get_num(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_role = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_role))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_obj_get_num(c_o, c_role);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_obj_get_bool -- obj get bool (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_obj_get_bool(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_role = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_role))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_obj_get_bool(c_o, c_role);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_switchable_on -- switchable on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_switchable_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_switchable_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_switchable_off -- switchable off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_switchable_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_switchable_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_switchable_toggle -- switchable toggle (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_switchable_toggle(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_switchable_toggle(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_switchable_is_on -- switchable is on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_switchable_is_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_switchable_is_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dimmable_set_percent -- dimmable set percent (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_dimmable_set_percent(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_dimmable_set_percent(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_dimmable_get_percent -- dimmable get percent (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_dimmable_get_percent(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_dimmable_get_percent(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_mode_set -- mode set (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_mode_set(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_role = NULL;
	const char *c_mode = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_role))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_mode))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_mode_set(c_o, c_role, c_mode);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_climate_set_temp -- climate set temp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_climate_set_temp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double c_celsius = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!double_of(env, argv[1], &c_celsius))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_climate_set_temp(c_o, c_celsius);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_climate_get_temp -- climate get temp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_climate_get_temp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_climate_get_temp(c_o);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_climate_set_mode -- climate set mode (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_climate_set_mode(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_mode = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_mode))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_climate_set_mode(c_o, c_mode);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_climate_set_preset -- climate set preset (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_climate_set_preset(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_preset = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_preset))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_climate_set_preset(c_o, c_preset);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_bulb_on -- bulb on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_bulb_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_bulb_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_bulb_off -- bulb off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_bulb_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_bulb_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_bulb_set_brightness -- bulb set brightness (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_bulb_set_brightness(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_bulb_set_brightness(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_bulb_set_color_temp -- bulb set color temp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_bulb_set_color_temp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_bulb_set_color_temp(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_outlet_on -- outlet on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_outlet_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_outlet_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_outlet_off -- outlet off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_outlet_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_outlet_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_outlet_power_w -- outlet power w (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_outlet_power_w(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_outlet_power_w(c_o);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_outlet_energy_kwh -- outlet energy kwh (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_outlet_energy_kwh(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_outlet_energy_kwh(c_o);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cover_open -- cover open (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_cover_open(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_cover_open(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cover_close -- cover close (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_cover_close(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_cover_close(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cover_stop -- cover stop (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_cover_stop(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_cover_stop(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cover_set_position -- cover set position (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_cover_set_position(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_cover_set_position(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cover_get_position -- cover get position (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_cover_get_position(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_cover_get_position(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_fan_on -- fan on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_fan_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_fan_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_fan_off -- fan off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_fan_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_fan_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_fan_set_speed -- fan set speed (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_fan_set_speed(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_fan_set_speed(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_fan_set_preset -- fan set preset (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_fan_set_preset(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_preset = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_preset))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_fan_set_preset(c_o, c_preset);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_humidifier_on -- humidifier on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_humidifier_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_humidifier_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_humidifier_off -- humidifier off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_humidifier_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_humidifier_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_humidifier_set_target -- humidifier set target (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_humidifier_set_target(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_rh = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_rh))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_humidifier_set_target(c_o, (int)i_rh);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_humidifier_set_mode -- humidifier set mode (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_humidifier_set_mode(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_mode = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_mode))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_humidifier_set_mode(c_o, c_mode);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_vacuum_start -- vacuum start (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_vacuum_start(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_vacuum_start(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_vacuum_stop -- vacuum stop (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_vacuum_stop(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_vacuum_stop(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_vacuum_return_to_base -- vacuum return to base (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_vacuum_return_to_base(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_vacuum_return_to_base(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_lock_unlock -- lock unlock (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_lock_unlock(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_lock_unlock(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_lock_is_locked -- lock is locked (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_lock_is_locked(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_lock_is_locked(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_water_heater_on -- water heater on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_water_heater_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_water_heater_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_water_heater_off -- water heater off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_water_heater_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_water_heater_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_water_heater_set_temp -- water heater set temp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_water_heater_set_temp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double c_celsius = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!double_of(env, argv[1], &c_celsius))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_water_heater_set_temp(c_o, c_celsius);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_water_heater_get_temp -- water heater get temp (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_water_heater_get_temp(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	double rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_water_heater_get_temp(c_o);
	result = enif_make_double(env, rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_valve_open -- valve open (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_valve_open(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_valve_open(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_valve_close -- valve close (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_valve_close(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_valve_close(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_siren_on -- siren on (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_siren_on(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_siren_on(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_siren_off -- siren off (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_siren_off(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_siren_off(c_o);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_siren_set_volume -- siren set volume (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_siren_set_volume(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	int i_pct = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_pct))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_siren_set_volume(c_o, (int)i_pct);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_siren_set_tone -- siren set tone (seatuya_class(3)) */
static ERL_NIF_TERM
nif_tuya_siren_set_tone(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_o;
	tuya_obj_t *c_o = NULL;
	const char *c_tone = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_obj_t, (void **)&r_o))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_tone))
		goto bad;
	enif_mutex_lock(r_o->mu);
	locked = r_o;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_o = locked->p;
	rv = tuya_siren_set_tone(c_o, c_tone);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* ---- The Tuya cloud ---- */

/* tuya_cloud_new -- a client of the Tuya cloud's OpenAPI, a handle into *out */
static ERL_NIF_TERM
nif_tuya_cloud_new(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	const char *c_region = NULL;
	const char *c_key = NULL;
	const char *c_secret = NULL;
	tuya_cloud_t *c_out = NULL;
	int rv;

	(void)argc;
	if (!str_of(env, argv[0], &s, &c_region))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_key))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_secret))
		goto bad;
	rv = tuya_cloud_new(c_region, c_key, c_secret, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = res_new(env, rt_tuya_cloud_t, c_out, free_tuya_cloud_t);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_free -- free the handle */
static ERL_NIF_TERM
nif_tuya_cloud_free(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (locked->p)
		tuya_cloud_free(locked->p);
	locked->p = NULL;
	locked->has_pid = 0;
	result = enif_make_atom(env, "ok");
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_use_https -- use the HTTPS transport of libseatuya_cloud */
static ERL_NIF_TERM
nif_tuya_cloud_use_https(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_use_https(c_c);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_call -- a signed call of the OpenAPI, the result as JSON into *out */
static ERL_NIF_TERM
nif_tuya_cloud_call(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_method = NULL;
	const char *c_path = NULL;
	const char *c_body = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_method))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_path))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_body))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_call(c_c, c_method, c_path, c_body, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_device_info -- a fact of a device (local_key, name, ...) into *out */
static ERL_NIF_TERM
nif_tuya_cloud_device_info(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_device_id = NULL;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_device_id))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_key))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_device_info(c_c, c_device_id, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_devices -- the devices of the account of a device: how many, or a negative code */
static ERL_NIF_TERM
nif_tuya_cloud_devices(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_device_id = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_device_id))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_devices(c_c, c_device_id);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_device_at -- a fact of the I-th device listed by tuya_cloud_devices into *out */
static ERL_NIF_TERM
nif_tuya_cloud_device_at(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	int i_i = 0;
	const char *c_key = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_i))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_key))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_device_at(c_c, (int)i_i, c_key, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_thing_model -- a device's thing model, as JSON text into *out */
static ERL_NIF_TERM
nif_tuya_cloud_thing_model(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_device_id = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_device_id))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_thing_model(c_c, c_device_id, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_thing2dev -- a thing model to the text of a .device file into *out */
static ERL_NIF_TERM
nif_tuya_thing2dev(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_model_json = NULL;
	const char *c_product_id = NULL;
	const char *c_product_name = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_model_json))
		goto bad;
	if (!str_of(env, argv[2], &s, &c_product_id))
		goto bad;
	if (!str_of(env, argv[3], &s, &c_product_name))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_thing2dev(c_c, c_model_json, c_product_id, c_product_name, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_cloud_error -- why the last call failed: the code, and the words into *out */
static ERL_NIF_TERM
nif_tuya_cloud_error(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_cloud_error(c_c, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_make -- make the report of a device product, the text of its .device into *out */
static ERL_NIF_TERM
nif_tuya_report_make(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_device_id = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_device_id))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_make(c_c, c_device_id, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_install -- write the report made where tuya_model_load finds it, the path into *out */
static ERL_NIF_TERM
nif_tuya_report_install(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_install(c_c, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_state -- the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
static ERL_NIF_TERM
nif_tuya_report_state(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_product_id = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_product_id))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_state(c_c, c_product_id);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_answer -- record the user's answer (1 yes, 0 no) for the report last made */
static ERL_NIF_TERM
nif_tuya_report_answer(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	int i_yes = 0;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!enif_get_int(env, argv[1], &i_yes))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_answer(c_c, (int)i_yes);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_send -- send the kept report of a product after a yes */
static ERL_NIF_TERM
nif_tuya_report_send(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_product_id = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_product_id))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_send(c_c, c_product_id);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_set_url -- the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
static ERL_NIF_TERM
nif_tuya_report_set_url(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_url = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	if (!str_of(env, argv[1], &s, &c_url))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_set_url(c_c, c_url);
	result = enif_make_int(env, (int)rv);
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

/* tuya_report_url -- the address reports go to, into *out (empty when there is none) */
static ERL_NIF_TERM
nif_tuya_report_url(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])
{
	struct scratch s = { 0 };
	struct res *locked = NULL;
	ERL_NIF_TERM result;
	struct res *r_c;
	tuya_cloud_t *c_c = NULL;
	const char *c_out = NULL;
	int rv;

	(void)argc;
	if (!enif_get_resource(env, argv[0], rt_tuya_cloud_t, (void **)&r_c))
		goto bad;
	enif_mutex_lock(r_c->mu);
	locked = r_c;
	locked->env = env;
	if (!locked->p) {
		result = enif_raise_exception(env, enif_make_atom(env, "closed"));
		goto done;
	}
	c_c = locked->p;
	rv = tuya_report_url(c_c, &c_out);
	{
		ERL_NIF_TERM v[2];
		v[0] = enif_make_int(env, (int)rv);
		v[1] = str_term(env, c_out);
		result = enif_make_tuple_from_array(env, v, 2);
	}
	goto done;
bad:
	result = enif_make_badarg(env);
done:
	if (locked) {
		locked->env = NULL;
		enif_mutex_unlock(locked->mu);
	}
	drop(&s);
	return result;
}

static ErlNifFunc funcs[] = {
	{ "tuya_version", 0, nif_tuya_version, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_abi_version", 0, nif_tuya_abi_version, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_errstr", 1, nif_tuya_errstr, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_protocol_parse", 1, nif_tuya_protocol_parse, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_protocol_name", 1, nif_tuya_protocol_name, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_new", 1, nif_tuya_new, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_open", 4, nif_tuya_open, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_free", 1, nif_tuya_free, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_protocol", 2, nif_tuya_set_protocol, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_overlay_apply", 3, nif_tuya_overlay_apply, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_credentials", 3, nif_tuya_set_credentials, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_device_id", 1, nif_tuya_device_id, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_local_key", 1, nif_tuya_local_key, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_host", 1, nif_tuya_host, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_protocol", 1, nif_tuya_protocol, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_session", 1, nif_tuya_session, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_socket", 1, nif_tuya_socket, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_errno", 1, nif_tuya_errno, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_connect", 3, nif_tuya_connect, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_connect_resume", 1, nif_tuya_connect_resume, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_disconnect", 1, nif_tuya_disconnect, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_reconnect", 1, nif_tuya_reconnect, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_fd", 1, nif_tuya_fd, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_timeout", 2, nif_tuya_set_timeout, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_retry", 3, nif_tuya_set_retry, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_timeout", 1, nif_tuya_timeout, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_retry_limit", 1, nif_tuya_retry_limit, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_retry_delay", 1, nif_tuya_retry_delay, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_nonblocking", 2, nif_tuya_set_nonblocking, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_poll_dps", 2, nif_tuya_set_poll_dps, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_device22", 2, nif_tuya_set_device22, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_is_device22", 1, nif_tuya_is_device22, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_refresh", 1, nif_tuya_refresh, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_ping", 1, nif_tuya_ping, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_count", 1, nif_tuya_dp_count, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_index", 2, nif_tuya_dp_index, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_id_at", 2, nif_tuya_dp_id_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_type_at", 2, nif_tuya_dp_type_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_int_at", 2, nif_tuya_dp_int_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dp_str_at", 2, nif_tuya_dp_str_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_status_json", 1, nif_tuya_status_json, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_begin", 1, nif_tuya_write_begin, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_bool", 3, nif_tuya_write_bool, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_int", 3, nif_tuya_write_int, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_str", 3, nif_tuya_write_str, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_number", 3, nif_tuya_write_number, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_commit", 1, nif_tuya_write_commit, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_write_abort", 1, nif_tuya_write_abort, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_bool", 3, nif_tuya_set_bool, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_int", 3, nif_tuya_set_int, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_str", 3, nif_tuya_set_str, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_number", 3, nif_tuya_set_number, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_frame_build", 4, nif_tuya_frame_build, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_frame_decode", 2, nif_tuya_frame_decode, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_send", 2, nif_tuya_send, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_recv", 2, nif_tuya_recv, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_recv_frame", 3, nif_tuya_recv_frame, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_readable", 1, nif_tuya_readable, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_writable", 1, nif_tuya_writable, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_trace", 2, nif_tuya_set_trace, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_connect_tcp", 3, nif_tuya_connect_tcp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_session_begin", 1, nif_tuya_session_begin, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_session_end", 2, nif_tuya_session_end, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_load", 1, nif_tuya_conf_load, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_load_tinytuya", 1, nif_tuya_conf_load_tinytuya, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_error", 1, nif_tuya_conf_error, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_get", 3, nif_tuya_conf_get, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_set", 4, nif_tuya_conf_set, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_conf_free", 1, nif_tuya_conf_free, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_count", 0, nif_tuya_model_count, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_at", 1, nif_tuya_model_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_for_product", 2, nif_tuya_model_for_product, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_info", 2, nif_tuya_model_info, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_load", 1, nif_tuya_model_load, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_model_error", 0, nif_tuya_model_error, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_model", 2, nif_tuya_set_model, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_match_model", 2, nif_tuya_match_model, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_device_model", 1, nif_tuya_device_model, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_entity_count", 1, nif_tuya_entity_count, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_entity_at", 2, nif_tuya_entity_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_entity_info", 3, nif_tuya_entity_info, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_count", 2, nif_tuya_prop_count, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_at", 3, nif_tuya_prop_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_info", 4, nif_tuya_prop_info, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_get", 3, nif_tuya_get, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set", 4, nif_tuya_set, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_set_preview", 4, nif_tuya_set_preview, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_entity_error", 1, nif_tuya_entity_error, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_has_value", 3, nif_tuya_prop_has_value, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_int", 3, nif_tuya_prop_int, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_float", 3, nif_tuya_prop_float, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_bool", 3, nif_tuya_prop_bool, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_set_int", 4, nif_tuya_prop_set_int, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_set_float", 4, nif_tuya_prop_set_float, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_prop_set_bool", 4, nif_tuya_prop_set_bool, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_open", 1, nif_tuya_obj_open, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_free", 1, nif_tuya_obj_free, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_role_dp", 2, nif_tuya_obj_role_dp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_has_role", 2, nif_tuya_obj_has_role, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_is", 2, nif_tuya_is, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_get_num", 2, nif_tuya_obj_get_num, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_obj_get_bool", 2, nif_tuya_obj_get_bool, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_switchable_on", 1, nif_tuya_switchable_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_switchable_off", 1, nif_tuya_switchable_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_switchable_toggle", 1, nif_tuya_switchable_toggle, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_switchable_is_on", 1, nif_tuya_switchable_is_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dimmable_set_percent", 2, nif_tuya_dimmable_set_percent, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_dimmable_get_percent", 1, nif_tuya_dimmable_get_percent, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_mode_set", 3, nif_tuya_mode_set, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_climate_set_temp", 2, nif_tuya_climate_set_temp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_climate_get_temp", 1, nif_tuya_climate_get_temp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_climate_set_mode", 2, nif_tuya_climate_set_mode, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_climate_set_preset", 2, nif_tuya_climate_set_preset, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_bulb_on", 1, nif_tuya_bulb_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_bulb_off", 1, nif_tuya_bulb_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_bulb_set_brightness", 2, nif_tuya_bulb_set_brightness, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_bulb_set_color_temp", 2, nif_tuya_bulb_set_color_temp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_outlet_on", 1, nif_tuya_outlet_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_outlet_off", 1, nif_tuya_outlet_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_outlet_power_w", 1, nif_tuya_outlet_power_w, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_outlet_energy_kwh", 1, nif_tuya_outlet_energy_kwh, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cover_open", 1, nif_tuya_cover_open, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cover_close", 1, nif_tuya_cover_close, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cover_stop", 1, nif_tuya_cover_stop, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cover_set_position", 2, nif_tuya_cover_set_position, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cover_get_position", 1, nif_tuya_cover_get_position, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_fan_on", 1, nif_tuya_fan_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_fan_off", 1, nif_tuya_fan_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_fan_set_speed", 2, nif_tuya_fan_set_speed, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_fan_set_preset", 2, nif_tuya_fan_set_preset, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_humidifier_on", 1, nif_tuya_humidifier_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_humidifier_off", 1, nif_tuya_humidifier_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_humidifier_set_target", 2, nif_tuya_humidifier_set_target, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_humidifier_set_mode", 2, nif_tuya_humidifier_set_mode, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_vacuum_start", 1, nif_tuya_vacuum_start, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_vacuum_stop", 1, nif_tuya_vacuum_stop, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_vacuum_return_to_base", 1, nif_tuya_vacuum_return_to_base, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_lock_unlock", 1, nif_tuya_lock_unlock, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_lock_is_locked", 1, nif_tuya_lock_is_locked, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_water_heater_on", 1, nif_tuya_water_heater_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_water_heater_off", 1, nif_tuya_water_heater_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_water_heater_set_temp", 2, nif_tuya_water_heater_set_temp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_water_heater_get_temp", 1, nif_tuya_water_heater_get_temp, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_valve_open", 1, nif_tuya_valve_open, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_valve_close", 1, nif_tuya_valve_close, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_siren_on", 1, nif_tuya_siren_on, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_siren_off", 1, nif_tuya_siren_off, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_siren_set_volume", 2, nif_tuya_siren_set_volume, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_siren_set_tone", 2, nif_tuya_siren_set_tone, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_new", 3, nif_tuya_cloud_new, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_free", 1, nif_tuya_cloud_free, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_use_https", 1, nif_tuya_cloud_use_https, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_call", 4, nif_tuya_cloud_call, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_device_info", 3, nif_tuya_cloud_device_info, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_devices", 2, nif_tuya_cloud_devices, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_device_at", 3, nif_tuya_cloud_device_at, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_thing_model", 2, nif_tuya_cloud_thing_model, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_thing2dev", 4, nif_tuya_thing2dev, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_cloud_error", 1, nif_tuya_cloud_error, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_make", 2, nif_tuya_report_make, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_install", 1, nif_tuya_report_install, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_state", 2, nif_tuya_report_state, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_answer", 2, nif_tuya_report_answer, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_send", 2, nif_tuya_report_send, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_set_url", 2, nif_tuya_report_set_url, ERL_NIF_DIRTY_JOB_IO_BOUND },
	{ "tuya_report_url", 1, nif_tuya_report_url, ERL_NIF_DIRTY_JOB_IO_BOUND },
};

/* the resource types, made when the library is loaded */
static int
load(ErlNifEnv *env, void **priv, ERL_NIF_TERM info)
{
	(void)priv;
	(void)info;
	if (!(rt_tuya_device_t = enif_open_resource_type(env, NULL, "tuya_device_t", res_dtor,
	    ERL_NIF_RT_CREATE, NULL)))
		return 1;
	if (!(rt_tuya_conf_t = enif_open_resource_type(env, NULL, "tuya_conf_t", res_dtor,
	    ERL_NIF_RT_CREATE, NULL)))
		return 1;
	if (!(rt_tuya_obj_t = enif_open_resource_type(env, NULL, "tuya_obj_t", res_dtor,
	    ERL_NIF_RT_CREATE, NULL)))
		return 1;
	if (!(rt_tuya_cloud_t = enif_open_resource_type(env, NULL, "tuya_cloud_t", res_dtor,
	    ERL_NIF_RT_CREATE, NULL)))
		return 1;
	return 0;
}

ERL_NIF_INIT(seatuya_nif, funcs, load, NULL, NULL, NULL)
