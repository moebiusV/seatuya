/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * genapi -- write include/seatuya.h, and the library's export list, from
 * api/seatuya.api, the one description of seatuya's API (seatuya.api(5)).
 *
 *     genapi [-o OUTPUT] [-s SYMBOLS] [-b LANG=FILE ...] API
 *
 * Without -o it writes the header to standard output.  -s writes the
 * export list (src/seatuya.sym, libtool's -export-symbols): the name of
 * every call, one to a line, in the description's order, so the library
 * exports what the header declares and nothing else.  Each file is written
 * to a temporary file beside it and renamed into place, so it is never
 * half written.  Exit 0, or 1 with the reason on standard error
 * ("FILE:LINE:COL: why" for a fault in the description).
 *
 * The header is laid out by fixed rules: a section is a banner with two
 * blank lines before it; an item has one blank line before it unless it
 * is joined to the one above; a declaration that does not fit in 80
 * columns breaks after a comma, under its first argument.
 *
 * -b LANG=FILE, as often as wanted, writes that language's raw binding
 * (tools/bind_LANG.c) to FILE in the same way.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "out.h"
#include "bind.h"

/* "TYPE NAME", with no space after a type that ends in '*' */
static void
typed(struct out *o, const char *type, const char *name)
{
	size_t n = strlen(type);
	puts_(o, type);
	if (n == 0 || type[n - 1] != '*')
		put(o, " ", 1);
	puts_(o, name);
}

/* ------------------------------------------------------------------ */
/*  The items                                                         */
/* ------------------------------------------------------------------ */

static void
section(struct out *o, const char *title)
{
	static const char rule[] = "/* ------------------------------------------------------------------ */\n";
	size_t n = strlen(title);
	puts_(o, rule);
	puts_(o, "/*  ");
	puts_(o, title);
	pad(o, n < 66 ? 66 - n : 1);
	puts_(o, "*/\n");
	puts_(o, rule);
}

static void
comment(struct out *o, const char *text)
{
	const char *p = text, *nl;
	puts_(o, "/*\n");
	for (;;) {
		nl = strchr(p, '\n');
		size_t n = nl ? (size_t)(nl - p) : strlen(p);
		puts_(o, n ? " * " : " *");
		put(o, p, n);
		put(o, "\n", 1);
		if (!nl || !nl[1])
			break;
		p = nl + 1;
	}
	puts_(o, " */\n");
}

/* a call's declaration, or with CALLBACK a function-pointer type:
   typedef RETURNS (*NAME)(ARGS); */
static void
call(struct out *o, const struct api_item *it, int callback)
{
	struct out line = { 0 };
	size_t i, col, at;

	if (!callback && it->deprecated) {
		puts_(o, "/* deprecated: ");
		puts_(o, it->deprecated);
		puts_(o, " */\n");
	}
	if (callback) {
		struct out nm = { 0 };
		puts_(&line, "typedef ");
		puts_(&nm, "(*");
		puts_(&nm, it->name);
		puts_(&nm, ")");
		typed(&line, it->returns, nm.s);
		free(nm.s);
	} else
		typed(&line, it->returns, it->name);
	put(&line, "(", 1);
	col = line.len;
	if (it->nargs == 0)
		puts_(&line, "void");
	for (i = 0; i < it->nargs; i++) {
		struct out arg = { 0 };
		typed(&arg, it->args[i].type, it->args[i].name);
		if (i > 0) {
			/* the line so far, from its last newline */
			const char *nl = strrchr(line.s, '\n');
			at = nl ? line.len - (size_t)(nl + 1 - line.s) : line.len;
			if (at + 2 + arg.len + 2 > 80) {
				put(&line, ",\n", 2);
				pad(&line, col);
			} else
				put(&line, ", ", 2);
		}
		put(&line, arg.s, arg.len);
		free(arg.s);
	}
	puts_(&line, ");\n");
	put(o, line.s, line.len);
	free(line.s);
}

static void
enumeration(struct out *o, const struct api_item *it)
{
	size_t i, w = 0;
	for (i = 0; i < it->nvalues; i++)
		if (it->values[i].value && strlen(it->values[i].name) > w)
			w = strlen(it->values[i].name);
	puts_(o, "enum ");
	puts_(o, it->name);
	puts_(o, " {\n");
	for (i = 0; i < it->nvalues; i++) {
		puts_(o, "\t");
		puts_(o, it->values[i].name);
		if (it->values[i].value) {
			pad(o, w + 1 - strlen(it->values[i].name));
			puts_(o, "= ");
			puts_(o, it->values[i].value);
		}
		puts_(o, i + 1 < it->nvalues ? ",\n" : "\n");
	}
	puts_(o, "};\n");
}

static void
header(struct out *o, const struct api *a)
{
	size_t i;

	puts_(o, "/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */\n");
	puts_(o, "#ifndef ");
	puts_(o, a->guard);
	puts_(o, "\n#define ");
	puts_(o, a->guard);
	puts_(o, "\n\n");
	for (i = 0; i < a->nincludes; i++) {
		puts_(o, "#include <");
		puts_(o, a->includes[i]);
		puts_(o, ">\n");
	}
	puts_(o, "\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			puts_(o, i ? "\n\n" : "\n");
		else if (!it->joined)
			puts_(o, "\n");
		switch (it->kind) {
		case API_SECTION:
			section(o, it->title);
			break;
		case API_COMMENT:
			comment(o, it->text);
			break;
		case API_CALL:
			call(o, it, 0);
			break;
		case API_CALLBACK:
			call(o, it, 1);
			break;
		case API_ENUM:
			enumeration(o, it);
			break;
		case API_CONST:
			puts_(o, "enum { ");
			puts_(o, it->name);
			puts_(o, " = ");
			puts_(o, it->value);
			puts_(o, " };\n");
			break;
		case API_TYPEDEF:
			puts_(o, "typedef struct ");
			puts_(o, it->strct);
			puts_(o, " ");
			puts_(o, it->name);
			puts_(o, ";\n");
			break;
		}
	}
	puts_(o, "\n\n#ifdef __cplusplus\n}\n#endif\n\n#endif /* ");
	puts_(o, a->guard);
	puts_(o, " */\n");
}

/* the export list: every call's name, one to a line */
static void
symbols(struct out *o, const struct api *a)
{
	size_t i;

	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL) {
			puts_(o, a->items[i].name);
			puts_(o, "\n");
		}
}

/* ------------------------------------------------------------------ */
/*  Files                                                             */
/* ------------------------------------------------------------------ */

/* PATH's contents, NUL-terminated; NULL with errno set */
static char *
slurp(const char *path)
{
	FILE *fp = fopen(path, "rb");
	struct out o = { 0 };
	char buf[8192];
	size_t n;

	if (fp == NULL)
		return NULL;
	put(&o, "", 0);
	while ((n = fread(buf, 1, sizeof buf, fp)) > 0) {
		if (memchr(buf, '\0', n)) {
			fclose(fp);
			free(o.s);
			errno = EINVAL;
			return NULL;
		}
		put(&o, buf, n);
	}
	if (ferror(fp)) {
		fclose(fp);
		free(o.s);
		return NULL;
	}
	fclose(fp);
	return o.s;
}

/* O into PATH: written to PATH.tmpPID, then renamed over PATH */
static int
spill(const struct out *o, const char *path)
{
	size_t n = strlen(path) + 32;
	char *tmp = malloc(n);
	FILE *fp;
	int ok;

	if (tmp == NULL)
		return -1;
	/* one writer (make runs this once), so a fixed name; a stale one is overwritten */
	snprintf(tmp, n, "%s.tmp", path);
	if ((fp = fopen(tmp, "w")) == NULL) {
		free(tmp);
		return -1;
	}
	ok = fwrite(o->s, 1, o->len, fp) == o->len;
	ok = (fclose(fp) == 0) && ok;
	if (!ok || rename(tmp, path) != 0) {
		int e = errno;
		remove(tmp);
		free(tmp);
		errno = e;
		return -1;
	}
	free(tmp);
	return 0;
}

int
main(int argc, char **argv)
{
	const char *outpath = NULL, *sympath = NULL, *in;
	const char *binds[64];
	size_t nbinds = 0, b;
	struct api a = { 0 };
	struct out o = { 0 }, so = { 0 };
	char *text;
	int i, rc = 0;

	/* -o FILE, -s FILE, -b NAME=FILE, then the one input; by hand, so no
	   system's getopt (and the feature macros it wants) is needed */
	for (i = 1; i < argc && argv[i][0] == '-' && argv[i][1] != '\0'; i += 2) {
		const char *arg = argv[i][2] != '\0' || i + 1 >= argc ? NULL : argv[i + 1];

		if (arg == NULL)
			goto usage;
		if (argv[i][1] == 'o' && argv[i][2] == '\0')
			outpath = arg;
		else if (argv[i][1] == 's' && argv[i][2] == '\0')
			sympath = arg;
		else if (argv[i][1] == 'b' && argv[i][2] == '\0'
		    && nbinds < sizeof binds / sizeof *binds && strchr(arg, '='))
			binds[nbinds++] = arg;
		else
			goto usage;
	}
	if (i + 1 != argc)
		goto usage;
	in = argv[i];

	if ((text = slurp(in)) == NULL) {
		fprintf(stderr, "genapi: %s: %s\n", in, strerror(errno));
		return 1;
	}
	if (api_walk(&a, in, text) != 0) {
		fprintf(stderr, "genapi: %s\n", a.error);
		rc = 1;
	} else {
		header(&o, &a);
		if (outpath == NULL)
			rc = fwrite(o.s, 1, o.len, stdout) == o.len && fflush(stdout) == 0 ? 0 : 1;
		else if (spill(&o, outpath) != 0) {
			fprintf(stderr, "genapi: %s: %s\n", outpath, strerror(errno));
			rc = 1;
		}
		for (b = 0; rc == 0 && b < nbinds; b++) {
			const char *eq = strchr(binds[b], '=');
			char lang[32], err[256];
			struct out bo = { 0 };
			bind_fn fn;
			snprintf(lang, sizeof lang, "%.*s", (int)(eq - binds[b]), binds[b]);
			if ((fn = bind_find(lang)) == NULL) {
				fprintf(stderr, "genapi: no writer for %s (there are: %s)\n",
				    lang, bind_languages());
				rc = 1;
			} else if (fn(&bo, &a, err, sizeof err) != 0) {
				fprintf(stderr, "genapi: %s\n", err);
				rc = 1;
			} else if (spill(&bo, eq + 1) != 0) {
				fprintf(stderr, "genapi: %s: %s\n", eq + 1, strerror(errno));
				rc = 1;
			}
			free(bo.s);
		}
		if (rc == 0 && sympath != NULL) {
			symbols(&so, &a);
			if (spill(&so, sympath) != 0) {
				fprintf(stderr, "genapi: %s: %s\n", sympath, strerror(errno));
				rc = 1;
			}
		}
	}
	api_free(&a);
	free(o.s);
	free(so.s);
	free(text);
	return rc;

usage:
	fprintf(stderr, "usage: genapi [-o OUTPUT] [-s SYMBOLS] [-b LANG=FILE ...] API\n");
	return 1;
}
