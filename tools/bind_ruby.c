/*
 * bind_ruby.c -- genapi's writer of the raw layer of the Ruby binding,
 * bindings/ruby/seatuya_ffi.rb: the module SeatuyaFFI, every call of the
 * description through the ffi gem.  Each C function is attached as
 * c_NAME with its exact types; NAME, the wrapper, applies the arguments'
 * roles as the Python writer does (an out argument returned, bytes as one
 * String, a filled buffer returned as a binary String, an array as one
 * Array) and respects each string's owner (a caller string copied, then
 * freed once with tuya_free_string).  With outputs a wrapper returns
 * [result, output, ...], or the output alone for a void call.  The
 * idiomatic layer is seatuya.rb, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

/* the ffi gem's type for the C type T (RESULT: as a call's result), or
   NULL */
static const char *
ftype(const struct api *a, const char *t, int result)
{
	static const struct {
		const char *c, *rb;
	} map[] = {
		{ "void", ":void" },
		{ "int", ":int" },
		{ "int32_t", ":int32" },
		{ "uint16_t", ":uint16" },
		{ "intptr_t", ":intptr_t" },
		{ "double", ":double" },
		{ "bool", ":bool" },
		{ "const char *", ":string" },
		{ "const char **", ":pointer" },
		{ "char *", ":pointer" },
		{ "void *", ":pointer" },
		{ "unsigned char *", ":pointer" },
		{ "const unsigned char *", ":pointer" },
		{ "const uint16_t *", ":pointer" },
	};
	size_t i, n;

	(void)result;
	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0)
			return map[i].rb;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (!it->name)
			continue;
		n = strlen(it->name);
		if (it->kind == API_TYPEDEF) {
			const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
			if (strncmp(s, it->name, n) == 0
			    && (strcmp(s + n, " *") == 0 || strcmp(s + n, " **") == 0))
				return ":pointer";
		} else if (it->kind == API_ENUM && strncmp(t, "enum ", 5) == 0
		    && strncmp(t + 5, it->name, n) == 0) {
			if (t[5 + n] == '\0')
				return ":int";
			if (strcmp(t + 5 + n, " *") == 0)
				return ":pointer";
		} else if (it->kind == API_CALLBACK && strcmp(t, it->name) == 0) {
			return NULL;    /* written by the caller as :NAME */
		}
	}
	return NULL;
}

static int
is_callback(const struct api *a, const char *t)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return 1;
	return 0;
}

/* NAME, safe as a Ruby local variable */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"BEGIN", "END", "alias", "and", "begin", "break", "case", "class",
		"def", "defined?", "do", "else", "elsif", "end", "ensure", "false",
		"for", "if", "in", "module", "next", "nil", "not", "or", "redo",
		"rescue", "retry", "return", "self", "super", "then", "true",
		"undef", "unless", "until", "when", "while", "yield",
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
	snprintf(err, errlen, "ruby: %s: no ffi type for \"%s\"", name, type);
	return -1;
}

/* the type list of IT's arguments, [:a, :b] */
static int
types(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	puts_(o, "[");
	for (i = 0; i < it->nargs; i++) {
		const char *t = it->args[i].type;
		if (i)
			puts_(o, ", ");
		if (is_callback(a, t))
			putv(o, ":", t, NULL);
		else if (bind_is(&it->args[i], "bytes") || bind_is(&it->args[i], "buffer"))
			puts_(o, ":pointer");
		else if (ftype(a, t, 0))
			puts_(o, ftype(a, t, 0));
		else
			return fail(err, errlen, it->name, t);
	}
	puts_(o, "]");
	return 0;
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer");
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int newh = it->result == API_RESULT_NEW;
	int str = it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE;
	const char *rt = caller || newh ? ":pointer" : ftype(a, it->returns, 1);
	int cb = -1, first = 1;

	if (!rt)
		return fail(err, errlen, it->name, it->returns);
	putv(o, "\n  attach_function :c_", it->name, ", :", it->name, ", ", NULL);
	if (types(o, a, it, err, errlen) != 0)
		return -1;
	putv(o, ", ", rt, "\n\n  # ", it->summary ? it->summary : it->name, NULL);
	if (it->deprecated)
		putv(o, "\n  # Deprecated: ", it->deprecated, ".", NULL);
	putv(o, "\n  def self.", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (skipped(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		ident(o, ar->name);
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
	puts_(o, ")\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			nout++;
			const char *t = ar->type;
			int ptr = strstr(t, "**") != NULL;
			putv(o, "    _", n, " = FFI::MemoryPointer.new(", ptr ? ":pointer" : ":int", ")\n", NULL);
		} else if (bind_is(ar, "buffer")) {
			nout++;
			putv(o, "    _", n, "_size = [Integer(", NULL);
			ident(o, it->args[i + 1].name);
			putv(o, "), 1].max\n    _", n, " = FFI::MemoryPointer.new(:uchar, _", n, "_size)\n", NULL);
		} else if (bind_is(ar, "frame")) {
			nout++;
			putv(o, "    _", n, "_size = 1024\n    _", n,
			    " = FFI::MemoryPointer.new(:uchar, _", n, "_size)\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "    _", n, "_s = String(", NULL);
			ident(o, n);
			putv(o, ").b\n    _", n, " = FFI::MemoryPointer.new(:uchar, [_", n,
			    "_s.bytesize, 1].max)\n    _", n, ".put_bytes(0, _", n, "_s)\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "    _", n, "_a = Array(", NULL);
			ident(o, n);
			putv(o, ")\n    _", n, " = FFI::MemoryPointer.new(:uint16, [_", n,
			    "_a.size, 1].max)\n    _", n, ".write_array_of_uint16(_", n, "_a)\n", NULL);
		} else if (is_callback(a, ar->type)) {
			cb = (int)i;
			putv(o, "    _", n, " = _", ar->type, "(", NULL);
			ident(o, n);
			puts_(o, ")\n");
		}
	}

	putv(o, "    r = c_", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")
		    || bind_is(ar, "bytes") || bind_is(ar, "array") || (int)i == cb)
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "len"))
			putv(o, "_", it->args[i - 1].name, "_s.bytesize", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "_", it->args[i - 1].name, "_size", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "_", it->args[i - 1].name, "_a.size", NULL);
		else
			ident(o, n);
	}
	puts_(o, ")\n");
	if (cb >= 0) {
		putv(o, "    CALLBACKS[[:", it->name, ", ", NULL);
		ident(o, it->args[0].name);
		putv(o, ".address]] = _", it->args[cb].name, "\n", NULL);
	}
	if (caller)
		puts_(o, "    r = _take(r)\n");
	else if (newh)
		puts_(o, "    r = nil if r.null?\n");
	else if (str)
		puts_(o, "    r = r&.dup&.force_encoding(Encoding::UTF_8)\n");

	if (nout == 0) {
		puts_(o, none ? "    nil\n  end\n" : "    r\n  end\n");
		return 0;
	}
	puts_(o, "    ");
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
			const char *n = ar->name;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (bind_is(ar, "out")) {
				if (strcmp(ar->type, "const char **") == 0)
					putv(o, "(_", n, ".read_pointer.null? ? nil : _", n, ".read_pointer.read_string)", NULL);
				else if (strstr(ar->type, "**"))
					putv(o, "(_", n, ".read_pointer.null? ? nil : _", n, ".read_pointer)", NULL);
				else
					putv(o, "_", n, ".read_int", NULL);
			} else
				putv(o, "(r > 0 ? _", n, ".read_bytes(r) : \"\".b)", NULL);
		}
	}
	if (!none || nout > 1)
		puts_(o, "]");
	puts_(o, "\n  end\n");
	return 0;
}

static int
callback(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	const char *rt = ftype(a, it->returns, 1);
	if (!rt)
		return fail(err, errlen, it->name, it->returns);
	putv(o, "\n  # ", it->summary ? it->summary : it->name, "\n  callback :", it->name, ", ", NULL);
	if (types(o, a, it, err, errlen) != 0)
		return -1;
	putv(o, ", ", rt, "\n\n  # a Ruby callable as a ", it->name, " (nil: NULL); bytes come as a String\n"
	    "  def self._", it->name, "(fn)\n    return nil if fn.nil?\n\n    proc do |", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		ident(o, it->args[i].name);
	}
	puts_(o, "|\n      fn.call(");
	{
		int sep = 0;
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (bind_is(ar, "len"))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if (bind_is(ar, "bytes")) {
				ident(o, ar->name);
				puts_(o, ".read_bytes(");
				ident(o, it->args[i + 1].name);
				puts_(o, ")");
			} else
				ident(o, ar->name);
		}
	}
	puts_(o, ")\n    end\n  end\n");
	return 0;
}

int
bind_ruby(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "# seatuya_ffi.rb -- the raw layer of seatuya's Ruby binding: SeatuyaFFI.\n"
	    "# ", bind_made(), "\n"
	    "# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "#\n"
	    "# Every call of libseatuya (seatuya(3)) through the ffi gem, under its C\n"
	    "# name; c_NAME is the bare C function.  The arguments are the C call's,\n"
	    "# except: an out argument is not passed but returned; bytes are passed as\n"
	    "# one String (their length goes with them); a buffer the call fills is\n"
	    "# given by its size (default 4096) and returned as a binary String; an\n"
	    "# array is passed as one Array.  A call with outputs returns [result,\n"
	    "# output, ...], or the output alone when it returns nothing.  A string\n"
	    "# the caller must free is copied and freed here.  The idiomatic layer is\n"
	    "# seatuya.rb.\n"
	    "\n"
	    "require 'ffi'\n"
	    "\n"
	    "module SeatuyaFFI\n"
	    "  extend FFI::Library\n"
	    "\n"
	    "  ffi_lib ENV['SEATUYA_LIB'] || ['seatuya', 'libseatuya.so.2']\n"
	    "\n"
	    "  CALLBACKS = {}   # kept alive while they are set\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "  # a string the caller frees: copied, then freed\n"
	    "  def self._take(p)\n"
	    "    return nil if p.null?\n"
	    "\n"
	    "    s = p.read_string.force_encoding(Encoding::UTF_8)\n"
	    "    c_tuya_free_string(p)\n"
	    "    s\n"
	    "  end\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\n  ", it->name, " = ", it->value, "\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n  # enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
			puts_(o, "  ");
			bind_camel(o, it->name);
			puts_(o, " = {\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    ", it->values[j].name + cut, ": ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "  }.freeze\n");
		} else if (it->kind == API_CALLBACK && callback(o, a, it, err, errlen) != 0)
			return -1;
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n  # ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "end\n");
	return 0;
}
