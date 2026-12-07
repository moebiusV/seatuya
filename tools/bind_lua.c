/*
 * bind_lua.c -- genapi's writer of the raw layer of the Lua binding,
 * bindings/lua/seatuya_ffi.lua: every call of the description through
 * LuaJIT's ffi.  The C declarations given to ffi.cdef are written from the
 * description; F.C is the library.  F.NAME, the wrapper, applies the
 * arguments' roles as the other writers do (an out argument returned
 * after the result, as Lua returns several values; bytes as one string; a
 * filled buffer returned as a string; an array as one table) and respects
 * each string's owner (a caller string copied, then freed once with
 * tuya_free_string).  A callback is a Lua function, made into a C callback
 * that is kept while it is set and freed when it is replaced.  The
 * idiomatic layer is seatuya.lua, by hand.  Copyright (c) 2026 David
 * Walther.  ISC licence: see COPYING.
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

/* NAME, safe as a Lua local */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"and", "break", "do", "else", "elseif", "end", "false", "for",
		"function", "goto", "if", "in", "local", "nil", "not", "or",
		"repeat", "return", "then", "true", "until", "while",
	};
	size_t i;
	puts_(o, name);
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			puts_(o, "_");
			return;
		}
}

/* a C declaration of NAME with type T */
static void
cdecl_(struct out *o, const char *t, const char *name)
{
	puts_(o, t);
	if (o->s[o->len - 1] != '*')
		puts_(o, " ");
	puts_(o, name);
}

static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "frame") || bind_is(ar, "buffer") || bind_is(ar, "ctx");
}

/* the declarations ffi.cdef reads */
static void
cdef(struct out *o, const struct api *a)
{
	size_t i, j;
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		switch (it->kind) {
		case API_TYPEDEF:
			putv(o, "typedef struct ", it->strct, " ", it->name, ";\n", NULL);
			break;
		case API_ENUM:
			putv(o, "enum ", it->name, " {", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, j ? ", " : " ", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
			}
			puts_(o, " };\n");
			break;
		case API_CONST:
			putv(o, "enum { ", it->name, " = ", it->value, " };\n", NULL);
			break;
		case API_CALLBACK:
		case API_CALL:
			if (it->kind == API_CALLBACK)
				puts_(o, "typedef ");
			puts_(o, it->returns);
			if (o->s[o->len - 1] != '*')
				puts_(o, " ");
			putv(o, it->kind == API_CALLBACK ? "(*" : "", it->name,
			    it->kind == API_CALLBACK ? ")(" : "(", NULL);
			if (it->nargs == 0)
				puts_(o, "void");
			for (j = 0; j < it->nargs; j++) {
				if (j)
					puts_(o, ", ");
				cdecl_(o, it->args[j].type, it->args[j].name);
			}
			puts_(o, ");\n");
			break;
		default:
			break;
		}
	}
}

/* a C value of type T as Lua has it: an integer of 64 bits is a cdata */
static int
wide(const char *t)
{
	return strcmp(t, "intptr_t") == 0 || strcmp(t, "int64_t") == 0
	    || strcmp(t, "size_t") == 0;
}

static void
call(struct out *o, const struct api *a, const struct api_item *it)
{
	size_t i;
	int none = it->result == API_RESULT_NONE;
	int cbi = -1, first = 1;

	putv(o, "\n-- ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "-- Deprecated: ", it->deprecated, ".\n", NULL);
	putv(o, "function F.", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (callback_of(a, ar->type))
			cbi = (int)i;
		if (skipped(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		ident(o, ar->name);
	}
	puts_(o, ")\n");

	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			/* T *name: a T[1] */
			size_t l = strlen(ar->type);
			if (l > 0 && ar->type[l - 1] == '*')
				l--;
			while (l > 0 && ar->type[l - 1] == ' ')
				l--;
			putv(o, "  local _", n, " = ffi.new(\"", NULL);
			{
				char t[96];
				snprintf(t, sizeof t, "%.*s[1]", (int)l, ar->type);
				puts_(o, t);
			}
			puts_(o, "\")\n");
		} else if (bind_is(ar, "cap")) {
			puts_(o, "  ");
			ident(o, n);
			puts_(o, " = ");
			ident(o, n);
			puts_(o, " or 4096\n");
		}
	}
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "buffer")) {
			putv(o, "  local _", n, "_size = math.max(", NULL);
			ident(o, it->args[i + 1].name);
			putv(o, ", 1)\n  local _", n, " = ffi.new(\"unsigned char[?]\", _", n, "_size)\n", NULL);
		} else if (bind_is(ar, "frame")) {
			putv(o, "  local _", n, " = ffi.new(\"unsigned char[?]\", 1024)\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			putv(o, "  local _", n, "_s = tostring(", NULL);
			ident(o, n);
			putv(o, ")\n  local _", n, " = ffi.new(\"unsigned char[?]\", math.max(#_", n,
			    "_s, 1))\n  ffi.copy(_", n, ", _", n, "_s, #_", n, "_s)\n", NULL);
		} else if (bind_is(ar, "array")) {
			putv(o, "  local _", n, "_n = #", NULL);
			ident(o, n);
			putv(o, "\n  local _", n, " = ffi.new(\"uint16_t[?]\", math.max(_", n, "_n, 1))\n"
			    "  for i = 1, _", n, "_n do _", n, "[i - 1] = ", NULL);
			ident(o, n);
			puts_(o, "[i] end\n");
		} else if ((int)i == cbi) {
			const struct api_item *cb = callback_of(a, ar->type);
			putv(o, "  local _", n, " = nil\n  if ", NULL);
			ident(o, n);
			putv(o, " ~= nil then\n    local fn = ", NULL);
			ident(o, n);
			putv(o, "\n    _", n, " = ffi.cast(\"", cb->name, "\", function(", NULL);
			{
				size_t j;
				int sep = 0;
				for (j = 0; j < cb->nargs; j++) {
					puts_(o, j ? ", " : "");
					ident(o, cb->args[j].name);
				}
				puts_(o, ")\n      fn(");
				for (j = 0; j < cb->nargs; j++) {
					const struct api_arg *ca = &cb->args[j];
					if (bind_is(ca, "len"))
						continue;
					puts_(o, sep ? ", " : "");
					sep = 1;
					if (bind_is(ca, "bytes")) {
						puts_(o, "ffi.string(");
						ident(o, ca->name);
						puts_(o, ", ");
						ident(o, cb->args[j + 1].name);
						puts_(o, ")");
					} else if (bind_is(ca, "ctx"))
						ident(o, ca->name);
					else {
						puts_(o, "tonumber(");
						ident(o, ca->name);
						puts_(o, ")");
					}
				}
			}
			puts_(o, ")\n    end)\n  end\n");
		}
	}

	puts_(o, none ? "  " : "  local r = ");
	putv(o, "C.", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")
		    || bind_is(ar, "bytes") || bind_is(ar, "array") || (int)i == cbi)
			putv(o, "_", n, NULL);
		else if (bind_is(ar, "len"))
			putv(o, "#_", it->args[i - 1].name, "_s", NULL);
		else if (bind_is(ar, "cap"))
			putv(o, "_", it->args[i - 1].name, "_size", NULL);
		else if (bind_is(ar, "count"))
			putv(o, "_", it->args[i - 1].name, "_n", NULL);
		else if (bind_is(ar, "ctx"))
			puts_(o, "nil");
		else
			ident(o, n);
	}
	puts_(o, ")\n");
	if (cbi >= 0) {
		putv(o, "  _keep(\"", it->name, "\", ", NULL);
		ident(o, it->args[0].name);
		putv(o, ", _", it->args[cbi].name, ")\n", NULL);
	}
	switch (it->result) {
	case API_RESULT_CALLER:
		puts_(o, "  r = _take(r)\n");
		break;
	case API_RESULT_STATIC:
	case API_RESULT_HANDLE:
		puts_(o, "  r = r ~= nil and ffi.string(r) or nil\n");
		break;
	case API_RESULT_NEW:
		puts_(o, "  if r == nil then r = nil end\n");
		break;
	case API_RESULT_VALUE:
	case API_RESULT_STATUS:
	case API_RESULT_COUNT:
		if (wide(it->returns) || strncmp(it->returns, "enum ", 5) == 0)
			puts_(o, "  r = tonumber(r)\n");
		break;
	case API_RESULT_NONE:
		break;
	}

	{
		int sep = 0;
		puts_(o, "  return ");
		if (!none) {
			puts_(o, "r");
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			const char *n = ar->name;
			if (!(bind_is(ar, "out") || bind_is(ar, "buffer") || bind_is(ar, "frame")))
				continue;
			puts_(o, sep ? ", " : "");
			sep = 1;
			if (bind_is(ar, "out")) {
				if (strstr(ar->type, "**"))
					putv(o, "(_", n, "[0] ~= nil and _", n, "[0] or nil)", NULL);
				else
					putv(o, "tonumber(_", n, "[0])", NULL);
			} else
				putv(o, "(r > 0 and ffi.string(_", n, ", r) or \"\")", NULL);
		}
		if (!sep) {
			o->len -= strlen("  return ");
			puts_(o, "end\n");
			return;
		}
	}
	puts_(o, "\nend\n");
}

int
bind_lua(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	(void)err;
	(void)errlen;
	putv(o,
	    "-- seatuya_ffi.lua -- the raw layer of seatuya's Lua binding.\n"
	    "-- ", bind_made(), "\n"
	    "-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "--\n"
	    "-- Every call of libseatuya (seatuya(3)) through LuaJIT's ffi, under its C\n"
	    "-- name; F.C is the library itself.  The arguments are the C call's,\n"
	    "-- except: an out argument is not passed but returned after the result;\n"
	    "-- bytes are passed as one string (their length goes with them); a buffer\n"
	    "-- the call fills is given by its size (default 4096) and returned as a\n"
	    "-- string; an array is passed as one table; a callback is a Lua function,\n"
	    "-- and its ctx is NULL.  A string the caller must free is copied and freed\n"
	    "-- here.  The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer\n"
	    "-- is seatuya.lua.\n"
	    "\n"
	    "local ffi = require(\"ffi\")\n"
	    "\n"
	    "ffi.cdef[[\n",
	    NULL);
	cdef(o, a);
	puts_(o,
	    "]]\n"
	    "\n"
	    "local F = {}\n"
	    "local C = ffi.load(os.getenv(\"SEATUYA_LIB\") or\n"
	    "  (ffi.os == \"OSX\" and \"libseatuya.dylib\" or\n"
	    "   ffi.os == \"Windows\" and \"seatuya.dll\" or \"libseatuya.so.2\"))\n"
	    "F.C = C\n"
	    "\n"
	    "-- the C callbacks set, kept while they are, freed when replaced\n"
	    "local kept = {}\n"
	    "\n"
	    "local function _keep(what, h, cb)\n"
	    "  local k = what .. \":\" .. tostring(ffi.cast(\"intptr_t\", h))\n"
	    "  if kept[k] then kept[k]:free() end\n"
	    "  kept[k] = cb\n"
	    "end\n"
	    "\n");
	if (bind_has_caller(a))
		puts_(o,
	    "-- a string the caller frees: copied, then freed\n"
	    "local function _take(p)\n"
	    "  if p == nil then return nil end\n"
	    "  local s = ffi.string(p)\n"
	    "  C.tuya_free_string(p)\n"
	    "  return s\n"
	    "end\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\nF.", it->name, " = ", it->value, "\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n-- enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "F.", it->values[j].name, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
			puts_(o, "F.");
			bind_camel(o, it->name);
			puts_(o, " = {\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "  ", it->values[j].name + cut, " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ",\n");
			}
			puts_(o, "}\n");
		}
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n-- ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL)
			call(o, a, it);
	}
	puts_(o,
	    "\n"
	    "-- A C call that may call back into Lua (the trace) must not be made from\n"
	    "-- compiled code; every call here waits on the network anyway, so none\n"
	    "-- of these wrappers is compiled.\n"
	    "if jit then\n"
	    "  for _, f in pairs(F) do\n"
	    "    if type(f) == \"function\" then jit.off(f) end\n"
	    "  end\n"
	    "end\n"
	    "\n"
	    "return F\n");
	return 0;
}
