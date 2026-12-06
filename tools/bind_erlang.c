/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_erlang.c -- genapi's writers of the raw layer of the Erlang
 * binding, which Elixir uses as it is:
 *
 *   "erlnif"  bindings/erlang/c_src/seatuya_nif.c, the NIF library;
 *   "erlang"  bindings/erlang/src/seatuya_nif.erl, its module: a stub
 *             for each call, and a function for each constant
 *             (seatuya_nif:tuya_err_timeout());
 *   "erlhrl"  bindings/erlang/include/seatuya.hrl, the constants as
 *             macros (?TUYA_ERR_TIMEOUT), for patterns and guards.
 *
 * seatuya_nif:NAME calls NAME of libseatuya with the arguments converted
 * as every writer converts them: out arguments come back after the
 * result in a tuple; bytes and a filled buffer are binaries, the buffer
 * given by its size; an array is a list of integers.  A string argument
 * is a binary (an iolist will do), and undefined or <<>> passes NULL; a
 * string result is a binary, or undefined for NULL where the call may
 * return one.  A bool is true or false; a call without a result returns
 * ok.  A handle is a resource: its free call frees it and any other use
 * after that raises error:closed; one its program forgot is freed by the
 * garbage collector.  Each handle has a mutex, held through every call
 * on it, so processes may share it.  Every call runs on a dirty I/O
 * scheduler, since many wait on the network.  A callback is a pid (or
 * undefined for none), sent {CALLBACK_NAME, Handle, Args...} for each
 * call of it, bytes as a binary.  Copyright (c) 2026 David Walther.  ISC
 * licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "erlang: %s: no conversion for \"%s\"", name, type);
	return -1;
}

static const struct api_item *
callback_of(const struct api *a, const char *t)
{
	for (size_t i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the typedef T names with STARS stars after it ("const " allowed), or NULL */
static const struct api_item *
handle_of(const struct api *a, const char *t, const char *stars)
{
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;

	for (size_t i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n;
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0 && s[n] == ' ' && strcmp(s + n + 1, stars) == 0)
			return it;
	}
	return NULL;
}

/* the call that frees a handle of typedef H: NAME_free with H * alone, or NULL */
static const char *
free_of(const struct api *a, const struct api_item *h)
{
	for (size_t i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n;
		if (it->kind != API_CALL || it->nargs != 1)
			continue;
		n = strlen(it->name);
		if (n < 5 || strcmp(it->name + n - 5, "_free") != 0)
			continue;
		if (handle_of(a, it->args[0].type, "*") == h)
			return it->name;
	}
	return NULL;
}

static int
is_free(const struct api *a, const struct api_item *it)
{
	const struct api_item *h;

	if (it->nargs != 1 || !(h = handle_of(a, it->args[0].type, "*")))
		return 0;
	return free_of(a, h) == it->name;
}

static int
integral(const char *t)
{
	return strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'));
}

/* an argument the function does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

static size_t
arity(const struct api_item *it)
{
	size_t n = 0;
	for (size_t i = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			n++;
	return n;
}

/* the C type T, then a space unless it ends in a star */
static void
ctype(struct out *o, const char *t)
{
	putv(o, t, t[strlen(t) - 1] == '*' ? "" : " ", NULL);
}

/* the term for the C value EXPR, the result of IT */
static int
term_of(struct out *o, const struct api *a, const struct api_item *it, const char *expr)
{
	const char *t = it->returns;
	const struct api_item *h;

	if (it->result == API_RESULT_NEW && (h = handle_of(a, t, "*")))
		putv(o, "res_new(env, rt_", h->name, ", ", expr, ", free_", h->name, ")", NULL);
	else if (strcmp(t, "const char *") == 0)
		putv(o, "str_term(env, ", expr, ", ", it->null ? "1" : "0", ")", NULL);
	else if (strcmp(t, "bool") == 0)
		putv(o, "enif_make_atom(env, ", expr, " ? \"true\" : \"false\")", NULL);
	else if (strcmp(t, "intptr_t") == 0)
		putv(o, "enif_make_int64(env, (ErlNifSInt64)", expr, ")", NULL);
	else if (integral(t))
		putv(o, "enif_make_int(env, (int)", expr, ")", NULL);
	else
		return -1;
	return 0;
}

static int
nif(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, k;
	size_t nouts = 0;
	int none = it->result == API_RESULT_NONE;
	const char *t = it->returns, *cbarg = NULL, *hres = NULL;
	char idx[16];

	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			nouts++;

	putv(o, "\n/* ", it->name, " -- ", it->summary ? it->summary : "", " */\n"
	    "static ERL_NIF_TERM\nnif_", it->name, "(ErlNifEnv *env, int argc, const ERL_NIF_TERM argv[])\n"
	    "{\n\tstruct scratch s = { 0 };\n\tstruct res *locked = NULL;\n\tERL_NIF_TERM result;\n", NULL);

	/* the declarations */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type, *nm = ar->name;
		const struct api_item *h;

		if (bind_is(ar, "ctx"))
			continue;
		if (bind_is(ar, "out")) {
			if (strcmp(ty, "const char **") == 0)
				putv(o, "\tconst char *c_", nm, " = NULL;\n", NULL);
			else if ((h = handle_of(a, ty, "**")))
				putv(o, "\t", h->name, " *c_", nm, " = NULL;\n", NULL);
			else if (strncmp(ty, "enum ", 5) == 0 && strchr(ty, '*')) {
				put(o, "\t", 1);
				put(o, ty, (size_t)(strchr(ty, '*') - ty));
				putv(o, "c_", nm, " = 0;\n", NULL);
			} else
				return fail(err, errlen, it->name, ty);
		} else if (bind_is(ar, "buffer"))
			putv(o, "\tunsigned char *c_", nm, " = NULL;\n", NULL);
		else if (bind_is(ar, "len") || bind_is(ar, "count") || bind_is(ar, "cap"))
			putv(o, "\tint c_", nm, " = 0;\n", NULL);
		else if (bind_is(ar, "bytes"))
			putv(o, "\tErlNifBinary b_", nm, ";\n\tconst unsigned char *c_", nm, ";\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "\tuint16_t *c_", nm, " = NULL;\n", NULL);
		else if ((h = handle_of(a, ty, "*"))) {
			putv(o, "\tstruct res *r_", nm, ";\n", NULL);
			if (!is_free(a, it))
				putv(o, "\t", h->name, " *c_", nm, " = NULL;\n", NULL);
		}
		else if (callback_of(a, ty))
			putv(o, "\tErlNifPid pid_", nm, ";\n\tint has_", nm, " = 0;\n", NULL);
		else if (strcmp(ty, "const char *") == 0)
			putv(o, "\tconst char *c_", nm, " = NULL;\n", NULL);
		else if (strcmp(ty, "bool") == 0)
			putv(o, "\tbool c_", nm, " = false;\n", NULL);
		else if (strcmp(ty, "double") == 0)
			putv(o, "\tdouble c_", nm, " = 0;\n", NULL);
		else if (integral(ty))
			putv(o, "\tint i_", nm, " = 0;\n", NULL);
		else
			return fail(err, errlen, it->name, ty);
	}
	if (!none)
		putv(o, "\t", NULL), ctype(o, t), puts_(o, "rv;\n");
	puts_(o, arity(it) ? "\n\t(void)argc;\n" : "\n\t(void)argc;\n\t(void)argv;\n");

	/* the arguments, converted */
	for (i = 0, k = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type, *nm = ar->name;
		const struct api_item *h;

		if (skipped(ar))
			continue;
		snprintf(idx, sizeof idx, "%zu", k++);
		if (bind_is(ar, "cap"))
			putv(o, "\tif (!enif_get_int(env, argv[", idx, "], &c_", nm, ") || c_", nm, " < 0\n"
			    "\t    || !(c_", it->args[i - 1].name, " = keep(&s, enif_alloc((size_t)(c_", nm,
			    " > 0 ? c_", nm, " : 1)))))\n\t\tgoto bad;\n", NULL);
		else if (bind_is(ar, "bytes"))
			putv(o, "\tif (!enif_inspect_iolist_as_binary(env, argv[", idx, "], &b_", nm, ") || b_", nm,
			    ".size > INT_MAX)\n\t\tgoto bad;\n"
			    "\tc_", nm, " = b_", nm, ".data;\n"
			    "\tc_", it->args[i + 1].name, " = (int)b_", nm, ".size;\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "\tif (!array_of(env, argv[", idx, "], &s, &c_", nm, ", &c_", it->args[i + 1].name,
			    "))\n\t\tgoto bad;\n", NULL);
		else if ((h = handle_of(a, ty, "*"))) {
			putv(o, "\tif (!enif_get_resource(env, argv[", idx, "], rt_", h->name, ", (void **)&r_", nm,
			    "))\n\t\tgoto bad;\n", NULL);
			if (!hres)
				hres = nm;
		} else if (callback_of(a, ty)) {
			cbarg = nm;
			putv(o, "\tif (!pid_of(env, argv[", idx, "], &pid_", nm, ", &has_", nm, "))\n\t\tgoto bad;\n",
			    NULL);
		} else if (strcmp(ty, "const char *") == 0)
			putv(o, "\tif (!str_of(env, argv[", idx, "], &s, &c_", nm, "))\n\t\tgoto bad;\n", NULL);
		else if (strcmp(ty, "bool") == 0)
			putv(o, "\tif (!bool_of(env, argv[", idx, "], &c_", nm, "))\n\t\tgoto bad;\n", NULL);
		else if (strcmp(ty, "double") == 0)
			putv(o, "\tif (!double_of(env, argv[", idx, "], &c_", nm, "))\n\t\tgoto bad;\n", NULL);
		else if (strcmp(ty, "uint16_t") == 0)
			putv(o, "\tif (!enif_get_int(env, argv[", idx, "], &i_", nm, ") || i_", nm, " < 0 || i_", nm,
			    " > 65535)\n\t\tgoto bad;\n", NULL);
		else if (integral(ty))
			putv(o, "\tif (!enif_get_int(env, argv[", idx, "], &i_", nm, "))\n\t\tgoto bad;\n", NULL);
		else
			return fail(err, errlen, it->name, ty);
	}

	/* the handle, locked */
	if (hres) {
		const struct api_item *h = handle_of(a, it->args[0].type, "*");
		if (!h || strcmp(it->args[0].name, hres) != 0)
			return fail(err, errlen, it->name, "a handle that is not the first argument");
		putv(o, "\tenif_mutex_lock(r_", hres, "->mu);\n\tlocked = r_", hres, ";\n"
		    "\tlocked->env = env;\n", NULL);
		if (is_free(a, it)) {
			putv(o, "\tif (locked->p)\n\t\t", it->name, "(locked->p);\n"
			    "\tlocked->p = NULL;\n\tlocked->has_pid = 0;\n"
			    "\tresult = enif_make_atom(env, \"ok\");\n\tgoto done;\n", NULL);
			goto tail;
		}
		putv(o, "\tif (!locked->p) {\n\t\tresult = enif_raise_exception(env, enif_make_atom(env, \"closed\"));\n"
		    "\t\tgoto done;\n\t}\n\tc_", hres, " = locked->p;\n", NULL);
	}
	if (cbarg)
		putv(o, "\tlocked->pid = pid_", cbarg, ";\n\tlocked->has_pid = has_", cbarg, ";\n", NULL);

	/* the call */
	if (none)
		puts_(o, "\t");
	else
		puts_(o, "\trv = ");
	putv(o, it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *cb;
		puts_(o, i ? ", " : "");
		if (bind_is(ar, "out"))
			putv(o, "&c_", ar->name, NULL);
		else if (bind_is(ar, "ctx"))
			putv(o, cbarg ? "has_" : "", cbarg ? cbarg : "NULL", cbarg ? " ? (void *)locked : NULL" : "",
			    NULL);
		else if ((cb = callback_of(a, ar->type)))
			putv(o, "has_", ar->name, " ? trampoline_", cb->name, " : NULL", NULL);
		else if (integral(ar->type) && !bind_is(ar, "len") && !bind_is(ar, "count") && !bind_is(ar, "cap"))
			putv(o, "(", ar->type, ")i_", ar->name, NULL);
		else
			putv(o, "c_", ar->name, NULL);
	}
	puts_(o, ");\n");

	/* the result */
	if (nouts == 0) {
		if (none)
			puts_(o, "\tresult = enif_make_atom(env, \"ok\");\n");
		else {
			puts_(o, "\tresult = ");
			if (term_of(o, a, it, "rv") != 0)
				return fail(err, errlen, it->name, t);
			puts_(o, ";\n");
		}
	} else {
		size_t n = 0;
		puts_(o, "\t{\n\t\tERL_NIF_TERM v[");
		putd(o, (long)(nouts + !none));
		puts_(o, "];\n");
		if (!none) {
			puts_(o, "\t\tv[0] = ");
			if (term_of(o, a, it, "rv") != 0)
				return fail(err, errlen, it->name, t);
			puts_(o, ";\n");
			n++;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const struct api_item *h;
			if (!bind_is(ar, "out") && !bind_is(ar, "buffer"))
				continue;
			snprintf(idx, sizeof idx, "%zu", n++);
			if (bind_is(ar, "buffer"))
				putv(o, "\t\tv[", idx, "] = bin_term(env, c_", ar->name, ", rv);\n", NULL);
			else if (strcmp(ar->type, "const char **") == 0)
				putv(o, "\t\tv[", idx, "] = str_term(env, c_", ar->name, ", 0);\n", NULL);
			else if ((h = handle_of(a, ar->type, "**")))
				putv(o, "\t\tv[", idx, "] = res_new(env, rt_", h->name, ", c_", ar->name, ", free_", h->name,
				    ");\n", NULL);
			else
				putv(o, "\t\tv[", idx, "] = enif_make_int(env, (int)c_", ar->name, ");\n", NULL);
		}
		puts_(o, "\t\tresult = enif_make_tuple_from_array(env, v, ");
		putd(o, (long)n);
		puts_(o, ");\n\t}\n");
	}
	puts_(o, "\tgoto done;\n");
tail:
	if (arity(it))
		puts_(o, "bad:\n\tresult = enif_make_badarg(env);\n");
	puts_(o, "done:\n"
	    "\tif (locked) {\n\t\tlocked->env = NULL;\n\t\tenif_mutex_unlock(locked->mu);\n\t}\n"
	    "\tdrop(&s);\n\treturn result;\n}\n");
	return 0;
}

int
bind_erlnif(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/*\n"
	    " * seatuya_nif.c -- the raw layer of seatuya's Erlang binding (and so of\n"
	    " * its Elixir binding): the NIF library of the module seatuya_nif.\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * seatuya_nif:NAME calls NAME of libseatuya (seatuya(3)).  A handle is\n"
	    " * a resource with a mutex, held through every call on it; its free call\n"
	    " * frees it, and the garbage collector frees one that was forgotten.\n"
	    " * Every call runs on a dirty I/O scheduler.  A callback is a pid, sent a\n"
	    " * message for each call of it.  Built with -fPIC -shared, the include\n"
	    " * directory of erts (erl_nif.h) and -lseatuya.\n"
	    " */\n"
	    "#include <limits.h>\n"
	    "#include <stdbool.h>\n"
	    "#include <stdint.h>\n"
	    "#include <string.h>\n"
	    "\n"
	    "#include <erl_nif.h>\n"
	    "\n"
	    "#include <seatuya/seatuya.h>\n"
	    "\n"
	    "/* a handle: the C pointer (NULL once freed), its free call, its\n"
	    "   mutex, the environment of the call that holds it, and the pid a\n"
	    "   callback is sent to while one is set */\n"
	    "struct res {\n"
	    "\tvoid *p;\n"
	    "\tvoid (*free)(void *);\n"
	    "\tErlNifMutex *mu;\n"
	    "\tErlNifEnv *env;\n"
	    "\tErlNifPid pid;\n"
	    "\tint has_pid;\n"
	    "};\n"
	    "\n"
	    "/* what a call allocated, freed when it returns */\n"
	    "struct scratch {\n"
	    "\tvoid *p[8];\n"
	    "\tint n;\n"
	    "};\n"
	    "\n"
	    "/* P, kept to be freed; NULL when P is NULL or there is no room */\n"
	    "static void *\n"
	    "keep(struct scratch *s, void *p)\n"
	    "{\n"
	    "\tif (!p)\n"
	    "\t\treturn NULL;\n"
	    "\tif (s->n == (int)(sizeof s->p / sizeof *s->p)) {\n"
	    "\t\tenif_free(p);\n"
	    "\t\treturn NULL;\n"
	    "\t}\n"
	    "\ts->p[s->n++] = p;\n"
	    "\treturn p;\n"
	    "}\n"
	    "\n"
	    "static void\n"
	    "drop(struct scratch *s)\n"
	    "{\n"
	    "\twhile (s->n > 0)\n"
	    "\t\tenif_free(s->p[--s->n]);\n"
	    "}\n"
	    "\n"
	    "/* a string argument: a binary or an iolist, NULL for undefined or\n"
	    "   <<>>; 0 when it is neither or holds a NUL */\n"
	    "static int\n"
	    "str_of(ErlNifEnv *env, ERL_NIF_TERM t, struct scratch *s, const char **out)\n"
	    "{\n"
	    "\tErlNifBinary b;\n"
	    "\tchar *c;\n"
	    "\n"
	    "\t*out = NULL;\n"
	    "\tif (enif_is_identical(t, enif_make_atom(env, \"undefined\")))\n"
	    "\t\treturn 1;\n"
	    "\tif (!enif_inspect_iolist_as_binary(env, t, &b) || memchr(b.data, 0, b.size))\n"
	    "\t\treturn 0;\n"
	    "\tif (b.size == 0)\n"
	    "\t\treturn 1;\n"
	    "\tif (!(c = keep(s, enif_alloc(b.size + 1))))\n"
	    "\t\treturn 0;\n"
	    "\tmemcpy(c, b.data, b.size);\n"
	    "\tc[b.size] = '\\0';\n"
	    "\t*out = c;\n"
	    "\treturn 1;\n"
	    "}\n"
	    "\n"
	    "/* a string result: a binary; undefined for NULL when NULLABLE, else <<>> */\n"
	    "static ERL_NIF_TERM\n"
	    "str_term(ErlNifEnv *env, const char *c, int nullable)\n"
	    "{\n"
	    "\tERL_NIF_TERM t;\n"
	    "\tsize_t n;\n"
	    "\n"
	    "\tif (!c && nullable)\n"
	    "\t\treturn enif_make_atom(env, \"undefined\");\n"
	    "\tn = c ? strlen(c) : 0;\n"
	    "\tif (n)\n"
	    "\t\tmemcpy(enif_make_new_binary(env, n, &t), c, n);\n"
	    "\telse\n"
	    "\t\tenif_make_new_binary(env, 0, &t);\n"
	    "\treturn t;\n"
	    "}\n"
	    "\n"
	    "/* N bytes at P as a binary (none for N < 1) */\n"
	    "static ERL_NIF_TERM\n"
	    "bin_term(ErlNifEnv *env, const unsigned char *p, int n)\n"
	    "{\n"
	    "\tERL_NIF_TERM t;\n"
	    "\tunsigned char *d = enif_make_new_binary(env, n > 0 ? (size_t)n : 0, &t);\n"
	    "\n"
	    "\tif (n > 0 && p)\n"
	    "\t\tmemcpy(d, p, (size_t)n);\n"
	    "\treturn t;\n"
	    "}\n"
	    "\n"
	    "/* a new resource for P of the type RT, freed by F; undefined for NULL */\n"
	    "static ERL_NIF_TERM\n"
	    "res_new(ErlNifEnv *env, ErlNifResourceType *rt, void *p, void (*f)(void *))\n"
	    "{\n"
	    "\tstruct res *r;\n"
	    "\tERL_NIF_TERM t;\n"
	    "\n"
	    "\tif (!p)\n"
	    "\t\treturn enif_make_atom(env, \"undefined\");\n"
	    "\tif (!(r = enif_alloc_resource(rt, sizeof *r))) {\n"
	    "\t\tf(p);\n"
	    "\t\treturn enif_raise_exception(env, enif_make_atom(env, \"enomem\"));\n"
	    "\t}\n"
	    "\tr->p = p;\n"
	    "\tr->free = f;\n"
	    "\tr->env = NULL;\n"
	    "\tr->has_pid = 0;\n"
	    "\tif (!(r->mu = enif_mutex_create(\"seatuya\"))) {\n"
	    "\t\tr->p = NULL;\n"
	    "\t\tenif_release_resource(r);\n"
	    "\t\tf(p);\n"
	    "\t\treturn enif_raise_exception(env, enif_make_atom(env, \"enomem\"));\n"
	    "\t}\n"
	    "\tt = enif_make_resource(env, r);\n"
	    "\tenif_release_resource(r);\n"
	    "\treturn t;\n"
	    "}\n"
	    "\n"
	    "/* the garbage collector frees a handle its program did not */\n"
	    "static void\n"
	    "res_dtor(ErlNifEnv *env, void *obj)\n"
	    "{\n"
	    "\tstruct res *r = obj;\n"
	    "\n"
	    "\t(void)env;\n"
	    "\tif (r->p)\n"
	    "\t\tr->free(r->p);\n"
	    "\tr->p = NULL;\n"
	    "\tif (r->mu)\n"
	    "\t\tenif_mutex_destroy(r->mu);\n"
	    "}\n",
	    NULL);
	if (bind_has_type(a, "bool"))
		puts_(o,
		    "\n"
		    "static int\n"
		    "bool_of(ErlNifEnv *env, ERL_NIF_TERM t, bool *out)\n"
		    "{\n"
		    "\tif (enif_is_identical(t, enif_make_atom(env, \"true\")))\n"
		    "\t\t*out = true;\n"
		    "\telse if (enif_is_identical(t, enif_make_atom(env, \"false\")))\n"
		    "\t\t*out = false;\n"
		    "\telse\n"
		    "\t\treturn 0;\n"
		    "\treturn 1;\n"
		    "}\n");
	if (bind_has_type(a, "double"))
		puts_(o,
		    "\n"
		    "/* a float, or an integer as one */\n"
		    "static int\n"
		    "double_of(ErlNifEnv *env, ERL_NIF_TERM t, double *out)\n"
		    "{\n"
		    "\tErlNifSInt64 i;\n"
		    "\n"
		    "\tif (enif_get_double(env, t, out))\n"
		    "\t\treturn 1;\n"
		    "\tif (!enif_get_int64(env, t, &i))\n"
		    "\t\treturn 0;\n"
		    "\t*out = (double)i;\n"
		    "\treturn 1;\n"
		    "}\n");
	if (bind_has_role(a, "array"))
		puts_(o,
		    "\n"
		    "/* a list of integers from 0 to 65535 as uint16_t values, and how many */\n"
		    "static int\n"
		    "array_of(ErlNifEnv *env, ERL_NIF_TERM t, struct scratch *s, uint16_t **out, int *count)\n"
		    "{\n"
		    "\tunsigned n;\n"
		    "\tERL_NIF_TERM h;\n"
		    "\tint i = 0, x;\n"
		    "\n"
		    "\tif (!enif_get_list_length(env, t, &n) || n > INT_MAX\n"
		    "\t    || !(*out = keep(s, enif_alloc((n ? n : 1) * sizeof **out))))\n"
		    "\t\treturn 0;\n"
		    "\twhile (enif_get_list_cell(env, t, &h, &t)) {\n"
		    "\t\tif (!enif_get_int(env, h, &x) || x < 0 || x > 65535)\n"
		    "\t\t\treturn 0;\n"
		    "\t\t(*out)[i++] = (uint16_t)x;\n"
		    "\t}\n"
		    "\t*count = i;\n"
		    "\treturn 1;\n"
		    "}\n");
	if (bind_has_role(a, "ctx"))
		puts_(o,
		    "\n"
		    "/* a callback's pid: HAS 0 for undefined */\n"
		    "static int\n"
		    "pid_of(ErlNifEnv *env, ERL_NIF_TERM t, ErlNifPid *pid, int *has)\n"
		    "{\n"
		    "\t*has = 0;\n"
		    "\tif (enif_is_identical(t, enif_make_atom(env, \"undefined\")))\n"
		    "\t\treturn 1;\n"
		    "\tif (!enif_get_local_pid(env, t, pid))\n"
		    "\t\treturn 0;\n"
		    "\t*has = 1;\n"
		    "\treturn 1;\n"
		    "}\n");

	/* each handle type: its resource type and its free call */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *h = &a->items[i];
		const char *f;
		if (h->kind != API_TYPEDEF)
			continue;
		if (!(f = free_of(a, h)))
			return fail(err, errlen, h->name, "a handle without a free call");
		putv(o, "\nstatic ErlNifResourceType *rt_", h->name, ";\n\n"
		    "static void\nfree_", h->name, "(void *p)\n{\n\t", f, "(p);\n}\n", NULL);
	}

	/* a trampoline for each callback */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		const char *ctx = NULL;
		size_t n = 2;
		char num[16];
		if (cb->kind != API_CALLBACK)
			continue;
		if (strcmp(cb->returns, "void") != 0)
			return fail(err, errlen, cb->name, cb->returns);
		for (j = 0; j < cb->nargs; j++) {
			if (bind_is(&cb->args[j], "ctx"))
				ctx = cb->args[j].name;
			else if (!bind_is(&cb->args[j], "len"))
				n++;
		}
		if (!ctx)
			return fail(err, errlen, cb->name, "a callback without ctx");
		snprintf(num, sizeof num, "%zu", n);
		putv(o, "\n/* ", cb->summary ? cb->summary : cb->name, ": {", cb->name,
		    ", Handle, Args...} to the pid,\n   from within the call that holds the handle */\n"
		    "static void\ntrampoline_", cb->name, "(", NULL);
		for (j = 0; j < cb->nargs; j++) {
			puts_(o, j ? ", " : "");
			ctype(o, cb->args[j].type);
			puts_(o, cb->args[j].name);
		}
		putv(o, ")\n{\n\tstruct res *r = ", ctx, ";\n\tErlNifEnv *m;\n\tERL_NIF_TERM v[", num, "];\n\n"
		    "\tif (!r || !r->has_pid || !r->env || !(m = enif_alloc_env()))\n\t\treturn;\n"
		    "\tv[0] = enif_make_atom(m, \"", cb->name, "\");\n"
		    "\tv[1] = enif_make_resource(m, r);\n", NULL);
		for (j = 0, n = 2; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			snprintf(num, sizeof num, "%zu", n++);
			if (bind_is(ca, "bytes"))
				putv(o, "\tv[", num, "] = bin_term(m, ", ca->name, ", ", cb->args[j + 1].name, ");\n", NULL);
			else if (integral(ca->type))
				putv(o, "\tv[", num, "] = enif_make_int(m, (int)", ca->name, ");\n", NULL);
			else
				return fail(err, errlen, cb->name, ca->type);
		}
		putv(o, "\tenif_send(r->env, &r->pid, m, enif_make_tuple_from_array(m, v, ", NULL);
		putd(o, (long)n);
		puts_(o, "));\n\tenif_free_env(m);\n}\n");
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n/* ---- ", it->title, " ---- */\n", NULL);
		else if (it->kind == API_CALL && nif(o, a, it, err, errlen) != 0)
			return -1;
	}

	puts_(o, "\nstatic ErlNifFunc funcs[] = {\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALL)
			continue;
		putv(o, "\t{ \"", it->name, "\", ", NULL);
		putd(o, (long)arity(it));
		putv(o, ", nif_", it->name, ", ERL_NIF_DIRTY_JOB_IO_BOUND },\n", NULL);
	}
	puts_(o, "};\n\n"
	    "/* the resource types, made when the library is loaded */\n"
	    "static int\nload(ErlNifEnv *env, void **priv, ERL_NIF_TERM info)\n{\n"
	    "\t(void)priv;\n\t(void)info;\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *h = &a->items[i];
		if (h->kind != API_TYPEDEF)
			continue;
		putv(o, "\tif (!(rt_", h->name, " = enif_open_resource_type(env, NULL, \"", h->name,
		    "\", res_dtor,\n\t    ERL_NIF_RT_CREATE, NULL)))\n\t\treturn 1;\n", NULL);
	}
	puts_(o, "\treturn 0;\n}\n\nERL_NIF_INIT(seatuya_nif, funcs, load, NULL, NULL, NULL)\n");
	return 0;
}

/* the Erlang type of an argument of IT */
static int
argspec(struct out *o, const struct api *a, const struct api_arg *ar)
{
	const char *ty = ar->type;

	if (bind_is(ar, "bytes"))
		puts_(o, "iodata()");
	else if (bind_is(ar, "array"))
		puts_(o, "[0..65535]");
	else if (bind_is(ar, "cap"))
		puts_(o, "non_neg_integer()");
	else if (handle_of(a, ty, "*"))
		puts_(o, "reference()");
	else if (callback_of(a, ty))
		puts_(o, "pid() | undefined");
	else if (strcmp(ty, "const char *") == 0)
		puts_(o, "iodata() | undefined");
	else if (strcmp(ty, "bool") == 0)
		puts_(o, "boolean()");
	else if (strcmp(ty, "double") == 0)
		puts_(o, "number()");
	else if (strcmp(ty, "uint16_t") == 0)
		puts_(o, "0..65535");
	else if (integral(ty))
		puts_(o, "integer()");
	else
		return -1;
	return 0;
}

/* the Erlang type of IT's result */
static int
resspec(struct out *o, const struct api *a, const struct api_item *it)
{
	const char *t = it->returns;
	size_t i, n = 0;
	int none = it->result == API_RESULT_NONE;

	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			n++;
	if (n)
		puts_(o, "{");
	if (none && !n)
		puts_(o, "ok");
	else if (!none) {
		if (it->result == API_RESULT_NEW && handle_of(a, t, "*"))
			puts_(o, "reference() | undefined");
		else if (strcmp(t, "const char *") == 0)
			puts_(o, it->null ? "binary() | undefined" : "binary()");
		else if (strcmp(t, "bool") == 0)
			puts_(o, "boolean()");
		else if (integral(t) || strcmp(t, "intptr_t") == 0)
			puts_(o, "integer()");
		else
			return -1;
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (!bind_is(ar, "out") && !bind_is(ar, "buffer"))
			continue;
		puts_(o, (n && (!none || ar != &it->args[0])) ? ", " : "");
		if (bind_is(ar, "buffer") || strcmp(ar->type, "const char **") == 0)
			puts_(o, "binary()");
		else if (handle_of(a, ar->type, "**"))
			puts_(o, "reference() | undefined");
		else
			puts_(o, "integer()");
	}
	if (n)
		puts_(o, "}");
	return 0;
}

/* NAME as an Erlang variable: _DeviceId */
static void
var(struct out *o, const char *name)
{
	char c[2] = { 0, 0 };
	int up = 1;

	puts_(o, "_");
	for (const char *p = name; *p; p++) {
		if (*p == '_') {
			up = 1;
			continue;
		}
		c[0] = up ? (char)toupper((unsigned char)*p) : *p;
		up = 0;
		puts_(o, c);
	}
}

/* NAME in lower case */
static void
lower(struct out *o, const char *name)
{
	char c[2] = { 0, 0 };
	for (const char *p = name; *p; p++) {
		c[0] = (char)tolower((unsigned char)*p);
		puts_(o, c);
	}
}

/* each constant and enum member: FN(O, NAME, VALUE) */
static void
constants(struct out *o, const struct api *a, void (*fn)(struct out *, const char *, long, const char *))
{
	for (size_t i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			fn(o, it->name, 0, it->value);
		else if (it->kind == API_ENUM)
			for (size_t j = 0; j < it->nvalues; j++)
				fn(o, it->values[j].name, bind_enum_value(it, j), NULL);
	}
}

static void
const_export(struct out *o, const char *name, long v, const char *text)
{
	(void)v;
	(void)text;
	puts_(o, ",\n         ");
	lower(o, name);
	puts_(o, "/0");
}

static void
const_fun(struct out *o, const char *name, long v, const char *text)
{
	puts_(o, "-spec ");
	lower(o, name);
	puts_(o, "() -> integer().\n");
	lower(o, name);
	puts_(o, "() -> ");
	if (text)
		puts_(o, text);
	else
		putd(o, v);
	puts_(o, ".\n");
}

static void
const_define(struct out *o, const char *name, long v, const char *text)
{
	putv(o, "-define(", name, ", ", NULL);
	if (text)
		puts_(o, text);
	else
		putd(o, v);
	puts_(o, ").\n");
}

int
bind_erlang(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j, k;
	char num[16];

	putv(o,
	    "%% seatuya_nif.erl -- the raw layer of seatuya's Erlang binding (and so\n"
	    "%% of its Elixir binding): the module of the NIF library seatuya_nif.\n"
	    "%% ", bind_made(), "\n"
	    "%% Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "%%\n"
	    "%% Every call of libseatuya (seatuya(3)) as a function of the same name,\n"
	    "%% and every constant and enum member as a function in lower case,\n"
	    "%% tuya_err_timeout() (seatuya.hrl has them as macros).  Strings are\n"
	    "%% binaries (undefined or <<>> passes NULL; undefined for a NULL result\n"
	    "%% where the call may return one); out arguments come back after the\n"
	    "%% result in a tuple; bytes and a filled buffer are binaries, the buffer\n"
	    "%% given by its size.  A handle is a resource, freed by its free call (or,\n"
	    "%% forgotten, by the garbage collector); a freed one raises error:closed.\n"
	    "%% A callback is a pid, or undefined.  The NIF library is $SEATUYA_NIF,\n"
	    "%% or priv/seatuya_nif.so of the application seatuya.\n"
	    "-module(seatuya_nif).\n"
	    "-on_load(init/0).\n"
	    "\n"
	    "-export([",
	    NULL);
	for (i = 0, k = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALL)
			continue;
		snprintf(num, sizeof num, "%zu", arity(it));
		putv(o, k++ ? ",\n         " : "", it->name, "/", num, NULL);
	}
	puts_(o, "]).\n-export([init/0");
	constants(o, a, const_export);
	puts_(o,
	    "]).\n"
	    "\n"
	    "%% loads the NIF library: $SEATUYA_NIF, or the application's priv/\n"
	    "-spec init() -> ok | {error, {atom(), string()}}.\n"
	    "init() ->\n"
	    "    Lib = case os:getenv(\"SEATUYA_NIF\") of\n"
	    "              Path when is_list(Path), Path =/= \"\" -> filename:rootname(Path);\n"
	    "              _ -> filename:join(priv_dir(), \"seatuya_nif\")\n"
	    "          end,\n"
	    "    erlang:load_nif(Lib, 0).\n"
	    "\n"
	    "-spec priv_dir() -> file:filename().\n"
	    "priv_dir() ->\n"
	    "    case code:priv_dir(seatuya) of\n"
	    "        {error, _} -> filename:join(filename:dirname(filename:dirname(code:which(?MODULE))), \"priv\");\n"
	    "        Dir -> Dir\n"
	    "    end.\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION) {
			putv(o, "\n%%% ---- ", it->title, " ----\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "\n%% ", it->summary ? it->summary : it->name, "\n-spec ", it->name, "(", NULL);
		for (j = 0, k = 0; j < it->nargs; j++)
			if (!skipped(&it->args[j])) {
				puts_(o, k++ ? ", " : "");
				if (argspec(o, a, &it->args[j]) != 0)
					return fail(err, errlen, it->name, it->args[j].type);
			}
		puts_(o, ") -> ");
		if (resspec(o, a, it) != 0)
			return fail(err, errlen, it->name, it->returns);
		putv(o, ".\n", it->name, "(", NULL);
		for (j = 0, k = 0; j < it->nargs; j++)
			if (!skipped(&it->args[j])) {
				puts_(o, k++ ? ", " : "");
				var(o, it->args[j].name);
			}
		puts_(o, ") ->\n    erlang:nif_error(not_loaded).\n");
	}
	puts_(o, "\n%%% ---- the constants ----\n\n");
	constants(o, a, const_fun);
	return 0;
}

int
bind_erlhrl(struct out *o, const struct api *a, char *err, size_t errlen)
{
	(void)err;
	(void)errlen;
	putv(o,
	    "%% seatuya.hrl -- the constants of libseatuya (seatuya(3)) as macros,\n"
	    "%% ?TUYA_ERR_TIMEOUT, for patterns and guards.\n"
	    "%% ", bind_made(), "\n"
	    "%% Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "-ifndef(SEATUYA_HRL).\n"
	    "-define(SEATUYA_HRL, true).\n"
	    "\n",
	    NULL);
	constants(o, a, const_define);
	puts_(o, "\n-endif.\n");
	return 0;
}
