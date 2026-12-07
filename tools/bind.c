/*
 * bind.c -- what genapi's binding writers share.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "bind.h"

static const struct {
	const char *lang;
	bind_fn fn;
} writers[] = {
	{ "python", bind_python },
	{ "cpp", bind_cpp },
	{ "rust", bind_rust },
	{ "rustchecked", bind_rust_checked },
	{ "ruby", bind_ruby },
	{ "js", bind_js },
	{ "ts", bind_ts },
	{ "java", bind_java },
	{ "csharp", bind_csharp },
	{ "go", bind_go },
	{ "gocb", bind_gocb },
	{ "php", bind_php },
	{ "swift", bind_swift },
	{ "swiftshim", bind_swiftshim },
	{ "lua", bind_lua },
	{ "perl", bind_perl },
	{ "r", bind_r },
	{ "rc", bind_rc },
	{ "dart", bind_dart },
	{ "ada", bind_ada },
	{ "adabody", bind_adabody },
	{ "haskell", bind_haskell },
	{ "ocaml", bind_ocaml },
	{ "ocamlc", bind_ocamlc },
	{ "tcl", bind_tcl },
	{ "guile", bind_guile },
	{ "fortran", bind_fortran },
	{ "d", bind_d },
	{ "cl", bind_cl },
	{ "erlnif", bind_erlnif },
	{ "erlang", bind_erlang },
	{ "erlhrl", bind_erlhrl },
	{ "crystal", bind_crystal },
	{ "pascal", bind_pascal },
	{ "vala", bind_vala },
	{ "racket", bind_racket },
	{ "racketchecked", bind_racket_checked },
};

bind_fn
bind_find(const char *lang)
{
	size_t i;
	for (i = 0; i < sizeof writers / sizeof *writers; i++)
		if (strcmp(writers[i].lang, lang) == 0)
			return writers[i].fn;
	return NULL;
}

const char *
bind_languages(void)
{
	return "python, cpp, rust, rustchecked, ruby, js, ts, java, csharp, go, gocb, php, swift, swiftshim, lua, perl, r, rc, dart, ada, adabody, haskell, ocaml, ocamlc, tcl, guile, fortran, d, cl, erlnif, erlang, erlhrl, crystal, pascal, vala, racket, racketchecked";
}

const char *
bind_role(const struct api_arg *arg)
{
	return arg->role ? arg->role : "in";
}

int
bind_is(const struct api_arg *arg, const char *role)
{
	return strcmp(bind_role(arg), role) == 0;
}

long
bind_enum_value(const struct api_item *e, size_t i)
{
	size_t j = i + 1, k;
	while (j > 0 && !e->values[j - 1].value)
		j--;
	/* j - 1 is the last member at or before i with a value, if any */
	if (j == 0)
		return (long)i;
	k = j - 1;
	return strtol(e->values[k].value, NULL, 10) + (long)(i - k);
}

size_t
bind_enum_prefix(const struct api_item *e)
{
	size_t n, i, j, cut = 0;

	if (e->nvalues == 0)
		return 0;
	n = strlen(e->values[0].name);
	for (i = 1; i < e->nvalues; i++) {
		const char *s = e->values[i].name;
		for (j = 0; j < n && s[j] == e->values[0].name[j]; j++)
			;
		n = j;
	}
	for (j = 0; j < n; j++)
		if (e->values[0].name[j] == '_')
			cut = j + 1;
	/* a member must keep something, and not start with a digit */
	for (i = 0; i < e->nvalues; i++) {
		const char *rest = e->values[i].name + cut;
		while (cut > 0 && (!*rest || isdigit((unsigned char)*rest))) {
			size_t c = cut - 1;
			while (c > 0 && e->values[0].name[c - 1] != '_')
				c--;
			cut = c;
			rest = e->values[i].name + cut;
		}
	}
	return cut;
}

void
bind_camel(struct out *o, const char *name)
{
	int up = 1;
	if (strncmp(name, "tuya_", 5) == 0)
		name += 5;
	for (; *name; name++) {
		if (*name == '_') {
			up = 1;
			continue;
		}
		char c = up ? (char)toupper((unsigned char)*name) : *name;
		put(o, &c, 1);
		up = 0;
	}
}

const char *
bind_made(void)
{
	return "Made by tools/genapi from api/seatuya.api (make api): do not edit.";
}

int
bind_has_caller(const struct api *a)
{
	for (size_t i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL
		    && a->items[i].result == API_RESULT_CALLER)
			return 1;
	return 0;
}

int
bind_has_role(const struct api *a, const char *role)
{
	for (size_t i = 0; i < a->nitems; i++)
		for (size_t j = 0; a->items[i].kind == API_CALL
		    && j < a->items[i].nargs; j++)
			if (bind_is(&a->items[i].args[j], role))
				return 1;
	return 0;
}

int
bind_has_type(const struct api *a, const char *type)
{
	for (size_t i = 0; i < a->nitems; i++)
		for (size_t j = 0; a->items[i].kind == API_CALL
		    && j < a->items[i].nargs; j++)
			if (strcmp(a->items[i].args[j].type, type) == 0)
				return 1;
	return 0;
}
