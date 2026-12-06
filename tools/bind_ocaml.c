/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_ocaml.c -- genapi's writers of the raw layer of the OCaml binding,
 * two files: bindings/ocaml/seatuya_ffi_stubs.c (writer "ocamlc"), the C
 * stubs, one function seatuya_ffi_NAME per call of the description; and
 * bindings/ocaml/seatuya_ffi.ml (writer "ocaml"), the module Seatuya_ffi:
 * an external NAME for each, and every constant and enum member as an
 * int named in lower case (tuya_err_inval).  It needs ocamlopt alone (no
 * ctypes, no findlib).  The arguments' roles are applied as the other
 * writers apply them (out arguments returned after the result, in a
 * tuple; bytes and a filled buffer as a string, the buffer given by its
 * size; an array as an int array).  A string argument is a string, ""
 * passed as NULL, and is copied before the call (a callback may run the
 * GC, which moves strings); a string result is copied (a string option
 * when the call may return NULL).  A handle is a custom block: its
 * finalizer frees it with its free call, which empties it, so a second
 * free does nothing and any other call on it raises Failure.  A callback
 * is an OCaml function option, kept in a generational global root in its
 * handle's block while it is set; an exception it raises goes no
 * further.  The idiomatic layer is seatuya.ml, by hand.  Copyright (c)
 * 2026 David Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "ocaml: %s: no conversion for \"%s\"", name, type);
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

/* 1 when IT frees a handle */
static int
is_free(const struct api *a, const struct api_item *it)
{
	const struct api_item *h;

	if (it->nargs != 1 || !(h = handle_of(a, it->args[0].type, "*")))
		return 0;
	return free_of(a, h) == it->name;
}

/* a type's OCaml name: "tuya_device_t" is device, "tuya_trace_fn" trace_fn */
static void
tname(struct out *o, const char *name)
{
	size_t n;

	if (strncmp(name, "tuya_", 5) == 0)
		name += 5;
	n = strlen(name);
	if (n > 2 && strcmp(name + n - 2, "_t") == 0)
		n -= 2;
	put(o, name, n);
}

/* NAME in lower case */
static void
lower(struct out *o, const char *name)
{
	for (; *name; name++) {
		char c = (char)tolower((unsigned char)*name);
		put(o, &c, 1);
	}
}

static int
integral(const char *t)
{
	return strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || strcmp(t, "intptr_t") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'));
}

/* an argument the OCaml function does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

static size_t
nouts(const struct api_item *it)
{
	size_t n = 0;
	for (size_t i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			n++;
	return n;
}

static size_t
ntaken(const struct api_item *it)
{
	size_t n = 0;
	for (size_t i = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			n++;
	return n;
}

static int
maybe_str(const struct api_item *it)
{
	return strcmp(it->returns, "const char *") == 0 && it->null;
}

/* ---- the stubs ---- */

/* the OCaml value of the C value EXPR of type T, the result of IT */
static int
result_value(struct out *o, const struct api *a, const struct api_item *it, const char *expr)
{
	const char *t = it->returns;

	if (it->result == API_RESULT_NEW) {
		const struct api_item *h = handle_of(a, t, "*");
		if (!h)
			return -1;
		putv(o, "wrap_", h->name, "(", expr, ")", NULL);
	} else if (strcmp(t, "const char *") == 0) {
		if (maybe_str(it))
			putv(o, expr, " ? caml_alloc_some(caml_copy_string(", expr, ")) : Val_none", NULL);
		else
			putv(o, "caml_copy_string(", expr, " ? ", expr, " : \"\")", NULL);
	} else if (strcmp(t, "bool") == 0)
		putv(o, "Val_bool(", expr, ")", NULL);
	else if (integral(t))
		putv(o, "Val_long((long)", expr, ")", NULL);
	else
		return -1;
	return 0;
}

static int
stub(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, k, n = nouts(it), taken = ntaken(it);
	int none = it->result == API_RESULT_NONE;
	int freeing = is_free(a, it);
	const char *t = it->returns, *cbarg = NULL;

	if (taken > 5)
		return fail(err, errlen, it->name, "more than five arguments");
	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");

	putv(o, "\n/* ", it->summary ? it->summary : it->name, " */\nCAMLprim value\nseatuya_ffi_",
	    it->name, "(", NULL);
	if (taken == 0)
		puts_(o, "value v_unit");
	for (i = 0, k = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			putv(o, k++ ? ", " : "", "value v_", it->args[i].name, NULL);
	puts_(o, ")\n{\n");
	if (taken == 0)
		puts_(o, "\tCAMLparam1(v_unit);\n");
	else {
		puts_(o, "\tCAMLparam");
		putd(o, (long)taken);
		puts_(o, "(");
		for (i = 0, k = 0; i < it->nargs; i++)
			if (!skipped(&it->args[i]))
				putv(o, k++ ? ", " : "", "v_", it->args[i].name, NULL);
		puts_(o, ");\n");
	}
	puts_(o, "\tCAMLlocal3(res, ov, sv);\n");

	/* the arguments, as C has them */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type, *nm = ar->name;
		const struct api_item *h;

		if (bind_is(ar, "len") || bind_is(ar, "count") || bind_is(ar, "ctx"))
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
		} else if (bind_is(ar, "buffer")) {
			const char *cap = it->args[i + 1].name;
			putv(o, "\tint c_", cap, " = Int_val(v_", cap, ");\n"
			    "\tunsigned char *c_", nm, " = caml_stat_alloc((size_t)(c_", cap, " > 0 ? c_", cap,
			    " : 1));\n", NULL);
		} else if (bind_is(ar, "cap"))
			continue;
		else if (bind_is(ar, "bytes"))
			putv(o, "\tint c_", it->args[i + 1].name, " = 0;\n"
			    "\tunsigned char *c_", nm, " = bytes_dup(v_", nm, ", &c_", it->args[i + 1].name,
			    ");\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "\tint c_", it->args[i + 1].name, " = 0;\n"
			    "\tuint16_t *c_", nm, " = array_dup(v_", nm, ", &c_", it->args[i + 1].name, ");\n",
			    NULL);
		else if ((h = handle_of(a, ty, "*"))) {
			if (freeing)
				putv(o, "\tstruct box *b_", nm, " = Data_custom_val(v_", nm, ");\n"
				    "\tif (!b_", nm, "->p)\n\t\tCAMLreturn(Val_unit);\n", NULL);
			else
				putv(o, "\t", h->name, " *c_", nm, " = ptr_of(v_", nm, ", \"", h->name, "\");\n",
				    NULL);
		} else if (callback_of(a, ty)) {
			cbarg = nm;
			putv(o, "\t", ty, " c_", nm, " = Is_some(v_", nm, ") ? trampoline_", ty, " : NULL;\n",
			    NULL);
		} else if (strcmp(ty, "const char *") == 0)
			putv(o, "\tchar *c_", nm, " = str_dup(v_", nm, ");\n", NULL);
		else if (strcmp(ty, "bool") == 0)
			putv(o, "\tbool c_", nm, " = Bool_val(v_", nm, ");\n", NULL);
		else if (strcmp(ty, "double") == 0)
			putv(o, "\tdouble c_", nm, " = Double_val(v_", nm, ");\n", NULL);
		else if (integral(ty))
			putv(o, "\t", ty, " c_", nm, " = (", ty, ")Long_val(v_", nm, ");\n", NULL);
		else
			return fail(err, errlen, it->name, ty);
	}
	if (cbarg)
		/* the function, kept in the handle's root while it is set */
		putv(o, "\tvoid *c_ctx = keep(v_", it->args[0].name, ", v_", cbarg, ");\n", NULL);

	/* the call */
	if (freeing) {
		putv(o, "\t", it->name, "(b_", it->args[0].name, "->p);\n"
		    "\tb_", it->args[0].name, "->p = NULL;\n"
		    "\tdrop(b_", it->args[0].name, ");\n"
		    "\tCAMLreturn(Val_unit);\n}\n", NULL);
		return 0;
	}
	if (none)
		puts_(o, "\t");
	else
		putv(o, "\t", t, (t[strlen(t) - 1] == '*' ? "" : " "), "rv = ", NULL);
	putv(o, it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		puts_(o, i ? ", " : "");
		if (bind_is(ar, "out"))
			putv(o, "&c_", ar->name, NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, cbarg ? "c_ctx" : "NULL");
		else
			putv(o, "c_", ar->name, NULL);
	}
	puts_(o, ");\n");

	/* what is freed after it */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "bytes") || bind_is(ar, "array"))
			putv(o, "\tif (c_", ar->name, ")\n\t\tcaml_stat_free(c_", ar->name, ");\n", NULL);
		else if (strcmp(ar->type, "const char *") == 0 && !ar->role)
			putv(o, "\tif (c_", ar->name, ")\n\t\tcaml_stat_free(c_", ar->name, ");\n", NULL);
	}
	if (cbarg)
		putv(o, "\tif (!c_ctx)\n\t\tdrop(Data_custom_val(v_", it->args[0].name, "));\n", NULL);

	/* the result */
	if (n == 0) {
		if (none)
			puts_(o, "\tres = Val_unit;\n");
		else {
			puts_(o, "\tres = ");
			if (result_value(o, a, it, "rv") != 0)
				return fail(err, errlen, it->name, t);
			puts_(o, ";\n");
		}
	} else {
		size_t tot = n + (none ? 0 : 1);
		if (tot == 1)
			puts_(o, "\t/* the one out argument is the result */\n");
		else {
			puts_(o, "\tres = caml_alloc_tuple(");
			putd(o, (long)tot);
			puts_(o, ");\n");
		}
		k = 0;
		if (!none) {
			puts_(o, "\tsv = ");
			if (result_value(o, a, it, "rv") != 0)
				return fail(err, errlen, it->name, t);
			puts_(o, ";\n\tStore_field(res, 0, sv);\n");
			k = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const struct api_item *h;
			if (bind_is(ar, "out")) {
				if (strcmp(ar->type, "const char **") == 0)
					putv(o, "\tov = caml_copy_string(c_", ar->name, " ? c_", ar->name, " : \"\");\n", NULL);
				else if ((h = handle_of(a, ar->type, "**")))
					putv(o, "\tov = wrap_", h->name, "(c_", ar->name, ");\n", NULL);
				else
					putv(o, "\tov = Val_long((long)c_", ar->name, ");\n", NULL);
			} else if (bind_is(ar, "buffer"))
				putv(o, "\tov = caml_alloc_initialized_string((mlsize_t)(rv > 0 ? rv : 0), "
				    "(const char *)c_", ar->name, ");\n"
				    "\tcaml_stat_free(c_", ar->name, ");\n", NULL);
			else
				continue;
			if (tot == 1)
				puts_(o, "\tres = ov;\n");
			else {
				puts_(o, "\tStore_field(res, ");
				putd(o, (long)k);
				puts_(o, ", ov);\n");
			}
			k++;
		}
	}
	puts_(o, "\tCAMLreturn(res);\n}\n");
	return 0;
}

int
bind_ocamlc(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/*\n"
	    " * seatuya_ffi_stubs.c -- the raw layer of seatuya's OCaml binding: the\n"
	    " * C stubs of the module Seatuya_ffi (seatuya_ffi.ml).\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * seatuya_ffi_NAME calls NAME of libseatuya (seatuya(3)).  A handle is a\n"
	    " * custom block holding the pointer and, while a callback is set on it,\n"
	    " * the root that keeps the OCaml function; its finalizer frees it unless\n"
	    " * its free call has.  Strings and bytes are copied out of the OCaml\n"
	    " * heap before the call, for a callback may run the GC, which moves them.\n"
	    " * ocamlopt builds it with the program, with -cclib -lseatuya.\n"
	    " */\n"
	    "#include <stdbool.h>\n"
	    "#include <stdint.h>\n"
	    "#include <string.h>\n"
	    "\n"
	    "#include <caml/alloc.h>\n"
	    "#include <caml/callback.h>\n"
	    "#include <caml/custom.h>\n"
	    "#include <caml/fail.h>\n"
	    "#include <caml/memory.h>\n"
	    "#include <caml/mlvalues.h>\n"
	    "\n"
	    "#include <seatuya/seatuya.h>\n"
	    "\n"
	    "/* a handle: the C pointer (NULL once freed) and the callback's root */\n"
	    "struct box {\n"
	    "\tvoid *p;\n"
	    "\tvalue *root;\n"
	    "};\n"
	    "\n"
	    "/* the callback's root, dropped */\n"
	    "static void\n"
	    "drop(struct box *b)\n"
	    "{\n"
	    "\tif (b->root) {\n"
	    "\t\tcaml_remove_generational_global_root(b->root);\n"
	    "\t\tcaml_stat_free(b->root);\n"
	    "\t\tb->root = NULL;\n"
	    "\t}\n"
	    "}\n"
	    "\n"
	    "/* the handle in V, of the type TYPE; Failure when it is freed */\n"
	    "static void *\n"
	    "ptr_of(value v, const char *type)\n"
	    "{\n"
	    "\tstruct box *b = Data_custom_val(v);\n"
	    "\tif (!b->p)\n"
	    "\t\tcaml_failwith(type);\n"
	    "\treturn b->p;\n"
	    "}\n"
	    "\n"
	    "/* a copy of the string V for C, or NULL when it is empty */\n"
	    "static char *\n"
	    "str_dup(value v)\n"
	    "{\n"
	    "\treturn caml_string_length(v) ? caml_stat_strdup(String_val(v)) : NULL;\n"
	    "}\n",
	    NULL);
	if (bind_has_role(a, "bytes"))
		puts_(o,
		    "\n"
		    "/* a copy of the bytes of V; its length into LEN */\n"
		    "static unsigned char *\n"
		    "bytes_dup(value v, int *len)\n"
		    "{\n"
		    "\tsize_t n = caml_string_length(v);\n"
		    "\tunsigned char *p = caml_stat_alloc(n > 0 ? n : 1);\n"
		    "\tmemcpy(p, String_val(v), n);\n"
		    "\t*len = (int)n;\n"
		    "\treturn p;\n"
		    "}\n");
	if (bind_has_role(a, "array"))
		puts_(o,
		    "\n"
		    "/* the int array V as uint16_t values; how many into COUNT */\n"
		    "static uint16_t *\n"
		    "array_dup(value v, int *count)\n"
		    "{\n"
		    "\tmlsize_t i, n = Wosize_val(v);\n"
		    "\tuint16_t *p = caml_stat_alloc((n > 0 ? n : 1) * sizeof *p);\n"
		    "\tfor (i = 0; i < n; i++) {\n"
		    "\t\tlong x = Long_val(Field(v, i));\n"
		    "\t\tif (x < 0 || x > 65535) {\n"
		    "\t\t\tcaml_stat_free(p);\n"
		    "\t\t\tcaml_invalid_argument(\"seatuya: a data point is from 0 to 65535\");\n"
		    "\t\t}\n"
		    "\t\tp[i] = (uint16_t)x;\n"
		    "\t}\n"
		    "\t*count = (int)n;\n"
		    "\treturn p;\n"
		    "}\n");
	if (bind_has_role(a, "ctx"))
		puts_(o,
		    "\n"
		    "/* the function in the option F kept in V's root, and the root (the\n"
		    "   callback's ctx); NULL for None (the root is dropped after the call) */\n"
		    "static void *\n"
		    "keep(value v, value f)\n"
		    "{\n"
		    "\tstruct box *b = Data_custom_val(v);\n"
		    "\tif (!b->p)\n"
		    "\t\tcaml_failwith(\"seatuya: the handle is freed\");\n"
		    "\tif (!Is_some(f))\n"
		    "\t\treturn NULL;\n"
		    "\tif (!b->root) {\n"
		    "\t\tb->root = caml_stat_alloc(sizeof *b->root);\n"
		    "\t\t*b->root = Some_val(f);\n"
		    "\t\tcaml_register_generational_global_root(b->root);\n"
		    "\t} else\n"
		    "\t\tcaml_modify_generational_global_root(b->root, Some_val(f));\n"
		    "\treturn b->root;\n"
		    "}\n");

	/* each handle's custom operations, finalizer and wrapper */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *h = &a->items[i];
		const char *f;
		if (h->kind != API_TYPEDEF)
			continue;
		f = free_of(a, h);
		putv(o, "\n/* a ", h->name, ": freed by the GC unless ", f ? f : "nothing",
		    " has freed it */\n"
		    "static void\nfin_", h->name, "(value v)\n{\n"
		    "\tstruct box *b = Data_custom_val(v);\n", NULL);
		if (f)
			putv(o, "\tif (b->p)\n\t\t", f, "(b->p);\n", NULL);
		putv(o, "\tb->p = NULL;\n\tdrop(b);\n}\n"
		    "\nstatic struct custom_operations ops_", h->name, " = {\n"
		    "\t\"seatuya.", h->name, "\", fin_", h->name, ", custom_compare_default,\n"
		    "\tcustom_hash_default, custom_serialize_default, custom_deserialize_default,\n"
		    "\tcustom_compare_ext_default, custom_fixed_length_default,\n"
		    "};\n"
		    "\nstatic value\nwrap_", h->name, "(", h->name, " *p)\n{\n"
		    "\tvalue v = caml_alloc_custom(&ops_", h->name, ", sizeof(struct box), 0, 1);\n"
		    "\tstruct box *b = Data_custom_val(v);\n"
		    "\tb->p = p;\n\tb->root = NULL;\n\treturn v;\n}\n", NULL);
	}

	/* a trampoline for each callback: the OCaml function is in the root */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		const char *ctx = NULL;
		size_t nr = 0;
		if (cb->kind != API_CALLBACK)
			continue;
		if (strcmp(cb->returns, "void") != 0)
			return fail(err, errlen, cb->name, cb->returns);
		for (j = 0; j < cb->nargs; j++) {
			if (bind_is(&cb->args[j], "ctx"))
				ctx = cb->args[j].name;
			else if (!bind_is(&cb->args[j], "len"))
				nr++;
		}
		if (!ctx || nr < 1 || nr > 3)
			return fail(err, errlen, cb->name, "a callback without ctx, or of more than 3");
		putv(o, "\n/* ", cb->summary ? cb->summary : cb->name, ": calls the OCaml function;\n"
		    "   an exception it raises goes no further */\n"
		    "static void\ntrampoline_", cb->name, "(", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const char *ty = cb->args[j].type;
			putv(o, j ? ", " : "", ty, (ty[strlen(ty) - 1] == '*' ? "" : " "), cb->args[j].name,
			    NULL);
		}
		puts_(o, ")\n{\n\tCAMLparam0();\n\tCAMLlocal3(a0, a1, a2);\n");
		for (j = 0, nr = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, "\ta");
			putd(o, (long)nr++);
			puts_(o, " = ");
			if (bind_is(ca, "bytes"))
				putv(o, "caml_alloc_initialized_string((mlsize_t)(", cb->args[j + 1].name,
				    " > 0 ? ", cb->args[j + 1].name, " : 0), (const char *)", ca->name, ")", NULL);
			else if (integral(ca->type))
				putv(o, "Val_long((long)", ca->name, ")", NULL);
			else
				return fail(err, errlen, cb->name, ca->type);
			puts_(o, ";\n");
		}
		putv(o, "\t(void)caml_callback", nr == 1 ? "" : nr == 2 ? "2" : "3", "_exn(*(value *)", ctx,
		    ", a0", nr > 1 ? ", a1" : "", nr > 2 ? ", a2" : "", ");\n\tCAMLreturn0;\n}\n", NULL);
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n/* ---- ", it->title, " ---- */\n", NULL);
		else if (it->kind == API_CALL && stub(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}

/* ---- the module ---- */

/* the OCaml type of the argument AR */
static int
argtype(struct out *o, const struct api *a, const struct api_arg *ar)
{
	const char *t = ar->type;
	const struct api_item *h;

	if (bind_is(ar, "bytes"))
		puts_(o, "string");
	else if (bind_is(ar, "cap"))
		puts_(o, "int");
	else if (bind_is(ar, "array"))
		puts_(o, "int array");
	else if (strcmp(t, "const char *") == 0)
		puts_(o, "string");
	else if (strcmp(t, "double") == 0)
		puts_(o, "float");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "bool");
	else if (integral(t))
		puts_(o, "int");
	else if ((h = handle_of(a, t, "*")))
		tname(o, h->name);
	else if (callback_of(a, t)) {
		tname(o, t);
		puts_(o, " option");
	} else
		return -1;
	return 0;
}

int
bind_ocaml(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "(* seatuya_ffi.ml -- the raw layer of seatuya's OCaml binding: Seatuya_ffi.\n"
	    "   ", bind_made(), "\n"
	    "   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "   Every call of libseatuya (seatuya(3)) under its C name, through the C\n"
	    "   stubs of seatuya_ffi_stubs.c, and every constant and enum member as an\n"
	    "   int named in lower case (tuya_proto_v35).  An out argument is not\n"
	    "   passed but returned after the result, in a tuple; bytes are a string;\n"
	    "   a buffer the call fills is given by its size and returned as a\n"
	    "   string; an array is an int array.  A string argument \"\" is passed as\n"
	    "   NULL; a string result is copied (a string option when the call may\n"
	    "   return NULL).  A handle is freed by its free call or by the GC; any\n"
	    "   other call on a freed handle raises Failure.  A callback is a function\n"
	    "   option, kept while it is set.  The idiomatic layer is Seatuya. *)\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n(** ", it->name, ", a handle *)\ntype ", NULL);
			tname(o, it->name);
			puts_(o, "\n");
		} else if (it->kind == API_CALLBACK) {
			size_t k = 0;
			putv(o, "\n(** ", it->summary ? it->summary : it->name, " *)\ntype ", NULL);
			tname(o, it->name);
			puts_(o, " = ");
			for (j = 0; j < it->nargs; j++) {
				const struct api_arg *ca = &it->args[j];
				if (bind_is(ca, "ctx") || bind_is(ca, "len"))
					continue;
				puts_(o, k++ ? " -> " : "");
				if (bind_is(ca, "bytes"))
					puts_(o, "string");
				else if (integral(ca->type))
					puts_(o, "int");
				else
					return fail(err, errlen, it->name, ca->type);
			}
			puts_(o, " -> unit\n");
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			puts_(o, "\nlet ");
			lower(o, it->name);
			putv(o, " = ", it->value[0] == '-' ? "(" : "", it->value, it->value[0] == '-' ? ")" : "",
			    "\n", NULL);
		} else if (it->kind == API_ENUM) {
			putv(o, "\n(* enum ", it->name, " *)\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				long v = bind_enum_value(it, j);
				puts_(o, "let ");
				lower(o, it->values[j].name);
				puts_(o, v < 0 ? " = (" : " = ");
				putd(o, v);
				puts_(o, v < 0 ? ")\n" : "\n");
			}
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n, k;
		if (it->kind == API_SECTION) {
			putv(o, "\n(* ---- ", it->title, " ---- *)\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "\n(** ", it->summary ? it->summary : it->name, NULL);
		if (it->deprecated)
			putv(o, ".  Deprecated: ", it->deprecated, NULL);
		putv(o, " *)\nexternal ", it->name, " : ", NULL);
		if (ntaken(it) == 0)
			puts_(o, "unit -> ");
		for (j = 0; j < it->nargs; j++) {
			if (skipped(&it->args[j]))
				continue;
			if (argtype(o, a, &it->args[j]) != 0)
				return fail(err, errlen, it->name, it->args[j].type);
			puts_(o, " -> ");
		}
		n = nouts(it) + (it->result == API_RESULT_NONE ? 0 : 1);
		k = 0;
		if (n == 0)
			puts_(o, "unit");
		if (it->result != API_RESULT_NONE) {
			const char *t = it->returns;
			const struct api_item *h;
			k++;
			if (it->result == API_RESULT_NEW && (h = handle_of(a, t, "*")))
				tname(o, h->name);
			else if (strcmp(t, "const char *") == 0)
				puts_(o, maybe_str(it) ? "string option" : "string");
			else if (strcmp(t, "bool") == 0)
				puts_(o, "bool");
			else if (integral(t))
				puts_(o, "int");
			else
				return fail(err, errlen, it->name, t);
		}
		for (j = 0; j < it->nargs; j++) {
			const struct api_arg *ar = &it->args[j];
			const struct api_item *h;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer")))
				continue;
			puts_(o, k++ ? " * " : "");
			if (bind_is(ar, "buffer") || strcmp(ar->type, "const char **") == 0)
				puts_(o, "string");
			else if ((h = handle_of(a, ar->type, "**")))
				tname(o, h->name);
			else
				puts_(o, "int");
		}
		putv(o, "\n  = \"seatuya_ffi_", it->name, "\"\n", NULL);
	}
	return 0;
}
