/*
 * bind_pascal.c -- genapi's writer of the raw layer of the Free Pascal
 * binding, bindings/pascal/seatuya_ffi.pas (writer "pascal"): the unit
 * seatuya_ffi, with every call declared cdecl; external, the C types as
 * Pascal spells them (const char * is PChar, unsigned char * PByte,
 * uint16_t UInt16, bool Boolean, an enum cint), each handle a pointer to
 * an opaque record (Ptuya_device_t), each callback a procedural type,
 * and every constant and enum member a constant.  An argument whose C
 * name is a Pascal reserved word gets a trailing underscore (out_).
 * Nothing is converted: the idiomatic layer, seatuya.pas, does that, by
 * hand.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "pascal: %s: no conversion for \"%s\"", name, type);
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

/* the C type T as Pascal spells it, into O */
static int
ptype(struct out *o, const struct api *a, const char *t)
{
	char base[64];
	const char *s = t;
	int stars = 0;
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

	if (known(a, base, API_TYPEDEF)) {
		if (stars < 1 || stars > 2)
			return -1;
		puts_(o, stars == 2 ? "PPtuya_" : "Ptuya_");
		puts_(o, strncmp(base, "tuya_", 5) == 0 ? base + 5 : base);
		return 0;
	}
	if (known(a, base, API_CALLBACK)) {
		if (stars)
			return -1;
		puts_(o, base);
		return 0;
	}
	if (strcmp(base, "int") == 0 || strcmp(base, "int32_t") == 0 || strncmp(base, "enum ", 5) == 0)
		puts_(o, stars == 0 ? "cint" : stars == 1 ? "Pcint" : "PPcint");
	else if (strcmp(base, "uint16_t") == 0)
		puts_(o, stars == 0 ? "UInt16" : stars == 1 ? "PWord" : "PPWord");
	else if (strcmp(base, "intptr_t") == 0 && stars == 0)
		puts_(o, "PtrInt");
	else if (strcmp(base, "bool") == 0 && stars == 0)
		puts_(o, "Boolean");
	else if (strcmp(base, "double") == 0 && stars < 2)
		puts_(o, stars == 0 ? "Double" : "PDouble");
	else if (strcmp(base, "char") == 0 && stars == 1)
		puts_(o, "PChar");
	else if (strcmp(base, "char") == 0 && stars == 2)
		puts_(o, "PPChar");
	else if (strcmp(base, "unsigned char") == 0 && stars == 1)
		puts_(o, "PByte");
	else if (strcmp(base, "void") == 0 && stars == 1)
		puts_(o, "Pointer");
	else
		return -1;
	return 0;
}

/* NAME, with an underscore after it when it is a Pascal reserved word (or
   a name Pascal's case-blind rules would read as one) */
static void
pname(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"and", "array", "as", "asm", "begin", "case", "class", "const", "constructor",
		"destructor", "dispinterface", "div", "do", "downto", "else", "end", "except",
		"exports", "file", "finalization", "finally", "for", "function", "goto", "if",
		"implementation", "in", "inherited", "initialization", "inline", "interface",
		"is", "label", "library", "mod", "nil", "not", "object", "of", "on", "operator",
		"or", "out", "packed", "procedure", "program", "property", "raise", "record",
		"repeat", "resourcestring", "self", "set", "shl", "shr", "string", "then",
		"threadvar", "to", "try", "type", "unit", "until", "uses", "var", "while",
		"with", "xor",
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
	if (it->nargs == 0)
		return 0;
	puts_(o, "(");
	for (size_t i = 0; i < it->nargs; i++) {
		puts_(o, i ? "; " : "");
		pname(o, it->args[i].name);
		puts_(o, ": ");
		if (ptype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
	}
	puts_(o, ")");
	return 0;
}

int
bind_pascal(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "{ seatuya_ffi.pas -- the raw layer of seatuya's Free Pascal binding: the\n"
	    "  unit seatuya_ffi.\n"
	    "  ", bind_made(), "\n"
	    "  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "  Every call of libseatuya (seatuya(3)), cdecl and external, with the C\n"
	    "  types as Pascal spells them: a string is PChar, a handle a pointer to\n"
	    "  an opaque record, an enum a cint with its members as constants.\n"
	    "  Nothing is converted or freed for you: the idiomatic layer is the unit\n"
	    "  seatuya.  Link with -lseatuya. }\n"
	    "unit seatuya_ffi;\n"
	    "\n"
	    "{$mode objfpc}{$H+}\n"
	    "{$linklib seatuya}\n"
	    "\n"
	    "interface\n"
	    "\n"
	    "uses ctypes;\n"
	    "\n"
	    "const\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "  ", it->name, " = ", it->value, ";\n", NULL);
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
	}
	puts_(o, "\ntype\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			const char *b = strncmp(it->name, "tuya_", 5) == 0 ? it->name + 5 : it->name;
			putv(o, "  { an opaque handle }\n  ", it->name, " = record end;\n"
			    "  Ptuya_", b, " = ^", it->name, ";\n  PPtuya_", b, " = ^Ptuya_", b, ";\n\n", NULL);
		} else if (it->kind == API_CALLBACK) {
			if (strcmp(it->returns, "void") != 0)
				return fail(err, errlen, it->name, it->returns);
			putv(o, "  { ", it->summary ? it->summary : it->name, " }\n  ", it->name,
			    " = procedure", NULL);
			if (params(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, "; cdecl;\n\n");
		}
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		int isproc = it->kind == API_CALL && strcmp(it->returns, "void") == 0;
		if (it->kind == API_SECTION) {
			putv(o, "{ ---- ", it->title, " ---- }\n\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "{ ", it->summary ? it->summary : it->name, " }\n",
		    isproc ? "procedure " : "function ", it->name, NULL);
		if (params(o, a, it, err, errlen) != 0)
			return -1;
		if (!isproc) {
			puts_(o, ": ");
			if (ptype(o, a, it->returns) != 0)
				return fail(err, errlen, it->name, it->returns);
		}
		putv(o, "; cdecl; external name '", it->name, "';\n\n", NULL);
	}
	puts_(o, "implementation\n\nend.\n");
	return 0;
}
