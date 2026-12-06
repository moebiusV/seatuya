/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * bind_haskell.c -- genapi's writer of the raw layer of the Haskell
 * binding, bindings/haskell/Seatuya/FFI.hs (writer "haskell"): the module
 * Seatuya.FFI, through GHC's own foreign function interface and no
 * package beyond GHC's boot libraries.  For each call of the description:
 * c_NAME, the C function as it is (foreign import ccall, with C types),
 * and NAME, its wrapper in IO with Haskell's types, the arguments' roles
 * applied as the other writers apply them (out arguments returned after
 * the result, in a tuple; bytes and a filled buffer as a ByteString, the
 * buffer given by its size; an array as a list).  A string argument is a
 * String, the empty string passed as NULL; a string result is a String,
 * or a Maybe String when the call may return NULL; every string a call
 * returns belongs to the handle or is static, and is copied.  Handles are
 * Ptrs to empty data types (Device, Conf); a callback is a FunPtr, made
 * with mkNAME and freed by whoever made it.  Every constant and every
 * member of an enum is a pattern synonym of type Int, so it can be
 * matched.  The idiomatic layer is Seatuya.hs, by hand.  Copyright (c)
 * 2026 David Walther.  ISC licence: see COPYING.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "bind.h"

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "haskell: %s: no conversion for \"%s\"", name, type);
	return -1;
}

static const struct api_item *
callback_of(const struct api *a, const char *t)
{
	for (size_t i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the typedef T names with STARS stars after it ("const " allowed), or NULL */
static const struct api_item *
handle_of(const struct api *a, const char *t, const char *stars)
{
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;

	for (size_t i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		size_t n;
		if (it->kind != API_TYPEDEF)
			continue;
		n = strlen(it->name);
		if (strncmp(s, it->name, n) == 0 && s[n] == ' ' && strcmp(s + n + 1, stars) == 0)
			return it;
	}
	return NULL;
}

/* a type's Haskell name: "tuya_device_t" is Device, "tuya_trace_fn" TraceFn */
static void
tname(struct out *o, const char *name)
{
	char buf[128];
	size_t n;

	snprintf(buf, sizeof buf, "%s", name);
	n = strlen(buf);
	if (n > 2 && strcmp(buf + n - 2, "_t") == 0)
		buf[n - 2] = '\0';
	bind_camel(o, buf);
}

static int
integral(const char *t)
{
	return strcmp(t, "int") == 0 || strcmp(t, "int32_t") == 0 || strcmp(t, "uint16_t") == 0
	    || strcmp(t, "intptr_t") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'));
}

/* the C type T as the foreign import has it */
static int
ctype(struct out *o, const struct api *a, const char *t)
{
	const struct api_item *h;

	if (strcmp(t, "void") == 0)
		puts_(o, "()");
	else if (strcmp(t, "int") == 0 || (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*')))
		puts_(o, "CInt");
	else if (strcmp(t, "int32_t") == 0)
		puts_(o, "Int32");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(o, "Word16");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(o, "CIntPtr");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "CBool");
	else if (strcmp(t, "double") == 0)
		puts_(o, "CDouble");
	else if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		puts_(o, "CString");
	else if (strcmp(t, "const char **") == 0)
		puts_(o, "(Ptr CString)");
	else if (strcmp(t, "const uint16_t *") == 0)
		puts_(o, "(Ptr Word16)");
	else if (strcmp(t, "unsigned char *") == 0 || strcmp(t, "const unsigned char *") == 0)
		puts_(o, "(Ptr CUChar)");
	else if (strcmp(t, "void *") == 0)
		puts_(o, "(Ptr ())");
	else if (strncmp(t, "enum ", 5) == 0)
		puts_(o, "(Ptr CInt)");
	else if ((h = handle_of(a, t, "*"))) {
		puts_(o, "(Ptr ");
		tname(o, h->name);
		puts_(o, ")");
	} else if ((h = handle_of(a, t, "**"))) {
		puts_(o, "(Ptr (Ptr ");
		tname(o, h->name);
		puts_(o, "))");
	} else if (callback_of(a, t)) {
		puts_(o, "(FunPtr ");
		tname(o, t);
		puts_(o, ")");
	} else
		return -1;
	return 0;
}

/* NAME as a Haskell variable: the reserved words get an underscore */
static void
vname(struct out *o, const char *name)
{
	static const char *const reserved[] = {
		"case", "class", "data", "default", "deriving", "do", "else", "foreign",
		"if", "import", "in", "infix", "infixl", "infixr", "instance", "let",
		"module", "newtype", "of", "then", "type", "where", "pattern",
	};
	puts_(o, name);
	for (size_t i = 0; i < sizeof reserved / sizeof *reserved; i++)
		if (strcmp(name, reserved[i]) == 0)
			puts_(o, "_");
}

/* an argument the wrapper does not take */
static int
skipped(const struct api_arg *ar)
{
	return bind_is(ar, "out") || bind_is(ar, "len") || bind_is(ar, "count")
	    || bind_is(ar, "buffer");
}

/* 1 when IT has a buffer argument */
static int
bind_has_buffer(const struct api_item *it)
{
	for (size_t i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "buffer"))
			return 1;
	return 0;
}

/* 1 when the wrapper's result is a Maybe String */
static int
maybe_str(const struct api_item *it)
{
	return strcmp(it->returns, "const char *") == 0 && it->null;
}

/* the wrapper's type for the argument AR (the I-th of IT) */
static int
htype(struct out *o, const struct api *a, const struct api_item *it, size_t i)
{
	const struct api_arg *ar = &it->args[i];
	const char *t = ar->type;

	if (bind_is(ar, "bytes"))
		puts_(o, "ByteString");
	else if (bind_is(ar, "cap"))
		puts_(o, "Int");
	else if (bind_is(ar, "array"))
		puts_(o, "[Int]");
	else if (bind_is(ar, "ctx"))
		puts_(o, "Ptr ()");
	else if (strcmp(t, "const char *") == 0)
		puts_(o, "String");
	else if (strcmp(t, "double") == 0)
		puts_(o, "Double");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "Bool");
	else if (integral(t))
		puts_(o, "Int");
	else if (handle_of(a, t, "*") || callback_of(a, t)) {
		if (ctype(o, a, t) != 0)
			return -1;
	} else
		return -1;
	return 0;
}

/* the wrapper's result type */
static int
rtype(struct out *o, const struct api *a, const struct api_item *it)
{
	const char *t = it->returns;
	size_t i, n = 0;
	int none = it->result == API_RESULT_NONE;

	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			n++;
	if (n + (none ? 0 : 1) > 1)
		puts_(o, "(");
	if (none) {
		if (n == 0)
			puts_(o, "()");
	} else if (it->result == API_RESULT_CALLER)
		return -1;
	else if (it->result == API_RESULT_NEW) {
		if (ctype(o, a, t) != 0)
			return -1;
	} else if (strcmp(t, "const char *") == 0)
		puts_(o, maybe_str(it) ? "(Maybe String)" : "String");
	else if (strcmp(t, "bool") == 0)
		puts_(o, "Bool");
	else if (integral(t))
		puts_(o, "Int");
	else
		return -1;
	for (i = 0, n = none ? 0 : 1; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *h;
		if (!(bind_is(ar, "out") || bind_is(ar, "buffer")))
			continue;
		puts_(o, n++ ? ", " : "");
		if (bind_is(ar, "buffer"))
			puts_(o, "ByteString");
		else if (strcmp(ar->type, "const char **") == 0)
			puts_(o, "String");
		else if ((h = handle_of(a, ar->type, "**"))) {
			puts_(o, "(Ptr ");
			tname(o, h->name);
			puts_(o, ")");
		} else if (strncmp(ar->type, "enum ", 5) == 0)
			puts_(o, "Int");
		else
			return -1;
	}
	if (n > 1)
		puts_(o, ")");
	return 0;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, n;
	int none = it->result == API_RESULT_NONE;
	const char *t = it->returns;

	/* the foreign import */
	putv(o, "\n-- | ", it->summary ? it->summary : it->name, "\n", NULL);
	if (it->deprecated)
		putv(o, "-- Deprecated: ", it->deprecated, ".\n", NULL);
	putv(o, "foreign import ccall \"", it->name, "\" c_", it->name, " :: ", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (ctype(o, a, it->args[i].type) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, " -> ");
	}
	puts_(o, "IO ");
	if (ctype(o, a, t) != 0)
		return fail(err, errlen, it->name, t);
	puts_(o, "\n");

	/* the wrapper's type */
	putv(o, it->name, " :: ", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (skipped(&it->args[i]))
			continue;
		if (htype(o, a, it, i) != 0)
			return fail(err, errlen, it->name, it->args[i].type);
		puts_(o, " -> ");
	}
	puts_(o, "IO ");
	if (rtype(o, a, it) != 0)
		return fail(err, errlen, it->name, t);
	puts_(o, "\n");

	/* its arguments */
	puts_(o, it->name);
	for (i = 0; i < it->nargs; i++) {
		if (skipped(&it->args[i]))
			continue;
		puts_(o, " ");
		vname(o, it->args[i].name);
	}
	puts_(o, " =\n");

	/* the marshalling around the call */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name;
		if (bind_is(ar, "out")) {
			putv(o, "  alloca $ \\c_", nm, " ->\n", NULL);
		} else if (bind_is(ar, "buffer")) {
			const char *cap = it->args[i + 1].name;
			puts_(o, "  allocaBytes (max 1 ");
			vname(o, cap);
			putv(o, ") $ \\c_", nm, " ->\n", NULL);
		} else if (bind_is(ar, "bytes")) {
			puts_(o, "  B.useAsCStringLen ");
			vname(o, nm);
			putv(o, " $ \\(c_", nm, ", c_", it->args[i + 1].name, ") ->\n", NULL);
		} else if (bind_is(ar, "array")) {
			puts_(o, "  withArrayLen (map fromIntegral ");
			vname(o, nm);
			putv(o, ") $ \\c_", it->args[i + 1].name, " c_", nm, " ->\n", NULL);
		} else if (strcmp(ar->type, "const char *") == 0 && !ar->role) {
			puts_(o, "  withStr ");
			vname(o, nm);
			putv(o, " $ \\c_", nm, " ->\n", NULL);
		}
	}
	for (i = 0, n = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out") || bind_is(&it->args[i], "buffer"))
			n++;
	/* rv is used unless the result is void and there are outs (other than
	   a buffer, whose length rv is) */
	puts_(o, "  do\n");
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out"))
			putv(o, "    poke c_", it->args[i].name,
			    handle_of(a, it->args[i].type, "**") || strcmp(it->args[i].type, "const char **") == 0
			    ? " nullPtr\n" : " 0\n", NULL);
	putv(o, "    ", none && n > 0 && !bind_has_buffer(it) ? "_" : "rv", " <- c_", it->name,
	    NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *nm = ar->name, *ty = ar->type;
		puts_(o, " ");
		if (bind_is(ar, "out") || bind_is(ar, "array"))
			putv(o, "c_", nm, NULL);
		else if (bind_is(ar, "count"))
			putv(o, "(fromIntegral c_", nm, ")", NULL);
		else if (bind_is(ar, "buffer") || bind_is(ar, "bytes"))
			putv(o, "(castPtr c_", nm, ")", NULL);
		else if (bind_is(ar, "len"))
			putv(o, "(fromIntegral c_", nm, ")", NULL);
		else if (bind_is(ar, "cap")) {
			puts_(o, "(fromIntegral ");
			vname(o, nm);
			puts_(o, ")");
		} else if (strcmp(ty, "const char *") == 0)
			putv(o, "c_", nm, NULL);
		else if (strcmp(ty, "double") == 0) {
			puts_(o, "(realToFrac ");
			vname(o, nm);
			puts_(o, ")");
		} else if (strcmp(ty, "bool") == 0) {
			puts_(o, "(fromBool ");
			vname(o, nm);
			puts_(o, ")");
		} else if (integral(ty)) {
			puts_(o, "(fromIntegral ");
			vname(o, nm);
			puts_(o, ")");
		} else
			vname(o, nm);
	}
	puts_(o, "\n");

	/* the results */
	n = 0;
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (bind_is(ar, "out")) {
			if (strcmp(ar->type, "const char **") == 0)
				putv(o, "    o_", ar->name, " <- peek c_", ar->name, " >>= peekStr\n", NULL);
			else if (handle_of(a, ar->type, "**"))
				putv(o, "    o_", ar->name, " <- peek c_", ar->name, "\n", NULL);
			else
				putv(o, "    o_", ar->name, " <- fromIntegral <$> peek c_", ar->name, "\n", NULL);
			n++;
		} else if (bind_is(ar, "buffer")) {
			putv(o, "    o_", ar->name, " <- if rv > 0 then B.packCStringLen (castPtr c_", ar->name,
			    ", fromIntegral rv) else return B.empty\n", NULL);
			n++;
		}
	}
	if (none && n == 0) {
		puts_(o, "    return rv\n");
		return 0;
	}
	if (!none && it->result != API_RESULT_NEW && strcmp(t, "const char *") == 0)
		puts_(o, maybe_str(it) ? "    sv <- peekMaybeStr rv\n" : "    sv <- peekStr rv\n");
	puts_(o, "    return ");
	if (n + (none ? 0 : 1) > 1)
		puts_(o, "(");
	if (!none) {
		if (it->result == API_RESULT_NEW)
			puts_(o, "rv");
		else if (strcmp(t, "const char *") == 0)
			puts_(o, "sv");
		else if (strcmp(t, "bool") == 0)
			puts_(o, "(toBool rv)");
		else
			puts_(o, "(fromIntegral rv)");
	}
	for (i = 0, n = none ? 0 : 1; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		if (!(bind_is(ar, "out") || bind_is(ar, "buffer")))
			continue;
		putv(o, n++ ? ", " : "", "o_", ar->name, NULL);
	}
	if (n > 1)
		puts_(o, ")");
	puts_(o, "\n");
	return 0;
}

int
bind_haskell(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;
	int bytes = bind_has_role(a, "bytes") || bind_has_role(a, "buffer");

	putv(o,
	    "{-# LANGUAGE PatternSynonyms #-}\n"
	    "-- | Seatuya.FFI -- the raw layer of seatuya's Haskell binding.\n"
	    "-- ", bind_made(), "\n"
	    "-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "--\n"
	    "-- Every call of libseatuya (seatuya(3)): c_NAME is the C function as it\n"
	    "-- is, NAME its wrapper with Haskell's types.  An out argument is not\n"
	    "-- passed but returned after the result, in a tuple; bytes are a\n"
	    "-- ByteString; a buffer the call fills is given by its size and returned\n"
	    "-- as a ByteString; an array is a list.  A string argument is a String,\n"
	    "-- \"\" passed as NULL; a string result is copied (a Maybe String when the\n"
	    "-- call may return NULL).  Handles are Ptrs, freed with their free call;\n"
	    "-- a callback is a FunPtr made with mkNAME, freed by its maker with\n"
	    "-- freeHaskellFunPtr once nothing calls it.  Every constant and enum\n"
	    "-- member is a pattern of type Int.  The idiomatic layer is Seatuya.\n"
	    "module Seatuya.FFI where\n"
	    "\n",
	    bytes ? "import Data.ByteString (ByteString)\n"
	            "import qualified Data.ByteString as B\n" : "",
	    "import Foreign\n"
	    "import Foreign.C\n"
	    "import qualified GHC.Foreign as GF\n"
	    "import GHC.IO.Encoding (utf8)\n"
	    "\n"
	    "-- | S as a C string for the call (UTF-8), or NULL when it is empty\n"
	    "withStr :: String -> (CString -> IO a) -> IO a\n"
	    "withStr \"\" f = f nullPtr\n"
	    "withStr s f = GF.withCString utf8 s f\n"
	    "\n"
	    "-- | a string the library returned, copied; NULL is \"\"\n"
	    "peekStr :: CString -> IO String\n"
	    "peekStr p = if p == nullPtr then return \"\" else GF.peekCString utf8 p\n"
	    "\n"
	    "-- | a string the library returned, copied, or Nothing for NULL\n"
	    "peekMaybeStr :: CString -> IO (Maybe String)\n"
	    "peekMaybeStr p = if p == nullPtr then return Nothing else Just <$> GF.peekCString utf8 p\n",
	    NULL);

	/* handles and callbacks */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n-- | ", it->name, ", a handle: only ever a Ptr\ndata ", NULL);
			tname(o, it->name);
			puts_(o, "\n");
		} else if (it->kind == API_CALLBACK) {
			putv(o, "\n-- | ", it->summary ? it->summary : it->name, "\ntype ", NULL);
			tname(o, it->name);
			puts_(o, " = ");
			for (j = 0; j < it->nargs; j++) {
				if (ctype(o, a, it->args[j].type) != 0)
					return fail(err, errlen, it->name, it->args[j].type);
				puts_(o, " -> ");
			}
			puts_(o, "IO ");
			if (ctype(o, a, it->returns) != 0)
				return fail(err, errlen, it->name, it->returns);
			puts_(o, "\n\n-- | a FunPtr for a Haskell function, to be freed with freeHaskellFunPtr\n"
			    "foreign import ccall \"wrapper\" mk");
			tname(o, it->name);
			puts_(o, " :: ");
			tname(o, it->name);
			puts_(o, " -> IO (FunPtr ");
			tname(o, it->name);
			puts_(o, ")\n");
		}
	}

	/* constants and enums */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST)
			putv(o, "\npattern ", it->name, " :: Int\npattern ", it->name, " = ", it->value, "\n",
			    NULL);
		else if (it->kind == API_ENUM) {
			putv(o, "\n-- enum ", it->name, "\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "pattern ", it->values[j].name, " :: Int\npattern ", it->values[j].name,
				    " = ", NULL);
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
		}
	}

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n-- ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}
