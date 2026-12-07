/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_r.c -- genapi's writers of the raw layer of the R binding, two
 * files: bindings/r/seatuya_ffi.c (writer "rc"), the .Call glue, one C
 * function seatuya_ffi_NAME per call of the description; and
 * bindings/r/seatuya_ffi.R (writer "r"), the environment seatuya_ffi that
 * holds an R function NAME for each, and the constants and enums.  The
 * arguments' roles are applied as the other writers apply them (an out
 * argument returned after the result, in a list; bytes as one raw
 * vector; a filled buffer given by its size and returned as a raw
 * vector; an array as one integer vector), and each string's owner is
 * respected (a caller string copied, then freed once).  A handle is an
 * external pointer whose finalizer frees it with its own free function;
 * that call clears it, so a second free does nothing.  A callback is an R
 * function, kept in the handle's protected slot while it is set.  The
 * idiomatic layer is seatuya.R, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static const struct api_item *
callback_of(const struct api *a, const char *t)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the typedef T names with STARS stars after it ("const " allowed), or NULL */
static const struct api_item *
handle_of(const struct api *a, const char *t, const char *stars)
{
	size_t i, n;
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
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
	size_t i, n;

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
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

/* 1 when IT frees a handle: a call some call names as its free, or NAME_free */
static int
is_free(const struct api *a, const struct api_item *it)
{
	size_t i;

	if (it->nargs != 1 || !handle_of(a, it->args[0].type, "*"))
		return 0;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && a->items[i].free_fn
		    && strcmp(a->items[i].free_fn, it->name) == 0)
			return 1;
	return free_of(a, handle_of(a, it->args[0].type, "*")) == it->name;
}

static int
integral(const char *t)
{
	return strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'));
}

/* an argument the R function does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

/* 1 when the call returns more than its result */
static size_t
outs(const struct api_item *it)
{
	size_t i, n = 0;
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer")
		    || bind_is(&it->args[i], "frame"))
			n++;
	return n;
}

/* NAME as an R argument: R's reserved words get an underscore */
static void
rname(struct out *o, const char *name)
{
	static const char *const reserved[] = {
		"if", "else", "repeat", "while", "function", "for", "next", "break",
		"TRUE", "FALSE", "NULL", "Inf", "NaN", "NA", "in",
	};
	size_t i;

	puts_(o, name);
	for (i = 0; i < sizeof reserved / sizeof *reserved; i++)
		if (strcmp(name, reserved[i]) == 0)
			puts_(o, "_");
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "r: %s: no conversion for \"%s\"", name, type);
	return -1;
}

/* ---- the C glue ---- */

static int
glue(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = outs(it);
	int first = 1, freeing = is_free(a, it);
	int none = it->result == API_RESULT_NONE;
	const char *rt = it->returns;

	putv(o, "\n/* ", it->summary ? it->summary : it->name, " */\nSEXP seatuya_ffi_", it->name, "(",
	    NULL);
	for (i = 0; i < it->nargs; i++) {
		if (skipped(&it->args[i]))
			continue;
		putv(o, first ? "" : ", ", "SEXP s_", it->args[i].name, NULL);
		first = 0;
	}
	puts_(o, first ? "void)\n{\n" : ")\n{\n");

	/* a string the caller frees reaches R already freed: nothing to do */
	for (i = 0; i < it->nargs; i++)
		if (strcmp(it->args[i].type, "char *") == 0 && !it->args[i].role) {
			putv(o, "\t(void)s_", it->args[i].name, ";\n"
			    "\t/* the strings R holds are copies, freed already */\n"
			    "\treturn R_NilValue;\n}\n", NULL);
			return 0;
		}

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *t = ar->type, *n = ar->name;
		const struct api_item *h;

		if (bind_is(ar, "ctx") || bind_is(ar, "len") || bind_is(ar, "count"))
			continue;
		if (bind_is(ar, "out")) {
			if (strcmp(t, "const char **") == 0)
				putv(o, "\tconst char *c_", n, " = NULL;\n", NULL);
			else if ((h = handle_of(a, t, "**")))
				putv(o, "\t", h->name, " *c_", n, " = NULL;\n", NULL);
			else if (strncmp(t, "enum ", 5) == 0 && strchr(t, '*')) {
				size_t k = (size_t)(strchr(t, '*') - t);
				puts_(o, "\t");
				put(o, t, k);
				putv(o, "c_", n, " = 0;\n", NULL);
			} else
				return fail(err, errlen, it->name, t);
		} else if (bind_is(ar, "buffer"))
			putv(o, "\tint c_", it->args[i + 1].name, " = int_of(s_", it->args[i + 1].name, ", \"",
			    it->args[i + 1].name, "\");\n"
			    "\tunsigned char *c_", n, " = (unsigned char *)R_alloc((size_t)(c_",
			    it->args[i + 1].name, " > 1 ? c_", it->args[i + 1].name, " : 1), 1);\n", NULL);
		else if (bind_is(ar, "cap"))
			continue;
		else if (bind_is(ar, "frame"))
			putv(o, "\tunsigned char *c_", n, " = (unsigned char *)R_alloc(1024, 1);\n", NULL);
		else if (bind_is(ar, "bytes"))
			putv(o, "\tint c_", it->args[i + 1].name, " = 0;\n"
			    "\tunsigned char *c_", n, " = bytes_of(s_", n, ", &c_", it->args[i + 1].name,
			    ", \"", n, "\");\n", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "\tint c_", it->args[i + 1].name, " = 0;\n"
			    "\tuint16_t *c_", n, " = array_of(s_", n, ", &c_", it->args[i + 1].name, ", \"", n,
			    "\");\n", NULL);
		else if ((h = handle_of(a, t, "*"))) {
			if (freeing)
				putv(o, "\t", h->name, " *c_", n, " = handle_of(s_", n, ", \"", h->name,
				    "\", 1);\n\tif (!c_", n, ")\n\t\treturn R_NilValue;\n", NULL);
			else
				putv(o, "\t", h->name, " *c_", n, " = handle_of(s_", n, ", \"", h->name,
				    "\", 0);\n", NULL);
		} else if (callback_of(a, t))
			putv(o, "\t", t, " c_", n, " = Rf_isNull(s_", n, ") ? NULL : trampoline_", t, ";\n",
			    NULL);
		else if (strcmp(t, "const char *") == 0)
			putv(o, "\tconst char *c_", n, " = str_of(s_", n, ", \"", n, "\");\n", NULL);
		else if (strcmp(t, "bool") == 0)
			putv(o, "\tbool c_", n, " = bool_of(s_", n, ", \"", n, "\");\n", NULL);
		else if (strcmp(t, "double") == 0)
			putv(o, "\tdouble c_", n, " = real_of(s_", n, ", \"", n, "\");\n", NULL);
		else if (integral(t))
			putv(o, "\t", t, " c_", n, " = (", t, ")int_of(s_", n, ", \"", n, "\");\n", NULL);
		else
			return fail(err, errlen, it->name, t);
	}

	/* the call */
	if (none)
		puts_(o, "\t");
	else if (it->result == API_RESULT_NEW || it->result == API_RESULT_CALLER)
		putv(o, "\t", rt, (rt[strlen(rt) - 1] == '*' ? "" : " "), "r = ", NULL);
	else if (strcmp(rt, "const char *") == 0 || strcmp(rt, "bool") == 0 || strcmp(rt, "intptr_t") == 0
	    || strcmp(rt, "double") == 0 || integral(rt))
		putv(o, "\t", rt, (rt[strlen(rt) - 1] == '*' ? "" : " "), "r = ", NULL);
	else
		return fail(err, errlen, it->name, rt);
	putv(o, it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		puts_(o, i ? ", " : "");
		if (bind_is(ar, "out"))
			putv(o, "&c_", n, NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "c_", n, NULL);
		else if (bind_is(ar, "ctx")) {
			/* the callback's R function, or NULL */
			size_t j;
			const char *cb = NULL;
			for (j = 0; j < it->nargs; j++)
				if (callback_of(a, it->args[j].type))
					cb = it->args[j].name;
			if (cb)
				putv(o, "Rf_isNull(s_", cb, ") ? NULL : (void *)s_", cb, NULL);
			else
				puts_(o, "NULL");
		} else
			putv(o, "c_", n, NULL);
	}
	puts_(o, ");\n");

	/* after it */
	if (freeing)
		putv(o, "\tR_ClearExternalPtr(s_", it->args[0].name, ");\n"
		    "\tR_SetExternalPtrProtected(s_", it->args[0].name, ", R_NilValue);\n", NULL);
	for (i = 0; i < it->nargs; i++)
		if (callback_of(a, it->args[i].type))
			putv(o, "\t/* the function is kept while it is set */\n"
			    "\tR_SetExternalPtrProtected(s_", it->args[0].name, ", s_", it->args[i].name, ");\n",
			    NULL);

	/* the result */
	puts_(o, "\tSEXP v = PROTECT(");
	if (none)
		puts_(o, "R_NilValue");
	else if (it->result == API_RESULT_CALLER)
		puts_(o, "take(r)");
	else if (it->result == API_RESULT_NEW) {
		if (!it->free_fn)
			return fail(err, errlen, it->name, rt);
		putv(o, "wrap(r, \"", handle_of(a, rt, "*")->name, "\", fin_", it->free_fn, ")", NULL);
	} else if (strcmp(rt, "const char *") == 0)
		puts_(o, "r ? Rf_mkString(r) : R_NilValue");
	else if (strcmp(rt, "bool") == 0)
		puts_(o, "Rf_ScalarLogical(r ? TRUE : FALSE)");
	else if (strcmp(rt, "intptr_t") == 0 || strcmp(rt, "double") == 0)
		puts_(o, "Rf_ScalarReal((double)r)");
	else
		puts_(o, "Rf_ScalarInteger((int)r)");
	puts_(o, ");\n");

	if (nout == 0) {
		puts_(o, "\tUNPROTECT(1);\n\treturn v;\n}\n");
		return 0;
	}
	{
		size_t k = 0, n = nout + (none ? 0 : 1);
		putv(o, "\tSEXP l = PROTECT(Rf_allocVector(VECSXP, ", NULL);
		putd(o, (long)n);
		putv(o, "));\n\tSEXP nm = PROTECT(Rf_allocVector(STRSXP, ", NULL);
		putd(o, (long)n);
		puts_(o, "));\n");
		if (!none) {
			puts_(o, "\tSET_VECTOR_ELT(l, 0, v);\n\tSET_STRING_ELT(nm, 0, Rf_mkChar(\"value\"));\n");
			k = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const char *n2 = ar->name;
			const struct api_item *h;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			puts_(o, "\tSET_VECTOR_ELT(l, ");
			putd(o, (long)k);
			puts_(o, ", ");
			if (bind_is(ar, "out") && (h = handle_of(a, ar->type, "**"))) {
				const char *f = free_of(a, h);
				if (!f)
					return fail(err, errlen, it->name, ar->type);
				putv(o, "wrap(c_", n2, ", \"", h->name, "\", fin_", f, ")", NULL);
			} else if (bind_is(ar, "out") && strcmp(ar->type, "const char **") == 0)
				putv(o, "(c_", n2, " ? Rf_mkString(c_", n2, ") : R_NilValue)", NULL);
			else if (bind_is(ar, "out"))
				putv(o, "Rf_ScalarInteger((int)c_", n2, ")", NULL);
			else
				putv(o, "raw_of(c_", n2, ", r)", NULL);
			puts_(o, ");\n\tSET_STRING_ELT(nm, ");
			putd(o, (long)k);
			putv(o, ", Rf_mkChar(\"", n2, "\"));\n", NULL);
			k++;
		}
		puts_(o, "\tRf_setAttrib(l, R_NamesSymbol, nm);\n\tUNPROTECT(3);\n\treturn l;\n}\n");
	}
	return 0;
}

int
bind_rc(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/*\n"
	    " * seatuya_ffi.c -- the raw layer of seatuya's R binding: the .Call glue.\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * seatuya_ffi_NAME calls NAME of libseatuya (seatuya(3)); seatuya_ffi.R\n"
	    " * holds the R functions that call these.  A handle is an external\n"
	    " * pointer tagged with its type, freed by its finalizer unless its free\n"
	    " * call has cleared it; a string the caller must free is copied and\n"
	    " * freed here; bytes and buffers are raw vectors.  R CMD SHLIB, with\n"
	    " * -lseatuya, builds it.\n"
	    " */\n"
	    "#include <stdbool.h>\n"
	    "#include <stdint.h>\n"
	    "#include <string.h>\n"
	    "\n"
	    "#include <R.h>\n"
	    "#include <Rinternals.h>\n"
	    "\n"
	    "#include <seatuya/seatuya.h>\n"
	    "\n"
	    "static int\n"
	    "int_of(SEXP s, const char *what)\n"
	    "{\n"
	    "\tint v = Rf_asInteger(s);\n"
	    "\tif (v == NA_INTEGER)\n"
	    "\t\tRf_error(\"seatuya: %s must be a whole number\", what);\n"
	    "\treturn v;\n"
	    "}\n"
	    "\n",
	    NULL);
	if (bind_has_type(a, "double"))
		putv(o,
	    "static double\n"
	    "real_of(SEXP s, const char *what)\n"
	    "{\n"
	    "\tdouble v = Rf_asReal(s);\n"
	    "\tif (ISNA(v))\n"
	    "\t\tRf_error(\"seatuya: %s must be a number\", what);\n"
	    "\treturn v;\n"
	    "}\n"
	    "\n",
	    NULL);
	if (bind_has_type(a, "bool"))
		putv(o,
	    "static bool\n"
	    "bool_of(SEXP s, const char *what)\n"
	    "{\n"
	    "\tint v = Rf_asLogical(s);\n"
	    "\tif (v == NA_LOGICAL)\n"
	    "\t\tRf_error(\"seatuya: %s must be TRUE or FALSE\", what);\n"
	    "\treturn v != 0;\n"
	    "}\n"
	    "\n",
	    NULL);
	putv(o,
	    "/* a string, or NULL for NULL or NA */\n"
	    "static const char *\n"
	    "str_of(SEXP s, const char *what)\n"
	    "{\n"
	    "\tif (Rf_isNull(s))\n"
	    "\t\treturn NULL;\n"
	    "\tif (!Rf_isString(s) || LENGTH(s) != 1)\n"
	    "\t\tRf_error(\"seatuya: %s must be one string\", what);\n"
	    "\tif (STRING_ELT(s, 0) == NA_STRING)\n"
	    "\t\treturn NULL;\n"
	    "\treturn Rf_translateCharUTF8(STRING_ELT(s, 0));\n"
	    "}\n"
	    "\n"
	    "/* a raw vector (or one string) as bytes, copied; NULL is none */\n"
	    "static unsigned char *\n"
	    "bytes_of(SEXP s, int *len, const char *what)\n"
	    "{\n"
	    "\tunsigned char *p;\n"
	    "\tconst char *t;\n"
	    "\n"
	    "\t*len = 0;\n"
	    "\tif (Rf_isNull(s))\n"
	    "\t\treturn NULL;\n"
	    "\tif (TYPEOF(s) == RAWSXP) {\n"
	    "\t\t*len = LENGTH(s);\n"
	    "\t\tp = (unsigned char *)R_alloc((size_t)*len + 1, 1);\n"
	    "\t\tmemcpy(p, RAW(s), (size_t)*len);\n"
	    "\t\treturn p;\n"
	    "\t}\n"
	    "\tif ((t = str_of(s, what)) == NULL)\n"
	    "\t\treturn NULL;\n"
	    "\t*len = (int)strlen(t);\n"
	    "\tp = (unsigned char *)R_alloc((size_t)*len + 1, 1);\n"
	    "\tmemcpy(p, t, (size_t)*len);\n"
	    "\treturn p;\n"
	    "}\n"
	    "\n"
	    "/* an integer vector as uint16_t values */\n"
	    "static uint16_t *\n"
	    "array_of(SEXP s, int *count, const char *what)\n"
	    "{\n"
	    "\tuint16_t *p;\n"
	    "\tint i;\n"
	    "\n"
	    "\t*count = 0;\n"
	    "\tif (Rf_isNull(s))\n"
	    "\t\treturn NULL;\n"
	    "\ts = PROTECT(Rf_coerceVector(s, INTSXP));\n"
	    "\t*count = LENGTH(s);\n"
	    "\tp = (uint16_t *)R_alloc((size_t)(*count > 0 ? *count : 1), sizeof *p);\n"
	    "\tfor (i = 0; i < *count; i++) {\n"
	    "\t\tif (INTEGER(s)[i] == NA_INTEGER || INTEGER(s)[i] < 0 || INTEGER(s)[i] > 65535) {\n"
	    "\t\t\tUNPROTECT(1);\n"
	    "\t\t\tRf_error(\"seatuya: %s must hold numbers from 0 to 65535\", what);\n"
	    "\t\t}\n"
	    "\t\tp[i] = (uint16_t)INTEGER(s)[i];\n"
	    "\t}\n"
	    "\tUNPROTECT(1);\n"
	    "\treturn p;\n"
	    "}\n"
	    "\n"
	    "/* the first N bytes of P as a raw vector (none when N < 1) */\n"
	    "static SEXP\n"
	    "raw_of(const unsigned char *p, int n)\n"
	    "{\n"
	    "\tSEXP r = Rf_allocVector(RAWSXP, n > 0 ? n : 0);\n"
	    "\tif (n > 0)\n"
	    "\t\tmemcpy(RAW(r), p, (size_t)n);\n"
	    "\treturn r;\n"
	    "}\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "/* a string the caller frees: copied, then freed */\n"
	    "static SEXP\n"
	    "take(char *s)\n"
	    "{\n"
	    "\tSEXP r;\n"
	    "\tif (!s)\n"
	    "\t\treturn R_NilValue;\n"
	    "\tr = PROTECT(Rf_mkString(s));\n"
	    "\ttuya_free_string(s);\n"
	    "\tUNPROTECT(1);\n"
	    "\treturn r;\n"
	    "}\n"
	    "\n",
	    NULL);
	putv(o,
	    "/* the handle in S, of the type TYPE; NULL only when MAY_BE_FREED */\n"
	    "static void *\n"
	    "handle_of(SEXP s, const char *type, int may_be_freed)\n"
	    "{\n"
	    "\tvoid *p;\n"
	    "\tSEXP tag;\n"
	    "\n"
	    "\tif (TYPEOF(s) != EXTPTRSXP)\n"
	    "\t\tRf_error(\"seatuya: a %s handle was expected\", type);\n"
	    "\ttag = R_ExternalPtrTag(s);\n"
	    "\tif (tag != R_NilValue && (TYPEOF(tag) != SYMSXP || strcmp(CHAR(PRINTNAME(tag)), type) != 0))\n"
	    "\t\tRf_error(\"seatuya: a %s handle was expected\", type);\n"
	    "\tp = R_ExternalPtrAddr(s);\n"
	    "\tif (!p && !may_be_freed)\n"
	    "\t\tRf_error(\"seatuya: the %s handle is freed\", type);\n"
	    "\treturn p;\n"
	    "}\n"
	    "\n"
	    "/* P as an external pointer tagged TYPE, freed by FIN; NULL is NULL */\n"
	    "static SEXP\n"
	    "wrap(void *p, const char *type, R_CFinalizer_t fin)\n"
	    "{\n"
	    "\tSEXP r;\n"
	    "\tif (!p)\n"
	    "\t\treturn R_NilValue;\n"
	    "\tr = PROTECT(R_MakeExternalPtr(p, Rf_install(type), R_NilValue));\n"
	    "\tR_RegisterCFinalizerEx(r, fin, TRUE);\n"
	    "\tUNPROTECT(1);\n"
	    "\treturn r;\n"
	    "}\n",
	    NULL);

	/* a finalizer for each free call */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALL || !is_free(a, it))
			continue;
		putv(o, "\nstatic void\nfin_", it->name, "(SEXP s)\n{\n"
		    "\tvoid *p = R_ExternalPtrAddr(s);\n"
		    "\tif (!p)\n\t\treturn;\n"
		    "\tR_ClearExternalPtr(s);\n"
		    "\tR_SetExternalPtrProtected(s, R_NilValue);\n"
		    "\t", it->name, "(p);\n}\n", NULL);
	}

	/* a trampoline for each callback: the R function is its ctx */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		size_t nr = 0;
		const char *ctx = NULL;
		if (cb->kind != API_CALLBACK)
			continue;
		if (strcmp(cb->returns, "void") != 0)
			return fail(err, errlen, cb->name, cb->returns);
		putv(o, "\n/* ", cb->summary ? cb->summary : cb->name, ": calls the R function;\n"
		    "   an error in it is reported and goes no further */\n"
		    "static void\ntrampoline_", cb->name, "(", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const char *t = cb->args[j].type;
			putv(o, j ? ", " : "", t, (t[strlen(t) - 1] == '*' ? "" : " "), cb->args[j].name, NULL);
			if (bind_is(&cb->args[j], "ctx"))
				ctx = cb->args[j].name;
			else if (!bind_is(&cb->args[j], "len"))
				nr++;
		}
		if (!ctx)
			return fail(err, errlen, cb->name, "a callback without ctx");
		puts_(o, ")\n{\n\tSEXP call = PROTECT(Rf_allocList(");
		putd(o, (long)nr + 1);
		putv(o, "));\n\tSEXP p = call;\n\tint bad = 0;\n\n"
		    "\tSET_TYPEOF(call, LANGSXP);\n"
		    "\tSETCAR(p, (SEXP)", ctx, ");\n", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, "\tp = CDR(p);\n\tSETCAR(p, ");
			if (bind_is(ca, "bytes"))
				putv(o, "raw_of(", ca->name, ", ", cb->args[j + 1].name, ")", NULL);
			else if (integral(ca->type))
				putv(o, "Rf_ScalarInteger((int)", ca->name, ")", NULL);
			else
				return fail(err, errlen, cb->name, ca->type);
			puts_(o, ");\n");
		}
		puts_(o, "\tR_tryEval(call, R_GlobalEnv, &bad);\n\tUNPROTECT(1);\n}\n");
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n/* ---- ", it->title, " ---- */\n", NULL);
		else if (it->kind == API_CALL && glue(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}

/* ---- the R functions ---- */

int
bind_r(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	(void)err;
	(void)errlen;
	putv(o,
	    "# seatuya_ffi.R -- the raw layer of seatuya's R binding: seatuya_ffi.\n"
	    "# ", bind_made(), "\n"
	    "# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "#\n"
	    "# The environment seatuya_ffi holds every call of libseatuya (seatuya(3))\n"
	    "# under its C name, through the .Call glue of seatuya_ffi.c, and every\n"
	    "# constant; each enum is also a named integer vector (Protocol[[\"V35\"]]).\n"
	    "# The arguments are the C call's, except: an out argument is not passed\n"
	    "# but returned, with the result as \"value\", in a named list; bytes are\n"
	    "# one raw vector; a buffer the call fills is given by its size (default\n"
	    "# 4096) and returned as a raw vector; an array is one integer vector; a\n"
	    "# callback is an R function, and its ctx is not given.  A handle is an\n"
	    "# external pointer, freed when it is collected unless freed before.  A\n"
	    "# string the caller must free is copied and freed in the glue.  The\n"
	    "# idiomatic layer is seatuya.R.\n"
	    "\n"
	    "seatuya_ffi <- new.env()\n"
	    "\n"
	    "local({\n"
	    "  F <- seatuya_ffi\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\n  F$", it->name, " <- ", it->value, "L\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n  # enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  F$", it->values[j].name, " <- ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "L\n");
			}
			puts_(o, "  F$");
			bind_camel(o, it->name);
			puts_(o, " <- c(\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    ", it->values[j].name + cut, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, j + 1 < it->nvalues ? "L,\n" : "L\n");
			}
			puts_(o, "  )\n");
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		int first = 1;
		if (it->kind == API_SECTION) {
			putv(o, "\n  # ---- ", it->title, " ----\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "\n  # ", it->summary ? it->summary : it->name, "\n", NULL);
		if (it->deprecated)
			putv(o, "  # Deprecated: ", it->deprecated, ".\n", NULL);
		putv(o, "  F$", it->name, " <- function(", NULL);
		for (j = 0; j < it->nargs; j++) {
			if (skipped(&it->args[j]))
				continue;
			puts_(o, first ? "" : ", ");
			first = 0;
			rname(o, it->args[j].name);
			if (bind_is(&it->args[j], "cap"))
				puts_(o, " = 4096L");
		}
		putv(o, ")\n    .Call(\"seatuya_ffi_", it->name, "\"", NULL);
		for (j = 0; j < it->nargs; j++) {
			if (skipped(&it->args[j]))
				continue;
			puts_(o, ", ");
			rname(o, it->args[j].name);
		}
		puts_(o, ")\n");
	}
	puts_(o, "})\n");
	return 0;
}
