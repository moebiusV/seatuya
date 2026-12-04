/*
 * out.c -- a growing string, for genapi and the bindings it writes.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "out.h"

void
put(struct out *o, const char *s, size_t n)
{
	if (o->len + n + 1 > o->cap) {
		size_t cap = o->cap ? o->cap : 4096;
		char *p;
		while (o->len + n + 1 > cap)
			cap *= 2;
		if ((p = realloc(o->s, cap)) == NULL) {
			perror("genapi");
			exit(1);
		}
		o->s = p;
		o->cap = cap;
	}
	memcpy(o->s + o->len, s, n);
	o->len += n;
	o->s[o->len] = '\0';
}

void
puts_(struct out *o, const char *s)
{
	put(o, s, strlen(s));
}

void
putv(struct out *o, ...)
{
	va_list ap;
	const char *s;

	va_start(ap, o);
	while ((s = va_arg(ap, const char *)) != NULL)
		puts_(o, s);
	va_end(ap);
}

void
pad(struct out *o, size_t n)
{
	while (n-- > 0)
		put(o, " ", 1);
}

void
putd(struct out *o, long v)
{
	char b[32];
	int n = snprintf(b, sizeof b, "%ld", v);
	put(o, b, (size_t)n);
}
