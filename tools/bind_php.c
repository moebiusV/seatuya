/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_php.c -- genapi's writer of the raw layer of the PHP binding,
 * bindings/php/SeatuyaFFI.php: the class SeatuyaFFI, every call of the
 * description through PHP's FFI extension, and each enum as a backed enum
 * in the namespace SeatuyaFFI.  The C declarations given to FFI::cdef()
 * are written from the description too, with two changes that keep the
 * ABI: an enum is passed as int, and a string the caller frees is
 * declared void * (PHP FFI would copy a char * result into a PHP string
 * and lose the pointer that must be freed).  Each call's wrapper applies
 * the arguments' roles as the other writers do (an out argument
 * returned, bytes as one string, a filled buffer returned as a string,
 * an array as one array) and respects each string's owner.  With outputs
 * a wrapper returns [result, output, ...], or the output alone for a void
 * call.  The idiomatic layer is Device.php, by hand.  Copyright (c) 2026
 * David Walther.  ISC licence: see COPYING.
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

/* the C type T as cdef gets it: an enum is an int */
static void
ctype(struct out *o, const char *t)
{
	if (strncmp(t, "enum ", 5) == 0) {
		const char *star = strchr(t, '*');
		puts_(o, star ? "int *" : "int");
	} else
		puts_(o, t);
}

/* a C declaration NAME of type T: "int x", "const char *s" */
static void
cdecl_(struct out *o, const char *t, const char *name)
{
	size_t n;
	ctype(o, t);
	n = o->len;
	if (n && o->s[n - 1] != '*')
		puts_(o, " ");
	puts_(o, name);
}

/* the PHP type of a parameter of C type T, or NULL for none */
static const char *
ptype(const struct api *a, const struct api_arg *ar)
{
	const char *t = ar->type;
	if (bind_is(ar, "bytes"))
		return "string";
	if (bind_is(ar, "array"))
		return "array";
	if (bind_is(ar, "ctx"))
		return "mixed";
	if (is_callback(a, t))
		return "?callable";
	if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		return "?string";
	if (strcmp(t, "double") == 0)
		return "float";
	if (strcmp(t, "bool") == 0)
		return "bool";
	if (is_handle(a, t))
		return "\\FFI\\CData";
	if (strchr(t, '*'))
		return NULL;
	return "int";      /* int, int32_t, uint16_t, intptr_t, an enum */
}

/* the PHP type of a call's result, when it has no outputs */
static const char *
rtype(const struct api_item *it)
{
	const char *t = it->returns;
	switch (it->result) {
	case API_RESULT_NONE:
		return "void";
	case API_RESULT_STATIC:
	case API_RESULT_HANDLE:
	case API_RESULT_CALLER:
		return "?string";
	case API_RESULT_NEW:
		return "?\\FFI\\CData";
	case API_RESULT_VALUE:
	case API_RESULT_STATUS:
	case API_RESULT_COUNT:
		break;
	}
	if (strcmp(t, "bool") == 0)
		return "bool";
	if (strcmp(t, "double") == 0)
		return "float";
	return "int";
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer");
}

/* the declarations FFI::cdef() reads */
static void
cdef(struct out *o, const struct api *a)
{
	size_t i, j;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF)
			putv(o, "typedef struct ", it->strct, " ", it->name, ";\n", NULL);
		else if (it->kind == API_CALLBACK || it->kind == API_CALL) {
			int cb = it->kind == API_CALLBACK;
			if (cb)
				puts_(o, "typedef ");
			if (it->result == API_RESULT_CALLER)
				puts_(o, "void *");
			else {
				ctype(o, it->returns);
				if (o->s[o->len - 1] != '*')
					puts_(o, " ");
			}
			putv(o, cb ? "(*" : "", it->name, cb ? ")(" : "(", NULL);
			if (it->nargs == 0)
				puts_(o, "void");
			for (j = 0; j < it->nargs; j++) {
				if (j)
					puts_(o, ", ");
				cdecl_(o, it->args[j].type, it->args[j].name);
			}
			puts_(o, ");\n");
		}
	}
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int newh = it->result == API_RESULT_NEW;
	int cb = -1, first = 1;

	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer")
		    || bind_is(&it->args[i], "frame"))
			nout++;

	putv(o, "\n    /**\n     * ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "     *\n     * @deprecated ", it->deprecated, "\n", NULL);
	putv(o, "     */\n    public static function ", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *pt;
		if (skipped(ar))
			continue;
		pt = ptype(a, ar);
		if (!pt) {
			snprintf(err, errlen, "php: %s: no PHP type for \"%s\"", it->name, ar->type);
			return -1;
		}
		if (!first)
			puts_(o, ", ");
		first = 0;
		putv(o, pt, " $", ar->name, NULL);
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
	putv(o, "): ", nout ? (none && nout == 1 ? "mixed" : "array") : rtype(it), "\n    {\n", NULL);
	puts_(o, "        $f = self::ffi();\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			/* T *name: a T to point at */
			char t[128];
			size_t tl = strlen(ar->type);
			if (tl > 0 && ar->type[tl - 1] == '*')
				tl--;
			while (tl > 0 && ar->type[tl - 1] == ' ')
				tl--;
			snprintf(t, sizeof t, "%.*s", (int)tl, ar->type);
			puts_(o, "        $_");
			putv(o, n, " = $f->new('", NULL);
			ctype(o, t);
			puts_(o, "');\n");
		} else if (bind_is(ar, "buffer")) {
			putv(o, "        $_", n, "_size = max($", it->args[i + 1].name, ", 1);\n"
			    "        $_", n, " = $f->new(\"unsigned char[$_", n, "_size]\");\n", NULL);
		} else if (bind_is(ar, "frame")) {
			putv(o, "        $_", n, "_size = 1024;\n"
			    "        $_", n, " = $f->new(\"unsigned char[$_", n, "_size]\");\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "        $_", n, "_len = strlen($", n, ");\n"
			    "        $_", n, " = $f->new('unsigned char[' . max($_", n, "_len, 1) . ']');\n"
			    "        \\FFI::memcpy($_", n, ", $", n, ", $_", n, "_len);\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "        $_", n, "_a = array_values($", n, ");\n"
			    "        $_", n, " = $f->new('uint16_t[' . max(count($_", n, "_a), 1) . ']');\n"
			    "        foreach ($_", n, "_a as $i => $v) {\n"
			    "            $_", n, "[$i] = $v;\n        }\n", NULL);
		} else if (is_callback(a, ar->type)) {
			cb = (int)i;
			putv(o, "        $_", n, " = self::_", ar->type, "($", n, ");\n", NULL);
		}
	}

	putv(o, none ? "        $f->" : "        $r = $f->", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			putv(o, "\\FFI::addr($_", n, ")", NULL);
		else if (bind_is(ar, "buffer") || bind_is(ar, "frame") || bind_is(ar, "bytes")
		    || bind_is(ar, "array") || (int)i == cb)
			putv(o, "$_", n, NULL);
		else if (bind_is(ar, "len"))
			putv(o, "$_", it->args[i - 1].name, "_len", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "$_", it->args[i - 1].name, "_size", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "count($_", it->args[i - 1].name, "_a)", NULL);
		else
			putv(o, "$", n, NULL);
	}
	puts_(o, ");\n");
	if (cb >= 0) {
		putv(o, "        $_key = '", it->name, ":' . self::address($", it->args[0].name, ");\n"
		    "        if ($_", it->args[cb].name, " === null) {\n"
		    "            unset(self::$callbacks[$_key]);\n"
		    "        } else {\n"
		    "            self::$callbacks[$_key] = $_", it->args[cb].name, ";\n"
		    "        }\n", NULL);
	}
	if (caller)
		puts_(o, "        $r = self::take($r);\n");
	else if (newh)
		puts_(o, "        $r = \\FFI::isNull($r) ? null : $r;\n");

	if (nout == 0) {
		puts_(o, none ? "    }\n" : "        return $r;\n    }\n");
		return 0;
	}
	puts_(o, "        return ");
	if (!none || nout > 1)
		puts_(o, "[");
	{
		int sep = 0;
		if (!none) {
			puts_(o, "$r");
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const char *n = ar->name;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (bind_is(ar, "out")) {
				if (strstr(ar->type, "**"))
					putv(o, "(\\FFI::isNull($_", n, ") ? null : $_", n, ")", NULL);
				else
					putv(o, "$_", n, "->cdata", NULL);
			} else
				putv(o, "($r > 0 ? \\FFI::string($_", n, ", $r) : '')", NULL);
		}
	}
	if (!none || nout > 1)
		puts_(o, "]");
	puts_(o, ";\n    }\n");
	return 0;
}

static void
callback(struct out *o, const struct api_item *it)
{
	size_t i;
	putv(o, "\n    /** a PHP callable as a ", it->name, " (null: NULL); bytes come as a string */\n"
	    "    private static function _", it->name, "(?callable $fn): ?\\Closure\n"
	    "    {\n        if ($fn === null) {\n            return null;\n        }\n"
	    "        return static function (", NULL);
	for (i = 0; i < it->nargs; i++)
		putv(o, i ? ", " : "", "$", it->args[i].name, NULL);
	puts_(o, ") use ($fn): void {\n            $fn(");
	{
		int sep = 0;
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "len"))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (bind_is(ar, "bytes"))
				putv(o, "\\FFI::string($", ar->name, ", $", it->args[i + 1].name, ")", NULL);
			else
				putv(o, "$", ar->name, NULL);
		}
	}
	puts_(o, ");\n        };\n    }\n");
}

int
bind_php(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "<?php\n"
	    "\n"
	    "/*\n"
	    " * SeatuyaFFI.php -- the raw layer of seatuya's PHP binding: SeatuyaFFI.\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * Every call of libseatuya (seatuya(3)) through PHP's FFI extension, under\n"
	    " * its C name, as a static method of SeatuyaFFI; SeatuyaFFI::ffi() is the\n"
	    " * FFI object itself.  The arguments are the C call's, except: an out\n"
	    " * argument is not passed but returned; bytes are passed as one string\n"
	    " * (their length goes with them); a buffer the call fills is given by its\n"
	    " * size (default 4096) and returned as a string; an array is passed as one\n"
	    " * array.  A call with outputs returns [result, output, ...], or the output\n"
	    " * alone when it returns nothing.  A string the caller must free is copied\n"
	    " * and freed here.  Each enum is also a backed enum, SeatuyaFFI\\Protocol.\n"
	    " * The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer is\n"
	    " * Device.php.\n"
	    " */\n"
	    "\n"
	    "declare(strict_types=1);\n"
	    "\n"
	    "namespace {\n"
	    "\n"
	    "final class SeatuyaFFI\n"
	    "{\n"
	    "    private static ?\\FFI $ffi = null;\n"
	    "\n"
	    "    /** the callbacks set, kept alive while they are */\n"
	    "    private static array $callbacks = [];\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\n    public const ", it->name, " = ", it->value, ";\n", NULL);
		else if (it->kind == API_ENUM) {
			putv(o, "\n    // enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    public const ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
		}
	}

	puts_(o, "\n    /** the C declarations FFI::cdef() reads */\n"
	    "    private const CDEF = <<<'C'\n");
	cdef(o, a);
	puts_(o, "C;\n"
	    "\n"
	    "    /** the FFI object, made on first use */\n"
	    "    public static function ffi(): \\FFI\n"
	    "    {\n"
	    "        if (self::$ffi === null) {\n"
	    "            $lib = getenv('SEATUYA_LIB') ?: match (PHP_OS_FAMILY) {\n"
	    "                'Darwin' => 'libseatuya.dylib',\n"
	    "                'Windows' => 'seatuya.dll',\n"
	    "                default => 'libseatuya.so.2',\n"
	    "            };\n"
	    "            self::$ffi = \\FFI::cdef(self::CDEF, $lib);\n"
	    "        }\n"
	    "        return self::$ffi;\n"
	    "    }\n"
	    "\n");
	if (bind_has_caller(a))
		puts_(o,
	    "    /** a string the caller frees: copied, then freed */\n"
	    "    private static function take(?\\FFI\\CData $p): ?string\n"
	    "    {\n"
	    "        if ($p === null || \\FFI::isNull($p)) {\n"
	    "            return null;\n"
	    "        }\n"
	    "        $s = \\FFI::string(self::ffi()->cast('char *', $p));\n"
	    "        self::ffi()->tuya_free_string(self::ffi()->cast('char *', $p));\n"
	    "        return $s;\n"
	    "    }\n"
	    "\n");
	puts_(o,
	    "    /** a handle's address, for the table of callbacks */\n"
	    "    public static function address(\\FFI\\CData $h): int\n"
	    "    {\n"
	    "        return self::ffi()->cast('intptr_t', $h)->cdata;\n"
	    "    }\n");

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK)
			callback(o, &a->items[i]);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n    // ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "}\n\n}\n\nnamespace SeatuyaFFI {\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t cut;
		if (it->kind != API_ENUM)
			continue;
		cut = bind_enum_prefix(it);
		putv(o, "\n/** enum ", it->name, " */\nenum ", NULL);
		bind_camel(o, it->name);
		puts_(o, ": int\n{\n");
		for (j = 0; j < it->nvalues; j++) {
			putv(o, "    case ", it->values[j].name + cut, " = ", NULL);
			putd(o, bind_enum_value(it, j));
			puts_(o, ";\n");
		}
		puts_(o, "}\n");
	}
	puts_(o, "\n}\n");
	return 0;
}
