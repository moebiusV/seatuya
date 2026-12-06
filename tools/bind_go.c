/*
 * bind_go.c -- genapi's writers of the raw layer of the Go binding, the
 * package seatuya/raw: bindings/go/raw/raw.go (go), every call of the
 * description through cgo, and bindings/go/raw/callbacks.go (gocb), the
 * exported trampolines that carry C's callbacks to Go functions (cgo
 * allows //export only in a file whose preamble defines nothing).  Each
 * call is a function named after it in Go's exported style (tuya_new is
 * New, tuya_connect Connect) with Go types: a handle is a Device
 * or Conf, a string a string (one the caller frees copied, then freed
 * once with tuya_free_string), bytes a []byte, an array a []uint16; an
 * out argument is returned after the result, a buffer the call fills is a
 * []byte whose length is its capacity, and a callback is a Go function,
 * kept while it is set.  The idiomatic layer is seatuya.go, by hand.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bind.h"

static const struct api_item *
callback_item(const struct api *a, const char *t)
{
	size_t i;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALLBACK && strcmp(a->items[i].name, t) == 0)
			return &a->items[i];
	return NULL;
}

/* the typedef T points at (tuya_device_t for "const tuya_device_t *"), as
   its length, or 0 */
static size_t
handle_of(const struct api *a, const char *t, const char **name)
{
	const char *s = strncmp(t, "const ", 6) == 0 ? t + 6 : t;
	size_t i, n = strcspn(s, " *");
	if (strcmp(s + n, " *") != 0 && strcmp(s + n, " **") != 0)
		return 0;
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_TYPEDEF && strlen(a->items[i].name) == n
		    && strncmp(a->items[i].name, s, n) == 0) {
			*name = a->items[i].name;
			return n;
		}
	return 0;
}

/* the Go name of a typedef: tuya_device_t is Device */
static void
gohandle(struct out *o, const char *name)
{
	char buf[64];
	size_t n = strlen(name);
	if (n >= sizeof buf)
		n = sizeof buf - 1;
	memcpy(buf, name, n);
	buf[n] = '\0';
	if (n > 2 && strcmp(buf + n - 2, "_t") == 0)
		buf[n - 2] = '\0';
	bind_camel(o, buf);
}

/* the Go type (GO) and the C type as cgo names it (CG) of T */
static int
gotype(struct out *go, struct out *cg, const struct api *a, const char *t)
{
	const char *h = NULL;
	if (strcmp(t, "int") == 0)
		puts_(go, "int"), puts_(cg, "C.int");
	else if (strcmp(t, "int32_t") == 0)
		puts_(go, "int"), puts_(cg, "C.int32_t");
	else if (strcmp(t, "uint16_t") == 0)
		puts_(go, "int"), puts_(cg, "C.uint16_t");
	else if (strcmp(t, "intptr_t") == 0)
		puts_(go, "int"), puts_(cg, "C.intptr_t");
	else if (strcmp(t, "double") == 0)
		puts_(go, "float64"), puts_(cg, "C.double");
	else if (strcmp(t, "bool") == 0)
		puts_(go, "bool"), puts_(cg, "C.bool");
	else if (strncmp(t, "enum ", 5) == 0 && !strchr(t, '*'))
		puts_(go, "int"), putv(cg, "C.enum_", t + 5, NULL);
	else if (strcmp(t, "const char *") == 0 || strcmp(t, "char *") == 0)
		puts_(go, "string"), puts_(cg, "*C.char");
	else if (strcmp(t, "void *") == 0)
		puts_(go, "unsafe.Pointer"), puts_(cg, "unsafe.Pointer");
	else if (strcmp(t, "void") == 0)
		;
	else if (handle_of(a, t, &h) && !strstr(t, "**")) {
		gohandle(go, h);
		putv(cg, "*C.", h, NULL);
	} else
		return -1;
	return 0;
}

/* the Go name of enum E into O: its CamelCase name, with Enum after it
   when a call has that name too (enum tuya_protocol and tuya_protocol) */
static void
enumname(struct out *o, const struct api *a, const struct api_item *e)
{
	size_t i;
	bind_camel(o, e->name);
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && strcmp(a->items[i].name, e->name) == 0) {
			puts_(o, "Enum");
			return;
		}
}

/* NAME, safe as a Go identifier */
static void
ident(struct out *o, const char *name)
{
	static const char *const kw[] = {
		"break", "case", "chan", "const", "continue", "default", "defer",
		"else", "fallthrough", "for", "func", "go", "goto", "if", "import",
		"interface", "map", "package", "range", "return", "select",
		"struct", "switch", "type", "var", "len", "cap", "string", "int",
		"bool", "byte", "copy", "new", "make", "r", "in", "out",
	};
	size_t i;
	char c[2] = { 0, 0 };
	int up = 0;
	/* device_id is deviceId */
	for (i = 0; name[i]; i++) {
		if (name[i] == '_' && i) {
			up = 1;
			continue;
		}
		c[0] = (char)(up && name[i] >= 'a' && name[i] <= 'z' ? name[i] - 'a' + 'A' : name[i]);
		puts_(o, c);
		up = 0;
	}
	for (i = 0; i < sizeof kw / sizeof *kw; i++)
		if (strcmp(kw[i], name) == 0) {
			puts_(o, "_");
			return;
		}
}

static int
fail(char *err, size_t errlen, const char *name, const char *type)
{
	snprintf(err, errlen, "go: %s: no Go type for \"%s\"", name, type);
	return -1;
}

static int
hidden(const struct api_arg *ar)
{
	return bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count") || bind_is(ar, "out");
}

/* one Go type into O for C type T (a scratch out for the cgo name) */
static int
go_only(struct out *o, const struct api *a, const char *t)
{
	struct out cg = { 0 };
	int rc = gotype(o, &cg, a, t);
	free(cg.s);
	return rc;
}

static int
cg_only(struct out *o, const struct api *a, const char *t)
{
	struct out go = { 0 };
	int rc = gotype(&go, o, a, t);
	free(go.s);
	return rc;
}

/* the out argument's pointee as C type text: "enum tuya_protocol *" is
   "enum tuya_protocol" */
static void
pointee(char *buf, size_t n, const char *t)
{
	size_t l = strlen(t);
	if (l >= n)
		l = n - 1;
	memcpy(buf, t, l);
	buf[l] = '\0';
	while (l && (buf[l - 1] == '*' || buf[l - 1] == ' '))
		buf[--l] = '\0';
	if (strstr(t, "**"))
		strncat(buf, " *", n - strlen(buf) - 1);
}

/* the C helper a call with a callback goes through: the trampoline in
   place of the callback, our handle in place of its context */
static int
helper(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i;
	int cb = -1, ctx = -1;
	for (i = 0; i < it->nargs; i++) {
		if (callback_item(a, it->args[i].type))
			cb = (int)i;
		else if (bind_is(&it->args[i], "ctx"))
			ctx = (int)i;
	}
	if (cb < 0)
		return 0;
	if (ctx < 0) {
		snprintf(err, errlen, "go: %s: a callback without a context", it->name);
		return -1;
	}
	putv(o, "static ", it->returns, strchr(it->returns, '*') ? "" : " ", "seatuya_go_", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		if ((int)i == cb)
			puts_(o, "int on");
		else if ((int)i == ctx)
			puts_(o, "uintptr_t ctx");
		else
			putv(o, it->args[i].type, strchr(it->args[i].type, '*') ? "" : " ", "a", NULL), putd(o, (long)i);
	}
	putv(o, ")\n{\n\t", strcmp(it->returns, "void") ? "return " : "", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		if (i)
			puts_(o, ", ");
		if ((int)i == cb)
			putv(o, "on ? (", it->args[i].type, ")seatuyaGo_", it->args[i].type, " : NULL", NULL);
		else if ((int)i == ctx)
			puts_(o, "(void *)ctx");
		else
			puts_(o, "a"), putd(o, (long)i);
	}
	puts_(o, ");\n}\n");
	return 0;
}

static int
call(struct out *o, const struct api *a, const struct api_item *it, char *err, size_t errlen)
{
	size_t i, nout = 0;
	int none = it->result == API_RESULT_NONE;
	int caller = it->result == API_RESULT_CALLER;
	int str = it->result == API_RESULT_STATIC || it->result == API_RESULT_HANDLE;
	int newh = it->result == API_RESULT_NEW;
	int cb = -1, first = 1;
	char pt[128];

	putv(o, "\n// ", NULL);
	bind_camel(o, it->name);
	putv(o, " is ", it->name, ": ", it->summary ? it->summary : it->name, ".", NULL);
	if (it->deprecated)
		putv(o, "\n//\n// Deprecated: ", it->deprecated, ".", NULL);
	puts_(o, "\nfunc ");
	bind_camel(o, it->name);
	puts_(o, "(");
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const struct api_item *cbi = callback_item(a, ar->type);
		if (hidden(ar))
			continue;
		if (!first)
			puts_(o, ", ");
		first = 0;
		ident(o, ar->name);
		puts_(o, " ");
		if (bind_is(ar, "bytes") || bind_is(ar, "buffer") || bind_is(ar, "frame"))
			puts_(o, "[]byte");
		else if (bind_is(ar, "array"))
			puts_(o, "[]uint16");
		else if (cbi) {
			bind_camel(o, cbi->name);
			cb = (int)i;
		} else if (go_only(o, a, ar->type) != 0)
			return fail(err, errlen, it->name, ar->type);
	}
	puts_(o, ")");
	/* results: the call's, then each out argument's */
	for (i = 0; i < it->nargs; i++)
		if (bind_is(&it->args[i], "out"))
			nout++;
	if (!none || nout) {
		int sep = 0, many = (!none) + (int)nout > 1;
		puts_(o, many ? " (" : " ");
		if (!none) {
			if (caller || str)
				puts_(o, "string");
			else if (go_only(o, a, it->returns) != 0)
				return fail(err, errlen, it->name, it->returns);
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			if (!bind_is(&it->args[i], "out"))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			pointee(pt, sizeof pt, it->args[i].type);
			if (go_only(o, a, pt) != 0)
				return fail(err, errlen, it->name, it->args[i].type);
		}
		if (many)
			puts_(o, ")");
	}
	puts_(o, " {\n");

	/* the arguments, as C wants them */
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (bind_is(ar, "out")) {
			pointee(pt, sizeof pt, ar->type);
			putv(o, "\tvar _", n, " ", NULL);
			if (cg_only(o, a, pt) != 0)
				return fail(err, errlen, it->name, ar->type);
			puts_(o, "\n");
		} else if (bind_is(ar, "frame")) {
			puts_(o, "\tif len(");
			ident(o, n);
			putv(o, ") < 1024 {\n\t\tpanic(\"seatuya/raw: ", n, ": fewer than 1024 bytes\")\n\t}\n", NULL);
		} else if (strcmp(ar->type, "const char *") == 0) {
			putv(o, "\t_", n, " := C.CString(", NULL);
			ident(o, n);
			putv(o, ")\n\tdefer C.free(unsafe.Pointer(_", n, "))\n", NULL);
		}
	}
	if (cb >= 0) {
		const struct api_arg *ar = &it->args[cb];
		size_t j;
		int ctx = -1;
		for (j = 0; j < it->nargs; j++)
			if (bind_is(&it->args[j], "ctx"))
				ctx = (int)j;
		putv(o, "\t_", ar->name, " := keep(\"", it->name, "\", unsafe.Pointer(", NULL);
		ident(o, it->args[0].name);
		puts_(o, "), ");
		ident(o, ar->name);
		puts_(o, ", ");
		ident(o, it->args[ctx].name);
		puts_(o, ")\n");
	}

	puts_(o, "\t");
	if (!none)
		puts_(o, "r := ");
	putv(o, "C.", cb >= 0 ? "seatuya_go_" : "", it->name, "(", NULL);
	for (i = 0; i < it->nargs; i++) {
		const struct api_arg *ar = &it->args[i];
		const char *n = ar->name;
		if (i)
			puts_(o, ", ");
		if (bind_is(ar, "out"))
			putv(o, "&_", n, NULL);
		else if (bind_is(ar, "bytes") || bind_is(ar, "buffer") || bind_is(ar, "frame")) {
			puts_(o, "bytesPtr(");
			ident(o, n);
			puts_(o, ")");
		} else if (bind_is(ar, "array")) {
			puts_(o, "uint16Ptr(");
			ident(o, n);
			puts_(o, ")");
		} else if (bind_is(ar, "len") || bind_is(ar, "cap") || bind_is(ar, "count")) {
			puts_(o, "C.int(len(");
			ident(o, it->args[i - 1].name);
			puts_(o, "))");
		} else if ((int)i == cb) {
			putv(o, "_", n, ".on", NULL);
		} else if (cb >= 0 && bind_is(ar, "ctx")) {
			putv(o, "_", it->args[cb].name, ".ctx", NULL);
		} else if (strcmp(ar->type, "const char *") == 0) {
			putv(o, "_", n, NULL);
		} else if (strcmp(ar->type, "void *") == 0 || strcmp(ar->type, "char *") == 0) {
			if (strcmp(ar->type, "char *") == 0) {
				snprintf(err, errlen, "go: %s: a char * argument", it->name);
				return -1;
			}
			ident(o, n);
		} else {
			struct out t = { 0 };
			if (cg_only(&t, a, ar->type) != 0) {
				free(t.s);
				return fail(err, errlen, it->name, ar->type);
			}
			putv(o, t.s[0] == '*' ? "(" : "", t.s, t.s[0] == '*' ? ")" : "", "(", NULL);
			free(t.s);
			ident(o, n);
			puts_(o, ")");
		}
	}
	puts_(o, ")\n");

	/* the results */
	if (none && !nout) {
		puts_(o, "}\n");
		return 0;
	}
	puts_(o, "\treturn ");
	{
		int sep = 0;
		if (!none) {
			if (caller)
				puts_(o, "take(r)");
			else if (str)
				puts_(o, "C.GoString(r)");
			else if (newh || strchr(it->returns, '*')) {
				go_only(o, a, it->returns);
				puts_(o, "(unsafe.Pointer(r))");
			} else {
				go_only(o, a, it->returns);
				puts_(o, "(r)");
			}
			sep = 1;
		}
		for (i = 0; i < it->nargs; i++) {
			const struct api_arg *ar = &it->args[i];
			if (!bind_is(ar, "out"))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			pointee(pt, sizeof pt, ar->type);
			if (strcmp(pt, "const char *") == 0) {
				putv(o, "C.GoString(_", ar->name, ")", NULL);
				continue;
			}
			go_only(o, a, pt);
			if (strchr(pt, '*'))
				putv(o, "(unsafe.Pointer(_", ar->name, "))", NULL);
			else
				putv(o, "(_", ar->name, ")", NULL);
		}
	}
	puts_(o, "\n}\n");
	return 0;
}

int
bind_go(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// Package raw is the raw layer of seatuya's Go binding: every call of\n"
	    "// libseatuya (seatuya(3)) through cgo, named after it in Go's exported\n"
	    "// style (tuya_new is New, tuya_connect Connect).  A handle is a\n"
	    "// Device or Conf (nil for NULL); a string is a string, and one the caller\n"
	    "// must free is copied and freed here; bytes are a []byte; an array is a\n"
	    "// []uint16; an out argument is returned after the result; a buffer the\n"
	    "// call fills is a []byte whose length is its capacity; a callback is a Go\n"
	    "// function, kept while it is set.  A string argument is never NULL here:\n"
	    "// the idiomatic layer, package seatuya, reaches the calls that take one.\n"
	    "//\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "package raw\n"
	    "\n"
	    "/*\n"
	    "#cgo LDFLAGS: -lseatuya\n"
	    "#include <stdint.h>\n"
	    "#include <stdlib.h>\n"
	    "#include <seatuya/seatuya.h>\n",
	    NULL);
	/* the trampolines, declared as cgo's export header writes them */
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALLBACK)
			continue;
		putv(o, "\nextern ", it->returns, " seatuyaGo_", it->name, "(", NULL);
		for (j = 0; j < it->nargs; j++) {
			const char *t = it->args[j].type;
			if (j)
				puts_(o, ", ");
			if (strncmp(t, "const ", 6) == 0)
				t += 6;
			puts_(o, t);
		}
		puts_(o, ");\n");
	}
	for (i = 0; i < a->nitems; i++)
		if (a->items[i].kind == API_CALL && helper(o, a, &a->items[i], err, errlen) != 0)
			return -1;
	putv(o,
	    "*/\n"
	    "import \"C\"\n"
	    "\n"
	    "import (\n"
	    "\t\"runtime/cgo\"\n"
	    "\t\"sync\"\n"
	    "\t\"unsafe\"\n"
	    ")\n",
	    NULL);

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_TYPEDEF) {
			putv(o, "\n// ", NULL);
			gohandle(o, it->name);
			putv(o, " is a ", it->name, " *, opaque.\ntype ", NULL);
			gohandle(o, it->name);
			puts_(o, " unsafe.Pointer\n");
		}
	}
	putv(o,
	    "\n",
	    NULL);
	if (bind_has_caller(a))
		putv(o,
	    "// a string the caller frees: copied, then freed\n"
	    "func take(p *C.char) string {\n"
	    "\tif p == nil {\n"
	    "\t\treturn \"\"\n"
	    "\t}\n"
	    "\ts := C.GoString(p)\n"
	    "\tC.tuya_free_string(p)\n"
	    "\treturn s\n"
	    "}\n"
	    "\n",
	    NULL);
	putv(o,
	    "func bytesPtr(b []byte) *C.uchar {\n"
	    "\tif len(b) == 0 {\n"
	    "\t\treturn nil\n"
	    "\t}\n"
	    "\treturn (*C.uchar)(unsafe.Pointer(&b[0]))\n"
	    "}\n"
	    "\n"
	    "func uint16Ptr(v []uint16) *C.uint16_t {\n"
	    "\tif len(v) == 0 {\n"
	    "\t\treturn nil\n"
	    "\t}\n"
	    "\treturn (*C.uint16_t)(unsafe.Pointer(&v[0]))\n"
	    "}\n"
	    "\n"
	    "// a callback while it is set: the Go function and the caller's context\n"
	    "type entry struct {\n"
	    "\tfn  any\n"
	    "\tctx unsafe.Pointer\n"
	    "}\n"
	    "\n"
	    "// what a call with a callback passes C: on, and the handle as context\n"
	    "type kept struct {\n"
	    "\ton  C.int\n"
	    "\tctx C.uintptr_t\n"
	    "}\n"
	    "\n"
	    "var (\n"
	    "\tmu        sync.Mutex\n"
	    "\tcallbacks = map[string]cgo.Handle{}\n"
	    ")\n"
	    "\n"
	    "// keep FN (nil: none) as the callback of CALL on HANDLE, dropping the last\n"
	    "func keep(call string, handle unsafe.Pointer, fn any, ctx unsafe.Pointer) kept {\n"
	    "\tk := call + \" \" + uintptrString(uintptr(handle))\n"
	    "\tmu.Lock()\n"
	    "\tdefer mu.Unlock()\n"
	    "\tif old, ok := callbacks[k]; ok {\n"
	    "\t\told.Delete()\n"
	    "\t\tdelete(callbacks, k)\n"
	    "\t}\n"
	    "\tif fn == nil || isNilFunc(fn) {\n"
	    "\t\treturn kept{}\n"
	    "\t}\n"
	    "\th := cgo.NewHandle(&entry{fn, ctx})\n"
	    "\tcallbacks[k] = h\n"
	    "\treturn kept{1, C.uintptr_t(h)}\n"
	    "}\n"
	    "\n"
	    "func uintptrString(u uintptr) string {\n"
	    "\tconst hex = \"0123456789abcdef\"\n"
	    "\tb := make([]byte, 0, 16)\n"
	    "\tfor {\n"
	    "\t\tb = append(b, hex[u&15])\n"
	    "\t\tu >>= 4\n"
	    "\t\tif u == 0 {\n"
	    "\t\t\treturn string(b)\n"
	    "\t\t}\n"
	    "\t}\n"
	    "}\n",
	    NULL);

	/* isNilFunc: a typed nil function given as any */
	puts_(o, "\nfunc isNilFunc(fn any) bool {\n\tswitch f := fn.(type) {\n");
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind != API_CALLBACK)
			continue;
		puts_(o, "\tcase ");
		bind_camel(o, it->name);
		puts_(o, ":\n\t\treturn f == nil\n");
	}
	puts_(o, "\t}\n\treturn false\n}\n");

	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_CONST) {
			putv(o, "\n// ", it->name, " is the C constant.\nconst ", it->name, " = ", it->value, "\n", NULL);
		} else if (it->kind == API_ENUM) {
			size_t cut = bind_enum_prefix(it), w = 0, n;
			struct out *names = calloc(it->nvalues ? it->nvalues : 1, sizeof *names);
			struct out tn = { 0 };
			if (!names) {
				snprintf(err, errlen, "go: no memory");
				return -1;
			}
			/* as C names them, aligned as gofmt aligns them */
			for (j = 0; j < it->nvalues; j++)
				if ((n = strlen(it->values[j].name)) > w)
					w = n;
			putv(o, "\n// enum ", it->name, ", as C names its members\nconst (\n", NULL);
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "\t", it->values[j].name, NULL);
				pad(o, w - strlen(it->values[j].name));
				puts_(o, " = ");
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
			}
			/* as Go names them: Err's ERR_TIMEOUT is ErrTimeout, not
			   ErrErrTimeout; Protocol's V35 is ProtocolV35 */
			bind_camel(&tn, it->name);
			w = 0;
			for (j = 0; j < it->nvalues; j++) {
				const char *m = it->values[j].name + cut;
				struct out up = { 0 };
				size_t k;
				int cap = 1;
				for (k = 0; m[k]; k++) {
					char c[2] = { 0, 0 };
					if (m[k] == '_') {
						cap = 1;
						continue;
					}
					c[0] = (char)(cap ? m[k] : (m[k] >= 'A' && m[k] <= 'Z' ? m[k] - 'A' + 'a' : m[k]));
					puts_(&up, c);
					cap = 0;
				}
				if (strncmp(up.s, tn.s, strlen(tn.s)) != 0)
					puts_(&names[j], tn.s);
				puts_(&names[j], up.s);
				free(up.s);
				if (names[j].len > w)
					w = names[j].len;
			}
			puts_(o, ")\n\n// ");
			enumname(o, a, it);
			putv(o, " is enum ", it->name, ".\ntype ", NULL);
			enumname(o, a, it);
			puts_(o, " int\n\n// the members of ");
			enumname(o, a, it);
			puts_(o, "\nconst (\n");
			for (j = 0; j < it->nvalues; j++) {
				putv(o, "\t", names[j].s, NULL);
				pad(o, w - names[j].len);
				puts_(o, " ");
				enumname(o, a, it);
				puts_(o, " = ");
				putd(o, bind_enum_value(it, j));
				puts_(o, "\n");
				free(names[j].s);
			}
			puts_(o, ")\n");
			free(names);
			free(tn.s);
		} else if (it->kind == API_CALLBACK) {
			int sep = 0;
			putv(o, "\n// ", NULL);
			bind_camel(o, it->name);
			putv(o, " is ", it->name, ": ", it->summary ? it->summary : it->name,
			    "; the bytes are a copy.\ntype ", NULL);
			bind_camel(o, it->name);
			puts_(o, " func(");
			for (j = 0; j < it->nargs; j++) {
				const struct api_arg *ar = &it->args[j];
				if (bind_is(ar, "len"))
					continue;
				if (sep)
					puts_(o, ", ");
				sep = 1;
				ident(o, ar->name);
				puts_(o, " ");
				if (bind_is(ar, "bytes"))
					puts_(o, "[]byte");
				else if (go_only(o, a, ar->type) != 0)
					return fail(err, errlen, it->name, ar->type);
			}
			puts_(o, ")\n");
		}
	}
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		if (it->kind == API_SECTION)
			putv(o, "\n// ---- ", it->title, " ----\n", NULL);
		else if (it->kind == API_CALL && strcmp(it->name, "tuya_free_string") == 0)
			putv(o, "\n// FreeString is tuya_free_string: ", it->summary ? it->summary : "",
			    " (this layer frees the strings it returns already).\n"
			    "func FreeString(str unsafe.Pointer) {\n\tC.tuya_free_string((*C.char)(str))\n}\n", NULL);
		else if (it->kind == API_CALL && call(o, a, it, err, errlen) != 0)
			return -1;
	}
	return 0;
}

int
bind_gocb(struct out *o, const struct api *a, char *err, size_t errlen)
{
	size_t i, j;

	putv(o,
	    "// The trampolines that carry libseatuya's callbacks to Go functions.\n"
	    "// cgo allows //export only in a file whose preamble defines nothing.\n"
	    "//\n"
	    "// ", bind_made(), "\n"
	    "// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.\n"
	    "package raw\n"
	    "\n"
	    "/*\n"
	    "#include <seatuya/seatuya.h>\n"
	    "*/\n"
	    "import \"C\"\n"
	    "\n"
	    "import (\n"
	    "\t\"fmt\"\n"
	    "\t\"os\"\n"
	    "\t\"runtime/cgo\"\n"
	    "\t\"unsafe\"\n"
	    ")\n",
	    NULL);
	for (i = 0; i < a->nitems; i++) {
		const struct api_item *it = &a->items[i];
		int ctx = -1, sep = 0;
		if (it->kind != API_CALLBACK)
			continue;
		if (strcmp(it->returns, "void") != 0)
			return fail(err, errlen, it->name, it->returns);
		for (j = 0; j < it->nargs; j++)
			if (bind_is(&it->args[j], "ctx"))
				ctx = (int)j;
		if (ctx < 0) {
			snprintf(err, errlen, "gocb: %s: a callback without a context", it->name);
			return -1;
		}
		putv(o, "\n//export seatuyaGo_", it->name, "\nfunc seatuyaGo_", it->name, "(", NULL);
		for (j = 0; j < it->nargs; j++) {
			const struct api_arg *ar = &it->args[j];
			if (j)
				puts_(o, ", ");
			ident(o, ar->name);
			puts_(o, " ");
			if (bind_is(ar, "bytes"))
				puts_(o, "*C.uchar");
			else if (cg_only(o, a, ar->type) != 0)
				return fail(err, errlen, it->name, ar->type);
		}
		putv(o, ") {\n\te := cgo.Handle(uintptr(", NULL);
		ident(o, it->args[ctx].name);
		puts_(o, ")).Value().(*entry)\n\tdefer func() {\n\t\tif p := recover(); p != nil {\n"
		    "\t\t\tfmt.Fprintln(os.Stderr, \"seatuya/raw: a callback panicked:\", p) // it must not cross into C\n"
		    "\t\t}\n\t}()\n\te.fn.(");
		bind_camel(o, it->name);
		puts_(o, ")(");
		for (j = 0; j < it->nargs; j++) {
			const struct api_arg *ar = &it->args[j];
			if (bind_is(ar, "len"))
				continue;
			if (sep)
				puts_(o, ", ");
			sep = 1;
			if ((int)j == ctx)
				puts_(o, "e.ctx");
			else if (bind_is(ar, "bytes")) {
				puts_(o, "C.GoBytes(unsafe.Pointer(");
				ident(o, ar->name);
				puts_(o, "), ");
				ident(o, it->args[j + 1].name);
				puts_(o, ")");
			} else {
				go_only(o, a, ar->type);
				puts_(o, "(");
				ident(o, ar->name);
				puts_(o, ")");
			}
		}
		puts_(o, ")\n}\n");
	}
	return 0;
}
