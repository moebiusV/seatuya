/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_guile.c -- genapi's writer of the raw layer of the Guile binding,
 * bindings/guile/seatuya/ffi.scm (writer "guile"): the module (seatuya
 * ffi), in Scheme alone, over Guile's (system foreign): no C to build.
 * For each call of the description a procedure under its C name, and
 * every constant and enum member as a variable.  The arguments' roles are
 * applied as the other writers apply them; out arguments are returned
 * after the result as multiple values; bytes and a filled buffer are
 * bytevectors, the buffer given by its size; an array is a list of
 * integers.  A string argument is a string, #f or "" passed as NULL; a
 * string result is copied, #f for NULL where the call may return NULL
 * (else "").  Handles are pointers, freed by their free call (nothing
 * frees them for you here: the idiomatic layer does).  A callback is a
 * pointer made with make-NAME from a procedure, which its maker must keep
 * while the callback is set.  The library is $SEATUYA_LIB, or
 * libseatuya.so.2.  The idiomatic layer is seatuya.scm, by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "guile: %s: no conversion for \"%s\"", name, type);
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

/* the C type T as (system foreign) names it */
static int
ftype(struct out *o, const struct api *a, const char *t)
{
	if (strcmp(t, "void") == 0)
		puts_(o, "void");
	else if (strcmp(t, "int") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		puts_(o, "int");
	else if (strcmp(t, "int32_t") == 0)
		puts_(o, "int32");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(o, "uint16");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(o, "intptr_t");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "uint8");
	else if (strcmp(t, "double") == 0)
		puts_(o, "double");
	else if (strchr(t, '*') || callback_of(a, t))
		puts_(o, "'*");
	else
		return -1;
	return 0;
}

/* an argument the procedure does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer");
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nouts = 0, k;
	int none = it->result == API_RESULT_NONE;
	const char *t = it->returns;

	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			nouts++;

	putv(o, "\n;; ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, ";; Deprecated: ", it->deprecated, ".\n", NULL);
	putv(o, "(define %", it->name, " (fn \"", it->name, "\" ", NULL);
	if (ftype(o, a, t) != 0)
		return fail(err, errlen, it->name, t);
	puts_(o, " (list");
	for (i = 0; i < it->nargs; i++) {
		puts_(o, " ");
		if (ftype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
	}
	putv(o, ")))\n(define (", it->name, NULL);
	for (i = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			putv(o, " ", it->args[i].name, NULL);
	puts_(o, ")\n  (let* (");

	/* what the call needs made first */
	k = 0;
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name;
		if (bind_is(ar, "out"))
			putv(o, k++ ? "\n         " : "", "(o-", nm, " (make-bytevector (sizeof '*) 0))", NULL);
		else if (bind_is(ar, "buffer"))
			putv(o, k++ ? "\n         " : "", "(b-", nm, " (make-bytevector (max 1 ",
			    it->args[i + 1].name, ") 0))", NULL);
		else if (bind_is(ar, "array"))
			putv(o, k++ ? "\n         " : "", "(a-", nm, " (u16-list->bytevector ", nm, "))", NULL);
		else if (strcmp(ar->type, "const char *") == 0 && !ar->role)
			putv(o, k++ ? "\n         " : "", "(s-", nm, " (str->ptr ", nm, "))", NULL);
	}
	putv(o, k ? "\n         " : "", "(rv (%", it->name, NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name;
		puts_(o, " ");
		if (bind_is(ar, "out"))
			putv(o, "(bytevector->pointer o-", nm, ")", NULL);
		else if (bind_is(ar, "buffer"))
			putv(o, "(bytevector->pointer b-", nm, ")", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "(max 1 ", nm, ")", NULL);
		else if (bind_is(ar, "bytes"))
			putv(o, "(bytes->ptr ", nm, ")", NULL);
		else if (bind_is(ar, "len"))
			putv(o, "(bytevector-length ", it->args[i - 1].name, ")", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "(bytevector->pointer a-", nm, ")", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "(length ", it->args[i - 1].name, ")", NULL);
		else if (strcmp(ar->type, "const char *") == 0)
			putv(o, "s-", nm, NULL);
		else
			puts_(o, nm);
	}
	puts_(o, ")))\n");

	/* the result, then the outs */
	puts_(o, nouts ? "    (values" : "   ");
	if (!none) {
		puts_(o, " ");
		if (it->result == API_RESULT_NEW)
			puts_(o, "rv");
		else if (strcmp(t, "const char *") == 0)
			puts_(o, it->null ? "(ptr->str rv)" : "(or (ptr->str rv) \"\")");
		else if (strcmp(t, "bool") == 0)
			puts_(o, "(not (zero? rv))");
		else
			puts_(o, "rv");
	} else if (!nouts)
		puts_(o, " *unspecified*");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "out")) {
			if (strcmp(ar->type, "const char **") == 0)
				putv(o, " (or (ptr->str (dereference-pointer (bytevector->pointer o-", ar->name, "))) \"\")", NULL);
			else if (handle_of(a, ar->type, "**"))
				putv(o, " (dereference-pointer (bytevector->pointer o-", ar->name, "))", NULL);
			else
				putv(o, " (bytevector-s32-native-ref o-", ar->name, " 0)", NULL);
		} else if (bind_is(ar, "buffer"))
			putv(o, " (bv-head b-", ar->name, " rv)", NULL);
	}
	puts_(o, nouts ? ")))\n" : "))\n");
	return 0;
}

int
bind_guile(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    ";;; ffi.scm -- the raw layer of seatuya's Guile binding: (seatuya ffi).\n"
	    ";;; ", bind_made(), "\n"
	    ";;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    ";;;\n"
	    ";;; Every call of libseatuya (seatuya(3)) under its C name, over (system\n"
	    ";;; foreign), and every constant and enum member as a variable.  Out\n"
	    ";;; arguments come back after the result as multiple values; bytes and a\n"
	    ";;; buffer the call fills are bytevectors, the buffer given by its size;\n"
	    ";;; an array is a list.  A string argument #f or \"\" is passed as NULL; a\n"
	    ";;; string result is copied, #f for NULL where the call may return NULL.\n"
	    ";;; Handles are pointers, freed by their free call alone.  A callback is a\n"
	    ";;; pointer made with make-NAME from a procedure; keep the pointer while\n"
	    ";;; the callback is set.  The library is $SEATUYA_LIB, or libseatuya.so.2.\n"
	    ";;; The idiomatic layer is (seatuya).\n"
	    "\n"
	    "(define-module (seatuya ffi)\n"
	    "  #:use-module (rnrs bytevectors)\n"
	    "  #:use-module (system foreign)\n"
	    "  #:export (",
	    NULL);
	{
		size_t col = 13, n;
		const char *first = "";
		for (i = 0; i < a->nitems; i++) {
			const struct api_item *it = &a->items[i];
			const char *names[64];
			size_t nn = 0;
			if (it->kind == API_CALL || it->kind == API_CONST)
				names[nn++] = it->name;
			else if (it->kind == API_ENUM)
				for (j = 0; j < it->nvalues && nn < 64; j++)
					names[nn++] = it->values[j].name;
			else if (it->kind == API_CALLBACK) {
				static char mk[128];
				snprintf(mk, sizeof mk, "make-%s", it->name);
				names[nn++] = mk;
			}
			for (j = 0; j < nn; j++) {
				n = strlen(names[j]);
				if (col + n + 1 > 78) {
					puts_(o, "\n            ");
					col = 12;
					first = "";
				}
				putv(o, first, names[j], NULL);
				col += n + strlen(first);
				first = " ";
			}
		}
	}
	puts_(o,
	    "))\n"
	    "\n"
	    "(define lib (dynamic-link (or (getenv \"SEATUYA_LIB\") \"libseatuya.so.2\")))\n"
	    "\n"
	    "(define (fn name ret args)\n"
	    "  (pointer->procedure ret (dynamic-func name lib) args))\n"
	    "\n"
	    ";; a string argument: NULL for #f or \"\"\n"
	    "(define (str->ptr s)\n"
	    "  (if (or (not s) (string-null? s)) %null-pointer (string->pointer s \"UTF-8\")))\n"
	    "\n"
	    ";; a string the library returned, copied; #f for NULL\n"
	    "(define (ptr->str p)\n"
	    "  (if (null-pointer? p) #f (pointer->string p -1 \"UTF-8\")))\n"
	    "\n"
	    ";; a bytevector (or a string, as UTF-8) for C\n"
	    "(define (bytes->ptr b)\n"
	    "  (bytevector->pointer (if (string? b) (string->utf8 b) b)))\n"
	    "\n"
	    ";; the first N bytes of BV, copied (none when N < 1)\n"
	    "(define (bv-head bv n)\n"
	    "  (let ((r (make-bytevector (max 0 n))))\n"
	    "    (when (> n 0) (bytevector-copy! bv 0 r 0 n))\n"
	    "    r))\n"
	    "\n"
	    ";; N bytes at the pointer P, copied (none for NULL or N < 1)\n"
	    "(define (ptr-bytes p n)\n"
	    "  (if (or (null-pointer? p) (< n 1))\n"
	    "      (make-bytevector 0)\n"
	    "      (bv-head (pointer->bytevector p n) n)))\n");
	if (bind_has_role(a, "array"))
		puts_(o,
		    "\n"
		    ";; a list of numbers from 0 to 65535 as uint16_t values\n"
		    "(define (u16-list->bytevector l)\n"
		    "  (let ((bv (make-bytevector (max 2 (* 2 (length l))) 0)))\n"
		    "    (let loop ((l l) (i 0))\n"
		    "      (unless (null? l)\n"
		    "        (bytevector-u16-native-set! bv i (car l))\n"
		    "        (loop (cdr l) (+ i 2))))\n"
		    "    bv))\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CALLBACK) {
			putv(o, "\n;; ", it->summary ? it->summary : it->name, ": a C pointer that calls\n"
			    ";; (PROC", NULL);
			for (j = 0; j < it->nargs; j++)
				if (!bind_is(&it->args[j], "ctx") && !bind_is(&it->args[j], "len"))
					putv(o, " ", it->args[j].name, NULL);
			putv(o, "), bytes as a bytevector; keep it while it is set\n"
			    "(define (make-", it->name, " proc)\n  (procedure->pointer ", NULL);
			if (ftype(o, a, it->returns) != 0)
				return fail(err, errlen, it->name, it->returns);
			puts_(o, "\n    (lambda (");
			for (j = 0; j < it->nargs; j++)
				putv(o, j ? " " : "", it->args[j].name, NULL);
			puts_(o, ")\n      (proc");
			for (j = 0; j < it->nargs; j++) {
				const struct api_arg *ca = &it->args[j];
				if (bind_is(ca, "ctx") || bind_is(ca, "len"))
					continue;
				if (bind_is(ca, "bytes"))
					putv(o, " (ptr-bytes ", ca->name, " ", it->args[j + 1].name, ")", NULL);
				else
					putv(o, " ", ca->name, NULL);
			}
			puts_(o, "))\n    (list");
			for (j = 0; j < it->nargs; j++) {
				puts_(o, " ");
				if (ftype(o, a, it->args[j].type) != 0)
					return fail(err, errlen, it->name, it->args[j].type);
			}
			puts_(o, ")))\n");
		} else if (it->kind == API_CONST)
			putv(o, "\n(define ", it->name, " ", it->value, ")\n", NULL);
		else if (it->kind == API_ENUM) {
			putv(o, "\n;; enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "(define ", it->values[j].name, " ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ")\n");
			}
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n;; ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
