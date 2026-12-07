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
 * by hand.  bind_racket_checked writes the checked layer, checked.rkt: every
 * call under contract, with the results and roles of the description applied.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <stdlib.h>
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

/* ------------------------------------------------------------------ */
/*  The checked layer, bindings/racket/seatuya/checked.rkt              */
/* ------------------------------------------------------------------ */

/* the typedef T points to with STARS stars ("const tuya_device_t *", 1), or NULL */
static const struct api_item *
handle_for(const struct api *a, const char *t, int stars)
{
	size_t i, n;

	if (strncmp(t, "const ", 6) == 0)
		t += 6;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(t, it->name, n) == 0 && strcmp(t + n, stars == 1 ? " *" : " **") == 0)
			return it;
	}
	return NULL;
}

static const struct api_item *
callback_for(const struct api *a, const char *t)
{
	size_t i;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the C name as Racket writes it: tuya_ gone, _ as - */
static void
kebab(struct out *o, const char *name)
{
	if (strncmp(name, "tuya_", 5) == 0)
		name += 5;
	for (; *name; name++)
		put(o, *name == '_' ? "-" : name, 1);
}

static int
is_free(const struct api *a, const struct api_item *it)
{
	size_t i;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && a->items[i].free_fn
		    && strcmp(a->items[i].free_fn, it->name) == 0)
			return 1;
	return 0;
}

/* the contract of an argument of type T and role R */
static int
contract(struct out *o, const struct api *a, const struct api_arg *ar)
{
	const char *r = bind_role(ar), *t = ar->type;
	const struct api_item *h;

	if (strcmp(r, "bytes") == 0 || strcmp(r, "buffer") == 0)
		puts_(o, "bytes?");
	else if (strcmp(r, "array") == 0)
		puts_(o, "(listof (integer-in 0 65535))");
	else if ((h = handle_for(a, t, 1)) != NULL) {
		puts_(o, "handle-");
		kebab(o, h->name);
		puts_(o, "/c");
	} else if (callback_for(a, t))
		puts_(o, "(or/c #f procedure?)");
	else if (strcmp(t, "const char *") == 0)
		puts_(o, ar->optional ? "(or/c #f string?)" : "string?");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(o, "(integer-in 0 65535)");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "boolean?");
	else if (strcmp(t, "double") == 0)
		puts_(o, "real?");
	else if (strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strncmp(t, "enum ", 5) == 0
	    || strcmp(t, "intptr_t") == 0)
		puts_(o, "exact-integer?");
	else
		return -1;
	return 0;
}

static int
checked_call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0, nparam = 0;
	int status = it->result == API_RESULT_STATUS || it->result == API_RESULT_COUNT;
	int ctor = 0, free_it = is_free(a, it), closure = 0;
	const struct api_item *cb = NULL, *fh = NULL;
	struct out call = { 0 }, ctors = { 0 };

	for (i = 0; i < it->nargs; i++) {
		if (bind_is(&it->args[i], "out"))
			nout++;
		if (bind_is(&it->args[i], "out") && handle_for(a, it->args[i].type, 2))
			ctor = 1;
		if (callback_for(a, it->args[i].type)) {
			cb = callback_for(a, it->args[i].type);
			closure = 1;
		}
	}
	if (free_it && it->nargs)
		fh = handle_for(a, it->args[0].type, 1);

	/* the signature */
	puts_(o, "\n;; ");
	puts_(o, it->summary ? it->summary : it->name);
	puts_(o, "\n(define (");
	kebab(o, it->name);
	for (i = 0; i < it->nargs; i++) {
		const char *r = bind_role(&it->args[i]);
		if (strcmp(r, "out") == 0 || strcmp(r, "len") == 0 || strcmp(r, "cap") == 0
		    || strcmp(r, "count") == 0 || strcmp(r, "ctx") == 0)
			continue;
		puts_(o, " ");
		if (callback_for(a, it->args[i].type))
			puts_(o, "proc");
		else
			kebab(o, it->args[i].name);
		nparam++;
	}
	puts_(o, ")\n");

	/* strings to C, arrays to C blocks */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *r = bind_role(ar);
		if (strcmp(r, "array") == 0) {
			puts_(o, "  (define a-");
			kebab(o, ar->name);
			puts_(o, " (list->cblock ");
			kebab(o, ar->name);
			puts_(o, " _uint16))\n");
		} else if (strcmp(ar->type, "const char *") == 0 && !closure) {
			puts_(o, "  (define s-");
			kebab(o, ar->name);
			puts_(o, ar->optional ? " (and " : " (cs ");
			if (ar->optional) {
				kebab(o, ar->name);
				puts_(o, " (cs ");
			}
			kebab(o, ar->name);
			puts_(o, ar->optional ? "))" : ")");
			puts_(o, ")\n");
		}
	}

	/* the raw call */
	putv(&call, "(", it->name, NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *r = bind_role(ar);
		if (strcmp(r, "out") == 0)
			continue;
		puts_(&call, " ");
		if (strcmp(r, "ctx") == 0)
			puts_(&call, "#f");
		else if (callback_for(a, ar->type))
			puts_(&call, "cb");
		else if (strcmp(r, "bytes") == 0 || strcmp(r, "buffer") == 0)
			kebab(&call, ar->name);
		else if (strcmp(r, "array") == 0) {
			puts_(&call, "a-");
			kebab(&call, ar->name);
		} else if (strcmp(r, "len") == 0 || strcmp(r, "cap") == 0 || strcmp(r, "count") == 0) {
			if (strcmp(r, "count") == 0) {
				puts_(&call, "(clen (length ");
				kebab(&call, it->args[i - 1].name);
				puts_(&call, "))");
			} else {
				puts_(&call, "(clen (bytes-length ");
				kebab(&call, it->args[i - 1].name);
				puts_(&call, "))");
			}
		} else if (strcmp(ar->type, "const char *") == 0) {
			puts_(&call, "s-");
			kebab(&call, ar->name);
		} else
			kebab(&call, ar->name);
	}
	puts_(&call, ")");
	put(&call, "", 1);

	if (closure) {
		const struct api_item *h0 = handle_for(a, it->args[0].type, 1);
		size_t j;
		if (!h0 || it->result != API_RESULT_NONE) {
			free(call.s);
			return fail(err, errlen, it->name, "a callback outside a method with no result");
		}
		puts_(o, "  (define key (cast dev _pointer _intptr))\n  (cond\n    [proc\n      (define cb\n        (lambda (");
		for (j = 0; j < cb->nargs; j++) {
			if (j)
				puts_(o, " ");
			puts_(o, "c-");
			kebab(o, cb->args[j].name);
		}
		puts_(o, ")\n          (with-handlers ([exn:fail? void])\n            (proc");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, " ");
			if (bind_is(ca, "bytes")) {
				puts_(o, "(if (and c-");
				kebab(o, ca->name);
				puts_(o, " (> c-");
				kebab(o, cb->args[j + 1].name);
				puts_(o, " 0)) (let ([b (make-bytes c-");
				kebab(o, cb->args[j + 1].name);
				puts_(o, ")]) (memcpy b c-");
				kebab(o, ca->name);
				puts_(o, " c-");
				kebab(o, cb->args[j + 1].name);
				puts_(o, ") b) #\"\")");
			} else {
				puts_(o, "c-");
				kebab(o, ca->name);
			}
		}
		puts_(o, "))\n          (void)))\n      (hash-set! keep-");
		kebab(o, it->name);
		puts_(o, " key cb)\n      ");
		/* the call with cb */
		puts_(o, call.s);
		puts_(o, "]\n    [else\n      ");
		{
			struct out c2 = { 0 };
			char *p = strstr(call.s, " cb");
			put(&c2, call.s, (size_t)(p - call.s));
			puts_(&c2, " #f");
			puts_(&c2, p + 3);
			put(&c2, "", 1);
			puts_(o, c2.s);
			free(c2.s);
		}
		puts_(o, "\n      (hash-remove! keep-");
		kebab(o, it->name);
		puts_(o, " key)])\n  (void))\n");
		free(call.s);
		return 0;
	}

	if (free_it && fh) {
		/* what the handle's callbacks kept goes with it */
		size_t j;
		puts_(o, "  (define key (cast ");
		kebab(o, it->args[0].name);
		puts_(o, " _pointer _intptr))\n");
		for (j = 0; j < a->nitems; j++) {
			const struct api_item *c = &a->items[j];
			size_t k;
			if (c->kind != API_CALL || c->nargs == 0 || handle_for(a, c->args[0].type, 1) != fh)
				continue;
			for (k = 1; k < c->nargs; k++)
				if (callback_for(a, c->args[k].type)) {
					puts_(o, "  (hash-remove! keep-");
					kebab(o, c->name);
					puts_(o, " key)\n");
				}
		}
		puts_(o, "  ");
		puts_(o, call.s);
		puts_(o, "\n  (void))\n");
		free(call.s);
		return 0;
	}
	(void)ctors;

	/* the result */
	if (ctor) {
		const struct api_arg *oa = NULL;
		for (i = 0; i < it->nargs; i++)
			if (bind_is(&it->args[i], "out"))
				oa = &it->args[i];
		puts_(o, "  (define-values (rc out) ");
		puts_(o, call.s);
		putv(o, ")\n  (made rc out \"", NULL);
		kebab(o, it->name);
		putv(o, "\" ", it->free_fn, ")", NULL);
		(void)oa;
		puts_(o, ")\n");
	} else if (status) {
		if (nout) {
			puts_(o, "  (define-values (rc");
			for (i = 0; i < it->nargs; i++)
				if (bind_is(&it->args[i], "out")) {
					puts_(o, " o-");
					kebab(o, it->args[i].name);
				}
			puts_(o, ") ");
			puts_(o, call.s);
			puts_(o, ")\n  (check rc \"");
			kebab(o, it->name);
			puts_(o, "\")\n  (values");
			for (i = 0; i < it->nargs; i++) {
				const struct api_arg *ar = &it->args[i];
				if (!bind_is(ar, "out"))
					continue;
				if (strcmp(ar->type, "const char **") == 0) {
					puts_(o, " (or o-");
					kebab(o, ar->name);
					puts_(o, " \"\")");
				} else {
					puts_(o, " o-");
					kebab(o, ar->name);
				}
			}
			puts_(o, "))\n");
		} else {
			puts_(o, it->result == API_RESULT_COUNT ? "  (check " : "  (check ");
			puts_(o, call.s);
			puts_(o, " \"");
			kebab(o, it->name);
			puts_(o, it->result == API_RESULT_COUNT ? "\"))\n" : "\")\n  (void))\n");
		}
	} else if (nout && it->result == API_RESULT_VALUE) {
		puts_(o, "  (define-values (v");
		for (i = 0; i < it->nargs; i++)
			if (bind_is(&it->args[i], "out")) {
				puts_(o, " o-");
				kebab(o, it->args[i].name);
			}
		puts_(o, ") ");
		puts_(o, call.s);
		puts_(o, ")\n  (values v");
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (!bind_is(ar, "out"))
				continue;
			if (strcmp(ar->type, "const char **") == 0) {
				puts_(o, " (or o-");
				kebab(o, ar->name);
				puts_(o, " \"\")");
			} else {
				puts_(o, " o-");
				kebab(o, ar->name);
			}
		}
		puts_(o, "))\n");
	} else if (it->result == API_RESULT_NONE) {
		puts_(o, "  ");
		puts_(o, call.s);
		puts_(o, "\n  (void))\n");
	} else if (it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE) {
		puts_(o, "  (or ");
		puts_(o, call.s);
		puts_(o, " \"\"))\n");
	} else if (it->result == API_RESULT_VALUE) {
		puts_(o, "  ");
		puts_(o, call.s);
		puts_(o, ")\n");
	} else {
		free(call.s);
		return fail(err, errlen, it->name, "a result the checked layer does not carry");
	}
	free(call.s);
	(void)nparam;
	return 0;
}

int
bind_racket_checked(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j, k;
	const struct api_item *errenum = NULL;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_ENUM && strcmp(a->items[i].name, "tuya_err") == 0)
			errenum = &a->items[i];
	if (!errenum) {
		snprintf(err, errlen, "racket: no enum tuya_err for the reasons");
		return -1;
	}

	putv(o,
	    ";; checked.rkt -- the checked layer of seatuya's Racket binding: the module\n"
	    ";; seatuya/checked.\n"
	    ";; ", bind_made(), "\n"
	    ";; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    ";;\n"
	    ";; Every call of the description as a Racket function under contract: a\n"
	    ";; handle must be a live pointer of its own type (a wrong one, or #f, is\n"
	    ";; refused before C sees it), strings are strings (a NUL in one is\n"
	    ";; TUYA_ERR_INVAL), a buffer or a block of bytes carries its own length,\n"
	    ";; outputs are returned as values, a status below zero raises\n"
	    ";; exn:fail:seatuya, a string the library hands out is copied, and the\n"
	    ";; closures a callback is given are kept for as long as the handle lives.\n"
	    ";; A handle is not thread-safe: one thread at a time.  main.rkt is the\n"
	    ";; idiomatic layer over this one; seatuya/ffi is the raw layer.\n"
	    "\n"
	    "#lang racket/base\n"
	    "\n"
	    "(require (only-in ffi/unsafe cast cpointer-has-tag? list->cblock memcpy register-finalizer\n"
	    "                  _pointer _intptr _uint16)\n"
	    "         racket/contract\n"
	    "         \"ffi.rkt\")\n"
	    "\n"
	    ";; a failed call: the TUYA_ERR_* status, its reason as a symbol, and the\n"
	    ";; handle the call left (#f when none): a configuration that could not be\n"
	    ";; read holds why\n"
	    "(struct exn:fail:seatuya exn:fail (code reason handle))\n"
	    "\n"
	    "(define reasons\n"
	    "  (hasheqv",
	    NULL);
	{
		/* TUYA_ERR_INVAL is 'inval; TUYA_OK is no failure */
		for (j = 0; j < errenum->nvalues; j++) {
			const char *n = errenum->values[j].name;
			if (strncmp(n, "TUYA_ERR_", 9) != 0)
				continue;
			n += 9;
			putv(o, "\n   ", errenum->values[j].name, " '", NULL);
			for (; *n; n++) {
				char c = (*n >= 'A' && *n <= 'Z') ? (char)(*n + 32) : *n;
				put(o, &c, 1);
			}
		}
	}
	puts_(o, "))\n\n"
	    "(define (fail code what [handle #f])\n"
	    "  (define text (or (tuya_errstr code) \"\"))\n"
	    "  (raise (exn:fail:seatuya (if (and what (not (string=? what \"\"))) (string-append what \": \" text) text)\n"
	    "                           (current-continuation-marks)\n"
	    "                           code\n"
	    "                           (hash-ref reasons code 'unknown)\n"
	    "                           handle)))\n"
	    "\n"
	    ";; RC when it is not negative; else raises\n"
	    "(define (check rc what)\n"
	    "  (if (< rc 0) (fail rc what) rc))\n"
	    "\n"
	    ";; a handle made: the handle, or why not.  A handle a failed call left is\n"
	    ";; freed when the exception is collected\n"
	    "(define (made rc h what free-fn)\n"
	    "  (cond [(and (>= rc 0) h) h]\n"
	    "        [else (when h (register-finalizer h free-fn))\n"
	    "              (fail (if (< rc 0) rc TUYA_ERR_NOMEM) what h)]))\n"
	    "\n"
	    ";; a string for C: a NUL inside it is TUYA_ERR_INVAL\n"
	    "(define (cs s)\n"
	    "  (when (for/or ([c (in-string s)]) (char=? c #\\nul))\n"
	    "    (fail TUYA_ERR_INVAL \"nul byte in string\"))\n"
	    "  s)\n"
	    "\n"
	    ";; a length for C: it must fit an int\n"
	    "(define (clen n)\n"
	    "  (when (> n 2147483647) (fail TUYA_ERR_INVAL \"too long\"))\n"
	    "  n)\n"
	    "\n");

	/* the handle contracts */
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_TYPEDEF) {
			puts_(o, "(define (handle-");
			kebab(o, a->items[i].name);
			putv(o, "/c p) (and p (cpointer-has-tag? p '", a->items[i].name, ")))\n", NULL);
		}
	/* what each callback registration keeps alive */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALL)
			continue;
		for (k = 0; k < it->nargs; k++)
			if (callback_for(a, it->args[k].type)) {
				puts_(o, "(define keep-");
				kebab(o, it->name);
				puts_(o, " (make-hash))\n");
			}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION) {
			putv(o, "\n;; ---- ", it->title, " ----\n", NULL);
			continue;
		}
		if (it->kind == API_CALL && checked_call(o, a, it, err, errlen) != 0)
			return -1;
	}

	/* the exports */
	puts_(o, "\n(provide (struct-out exn:fail:seatuya)\n         (rename-out [fail seatuya-fail])\n         (contract-out");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALL)
			continue;
		puts_(o, "\n          [");
		kebab(o, it->name);
		puts_(o, " (-> ");
		for (j = 0; j < it->nargs; j++) {
			const char *r = bind_role(&it->args[j]);
			if (strcmp(r, "out") == 0 || strcmp(r, "len") == 0 || strcmp(r, "cap") == 0
			    || strcmp(r, "count") == 0 || strcmp(r, "ctx") == 0)
				continue;
			if (contract(o, a, &it->args[j]) != 0)
				return fail(err, errlen, it->name, it->args[j].type);
			puts_(o, " ");
		}
		puts_(o, "any)]");
	}
	puts_(o, "))\n");
	return 0;
}
