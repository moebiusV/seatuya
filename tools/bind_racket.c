/*
 * bind_racket.c -- genapi's writer of the raw layer of the Racket
 * binding, bindings/racket/seatuya/ffi.rkt (writer "racket"): the module
 * seatuya/ffi, over ffi/unsafe.  Each call is defined under its C name
 * (tuya_new) with a _fun type: a const char * is _string/utf-8 (#f is
 * NULL), an unsigned char * _bytes, uint16_t _uint16, bool _stdbool, an
 * enum _int, each handle a _cpointer/null (#f is NULL), each callback a _fun
 * type (#f is NULL).  An argument named out, of type int * or a
 * handle **, is an output: the call returns the result and then the
 * outputs, as values.  Constants and enum members are defined under
 * their C names.  The library is $SEATUYA_LIB, or libseatuya.so.2.
 * Nothing else is converted: the idiomatic layer, main.rkt, does that,
 * by hand.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "racket: %s: no conversion for \"%s\"", name, type);
	return -1;
}

static int
known(const struct api *a, const char *name, int kind)
{
	for (size_t i = 0; i < a->nitems; i++)
		if ((int)a->items[i].kind == kind && strcmp(a->items[i].name, name) == 0)
			return 1;
	return 0;
}

/* the C type T as a Racket ctype, into O.  ARG is 1 for a call's
   parameter, 2 for a callback's (a buffer there is C memory: _pointer),
   0 for a result.  *OUT is set when T is an output parameter (NAME is
   "out") */
static int
rtype(struct out *o, const struct api *a, const char *t, int arg, const char *name, int *outp)
{
	char base[64];
	const char *s = t;
	int stars = 0, isconst = 0, isout = arg == 1 && strcmp(name, "out") == 0;
	size_t n;

	if (strncmp(s, "const ", 6) == 0) {
		s += 6;
		isconst = 1;
	}
	n = strcspn(s, "*");
	while (n > 0 && s[n - 1] == ' ')
		n--;
	if (n == 0 || n >= sizeof base)
		return -1;
	memcpy(base, s, n);
	base[n] = '\0';
	for (const char *p = s + n; *p; p++)
		if (*p == '*')
			stars++;
		else if (*p != ' ')
			return -1;

	if (known(a, base, API_TYPEDEF)) {
		if (isout && stars == 2) {
			putv(o, "(_ptr o _", base, ")", NULL);
			*outp = 1;
		} else if (stars == 1)
			putv(o, "_", base, NULL);
		else
			return -1;
		return 0;
	}
	if (known(a, base, API_CALLBACK)) {
		if (stars)
			return -1;
		putv(o, "_", base, NULL);
		return 0;
	}
	if (strcmp(base, "int") == 0 || strcmp(base, "int32_t") == 0 || strncmp(base, "enum ", 5) == 0) {
		if (stars == 0)
			puts_(o, "_int");
		else if (isout && stars == 1) {
			puts_(o, "(_ptr o _int)");
			*outp = 1;
		} else if (stars == 1)
			puts_(o, "_pointer");
		else
			return -1;
		return 0;
	}
	if (strcmp(base, "uint16_t") == 0) {
		puts_(o, stars == 0 ? "_uint16" : "_pointer");
		return stars <= 1 ? 0 : -1;
	}
	if (strcmp(base, "intptr_t") == 0 && stars == 0)
		puts_(o, "_intptr");
	else if (strcmp(base, "bool") == 0 && stars == 0)
		puts_(o, "_stdbool");
	else if (strcmp(base, "double") == 0 && stars == 0)
		puts_(o, "_double");
	else if (strcmp(base, "char") == 0 && stars == 2 && isconst && isout) {
		puts_(o, "(_ptr o _string/utf-8)");
		*outp = 1;
	} else if (strcmp(base, "char") == 0 && stars == 1 && isconst)
		puts_(o, "_string/utf-8");
	else if ((strcmp(base, "char") == 0 || strcmp(base, "unsigned char") == 0) && stars == 1)
		puts_(o, arg == 2 ? "_pointer" : "_bytes");
	else if (strcmp(base, "void") == 0 && stars == 0)
		puts_(o, "_void");
	else if (strcmp(base, "void") == 0 && stars == 1)
		puts_(o, "_pointer");
	else
		return -1;
	return 0;
}

/* the arguments of IT as (name : type) clauses; the outputs' names into
   OUTS, one per output */
static int
args(struct out *o, const struct api *a, const struct api_item *it, int mode, char outs[][64],
    int *nouts, char *err, size_t errlen)
{
	for (size_t i = 0; i < it->nargs; i++) {
		int isout = 0;
		if (mode == 1)
			putv(o, " (", it->args[i].name, " : ", NULL);
		else
			puts_(o, i ? " " : "");
		if (rtype(o, a, it->args[i].type, mode, it->args[i].name, &isout) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		if (mode == 1)
			puts_(o, ")");
		if (isout)
			snprintf(outs[(*nouts)++], 64, "%s", it->args[i].name);
	}
	return 0;
}

int
bind_racket(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    ";; ffi.rkt -- the raw layer of seatuya's Racket binding: the module seatuya/ffi.\n"
	    ";; ", bind_made(), "\n"
	    ";; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    ";;\n"
	    ";; Every call of libseatuya (seatuya(3)) under its C name, with the C\n"
	    ";; types as Racket's FFI spells them: a string is _string/utf-8 (#f is\n"
	    ";; NULL), a buffer _bytes, a handle a _cpointer/null, an enum an _int with\n"
	    ";; its members as constants, a callback a _fun type (#f is NULL).  A call\n"
	    ";; with an output (an argument named out) returns the result and then\n"
	    ";; the outputs, as values.  Nothing is converted or freed for you: the\n"
	    ";; idiomatic layer is seatuya.\n"
	    "\n"
	    "#lang racket/base\n"
	    "\n"
	    "(require ffi/unsafe ffi/unsafe/define)\n"
	    "\n"
	    "(provide (except-out (all-defined-out) seatuya-lib define-seatuya))\n"
	    "\n"
	    "(define seatuya-lib\n"
	    "  (ffi-lib (or (getenv \"SEATUYA_LIB\") \"libseatuya\") '(\"2\" #f)))\n"
	    "(define-ffi-definer define-seatuya seatuya-lib)\n"
	    "\n"
	    ";; the constants and enum members of seatuya.h\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "(define ", it->name, " ", it->value, ")\n", NULL);
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "(define ", it->values[j].name, " ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ")\n");
			}
	}
	puts_(o, "\n;; the opaque handles and the callbacks\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		char outs[8][64];
		int nouts = 0;
		if (it->kind == API_TYPEDEF)
			putv(o, "(define _", it->name, " (_cpointer/null '", it->name, "))\n", NULL);
		else if (it->kind == API_CALLBACK) {
			if (strcmp(it->returns, "void") != 0)
				return fail(err, errlen, it->name, it->returns);
			putv(o, ";; ", it->summary ? it->summary : it->name, "\n(define _", it->name, " (_fun ", NULL);
			if (args(o, a, it, 2, outs, &nouts, err, errlen) != 0)
				return -1;
			puts_(o, " -> _void))\n");
		}
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		char outs[8][64];
		int nouts = 0, none = 0;
		if (it->kind == API_SECTION) {
			putv(o, "\n;; ---- ", it->title, " ----\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "\n;; ", it->summary ? it->summary : it->name, "\n(define-seatuya ", it->name, "\n  (_fun", NULL);
		if (args(o, a, it, 1, outs, &nouts, err, errlen) != 0)
			return -1;
		puts_(o, " -> (result : ");
		if (rtype(o, a, it->returns, 0, "", &none) != 0)
			return fail(err, errlen, it->name, it->returns);
		puts_(o, ")");
		if (nouts > 0) {
			puts_(o, " -> (values result");
			for (int k = 0; k < nouts; k++)
				putv(o, " ", outs[k], NULL);
			puts_(o, ")");
		}
		puts_(o, "))\n");
	}
	return 0;
}
