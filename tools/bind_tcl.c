/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_tcl.c -- genapi's writer of the raw layer of the Tcl binding,
 * bindings/tcl/seatuya_ffi.c (writer "tcl"): a Tcl extension, the package
 * seatuya_ffi, built against Tcl's stubs and loaded with load.  For each
 * call of the description a command ::seatuya_ffi::NAME, and every
 * constant and enum member as a variable ::seatuya_ffi::NAME.  The
 * arguments' roles are applied as the other writers apply them (out
 * arguments returned after the result, in a list; bytes and a filled
 * buffer as a byte array, the buffer given by its size; an array as a
 * list of integers).  A string argument "" is passed as NULL, and a NULL
 * string result is "".  Tcl does not collect handles: a handle is a name
 * ("tuya_device_t1") in a table of the interpreter's, valid until its
 * free call, which forgets it; any other use of a freed name is an
 * error.  A callback is a command prefix, kept in the handle's entry
 * while it is set, called with the callback's arguments appended; an
 * error in it goes to the interpreter's background error handler.  The
 * idiomatic layer is seatuya.tcl, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "tcl: %s: no conversion for \"%s\"", name, type);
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

/* an argument the command does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

/* the Tcl object for the C value EXPR of type T (the result of IT) */
static int
obj_of(struct out *o, const struct api *a, const struct api_item *it, const char *expr)
{
	const char *t = it->returns;
	const struct api_item *h;

	if (it->result == API_RESULT_NEW && (h = handle_of(a, t, "*")))
		putv(o, "name_of(interp, \"", h->name, "\", ", expr, ")", NULL);
	else if (strcmp(t, "const char *") == 0)
		putv(o, "Tcl_NewStringObj(", expr, " ? ", expr, " : \"\", -1)", NULL);
	else if (strcmp(t, "bool") == 0)
		putv(o, "Tcl_NewBooleanObj(", expr, ")", NULL);
	else if (strcmp(t, "intptr_t") == 0)
		putv(o, "Tcl_NewWideIntObj((Tcl_WideInt)", expr, ")", NULL);
	else if (strcmp(t, "double") == 0)
		putv(o, "Tcl_NewDoubleObj(", expr, ")", NULL);
	else if (integral(t))
		putv(o, "Tcl_NewIntObj((int)", expr, ")", NULL);
	else
		return -1;
	return 0;
}

static int
command(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, k, taken = 0, nouts = 0;
	int none = it->result == API_RESULT_NONE;
	int freeing = is_free(a, it);
	const char *t = it->returns, *cbarg = NULL;

	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");
	for (i = 0; i < it->nargs; i++) {
		if (!skipped(&it->args[i]))
			taken++;
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			nouts++;
	}

	putv(o, "\n/* ", it->name, " -- ", it->summary ? it->summary : "", " */\n"
	    "static int\ncmd_", it->name, "(ClientData cd, Tcl_Interp *interp, int objc, "
	    "Tcl_Obj *const objv[])\n{\n", NULL);
	putv(o, "\t(void)cd;\n\tif (objc != ", NULL);
	putd(o, (long)taken + 1);
	puts_(o, ") {\n\t\tTcl_WrongNumArgs(interp, 1, objv, \"");
	for (i = 0, k = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			putv(o, k++ ? " " : "", it->args[i].name, NULL);
	puts_(o, "\");\n\t\treturn TCL_ERROR;\n\t}\n");

	/* the arguments, as C has them */
	for (i = 0, k = 1; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type, *nm = ar->name;
		const struct api_item *h;
		char idx[16];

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
			continue;
		}
		if (bind_is(ar, "buffer"))
			continue;       /* made with its cap, below */
		snprintf(idx, sizeof idx, "%zu", k++);
		if (bind_is(ar, "cap"))
			putv(o, "\tint c_", nm, ";\n"
			    "\tif (Tcl_GetIntFromObj(interp, objv[", idx, "], &c_", nm, ") != TCL_OK)\n"
			    "\t\treturn TCL_ERROR;\n"
			    "\tunsigned char *c_", it->args[i - 1].name, " = (unsigned char *)ckalloc("
			    "(unsigned)(c_", nm, " > 0 ? c_", nm, " : 1));\n", NULL);
		else if (bind_is(ar, "bytes"))
			putv(o, "\tint c_", it->args[i + 1].name, ";\n"
			    "\tconst unsigned char *c_", nm, " = Tcl_GetByteArrayFromObj(objv[", idx, "], &c_",
			    it->args[i + 1].name, ");\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "\tint c_", it->args[i + 1].name, ";\n"
			    "\tuint16_t *c_", nm, ";\n"
			    "\tif (array_of(interp, objv[", idx, "], &c_", nm, ", &c_", it->args[i + 1].name,
			    ") != TCL_OK)\n\t\treturn TCL_ERROR;\n", NULL);
		else if ((h = handle_of(a, ty, "*"))) {
			if (freeing)
				putv(o, "\tstruct entry *e_", nm, " = entry_of(interp, objv[", idx, "], \"", h->name,
				    "\", 1);\n\tif (!e_", nm, ")\n\t\treturn TCL_ERROR;\n", NULL);
			else
				putv(o, "\tstruct entry *e_", nm, " = entry_of(interp, objv[", idx, "], \"", h->name,
				    "\", 0);\n\tif (!e_", nm, ")\n\t\treturn TCL_ERROR;\n"
				    "\t", h->name, " *c_", nm, " = e_", nm, "->p;\n", NULL);
		} else if (callback_of(a, ty)) {
			cbarg = nm;
			putv(o, "\tTcl_Obj *o_", nm, " = objv[", idx, "];\n", NULL);
		} else if (strcmp(ty, "const char *") == 0)
			putv(o, "\tconst char *c_", nm, " = str_of(objv[", idx, "]);\n", NULL);
		else if (strcmp(ty, "bool") == 0)
			putv(o, "\tint b_", nm, ";\n"
			    "\tif (Tcl_GetBooleanFromObj(interp, objv[", idx, "], &b_", nm, ") != TCL_OK)\n"
			    "\t\treturn TCL_ERROR;\n\tbool c_", nm, " = b_", nm, " != 0;\n", NULL);
		else if (strcmp(ty, "double") == 0)
			putv(o, "\tdouble c_", nm, ";\n"
			    "\tif (Tcl_GetDoubleFromObj(interp, objv[", idx, "], &c_", nm, ") != TCL_OK)\n"
			    "\t\treturn TCL_ERROR;\n", NULL);
		else if (integral(ty))
			putv(o, "\tint i_", nm, ";\n"
			    "\tif (Tcl_GetIntFromObj(interp, objv[", idx, "], &i_", nm, ") != TCL_OK)\n"
			    "\t\treturn TCL_ERROR;\n\t", ty, " c_", nm, " = (", ty, ")i_", nm, ";\n", NULL);
		else
			return fail(err, errlen, it->name, ty);
	}

	if (freeing) {
		putv(o, "\tif (e_", it->args[0].name, "->p)\n\t\t", it->name, "(e_", it->args[0].name, "->p);\n"
		    "\tforget(interp, objv[1]);\n\treturn TCL_OK;\n}\n", NULL);
		return 0;
	}
	if (cbarg)
		putv(o, "\tstruct entry *e_cb = keep(e_", it->args[0].name, ", interp, o_", cbarg, ");\n", NULL);

	/* the call */
	if (none)
		puts_(o, "\t");
	else
		putv(o, "\t", t, (t[strlen(t) - 1] == '*' ? "" : " "), "rv = ", NULL);
	putv(o, it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *cb;
		puts_(o, i ? ", " : "");
		if (bind_is(ar, "out"))
			putv(o, "&c_", ar->name, NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, cbarg ? "e_cb" : "NULL");
		else if ((cb = callback_of(a, ar->type)))
			putv(o, "e_cb ? trampoline_", cb->name, " : NULL", NULL);
		else
			putv(o, "c_", ar->name, NULL);
	}
	puts_(o, ");\n");
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "array"))
			putv(o, "\tckfree((char *)c_", it->args[i].name, ");\n", NULL);

	/* the result */
	if (nouts == 0) {
		if (!none) {
			puts_(o, "\tTcl_SetObjResult(interp, ");
			if (obj_of(o, a, it, "rv") != 0)
				return fail(err, errlen, it->name, t);
			puts_(o, ");\n");
		}
		puts_(o, "\treturn TCL_OK;\n}\n");
		return 0;
	}
	puts_(o, "\tTcl_Obj *l = Tcl_NewListObj(0, NULL);\n");
	if (!none) {
		puts_(o, "\tTcl_ListObjAppendElement(interp, l, ");
		if (obj_of(o, a, it, "rv") != 0)
			return fail(err, errlen, it->name, t);
		puts_(o, ");\n");
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *h;
		if (bind_is(ar, "out")) {
			puts_(o, "\tTcl_ListObjAppendElement(interp, l, ");
			if (strcmp(ar->type, "const char **") == 0)
				putv(o, "Tcl_NewStringObj(c_", ar->name, " ? c_", ar->name, " : \"\", -1)", NULL);
			else if ((h = handle_of(a, ar->type, "**")))
				putv(o, "name_of(interp, \"", h->name, "\", c_", ar->name, ")", NULL);
			else
				putv(o, "Tcl_NewIntObj((int)c_", ar->name, ")", NULL);
			puts_(o, ");\n");
		} else if (bind_is(ar, "buffer"))
			putv(o, "\tTcl_ListObjAppendElement(interp, l, Tcl_NewByteArrayObj(c_", ar->name,
			    ", rv > 0 ? rv : 0));\n\tckfree((char *)c_", ar->name, ");\n", NULL);
	}
	puts_(o, "\tTcl_SetObjResult(interp, l);\n\treturn TCL_OK;\n}\n");
	return 0;
}

int
bind_tcl(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/*\n"
	    " * seatuya_ffi.c -- the raw layer of seatuya's Tcl binding: the package\n"
	    " * seatuya_ffi, a Tcl extension.\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * ::seatuya_ffi::NAME calls NAME of libseatuya (seatuya(3)), and\n"
	    " * $::seatuya_ffi::NAME is each constant.  A handle is a name in a table\n"
	    " * of the interpreter's, until its free call forgets it.  Built against\n"
	    " * Tcl's stubs (-DUSE_TCL_STUBS, -ltclstub8.6) with -lseatuya, and\n"
	    " * loaded with: load ./libseatuya_ffi.so Seatuya_ffi\n"
	    " */\n"
	    "#include <stdbool.h>\n"
	    "#include <stdint.h>\n"
	    "#include <stdio.h>\n"
	    "#include <string.h>\n"
	    "\n"
	    "#include <tcl.h>\n"
	    "\n"
	    "#include <seatuya/seatuya.h>\n"
	    "\n"
	    "/* a handle: the C pointer (NULL when the call gave none), and the\n"
	    "   callback's command prefix and interpreter while one is set */\n"
	    "struct entry {\n"
	    "\tvoid *p;\n"
	    "\tconst char *type;\n"
	    "\tTcl_Interp *interp;\n"
	    "\tTcl_Obj *cb;\n"
	    "};\n"
	    "\n"
	    "/* the handles of an interpreter, by name, and the next number */\n"
	    "struct table {\n"
	    "\tTcl_HashTable names;\n"
	    "\tunsigned long next;\n"
	    "};\n"
	    "\n"
	    "static struct table *\n"
	    "table_of(Tcl_Interp *interp)\n"
	    "{\n"
	    "\treturn Tcl_GetAssocData(interp, \"seatuya_ffi\", NULL);\n"
	    "}\n"
	    "\n"
	    "/* a new name for P, of the type TYPE; \"\" for NULL */\n"
	    "static Tcl_Obj *\n"
	    "name_of(Tcl_Interp *interp, const char *type, void *p)\n"
	    "{\n"
	    "\tstruct table *t = table_of(interp);\n"
	    "\tstruct entry *e;\n"
	    "\tTcl_HashEntry *h;\n"
	    "\tchar name[64];\n"
	    "\tint isnew;\n"
	    "\n"
	    "\tif (!p)\n"
	    "\t\treturn Tcl_NewObj();\n"
	    "\tsnprintf(name, sizeof name, \"%s%lu\", type, ++t->next);\n"
	    "\te = (struct entry *)ckalloc(sizeof *e);\n"
	    "\te->p = p;\n"
	    "\te->type = type;\n"
	    "\te->interp = interp;\n"
	    "\te->cb = NULL;\n"
	    "\th = Tcl_CreateHashEntry(&t->names, name, &isnew);\n"
	    "\tTcl_SetHashValue(h, e);\n"
	    "\treturn Tcl_NewStringObj(name, -1);\n"
	    "}\n"
	    "\n"
	    "/* the entry named by O, of the type TYPE; NULL, with an error, when\n"
	    "   there is none (unless MAY_BE_FREED, when the name may be gone) */\n"
	    "static struct entry *\n"
	    "entry_of(Tcl_Interp *interp, Tcl_Obj *o, const char *type, int may_be_freed)\n"
	    "{\n"
	    "\tstatic struct entry gone;\n"
	    "\tTcl_HashEntry *h = Tcl_FindHashEntry(&table_of(interp)->names, Tcl_GetString(o));\n"
	    "\tstruct entry *e = h ? Tcl_GetHashValue(h) : NULL;\n"
	    "\n"
	    "\tif (e && strcmp(e->type, type) == 0)\n"
	    "\t\treturn e;\n"
	    "\tif (may_be_freed && !e)\n"
	    "\t\treturn &gone;\n"
	    "\tTcl_SetObjResult(interp, Tcl_ObjPrintf(\"seatuya: \\\"%s\\\" is not a %s (or is freed)\",\n"
	    "\t    Tcl_GetString(o), type));\n"
	    "\tTcl_SetErrorCode(interp, \"SEATUYA\", \"HANDLE\", NULL);\n"
	    "\treturn NULL;\n"
	    "}\n"
	    "\n"
	    "/* the entry named by O, forgotten */\n"
	    "static void\n"
	    "forget(Tcl_Interp *interp, Tcl_Obj *o)\n"
	    "{\n"
	    "\tTcl_HashEntry *h = Tcl_FindHashEntry(&table_of(interp)->names, Tcl_GetString(o));\n"
	    "\tstruct entry *e;\n"
	    "\n"
	    "\tif (!h)\n"
	    "\t\treturn;\n"
	    "\te = Tcl_GetHashValue(h);\n"
	    "\tif (e->cb)\n"
	    "\t\tTcl_DecrRefCount(e->cb);\n"
	    "\tckfree((char *)e);\n"
	    "\tTcl_DeleteHashEntry(h);\n"
	    "}\n"
	    "\n"
	    "/* a string argument for C: NULL when it is empty */\n"
	    "static const char *\n"
	    "str_of(Tcl_Obj *o)\n"
	    "{\n"
	    "\tint n;\n"
	    "\tconst char *s = Tcl_GetStringFromObj(o, &n);\n"
	    "\treturn n ? s : NULL;\n"
	    "}\n",
	    NULL);
	if (bind_has_role(a, "array"))
		puts_(o,
		    "\n"
		    "/* the list O as uint16_t values, allocated, and how many */\n"
		    "static int\n"
		    "array_of(Tcl_Interp *interp, Tcl_Obj *o, uint16_t **out, int *count)\n"
		    "{\n"
		    "\tTcl_Obj **v;\n"
		    "\tint i, n, x;\n"
		    "\n"
		    "\tif (Tcl_ListObjGetElements(interp, o, &n, &v) != TCL_OK)\n"
		    "\t\treturn TCL_ERROR;\n"
		    "\t*out = (uint16_t *)ckalloc((unsigned)((n > 0 ? n : 1) * (int)sizeof **out));\n"
		    "\tfor (i = 0; i < n; i++) {\n"
		    "\t\tif (Tcl_GetIntFromObj(interp, v[i], &x) != TCL_OK || x < 0 || x > 65535) {\n"
		    "\t\t\tckfree((char *)*out);\n"
		    "\t\t\tTcl_SetObjResult(interp, Tcl_NewStringObj(\"seatuya: a data point is from 0 to 65535\", -1));\n"
		    "\t\t\treturn TCL_ERROR;\n"
		    "\t\t}\n"
		    "\t\t(*out)[i] = (uint16_t)x;\n"
		    "\t}\n"
		    "\t*count = n;\n"
		    "\treturn TCL_OK;\n"
		    "}\n");
	if (bind_has_role(a, "ctx"))
		puts_(o,
		    "\n"
		    "/* E with the command prefix CB kept, or none when CB is empty; E, the\n"
		    "   callback's ctx, or NULL for none */\n"
		    "static struct entry *\n"
		    "keep(struct entry *e, Tcl_Interp *interp, Tcl_Obj *cb)\n"
		    "{\n"
		    "\tint n;\n"
		    "\n"
		    "\tif (e->cb)\n"
		    "\t\tTcl_DecrRefCount(e->cb);\n"
		    "\te->cb = NULL;\n"
		    "\tif (Tcl_ListObjLength(NULL, cb, &n) != TCL_OK || n == 0)\n"
		    "\t\treturn NULL;\n"
		    "\te->cb = cb;\n"
		    "\te->interp = interp;\n"
		    "\tTcl_IncrRefCount(cb);\n"
		    "\treturn e;\n"
		    "}\n");

	/* a trampoline for each callback */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		const char *ctx = NULL;
		if (cb->kind != API_CALLBACK)
			continue;
		if (strcmp(cb->returns, "void") != 0)
			return fail(err, errlen, cb->name, cb->returns);
		for (j = 0; j < cb->nargs; j++)
			if (bind_is(&cb->args[j], "ctx"))
				ctx = cb->args[j].name;
		if (!ctx)
			return fail(err, errlen, cb->name, "a callback without ctx");
		putv(o, "\n/* ", cb->summary ? cb->summary : cb->name, ": the command prefix, with\n"
		    "   the arguments appended; an error goes to the background handler */\n"
		    "static void\ntrampoline_", cb->name, "(", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const char *ty = cb->args[j].type;
			putv(o, j ? ", " : "", ty, (ty[strlen(ty) - 1] == '*' ? "" : " "), cb->args[j].name,
			    NULL);
		}
		putv(o, ")\n{\n\tstruct entry *e = ", ctx, ";\n"
		    "\tTcl_Obj *c = Tcl_DuplicateObj(e->cb);\n"
		    "\tTcl_Interp *interp = e->interp;\n\n"
		    "\tTcl_IncrRefCount(c);\n", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, "\tTcl_ListObjAppendElement(NULL, c, ");
			if (bind_is(ca, "bytes"))
				putv(o, "Tcl_NewByteArrayObj(", ca->name, ", ", cb->args[j + 1].name, ")", NULL);
			else if (integral(ca->type))
				putv(o, "Tcl_NewIntObj((int)", ca->name, ")", NULL);
			else
				return fail(err, errlen, cb->name, ca->type);
			puts_(o, ");\n");
		}
		puts_(o, "\tTcl_Preserve(interp);\n"
		    "\tif (Tcl_EvalObjEx(interp, c, TCL_EVAL_GLOBAL) != TCL_OK)\n"
		    "\t\tTcl_BackgroundException(interp, TCL_ERROR);\n"
		    "\tTcl_Release(interp);\n"
		    "\tTcl_DecrRefCount(c);\n}\n");
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n/* ---- ", it->title, " ---- */\n", NULL);
		else if (it->kind == API_CALL && command(o, a, it, err, errlen) != 0)
			return -1;
	}

	/* the table's end, and the package's start */
	puts_(o,
	    "\n"
	    "/* the interpreter is deleted: its handles are freed, then the table */\n"
	    "static void\n"
	    "table_free(ClientData cd, Tcl_Interp *interp)\n"
	    "{\n"
	    "\tstruct table *t = cd;\n"
	    "\tTcl_HashSearch s;\n"
	    "\tTcl_HashEntry *h;\n"
	    "\n"
	    "\t(void)interp;\n"
	    "\tfor (h = Tcl_FirstHashEntry(&t->names, &s); h; h = Tcl_NextHashEntry(&s)) {\n"
	    "\t\tstruct entry *e = Tcl_GetHashValue(h);\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *h = &a->items[i];
		const char *f;
		if (h->kind != API_TYPEDEF || !(f = free_of(a, h)))
			continue;
		putv(o, "\t\tif (e->p && strcmp(e->type, \"", h->name, "\") == 0)\n\t\t\t", f, "(e->p);\n",
		    NULL);
	}
	puts_(o,
	    "\t\tif (e->cb)\n"
	    "\t\t\tTcl_DecrRefCount(e->cb);\n"
	    "\t\tckfree((char *)e);\n"
	    "\t}\n"
	    "\tTcl_DeleteHashTable(&t->names);\n"
	    "\tckfree((char *)t);\n"
	    "}\n"
	    "\n"
	    "/* load ./libseatuya_ffi.so Seatuya_ffi: the commands and constants */\n"
	    "int\n"
	    "Seatuya_ffi_Init(Tcl_Interp *interp)\n"
	    "{\n"
	    "\tstruct table *t;\n"
	    "\n"
	    "\tif (!Tcl_InitStubs(interp, \"8.6\", 0))\n"
	    "\t\treturn TCL_ERROR;\n"
	    "\tt = (struct table *)ckalloc(sizeof *t);\n"
	    "\tTcl_InitHashTable(&t->names, TCL_STRING_KEYS);\n"
	    "\tt->next = 0;\n"
	    "\tTcl_SetAssocData(interp, \"seatuya_ffi\", table_free, t);\n"
	    "\tif (!Tcl_CreateNamespace(interp, \"::seatuya_ffi\", NULL, NULL))\n"
	    "\t\treturn TCL_ERROR;\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\tTcl_SetVar2Ex(interp, \"::seatuya_ffi::", it->name, "\", NULL, Tcl_NewIntObj(",
			    it->value, "), 0);\n", NULL);
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "\tTcl_SetVar2Ex(interp, \"::seatuya_ffi::", it->values[j].name,
				    "\", NULL, Tcl_NewIntObj(", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "), 0);\n");
			}
		else if (it->kind == API_CALL)
			putv(o, "\tTcl_CreateObjCommand(interp, \"::seatuya_ffi::", it->name, "\", cmd_", it->name,
			    ", NULL, NULL);\n", NULL);
	}
	puts_(o, "\treturn Tcl_PkgProvide(interp, \"seatuya_ffi\", tuya_version());\n}\n");
	return 0;
}
