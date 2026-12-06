/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_dart.c -- genapi's writer of the raw layer of the Dart binding,
 * bindings/dart/lib/seatuya_ffi.dart: every call of the description
 * through dart:ffi alone (no package:ffi, so nothing is fetched).  Each C
 * function is looked up as c_NAME with its exact native types; NAME, the
 * wrapper, applies the arguments' roles as the other writers do (an out
 * argument returned after the result, in a record; bytes as one
 * Uint8List; a filled buffer given by its size and returned as a
 * Uint8List; an array as one List<int>) and respects each string's owner
 * (a caller string copied, then freed once with tuya_free_string).  A
 * callback is a Dart function, made into a NativeCallable that is kept
 * while it is set and closed when replaced.  Handles are typed opaque
 * pointers (Pointer<TuyaDevice>); each enum is an abstract final class
 * TuyaNAME of int constants.  The idiomatic layer is seatuya.dart, by
 * hand.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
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

/* the Dart class of a handle: Tuya + its struct in CamelCase (TuyaDevice) */
static void
hclass(struct out *o, const struct api_item *h)
{
	puts_(o, "Tuya");
	bind_camel(o, h->strct);
}

/* the native type of C type T (NATIVE) or its Dart type (!NATIVE); 0 when none */
static int
ty(struct out *o, const struct api *a, const char *t, int native)
{
	static const struct {
		const char *c, *n, *d;
	} map[] = {
		{ "void", "Void", "void" },
		{ "int", "Int32", "int" },
		{ "int32_t", "Int32", "int" },
		{ "uint16_t", "Uint16", "int" },
		{ "intptr_t", "IntPtr", "int" },
		{ "double", "Double", "double" },
		{ "bool", "Bool", "bool" },
		{ "const char *", "Pointer<Uint8>", "Pointer<Uint8>" },
		{ "const char **", "Pointer<Pointer<Uint8>>", "Pointer<Pointer<Uint8>>" },
		{ "char *", "Pointer<Uint8>", "Pointer<Uint8>" },
		{ "void *", "Pointer<Void>", "Pointer<Void>" },
		{ "unsigned char *", "Pointer<Uint8>", "Pointer<Uint8>" },
		{ "const unsigned char *", "Pointer<Uint8>", "Pointer<Uint8>" },
		{ "const uint16_t *", "Pointer<Uint16>", "Pointer<Uint16>" },
	};
	const struct api_item *h;
	size_t i;

	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0) {
			puts_(o, native ? map[i].n : map[i].d);
			return 1;
		}
	if (callback_of(a, t)) {
		putv(o, "Pointer<NativeFunction<", t, "_native>>", NULL);
		return 1;
	}
	if (strncmp(t, "enum ", 5) == 0) {
		if (strchr(t, '*'))
			puts_(o, "Pointer<Int32>");
		else
			puts_(o, native ? "Int32" : "int");
		return 1;
	}
	if ((h = handle_of(a, t, "*"))) {
		puts_(o, "Pointer<");
		hclass(o, h);
		puts_(o, ">");
		return 1;
	}
	if ((h = handle_of(a, t, "**"))) {
		puts_(o, "Pointer<Pointer<");
		hclass(o, h);
		puts_(o, ">>");
		return 1;
	}
	return 0;
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "dart: %s: no dart:ffi type for \"%s\"", name, type);
	return -1;
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

/* NAME as a Dart identifier: Dart's reserved words get an underscore */
static void
dname(struct out *o, const char *name)
{
	static const char *const reserved[] = {
		"in", "is", "new", "var", "default", "switch", "case", "class", "final",
		"const", "void", "null", "true", "false", "this", "super", "do", "if",
		"else", "for", "while", "return", "try", "catch", "with", "enum",
	};
	size_t i;

	puts_(o, name);
	for (i = 0; i < sizeof reserved / sizeof *reserved; i++)
		if (strcmp(name, reserved[i]) == 0)
			puts_(o, "_");
}

/* S in a single-quoted Dart string: \\, ' and $ escaped */
static void
dstr(struct out *o, const char *s)
{
	puts_(o, "'");
	for (; *s; s++) {
		if (*s == '\\' || *s == '\'' || *s == '$')
			puts_(o, "\\");
		put(o, s, 1);
	}
	puts_(o, "'");
}

/* the Dart type an argument of the wrapper takes */
static int
argty(struct out *o, const struct api *a, const struct api_arg *ar)
{
	if (bind_is(ar, "bytes"))
		puts_(o, "Uint8List?");
	else if (bind_is(ar, "array"))
		puts_(o, "List<int>?");
	else if (bind_is(ar, "cap"))
		puts_(o, "int");
	else if (strcmp(ar->type, "const char *") == 0)
		puts_(o, "String?");
	else if (callback_of(a, ar->type)) {
		const struct api_item *cb = callback_of(a, ar->type);
		size_t j;
		int sep = 0;
		puts_(o, "void Function(");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, sep ? ", " : "");
			sep = 1;
			if (bind_is(ca, "bytes"))
				puts_(o, "Uint8List");
			else if (!ty(o, a, ca->type, 0))
				return 0;
			putv(o, " ", ca->name, NULL);
		}
		puts_(o, ")?");
	} else
		return ty(o, a, ar->type, 0);
	return 1;
}

/* the Dart type of a call's result, as the wrapper returns it */
static int
resty(struct out *o, const struct api *a, const struct api_item *it)
{
	if (it->result == API_RESULT_CALLER || strcmp(it->returns, "const char *") == 0)
		puts_(o, "String?");
	else
		return ty(o, a, it->returns, 0);
	return 1;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE;
	int cbi = -1, first = 1, nalloc = 0;

	/* the C function, with its native types */
	putv(o, "\nfinal ", NULL);
	if (!ty(o, a, it->returns, 0))
		return fail(err, errlen, it->name, it->returns);
	puts_(o, " Function(");
	for (i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		if (!ty(o, a, it->args[i].type, 0))
			return fail(err, errlen, it->name, it->args[i].type);
		if (callback_of(a, it->args[i].type))
			cbi = (int)i;
	}
	putv(o, ") c_", it->name, " = seatuyaLib.lookupFunction<", NULL);
	ty(o, a, it->returns, 1);
	puts_(o, " Function(");
	for (i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		ty(o, a, it->args[i].type, 1);
	}
	puts_(o, "), ");
	ty(o, a, it->returns, 0);
	puts_(o, " Function(");
	for (i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		ty(o, a, it->args[i].type, 0);
	}
	putv(o, ")>('", it->name, "');\n", NULL);

	/* the wrapper */
	putv(o, "\n/// ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated) {
		puts_(o, "@Deprecated(");
		dstr(o, it->deprecated);
		puts_(o, ")\n");
	}
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer")
		    || bind_is(&it->args[i], "frame"))
			nout++;
	if (nout == 0) {
		if (none)
			puts_(o, "void");
		else if (!resty(o, a, it))
			return fail(err, errlen, it->name, it->returns);
	} else if (none && nout == 1) {
		for (i = 0; i < it->nargs; i++)
			if (bind_is(&it->args[i], "out") && strcmp(it->args[i].type, "const char **") == 0)
				puts_(o, "String?");
			else if (bind_is(&it->args[i], "out"))
				ty(o, a, it->args[i].type, 0);
			else if (bind_is(&it->args[i], "buffer") || bind_is(&it->args[i], "frame"))
				puts_(o, "Uint8List");
	} else {
		int sep = 0;
		puts_(o, "(");
		if (!none) {
			resty(o, a, it);
			puts_(o, " value");
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const struct api_item *h;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			puts_(o, sep ? ", " : "");
			sep = 1;
			if (bind_is(ar, "out") && strcmp(ar->type, "const char **") == 0) {
				puts_(o, "String?");
			} else if (bind_is(ar, "out") && (h = handle_of(a, ar->type, "**"))) {
				puts_(o, "Pointer<");
				hclass(o, h);
				puts_(o, ">");
			} else if (bind_is(ar, "out"))
				puts_(o, "int");
			else
				puts_(o, "Uint8List");
			putv(o, " ", ar->name, NULL);
		}
		puts_(o, ")");
	}
	putv(o, " ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (skipped(ar))
			continue;
		if (bind_is(ar, "cap"))
			continue;
		puts_(o, first ? "" : ", ");
		first = 0;
		if (!argty(o, a, ar))
			return fail(err, errlen, it->name, ar->type);
		puts_(o, " ");
		dname(o, ar->name);
	}
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "cap")) {
			putv(o, first ? "[" : ", [", "int ", NULL);
			dname(o, it->args[i].name);
			puts_(o, " = 4096]");
			first = 0;
		}
	puts_(o, ") {\n");

	/* what is allocated, freed in finally */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		const struct api_item *h;
		if (bind_is(ar, "out")) {
			if (strcmp(ar->type, "const char **") == 0) {
				putv(o, "  final _", n, " = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());\n", NULL);
			} else if ((h = handle_of(a, ar->type, "**"))) {
				putv(o, "  final _", n, " = _alloc<Pointer<", NULL);
				hclass(o, h);
				puts_(o, ">>(sizeOf<Pointer<Void>>());\n");
			} else
				putv(o, "  final _", n, " = _alloc<Int32>(4);\n", NULL);
			nalloc = 1;
		} else if (bind_is(ar, "buffer")) {
			putv(o, "  final _", n, "_size = ", NULL);
			dname(o, it->args[i + 1].name);
			puts_(o, " > 1 ? ");
			dname(o, it->args[i + 1].name);
			putv(o, " : 1;\n  final _", n, " = _alloc<Uint8>(_", n, "_size);\n", NULL);
			nalloc = 1;
		} else if (bind_is(ar, "frame")) {
			putv(o, "  final _", n, " = _alloc<Uint8>(1024);\n", NULL);
			nalloc = 1;
		} else if (bind_is(ar, "bytes")) {
			putv(o, "  final _", n, " = _bytes(", NULL);
			dname(o, n);
			puts_(o, ");\n");
			nalloc = 1;
		} else if (bind_is(ar, "array")) {
			putv(o, "  final _", n, " = _uint16s(", NULL);
			dname(o, n);
			puts_(o, ");\n");
			nalloc = 1;
		} else if (strcmp(ar->type, "const char *") == 0) {
			putv(o, "  final _", n, " = _cstr(", NULL);
			dname(o, n);
			puts_(o, ");\n");
			nalloc = 1;
		}
	}
	if ((int)cbi >= 0) {
		const struct api_arg *ar = &it->args[cbi];
		const struct api_item *cb = callback_of(a, ar->type);
		size_t j;
		int sep = 0;
		putv(o, "  final _key = ", NULL);
		dname(o, it->args[0].name);
		putv(o, ".address;\n  _callbacks.remove(_key)?.close();\n"
		    "  NativeCallable<", ar->type, "_native>? _", ar->name, ";\n  if (", NULL);
		dname(o, ar->name);
		putv(o, " != null) {\n    final _fn = ", NULL);
		dname(o, ar->name);
		putv(o, ";\n    _", ar->name, " = NativeCallable<", ar->type, "_native>.isolateLocal((", NULL);
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			puts_(o, j ? ", " : "");
			if (!ty(o, a, ca->type, 0))
				return fail(err, errlen, cb->name, ca->type);
			putv(o, " ", ca->name, NULL);
		}
		puts_(o, ") {\n      _fn(");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, sep ? ", " : "");
			sep = 1;
			if (bind_is(ca, "bytes"))
				putv(o, "Uint8List.fromList(", ca->name, ".asTypedList(", cb->args[j + 1].name, "))",
				    NULL);
			else
				puts_(o, ca->name);
		}
		putv(o, ");\n    });\n    _callbacks[_key] = _", ar->name, ";\n  }\n", NULL);
	}

	if (nalloc)
		puts_(o, "  try {\n  ");
	puts_(o, none ? "  " : "  final r = ");
	putv(o, "c_", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")
		    || strcmp(ar->type, "const char *") == 0)
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "bytes") || bind_is(ar, "array"))
			putv(o, "_", n, ".$1", NULL);
		else if (bind_is(ar, "len") || bind_is(ar, "count"))
			putv(o, "_", it->args[i - 1].name, ".$2", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "_", it->args[i - 1].name, "_size", NULL);
		else if ((int)i == cbi)
			putv(o, "_", n, "?.nativeFunction ?? nullptr", NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, "nullptr");
		else
			dname(o, n);
	}
	puts_(o, ");\n");

	/* the result */
	{
		const char *ind = nalloc ? "    " : "  ";
		int sep = 0;
		if (none && nout == 0)
			;
		else {
			putv(o, ind, "return ", NULL);
			if (nout > 1 || (!none && nout))
				puts_(o, "(");
			if (!none) {
				if (it->result == API_RESULT_CALLER)
					puts_(o, "_take(r)");
				else if (strcmp(it->returns, "const char *") == 0)
					puts_(o, "_str(r)");
				else
					puts_(o, "r");
				sep = 1;
			}
			for (i = 0; i < it->nargs; i++) {
				const struct api_arg *ar = &it->args[i];
				const char *n = ar->name;
				if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
					continue;
				puts_(o, sep ? ", " : "");
				sep = 1;
				if (bind_is(ar, "out") && strcmp(ar->type, "const char **") == 0)
					putv(o, "_str(_", n, ".value)", NULL);
				else if (bind_is(ar, "out"))
					putv(o, "_", n, ".value", NULL);
				else
					putv(o, "Uint8List.fromList(_", n, ".asTypedList(r > 0 ? r : 0))", NULL);
			}
			if (nout > 1 || (!none && nout))
				puts_(o, ")");
			puts_(o, ";\n");
		}
	}
	if (nalloc) {
		puts_(o, "  } finally {\n");
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const char *n = ar->name;
			if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")
			    || strcmp(ar->type, "const char *") == 0)
				putv(o, "    _free(_", n, ");\n", NULL);
			else if (bind_is(ar, "bytes") || bind_is(ar, "array"))
				putv(o, "    _free(_", n, ".$1);\n", NULL);
		}
		puts_(o, "  }\n");
	}
	puts_(o, "}\n");
	return 0;
}

int
bind_dart(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// seatuya_ffi.dart -- the raw layer of seatuya's Dart binding.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// Every call of libseatuya (seatuya(3)) through dart:ffi, under its C\n"
	    "// name; c_NAME is the bare C function.  The arguments are the C call's,\n"
	    "// except: an out argument is not passed but returned after the result, in\n"
	    "// a record; bytes are one Uint8List (their length goes with them); a buffer\n"
	    "// the call fills is given by its size (default 4096) and returned as a\n"
	    "// Uint8List; an array is one List<int>; a callback is a Dart function, and\n"
	    "// its ctx is not given.  A string the caller must free is copied and freed\n"
	    "// here.  The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer\n"
	    "// is seatuya.dart.\n"
	    "\n"
	    "// ignore_for_file: non_constant_identifier_names, constant_identifier_names, camel_case_types, deprecated_member_use_from_same_package\n"
	    "\n"
	    "library;\n"
	    "\n"
	    "import 'dart:convert';\n"
	    "import 'dart:ffi';\n"
	    "import 'dart:io';\n"
	    "import 'dart:typed_data';\n"
	    "\n"
	    "/// libseatuya: SEATUYA_LIB, or the system's\n"
	    "final DynamicLibrary seatuyaLib = DynamicLibrary.open(\n"
	    "    Platform.environment['SEATUYA_LIB'] ??\n"
	    "        (Platform.isMacOS\n"
	    "            ? 'libseatuya.dylib'\n"
	    "            : Platform.isWindows\n"
	    "                ? 'seatuya.dll'\n"
	    "                : 'libseatuya.so.2'));\n"
	    "\n"
	    "// C's malloc and free, for what is passed: dart:ffi alone has none\n"
	    "final DynamicLibrary _libc = Platform.isWindows\n"
	    "    ? DynamicLibrary.open('ucrtbase.dll')\n"
	    "    : DynamicLibrary.process();\n"
	    "final Pointer<Void> Function(int) _malloc = _libc\n"
	    "    .lookupFunction<Pointer<Void> Function(Size), Pointer<Void> Function(int)>('malloc');\n"
	    "final void Function(Pointer<Void>) _cfree = _libc\n"
	    "    .lookupFunction<Void Function(Pointer<Void>), void Function(Pointer<Void>)>('free');\n"
	    "\n"
	    "Pointer<T> _alloc<T extends NativeType>(int size) {\n"
	    "  final p = _malloc(size);\n"
	    "  if (p == nullptr) throw StateError('seatuya: no memory');\n"
	    "  return p.cast<T>();\n"
	    "}\n"
	    "\n"
	    "void _free(Pointer p) {\n"
	    "  if (p != nullptr) _cfree(p.cast<Void>());\n"
	    "}\n"
	    "\n"
	    "// S as a C string, UTF-8; null is NULL\n"
	    "Pointer<Uint8> _cstr(String? s) {\n"
	    "  if (s == null) return nullptr;\n"
	    "  final b = utf8.encode(s);\n"
	    "  final p = _alloc<Uint8>(b.length + 1);\n"
	    "  p.asTypedList(b.length).setAll(0, b);\n"
	    "  p[b.length] = 0;\n"
	    "  return p;\n"
	    "}\n"
	    "\n"
	    "// a C string, or null\n"
	    "String? _str(Pointer<Uint8> p) {\n"
	    "  if (p == nullptr) return null;\n"
	    "  var n = 0;\n"
	    "  while (p[n] != 0) {\n"
	    "    n++;\n"
	    "  }\n"
	    "  return utf8.decode(p.asTypedList(n), allowMalformed: true);\n"
	    "}\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "// a string the caller frees: copied, then freed\n"
	    "String? _take(Pointer<Uint8> p) {\n"
	    "  if (p == nullptr) return null;\n"
	    "  final s = _str(p);\n"
	    "  c_tuya_free_string(p);\n"
	    "  return s;\n"
	    "}\n"
	    "\n",
	    NULL);
	putv(o,
	    "// bytes, copied to C, and their length; null is none\n"
	    "(Pointer<Uint8>, int) _bytes(Uint8List? b) {\n"
	    "  if (b == null) return (nullptr, 0);\n"
	    "  final p = _alloc<Uint8>(b.isEmpty ? 1 : b.length);\n"
	    "  p.asTypedList(b.length).setAll(0, b);\n"
	    "  return (p, b.length);\n"
	    "}\n"
	    "\n"
	    "// numbers as uint16_t values, and how many\n"
	    "(Pointer<Uint16>, int) _uint16s(List<int>? v) {\n"
	    "  if (v == null) return (nullptr, 0);\n"
	    "  final p = _alloc<Uint16>(2 * (v.isEmpty ? 1 : v.length));\n"
	    "  for (var i = 0; i < v.length; i++) {\n"
	    "    p[i] = v[i];\n"
	    "  }\n"
	    "  return (p, v.length);\n"
	    "}\n"
	    "\n"
	    "// the callbacks set, kept while they are, by handle\n"
	    "final Map<int, NativeCallable> _callbacks = {};\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n/// ", it->name, ", a handle\nfinal class ", NULL);
			hclass(o, it);
			puts_(o, " extends Opaque {}\n");
		} else if (it->kind == API_CONST)
			putv(o, "\nconst int ", it->name, " = ", it->value, ";\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n// enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "const int ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			putv(o, "\n/// enum ", it->name, "\nabstract final class Tuya", NULL);
			bind_camel(o, it->name);
			puts_(o, " {\n");
			for (j = 0; j < it->nvalues; j++) {
				const char *m = it->values[j].name + cut;
				putv(o, "  static const int ", (m[0] >= '0' && m[0] <= '9') ? "_" : "", m, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "}\n");
		} else if (it->kind == API_CALLBACK) {
			putv(o, "\n/// ", it->summary ? it->summary : it->name, "\ntypedef ", it->name,
			    "_native = ", NULL);
			if (!ty(o, a, it->returns, 1))
				return fail(err, errlen, it->name, it->returns);
			puts_(o, " Function(");
			for (j = 0; j < it->nargs; j++) {
				puts_(o, j ? ", " : "");
				if (!ty(o, a, it->args[j].type, 1))
					return fail(err, errlen, it->name, it->args[j].type);
			}
			puts_(o, ");\n");
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n// ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
