/*
 * bind_rust.c -- genapi's writer of the raw layer of the Rust binding,
 * bindings/rust/src/sys.rs (the crate's module seatuya::sys): every call
 * of the description as an extern "C" declaration with its exact C types,
 * the opaque handle types, the callback types, the enums as their C type
 * and constants, and the enums again as Rust enums (with from_i32) for the
 * safe layer, lib.rs, written by hand over it.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "bind.h"

/* the Rust type for the C type T into O; -1 when there is none */
static int
rtype(struct out *o, const struct api *a, const char *t)
{
	static const struct {
		const char *c, *rs;
	} map[] = {
		{ "int", "c_int" },
		{ "int32_t", "i32" },
		{ "uint16_t", "u16" },
		{ "intptr_t", "isize" },
		{ "double", "f64" },
		{ "bool", "bool" },
		{ "const char *", "*const c_char" },
		{ "const char **", "*mut *const c_char" },
		{ "char *", "*mut c_char" },
		{ "void *", "*mut c_void" },
		{ "unsigned char *", "*mut c_uchar" },
		{ "const unsigned char *", "*const c_uchar" },
		{ "const uint16_t *", "*const u16" },
	};
	size_t i, n;

	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0) {
			puts_(o, map[i].rs);
			return 0;
		}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (!it->name)
			continue;
		n = strlen(it->name);
		if (it->kind == API_TYPEDEF) {
			int cst = strncmp(t, "const ", 6) == 0;
			const char *s = cst ? t + 6 : t;
			if (strncmp(s, it->name, n) != 0)
				continue;
			if (strcmp(s + n, " *") == 0) {
				putv(o, cst ? "*const " : "*mut ", it->name, NULL);
				return 0;
			}
			if (!cst && strcmp(s + n, " **") == 0) {
				putv(o, "*mut *mut ", it->name, NULL);
				return 0;
			}
		} else if (it->kind == API_ENUM && strncmp(t, "enum ", 5) == 0
		    && strncmp(t + 5, it->name, n) == 0) {
			if (t[5 + n] == '\0') {
				puts_(o, it->name);
				return 0;
			}
			if (strcmp(t + 5 + n, " *") == 0) {
				putv(o, "*mut ", it->name, NULL);
				return 0;
			}
		} else if (it->kind == API_CALLBACK && strcmp(t, it->name) == 0) {
			puts_(o, it->name);
			return 0;
		}
	}
	return -1;
}

/* a Rust variant name: TUYA_CMD_AP_CONFIG less its prefix, ApConfig */
static void
variant(struct out *o, const char *name)
{
	int up = 1;
	for (; *name; name++) {
		if (*name == '_') {
			up = 1;
			continue;
		}
		char c = up ? (char)toupper((unsigned char)*name) : (char)tolower((unsigned char)*name);
		put(o, &c, 1);
		up = 0;
	}
}

/* NAME, safe as a Rust identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"as", "break", "const", "continue", "crate", "else", "enum", "extern",
		"false", "fn", "for", "if", "impl", "in", "let", "loop", "match", "mod",
		"move", "mut", "pub", "ref", "return", "self", "Self", "static",
		"struct", "super", "trait", "true", "type", "unsafe", "use", "where",
		"while", "async", "await", "dyn", "abstract", "become", "box", "do",
		"final", "macro", "override", "priv", "typeof", "unsized", "virtual",
		"yield", "try",
	};
	size_t i;
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			putv(o, "r#", name, NULL);
			return;
		}
	puts_(o, name);
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "rust: %s: no Rust type for \"%s\"", name, type);
	return -1;
}

static int
args(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		ident(o, it->args[i].name);
		puts_(o, ": ");
		if (rtype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
	}
	puts_(o, ")");
	if (strcmp(it->returns, "void") != 0) {
		puts_(o, " -> ");
		if (rtype(o, a, it->returns) != 0)
			return fail(err, errlen, it->name, it->returns);
	}
	return 0;
}

int
bind_rust(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// sys.rs -- the raw layer of seatuya's Rust binding: seatuya::sys.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// Every C call with its exact C types, as seatuya.h declares it; the\n"
	    "// safe layer is lib.rs.\n"
	    "#![allow(non_camel_case_types, non_upper_case_globals, dead_code)]\n"
	    "\n"
	    "use std::os::raw::{c_char, c_int, c_uchar, c_void};\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n/// struct ", it->strct, ", opaque\n#[repr(C)]\npub struct ",
			    it->name, " {\n    _private: [u8; 0],\n}\n", NULL);
		} else if (it->kind == API_CONST) {
			putv(o, "\npub const ", it->name, ": c_int = ", it->value, ";\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n/// enum ", it->name, "\npub type ", it->name, " = c_int;\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "pub const ", it->values[j].name, ": ", it->name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			putv(o, "\n/// enum ", it->name, ", as a Rust enum\n"
			    "#[repr(i32)]\n#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]\npub enum ",
			    NULL);
			bind_camel(o, it->name);
			puts_(o, " {\n");
			for (j = 0; j < it->nvalues; j++) {
				puts_(o, "    ");
				variant(o, it->values[j].name + cut);
				puts_(o, " = ");
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "}\n\nimpl ");
			bind_camel(o, it->name);
			puts_(o, " {\n    /// the member whose value is V, if any\n"
			    "    pub fn from_i32(v: i32) -> Option<Self> {\n        match v {\n");
			for (j = 0; j < it->nvalues; j++) {
				size_t k;
				int dup = 0;
				for (k = 0; k < j; k++)
					if (bind_enum_value(it, k) == bind_enum_value(it, j))
						dup = 1;
				if (dup)
					continue;
				puts_(o, "            ");
				putd(o, bind_enum_value(it, j));
				puts_(o, " => Some(Self::");
				variant(o, it->values[j].name + cut);
				puts_(o, "),\n");
			}
			puts_(o, "            _ => None,\n        }\n    }\n}\n");
		} else if (it->kind == API_CALLBACK) {
			putv(o, "\n/// ", it->summary ? it->summary : it->name,
			    "\npub type ", it->name, " = Option<unsafe extern \"C\" fn(", NULL);
			if (args(o, a, it, err, errlen) != 0)
				return -1;
			puts_(o, ">;\n");
		}
	}

	puts_(o, "\n#[link(name = \"seatuya\")]\nextern \"C\" {\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION) {
			putv(o, "\n    // ---- ", it->title, " ----\n", NULL);
			continue;
		}
		if (it->kind != API_CALL)
			continue;
		putv(o, "\n    /// ", it->summary ? it->summary : it->name, NULL);
		if (it->deprecated)
			putv(o, "\n    #[deprecated(note = \"", it->deprecated, "\")]", NULL);
		putv(o, "\n    pub fn ", it->name, "(", NULL);
		if (args(o, a, it, err, errlen) != 0)
			return -1;
		puts_(o, ";\n");
	}
	puts_(o, "}\n");
	return 0;
}
