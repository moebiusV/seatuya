/*
 * bind_java.c -- genapi's writer of the raw layer of the Java binding,
 * bindings/java/org/seatuya/SeatuyaFFI.java: every call of the
 * description through the Foreign Function and Memory API (Java 22 or
 * later), with no JNI and no C to compile.  Each call is a static method
 * under its C name with Java types: a handle is a MemorySegment, a string
 * a String (a caller string copied, then freed once with
 * tuya_free_string), bytes a byte[], an array an int[]; an out argument
 * is a one-element array the call fills, a buffer the call fills is a
 * byte[] whose length is its capacity, and a callback is a functional
 * interface, kept alive while it is set.  Each C enum is also a Java enum.
 * The idiomatic layer (Device, Config, SeatuyaException) is by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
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

/* how a C scalar or pointer type is seen from Java */
struct jt {
	const char *java;       /* the Java type of the wrapper */
	const char *layout;     /* its ValueLayout */
	const char *raw;        /* the type invokeExact gives or takes */
};

static int
jtype(const struct api *a, const char *t, struct jt *j)
{
	if (strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0
	    || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		*j = (struct jt){ "int", "JAVA_INT", "int" };
	else if (strcmp(t, "uint16_t") == 0)
		*j = (struct jt){ "int", "JAVA_SHORT", "short" };
	else if (strcmp(t, "intptr_t") == 0)
		*j = (struct jt){ "long", "INTPTR", "long" };
	else if (strcmp(t, "double") == 0)
		*j = (struct jt){ "double", "JAVA_DOUBLE", "double" };
	else if (strcmp(t, "bool") == 0)
		*j = (struct jt){ "boolean", "JAVA_BOOLEAN", "boolean" };
	else if (strcmp(t, "const char *") == 0)
		*j = (struct jt){ "String", "ADDRESS", "MemorySegment" };
	else if (strcmp(t, "char *") == 0 || strcmp(t, "void *") == 0 || is_handle(a, t))
		*j = (struct jt){ "MemorySegment", "ADDRESS", "MemorySegment" };
	else if (strcmp(t, "void") == 0)
		*j = (struct jt){ "void", NULL, "void" };
	else if (is_callback(a, t))
		*j = (struct jt){ NULL, "ADDRESS", "MemorySegment" };
	else
		return -1;
	return 0;
}

static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"abstract", "assert", "boolean", "break", "byte", "case", "catch",
		"char", "class", "const", "continue", "default", "do", "double",
		"else", "enum", "extends", "final", "finally", "float", "for",
		"goto", "if", "implements", "import", "instanceof", "int",
		"interface", "long", "native", "new", "package", "private",
		"protected", "public", "return", "short", "static", "strictfp",
		"super", "switch", "synchronized", "this", "throw", "throws",
		"transient", "try", "void", "volatile", "while", "r", "ar",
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
	snprintf(err, errlen, "java: %s: no Java type for \"%s\"", name, type);
	return -1;
}

/* the layout of argument AR */
static const char *
arg_layout(const struct api *a, const struct api_arg *ar)
{
	struct jt j;
	if (bind_is(ar, "out") || bind_is(ar, "bytes") || bind_is(ar, "buffer")
	    || bind_is(ar, "frame") || bind_is(ar, "array"))
		return "ADDRESS";
	if (jtype(a, ar->type, &j) != 0)
		return NULL;
	return j.layout;
}

/* the Java type of argument AR as the wrapper takes it */
static int
arg_java(struct out *o, const struct api *a, const struct api_arg *ar)
{
	struct jt j;
	if (bind_is(ar, "out")) {
		puts_(o, strstr(ar->type, "**") ? "MemorySegment[]" : "int[]");
		return 0;
	}
	if (bind_is(ar, "bytes") || bind_is(ar, "buffer") || bind_is(ar, "frame")) {
		puts_(o, "byte[]");
		return 0;
	}
	if (bind_is(ar, "array")) {
		puts_(o, "int[]");
		return 0;
	}
	if (is_callback(a, ar->type)) {
		bind_camel(o, ar->type);
		return 0;
	}
	if (jtype(a, ar->type, &j) != 0)
		return -1;
	puts_(o, j.java);
	return 0;
}

static int
hidden(const struct api_arg *ar)
{
	return bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count");
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	struct jt rj;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int newh = it->result == API_RESULT_NEW;
	int str = it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE;
	int first = 1;

	if (jtype(a, it->returns, &rj) != 0)
		return fail(err, errlen, it->name, it->returns);

	/* the handle */
	putv(o, "\n    private static final MethodHandle ", it->name, "$ = down(\"", it->name,
	    "\", ", strcmp(it->returns, "intptr_t") == 0 ? "true" : "false", ", ", NULL);
	if (none)
		puts_(o, "FunctionDescriptor.ofVoid(");
	else
		putv(o, "FunctionDescriptor.of(", rj.layout, NULL);
	for (i = 0; i < it->nargs; i++) {
		const char *l = arg_layout(a, &it->args[i]);
		if (!l)
			return fail(err, errlen, it->name, it->args[i].type);
		putv(o, i || !none ? ", " : "", l, NULL);
	}
	puts_(o, "));\n");

	/* the wrapper */
	putv(o, "\n    /** ", it->summary ? it->summary : it->name, NULL);
	if (it->deprecated)
		putv(o, "\n     * @deprecated ", it->deprecated, ".", NULL);
	puts_(o, " */\n");
	if (it->deprecated)
		puts_(o, "    @Deprecated\n");
	puts_(o, "    public static ");
	if (caller || str)
		puts_(o, "String");
	else
		puts_(o, rj.java);
	putv(o, " ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (hidden(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		if (arg_java(o, a, ar) != 0)
			return fail(err, errlen, it->name, ar->type);
		puts_(o, " ");
		ident(o, ar->name);
	}
	{
		int arena = 0;
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "out") || bind_is(ar, "bytes") || bind_is(ar, "buffer")
			    || bind_is(ar, "frame") || bind_is(ar, "array")
			    || strcmp(ar->type, "const char *") == 0)
				arena = 1;
		}
		puts_(o, arena ? ") {\n        try (Arena ar = Arena.ofConfined()) {\n"
		    : ") {\n        try {\n");
	}

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			putv(o, "            MemorySegment _", n, " = ar.allocate(",
			    strstr(ar->type, "**") ? "ADDRESS" : "JAVA_INT", ");\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "            MemorySegment _", n, " = bytes(ar, ", NULL);
			ident(o, n);
			puts_(o, ");\n");
		} else if (bind_is(ar, "buffer")) {
			putv(o, "            MemorySegment _", n, " = ar.allocate(Math.max(", NULL);
			ident(o, n);
			puts_(o, ".length, 1));\n");
		} else if (bind_is(ar, "frame")) {
			puts_(o, "            if (");
			ident(o, n);
			putv(o, ".length < 1024)\n                throw new IllegalArgumentException(\"",
			    n, ": fewer than 1024 bytes\");\n            MemorySegment _", n,
			    " = ar.allocate(1024);\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "            MemorySegment _", n, " = shorts(ar, ", NULL);
			ident(o, n);
			puts_(o, ");\n");
		} else if (is_callback(a, ar->type)) {
			putv(o, "            Arena _", n, "A = ", NULL);
			ident(o, n);
			putv(o, " == null ? null : Arena.ofShared();\n            MemorySegment _", n,
			    " = _", ar->type, "(", NULL);
			ident(o, n);
			putv(o, ", _", n, "A);\n", NULL);
		} else if (strcmp(ar->type, "const char *") == 0) {
			putv(o, "            MemorySegment _", n, " = str(ar, ", NULL);
			ident(o, n);
			puts_(o, ");\n");
		}
	}

	puts_(o, "            ");
	if (!none)
		putv(o, rj.raw, " r = (", rj.raw, ") ", NULL);
	putv(o, it->name, "$.invokeExact(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		struct jt j;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out") || bind_is(ar, "bytes") || bind_is(ar, "buffer")
		    || bind_is(ar, "frame") || bind_is(ar, "array") || is_callback(a, ar->type)
		    || strcmp(ar->type, "const char *") == 0)
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "len")) {
			puts_(o, "(");
			ident(o, it->args[i - 1].name);
			puts_(o, " == null ? 0 : ");
			ident(o, it->args[i - 1].name);
			puts_(o, ".length)");
		} else if (bind_is(ar, "cap") || bind_is(ar, "count")) {
			ident(o, it->args[i - 1].name);
			puts_(o, ".length");
		} else {
			if (jtype(a, ar->type, &j) != 0)
				return fail(err, errlen, it->name, ar->type);
			if (strcmp(j.raw, "short") == 0)
				puts_(o, "(short) ");
			if (strcmp(j.raw, "MemorySegment") == 0) {
				puts_(o, "nn(");
				ident(o, n);
				puts_(o, ")");
			} else
				ident(o, n);
		}
	}
	puts_(o, ");\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			puts_(o, "            if (");
			ident(o, n);
			puts_(o, " != null && ");
			ident(o, n);
			puts_(o, ".length > 0)\n                ");
			ident(o, n);
			if (strstr(ar->type, "**"))
				putv(o, "[0] = ptr(_", n, ".get(ADDRESS, 0));\n", NULL);
			else
				putv(o, "[0] = _", n, ".get(JAVA_INT, 0);\n", NULL);
		} else if (bind_is(ar, "buffer") || bind_is(ar, "frame")) {
			putv(o, "            MemorySegment.copy(_", n, ", JAVA_BYTE, 0, ", NULL);
			ident(o, n);
			putv(o, ", 0, (int) Math.min(", NULL);
			ident(o, n);
			putv(o, ".length, _", n, ".byteSize()));\n", NULL);
		} else if (is_callback(a, ar->type)) {
			putv(o, "            keep(\"", it->name, "\", ", NULL);
			ident(o, it->args[0].name);
			putv(o, ", _", n, "A);\n", NULL);
		}
	}

	if (caller)
		puts_(o, "            return take(r);\n");
	else if (str)
		puts_(o, "            return string(r);\n");
	else if (newh)
		puts_(o, "            return ptr(r);\n");
	else if (!none && strcmp(rj.raw, "short") == 0)
		puts_(o, "            return Short.toUnsignedInt(r);\n");
	else if (!none)
		puts_(o, "            return r;\n");
	puts_(o, "        } catch (Throwable t) {\n            throw rethrow(t);\n        }\n    }\n");
	return 0;
}

static int
callback(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	struct jt rj, j;
	int sep = 0;

	if (jtype(a, it->returns, &rj) != 0 || strcmp(rj.raw, "void") != 0)
		return fail(err, errlen, it->name, it->returns);
	putv(o, "\n    /** ", it->summary ? it->summary : it->name,
	    "; bytes come as a byte[] */\n    @FunctionalInterface\n    public interface ", NULL);
	bind_camel(o, it->name);
	puts_(o, " {\n        void call(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (sep)
			puts_(o, ", ");
		sep = 1;
		if (bind_is(ar, "bytes"))
			puts_(o, "byte[]");
		else if (jtype(a, ar->type, &j) != 0)
			return fail(err, errlen, it->name, ar->type);
		else
			puts_(o, j.java);
		puts_(o, " ");
		ident(o, ar->name);
	}
	puts_(o, ");\n    }\n\n    private static void ");
	putv(o, it->name, "$call(", NULL);
	bind_camel(o, it->name);
	puts_(o, " fn");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (jtype(a, ar->type, &j) != 0 && !bind_is(ar, "bytes"))
			return fail(err, errlen, it->name, ar->type);
		putv(o, ", ", bind_is(ar, "bytes") ? "MemorySegment" : j.raw, " ", NULL);
		ident(o, ar->name);
	}
	puts_(o, ") {\n        try {\n            fn.call(");
	sep = 0;
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "len"))
			continue;
		if (sep)
			puts_(o, ", ");
		sep = 1;
		if (bind_is(ar, "bytes")) {
			ident(o, ar->name);
			puts_(o, ".reinterpret(Math.max(");
			ident(o, it->args[i + 1].name);
			puts_(o, ", 0)).toArray(JAVA_BYTE)");
		} else
			ident(o, ar->name);
	}
	puts_(o, ");\n        } catch (Throwable t) {\n"
	    "            t.printStackTrace();    // an exception must not cross into C\n"
	    "        }\n    }\n\n    private static MemorySegment _");
	putv(o, it->name, "(", NULL);
	bind_camel(o, it->name);
	putv(o, " fn, Arena a) throws ReflectiveOperationException {\n"
	    "        if (fn == null)\n            return MemorySegment.NULL;\n"
	    "        MethodHandle h = MethodHandles.lookup().findStatic(SeatuyaFFI.class, \"",
	    it->name, "$call\",\n            MethodType.methodType(void.class, ", NULL);
	bind_camel(o, it->name);
	puts_(o, ".class");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		jtype(a, ar->type, &j);
		putv(o, ", ", bind_is(ar, "bytes") ? "MemorySegment" : j.raw, ".class", NULL);
	}
	puts_(o, "));\n        return LINKER.upcallStub(MethodHandles.insertArguments(h, 0, fn),\n"
	    "            FunctionDescriptor.ofVoid(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		jtype(a, ar->type, &j);
		putv(o, i ? ", " : "", bind_is(ar, "bytes") ? "ADDRESS" : j.layout, NULL);
	}
	puts_(o, "), a);\n    }\n");
	return 0;
}

int
bind_java(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// SeatuyaFFI.java -- the raw layer of seatuya's Java binding.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "package org.seatuya;\n"
	    "\n"
	    "import java.lang.foreign.Arena;\n"
	    "import java.lang.foreign.FunctionDescriptor;\n"
	    "import java.lang.foreign.Linker;\n"
	    "import java.lang.foreign.MemorySegment;\n"
	    "import java.lang.foreign.SymbolLookup;\n"
	    "import java.lang.foreign.ValueLayout;\n"
	    "import java.lang.invoke.MethodHandle;\n"
	    "import java.lang.invoke.MethodHandles;\n"
	    "import java.lang.invoke.MethodType;\n"
	    "import java.nio.file.Path;\n"
	    "import java.util.Map;\n"
	    "import java.util.concurrent.ConcurrentHashMap;\n"
	    "\n"
	    "import static java.lang.foreign.ValueLayout.ADDRESS;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_BOOLEAN;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_BYTE;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_INT;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_LONG;\n"
	    "import static java.lang.foreign.ValueLayout.JAVA_SHORT;\n"
	    "\n"
	    "/**\n"
	    " * Every call of libseatuya (seatuya(3)) through the Foreign Function and\n"
	    " * Memory API, as a static method under its C name.  A handle is a\n"
	    " * MemorySegment (null for NULL); a string is a String, and one the caller\n"
	    " * must free is copied and freed here; bytes are a byte[] (their length goes\n"
	    " * with them); an array is an int[]; an out argument is a one-element array\n"
	    " * the call fills; a buffer the call fills is a byte[] whose length is its\n"
	    " * capacity; a callback is a functional interface, kept alive while it is\n"
	    " * set.  The library is SEATUYA_LIB, or libseatuya found the usual way.\n"
	    " * Run with --enable-native-access=ALL-UNNAMED (or the module's name).\n"
	    " */\n"
	    "@SuppressWarnings(\"unused\")\n"
	    "public final class SeatuyaFFI {\n"
	    "    private SeatuyaFFI() {\n"
	    "    }\n"
	    "\n"
	    "    private static final Linker LINKER = Linker.nativeLinker();\n"
	    "    private static final SymbolLookup LIB = lookup();\n"
	    "    /** intptr_t: as wide as a pointer */\n"
	    "    private static final ValueLayout INTPTR = ADDRESS.byteSize() == 8 ? JAVA_LONG : JAVA_INT;\n"
	    "    /** callbacks, kept alive while they are set: \"call address\" -> their arena */\n"
	    "    private static final Map<String, Arena> CALLBACKS = new ConcurrentHashMap<>();\n"
	    "\n"
	    "    private static SymbolLookup lookup() {\n"
	    "        String p = System.getenv(\"SEATUYA_LIB\");\n"
	    "        if (p != null && !p.isEmpty())\n"
	    "            return SymbolLookup.libraryLookup(Path.of(p), Arena.global());\n"
	    "        try {\n"
	    "            return SymbolLookup.libraryLookup(System.mapLibraryName(\"seatuya\"), Arena.global());\n"
	    "        } catch (IllegalArgumentException e) {\n"
	    "            return SymbolLookup.libraryLookup(\"libseatuya.so.2\", Arena.global());\n"
	    "        }\n"
	    "    }\n"
	    "\n"
	    "    /* the C function NAME; WIDEN: its intptr_t result is a long even\n"
	    "       where intptr_t is 32 bits */\n"
	    "    private static MethodHandle down(String name, boolean widen, FunctionDescriptor fd) {\n"
	    "        MethodHandle h = LINKER.downcallHandle(LIB.find(name).orElseThrow(\n"
	    "            () -> new UnsatisfiedLinkError(\"libseatuya has no \" + name)), fd);\n"
	    "        if (widen && INTPTR == JAVA_INT)\n"
	    "            h = MethodHandles.explicitCastArguments(h, h.type().changeReturnType(long.class));\n"
	    "        return h;\n"
	    "    }\n"
	    "\n"
	    "    private static RuntimeException rethrow(Throwable t) {\n"
	    "        if (t instanceof RuntimeException r)\n"
	    "            throw r;\n"
	    "        if (t instanceof Error e)\n"
	    "            throw e;\n"
	    "        return new IllegalStateException(t);\n"
	    "    }\n"
	    "\n"
	    "    private static MemorySegment nn(MemorySegment p) {\n"
	    "        return p == null ? MemorySegment.NULL : p;\n"
	    "    }\n"
	    "\n"
	    "    private static MemorySegment ptr(MemorySegment p) {\n"
	    "        return p == null || p.equals(MemorySegment.NULL) ? null : p;\n"
	    "    }\n"
	    "\n"
	    "    private static MemorySegment str(Arena ar, String s) {\n"
	    "        return s == null ? MemorySegment.NULL : ar.allocateFrom(s);\n"
	    "    }\n"
	    "\n"
	    "    private static String string(MemorySegment p) {\n"
	    "        return ptr(p) == null ? null : p.reinterpret(Long.MAX_VALUE).getString(0);\n"
	    "    }\n"
	    "\n"
	    "    private static MemorySegment bytes(Arena ar, byte[] b) {\n"
	    "        if (b == null)\n"
	    "            return MemorySegment.NULL;\n"
	    "        MemorySegment m = ar.allocate(Math.max(b.length, 1));\n"
	    "        MemorySegment.copy(b, 0, m, JAVA_BYTE, 0, b.length);\n"
	    "        return m;\n"
	    "    }\n"
	    "\n"
	    "    private static MemorySegment shorts(Arena ar, int[] v) {\n"
	    "        MemorySegment m = ar.allocate(JAVA_SHORT, Math.max(v.length, 1));\n"
	    "        for (int i = 0; i < v.length; i++)\n"
	    "            m.setAtIndex(JAVA_SHORT, i, (short) v[i]);\n"
	    "        return m;\n"
	    "    }\n"
	    "\n"
	    "    private static void keep(String call, MemorySegment handle, Arena a) {\n"
	    "        String k = call + \" \" + (handle == null ? 0 : handle.address());\n"
	    "        Arena old = a == null ? CALLBACKS.remove(k) : CALLBACKS.put(k, a);\n"
	    "        if (old != null)\n"
	    "            old.close();\n"
	    "    }\n",
	    NULL);

	/* tuya_free_string first: take() needs it */
	if (bind_has_caller(a))
		putv(o, "\n    private static final MethodHandle tuya_free_string$ = down(\"tuya_free_string\", false,\n"
	    "        FunctionDescriptor.ofVoid(ADDRESS));\n"
	    "\n"
	    "    /** a string the caller frees: copied, then freed */\n"
	    "    private static String take(MemorySegment p) throws Throwable {\n"
	    "        if (ptr(p) == null)\n"
	    "            return null;\n"
	    "        String s = p.reinterpret(Long.MAX_VALUE).getString(0);\n"
	    "        tuya_free_string$.invokeExact(p);\n"
	    "        return s;\n"
	    "    }\n", NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\n    public static final int ", it->name, " = ", it->value, ";\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n    // enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    public static final int ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			putv(o, "\n    /** enum ", it->name, " */\n    public enum ", NULL);
			bind_camel(o, it->name);
			puts_(o, " {\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "        ", it->values[j].name + cut, "(", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, j + 1 < it->nvalues ? "),\n" : ");\n");
			}
			puts_(o, "\n        public final int value;\n\n        ");
			bind_camel(o, it->name);
			puts_(o, "(int value) {\n            this.value = value;\n        }\n\n"
			    "        /** the member whose value is V, or null */\n        public static ");
			bind_camel(o, it->name);
			puts_(o, " of(int v) {\n            for (");
			bind_camel(o, it->name);
			puts_(o, " m : values())\n                if (m.value == v)\n"
			    "                    return m;\n            return null;\n        }\n    }\n");
		} else if (it->kind == API_CALLBACK && callback(o, a, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n    // ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && strcmp(it->name, "tuya_free_string") == 0)
			putv(o, "\n    /** ", it->summary ? it->summary : it->name,
			    " (this layer frees the strings it returns already) */\n"
			    "    public static void tuya_free_string(MemorySegment str) {\n"
			    "        try {\n            tuya_free_string$.invokeExact(str == null ? MemorySegment.NULL : str);\n"
			    "        } catch (Throwable t) {\n            throw rethrow(t);\n        }\n    }\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "}\n");
	return 0;
}
