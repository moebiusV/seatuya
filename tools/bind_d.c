/*
 * bind_d.c -- genapi's writer of the raw layer of the D binding,
 * bindings/d/seatuya/ffi.d (writer "d"): the module seatuya.ffi, extern(C)
 * declarations of every call with the C types as D spells them (const
 * char * is const(char)*, uint16_t ushort, bool bool), each handle an
 * opaque struct, each callback a function-pointer alias, each enum int
 * (C's enum tags are a namespace of their own, D's names are not: enum
 * tuya_protocol and tuya_protocol() would clash) with its members as
 * manifest constants, and every constant an enum int.  An argument whose C name is a D keyword gets a trailing
 * underscore (version_).  Nothing is converted: the idiomatic layer,
 * seatuya/package.d (the module seatuya), does that, by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "d: %s: no conversion for \"%s\"", name, type);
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

/* the C type T as D spells it, into O */
static int
dtype(struct out *o, const struct api *a, const char *t)
{
	char base[64];
	const char *s = t, *d;
	int isconst = 0, stars = 0;
	size_t n;

	if (strncmp(s, "const ", 6) == 0) {
		isconst = 1;
		s += 6;
	}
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

	if (strcmp(base, "int") == 0 || strcmp(base, "int32_t") == 0)
		d = "int";
	else if (strcmp(base, "uint16_t") == 0)
		d = "ushort";
	else if (strcmp(base, "intptr_t") == 0)
		d = "ptrdiff_t";
	else if (strcmp(base, "bool") == 0)
		d = "bool";
	else if (strcmp(base, "double") == 0)
		d = "double";
	else if (strcmp(base, "char") == 0)
		d = "char";
	else if (strcmp(base, "unsigned char") == 0)
		d = "ubyte";
	else if (strcmp(base, "void") == 0)
		d = "void";
	else if (strncmp(base, "enum ", 5) == 0)
		d = "int";      /* C's tags are a namespace of their own; D's are not */
	else if (known(a, base, API_TYPEDEF) || known(a, base, API_CALLBACK))
		d = base;
	else
		return -1;
	if (isconst && stars > 0) {
		putv(o, "const(", d, ")", NULL);
	} else
		puts_(o, d);
	for (int i = 0; i < stars; i++)
		puts_(o, "*");
	return 0;
}

/* NAME, with an underscore after it when it is a D keyword */
static void
dname(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"abstract", "alias", "align", "asm", "assert", "auto", "body", "bool", "break",
		"byte", "case", "cast", "catch", "char", "class", "const", "continue", "dchar",
		"debug", "default", "delegate", "delete", "deprecated", "do", "double", "else",
		"enum", "export", "extern", "false", "final", "finally", "float", "for",
		"foreach", "function", "goto", "if", "immutable", "import", "in", "inout", "int",
		"interface", "invariant", "is", "lazy", "long", "macro", "mixin", "module", "new",
		"nothrow", "null", "out", "override", "package", "pragma", "private", "protected",
		"public", "pure", "real", "ref", "return", "scope", "shared", "short", "static",
		"struct", "super", "switch", "synchronized", "template", "this", "throw", "true",
		"try", "typeid", "typeof", "ubyte", "uint", "ulong", "union", "unittest",
		"ushort", "version", "void", "wchar", "while", "with",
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
	puts_(o, "(");
	for (size_t i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		if (dtype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, " ");
		dname(o, it->args[i].name);
	}
	puts_(o, ")");
	return 0;
}

int
bind_d(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/**\n"
	    " * ffi.d -- the raw layer of seatuya's D binding: the module seatuya.ffi.\n"
	    " * ", bind_made(), "\n"
	    " * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    " *\n"
	    " * Every call of libseatuya (seatuya(3)), extern(C), with the C types as D\n"
	    " * spells them: a string is const(char)* (toStringz), a handle a pointer\n"
	    " * to an opaque struct, an enum an int with its members as constants.\n"
	    " * Nothing is converted or freed for you: the idiomatic layer is the\n"
	    " * module seatuya.  Link with -lseatuya.\n"
	    " */\n"
	    "module seatuya.ffi;\n",
	    NULL);

	/* the callbacks first: the attributes below are not theirs to bear */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALLBACK)
			continue;
		if (strcmp(it->returns, "void") != 0)
			return fail(err, errlen, it->name, it->returns);
		putv(o, "\n/// ", it->summary ? it->summary : it->name, "\nalias ", it->name,
		    " = extern (C) void function", NULL);
		if (params(o, a, it, err, errlen) != 0)
			return -1;
		puts_(o, ";\n");
	}
	puts_(o, "\nextern (C) nothrow @nogc:\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		switch (it->kind) {
		case API_SECTION:
			putv(o, "\n// ---- ", it->title, " ----\n", NULL);
			break;
		case API_TYPEDEF:
			putv(o, "\n/// an opaque handle\nstruct ", it->name, ";\n", NULL);
			break;
		case API_CONST:
			putv(o, "\nenum int ", it->name, " = ", it->value, ";\n", NULL);
			break;
		case API_ENUM:
			putv(o, "\n// enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "enum int ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			break;
		case API_CALL:
			putv(o, "\n/// ", it->summary ? it->summary : it->name, "\n", NULL);
			if (it->deprecated)
				putv(o, "deprecated(\"", it->deprecated, "\")\n", NULL);
			if (dtype(o, a, it->returns) != 0)
				return fail(err, errlen, it->name, it->returns);
			putv(o, " ", it->name, NULL);
			if (params(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, ";\n");
			break;
		default:
			break;
		}
	}
	return 0;
}
