/*
 * bind_crystal.c -- genapi's writer of the raw layer of the Crystal
 * binding, bindings/crystal/src/seatuya/lib.cr (writer "crystal"): the
 * lib LibSeatuya that links -lseatuya, with every call as a fun and the
 * C types as Crystal spells them (const char * is UInt8*, uint16_t
 * UInt16, bool Bool, an enum Int32), each handle an opaque type
 * (LibSeatuya::DeviceT = Void), each callback a proc type, and every constant
 * and enum member a constant of the module Seatuya::Raw
 * (Seatuya::Raw::TUYA_ERR_TIMEOUT).  An argument whose C name is a
 * Crystal keyword gets a trailing underscore (out_).  Nothing is
 * converted: the idiomatic layer, src/seatuya.cr, does that, by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "crystal: %s: no conversion for \"%s\"", name, type);
	return -1;
}

static int
known(const struct api *a, const char *name, int kind)
{
	for (size_t i = 0; i < a->nitems; i++)
		if ((int)a->items[i].kind == kind && strcmp(a->items[i].name, name) == 0)
			return 1;
	return 0;
}

/* the C type T as Crystal spells it, into O */
static int
ctype(struct out *o, const struct api *a, const char *t)
{
	char base[64];
	const char *s = t, *d;
	int stars = 0, handle = 0;
	size_t n;

	if (strncmp(s, "const ", 6) == 0)
		s += 6;
	n = strcspn(s, "*");
	while (n > 0 && s[n - 1] == ' ')
		n--;
	if (n == 0 || n >= sizeof base)
		return -1;
	memcpy(base, s, n);
	base[n] = '\0';
	for (const char *p = s + n; *p; p++)
		if (*p == '*')
			stars++;
		else if (*p != ' ')
			return -1;

	if (strcmp(base, "int") == 0 || strcmp(base, "int32_t") == 0
	    || strncmp(base, "enum ", 5) == 0)
		d = "Int32";
	else if (strcmp(base, "uint16_t") == 0)
		d = "UInt16";
	else if (strcmp(base, "intptr_t") == 0)
		d = "Int64";
	else if (strcmp(base, "bool") == 0)
		d = "Bool";
	else if (strcmp(base, "double") == 0)
		d = "Float64";
	else if (strcmp(base, "char") == 0 || strcmp(base, "unsigned char") == 0)
		d = "UInt8";
	else if (strcmp(base, "void") == 0)
		d = stars ? "Void" : NULL;
	else if (known(a, base, API_TYPEDEF)) {
		bind_camel(o, base);
		handle = 1;
		d = "";
	} else if (known(a, base, API_CALLBACK)) {
		if (stars)
			return -1;
		bind_camel(o, base);
		return 0;
	} else
		return -1;
	if (!d)
		return -1;
	if (!handle)
		puts_(o, d);
	for (int i = 0; i < stars; i++)
		puts_(o, "*");
	return 0;
}

/* NAME, with an underscore after it when it is a Crystal keyword */
static void
cname(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"abstract", "alias", "annotation", "as", "asm", "begin", "break", "case", "class",
		"def", "do", "else", "elsif", "end", "ensure", "enum", "extend", "false", "for",
		"fun", "if", "in", "include", "instance_sizeof", "lib", "macro", "module", "next",
		"nil", "of", "out", "pointerof", "private", "protected", "require", "rescue",
		"return", "select", "self", "sizeof", "struct", "super", "then", "true", "type",
		"typeof", "uninitialized", "union", "unless", "until", "when", "while", "with",
		"yield",
	};
	puts_(o, name);
	for (size_t i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(name, kw[i]) == 0) {
			puts_(o, "_");
			return;
		}
}

static int
params(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	for (size_t i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		cname(o, it->args[i].name);
		puts_(o, " : ");
		if (ctype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
	}
	return 0;
}

int
bind_crystal(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "# lib.cr -- the raw layer of seatuya's Crystal binding: the lib LibSeatuya.\n"
	    "# ", bind_made(), "\n"
	    "# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "#\n"
	    "# Every call of libseatuya (seatuya(3)) as a fun, with the C types as\n"
	    "# Crystal spells them: a string is UInt8* (String#to_unsafe, or\n"
	    "# String.new), a handle a pointer to an opaque struct, an enum an Int32\n"
	    "# with its members as constants of Seatuya::Raw.  Nothing is converted\n"
	    "# or freed for you: the idiomatic layer is the module Seatuya.\n"
	    "\n"
	    "module Seatuya\n"
	    "  # the constants and enum members of seatuya.h\n"
	    "  module Raw\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "    ", it->name, " = ", it->value, "\n", NULL);
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "    ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
	}
	puts_(o, "  end\nend\n\n@[Link(\"seatuya\")]\nlib LibSeatuya\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		switch (it->kind) {
		case API_SECTION:
			putv(o, "\n  # ---- ", it->title, " ----\n", NULL);
			break;
		case API_TYPEDEF:
			puts_(o, "\n  # an opaque handle\n  type ");
			bind_camel(o, it->name);
			puts_(o, " = Void\n");
			break;
		case API_CALLBACK:
			if (strcmp(it->returns, "void") != 0)
				return fail(err, errlen, it->name, it->returns);
			putv(o, "\n  # ", it->summary ? it->summary : it->name, "\n  alias ", NULL);
			bind_camel(o, it->name);
			puts_(o, " = (");
			for (j = 0; j < it->nargs; j++) {
				puts_(o, j ? ", " : "");
				if (ctype(o, a, it->args[j].type) != 0)
					return fail(err, errlen, it->name, it->args[j].type);
			}
			puts_(o, ") -> Void\n");
			break;
		case API_CALL:
			putv(o, "\n  # ", it->summary ? it->summary : it->name, "\n  fun ", it->name, "(", NULL);
			if (params(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, ")");
			if (strcmp(it->returns, "void") != 0) {
				puts_(o, " : ");
				if (ctype(o, a, it->returns) != 0)
					return fail(err, errlen, it->name, it->returns);
			}
			puts_(o, "\n");
			break;
		default:
			break;
		}
	}
	puts_(o, "end\n");
	return 0;
}
