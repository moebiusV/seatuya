/*
 * sa.c -- counted strings that grow (djb's stralloc, in seatuya's names),
 * and allocation that aborts when memory runs out.  See sa.h.
 *
 * Carved unchanged out of seatuya2's devmodel.c on 2026-12-03: the core
 * needs these and not the device model around them.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "sa.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* out of memory: the one error a library call cannot return from here */
static void
oom(void)
{
	fputs("seatuya: out of memory\n", stderr);
	abort();
}

void *
tuya_xrealloc(void *p, size_t n)
{
	p = realloc(p, n ? n : 1);
	if (!p)
		oom();
	return p;
}

char *
tuya_xstrndup(const char *s, size_t n)
{
	char *d = tuya_xrealloc(NULL, n + 1);
	memcpy(d, s, n);
	d[n] = '\0';
	return d;
}

char *
tuya_xstrdup(const char *s)
{
	return s ? tuya_xstrndup(s, strlen(s)) : NULL;
}

void *
tuya_grow(void *p, size_t *cap, size_t n, size_t size)
{
	if (n < *cap)
		return p;
	size_t c = *cap ? *cap : 4;
	if (c > SIZE_MAX / 2 / (size ? size : 1))
		oom();
	*cap = c * 2;
	return tuya_xrealloc(p, *cap * size);
}

void
tuya_sa_ready(tuya_sa_t *a, size_t more)
{
	if (more >= SIZE_MAX / 2 - a->len)
		oom();
	size_t need = a->len + more + 1;
	if (need <= a->cap)
		return;
	size_t cap = a->cap ? a->cap : 256;
	while (cap < need)
		cap *= 2;
	a->s = tuya_xrealloc(a->s, cap);
	a->cap = cap;
}

void
tuya_sa_catb(tuya_sa_t *a, const char *p, size_t n)
{
	tuya_sa_ready(a, n);
	if (n)
		memcpy(a->s + a->len, p, n);
	a->len += n;
	a->s[a->len] = '\0';
}

void
tuya_sa_cats(tuya_sa_t *a, const char *p)
{
	tuya_sa_catb(a, p, strlen(p));
}

void
tuya_sa_catc(tuya_sa_t *a, char c)
{
	tuya_sa_catb(a, &c, 1);
}

void
tuya_sa_printf(tuya_sa_t *a, const char *fmt, ...)
{
	va_list ap;
	char probe[1];
	va_start(ap, fmt);
	int n = vsnprintf(probe, sizeof probe, fmt, ap);
	va_end(ap);
	if (n < 0)
		oom();   /* only an encoding error or ENOMEM: no format here is bad */
	tuya_sa_ready(a, (size_t)n);
	va_start(ap, fmt);
	vsnprintf(a->s + a->len, (size_t)n + 1, fmt, ap);
	va_end(ap);
	a->len += (size_t)n;
}

void
tuya_sa_free(tuya_sa_t *a)
{
	free(a->s);
	a->s = NULL;
	a->len = a->cap = 0;
}
