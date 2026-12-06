/*
 * bind_perl.c -- genapi's writer of the raw layer of the Perl binding,
 * bindings/perl/SeatuyaFFI.pm: the package SeatuyaFFI, every call of the
 * description through FFI::Platypus.  Each C function is attached as
 * c_NAME with its exact types; NAME, the wrapper, applies the arguments'
 * roles as the other writers do (an out argument returned after the
 * result, as Perl returns a list; bytes as one string; a filled buffer
 * returned as a string; an array as one array reference) and respects
 * each string's owner (a caller string copied, then freed once with
 * tuya_free_string).  A callback is a code reference, made into a closure
 * that is kept while it is set.  %CALLER names the calls whose string the
 * caller frees.  The idiomatic layer is Seatuya.pm, by hand.  Copyright
 * (c) 2026 David Walther.  ISC licence: see COPYING.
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

/* the Platypus type of C type T, or NULL */
static const char *
ptype(const struct api *a, const char *t)
{
	static const struct {
		const char *c, *p;
	} map[] = {
		{ "void", "void" },
		{ "int", "sint32" },
		{ "int32_t", "sint32" },
		{ "uint16_t", "uint16" },
		{ "intptr_t", "intptr_t" },
		{ "double", "double" },
		{ "bool", "bool" },
		{ "const char *", "string" },
		{ "const char **", "opaque*" },
		{ "char *", "opaque" },
		{ "void *", "opaque" },
		{ "unsigned char *", "opaque" },
		{ "const unsigned char *", "opaque" },
		{ "const uint16_t *", "opaque" },
	};
	size_t i, n;

	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0)
			return map[i].p;
	if (callback_of(a, t))
		return t;
	if (strncmp(t, "enum ", 5) == 0)
		return strchr(t, '*') ? "sint32*" : "sint32";
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0) {
			if (strcmp(s + n, " *") == 0)
				return "opaque";
			if (strcmp(s + n, " **") == 0)
				return "opaque*";
		}
	}
	return NULL;
}

/* NAME as a Perl lexical: $a and $b are sort's */
static void
var(struct out *o, const char *name)
{
	putv(o, "$", name, NULL);
	if (strcmp(name, "a") == 0 || strcmp(name, "b") == 0)
		puts_(o, "_");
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
	snprintf(err, errlen, "perl: %s: no Platypus type for \"%s\"", name, type);
	return -1;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int cbi = -1, first = 1;
	const char *rt = caller || it->result == API_RESULT_NEW ? "opaque" : ptype(a, it->returns);

	if (!rt)
		return fail(err, errlen, it->name, it->returns);
	putv(o, "\n$ffi->attach([", it->name, " => 'c_", it->name, "'] => [", NULL);
	for (i = 0; i < it->nargs; i++) {
		const char *t = ptype(a, it->args[i].type);
		if (!t)
			return fail(err, errlen, it->name, it->args[i].type);
		putv(o, i ? ", " : "", "'", t, "'", NULL);
		if (callback_of(a, it->args[i].type))
			cbi = (int)i;
	}
	putv(o, "] => '", rt, "');\n\n# ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "# Deprecated: ", it->deprecated, ".\n", NULL);
	putv(o, "sub ", it->name, " {\n", NULL);

	/* the arguments */
	for (i = 0; i < it->nargs; i++)
		if (!skipped(&it->args[i]))
			break;
	if (i < it->nargs) {
		puts_(o, "    my (");
		for (i = 0; i < it->nargs; i++) {
			if (skipped(&it->args[i]))
				continue;
			puts_(o, first ? "" : ", ");
			first = 0;
			var(o, it->args[i].name);
		}
		puts_(o, ") = @_;\n");
	}

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out"))
			putv(o, "    my $_", n, ";\n", NULL);
		else if (bind_is(ar, "cap")) {
			puts_(o, "    ");
			var(o, n);
			puts_(o, " //= 4096;\n");
		}
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "buffer")) {
			putv(o, "    my $_", n, "_size = ", NULL);
			var(o, it->args[i + 1].name);
			puts_(o, " > 1 ? ");
			var(o, it->args[i + 1].name);
			putv(o, " : 1;\n    my $_", n, " = \"\\0\" x $_", n, "_size;\n"
			    "    my ($_", n, "_p) = scalar_to_buffer($_", n, ");\n", NULL);
		} else if (bind_is(ar, "frame")) {
			putv(o, "    my $_", n, " = \"\\0\" x 1024;\n"
			    "    my ($_", n, "_p) = scalar_to_buffer($_", n, ");\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "    my $_", n, "_s = \"\" . (", NULL);
			var(o, n);
			putv(o, " // \"\");\n    my ($_", n, "_p, $_", n, "_len) = scalar_to_buffer($_", n,
			    "_s);\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "    my @_", n, "_a = @{", NULL);
			var(o, n);
			putv(o, " // []};\n    my $_", n, "_s = pack('S*', @_", n, "_a);\n"
			    "    my ($_", n, "_p) = scalar_to_buffer($_", n, "_s);\n", NULL);
		} else if ((int)i == cbi) {
			const struct api_item *cb = callback_of(a, ar->type);
			size_t j;
			int sep = 0;
			putv(o, "    my $_", n, " = defined ", NULL);
			var(o, n);
			puts_(o, " ? $ffi->closure(sub {\n        my (");
			for (j = 0; j < cb->nargs; j++) {
				puts_(o, j ? ", " : "");
				var(o, cb->args[j].name);
			}
			puts_(o, ") = @_;\n        ");
			var(o, n);
			puts_(o, "->(");
			for (j = 0; j < cb->nargs; j++) {
				const struct api_arg *ca = &cb->args[j];
				if (bind_is(ca, "len"))
					continue;
				puts_(o, sep ? ", " : "");
				sep = 1;
				if (bind_is(ca, "bytes")) {
					puts_(o, "buffer_to_scalar(");
					var(o, ca->name);
					puts_(o, ", ");
					var(o, cb->args[j + 1].name);
					puts_(o, ")");
				} else
					var(o, ca->name);
			}
			puts_(o, ");\n    }) : undef;\n");
		}
	}

	puts_(o, none ? "    " : "    my $r = ");
	putv(o, "c_", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			putv(o, "\\$_", n, NULL);
		else if (bind_is(ar, "buffer") || bind_is(ar, "frame") || bind_is(ar, "bytes")
		    || bind_is(ar, "array"))
			putv(o, "$_", n, "_p", NULL);
		else if (bind_is(ar, "len"))
			putv(o, "$_", it->args[i - 1].name, "_len", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "$_", it->args[i - 1].name, "_size", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "scalar(@_", it->args[i - 1].name, "_a)", NULL);
		else if ((int)i == cbi)
			putv(o, "$_", n, NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, "undef");
		else
			var(o, n);
	}
	puts_(o, ");\n");
	if (cbi >= 0) {
		putv(o, "    my $_key = '", it->name, ":' . (", NULL);
		var(o, it->args[0].name);
		putv(o, " // 0);\n    if (defined $_", it->args[cbi].name, ") {\n"
		    "        $CALLBACKS{$_key} = $_", it->args[cbi].name, ";\n"
		    "    } else {\n        delete $CALLBACKS{$_key};\n    }\n", NULL);
	}
	if (caller)
		puts_(o, "    $r = _take($r);\n");

	{
		int sep = 0;
		size_t nout = 0;
		for (i = 0; i < it->nargs; i++)
			if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer")
			    || bind_is(&it->args[i], "frame"))
				nout++;
		if (none && nout == 0) {
			puts_(o, "    return;\n}\n");
			return 0;
		}
		puts_(o, "    return ");
		if (!none || nout > 1)
			puts_(o, "(");
		if (!none) {
			puts_(o, "$r");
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
				putv(o, "(defined $_", n, " ? $ffi->cast('opaque', 'string', $_", n, ") : undef)", NULL);
			else if (bind_is(ar, "out"))
				putv(o, "$_", n, NULL);
			else
				putv(o, "$r > 0 ? substr($_", n, ", 0, $r) : ''", NULL);
		}
		if (!none || nout > 1)
			puts_(o, ")");
		puts_(o, ";\n}\n");
	}
	return 0;
}

int
bind_perl(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "# SeatuyaFFI.pm -- the raw layer of seatuya's Perl binding: SeatuyaFFI.\n"
	    "# ", bind_made(), "\n"
	    "# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "#\n"
	    "# Every call of libseatuya (seatuya(3)) through FFI::Platypus, under its\n"
	    "# C name; c_NAME is the bare C function.  The arguments are the C call's,\n"
	    "# except: an out argument is not passed but returned after the result,\n"
	    "# in a list; bytes are passed as one string (their length goes with\n"
	    "# them); a buffer the call fills is given by its size (default 4096) and\n"
	    "# returned as a string; an array is passed as one array reference; a\n"
	    "# callback is a code reference, and its ctx is NULL.  A string the caller\n"
	    "# must free is copied and freed here.  The library is SEATUYA_LIB, or\n"
	    "# libseatuya.  The idiomatic layer is Seatuya.pm.\n"
	    "\n"
	    "package SeatuyaFFI;\n"
	    "\n"
	    "use strict;\n"
	    "use warnings;\n"
	    "use FFI::Platypus 2.00;\n"
	    "use FFI::Platypus::Buffer qw(scalar_to_buffer buffer_to_scalar);\n"
	    "\n"
	    "our $VERSION = '0.2.0';\n"
	    "\n"
	    "my $ffi = FFI::Platypus->new(api => 2);\n"
	    "$ffi->lib($ENV{SEATUYA_LIB} || $ffi->find_lib(lib => 'seatuya') || 'libseatuya.so.2');\n"
	    "\n"
	    "# the closures set, kept while they are\n"
	    "our %CALLBACKS;\n",
	    NULL);

	puts_(o, "\n# the calls whose string the caller frees\nour %CALLER = map { $_ => 1 } qw(\n");
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && a->items[i].result == API_RESULT_CALLER)
			putv(o, "    ", a->items[i].name, "\n", NULL);
	puts_(o, ");\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\nuse constant ", it->name, " => ", it->value, ";\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n# enum ", it->name, "\nuse constant {\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    ", it->values[j].name, " => ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "};\nour %");
			bind_camel(o, it->name);
			puts_(o, " = (\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    ", it->values[j].name + cut, " => ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, ");\n");
		} else if (it->kind == API_CALLBACK) {
			putv(o, "\n# ", it->summary ? it->summary : it->name, "\n$ffi->type('(", NULL);
			for (j = 0; j < it->nargs; j++) {
				const char *t = ptype(a, it->args[j].type);
				if (!t)
					return fail(err, errlen, it->name, it->args[j].type);
				putv(o, j ? "," : "", t, NULL);
			}
			{
				const char *t = ptype(a, it->returns);
				if (!t)
					return fail(err, errlen, it->name, it->returns);
				putv(o, ")->", t, "' => '", it->name, "');\n", NULL);
			}
		}
	}

	if (bind_has_caller(a))
		puts_(o,
	    "\n# a string the caller frees: copied, then freed\n"
	    "sub _take {\n"
	    "    my ($p) = @_;\n"
	    "    return undef unless defined $p;\n"
	    "    my $s = $ffi->cast('opaque' => 'string', $p);\n"
	    "    c_tuya_free_string($p);\n"
	    "    return $s;\n"
	    "}\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n# ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "\n1;\n");
	return 0;
}
