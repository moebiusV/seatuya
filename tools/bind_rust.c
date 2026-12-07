/*
 * bind_rust.c -- genapi's writer of the raw layer of the Rust binding,
 * bindings/rust/src/sys.rs (the crate's module seatuya::sys): every call
 * of the description as an extern "C" declaration with its exact C types,
 * the opaque handle types, the callback types, the enums as their C type
 * and constants, and the enums again as Rust enums (with from_i32) for the
 * safe layer, lib.rs, written by hand over it; and bind_rust_checked, the
 * checked layer, bindings/rust/src/checked.rs, a safe function for every call,
 * made from the description's roles and results.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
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

/* ------------------------------------------------------------------ */
/*  The checked layer, bindings/rust/src/checked.rs                    */
/* ------------------------------------------------------------------ */

/* the typedef T points to with STARS stars ("const tuya_device_t *", 1), or NULL */
static const struct api_item *
handle_for(const struct api *a, const char *t, int stars)
{
	size_t i, n;

	if (strncmp(t, "const ", 6) == 0)
		t += 6;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(t, it->name, n) == 0 && strcmp(t + n, stars == 1 ? " *" : " **") == 0)
			return it;
	}
	return NULL;
}

/* the callback T names, or NULL */
static const struct api_item *
callback_for(const struct api *a, const char *t)
{
	size_t i;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the enum T names ("enum tuya_protocol"), or NULL; STARS 0 or 1 */
static const struct api_item *
enum_for(const struct api *a, const char *t, int stars)
{
	size_t i, n;

	if (strncmp(t, "enum ", 5) != 0)
		return NULL;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_ENUM)
			continue;
		n = strlen(it->name);
		if (strncmp(t + 5, it->name, n) == 0 && strcmp(t + 5 + n, stars ? " *" : "") == 0)
			return it;
	}
	return NULL;
}

/* the name of the typedef without its tuya_ and _t: tuya_device_t, "device" */
static void
base_name(struct out *o, const char *name)
{
	size_t n;

	if (strncmp(name, "tuya_", 5) == 0)
		name += 5;
	n = strlen(name);
	if (n > 2 && strcmp(name + n - 2, "_t") == 0)
		n -= 2;
	put(o, name, n);
}

/* DeviceHandle for tuya_device_t */
static void
handle_type(struct out *o, const struct api_item *h)
{
	struct out b = { 0 };
	char *s;

	base_name(&b, h->name);
	put(&b, "", 1);
	s = b.s;
	bind_camel(o, s);
	puts_(o, "Handle");
	free(b.s);
}

/* a call's Rust name for the handle H, or alone when H is NULL: tuya_ and
   the handle's own word dropped, tuya_conf_get on a conf, get */
static void
call_name(struct out *o, const struct api_item *it, const struct api_item *h)
{
	const char *n = it->name;

	if (strncmp(n, "tuya_", 5) == 0)
		n += 5;
	if (h) {
		struct out b = { 0 };
		base_name(&b, h->name);
		put(&b, "_", 1);
		if (strncmp(n, b.s, b.len) == 0)
			n += b.len;
		free(b.s);
	}
	puts_(o, n);
}

/* 1 when the call is one a handle's Drop makes */
static int
is_free(const struct api *a, const struct api_item *it)
{
	size_t i;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && a->items[i].free_fn
		    && strcmp(a->items[i].free_fn, it->name) == 0)
			return 1;
	return 0;
}

/* the Rust type of a plain C type T (int, enums, bool ...), into O; -1 when none */
static int
plain_type(struct out *o, const struct api *a, const char *t)
{
	static const struct {
		const char *c, *rs;
	} map[] = {
		{ "int", "i32" }, { "int32_t", "i32" }, { "uint16_t", "u16" },
		{ "intptr_t", "isize" }, { "double", "f64" }, { "bool", "bool" },
	};
	const struct api_item *e;
	size_t i;

	for (i = 0; i < sizeof map / sizeof *map; i++)
		if (strcmp(map[i].c, t) == 0) {
			puts_(o, map[i].rs);
			return 0;
		}
	if ((e = enum_for(a, t, 0)) != NULL) {
		bind_camel(o, e->name);
		return 0;
	}
	return -1;
}

/* the callbacks' closure types: pub type TraceFn = Box<dyn FnMut(i32, &[u8])> */
static int
closure_types(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j, shown;

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		if (cb->kind != API_CALLBACK)
			continue;
		puts_(o, "\n/// ");
		puts_(o, cb->summary ? cb->summary : cb->name);
		puts_(o, "\npub type ");
		bind_camel(o, cb->name);
		puts_(o, " = Box<dyn FnMut(");
		for (j = 0, shown = 0; j < cb->nargs; j++) {
			const struct api_arg *ar = &cb->args[j];
			if (bind_is(ar, "ctx") || bind_is(ar, "len"))
				continue;
			if (shown++)
				puts_(o, ", ");
			if (bind_is(ar, "bytes"))
				puts_(o, "&[u8]");
			else if (plain_type(o, a, ar->type) != 0)
				return fail(err, errlen, cb->name, ar->type);
		}
		puts_(o, ")>;\n");
	}
	return 0;
}

/* the trampoline of a callback: C calls it, it calls the closure in ctx */
static int
trampoline(struct out *o, const struct api *a, const struct api_item *cb, char *err, size_t errlen)
{
	size_t j;
	int bytes = 0;

	puts_(o, "\nunsafe extern \"C\" fn tramp_");
	puts_(o, cb->name + (strncmp(cb->name, "tuya_", 5) == 0 ? 5 : 0));
	puts_(o, "(");
	for (j = 0; j < cb->nargs; j++) {
		if (j)
			puts_(o, ", ");
		ident(o, cb->args[j].name);
		puts_(o, ": ");
		if (rtype(o, a, cb->args[j].type) != 0)
			return fail(err, errlen, cb->name, cb->args[j].type);
		if (bind_is(&cb->args[j], "bytes"))
			bytes = 1;
	}
	puts_(o, ") {\n");
	for (j = 0; j < cb->nargs; j++)
		if (bind_is(&cb->args[j], "ctx")) {
			puts_(o, "    if ");
			ident(o, cb->args[j].name);
			puts_(o, ".is_null() { return; }\n    let f = &mut *(");
			ident(o, cb->args[j].name);
			puts_(o, " as *mut ");
			bind_camel(o, cb->name);
			puts_(o, ");\n");
		}
	if (bytes)
		for (j = 0; j + 1 < cb->nargs; j++)
			if (bind_is(&cb->args[j], "bytes")) {
				puts_(o, "    let ");
				ident(o, cb->args[j].name);
				puts_(o, " = if ");
				ident(o, cb->args[j].name);
				puts_(o, ".is_null() || ");
				ident(o, cb->args[j + 1].name);
				puts_(o, " < 0 { &[][..] } else { std::slice::from_raw_parts(");
				ident(o, cb->args[j].name);
				puts_(o, ", ");
				ident(o, cb->args[j + 1].name);
				puts_(o, " as usize) };\n");
			}
	puts_(o, "    // a panic must not unwind into C: it ends this call, nothing more\n"
	    "    let _ = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(");
	{
		int first = 1;
		for (j = 0; j < cb->nargs; j++) {
			if (bind_is(&cb->args[j], "ctx") || bind_is(&cb->args[j], "len"))
				continue;
			if (!first)
				puts_(o, ", ");
			first = 0;
			ident(o, cb->args[j].name);
		}
	}
	puts_(o, ")));\n}\n");
	return 0;
}

/* one call as a method, a constructor or a function of the module */
static int
checked_call(struct out *o, const struct api *a, const struct api_item *it,
    const struct api_item *h, int ctor, char *err, size_t errlen)
{
	const struct api_item *cb = NULL;
	const char *indent = h ? "    " : "";
	size_t i, nout = 0, shown, first = h && !ctor ? 1 : 0;
	int status = it->result == API_RESULT_STATUS || it->result == API_RESULT_COUNT;
	int closure = 0, nparams = 0, fallible = 0, vfall = 0;

	/* a callback with its ctx: the call stores a closure */
	for (i = first; i < it->nargs; i++)
		if (callback_for(a, it->args[i].type) != NULL) {
			cb = callback_for(a, it->args[i].type);
			closure = 1;
		}
	if (closure && !(h && !ctor && it->result == API_RESULT_NONE))
		return fail(err, errlen, it->name, "a callback outside a method with no result");

	putv(o, "\n", indent, "/// ", it->summary ? it->summary : it->name, "\n", NULL);
	putv(o, indent, "pub fn ", NULL);
	call_name(o, it, h);
	puts_(o, "(");
	if (h && !ctor)
		puts_(o, closure ? "&mut self" : "&self");
	nparams = h && !ctor;
	for (i = first; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *r = bind_role(ar);
		if (strcmp(r, "out") == 0 || strcmp(r, "len") == 0 || strcmp(r, "cap") == 0
		    || strcmp(r, "count") == 0 || strcmp(r, "ctx") == 0)
			continue;
		if (nparams++)
			puts_(o, ", ");
		if (closure && callback_for(a, ar->type)) {
			puts_(o, "f: Option<");
			bind_camel(o, ar->type);
			puts_(o, ">");
			continue;
		}
		ident(o, ar->name);
		puts_(o, ": ");
		if (strcmp(r, "bytes") == 0 || strcmp(r, "array") == 0)
			puts_(o, strcmp(r, "bytes") == 0 ? "&[u8]" : "&[u16]");
		else if (strcmp(r, "buffer") == 0)
			puts_(o, "&mut [u8]");
		else if (handle_for(a, ar->type, 1)) {
			/* a handle that is not the receiver: borrowed for the call */
			puts_(o, "&");
			handle_type(o, handle_for(a, ar->type, 1));
		} else if (strcmp(ar->type, "const char *") == 0)
			puts_(o, ar->optional ? "Option<&str>" : "&str");
		else if (plain_type(o, a, ar->type) != 0)
			return fail(err, errlen, it->name, ar->type);
	}
	puts_(o, ")");

	/* the result type */
	for (i = first; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out"))
			nout++;
	/* a call with no result that takes a string or a slice can still be refused:
	   a NUL in the string, a slice too long for an int */
	for (i = first; i < it->nargs; i++) {
		const char *r = bind_role(&it->args[i]);
		if (strcmp(it->args[i].type, "const char *") == 0 || strcmp(r, "bytes") == 0
		    || strcmp(r, "array") == 0 || strcmp(r, "buffer") == 0)
			fallible = 1;
	}
	if (closure)
		fallible = 0;
	/* a plain value (an int or a double) from a call that takes a string:
	   the string can still be refused, so the value comes as a Status */
	vfall = fallible && it->result == API_RESULT_VALUE && nout == 0
	    && strcmp(it->returns, "bool") != 0 && !enum_for(a, it->returns, 0);
	if (it->result != API_RESULT_NONE)
		fallible = 0;
	if (fallible)
		puts_(o, " -> Status<()>");
	else
		puts_(o, " -> ");
	if (vfall) {
		puts_(o, "Status<");
		if (plain_type(o, a, it->returns) != 0)
			return fail(err, errlen, it->name, it->returns);
		puts_(o, ">");
	} else if (fallible) {
		/* the type is written */
	} else if (ctor) {
		puts_(o, "Opened<Self>");
	} else if (status) {
		puts_(o, "Status<");
		if (nout > 1)
			puts_(o, "(");
		for (i = first, shown = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const struct api_item *e;
			if (!bind_is(ar, "out"))
				continue;
			if (shown++)
				puts_(o, ", ");
			if (strcmp(ar->type, "const char **") == 0)
				puts_(o, "String");
			else if ((e = enum_for(a, ar->type, 1)) != NULL)
				bind_camel(o, e->name);
			else if (strcmp(ar->type, "int *") == 0)
				puts_(o, "i32");
			else
				return fail(err, errlen, it->name, ar->type);
		}
		if (nout > 1)
			puts_(o, ")");
		if (nout == 0)
			puts_(o, it->result == API_RESULT_COUNT ? "usize" : "()");
		puts_(o, ">");
	} else if (nout > 0 && it->result == API_RESULT_VALUE) {
		/* an int that is a value, and what the call also wrote: both returned */
		puts_(o, "(");
		if (plain_type(o, a, it->returns) != 0)
			return fail(err, errlen, it->name, it->returns);
		for (i = first; i < it->nargs; i++) {
			if (!bind_is(&it->args[i], "out"))
				continue;
			if (strcmp(it->args[i].type, "const char **") == 0)
				puts_(o, ", String");
			else if (strcmp(it->args[i].type, "int *") == 0)
				puts_(o, ", i32");
			else
				return fail(err, errlen, it->name, it->args[i].type);
		}
		puts_(o, ")");
	} else if (it->result == API_RESULT_NONE) {
		puts_(o, "()");
	} else if (it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE) {
		puts_(o, "String");
	} else if (strcmp(it->returns, "bool") == 0) {
		puts_(o, "bool");
	} else if (enum_for(a, it->returns, 0)) {
		puts_(o, "Option<");
		bind_camel(o, enum_for(a, it->returns, 0)->name);
		puts_(o, ">");
	} else if (it->result == API_RESULT_VALUE) {
		if (plain_type(o, a, it->returns) != 0)
			return fail(err, errlen, it->name, it->returns);
	} else
		return fail(err, errlen, it->name, "a result the checked layer does not carry");
	puts_(o, " {\n");

	/* before the call: strings to C, lengths, places for the outputs */
	for (i = first; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *r = bind_role(ar);
		if (strcmp(r, "out") == 0) {
			putv(o, indent, "    let mut o_", ar->name, ": ", NULL);
			if (strcmp(ar->type, "const char **") == 0)
				puts_(o, "*const c_char = ptr::null();\n");
			else if (handle_for(a, ar->type, 2))
				putv(o, "*mut sys::", handle_for(a, ar->type, 2)->name, " = ptr::null_mut();\n", NULL);
			else if (enum_for(a, ar->type, 1))
				putv(o, "sys::", enum_for(a, ar->type, 1)->name, " = 0;\n", NULL);
			else
				puts_(o, "c_int = 0;\n");
		} else if (strcmp(r, "bytes") == 0 || strcmp(r, "array") == 0 || strcmp(r, "buffer") == 0) {
			putv(o, indent, "    let n_", ar->name, " = clen(", NULL);
			ident(o, ar->name);
			puts_(o, ".len())");
			puts_(o, ctor ? ".map_err(|e| (e, None))?;\n" : "?;\n");
		} else if (strcmp(ar->type, "const char *") == 0 && !closure) {
			putv(o, indent, "    let c_", ar->name, " = ", NULL);
			if (ar->optional) {
				ident(o, ar->name);
				puts_(o, ".map(cstr).transpose()");
			} else {
				puts_(o, "cstr(");
				ident(o, ar->name);
				puts_(o, ")");
			}
			puts_(o, ctor ? ".map_err(|e| (e, None))?;\n" : "?;\n");
		}
	}

	/* the call */
	{
		struct out call = { 0 };
		int firstarg = 1;

		putv(&call, "sys::", it->name, "(", NULL);
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const char *r = bind_role(ar);
			if (!firstarg)
				puts_(&call, ", ");
			firstarg = 0;
			if (i == 0 && h && !ctor) {
				puts_(&call, "self.p.as_ptr()");
			} else if (closure && callback_for(a, ar->type)) {
				puts_(&call, "Some(tramp_");
				puts_(&call, ar->type + (strncmp(ar->type, "tuya_", 5) == 0 ? 5 : 0));
				puts_(&call, ")");
			} else if (strcmp(r, "ctx") == 0) {
				puts_(&call, "ctx");
			} else if (strcmp(r, "out") == 0) {
				putv(&call, "&mut o_", ar->name, NULL);
			} else if (strcmp(r, "bytes") == 0 || strcmp(r, "array") == 0) {
				ident(&call, ar->name);
				puts_(&call, ".as_ptr()");
			} else if (strcmp(r, "buffer") == 0) {
				ident(&call, ar->name);
				puts_(&call, ".as_mut_ptr()");
			} else if (strcmp(r, "len") == 0 || strcmp(r, "cap") == 0 || strcmp(r, "count") == 0) {
				putv(&call, "n_", it->args[i - 1].name, NULL);
			} else if (strcmp(ar->type, "const char *") == 0) {
				if (ar->optional)
					putv(&call, "c_", ar->name, ".as_ref().map_or(ptr::null(), |c| c.as_ptr())", NULL);
				else
					putv(&call, "c_", ar->name, ".as_ptr()", NULL);
			} else if (enum_for(a, ar->type, 0)) {
				ident(&call, ar->name);
				puts_(&call, " as c_int");
			} else if (handle_for(a, ar->type, 1)) {
				ident(&call, ar->name);
				puts_(&call, ".p.as_ptr()");
			} else {
				ident(&call, ar->name);
			}
		}
		puts_(&call, ")");
		put(&call, "", 1);

		if (closure) {
			putv(o, "        match f {\n"
			    "            Some(f) => {\n"
			    "                let mut b: Box<", NULL);
			bind_camel(o, cb->name);
			puts_(o, "> = Box::new(f);\n                let ctx = &mut *b as *mut ");
			bind_camel(o, cb->name);
			puts_(o, " as *mut c_void;\n                unsafe { ");
			puts_(o, call.s);
			puts_(o, " };\n                self.keep_");
			call_name(o, it, h);
			puts_(o, " = Some(b);\n            }\n            None => {\n                let ctx: *mut c_void = ptr::null_mut();\n"
			    "                unsafe { ");
			/* the call again with no callback */
			{
				struct out c2 = { 0 };
				char *p = strstr(call.s, "Some(tramp_");
				size_t pre = (size_t)(p - call.s);
				char *end = strchr(p, ')');
				put(&c2, call.s, pre);
				puts_(&c2, "None");
				puts_(&c2, end + 1);
				put(&c2, "", 1);
				puts_(o, c2.s);
				free(c2.s);
			}
			puts_(o, " };\n                self.keep_");
			call_name(o, it, h);
			puts_(o, " = None;\n            }\n        }\n    }\n");
			free(call.s);
			return 0;
		}

		if (ctor) {
			const struct api_arg *oa = NULL;
			for (i = 0; i < it->nargs; i++)
				if (bind_is(&it->args[i], "out"))
					oa = &it->args[i];
			putv(o, "        let rc = unsafe { ", call.s, " };\n", NULL);
			putv(o, "        let h = NonNull::new(o_", oa->name, ").map(|p| ", NULL);
			handle_type(o, h);
			puts_(o, "::from_raw(p));\n");
			putv(o, "        match (check(rc, \"", NULL);
			call_name(o, it, h);
			puts_(o, "\"), h) {\n"
			    "            (Ok(_), Some(h)) => Ok(h),\n"
			    "            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, \"");
			call_name(o, it, h);
			puts_(o, "\"), None)),\n            (Err(e), h) => Err((e, h)),\n        }\n    }\n");
		} else if (status) {
			putv(o, "        let ", nout == 0 && it->result == API_RESULT_COUNT ? "n" : "_", " = check(unsafe { ", call.s, " }, \"", NULL);
			call_name(o, it, h);
			puts_(o, "\")?;\n        Ok(");
			if (nout > 1)
				puts_(o, "(");
			{
				size_t shown = 0;
				for (i = first; i < it->nargs; i++) {
					const struct api_arg *ar = &it->args[i];
					const struct api_item *e;
					if (!bind_is(ar, "out"))
						continue;
					if (shown++)
						puts_(o, ", ");
					if (strcmp(ar->type, "const char **") == 0)
						putv(o, "copy(o_", ar->name, ")", NULL);
					else if ((e = enum_for(a, ar->type, 1)) != NULL) {
						bind_camel(o, e->name);
						putv(o, "::from_i32(o_", ar->name, ").ok_or_else(|| StatusError::new(sys::TUYA_ERR_INVAL, \"", NULL);
						call_name(o, it, h);
						puts_(o, "\"))?");
					} else
						putv(o, "o_", ar->name, NULL);
				}
			}
			if (nout > 1)
				puts_(o, ")");
			if (nout == 0)
				puts_(o, it->result == API_RESULT_COUNT ? "n as usize" : "()");
			puts_(o, ")\n    }\n");
		} else if (nout > 0 && it->result == API_RESULT_VALUE) {
			putv(o, "        let v = unsafe { ", call.s, " };\n        (v", NULL);
			for (i = first; i < it->nargs; i++) {
				if (!bind_is(&it->args[i], "out"))
					continue;
				if (strcmp(it->args[i].type, "const char **") == 0)
					putv(o, ", copy(o_", it->args[i].name, ")", NULL);
				else
					putv(o, ", o_", it->args[i].name, NULL);
			}
			puts_(o, ")\n    }\n");
		} else if (vfall) {
			putv(o, "        Ok(unsafe { ", call.s, " })\n    }\n", NULL);
		} else if (it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE) {
			putv(o, "        copy(unsafe { ", call.s, " })\n    }\n", NULL);
		} else if (enum_for(a, it->returns, 0)) {
			puts_(o, "        ");
			bind_camel(o, enum_for(a, it->returns, 0)->name);
			putv(o, "::from_i32(unsafe { ", call.s, " })\n    }\n", NULL);
		} else if (fallible) {
			putv(o, "        unsafe { ", call.s, " };\n        Ok(())\n    }\n", NULL);
		} else {
			putv(o, "        unsafe { ", call.s, " }\n    }\n", NULL);
		}
		free(call.s);
	}
	return 0;
}

int
bind_rust_checked(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j, k;

	putv(o,
	    "// checked.rs -- the checked layer of seatuya's Rust binding: seatuya::checked.\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "//\n"
	    "// Every call of the description as a safe function: strings are &str and\n"
	    "// are copied to C strings (a NUL byte is TUYA_ERR_INVAL), buffers and\n"
	    "// arrays are slices whose lengths are the call's, outputs are returned,\n"
	    "// a status below zero is an Err, a string the library hands out is\n"
	    "// copied before the next call can change it, and a handle is freed when\n"
	    "// it is dropped.  No unsafe is left to the caller.  lib.rs is the\n"
	    "// ergonomic layer over this one; seatuya::sys is the raw layer.\n"
	    "#![allow(dead_code)]\n"
	    "\n"
	    "use std::ffi::{CStr, CString};\n"
	    "use std::fmt;\n"
	    "use std::os::raw::{c_char, c_int, c_uchar, c_void};\n"
	    "use std::ptr::{self, NonNull};\n"
	    "\n"
	    "use crate::sys;\n"
	    "pub use crate::sys::{Command, Protocol, SessionState, SocketState, ValueType};\n"
	    "\n"
	    "/// A call failed: code() is its status, a negative TUYA_ERR_*.\n"
	    "#[derive(Debug, Clone, PartialEq, Eq)]\n"
	    "pub struct StatusError {\n"
	    "    code: i32,\n"
	    "    what: String,\n"
	    "}\n"
	    "\n"
	    "impl StatusError {\n"
	    "    pub fn new(code: i32, what: &str) -> Self { StatusError { code, what: what.into() } }\n"
	    "    pub fn code(&self) -> i32 { self.code }\n"
	    "    pub fn err(&self) -> Option<sys::Err> { sys::Err::from_i32(self.code) }\n"
	    "}\n"
	    "\n"
	    "impl fmt::Display for StatusError {\n"
	    "    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {\n"
	    "        let msg = errstr(self.code);\n"
	    "        if self.what.is_empty() { write!(f, \"{}\", msg) } else { write!(f, \"{}: {}\", self.what, msg) }\n"
	    "    }\n"
	    "}\n"
	    "\n"
	    "impl std::error::Error for StatusError {}\n"
	    "\n"
	    "pub type Status<T> = std::result::Result<T, StatusError>;\n"
	    "\n"
	    "/// What a call that makes a handle gives: the handle, or why not and the\n"
	    "/// handle it left, if any (a configuration that could not be read holds why).\n"
	    "pub type Opened<H> = std::result::Result<H, (StatusError, Option<H>)>;\n"
	    "\n"
	    "fn check(rc: c_int, what: &str) -> Status<c_int> {\n"
	    "    if rc < 0 { Err(StatusError::new(rc, what)) } else { Ok(rc) }\n"
	    "}\n"
	    "\n"
	    "// a &str as a C string: a NUL byte inside it is TUYA_ERR_INVAL\n"
	    "fn cstr(s: &str) -> Status<CString> {\n"
	    "    CString::new(s).map_err(|_| StatusError::new(sys::TUYA_ERR_INVAL, \"nul byte in string\"))\n"
	    "}\n"
	    "\n"
	    "// a length for C: it must fit an int\n"
	    "fn clen(n: usize) -> Status<c_int> {\n"
	    "    c_int::try_from(n).map_err(|_| StatusError::new(sys::TUYA_ERR_INVAL, \"too long\"))\n"
	    "}\n"
	    "\n"
	    "// a string the library returned, copied; NULL is \"\"\n"
	    "fn copy(p: *const c_char) -> String {\n"
	    "    if p.is_null() { return String::new(); }\n"
	    "    unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned()\n"
	    "}\n",
	    NULL);

	if (closure_types(o, a, err, errlen) != 0)
		return -1;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && trampoline(o, a, &a->items[i], err, errlen) != 0)
			return -1;

	/* the handles */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *h = &a->items[i];
		const char *fr = NULL;
		if (h->kind != API_TYPEDEF)
			continue;
		for (j = 0; j < a->nitems && !fr; j++)
			if (a->items[j].kind == API_CALL && a->items[j].free_fn)
				for (k = 0; k < a->items[j].nargs; k++)
					if (bind_is(&a->items[j].args[k], "out")
					    && handle_for(a, a->items[j].args[k].type, 2) == h)
						fr = a->items[j].free_fn;
		if (!fr) {
			snprintf(err, errlen, "rust: %s: no call makes it with a free", h->name);
			return -1;
		}
		putv(o, "\n/// ", h->name, ": owns the C handle and frees it when dropped.  One thread at a\n"
		    "/// time: it is neither Send nor Sync.\npub struct ", NULL);
		handle_type(o, h);
		putv(o, " {\n    p: NonNull<sys::", h->name, ">,\n", NULL);
		for (j = 0; j < a->nitems; j++) {
			const struct api_item *it = &a->items[j];
			if (it->kind != API_CALL || it->nargs == 0 || handle_for(a, it->args[0].type, 1) != h)
				continue;
			for (k = 1; k < it->nargs; k++)
				if (callback_for(a, it->args[k].type)) {
					puts_(o, "    keep_");
					call_name(o, it, h);
					puts_(o, ": Option<Box<");
					bind_camel(o, it->args[k].type);
					puts_(o, ">>,\n");
				}
		}
		puts_(o, "}\n\nimpl ");
		handle_type(o, h);
		putv(o, " {\n    fn from_raw(p: NonNull<sys::", h->name, ">) -> Self {\n        ", NULL);
		handle_type(o, h);
		puts_(o, " {\n            p,\n");
		for (j = 0; j < a->nitems; j++) {
			const struct api_item *it = &a->items[j];
			if (it->kind != API_CALL || it->nargs == 0 || handle_for(a, it->args[0].type, 1) != h)
				continue;
			for (k = 1; k < it->nargs; k++)
				if (callback_for(a, it->args[k].type)) {
					puts_(o, "            keep_");
					call_name(o, it, h);
					puts_(o, ": None,\n");
				}
		}
		putv(o, "        }\n    }\n\n"
		    "    /// The raw pointer, for seatuya::sys's calls.  It belongs to this handle:\n"
		    "    /// using it after the handle is dropped, on two threads, or to free what\n"
		    "    /// the handle keeps is the caller's to answer for.\n"
		    "    pub fn as_ptr(&self) -> *mut sys::", h->name, " { self.p.as_ptr() }\n", NULL);
		for (j = 0; j < a->nitems; j++) {
			const struct api_item *it = &a->items[j];
			int ctor = 0;
			if (it->kind != API_CALL || is_free(a, it))
				continue;
			int other = 0;   /* makes a handle of another kind: that handle's constructor */
			for (k = 0; k < it->nargs; k++)
				if (bind_is(&it->args[k], "out") && handle_for(a, it->args[k].type, 2)) {
					if (handle_for(a, it->args[k].type, 2) == h)
						ctor = 1;
					else
						other = 1;
				}
			if (other)
				continue;
			if (!ctor && !(it->nargs && handle_for(a, it->args[0].type, 1) == h))
				continue;
			if (checked_call(o, a, it, h, ctor, err, errlen) != 0)
				return -1;
		}
		putv(o, "}\n\nimpl Drop for ", NULL);
		handle_type(o, h);
		putv(o, " {\n    fn drop(&mut self) { unsafe { sys::", fr, "(self.p.as_ptr()) } }\n}\n", NULL);
	}

	/* the calls that belong to no handle */
	puts_(o, "\n// ---- the calls that need no handle ----\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		int own = 0;
		if (it->kind != API_CALL || is_free(a, it))
			continue;
		if (it->nargs && handle_for(a, it->args[0].type, 1))
			own = 1;
		for (k = 0; k < it->nargs; k++)
			if (bind_is(&it->args[k], "out") && handle_for(a, it->args[k].type, 2))
				own = 1;
		if (own)
			continue;
		if (checked_call(o, a, it, NULL, 0, err, errlen) != 0)
			return -1;
	}
	return 0;
}
