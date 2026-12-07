/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef SEATUYA_API_H
#define SEATUYA_API_H

/*
 * api.h -- api/seatuya.api as tools/genapi holds it: the walker in
 * grammars/seatuya.api.hbnf fills it, genapi writes the header (and, to
 * come, the bindings) from it.  seatuya.api(5) says what each field means.
 * Not installed.
 */

#include <stddef.h>

enum api_kind {
	API_SECTION,    /* a banner: title */
	API_COMMENT,    /* a block comment: text */
	API_CALL,       /* a function */
	API_ENUM,       /* enum NAME { values } */
	API_CONST,      /* enum { NAME = VALUE }; */
	API_TYPEDEF,    /* typedef struct STRUCT NAME; */
	API_CALLBACK    /* typedef RETURNS (*NAME)(args); */
};

/* what a call's result is, and who owns it */
enum api_result {
	API_RESULT_NONE,        /* void */
	API_RESULT_VALUE,       /* an int, a bool or an enum */
	API_RESULT_STATIC,      /* a string that lives as long as the library */
	API_RESULT_HANDLE,      /* a string that belongs to the handle */
	API_RESULT_CALLER,      /* a string the caller frees with tuya_free_string */
	API_RESULT_NEW,         /* a new handle the caller frees with FREE */
	API_RESULT_STATUS,      /* an int: TUYA_OK, or a negative TUYA_ERR_* */
	API_RESULT_COUNT        /* an int: a count or length >= 0, or a negative TUYA_ERR_* */
};

struct api_arg {
	char *type;             /* as C writes it: "const char *" */
	char *name;
	char *role;             /* NULL (in), out, bytes, len, buffer, cap,
	                           array, count, ctx: seatuya.api(5) */
	int optional;           /* a string that may be NULL (role "optional": role stays NULL) */
};

struct api_value {
	char *name;
	char *value;            /* decimal, - when negative; NULL when it takes the next */
};

struct api_item {
	enum api_kind kind;
	int joined;             /* written straight under the item before */
	char *title;            /* section */
	char *text;             /* comment: its lines, without the stars */
	char *name;             /* call, enum, const, typedef, callback */
	char *returns;          /* call, callback: the C type of its result */
	enum api_result result; /* call */
	char *free_fn;          /* call whose result is new: what frees it */
	char *since;            /* call: the version it came in */
	char *summary;          /* call: one line, for the bindings */
	char *deprecated;       /* call: kept, not for new code; what instead */
	struct api_arg *args;   /* call, callback */
	size_t nargs;
	struct api_value *values;       /* enum */
	size_t nvalues;
	char *value;            /* const: decimal, - when negative */
	char *strct;            /* typedef: the struct's tag */
	unsigned seen;          /* the keys given, a bit each (the walker's) */
};

struct api {
	char *guard;            /* the header guard */
	char **includes;        /* <...> the header includes */
	size_t nincludes;
	struct api_item *items; /* in the order of the file */
	size_t nitems;
	char *error;            /* NULL: read; else "FILE:LINE:COL: why" */
};

/* Walk TEXT, the contents of PATH, into A (zeroed): 0 when it is good,
   else nonzero with A's error set.  In grammars/seatuya.api.hbnf. */
int api_walk(struct api *a, const char *path, const char *text);

/* Free what A holds. */
void api_free(struct api *a);

#endif /* SEATUYA_API_H */
