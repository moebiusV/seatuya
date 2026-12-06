/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_ada.c -- genapi's writers of the raw layer of the Ada binding, the
 * package Seatuya_FFI: its spec, bindings/ada/seatuya_ffi.ads (writer
 * "ada"), and its body, bindings/ada/seatuya_ffi.adb (writer "adabody").
 * Each C function is imported as C_NAME with its exact C types; NAME (in
 * Ada's case, Tuya_New), the wrapper, applies the arguments' roles as the
 * other writers do, in Ada's way: an out argument is an out parameter; a
 * buffer the call fills is an out Byte_Array whose length is its size,
 * as Ada.Streams.Read has it; bytes are a Byte_Array, an array a
 * Uint16_Array.  A string is a String, the empty string passed as NULL
 * and NULL returned as the empty string; a caller string is copied, then
 * freed once with tuya_free_string.  A callback is an access to an Ada
 * procedure, kept while it is set.  Handles are access types to limited
 * private types (Tuya_Device_Ptr).  The idiomatic layer is the child
 * package Seatuya.Devices, by hand.  Copyright (c) 2026 David Walther.
 * ISC licence: see COPYING.
 */
#include <ctype.h>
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

/* the typedef T names with STARS stars after it ("const " allowed), or NULL */
static const struct api_item *
handle_of(const struct api *a, const char *t, const char *stars)
{
	size_t i, n;
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0 && s[n] == ' ' && strcmp(s + n + 1, stars) == 0)
			return it;
	}
	return NULL;
}

/* NAME in Ada's case: each word capitalised (tuya_new is Tuya_New) */
static void
title(struct out *o, const char *name)
{
	int up = 1;
	for (; *name; name++) {
		char c = *name;
		if (up && c >= 'a' && c <= 'z')
			c = (char)(c - 'a' + 'A');
		put(o, &c, 1);
		up = c == '_';
	}
}

static int
reserved(const char *name)
{
	static const char *const words[] = {
		"abort", "abs", "abstract", "accept", "access", "aliased", "all", "and", "array",
		"at", "begin", "body", "case", "constant", "declare", "delay", "delta", "digits",
		"do", "else", "elsif", "end", "entry", "exception", "exit", "for", "function",
		"generic", "goto", "if", "in", "interface", "is", "limited", "loop", "mod", "new",
		"not", "null", "of", "or", "others", "out", "overriding", "package", "pragma",
		"private", "procedure", "protected", "raise", "range", "record", "rem",
		"renames", "requeue", "return", "reverse", "select", "separate", "some",
		"subtype", "synchronized", "tagged", "task", "terminate", "then", "type",
		"until", "use", "when", "while", "with", "xor",
		/* names the package uses */
		"c", "cs", "r", "string", "integer", "boolean",
	};
	size_t i;
	for (i = 0; i < sizeof words / sizeof *words; i++)
		if (strcmp(name, words[i]) == 0)
			return 1;
	return 0;
}

/* an argument's name in Ada: Title case, _Arg after a reserved word */
static void
aname(struct out *o, const char *name)
{
	title(o, name);
	if (reserved(name))
		puts_(o, "_Arg");
}

/* the handle type of H: Tuya_Device (its struct, Title case) */
static void
htype(struct out *o, const struct api_item *h)
{
	title(o, h->strct);
}

static int
integral(const char *t)
{
	return strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'));
}

/* the C type of T in the import; 0 when none */
static int
ctype(struct out *o, const struct api *a, const char *t)
{
	const struct api_item *h;

	if (strcmp(t, "int") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		puts_(o, "C.int");
	else if (strcmp(t, "int32_t") == 0)
		puts_(o, "Interfaces.Integer_32");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(o, "C.unsigned_short");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(o, "C.ptrdiff_t");
	else if (strcmp(t, "double") == 0)
		puts_(o, "C.double");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "C.C_bool");
	else if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		puts_(o, "CS.chars_ptr");
	else if (strcmp(t, "const char **") == 0)
		puts_(o, "access CS.chars_ptr");
	else if (strcmp(t, "void *") == 0 || strcmp(t, "unsigned char *") == 0
	    || strcmp(t, "const unsigned char *") == 0 || strcmp(t, "const uint16_t *") == 0)
		puts_(o, "System.Address");
	else if (strncmp(t, "enum ", 5) == 0)
		puts_(o, "access C.int");
	else if (callback_of(a, t))
		title(o, t);
	else if ((h = handle_of(a, t, "*"))) {
		htype(o, h);
		puts_(o, "_Ptr");
	} else if ((h = handle_of(a, t, "**"))) {
		puts_(o, "access ");
		htype(o, h);
		puts_(o, "_Ptr");
	} else
		return 0;
	return 1;
}

/* the Ada type of T in the wrapper; 0 when none */
static int
atype(struct out *o, const struct api *a, const char *t)
{
	const struct api_item *h;

	if (integral(t))
		puts_(o, "Integer");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(o, "Long_Long_Integer");
	else if (strcmp(t, "double") == 0)
		puts_(o, "Long_Float");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "Boolean");
	else if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		puts_(o, "String");
	else if ((h = handle_of(a, t, "*"))) {
		htype(o, h);
		puts_(o, "_Ptr");
	} else if (callback_of(a, t)) {
		title(o, t);
		puts_(o, "_Handler");
	} else
		return 0;
	return 1;
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "ada: %s: no Ada type for \"%s\"", name, type);
	return -1;
}

/* the wrapper's arguments are the C call's except these */
static int
hidden(const struct api_arg *ar)
{
	return bind_is(ar, "len") || bind_is(ar, "count") || bind_is(ar, "cap") || bind_is(ar, "ctx");
}

static int
returns_value(const struct api_item *it)
{
	return it->result != API_RESULT_NONE;
}

/* the wrapper's profile: "function Tuya_X (...) return T" or "procedure Tuya_X (...)" */
static int
profile(struct out *o, const struct api *a, const struct api_item *it)
{
	size_t i;
	int first = 1;

	puts_(o, returns_value(it) ? "function " : "procedure ");
	title(o, it->name);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *h;
		if (hidden(ar))
			continue;
		puts_(o, first ? "\n     (" : ";\n      ");
		first = 0;
		aname(o, ar->name);
		puts_(o, " : ");
		if (bind_is(ar, "out")) {
			puts_(o, "out ");
			if (strcmp(ar->type, "const char **") == 0)
				puts_(o, "CS.chars_ptr");
			else if ((h = handle_of(a, ar->type, "**"))) {
				htype(o, h);
				puts_(o, "_Ptr");
			} else
				puts_(o, "Integer");
		} else if (bind_is(ar, "buffer") || bind_is(ar, "frame"))
			puts_(o, "out Byte_Array");
		else if (bind_is(ar, "bytes"))
			puts_(o, "Byte_Array");
		else if (bind_is(ar, "array"))
			puts_(o, "Uint16_Array");
		else if (!atype(o, a, ar->type))
			return 0;
	}
	if (!first)
		puts_(o, ")");
	if (returns_value(it)) {
		puts_(o, "\n      return ");
		if (it->result == API_RESULT_CALLER)
			puts_(o, "String");
		else if (!atype(o, a, it->returns))
			return 0;
	}
	return 1;
}

/* ---- the spec ---- */

static int
spec_call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;

	/* the import */
	putv(o, "\n   ", returns_value(it) ? "function C_" : "procedure C_", it->name, NULL);
	for (i = 0; i < it->nargs; i++) {
		puts_(o, i ? ";\n      " : "\n     (");
		aname(o, it->args[i].name);
		puts_(o, " : ");
		if (!ctype(o, a, it->args[i].type))
			return fail(err, errlen, it->name, it->args[i].type);
	}
	if (it->nargs)
		puts_(o, ")");
	if (returns_value(it)) {
		puts_(o, "\n      return ");
		if (!ctype(o, a, it->returns))
			return fail(err, errlen, it->name, it->returns);
	}
	putv(o, "\n     with Import, Convention => C, External_Name => \"", it->name, "\";\n", NULL);

	/* the wrapper */
	putv(o, "\n   --  ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "   --  Deprecated: ", it->deprecated, ".\n", NULL);
	puts_(o, "   ");
	if (!profile(o, a, it))
		return fail(err, errlen, it->name, "an argument");
	puts_(o, ";\n");
	return 0;
}

int
bind_ada(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "--  seatuya_ffi.ads -- the raw layer of seatuya's Ada binding: Seatuya_FFI.\n"
	    "--  ", bind_made(), "\n"
	    "--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "--\n"
	    "--  Every call of libseatuya (seatuya(3)): C_NAME is the C function,\n"
	    "--  imported with its exact C types; Tuya_Name, its wrapper, takes Ada's.\n"
	    "--  An out argument is an out parameter; a buffer the call fills is an out\n"
	    "--  Byte_Array whose length is its size, filled from its first element\n"
	    "--  (the result says how much); bytes are a Byte_Array; an array is a\n"
	    "--  Uint16_Array.  A string is a String: the empty string is passed as\n"
	    "--  NULL, and NULL comes back as the empty string; a string the caller\n"
	    "--  must free is copied and freed.  A callback is an access to a\n"
	    "--  library-level procedure, kept while it is set.  The idiomatic layer\n"
	    "--  is Seatuya.Devices.\n"
	    "\n"
	    "with Interfaces;\n"
	    "with Interfaces.C;\n"
	    "with Interfaces.C.Strings;\n"
	    "with System;\n"
	    "\n"
	    "package Seatuya_FFI is\n"
	    "\n"
	    "   package C renames Interfaces.C;\n"
	    "   package CS renames Interfaces.C.Strings;\n"
	    "\n"
	    "   --  bytes, and data point numbers\n"
	    "   type Byte_Array is array (Natural range <>) of aliased Interfaces.Unsigned_8;\n"
	    "   type Uint16_Array is array (Natural range <>) of aliased C.unsigned_short;\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n   --  ", it->name, ", a handle\n   type ", NULL);
			htype(o, it);
			puts_(o, " is limited private;\n   type ");
			htype(o, it);
			puts_(o, "_Ptr is access all ");
			htype(o, it);
			puts_(o, "\n     with Convention => C;\n");
		} else if (it->kind == API_CONST)
			putv(o, "\n   ", it->name, " : constant := ", it->value, ";\n", NULL);
		else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it);
			putv(o, "\n   --  enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "   ", it->values[j].name, " : constant := ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "   package ");
			bind_camel(o, it->name);
			puts_(o, " is\n");
			for (j = 0; j < it->nvalues; j++) {
				const char *m = it->values[j].name + cut;
				putv(o, "      ", (m[0] >= '0' && m[0] <= '9') ? "N" : "", m, " : constant := ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, ";\n");
			}
			puts_(o, "   end ");
			bind_camel(o, it->name);
			puts_(o, ";\n");
		} else if (it->kind == API_CALLBACK) {
			int sep = 0;
			putv(o, "\n   --  ", it->summary ? it->summary : it->name, "\n   type ", NULL);
			title(o, it->name);
			puts_(o, " is access procedure");
			for (j = 0; j < it->nargs; j++) {
				puts_(o, j ? ";\n      " : "\n     (");
				aname(o, it->args[j].name);
				puts_(o, " : ");
				if (!ctype(o, a, it->args[j].type))
					return fail(err, errlen, it->name, it->args[j].type);
			}
			if (it->nargs)
				puts_(o, ")");
			puts_(o, "\n     with Convention => C;\n   --  the Ada procedure it calls\n   type ");
			title(o, it->name);
			puts_(o, "_Handler is access procedure");
			for (j = 0; j < it->nargs; j++) {
				const struct api_arg *ca = &it->args[j];
				if (bind_is(ca, "ctx") || bind_is(ca, "len"))
					continue;
				puts_(o, sep ? "; " : " (");
				sep = 1;
				aname(o, ca->name);
				puts_(o, " : ");
				if (bind_is(ca, "bytes"))
					puts_(o, "Byte_Array");
				else if (!atype(o, a, ca->type))
					return fail(err, errlen, it->name, ca->type);
			}
			puts_(o, sep ? ");\n" : ";\n");
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n   --  ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && spec_call(o, a, it, err, errlen) != 0)
			return -1;
	}

	puts_(o, "\nprivate\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_TYPEDEF)
			continue;
		puts_(o, "\n   type ");
		htype(o, it);
		puts_(o, " is null record;\n");
	}
	puts_(o, "\nend Seatuya_FFI;\n");
	return 0;
}

/* ---- the body ---- */

static int
body_call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	int cbi = -1;

	puts_(o, "\n   ");
	if (!profile(o, a, it))
		return fail(err, errlen, it->name, "an argument");
	puts_(o, "\n   is\n");

	/* a string the caller frees reaches Ada already freed: nothing to do */
	for (i = 0; i < it->nargs; i++)
		if (strcmp(it->args[i].type, "char *") == 0 && !it->args[i].role) {
			puts_(o, "      pragma Unreferenced (");
			aname(o, it->args[i].name);
			puts_(o, ");\n   begin\n      null;  --  the strings Ada holds are copies, freed already\n   end ");
			title(o, it->name);
			puts_(o, ";\n");
			return 0;
		}

	/* the locals */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *h;
		if (bind_is(ar, "out")) {
			puts_(o, "      O_");
			title(o, ar->name);
			puts_(o, " : aliased ");
			if (strcmp(ar->type, "const char **") == 0)
				puts_(o, "CS.chars_ptr := CS.Null_Ptr");
			else if ((h = handle_of(a, ar->type, "**"))) {
				htype(o, h);
				puts_(o, "_Ptr");
			} else
				puts_(o, "C.int");
			puts_(o, ";\n");
		} else if (bind_is(ar, "frame")) {
			puts_(o, "      F_");
			title(o, ar->name);
			puts_(o, " : aliased Byte_Array (0 .. 1023) := (others => 0);\n");
		} else if (strcmp(ar->type, "const char *") == 0) {
			puts_(o, "      S_");
			title(o, ar->name);
			puts_(o, " : CS.chars_ptr := New_C (");
			aname(o, ar->name);
			puts_(o, ");\n");
		} else if (callback_of(a, ar->type))
			cbi = (int)i;
	}
	if (cbi >= 0) {
		puts_(o, "      Kept : constant System.Address := Keep\n        ((if ");
		aname(o, it->args[0].name);
		puts_(o, " = null then System.Null_Address else ");
		aname(o, it->args[0].name);
		puts_(o, ".all'Address), ");
		aname(o, it->args[cbi].name);
		puts_(o, ");\n");
	}
	if (returns_value(it)) {
		puts_(o, "      R : constant ");
		if (it->result == API_RESULT_CALLER || it->result == API_RESULT_STATIC
		    || it->result == API_RESULT_HANDLE)
			puts_(o, "CS.chars_ptr");
		else if (!ctype(o, a, it->returns))
			return fail(err, errlen, it->name, it->returns);
		puts_(o, " :=\n        ");
	} else
		puts_(o, "   begin\n      ");

	/* the call */
	putv(o, "C_", it->name, NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *t = ar->type;
		puts_(o, i ? ", " : " (");
		if (bind_is(ar, "out")) {
			puts_(o, "O_");
			title(o, ar->name);
			puts_(o, "'Access");
		} else if (bind_is(ar, "frame")) {
			puts_(o, "F_");
			title(o, ar->name);
			puts_(o, " (0)'Address");
		} else if (bind_is(ar, "buffer") || bind_is(ar, "bytes") || bind_is(ar, "array")) {
			/* the address of the first element, or none */
			puts_(o, "(if ");
			aname(o, ar->name);
			puts_(o, "'Length = 0 then System.Null_Address else ");
			aname(o, ar->name);
			puts_(o, " (");
			aname(o, ar->name);
			puts_(o, "'First)'Address)");
		} else if (bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count")) {
			puts_(o, "C.int (");
			aname(o, it->args[i - 1].name);
			puts_(o, "'Length)");
		} else if (bind_is(ar, "ctx"))
			puts_(o, cbi >= 0 ? "Kept" : "System.Null_Address");
		else if ((int)i == cbi) {
			puts_(o, "(if ");
			aname(o, ar->name);
			puts_(o, " = null then null else Trampoline_");
			title(o, t);
			puts_(o, "'Access)");
		} else if (strcmp(t, "const char *") == 0) {
			puts_(o, "S_");
			title(o, ar->name);
		} else if (handle_of(a, t, "*"))
			aname(o, ar->name);
		else if (integral(t) || strcmp(t, "intptr_t") == 0 || strcmp(t, "double") == 0
		    || strcmp(t, "bool") == 0) {
			ctype(o, a, t);
			puts_(o, " (");
			aname(o, ar->name);
			puts_(o, ")");
		} else
			return fail(err, errlen, it->name, t);
	}
	puts_(o, it->nargs ? ");\n" : ";\n");

	if (returns_value(it))
		puts_(o, "   begin\n");
	/* after it */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "out")) {
			puts_(o, "      ");
			aname(o, ar->name);
			puts_(o, " := ");
			if (handle_of(a, ar->type, "**") || strcmp(ar->type, "const char **") == 0) {
				puts_(o, "O_");
				title(o, ar->name);
			} else {
				puts_(o, "Integer (O_");
				title(o, ar->name);
				puts_(o, ")");
			}
			puts_(o, ";\n");
		} else if (bind_is(ar, "frame")) {
			puts_(o, "      Copy (F_");
			title(o, ar->name);
			puts_(o, ", Integer (R), ");
			aname(o, ar->name);
			puts_(o, ");\n");
		} else if (strcmp(ar->type, "const char *") == 0) {
			puts_(o, "      CS.Free (S_");
			title(o, ar->name);
			puts_(o, ");\n");
		}
	}
	if (returns_value(it)) {
		puts_(o, "      return ");
		if (it->result == API_RESULT_CALLER)
			puts_(o, "Take (R)");
		else if (it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE)
			puts_(o, "Value_Of (R)");
		else if (strcmp(it->returns, "bool") == 0)
			puts_(o, "Boolean (R)");
		else if (integral(it->returns))
			puts_(o, "Integer (R)");
		else if (strcmp(it->returns, "intptr_t") == 0)
			puts_(o, "Long_Long_Integer (R)");
		else if (strcmp(it->returns, "double") == 0)
			puts_(o, "Long_Float (R)");
		else
			puts_(o, "R");
		puts_(o, ";\n");
	}
	puts_(o, "   end ");
	title(o, it->name);
	puts_(o, ";\n");
	return 0;
}

int
bind_adabody(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "--  seatuya_ffi.adb -- the body of Seatuya_FFI, the raw layer of seatuya's\n"
	    "--  Ada binding.\n"
	    "--  ", bind_made(), "\n"
	    "--  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "\n"
	    "with Ada.Containers.Ordered_Maps;\n"
	    "with Ada.Unchecked_Deallocation;\n"
	    "with System.Address_To_Access_Conversions;\n"
	    "\n"
	    "package body Seatuya_FFI is\n"
	    "\n"
	    "   use type CS.chars_ptr;\n"
	    "   use type System.Address;\n"
	    "\n"
	    "   --  S as a new C string, or NULL when it is empty\n"
	    "   function New_C (S : String) return CS.chars_ptr is\n"
	    "     (if S = \"\" then CS.Null_Ptr else CS.New_String (S));\n"
	    "\n"
	    "   --  a C string, or the empty string for NULL\n"
	    "   function Value_Of (P : CS.chars_ptr) return String is\n"
	    "     (if P = CS.Null_Ptr then \"\" else CS.Value (P));\n"
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "   --  a string the caller frees: copied, then freed\n"
	    "   function Take (P : CS.chars_ptr) return String is\n"
	    "   begin\n"
	    "      if P = CS.Null_Ptr then\n"
	    "         return \"\";\n"
	    "      end if;\n"
	    "      declare\n"
	    "         S : constant String := CS.Value (P);\n"
	    "      begin\n"
	    "         C_tuya_free_string (P);\n"
	    "         return S;\n"
	    "      end;\n"
	    "   end Take;\n"
	    "\n",
	    NULL);
	if (bind_has_role(a, "frame"))
		putv(o,
	    "   --  the first N bytes of FROM into TO, as many as fit\n"
	    "   procedure Copy (From : Byte_Array; N : Integer; To : out Byte_Array) is\n"
	    "      K : constant Natural := Natural'Max (0, Integer'Min (N, Integer'Min (From'Length, To'Length)));\n"
	    "   begin\n"
	    "      To := (others => 0);\n"
	    "      To (To'First .. To'First + K - 1) := From (From'First .. From'First + K - 1);\n"
	    "   end Copy;\n",
	    NULL);

	/* the callbacks: a trampoline each, and the handlers kept by handle */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *cb = &a->items[i];
		const char *ctx = NULL, *bytes = NULL, *len = NULL;
		int sep = 0;
		if (cb->kind != API_CALLBACK)
			continue;
		for (j = 0; j < cb->nargs; j++) {
			if (bind_is(&cb->args[j], "ctx"))
				ctx = cb->args[j].name;
			else if (bind_is(&cb->args[j], "bytes")) {
				bytes = cb->args[j].name;
				len = cb->args[j + 1].name;
			}
		}
		if (!ctx)
			return fail(err, errlen, cb->name, "a callback without ctx");
		puts_(o, "\n   --  ");
		puts_(o, cb->name);
		puts_(o, ": the handler is kept in a cell, by handle; ctx is the cell\n   type ");
		title(o, cb->name);
		puts_(o, "_Cell is record\n      Handler : ");
		title(o, cb->name);
		puts_(o, "_Handler;\n   end record;\n   package ");
		title(o, cb->name);
		puts_(o, "_Cells is new System.Address_To_Access_Conversions (");
		title(o, cb->name);
		puts_(o, "_Cell);\n   type ");
		title(o, cb->name);
		puts_(o, "_Cell_Ptr is access all ");
		title(o, cb->name);
		puts_(o, "_Cell;\n   procedure Free is new Ada.Unchecked_Deallocation (");
		title(o, cb->name);
		puts_(o, "_Cell, ");
		title(o, cb->name);
		puts_(o, "_Cell_Ptr);\n   package ");
		title(o, cb->name);
		puts_(o, "_Kept is new Ada.Containers.Ordered_Maps\n     (System.Address, ");
		title(o, cb->name);
		puts_(o, "_Cell_Ptr, System.\"<\");\n   ");
		title(o, cb->name);
		puts_(o, "_Map : ");
		title(o, cb->name);
		puts_(o, "_Kept.Map;\n\n   --  keep HANDLER for the handle at KEY, freeing the one before; its cell\n"
		    "   function Keep (Key : System.Address; Handler : ");
		title(o, cb->name);
		puts_(o, "_Handler)\n      return System.Address\n   is\n      Old : ");
		title(o, cb->name);
		puts_(o, "_Cell_Ptr;\n      Cell : ");
		title(o, cb->name);
		puts_(o, "_Cell_Ptr;\n   begin\n      if ");
		title(o, cb->name);
		puts_(o, "_Map.Contains (Key) then\n         Old := ");
		title(o, cb->name);
		puts_(o, "_Map.Element (Key);\n         ");
		title(o, cb->name);
		puts_(o, "_Map.Delete (Key);\n         Free (Old);\n      end if;\n"
		    "      if Handler = null then\n         return System.Null_Address;\n      end if;\n"
		    "      Cell := new ");
		title(o, cb->name);
		puts_(o, "_Cell'(Handler => Handler);\n      ");
		title(o, cb->name);
		puts_(o, "_Map.Insert (Key, Cell);\n      return Cell.all'Address;\n   end Keep;\n\n"
		    "   procedure Trampoline_");
		title(o, cb->name);
		for (j = 0; j < cb->nargs; j++) {
			puts_(o, j ? "; " : " (");
			aname(o, cb->args[j].name);
			puts_(o, " : ");
			ctype(o, a, cb->args[j].type);
		}
		puts_(o, ")\n     with Convention => C;\n\n   procedure Trampoline_");
		title(o, cb->name);
		for (j = 0; j < cb->nargs; j++) {
			puts_(o, j ? "; " : " (");
			aname(o, cb->args[j].name);
			puts_(o, " : ");
			ctype(o, a, cb->args[j].type);
		}
		puts_(o, ")\n   is\n      use type ");
		title(o, cb->name);
		puts_(o, "_Cells.Object_Pointer;\n      Cell : constant ");
		title(o, cb->name);
		puts_(o, "_Cells.Object_Pointer := ");
		title(o, cb->name);
		puts_(o, "_Cells.To_Pointer (");
		aname(o, ctx);
		puts_(o, ");\n");
		if (bytes) {
			puts_(o, "      N : constant Natural := Natural'Max (0, Integer (");
			aname(o, len);
			puts_(o, "));\n      B : Byte_Array (0 .. N - 1)\n        with Import, Address => ");
			aname(o, bytes);
			puts_(o, ";\n");
		}
		puts_(o, "   begin\n      if Cell /= null and then Cell.Handler /= null then\n"
		    "         Cell.Handler");
		for (j = 0; j < cb->nargs; j++) {
			const struct api_arg *ca = &cb->args[j];
			if (bind_is(ca, "ctx") || bind_is(ca, "len"))
				continue;
			puts_(o, sep ? ", " : " (");
			sep = 1;
			if (bind_is(ca, "bytes"))
				puts_(o, "B");
			else {
				atype(o, a, ca->type);
				puts_(o, " (");
				aname(o, ca->name);
				puts_(o, ")");
			}
		}
		puts_(o, sep ? ");\n" : ";\n");
		puts_(o, "      end if;\n   exception\n      when others =>\n"
		    "         null;  --  an exception must not cross into C\n   end Trampoline_");
		title(o, cb->name);
		puts_(o, ";\n");
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n   --  ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && body_call(o, a, it, err, errlen) != 0)
			return -1;
	}
	puts_(o, "\nend Seatuya_FFI;\n");
	(void)callback_of;
	return 0;
}
