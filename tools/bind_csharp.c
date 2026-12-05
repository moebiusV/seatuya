/*
 * bind_csharp.c -- genapi's writer of the raw layer of the C# binding,
 * bindings/csharp/SeatuyaFFI.g.cs: every call of the description through
 * [LibraryImport] (.NET 7 or later), over blittable types only, so that
 * nothing is marshalled behind the caller's back (a C bool is one byte,
 * never a Win32 BOOL).  Each call is a static method of SeatuyaFFI under
 * its C name with C# types: a handle is an nint, a string a string (UTF-8;
 * one the caller frees copied, then freed once with tuya_free_string),
 * bytes a ReadOnlySpan<byte>, an array a ReadOnlySpan<ushort>, an out
 * argument an out parameter, a buffer the call fills a Span<byte> whose
 * length is its capacity, a callback a delegate, kept alive while it is
 * set.  Each C enum is a C# enum inside SeatuyaFFI.  The idiomatic layer
 * (Seatuya.cs, Device.cs) is by hand.  Copyright (c) 2026 David Walther.
 * ISC licence: see COPYING.
 */
#include <ctype.h>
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
is_handle(const struct api *a, const char *t)
{
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
	size_t i, n = strcspn(s, " *");
	if (strcmp(s + n, " *") != 0)
		return 0;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_TYPEDEF && strlen(a->items[i].name) == n
		    && strncmp(a->items[i].name, s, n) == 0)
			return 1;
	return 0;
}

/* a C type: its blittable type in the extern, and in the wrapper */
struct ct {
	const char *raw;
	const char *cs;
};

static int
ctype(const struct api *a, const char *t, struct ct *c)
{
	if (strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0
	    || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		*c = (struct ct){ "int", "int" };
	else if (strcmp(t, "uint16_t") == 0)
		*c = (struct ct){ "ushort", "int" };
	else if (strcmp(t, "intptr_t") == 0)
		*c = (struct ct){ "nint", "nint" };
	else if (strcmp(t, "double") == 0)
		*c = (struct ct){ "double", "double" };
	else if (strcmp(t, "bool") == 0)
		*c = (struct ct){ "byte", "bool" };
	else if (strcmp(t, "const char *") == 0)
		*c = (struct ct){ "byte*", "string?" };
	else if (strcmp(t, "char *") == 0 || strcmp(t, "void *") == 0 || is_handle(a, t))
		*c = (struct ct){ "nint", "nint" };
	else if (strcmp(t, "void") == 0)
		*c = (struct ct){ "void", "void" };
	else if (is_callback(a, t))
		*c = (struct ct){ "nint", NULL };
	else
		return -1;
	return 0;
}

/* NAME, safe as a C# identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"abstract", "as", "base", "bool", "break", "byte", "case", "catch",
		"char", "checked", "class", "const", "continue", "decimal", "default",
		"delegate", "do", "double", "else", "enum", "event", "explicit",
		"extern", "false", "finally", "fixed", "float", "for", "foreach",
		"goto", "if", "implicit", "in", "int", "interface", "internal", "is",
		"lock", "long", "namespace", "new", "null", "object", "operator",
		"out", "override", "params", "private", "protected", "public",
		"readonly", "ref", "return", "sbyte", "sealed", "short", "sizeof",
		"stackalloc", "static", "string", "struct", "switch", "this",
		"throw", "true", "try", "typeof", "uint", "ulong", "unchecked",
		"unsafe", "ushort", "using", "virtual", "void", "volatile", "while",
	};
	size_t i;
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			puts_(o, "@");
			break;
		}
	if (strcmp(name, "r") == 0) {
		puts_(o, "r_");
		return;
	}
	puts_(o, name);
}

/* "ERR_TIMEOUT" as "ErrTimeout" */
static void
pascal(struct out *o, const char *s)
{
	char c[2] = { 0, 0 };
	int up = 1;
	for (; *s; s++) {
		if (*s == '_') {
			up = 1;
			continue;
		}
		c[0] = (char)(up ? toupper((unsigned char)*s) : tolower((unsigned char)*s));
		puts_(o, c);
		up = 0;
	}
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "csharp: %s: no C# type for \"%s\"", name, type);
	return -1;
}

static int
hidden(const struct api_arg *ar)
{
	return bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count");
}

static int
pinned(const struct api *a, const struct api_arg *ar)
{
	return bind_is(ar, "bytes") || bind_is(ar, "buffer") || bind_is(ar, "frame")
	    || bind_is(ar, "array") || strcmp(ar->type, "const char *") == 0;
	(void)a;
}

/* the raw (extern) type of argument AR */
static int
raw_arg(struct out *o, const struct api *a, const struct api_arg *ar)
{
	struct ct c;
	if (bind_is(ar, "out")) {
		puts_(o, strstr(ar->type, "**") ? "nint*" : "int*");
		return 0;
	}
	if (bind_is(ar, "bytes") || bind_is(ar, "buffer") || bind_is(ar, "frame")) {
		puts_(o, "byte*");
		return 0;
	}
	if (bind_is(ar, "array")) {
		puts_(o, "ushort*");
		return 0;
	}
	if (ctype(a, ar->type, &c) != 0)
		return -1;
	puts_(o, c.raw);
	return 0;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	struct ct rc;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int str = it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE;
	int first = 1, depth = 0;
	const char *rt;

	if (ctype(a, it->returns, &rc) != 0)
		return fail(err, errlen, it->name, it->returns);
	rt = caller ? "nint" : str ? "byte*" : rc.raw;

	/* the extern */
	putv(o, "\n    [LibraryImport(Lib, EntryPoint = \"", it->name, "\")]\n"
	    "    private static partial ", rt, " c_", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		if (raw_arg(o, a, &it->args[i]) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, " ");
		ident(o, it->args[i].name);
	}
	puts_(o, ");\n");

	/* the wrapper */
	putv(o, "\n    /// <summary>", it->summary ? it->summary : it->name, "</summary>\n", NULL);
	if (it->deprecated)
		putv(o, "    [Obsolete(\"", it->deprecated, "\")]\n", NULL);
	putv(o, "    public static ", caller || str ? "string?" : rc.cs, " ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		struct ct c;
		if (hidden(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		if (bind_is(ar, "out"))
			putv(o, "out ", strstr(ar->type, "**") ? "nint" : "int", NULL);
		else if (bind_is(ar, "bytes"))
			puts_(o, "ReadOnlySpan<byte>");
		else if (bind_is(ar, "buffer") || bind_is(ar, "frame"))
			puts_(o, "Span<byte>");
		else if (bind_is(ar, "array"))
			puts_(o, "ReadOnlySpan<ushort>");
		else if (is_callback(a, ar->type))
			pascal(o, ar->type + (strncmp(ar->type, "tuya_", 5) == 0 ? 5 : 0)), puts_(o, "?");
		else if (ctype(a, ar->type, &c) != 0)
			return fail(err, errlen, it->name, ar->type);
		else
			puts_(o, c.cs);
		puts_(o, " ");
		ident(o, ar->name);
	}
	puts_(o, ")\n    {\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "frame")) {
			puts_(o, "        if (");
			ident(o, ar->name);
			putv(o, ".Length < 1024)\n            throw new ArgumentException(\"fewer than 1024 bytes\", nameof(",
			    NULL);
			ident(o, ar->name);
			puts_(o, "));\n");
		} else if (is_callback(a, ar->type)) {
			putv(o, "        nint _", ar->name, " = _", ar->type, "(", NULL);
			ident(o, ar->name);
			putv(o, ", out Delegate? _", ar->name, "Keep);\n", NULL);
		}
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (!pinned(a, ar))
			continue;
		puts_(o, "        ");
		if (bind_is(ar, "array"))
			putv(o, "fixed (ushort* _", ar->name, " = ", NULL);
		else
			putv(o, "fixed (byte* _", ar->name, " = ", NULL);
		if (strcmp(ar->type, "const char *") == 0) {
			puts_(o, "Utf8(");
			ident(o, ar->name);
			puts_(o, "))\n");
		} else {
			ident(o, ar->name);
			puts_(o, ")\n");
		}
		depth++;
	}
	{
		const char *pad = "";
		if (depth)
			putv(o, "        ", pad, "{\n", NULL);
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out"))
				putv(o, "        ", pad, depth ? "    " : "", strstr(ar->type, "**") ? "nint" : "int",
				    " _", ar->name, ";\n", NULL);
		}
		putv(o, "        ", pad, depth ? "    " : "", none ? "" : "var r = ", "c_", it->name, "(", NULL);
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			struct ct c;
			if (i)
				puts_(o, ", ");
			if (bind_is(ar, "out"))
				putv(o, "&_", ar->name, NULL);
			else if (pinned(a, ar) || is_callback(a, ar->type))
				putv(o, "_", ar->name, NULL);
			else if (bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count")) {
				ident(o, it->args[i - 1].name);
				puts_(o, ".Length");
			} else {
				ctype(a, ar->type, &c);
				if (strcmp(c.raw, "ushort") == 0)
					puts_(o, "(ushort)");
				else if (strcmp(c.raw, "byte") == 0) {
					puts_(o, "(byte)(");
					ident(o, ar->name);
					puts_(o, " ? 1 : 0)");
					continue;
				}
				ident(o, ar->name);
			}
		}
		puts_(o, ");\n");
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out")) {
				putv(o, "        ", pad, depth ? "    " : "", NULL);
				ident(o, ar->name);
				putv(o, " = _", ar->name, ";\n", NULL);
			} else if (is_callback(a, ar->type)) {
				putv(o, "        ", pad, depth ? "    " : "", "Keep(\"", it->name, "\", ", NULL);
				ident(o, it->args[0].name);
				putv(o, ", _", ar->name, "Keep);\n", NULL);
			}
		}
		if (!none)
			putv(o, "        ", pad, depth ? "    " : "", NULL);
		if (caller)
			puts_(o, "return Take(r);\n");
		else if (str)
			puts_(o, "return Marshal.PtrToStringUTF8((nint)r);\n");
		else if (!none && strcmp(rc.raw, "byte") == 0)
			puts_(o, "return r != 0;\n");
		else if (!none)
			puts_(o, "return r;\n");
		if (depth)
			putv(o, "        ", pad, "}\n", NULL);
	}
	puts_(o, "    }\n");
	return 0;
}

static int
callback(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	struct ct c;
	int sep = 0;
	const char *bare = it->name + (strncmp(it->name, "tuya_", 5) == 0 ? 5 : 0);

	if (ctype(a, it->returns, &c) != 0 || strcmp(c.raw, "void") != 0)
		return fail(err, errlen, it->name, it->returns);
	putv(o, "\n    /// <summary>", it->summary ? it->summary : it->name,
	    "; bytes come as a byte[]</summary>\n    public delegate void ", NULL);
	pascal(o, bare);
	puts_(o, "(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (sep)
			puts_(o, ", ");
		sep = 1;
		if (bind_is(ar, "bytes"))
			puts_(o, "byte[]");
		else if (ctype(a, ar->type, &c) != 0)
			return fail(err, errlen, it->name, ar->type);
		else
			puts_(o, c.cs);
		puts_(o, " ");
		ident(o, ar->name);
	}
	puts_(o, ");\n\n    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]\n    private delegate void ");
	pascal(o, bare);
	puts_(o, "Native(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "bytes"))
			puts_(o, "byte*");
		else if (ctype(a, ar->type, &c) != 0)
			return fail(err, errlen, it->name, ar->type);
		else
			puts_(o, c.raw);
		puts_(o, " ");
		ident(o, ar->name);
	}
	putv(o, ");\n\n    private static nint _", it->name, "(", NULL);
	pascal(o, bare);
	puts_(o, "? fn, out Delegate? keep)\n    {\n        if (fn == null)\n        {\n"
	    "            keep = null;\n            return 0;\n        }\n        ");
	pascal(o, bare);
	puts_(o, "Native n = (");
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		ident(o, it->args[i].name);
	}
	puts_(o, ") =>\n        {\n            try\n            {\n                fn(");
	sep = 0;
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (sep)
			puts_(o, ", ");
		sep = 1;
		if (bind_is(ar, "bytes")) {
			puts_(o, "new ReadOnlySpan<byte>(");
			ident(o, ar->name);
			puts_(o, ", Math.Max(");
			ident(o, it->args[i + 1].name);
			puts_(o, ", 0)).ToArray()");
		} else {
			ctype(a, ar->type, &c);
			if (strcmp(c.raw, "byte") == 0) {
				ident(o, ar->name);
				puts_(o, " != 0");
			} else
				ident(o, ar->name);
		}
	}
	puts_(o, ");\n            }\n            catch (Exception e)\n            {\n"
	    "                Console.Error.WriteLine(e);    // an exception must not cross into C\n"
	    "            }\n        };\n        keep = n;\n"
	    "        return Marshal.GetFunctionPointerForDelegate(n);\n    }\n");
	return 0;
}

int
bind_csharp(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// SeatuyaFFI.g.cs -- the raw layer of seatuya's C# binding.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "#nullable enable\n"
	    "\n"
	    "using System;\n"
	    "using System.Collections.Concurrent;\n"
	    "using System.Reflection;\n"
	    "using System.Runtime.InteropServices;\n"
	    "using System.Text;\n"
	    "\n"
	    "namespace Seatuya;\n"
	    "\n"
	    "/// <summary>\n"
	    "/// Every call of libseatuya (seatuya(3)) through [LibraryImport], under its\n"
	    "/// C name, over blittable types only.  A handle is an nint (0 for NULL); a\n"
	    "/// string is a string (UTF-8), and one the caller must free is copied and\n"
	    "/// freed here; bytes are a ReadOnlySpan&lt;byte&gt;; an out argument is an\n"
	    "/// out parameter; a buffer the call fills is a Span&lt;byte&gt; whose length\n"
	    "/// is its capacity; an array is a ReadOnlySpan&lt;ushort&gt;; a callback is a\n"
	    "/// delegate, kept alive while it is set.  The library is SEATUYA_LIB, or\n"
	    "/// libseatuya found the usual way.\n"
	    "/// </summary>\n"
	    "public static unsafe partial class SeatuyaFFI\n"
	    "{\n"
	    "    private const string Lib = \"seatuya\";\n"
	    "\n"
	    "    /* callbacks, kept alive while they are set: \"call handle\" -> delegate */\n"
	    "    private static readonly ConcurrentDictionary<string, Delegate> Callbacks = new();\n"
	    "\n"
	    "    static SeatuyaFFI()\n"
	    "    {\n"
	    "        try\n"
	    "        {\n"
	    "            NativeLibrary.SetDllImportResolver(typeof(SeatuyaFFI).Assembly, Resolve);\n"
	    "        }\n"
	    "        catch (InvalidOperationException)\n"
	    "        {\n"
	    "            /* the program set its own resolver: it finds the library */\n"
	    "        }\n"
	    "    }\n"
	    "\n"
	    "    private static nint Resolve(string name, Assembly asm, DllImportSearchPath? path)\n"
	    "    {\n"
	    "        if (name != Lib)\n"
	    "            return 0;\n"
	    "        string? p = Environment.GetEnvironmentVariable(\"SEATUYA_LIB\");\n"
	    "        if (!string.IsNullOrEmpty(p))\n"
	    "            return NativeLibrary.Load(p);\n"
	    "        if (NativeLibrary.TryLoad(name, asm, path, out nint h))\n"
	    "            return h;\n"
	    "        return NativeLibrary.TryLoad(\"libseatuya.so.2\", out h) ? h : 0;\n"
	    "    }\n"
	    "\n"
	    "    /* S as NUL-terminated UTF-8, or null */\n"
	    "    private static byte[]? Utf8(string? s) => s == null ? null : Encoding.UTF8.GetBytes(s + \"\\0\");\n"
	    "\n"
	    "    private static void Keep(string call, nint handle, Delegate? d)\n"
	    "    {\n"
	    "        string k = call + \" \" + handle;\n"
	    "        if (d == null)\n"
	    "            Callbacks.TryRemove(k, out _);\n"
	    "        else\n"
	    "            Callbacks[k] = d;\n"
	    "    }\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "    [LibraryImport(Lib, EntryPoint = \"tuya_free_string\")]\n"
	    "    private static partial void c_tuya_free_string(nint str);\n"
	    "\n"
	    "    /* a string the caller frees: copied, then freed */\n"
	    "    private static string? Take(nint p)\n"
	    "    {\n"
	    "        if (p == 0)\n"
	    "            return null;\n"
	    "        string? s = Marshal.PtrToStringUTF8(p);\n"
	    "        c_tuya_free_string(p);\n"
	    "        return s;\n"
	    "    }\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\n    public const int ", it->name, " = ", it->value, ";\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n    // enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    public const int ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			putv(o, "\n    /// <summary>enum ", it->name, "</summary>\n    public enum ", NULL);
			bind_camel(o, it->name);
			puts_(o, "\n    {\n");
			for (j = 0; j < it->nvalues; j++) {
				puts_(o, "        ");
				pascal(o, it->values[j].name + cut);
				puts_(o, " = ");
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "    }\n");
		} else if (it->kind == API_CALLBACK && callback(o, a, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n    // ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && strcmp(it->name, "tuya_free_string") == 0)
			putv(o, "\n    /// <summary>", it->summary ? it->summary : it->name,
			    " (this layer frees the strings it returns already)</summary>\n"
			    "    public static void tuya_free_string(nint str) => c_tuya_free_string(str);\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "}\n");
	return 0;
}
