/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_swift.c -- genapi's writer of the raw layer of the Swift binding,
 * bindings/swift/Seatuya/SeatuyaFFI.swift: the namespace SeatuyaFFI, one
 * static function for every call of the description, over the C module
 * CSeatuya (a module map of <seatuya/seatuya.h>, so the C types are the
 * header's own, checked by the compiler).  Each function applies the
 * arguments' roles as the other writers do (an out argument returned in a
 * tuple after the result, bytes as one [UInt8], a filled buffer returned
 * as [UInt8], an array as one array), passes an enum as its Int32 value,
 * and respects each string's owner (a caller string copied, then freed
 * once with tuya_free_string).  A callback is a Swift closure, carried to
 * C through the call's ctx argument by a trampoline that captures nothing.
 * Each enum is also a Swift enum, and every constant a static let.  The
 * idiomatic layer is Device.swift, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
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

static int
is_handle(const struct api *a, const char *t)
{
	size_t i, n;
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0 && strcmp(s + n, " *") == 0)
			return 1;
	}
	return 0;
}

/* T is "enum NAME" (not a pointer): NAME's length, else 0 */
static size_t
enum_name(const char *t)
{
	if (strncmp(t, "enum ", 5) != 0 || strchr(t, '*'))
		return 0;
	return strlen(t + 5);
}

/* 1 when NAME is also an enum's name */
static int
enum_named(const struct api *a, const char *name)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_ENUM && strcmp(a->items[i].name, name) == 0)
			return 1;
	return 0;
}

/* an enum's Swift name: CamelCase, with "Enum" after a name Swift keeps
   for itself as a member ("Protocol", "Type"), as the Go binding does */
static void
enum_swift(struct out *o, const char *name)
{
	size_t start = o->len;
	bind_camel(o, name);
	if ((o->len - start == 8 && memcmp(o->s + start, "Protocol", 8) == 0)
	    || (o->len - start == 4 && memcmp(o->s + start, "Type", 4) == 0))
		puts_(o, "Enum");
}

/* the Swift type of a plain value of C type T, or NULL */
static const char *
stype(const char *t)
{
	static const struct {
		const char *c, *s;
	} map[] = {
		{ "int", "Int32" },
		{ "int32_t", "Int32" },
		{ "uint16_t", "UInt16" },
		{ "intptr_t", "Int" },
		{ "double", "Double" },
		{ "bool", "Bool" },
	};
	size_t i;
	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0)
			return map[i].s;
	if (enum_name(t))
		return "Int32";
	return NULL;
}

/* NAME, safe as a Swift identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"as", "break", "case", "catch", "class", "continue", "default", "defer",
		"deinit", "do", "else", "enum", "extension", "fallthrough", "false",
		"fileprivate", "for", "func", "guard", "if", "import", "in", "init",
		"inout", "internal", "is", "let", "nil", "operator", "private",
		"protocol", "public", "repeat", "rethrows", "return", "self", "Self",
		"static", "struct", "subscript", "super", "switch", "throw", "throws",
		"true", "try", "typealias", "var", "where", "while",
	};
	size_t i;
	puts_(o, name);
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			puts_(o, "_");
			return;
		}
}

/* UPPER_CASE as lowerCamel: "ERR_TIMEOUT" is "errTimeout"; a keyword gets
   backquotes */
static void
lower_camel(struct out *o, const char *s)
{
	static const char *const kw[] = { "default", "none", "in", "is", "as", "self" };
	size_t start = o->len, i;
	int up = 0, first = 1;
	for (; *s; s++) {
		char c[2] = { 0, 0 };
		if (*s == '_') {
			up = 1;
			continue;
		}
		c[0] = (char)(up && !first ? toupper((unsigned char)*s) : tolower((unsigned char)*s));
		puts_(o, c);
		up = 0;
		first = 0;
	}
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (o->len - start == strlen(kw[i]) && memcmp(o->s + start, kw[i], strlen(kw[i])) == 0) {
			char word[16];
			snprintf(word, sizeof word, "`%s`", kw[i]);
			o->len = start;
			puts_(o, word);
			break;
		}
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "swift: %s: no Swift type for \"%s\"", name, type);
	return -1;
}

/* the Swift type of a parameter, or NULL */
static const char *
ptype(const struct api *a, const struct api_arg *ar)
{
	const char *t = ar->type;
	if (bind_is(ar, "bytes"))
		return "[UInt8]";
	if (bind_is(ar, "array"))
		return "[UInt16]";
	if (strcmp(t, "const char *") == 0)
		return "String?";
	if (strcmp(t, "char *") == 0)
		return "UnsafeMutablePointer<CChar>?";
	if (is_handle(a, t))
		return "OpaquePointer";
	if (strcmp(t, "void *") == 0)
		return "UnsafeMutableRawPointer?";
	return stype(t);
}

/* the expression that passes parameter AR to C */
static void
pass(struct out *o, const struct api_arg *ar)
{
	size_t n = enum_name(ar->type);
	if (n) {
		puts_(o, ".init(rawValue: .init(truncatingIfNeeded: ");
		ident(o, ar->name);
		puts_(o, "))");
	} else
		ident(o, ar->name);
}

/* the Swift type of a call's result value (without outputs) */
static const char *
rtype(const struct api_item *it)
{
	switch (it->result) {
	case API_RESULT_NONE:
		return NULL;
	case API_RESULT_STATIC:
	case API_RESULT_HANDLE:
	case API_RESULT_CALLER:
		return "String?";
	case API_RESULT_NEW:
		return "OpaquePointer?";
	case API_RESULT_VALUE:
	case API_RESULT_STATUS:
	case API_RESULT_COUNT:
		break;
	}
	return stype(it->returns);
}

/* the Swift type of output AR */
static const char *
otype(const struct api_arg *ar)
{
	if (bind_is(ar, "out"))
		return strcmp(ar->type, "const char **") == 0 ? "String"
		    : strstr(ar->type, "**") ? "OpaquePointer?" : "Int32";
	return "[UInt8]";
}

/* the callback's closure type: its arguments without ctx and len, bytes
   as [UInt8] */
static int
closure_type(struct out *o, const struct api_item *cb, char *err, size_t errlen)
{
	size_t i;
	int sep = 0;
	puts_(o, "(");
	for (i = 0; i < cb->nargs; i++) {
		const struct api_arg *ar = &cb->args[i];
		const char *t;
		if (bind_is(ar, "ctx") || bind_is(ar, "len"))
			continue;
		t = bind_is(ar, "bytes") ? "[UInt8]" : stype(ar->type);
		if (!t)
			return fail(err, errlen, cb->name, ar->type);
		putv(o, sep ? ", " : "", t, NULL);
		sep = 1;
	}
	puts_(o, ") -> Void");
	return 0;
}

static int
callback(struct out *o, const struct api_item *cb, char *err, size_t errlen)
{
	size_t i;
	int sep = 0;

	puts_(o, "\n    /// ");
	putv(o, cb->summary ? cb->summary : cb->name, ": a closure (ctx is the binding's own)\n"
	    "    public typealias ", NULL);
	bind_camel(o, cb->name);
	puts_(o, " = ");
	if (closure_type(o, cb, err, errlen) != 0)
		return -1;
	puts_(o, "\n\n    final class _");
	bind_camel(o, cb->name);
	puts_(o, "Box {\n        let fn: ");
	bind_camel(o, cb->name);
	puts_(o, "\n        init(_ fn: @escaping ");
	bind_camel(o, cb->name);
	puts_(o, ") { self.fn = fn }\n    }\n\n");
	putv(o, "    /// the C function that calls the closure in its ctx\n"
	    "    static let _", cb->name, "_trampoline: ", cb->name, " = { ", NULL);
	for (i = 0; i < cb->nargs; i++) {
		putv(o, i ? ", " : "", NULL);
		ident(o, cb->args[i].name);
	}
	puts_(o, " in\n");
	for (i = 0; i < cb->nargs; i++)
		if (bind_is(&cb->args[i], "ctx")) {
			putv(o, "        guard let ", NULL);
			ident(o, cb->args[i].name);
			puts_(o, " = ");
			ident(o, cb->args[i].name);
			puts_(o, " else { return }\n        Unmanaged<_");
			bind_camel(o, cb->name);
			puts_(o, "Box>.fromOpaque(");
			ident(o, cb->args[i].name);
			puts_(o, ").takeUnretainedValue().fn(");
		}
	for (i = 0; i < cb->nargs; i++) {
		const struct api_arg *ar = &cb->args[i];
		if (bind_is(ar, "ctx") || bind_is(ar, "len"))
			continue;
		puts_(o, sep ? ", " : "");
		sep = 1;
		if (bind_is(ar, "bytes")) {
			puts_(o, "Array(UnsafeBufferPointer(start: ");
			ident(o, ar->name);
			puts_(o, ", count: Int(");
			ident(o, cb->args[i + 1].name);
			puts_(o, ")))");
		} else
			ident(o, ar->name);
	}
	puts_(o, ")\n    }\n");
	return 0;
}

static void
indent(struct out *o, size_t depth)
{
	size_t i;
	puts_(o, "        ");
	for (i = 0; i < depth; i++)
		puts_(o, "    ");
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0, depth = 0;
	int none = it->result == API_RESULT_NONE;
	const char *rt = rtype(it);
	const struct api_item *cb = NULL;
	int cbi = -1, first = 1;

	if (!none && !rt)
		return fail(err, errlen, it->name, it->returns);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame"))
			nout++;
		if (callback_of(a, ar->type)) {
			cb = callback_of(a, ar->type);
			cbi = (int)i;
		}
	}

	putv(o, "\n    /// ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "    @available(*, deprecated, message: \"", it->deprecated, "\")\n", NULL);
	putv(o, "    public static func ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *pt;
		if (skipped(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		puts_(o, "_ ");
		ident(o, ar->name);
		puts_(o, ": ");
		if ((int)i == cbi) {
			bind_camel(o, cb->name);
			puts_(o, "?");
			continue;
		}
		pt = ptype(a, ar);
		if (!pt)
			return fail(err, errlen, it->name, ar->type);
		puts_(o, pt);
		if (bind_is(ar, "cap")) {
			size_t j;
			int later = 0;
			for (j = i + 1; j < it->nargs; j++)
				if (!skipped(&it->args[j]) && !bind_is(&it->args[j], "cap"))
					later = 1;
			if (!later)
				puts_(o, " = 4096");
		}
	}
	puts_(o, ")");
	if (nout) {
		int sep = 0;
		puts_(o, " -> ");
		if (!none || nout > 1)
			puts_(o, "(");
		if (!none) {
			puts_(o, rt);
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")) {
				putv(o, sep ? ", " : "", otype(ar), NULL);
				sep = 1;
			}
		}
		if (!none || nout > 1)
			puts_(o, ")");
	} else if (!none)
		putv(o, " -> ", rt, NULL);
	puts_(o, " {\n");

	/* the outputs and the copies */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			if (strcmp(ar->type, "const char **") == 0)
				putv(o, "        var _", n, ": UnsafePointer<CChar>? = nil\n", NULL);
			else if (strstr(ar->type, "**"))
				putv(o, "        var _", n, ": OpaquePointer? = nil\n", NULL);
			else if (strncmp(ar->type, "enum ", 5) == 0) {
				size_t l = strlen(ar->type);
				char t[96];
				snprintf(t, sizeof t, "%.*s", (int)(l - 7), ar->type + 5);
				putv(o, "        var _", n, ": CSeatuya.", t, " = .init(rawValue: 0)\n", NULL);
			} else
				putv(o, "        var _", n, ": Int32 = 0\n", NULL);
		} else if (bind_is(ar, "buffer")) {
			putv(o, "        var _", n, " = [UInt8](repeating: 0, count: Int(max(", NULL);
			ident(o, it->args[i + 1].name);
			putv(o, ", 1)))\n        let _", n, "_size = Int32(_", n, ".count)\n", NULL);
		} else if (bind_is(ar, "frame")) {
			putv(o, "        var _", n, " = [UInt8](repeating: 0, count: 1024)\n", NULL);
		} else if (bind_is(ar, "bytes") && strncmp(ar->type, "const ", 6) != 0) {
			putv(o, "        var _", n, "_m = ", NULL);
			ident(o, n);
			puts_(o, "\n");
		} else if ((int)i == cbi) {
			putv(o, "        let _box = ", n, ".map { _", NULL);
			bind_camel(o, cb->name);
			puts_(o, "Box($0) }\n");
		}
	}

	/* the pointers, one closure each */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		const char *how = NULL;
		if (bind_is(ar, "buffer") || bind_is(ar, "frame"))
			how = "withUnsafeMutableBufferPointer";
		else if (bind_is(ar, "bytes"))
			how = strncmp(ar->type, "const ", 6) == 0 ? "withUnsafeBufferPointer"
			    : "withUnsafeMutableBufferPointer";
		else if (bind_is(ar, "array"))
			how = "withUnsafeBufferPointer";
		if (!how)
			continue;
		indent(o, depth);
		if (depth == 0)
			puts_(o, none ? "" : "let r = ");
		if (bind_is(ar, "buffer") || bind_is(ar, "frame"))
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "bytes") && strncmp(ar->type, "const ", 6) != 0)
			putv(o, "_", n, "_m", NULL);
		else
			ident(o, n);
		putv(o, ".", how, " { _", n, "_p in\n", NULL);
		depth++;
	}

	indent(o, depth);
	if (depth == 0 && !none)
		puts_(o, "let r = ");
	if (it->result == API_RESULT_CALLER)
		puts_(o, "_take(");
	else if (it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE)
		puts_(o, "_string(");
	else if (enum_name(it->returns))
		puts_(o, "Int32(truncatingIfNeeded: ");
	/* a call whose name is also an enum's is NAME_of in Swift (shim.h):
	   the enum's type would hide it */
	putv(o, "CSeatuya.", it->name, enum_named(a, it->name) ? "_of(" : "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			putv(o, "&_", n, NULL);
		else if (bind_is(ar, "buffer") || bind_is(ar, "frame") || bind_is(ar, "bytes")
		    || bind_is(ar, "array"))
			putv(o, "_", n, "_p.baseAddress", NULL);
		else if (bind_is(ar, "len"))
			putv(o, "Int32(_", it->args[i - 1].name, "_p.count)", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "_", it->args[i - 1].name, "_size", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "Int32(_", it->args[i - 1].name, "_p.count)", NULL);
		else if ((int)i == cbi)
			putv(o, "_box == nil ? nil : _", cb->name, "_trampoline", NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, "_box.map { Unmanaged.passUnretained($0).toOpaque() }");
		else
			pass(o, ar);
	}
	puts_(o, ")");
	if (enum_name(it->returns))
		puts_(o, ".rawValue)");
	if (it->result == API_RESULT_CALLER || it->result == API_RESULT_STATIC
	    || it->result == API_RESULT_HANDLE)
		puts_(o, ")");
	puts_(o, "\n");
	while (depth > 0) {
		depth--;
		indent(o, depth);
		puts_(o, "}\n");
	}
	if (cbi >= 0) {
		putv(o, "        _keep(\"", it->name, ":\\(Int(bitPattern: ", NULL);
		ident(o, it->args[0].name);
		puts_(o, "))\", _box)\n");
	}

	if (nout == 0) {
		if (!none)
			puts_(o, "        return r\n");
		puts_(o, "    }\n");
		return 0;
	}
	puts_(o, "        return ");
	if (!none || nout > 1)
		puts_(o, "(");
	{
		int sep = 0;
		if (!none) {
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
			if (bind_is(ar, "out")) {
				if (strcmp(ar->type, "const char **") == 0)
					putv(o, "_", n, ".map { String(cString: $0) } ?? \"\"", NULL);
				else if (strstr(ar->type, "**") || strncmp(ar->type, "enum ", 5) != 0)
					putv(o, "_", n, NULL);
				else
					putv(o, "Int32(truncatingIfNeeded: _", n, ".rawValue)", NULL);
			} else
				putv(o, "r > 0 ? Array(_", n, "[0..<Int(r)]) : []", NULL);
		}
	}
	if (!none || nout > 1)
		puts_(o, ")");
	puts_(o, "\n    }\n");
	return 0;
}

int
bind_swift(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// SeatuyaFFI.swift -- the raw layer of seatuya's Swift binding: SeatuyaFFI.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// Every call of libseatuya (seatuya(3)) as a static function of SeatuyaFFI,\n"
	    "// under its C name, over the C module CSeatuya (the header itself, through\n"
	    "// a module map).  The arguments are the C call's, except: an out argument\n"
	    "// is not passed but returned; bytes are passed as one [UInt8] (their length\n"
	    "// goes with them); a buffer the call fills is given by its size (default\n"
	    "// 4096) and returned as [UInt8]; an array is passed as one array; an enum\n"
	    "// is its Int32 value; a callback is a closure, and its ctx argument is the\n"
	    "// binding's.  A call with outputs returns (result, output, ...), or the\n"
	    "// output alone when it returns nothing.  A string the caller must free is\n"
	    "// copied and freed here.  The idiomatic layer is Device.swift.\n"
	    "\n"
	    "import CSeatuya\n"
	    "import Foundation\n"
	    "\n"
	    "public enum SeatuyaFFI {\n"
	    "    /// what C holds a pointer to (the closures set), kept alive while it does\n"
	    "    final class _Kept: @unchecked Sendable {\n"
	    "        let lock = NSLock()\n"
	    "        var held: [String: AnyObject] = [:]\n"
	    "    }\n"
	    "\n"
	    "    static let _kept = _Kept()\n"
	    "\n"
	    "    static func _keep(_ key: String, _ value: AnyObject?) {\n"
	    "        _kept.lock.lock()\n"
	    "        defer { _kept.lock.unlock() }\n"
	    "        _kept.held[key] = value\n"
	    "    }\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "    /// a string the caller frees: copied, then freed\n"
	    "    static func _take(_ p: UnsafeMutablePointer<CChar>?) -> String? {\n"
	    "        guard let p else { return nil }\n"
	    "        defer { CSeatuya.tuya_free_string(p) }\n"
	    "        return String(cString: p)\n"
	    "    }\n"
	    "\n"
	    "    /// a string the library or the handle keeps: copied\n",
	    NULL);
	putv(o,
	    "    static func _string(_ p: UnsafePointer<CChar>?) -> String? {\n"
	    "        p.map { String(cString: $0) }\n"
	    "    }\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\n    public static let ", it->name, ": Int32 = ", it->value, "\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n    // enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    public static let ", it->values[j].name, ": Int32 = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
			putv(o, "\n    /// enum ", it->name, "\n    public enum ", NULL);
			enum_swift(o, it->name);
			puts_(o, ": Int32, Sendable {\n");
			for (j = 0; j < it->nvalues; j++) {
				puts_(o, "        case ");
				lower_camel(o, it->values[j].name + cut);
				puts_(o, " = ");
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
			puts_(o, "    }\n");
		} else if (it->kind == API_CALLBACK && callback(o, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n    // MARK: - ", it->title, "\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "}\n");
	return 0;
}

/* bindings/swift/CSeatuya/shim.h: the header of the C module CSeatuya,
   with a Swift name for each call named as an enum is */
int
bind_swiftshim(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	(void)err;
	(void)errlen;
	putv(o,
	    "/* shim.h -- the C module CSeatuya of seatuya's Swift binding: libseatuya's\n"
	    "   header, as installed.  ", bind_made(), "\n"
	    "   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "   A call that has an enum's name is hidden in Swift by the enum's type,\n"
	    "   so it is declared again here with a Swift name, NAME_of. */\n"
	    "#include <seatuya/seatuya.h>\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n;
		if (it->kind != API_CALL || !enum_named(a, it->name))
			continue;
		putv(o, "\n", it->returns, NULL);
		n = o->len;
		if (o->s[n - 1] != '*')
			puts_(o, " ");
		putv(o, it->name, "(", NULL);
		if (it->nargs == 0)
			puts_(o, "void");
		for (j = 0; j < it->nargs; j++) {
			putv(o, j ? ", " : "", it->args[j].type, NULL);
			if (o->s[o->len - 1] != '*')
				puts_(o, " ");
			puts_(o, it->args[j].name);
		}
		putv(o, ")\n    __attribute__((swift_name(\"", it->name, "_of(", NULL);
		for (j = 0; j < it->nargs; j++)
			puts_(o, "_:");
		puts_(o, ")\")));\n");
	}
	return 0;
}
