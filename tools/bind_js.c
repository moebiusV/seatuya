/*
 * bind_js.c -- genapi's writers of the raw layer of the JavaScript
 * binding: bindings/node/seatuya_ffi.js (js), every call of the
 * description through koffi, and bindings/node/seatuya_ffi.d.ts (ts), its
 * TypeScript declarations.  Each C function is bound as c.NAME with its
 * exact types; NAME, the wrapper, applies the arguments' roles as the
 * other writers do (an out argument returned, bytes as one Buffer or
 * string, a filled buffer returned as a Buffer, an array as one Array, a
 * callback kept alive while set) and respects each string's owner (a
 * caller string copied, then freed once with tuya_free_string).  With
 * outputs a wrapper returns [result, output, ...], or the output alone for
 * a void call.  The idiomatic layer is seatuya.js, by hand.  Copyright (c)
 * 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
is_callback(const struct api *a, const char *t)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return 1;
	return 0;
}

static int
is_typedef(const struct api *a, const char *t, size_t n)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_TYPEDEF && strlen(a->items[i].name) == n
		    && strncmp(a->items[i].name, t, n) == 0)
			return 1;
	return 0;
}

/* the C type T as koffi reads it, into O: an enum is an int, unsigned
   char is uint8_t, a callback is a pointer to its prototype; 0, or -1
   when T is not one koffi is told of */
static int
ktype(struct out *o, const struct api *a, const char *t)
{
	static const char *const known[] = {
		"void", "int", "int32_t", "uint16_t", "intptr_t", "double", "bool",
		"const char *", "const char **", "char *", "void *", "const uint16_t *",
	};
	const char *s = t;
	size_t i, n;

	if (strncmp(s, "enum ", 5) == 0) {
		n = strcspn(s + 5, " *");
		puts_(o, "int");
		puts_(o, s + 5 + n);
		return 0;
	}
	if (strcmp(s, "unsigned char *") == 0 || strcmp(s, "const unsigned char *") == 0) {
		puts_(o, strncmp(s, "const ", 6) == 0 ? "const uint8_t *" : "uint8_t *");
		return 0;
	}
	if (is_callback(a, s)) {
		putv(o, s, " *", NULL);
		return 0;
	}
	for (i = 0; i < sizeof known / sizeof *known; i++)
		if (strcmp(known[i], s) == 0) {
			puts_(o, s);
			return 0;
		}
	if (strncmp(s, "const ", 6) == 0)
		s += 6;
	n = strcspn(s, " *");
	if (n && is_typedef(a, s, n)) {
		puts_(o, t);
		return 0;
	}
	return -1;
}

/* NAME, safe as a JavaScript identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"arguments", "await", "break", "case", "catch", "class", "const",
		"continue", "debugger", "default", "delete", "do", "else", "enum",
		"eval", "export", "extends", "false", "finally", "for", "function",
		"if", "implements", "import", "in", "instanceof", "interface", "let",
		"new", "null", "package", "private", "protected", "public", "return",
		"static", "super", "switch", "this", "throw", "true", "try",
		"typeof", "var", "void", "while", "with", "yield",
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
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "js: %s: no koffi type for \"%s\"", name, type);
	return -1;
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer");
}

static int
output(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame");
}

/* 1 when a plain (passed) argument follows the I-th */
static int
passed_after(const struct api_item *it, size_t i)
{
	size_t j;
	for (j = i + 1; j < it->nargs; j++)
		if (!skipped(&it->args[j]) && !bind_is(&it->args[j], "cap"))
			return 1;
	return 0;
}

/* the koffi prototype of IT, "RET NAME(T, T)"; CALLER: the result is a
   string the caller frees, so a void * */
static int
proto(struct out *o, const struct api *a, const struct api_item *it, int caller, char *err, size_t errlen)
{
	size_t i;
	if (caller)
		puts_(o, "void *");
	else if (ktype(o, a, it->returns) != 0)
		return fail(err, errlen, it->name, it->returns);
	if (!caller && it->returns[strlen(it->returns) - 1] != '*')
		puts_(o, " ");
	putv(o, it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			puts_(o, "_Out_ ");
		if (ktype(o, a, ar->type) != 0)
			return fail(err, errlen, it->name, ar->type);
	}
	puts_(o, ")");
	return 0;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int newh = it->result == API_RESULT_NEW;
	int cb = -1, first = 1;

	putv(o, "\nc.", it->name, " = lib.func('", NULL);
	if (proto(o, a, it, caller, err, errlen) != 0)
		return -1;
	putv(o, "');\n\n/** ", it->summary ? it->summary : it->name, NULL);
	if (it->deprecated)
		putv(o, "\n * @deprecated ", it->deprecated, ".", NULL);
	putv(o, " */\nfunction ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (skipped(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		ident(o, ar->name);
		if (bind_is(ar, "cap") && !passed_after(it, i))
			puts_(o, " = 4096");
	}
	puts_(o, ") {\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			nout++;
			putv(o, "  const _", n, " = [null];\n", NULL);
		} else if (bind_is(ar, "buffer")) {
			nout++;
			putv(o, "  const _", n, " = Buffer.alloc(Math.max(Number(", NULL);
			ident(o, it->args[i + 1].name);
			puts_(o, "), 1));\n");
		} else if (bind_is(ar, "frame")) {
			nout++;
			putv(o, "  const _", n, " = Buffer.alloc(1024);\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "  const _", n, " = _bytes(", NULL);
			ident(o, n);
			puts_(o, ");\n");
		} else if (bind_is(ar, "array")) {
			putv(o, "  const _", n, " = Uint16Array.from(", NULL);
			ident(o, n);
			puts_(o, " || []);\n");
		} else if (is_callback(a, ar->type)) {
			cb = (int)i;
			putv(o, "  const _", n, " = _", ar->type, "(", NULL);
			ident(o, n);
			puts_(o, ");\n");
		}
	}

	putv(o, "  ", none ? "" : "let r = ", "c.", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")
		    || bind_is(ar, "bytes") || bind_is(ar, "array") || (int)i == cb)
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "len"))
			putv(o, "_", it->args[i - 1].name, ".length", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "_", it->args[i - 1].name, ".length", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "_", it->args[i - 1].name, ".length", NULL);
		else
			ident(o, n);
	}
	puts_(o, ");\n");
	if (cb >= 0) {
		puts_(o, "  _keep('");
		puts_(o, it->name);
		puts_(o, "', ");
		ident(o, it->args[0].name);
		putv(o, ", _", it->args[cb].name, ");\n", NULL);
	}
	if (caller)
		puts_(o, "  r = _take(r);\n");
	else if (newh)
		puts_(o, "  if (r === null) return null;\n");

	if (nout == 0) {
		puts_(o, none ? "}\n" : "  return r;\n}\n");
		return 0;
	}
	puts_(o, "  return ");
	if (!none || nout > 1)
		puts_(o, "[");
	{
		int sep = 0;
		if (!none) {
			puts_(o, "r");
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (!output(ar))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (bind_is(ar, "out"))
				putv(o, "_", ar->name, "[0]", NULL);
			else
				putv(o, "(r > 0 ? Buffer.from(_", ar->name, ".subarray(0, r)) : Buffer.alloc(0))", NULL);
		}
	}
	if (!none || nout > 1)
		puts_(o, "]");
	puts_(o, ";\n}\n");
	return 0;
}

static int
callback(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	int sep = 0;

	putv(o, "\n/** ", it->summary ? it->summary : it->name, " */\nkoffi.proto('", NULL);
	if (ktype(o, a, it->returns) != 0)
		return fail(err, errlen, it->name, it->returns);
	putv(o, " ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		if (ktype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
	}
	putv(o, ")');\n\n/* a JavaScript function as a ", it->name,
	    " (null: NULL); bytes come as a Buffer */\nfunction _", it->name,
	    "(fn) {\n  if (fn == null) return null;\n  return koffi.register((", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		ident(o, it->args[i].name);
	}
	puts_(o, ") => fn(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (sep)
			puts_(o, ", ");
		sep = 1;
		if (bind_is(ar, "bytes")) {
			puts_(o, "_copy(");
			ident(o, ar->name);
			puts_(o, ", ");
			ident(o, it->args[i + 1].name);
			puts_(o, ")");
		} else
			ident(o, ar->name);
	}
	putv(o, "), koffi.pointer('", it->name, "'));\n}\n", NULL);
	return 0;
}

int
bind_js(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// seatuya_ffi.js -- the raw layer of seatuya's JavaScript binding.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// Every call of libseatuya (seatuya(3)) through koffi, under its C name;\n"
	    "// c.NAME is the bare C function.  The arguments are the C call's, except:\n"
	    "// an out argument is not passed but returned; bytes are passed as one\n"
	    "// Buffer or string (their length goes with them); a buffer the call fills\n"
	    "// is given by its size (default 4096) and returned as a Buffer; an array\n"
	    "// is passed as one Array.  A call with outputs returns [result, output,\n"
	    "// ...], or the output alone when it returns nothing.  A string the caller\n"
	    "// must free is copied and freed here.  The idiomatic layer is seatuya.js.\n"
	    "\n"
	    "'use strict';\n"
	    "\n"
	    "const koffi = require('koffi');\n"
	    "\n"
	    "const lib = koffi.load(process.env.SEATUYA_LIB ||\n"
	    "  (process.platform === 'darwin' ? 'libseatuya.dylib' :\n"
	    "   process.platform === 'win32' ? 'seatuya.dll' : 'libseatuya.so.2'));\n"
	    "const c = {};\n"
	    "\n"
	    "// callbacks, kept alive while they are set: \"call address\" -> registered\n"
	    "const CALLBACKS = new Map();\n"
	    "function _keep(call, handle, cb) {\n"
	    "  const k = call + ' ' + koffi.address(handle);\n"
	    "  const old = CALLBACKS.get(k);\n"
	    "  if (old) koffi.unregister(old);\n"
	    "  if (cb) CALLBACKS.set(k, cb); else CALLBACKS.delete(k);\n"
	    "}\n"
	    "\n"
	    "// a Buffer of what the caller passed as bytes\n"
	    "function _bytes(v) {\n"
	    "  if (v == null) return Buffer.alloc(0);\n"
	    "  return Buffer.isBuffer(v) ? v : typeof v === 'string' ? Buffer.from(v) : Buffer.from(v);\n"
	    "}\n"
	    "\n"
	    "// N bytes at P, copied\n"
	    "function _copy(p, n) {\n"
	    "  return n > 0 && p ? Buffer.from(koffi.decode(p, koffi.array('uint8_t', n))) : Buffer.alloc(0);\n"
	    "}\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF)
			putv(o, "\nkoffi.opaque('", it->name, "');\n", NULL);
	}
	if (bind_has_caller(a))
		putv(o, "\nc.tuya_free_string = lib.func('void tuya_free_string(void *)');\n"
	    "\n"
	    "// a string the caller frees: copied, then freed\n"
	    "function _take(p) {\n"
	    "  if (p === null) return null;\n"
	    "  const s = koffi.decode(p, 'char', -1);\n"
	    "  c.tuya_free_string(p);\n"
	    "  return s;\n"
	    "}\n", NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\nconst ", it->name, " = ", it->value, ";\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n// enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "const ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "const ");
			bind_camel(o, it->name);
			puts_(o, " = Object.freeze({\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  ", it->values[j].name + cut, ": ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "});\n");
		} else if (it->kind == API_CALLBACK && callback(o, a, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n// ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && strcmp(it->name, "tuya_free_string") == 0)
			putv(o, "\n/** ", it->summary ? it->summary : it->name,
			    " */\nfunction tuya_free_string(str) {\n  c.tuya_free_string(str);\n}\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}

	puts_(o, "\nmodule.exports = {\n  koffi,\n  lib,\n  c,\n  CALLBACKS,\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST || it->kind == API_CALL)
			putv(o, "  ", it->name, ",\n", NULL);
		else if (it->kind == API_ENUM) {
			for (j = 0; j < it->nvalues; j++)
				putv(o, "  ", it->values[j].name, ",\n", NULL);
			puts_(o, "  ");
			bind_camel(o, it->name);
			puts_(o, ",\n");
		}
	}
	puts_(o, "};\n");
	return 0;
}

/* ---- TypeScript ---- */

/* the TypeScript type of argument AR (RESULT: of a call's result) */
static int
tstype(struct out *o, const struct api *a, const char *t, const struct api_arg *ar)
{
	if (ar && bind_is(ar, "bytes")) {
		puts_(o, "Buffer | Uint8Array | string");
		return 0;
	}
	if (ar && bind_is(ar, "array")) {
		puts_(o, "number[]");
		return 0;
	}
	if (ar && bind_is(ar, "ctx")) {
		puts_(o, "unknown");
		return 0;
	}
	if (is_callback(a, t)) {
		bind_camel(o, t);
		puts_(o, " | null");
		return 0;
	}
	if (strcmp(t, "void") == 0)
		puts_(o, "void");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "boolean");
	else if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		puts_(o, "string | null");
	else if (strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || strcmp(t, "intptr_t") == 0 || strcmp(t, "double") == 0 || strncmp(t, "enum ", 5) == 0)
		puts_(o, "number");
	else if (strcmp(t, "void *") == 0)
		puts_(o, "unknown");
	else {
		const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
		size_t n = strcspn(s, " *");
		if (!n || !is_typedef(a, s, n))
			return -1;
		puts_(o, "Pointer | null");
	}
	return 0;
}

static int
tsout(struct out *o, const struct api *a, const struct api_arg *ar)
{
	char t[128];
	size_t n;
	if (!bind_is(ar, "out")) {
		puts_(o, "Buffer");
		return 0;
	}
	n = strlen(ar->type);
	if (n < 2 || n - 1 >= sizeof t)
		return -1;
	memcpy(t, ar->type, n - 1);    /* "T *" without its last star */
	t[n - 1] = '\0';
	while (n > 1 && t[n - 2] == ' ')
		t[--n - 1] = '\0';
	return tstype(o, a, t, NULL);
}

static int
tscall(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE, first = 1;

	putv(o, "\n/** ", it->summary ? it->summary : it->name, NULL);
	if (it->deprecated)
		putv(o, "\n * @deprecated ", it->deprecated, ".", NULL);
	putv(o, " */\nexport function ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (skipped(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		ident(o, ar->name);
		if (bind_is(ar, "cap") && !passed_after(it, i))
			puts_(o, "?");
		puts_(o, ": ");
		if (bind_is(ar, "cap"))
			puts_(o, "number");
		else if (tstype(o, a, ar->type, ar) != 0)
			return fail(err, errlen, it->name, ar->type);
	}
	puts_(o, "): ");
	for (i = 0; i < it->nargs; i++)
		if (output(&it->args[i]))
			nout++;
	if (nout && (!none || nout > 1))
		puts_(o, "[");
	if (!(nout && none)) {
		if (it->result == API_RESULT_VALUE || it->result == API_RESULT_STATUS
		    || it->result == API_RESULT_COUNT || it->result == API_RESULT_NONE) {
			if (tstype(o, a, it->returns, NULL) != 0)
				return fail(err, errlen, it->name, it->returns);
		} else if (it->result == API_RESULT_NEW)
			puts_(o, "Pointer | null");
		else
			puts_(o, "string | null");
	}
	{
		int sep = !(nout && none);
		for (i = 0; i < it->nargs; i++) {
			if (!output(&it->args[i]))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (tsout(o, a, &it->args[i]) != 0)
				return fail(err, errlen, it->name, it->args[i].type);
		}
	}
	if (nout && (!none || nout > 1))
		puts_(o, "]");
	puts_(o, ";\n");
	return 0;
}

int
bind_ts(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// seatuya_ffi.d.ts -- TypeScript declarations of seatuya_ffi.js.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "/// <reference types=\"node\" />\n"
	    "\n"
	    "/** a handle the library gave (a device, a configuration): opaque */\n"
	    "export type Pointer = { readonly __seatuyaPointer: unique symbol };\n"
	    "\n"
	    "/** koffi, the library and the bare C functions */\n"
	    "export const koffi: any;\n"
	    "export const lib: any;\n"
	    "export const c: Record<string, (...args: any[]) => any>;\n"
	    "export const CALLBACKS: Map<string, unknown>;\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\nexport const ", it->name, ": number;\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n// enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "export const ", it->values[j].name, ": ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "export const ");
			bind_camel(o, it->name);
			puts_(o, ": Readonly<{\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  ", it->values[j].name + cut, ": ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "}>;\n");
		} else if (it->kind == API_CALLBACK) {
			int sep = 0;
			putv(o, "\n/** ", it->summary ? it->summary : it->name, " */\nexport type ", NULL);
			bind_camel(o, it->name);
			puts_(o, " = (");
			for (j = 0; j < it->nargs; j++) {
				const struct api_arg *ar = &it->args[j];
				if (bind_is(ar, "len"))
					continue;
				if (sep)
					puts_(o, ", ");
				sep = 1;
				ident(o, ar->name);
				puts_(o, ": ");
				if (bind_is(ar, "bytes"))
					puts_(o, "Buffer");
				else if (tstype(o, a, ar->type, ar) != 0)
					return fail(err, errlen, it->name, ar->type);
			}
			puts_(o, ") => ");
			if (tstype(o, a, it->returns, NULL) != 0)
				return fail(err, errlen, it->name, it->returns);
			puts_(o, ";\n");
		}
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n// ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && strcmp(it->name, "tuya_free_string") == 0)
			putv(o, "\n/** ", it->summary ? it->summary : it->name,
			    " (strings are freed by this layer already) */\nexport function tuya_free_string(str: unknown): void;\n", NULL);
		else if (it->kind == API_CALL && tscall(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
