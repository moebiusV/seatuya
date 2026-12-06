/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_cl.c -- genapi's writer of the raw layer of the Common Lisp
 * binding, bindings/common-lisp/seatuya-ffi.lisp (writer "cl"): the
 * package SEATUYA-FFI over CFFI, for any Lisp CFFI runs on.  For each call
 * a foreign function %NAME and a Lisp function NAME (tuya_new is TUYA-NEW)
 * that converts: a string argument is a Lisp string, NIL or "" passed as
 * NULL; a string result is a Lisp string, NIL for NULL where the call may
 * return NULL (else ""); out arguments come back after the result as
 * multiple values; bytes and a filled buffer are (unsigned-byte 8)
 * vectors, the buffer given by its size; an array is a list; a bool is T
 * or NIL.  Handles are foreign pointers, freed by their free call alone.
 * A callback is a Lisp function (NIL: none), kept in a table under the
 * address of the call's first argument while it is set, and called with
 * the callback's arguments, bytes as a vector; the call takes it in place
 * of the C function and its ctx.  Constants and enum members are
 * +CONSTANTS+.  The library is $SEATUYA_LIB, or libseatuya.so.2.  The
 * idiomatic layer is seatuya.lisp, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "cl: %s: no conversion for \"%s\"", name, type);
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

/* NAME in Lisp: lower case, _ as - */
static void
lname(struct out *o, const char *name)
{
	char c[2] = { 0, 0 };
	for (const char *p = name; *p; p++) {
		c[0] = *p == '_' ? '-' : (char)tolower((unsigned char)*p);
		puts_(o, c);
	}
}

/* S inside a Lisp string: " and \\ escaped */
static void
lstr(struct out *o, const char *s)
{
	char c[3] = { 0, 0, 0 };
	for (const char *p = s; *p; p++) {
		if (*p == '"' || *p == '\\') {
			c[0] = '\\';
			c[1] = *p;
		} else {
			c[0] = *p;
			c[1] = '\0';
		}
		puts_(o, c);
	}
}

/* a constant's name: +NAME+ */
static void
cname(struct out *o, const char *name)
{
	puts_(o, "+");
	lname(o, name);
	puts_(o, "+");
}

/* the C type T as CFFI names it */
static int
ctype(struct out *o, const struct api *a, const char *t)
{
	if (strcmp(t, "void") == 0)
		puts_(o, ":void");
	else if (strcmp(t, "int") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		puts_(o, ":int");
	else if (strcmp(t, "int32_t") == 0)
		puts_(o, ":int32");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(o, ":uint16");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(o, ":intptr");
	else if (strcmp(t, "bool") == 0)
		puts_(o, ":uint8");
	else if (strcmp(t, "double") == 0)
		puts_(o, ":double");
	else if (strchr(t, '*') || callback_of(a, t))
		puts_(o, ":pointer");
	else
		return -1;
	return 0;
}

/* an argument the Lisp function does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nouts = 0, depth = 0;
	int none = it->result == API_RESULT_NONE;
	const char *t = it->returns, *cbarg = NULL;

	if (it->result == API_RESULT_CALLER)
		return fail(err, errlen, it->name, "a string the caller frees");
	for (i = 0; i < it->nargs; i++) {
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			nouts++;
		if (callback_of(a, it->args[i].type))
			cbarg = it->args[i].name;
	}

	/* the foreign function */
	putv(o, "\n(cffi:defcfun (\"", it->name, "\" %", NULL);
	lname(o, it->name);
	puts_(o, ") ");
	if (ctype(o, a, t) != 0)
		return fail(err, errlen, it->name, t);
	for (i = 0; i < it->nargs; i++) {
		puts_(o, "\n  (");
		lname(o, it->args[i].name);
		puts_(o, " ");
		if (ctype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, ")");
	}
	puts_(o, ")\n");

	/* the Lisp function */
	puts_(o, "\n(defun ");
	lname(o, it->name);
	puts_(o, " (");
	{
		size_t k = 0;
		for (i = 0; i < it->nargs; i++)
			if (!skipped(&it->args[i])) {
				puts_(o, k++ ? " " : "");
				lname(o, it->args[i].name);
			}
	}
	puts_(o, ")\n  \"");
	lstr(o, it->summary ? it->summary : it->name);
	puts_(o, "\"\n");

	/* the forms that make what the call needs, nested */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *ty = ar->type;
		size_t d;
		if (!bind_is(ar, "out") && !bind_is(ar, "buffer") && !bind_is(ar, "bytes")
		    && !bind_is(ar, "array") && !(strcmp(ty, "const char *") == 0 && !ar->role))
			continue;
		for (d = 0; d <= depth; d++)
			puts_(o, "  ");
		if (bind_is(ar, "out")) {
			puts_(o, "(cffi:with-foreign-object (o-");
			lname(o, ar->name);
			puts_(o, handle_of(a, ty, "**") || strcmp(ty, "const char **") == 0 ? " :pointer)\n" : " :int)\n");
		} else if (bind_is(ar, "buffer")) {
			puts_(o, "(cffi:with-foreign-pointer (b-");
			lname(o, ar->name);
			puts_(o, " (max 1 ");
			lname(o, it->args[i + 1].name);
			puts_(o, "))\n");
		} else if (bind_is(ar, "bytes")) {
			puts_(o, "(with-bytes (p-");
			lname(o, ar->name);
			puts_(o, " ");
			lname(o, ar->name);
			puts_(o, ")\n");
		} else if (bind_is(ar, "array")) {
			puts_(o, "(with-u16-array (a-");
			lname(o, ar->name);
			puts_(o, " ");
			lname(o, ar->name);
			puts_(o, ")\n");
		} else if (strcmp(ty, "const char *") == 0 && !ar->role) {
			puts_(o, "(with-cstr (s-");
			lname(o, ar->name);
			puts_(o, " ");
			lname(o, ar->name);
			puts_(o, ")\n");
		} else
			continue;
		depth++;
	}
	if (cbarg) {
		for (size_t d = 0; d <= depth; d++)
			puts_(o, "  ");
		puts_(o, "(let ((ctx (keep-callback ");
		lname(o, it->args[0].name);
		puts_(o, " ");
		lname(o, cbarg);
		puts_(o, ")))\n");
		depth++;
	}

	/* the call */
	for (size_t d = 0; d <= depth; d++)
		puts_(o, "  ");
	puts_(o, "(let ((rv (%");
	lname(o, it->name);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *cb;
		puts_(o, " ");
		if (bind_is(ar, "out")) {
			puts_(o, "o-");
			lname(o, ar->name);
		} else if (bind_is(ar, "buffer")) {
			puts_(o, "b-");
			lname(o, ar->name);
		} else if (bind_is(ar, "cap")) {
			puts_(o, "(max 1 ");
			lname(o, ar->name);
			puts_(o, ")");
		} else if (bind_is(ar, "bytes")) {
			puts_(o, "p-");
			lname(o, ar->name);
		} else if (bind_is(ar, "len")) {
			puts_(o, "(length ");
			lname(o, it->args[i - 1].name);
			puts_(o, ")");
		} else if (bind_is(ar, "array")) {
			puts_(o, "a-");
			lname(o, ar->name);
		} else if (bind_is(ar, "count")) {
			puts_(o, "(length ");
			lname(o, it->args[i - 1].name);
			puts_(o, ")");
		} else if (bind_is(ar, "ctx"))
			puts_(o, cbarg ? "(or ctx (cffi:null-pointer))" : "(cffi:null-pointer)");
		else if ((cb = callback_of(a, ar->type))) {
			puts_(o, "(if ctx (cffi:callback %trampoline-");
			lname(o, cb->name);
			puts_(o, ") (cffi:null-pointer))");
		} else if (strcmp(ar->type, "const char *") == 0) {
			puts_(o, "s-");
			lname(o, ar->name);
		} else if (strcmp(ar->type, "bool") == 0) {
			puts_(o, "(if ");
			lname(o, ar->name);
			puts_(o, " 1 0)");
		} else
			lname(o, ar->name);
	}
	puts_(o, ")))\n");
	for (size_t d = 0; d <= depth + 1; d++)
		puts_(o, "  ");
	if (none && !nouts) {
		puts_(o, "(declare (ignore rv))\n");
		for (size_t d = 0; d <= depth + 1; d++)
			puts_(o, "  ");
		puts_(o, "(values)");
	} else {
		if (nouts)
			puts_(o, "(values");
		if (!none) {
			puts_(o, nouts ? " " : "");
			if (strcmp(t, "const char *") == 0)
				puts_(o, it->null ? "(ptr-string rv)" : "(or (ptr-string rv) \"\")");
			else if (strcmp(t, "bool") == 0)
				puts_(o, "(/= rv 0)");
			else
				puts_(o, "rv");
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out")) {
				if (strcmp(ar->type, "const char **") == 0) {
					puts_(o, " (or (ptr-string (cffi:mem-ref o-");
					lname(o, ar->name);
					puts_(o, " :pointer)) \"\")");
				} else {
					puts_(o, " (cffi:mem-ref o-");
					lname(o, ar->name);
					puts_(o, handle_of(a, ar->type, "**") ? " :pointer)" : " :int)");
				}
			} else if (bind_is(ar, "buffer")) {
				puts_(o, " (ptr-bytes b-");
				lname(o, ar->name);
				puts_(o, " rv)");
			}
		}
		if (nouts)
			puts_(o, ")");
	}
	puts_(o, ")");
	for (size_t d = 0; d < depth; d++)
		puts_(o, ")");
	puts_(o, ")\n");
	return 0;
}

int
bind_cl(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    ";;;; seatuya-ffi.lisp -- the raw layer of seatuya's Common Lisp binding:\n"
	    ";;;; the package SEATUYA-FFI, over CFFI.\n"
	    ";;;; ", bind_made(), "\n"
	    ";;;; Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    ";;;;\n"
	    ";;;; Every call of libseatuya (seatuya(3)) as a Lisp function, tuya_new as\n"
	    ";;;; TUYA-NEW (the foreign function itself is %TUYA-NEW), and every\n"
	    ";;;; constant and enum member as +TUYA-PROTO-V35+.  Strings are Lisp\n"
	    ";;;; strings (NIL or \"\" passed as NULL; NIL for a NULL result where the\n"
	    ";;;; call may return one); out arguments come back after the result as\n"
	    ";;;; multiple values; bytes and a buffer the call fills are (unsigned-byte\n"
	    ";;;; 8) vectors, the buffer given by its size; an array is a list.\n"
	    ";;;; Handles are foreign pointers, freed by their free call alone.  A\n"
	    ";;;; callback is a Lisp function, or NIL for none.  The library is\n"
	    ";;;; $SEATUYA_LIB, or libseatuya.so.2.  The idiomatic layer is SEATUYA.\n"
	    "\n"
	    "(defpackage #:seatuya-ffi\n"
	    "  (:use #:cl)\n"
	    "  (:export",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CALL || it->kind == API_CONST) {
			puts_(o, "\n   #:");
			if (it->kind == API_CONST)
				cname(o, it->name);
			else
				lname(o, it->name);
		} else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++) {
				puts_(o, "\n   #:");
				cname(o, it->values[j].name);
			}
	}
	puts_(o,
	    "))\n"
	    "\n"
	    "(in-package #:seatuya-ffi)\n"
	    "\n"
	    "(cffi:load-foreign-library\n"
	    " (let ((lib (uiop:getenv \"SEATUYA_LIB\")))\n"
	    "   (if (and lib (plusp (length lib))) lib \"libseatuya.so.2\")))\n"
	    "\n"
	    ";; a string argument: NULL for NIL or \"\"\n"
	    "(defmacro with-cstr ((p s) &body body)\n"
	    "  (let ((g (gensym)))\n"
	    "    `(let ((,g ,s))\n"
	    "       (if (or (null ,g) (zerop (length ,g)))\n"
	    "           (let ((,p (cffi:null-pointer))) ,@body)\n"
	    "           (cffi:with-foreign-string (,p ,g :encoding :utf-8) ,@body)))))\n"
	    "\n"
	    ";; a string the library returned, copied; NIL for NULL\n"
	    "(defun ptr-string (p)\n"
	    "  (if (cffi:null-pointer-p p) nil (cffi:foreign-string-to-lisp p :encoding :utf-8)))\n"
	    "\n"
	    ";; N bytes at P as a vector (none for NULL or N < 1)\n"
	    "(defun ptr-bytes (p n)\n"
	    "  (let ((v (make-array (max 0 n) :element-type '(unsigned-byte 8))))\n"
	    "    (unless (cffi:null-pointer-p p)\n"
	    "      (dotimes (i (length v)) (setf (aref v i) (cffi:mem-aref p :uint8 i))))\n"
	    "    v))\n"
	    "\n"
	    ";; a vector of bytes (or a string, as UTF-8) in foreign memory\n"
	    "(defmacro with-bytes ((p v) &body body)\n"
	    "  (let ((g (gensym)) (n (gensym)))\n"
	    "    `(let* ((,g (let ((x ,v)) (if (stringp x) (babel:string-to-octets x :encoding :utf-8) x)))\n"
	    "            (,n (length ,g)))\n"
	    "       (cffi:with-foreign-pointer (,p (max 1 ,n))\n"
	    "         (dotimes (i ,n) (setf (cffi:mem-aref ,p :uint8 i) (aref ,g i)))\n"
	    "         ,@body))))\n");
	if (bind_has_role(a, "array"))
		puts_(o,
		    "\n"
		    ";; a list of numbers from 0 to 65535 as uint16_t values\n"
		    "(defmacro with-u16-array ((p l) &body body)\n"
		    "  (let ((g (gensym)))\n"
		    "    `(let ((,g ,l))\n"
		    "       (cffi:with-foreign-object (,p :uint16 (max 1 (length ,g)))\n"
		    "         (loop for x in ,g for i from 0 do (setf (cffi:mem-aref ,p :uint16 i) x))\n"
		    "         ,@body))))\n");
	if (bind_has_role(a, "ctx"))
		puts_(o,
		    "\n"
		    ";; the callbacks set, by the address of the handle they were set on\n"
		    "(defvar *callbacks* (make-hash-table))\n"
		    "\n"
		    ";; FN kept for HANDLE (NIL forgets it): the ctx to pass, or NIL\n"
		    "(defun keep-callback (handle fn)\n"
		    "  (let ((k (cffi:pointer-address handle)))\n"
		    "    (if fn\n"
		    "        (progn (setf (gethash k *callbacks*) fn) handle)\n"
		    "        (progn (remhash k *callbacks*) nil))))\n");

	/* the constants */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			puts_(o, "\n(defconstant ");
			cname(o, it->name);
			putv(o, " ", it->value, ")\n", NULL);
		} else if (it->kind == API_ENUM) {
			putv(o, "\n;; enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				puts_(o, "(defconstant ");
				cname(o, it->values[j].name);
				puts_(o, " ");
				putd(o, bind_enum_value(it, j));
				puts_(o, ")\n");
			}
		}
	}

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
		putv(o, "\n;; ", cb->summary ? cb->summary : cb->name, ": the Lisp function kept\n"
		    ";; under the ctx's address; an error in it goes no further\n"
		    "(cffi:defcallback %trampoline-", NULL);
		lname(o, cb->name);
		puts_(o, " :void (");
		for (j = 0; j < cb->nargs; j++) {
			puts_(o, j ? " (" : "(");
			lname(o, cb->args[j].name);
			puts_(o, " ");
			if (ctype(o, a, cb->args[j].type) != 0)
				return fail(err, errlen, cb->name, cb->args[j].type);
			puts_(o, ")");
		}
		puts_(o, ")\n  (let ((fn (gethash (cffi:pointer-address ");
		lname(o, ctx);
		puts_(o, ") *callbacks*)))\n    (when fn\n      (ignore-errors (funcall fn");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, " ");
			if (bind_is(ca, "bytes")) {
				puts_(o, "(ptr-bytes ");
				lname(o, ca->name);
				puts_(o, " ");
				lname(o, cb->args[j + 1].name);
				puts_(o, ")");
			} else
				lname(o, ca->name);
		}
		puts_(o, "))))\n  (values))\n");
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n;;; ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
