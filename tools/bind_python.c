/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_python.c -- genapi's writer of the raw layer of the Python binding,
 * bindings/python/seatuya_ffi.py: every call, enum and constant of the
 * description through ctypes, with the arguments' roles applied:
 *
 *   in             passed as it is; a string may be str, bytes or None
 *   out            not passed: returned
 *   bytes, len     one bytes argument; its length is passed for it
 *   buffer, cap    the size is passed (with a default); what the call put
 *                  in the buffer is returned, as bytes
 *   frame          not passed: a 1024-byte buffer, returned as above
 *   array, count   one sequence argument; its length is passed for it
 *   ctx            passed as it is (an int address, or None)
 *
 * The result: none, value, static and handle strings (copied to str),
 * caller strings (copied, then freed with tuya_free_string), new handles
 * (an int address, or None).  With outputs the function returns a
 * tuple, (result, output, ...), or the output alone for a void call.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

/* the ctypes type for the C type T, or NULL when there is none */
static const char *
ctype(const struct api *a, const char *t)
{
	static const struct {
		const char *c, *py;
	} map[] = {
		{ "void", "None" },
		{ "int", "ctypes.c_int" },
		{ "int32_t", "ctypes.c_int32" },
		{ "uint16_t", "ctypes.c_uint16" },
		{ "intptr_t", "ctypes.c_ssize_t" },
		{ "double", "ctypes.c_double" },
		{ "bool", "ctypes.c_bool" },
		{ "const char *", "ctypes.c_char_p" },
		{ "const char **", "ctypes.POINTER(ctypes.c_char_p)" },
		{ "char *", "ctypes.c_void_p" },
		{ "void *", "ctypes.c_void_p" },
		{ "unsigned char *", "ctypes.c_char_p" },
		{ "const unsigned char *", "ctypes.c_char_p" },
		{ "const uint16_t *", "ctypes.POINTER(ctypes.c_uint16)" },
	};
	size_t i, n;

	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0)
			return map[i].py;
	/* the API's own types */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (!it->name)
			continue;
		n = strlen(it->name);
		if (it->kind == API_TYPEDEF) {
			/* T, const T, T *, const T *: a handle; T **: its out */
			const char *s = t;
			if (strncmp(s, "const ", 6) == 0)
				s += 6;
			if (strncmp(s, it->name, n) == 0) {
				if (strcmp(s + n, " *") == 0)
					return "ctypes.c_void_p";
				if (strcmp(s + n, " **") == 0)
					return "ctypes.POINTER(ctypes.c_void_p)";
			}
		} else if (it->kind == API_ENUM) {
			if (strncmp(t, "enum ", 5) == 0 && strncmp(t + 5, it->name, n) == 0) {
				if (t[5 + n] == '\0')
					return "ctypes.c_int";
				if (strcmp(t + 5 + n, " *") == 0)
					return "ctypes.POINTER(ctypes.c_int)";
			}
		} else if (it->kind == API_CALLBACK) {
			if (strcmp(t, it->name) == 0)
				return it->name;
		}
	}
	return NULL;
}

/* NAME, made safe as a Python identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"False", "None", "True", "and", "as", "assert", "async", "await",
		"break", "class", "continue", "def", "del", "elif", "else",
		"except", "finally", "for", "from", "global", "if", "import",
		"in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise",
		"return", "try", "while", "with", "yield",
		/* builtins the wrappers use */
		"len", "bytes", "str", "bool", "int", "ctypes",
	};
	size_t i;
	puts_(o, name);
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			puts_(o, "_");
			return;
		}
}

static int
fail(char *err, size_t errlen, const char *what, const char *name, const char *type)
{
	snprintf(err, errlen, "python: %s: no ctypes type for %s \"%s\"", name, what, type);
	return -1;
}

static void
enumeration(struct out *o, const struct api_item *e)
{
	size_t i, cut = bind_enum_prefix(e);

	puts_(o, "\n\nclass ");
	bind_camel(o, e->name);
	putv(o, "(IntEnum):\n    \"\"\"enum ", e->name, "\"\"\"\n", NULL);
	for (i = 0; i < e->nvalues; i++) {
		putv(o, "    ", e->values[i].name + cut, " = ", NULL);
		putd(o, bind_enum_value(e, i));
		puts_(o, "\n");
	}
	puts_(o, "\n\n");
	for (i = 0; i < e->nvalues; i++) {
		putv(o, e->values[i].name, " = ", NULL);
		putd(o, bind_enum_value(e, i));
		puts_(o, "\n");
	}
}

/* a callback type: the CFUNCTYPE, and _NAME(fn) to make one of a Python
   callable taking the arguments with their roles applied */
static int
callback(struct out *o, const struct api *a, const struct api_item *it,
    char *err, size_t errlen)
{
	size_t i;
	const char *t = ctype(a, it->returns);

	if (!t)
		return fail(err, errlen, "the result", it->name, it->returns);
	putv(o, "\n\n# ", it->summary ? it->summary : it->name, "\n", NULL);
	putv(o, it->name, " = ctypes.CFUNCTYPE(", t, NULL);
	for (i = 0; i < it->nargs; i++) {
		const char *at = bind_is(&it->args[i], "bytes") ? "ctypes.c_void_p"
		    : ctype(a, it->args[i].type);
		if (!at)
			return fail(err, errlen, "an argument", it->name, it->args[i].type);
		putv(o, ", ", at, NULL);
	}
	puts_(o, ")\n\n\n");
	putv(o, "def _", it->name, "(fn):\n", NULL);
	putv(o, "    \"\"\"A Python callable FN as a ", it->name,
	    " (None: NULL).\"\"\"\n", NULL);
	putv(o, "    if fn is None:\n        return ctypes.cast(None, ", it->name, ")\n\n", NULL);
	puts_(o, "    def call(");
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		ident(o, it->args[i].name);
	}
	puts_(o, "):\n        return fn(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "bytes")) {
			puts_(o, "ctypes.string_at(");
			ident(o, ar->name);
			puts_(o, ", ");
			ident(o, it->args[i + 1].name);
			puts_(o, ")");
		} else
			ident(o, ar->name);
	}
	putv(o, ")\n\n    return ", it->name, "(call)\n", NULL);
	return 0;
}

/* 1 when an argument after the I-th is a parameter without a default */
static int
passed_after(const struct api_item *it, size_t i)
{
	for (i++; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (!(bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
		    || bind_is(ar, "frame") || bind_is(ar, "buffer") || bind_is(ar, "cap")))
			return 1;
	}
	return 0;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it,
    char *err, size_t errlen)
{
	size_t i, nout = 0;
	const char *rt;
	int caller = it->result == API_RESULT_CALLER;
	int str = it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE;
	int none = it->result == API_RESULT_NONE;
	int cb = -1;

	/* the prototype */
	rt = caller ? "ctypes.c_void_p" : ctype(a, it->returns);
	if (!rt)
		return fail(err, errlen, "the result", it->name, it->returns);
	putv(o, "\n\nlib.", it->name, ".argtypes = [", NULL);
	for (i = 0; i < it->nargs; i++) {
		const char *at = ctype(a, it->args[i].type);
		if (!at)
			return fail(err, errlen, "an argument", it->name, it->args[i].type);
		if (i)
			puts_(o, ", ");
		puts_(o, at);
	}
	putv(o, "]\nlib.", it->name, ".restype = ", rt, "\n\n\n", NULL);

	/* the wrapper's parameters */
	putv(o, "def ", it->name, "(", NULL);
	{
		int first = 1;
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
			    || bind_is(ar, "frame") || bind_is(ar, "buffer"))
				continue;
			if (!first)
				puts_(o, ", ");
			first = 0;
			ident(o, ar->name);
			if (bind_is(ar, "cap") && !passed_after(it, i))
				puts_(o, "=4096");
		}
	}
	puts_(o, "):\n    \"\"\"");
	puts_(o, it->summary ? it->summary : it->name);
	puts_(o, ".");
	if (it->deprecated)
		putv(o, "\n\n    Deprecated: ", it->deprecated, ".", NULL);
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer")
		    || bind_is(&it->args[i], "frame"))
			nout++;
	if (nout) {
		puts_(o, "\n\n    Returns ");
		if (!none || nout > 1)
			puts_(o, "(");
		int sep = !none;
		if (!none)
			puts_(o, "result");
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")) {
				if (sep)
					puts_(o, ", ");
				sep = 1;
				puts_(o, ar->name);
				if (!bind_is(ar, "out"))
					puts_(o, " as bytes");
			}
		}
		if (!none || nout > 1)
			puts_(o, ")");
		puts_(o, ".");
	}
	puts_(o, "\"\"\"\n");

	/* the arguments made ready */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *t = ar->type;
		if (bind_is(ar, "out")) {
			const char *pt = ctype(a, t);
			puts_(o, "    _");
			puts_(o, ar->name);
			puts_(o, " = ");
			/* ctypes.POINTER(X): an X() to pass byref */
			put(o, pt + 15, strlen(pt + 15) - 1);
			puts_(o, "()\n");
		} else if (bind_is(ar, "buffer")) {
			putv(o, "    _", ar->name, " = ctypes.create_string_buffer(max(int(", NULL);
			ident(o, it->args[i + 1].name);
			puts_(o, "), 1))\n");
		} else if (bind_is(ar, "frame")) {
			putv(o, "    _", ar->name, " = ctypes.create_string_buffer(1024)\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "    _", ar->name, " = list(", NULL);
			ident(o, ar->name);
			putv(o, " or ())\n    _", ar->name, "_c = (ctypes.c_uint16 * max(len(_",
			    ar->name, "), 1))(*_", ar->name, ")\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "    _", ar->name, " = bytes(", NULL);
			ident(o, ar->name);
			puts_(o, ")\n");
		} else if (ctype(a, t) && strcmp(ctype(a, t), t) == 0) {
			/* a callback: kept alive as long as it is set */
			cb = (int)i;
			putv(o, "    _", ar->name, " = _", t, "(", NULL);
			ident(o, ar->name);
			puts_(o, ")\n");
		}
	}

	/* the call */
	puts_(o, "    r = lib.");
	puts_(o, it->name);
	puts_(o, "(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *t = ctype(a, ar->type);
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			putv(o, "ctypes.byref(_", ar->name, ")", NULL);
		else if (bind_is(ar, "buffer") || bind_is(ar, "frame") || bind_is(ar, "bytes"))
			putv(o, "_", ar->name, NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "len(_", it->args[i - 1].name, ")", NULL);
		else if (bind_is(ar, "len"))
			putv(o, "len(_", it->args[i - 1].name, ")", NULL);
		else if (bind_is(ar, "array"))
			putv(o, "_", ar->name, "_c", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "len(_", it->args[i - 1].name, ")", NULL);
		else if ((int)i == cb)
			putv(o, "_", ar->name, NULL);
		else if (strcmp(t, "ctypes.c_char_p") == 0) {
			puts_(o, "_s(");
			ident(o, ar->name);
			puts_(o, ")");
		} else
			ident(o, ar->name);
	}
	puts_(o, ")\n");
	if (cb >= 0) {
		putv(o, "    _callbacks[(\"", it->name, "\", ", NULL);
		ident(o, it->args[0].name);
		putv(o, ")] = _", it->args[cb].name, "\n", NULL);
	}

	/* the result */
	if (caller)
		puts_(o, "    r = _take(r)\n");
	else if (str)
		puts_(o, "    r = _str(r)\n");
	if (nout == 0) {
		if (!none)
			puts_(o, "    return r\n");
		return 0;
	}
	puts_(o, "    return ");
	if (!none)
		puts_(o, "r");
	{
		int any = !none;
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			if (any)
				puts_(o, ", ");
			any = 1;
			if (bind_is(ar, "out"))
				putv(o, "_", ar->name, ".value", NULL);
			else
				putv(o, "_", ar->name, ".raw[:r] if r > 0 else b\"\"", NULL);
		}
	}
	puts_(o, "\n");
	return 0;
}

int
bind_python(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i;

	putv(o,
	    "# seatuya_ffi.py -- the raw layer of seatuya's Python binding.\n"
	    "# ", bind_made(), "\n"
	    "# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\"\"\"Every call of libseatuya (seatuya(3)) through ctypes, under its C name.\n"
	    "\n"
	    "The arguments are the C call's, except: an out argument is not passed\n"
	    "but returned; bytes are passed as one bytes object (their length goes\n"
	    "with them); a buffer the call fills is given by its size (default\n"
	    "4096) and returned as bytes; an array is passed as one sequence.\n"
	    "Strings may be str, bytes or None.  A call with outputs returns\n"
	    "(result, output, ...), or the output alone when it returns nothing.\n"
	    "A string the caller must free is copied and freed here.  The\n"
	    "idiomatic layer is seatuya.py.\n"
	    "\"\"\"\n"
	    "\n"
	    "import ctypes\n"
	    "import ctypes.util\n"
	    "import os\n"
	    "from enum import IntEnum\n"
	    "\n"
	    "\n"
	    "def _load():\n"
	    "    name = os.environ.get(\"SEATUYA_LIB\")\n"
	    "    if name:\n"
	    "        return ctypes.CDLL(name)\n"
	    "    names = [\"libseatuya.so.2\", \"libseatuya.so\", \"libseatuya.2.dylib\",\n"
	    "             \"libseatuya.dylib\", \"libseatuya-0.dll\", \"seatuya.dll\"]\n"
	    "    found = ctypes.util.find_library(\"seatuya\")\n"
	    "    if found:\n"
	    "        names.insert(0, found)\n"
	    "    for n in names:\n"
	    "        try:\n"
	    "            return ctypes.CDLL(n)\n"
	    "        except OSError:\n"
	    "            pass\n"
	    "    raise OSError(\"libseatuya not found: install it, or set SEATUYA_LIB\")\n"
	    "\n"
	    "\n"
	    "lib = _load()\n"
	    "_callbacks = {}\n"
	    "\n"
	    "\n"
	    "def _s(v):\n"
	    "    if v is None or isinstance(v, bytes):\n"
	    "        return v\n"
	    "    return str(v).encode(\"utf-8\")\n"
	    "\n"
	    "\n"
	    "def _str(b):\n"
	    "    return None if b is None else b.decode(\"utf-8\", \"replace\")\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "\n"
	    "\n"
	    "def _take(p):\n"
	    "    \"\"\"A string the caller frees: copied, then freed.\"\"\"\n"
	    "    if not p:\n"
	    "        return None\n"
	    "    s = ctypes.string_at(p).decode(\"utf-8\", \"replace\")\n"
	    "    lib.tuya_free_string(p)\n"
	    "    return s\n",
	    NULL);

	/* types first: the calls name them */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_ENUM)
			enumeration(o, it);
		else if (it->kind == API_CONST)
			putv(o, "\n", it->name, " = ", it->value, "\n", NULL);
		else if (it->kind == API_CALLBACK && callback(o, a, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n\n# ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
