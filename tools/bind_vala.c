/*
 * bind_vala.c -- genapi's writer of the raw layer of the Vala binding,
 * bindings/vala/seatuya-raw.vapi (writer "vala"): the VAPI of
 * Seatuya.Raw, with every call as a function carrying its C name, the C
 * types as Vala spells them (const char * is string?, an unsigned char *
 * uint8*, uint16_t uint16, bool bool, an enum int), each handle an
 * opaque struct (Seatuya.Raw.DeviceT) passed by pointer, each callback a
 * delegate without a target, and every constant and enum member a
 * constant.  A name that is a Vala keyword gets an @ before it.  Nothing
 * is converted: the idiomatic layer, seatuya.vala, does that, by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "vala: %s: no conversion for \"%s\"", name, type);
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

/* the C type T as Vala spells it, into O; ARG is 1 for a parameter */
static int
vtype(struct out *o, const struct api *a, const char *t, int arg)
{
	char base[64];
	const char *s = t;
	int stars = 0, isconst = 0;
	size_t n;

	if (strncmp(s, "const ", 6) == 0) {
		s += 6;
		isconst = 1;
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

	if (known(a, base, API_TYPEDEF)) {
		if (stars < 1 || stars > 2)
			return -1;
		bind_camel(o, base);
		puts_(o, stars == 2 ? "**" : "*");
		return 0;
	}
	if (known(a, base, API_CALLBACK)) {
		if (stars)
			return -1;
		bind_camel(o, base);
		if (arg)
			puts_(o, "?");
		return 0;
	}
	if (strcmp(base, "char") == 0 && stars == 1 && isconst) {
		puts_(o, arg ? "string?" : "unowned string?");
		return 0;
	}
	if (strcmp(base, "char") == 0 && stars == 1) {
		puts_(o, "char*");
		return 0;
	}
	if (strcmp(base, "char") == 0 && stars == 2) {
		puts_(o, "char**");
		return 0;
	}
	if (strcmp(base, "unsigned char") == 0 && stars == 1) {
		puts_(o, "uint8*");
		return 0;
	}
	if (strcmp(base, "void") == 0 && stars == 0) {
		puts_(o, "void");
		return 0;
	}
	if (strcmp(base, "void") == 0 && stars == 1) {
		puts_(o, "void*");
		return 0;
	}
	if (strcmp(base, "int") == 0 || strcmp(base, "int32_t") == 0 || strncmp(base, "enum ", 5) == 0)
		puts_(o, "int");
	else if (strcmp(base, "uint16_t") == 0)
		puts_(o, "uint16");
	else if (strcmp(base, "intptr_t") == 0 && stars == 0)
		puts_(o, "ssize_t");
	else if (strcmp(base, "bool") == 0 && stars == 0)
		puts_(o, "bool");
	else if (strcmp(base, "double") == 0)
		puts_(o, "double");
	else
		return -1;
	for (int i = 0; i < stars; i++)
		puts_(o, "*");
	return 0;
}

/* NAME, with an @ before it when it is a Vala keyword */
static void
vname(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"abstract", "as", "base", "break", "case", "catch", "class", "const", "construct",
		"continue", "default", "delegate", "delete", "do", "dynamic", "else", "ensures",
		"enum", "errordomain", "extern", "false", "finally", "for", "foreach", "get",
		"global", "if", "in", "inline", "interface", "internal", "is", "lock", "namespace",
		"new", "null", "out", "override", "owned", "params", "private", "protected",
		"public", "ref", "requires", "return", "set", "signal", "sizeof", "static",
		"struct", "switch", "this", "throw", "throws", "true", "try", "typeof", "unowned",
		"using", "value", "var", "virtual", "void", "volatile", "weak", "while", "yield",
	};
	for (size_t i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(name, kw[i]) == 0) {
			puts_(o, "@");
			break;
		}
	puts_(o, name);
}

static int
params(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	for (size_t i = 0; i < it->nargs; i++) {
		puts_(o, i ? ", " : "");
		if (vtype(o, a, it->args[i].type, 1) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, " ");
		vname(o, it->args[i].name);
	}
	return 0;
}

/* the name without its tuya_ prefix */
static const char *
bare(const char *name)
{
	return strncmp(name, "tuya_", 5) == 0 ? name + 5 : name;
}

int
bind_vala(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "/* seatuya-raw.vapi -- the raw layer of seatuya's Vala binding: Seatuya.Raw.\n"
	    "   ", bind_made(), "\n"
	    "   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "   Every call of libseatuya (seatuya(3)), under its C name without the\n"
	    "   tuya_ prefix, with the C types as Vala spells them: a string is\n"
	    "   string?, a handle a pointer to an opaque struct, an enum an int with\n"
	    "   its members as constants.  Nothing is converted or freed for you:\n"
	    "   the idiomatic layer is Seatuya, in seatuya.vala.  Link with\n"
	    "   -lseatuya. */\n"
	    "\n"
	    "[CCode (cheader_filename = \"seatuya/seatuya.h\")]\n"
	    "namespace Seatuya.Raw {\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\t[CCode (cname = \"", it->name, "\")]\n\tpublic const int ", it->name, ";\n", NULL);
		else if (it->kind == API_ENUM)
			for (j = 0; j < it->nvalues; j++)
				putv(o, "\t[CCode (cname = \"", it->values[j].name, "\")]\n\tpublic const int ",
				    it->values[j].name, ";\n", NULL);
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		switch (it->kind) {
		case API_SECTION:
			putv(o, "\n\t/* ---- ", it->title, " ---- */\n", NULL);
			break;
		case API_TYPEDEF:
			puts_(o, "\n\t/* an opaque handle */\n\t[CCode (cname = \"");
			putv(o, it->name, "\", has_type_id = false)]\n\tpublic struct ", NULL);
			bind_camel(o, it->name);
			puts_(o, " {\n\t}\n");
			break;
		case API_CALLBACK:
			if (strcmp(it->returns, "void") != 0)
				return fail(err, errlen, it->name, it->returns);
			putv(o, "\n\t/* ", it->summary ? it->summary : it->name, " */\n\t[CCode (cname = \"",
			    it->name, "\", has_target = false)]\n\tpublic delegate void ", NULL);
			bind_camel(o, it->name);
			puts_(o, "(");
			if (params(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, ");\n");
			break;
		case API_CALL:
			putv(o, "\n\t/* ", it->summary ? it->summary : it->name, " */\n\t[CCode (cname = \"",
			    it->name, "\")]\n\tpublic ", NULL);
			if (vtype(o, a, it->returns, 0) != 0)
				return fail(err, errlen, it->name, it->returns);
			puts_(o, " ");
			vname(o, bare(it->name));
			puts_(o, "(");
			if (params(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, ");\n");
			break;
		default:
			break;
		}
	}
	puts_(o, "}\n");
	return 0;
}
