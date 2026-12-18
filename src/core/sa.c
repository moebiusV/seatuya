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

#include <ctype.h>
#include <limits.h>
#include <locale.h>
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
tuya_sa_copyb(tuya_sa_t *a, const char *p, size_t n)
{
	a->len = 0;
	tuya_sa_catb(a, p, n);
}

void
tuya_sa_copys(tuya_sa_t *a, const char *p)
{
	a->len = 0;
	tuya_sa_cats(a, p);
}

void
tuya_sa_catu(tuya_sa_t *a, unsigned long long v)
{
	char d[32];
	size_t n = 0;

	do {
		d[n++] = (char)('0' + v % 10);
		v /= 10;
	} while (v != 0);
	while (n > 0)
		tuya_sa_catc(a, d[--n]);
}

void
tuya_sa_cati(tuya_sa_t *a, long long v)
{
	unsigned long long uv;

	if (v < 0) {
		tuya_sa_catc(a, '-');
		uv = (unsigned long long)(-(v + 1)) + 1u;
	} else {
		uv = (unsigned long long)v;
	}
	tuya_sa_catu(a, uv);
}

void
tuya_sa_catx4(tuya_sa_t *a, unsigned v, int upper)
{
	const char *H = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	char hex[4];

	hex[0] = H[(v >> 12) & 0xf];
	hex[1] = H[(v >> 8) & 0xf];
	hex[2] = H[(v >> 4) & 0xf];
	hex[3] = H[v & 0xf];
	tuya_sa_catb(a, hex, sizeof hex);
}

void
tuya_sa_cathex(tuya_sa_t *a, const unsigned char *p, size_t n, int upper)
{
	const char *H = upper ? "0123456789ABCDEF" : "0123456789abcdef";

	for (size_t i = 0; i < n; i++) {
		char b[2] = { H[(p[i] >> 4) & 0xf], H[p[i] & 0xf] };
		tuya_sa_catb(a, b, sizeof b);
	}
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

/* ---- numbers, in every locale ---- */

static const char *
point(size_t *len)
{
	const struct lconv *lc = localeconv();
	const char *dp = lc && lc->decimal_point && *lc->decimal_point ? lc->decimal_point : ".";
	*len = strlen(dp);
	return dp;
}

double
tuya_strtod(const char *s, char **end)
{
	size_t dl;
	const char *dp = point(&dl);
	if (dl == 1 && dp[0] == '.')
		return strtod(s, end);
	/* the numeric prefix with the point the locale means */
	char buf[400];
	size_t n = 0, i = 0;
	while (s[i] && n + dl + 1 < sizeof buf) {
		unsigned char c = (unsigned char)s[i];
		if (c == '.') {
			memcpy(buf + n, dp, dl);
			n += dl;
		} else if (isalnum(c) || c == '+' || c == '-' || c == ' ' || c == '\t') {
			buf[n++] = (char)c;
		} else {
			break;
		}
		i++;
	}
	buf[n] = '\0';
	char *e;
	double v = strtod(buf, &e);
	if (end) {
		/* the offset in S of the offset E - BUF in BUF */
		size_t used = (size_t)(e - buf), b = 0, k = 0;
		while (b < used && s[k]) {
			b += s[k] == '.' ? dl : 1;
			k++;
		}
		*end = (char *)s + k;
	}
	return v;
}

int
tuya_snprintf_e(char *buf, size_t cap, int prec, double x)
{
	int n = snprintf(buf, cap, "%.*e", prec, x);
	size_t dl;
	const char *dp = point(&dl);
	if (n < 0 || (dl == 1 && dp[0] == '.') || (size_t)n >= cap)
		return n;
	char *at = strstr(buf, dp);
	if (at) {
		*at = '.';
		memmove(at + 1, at + dl, strlen(at + dl) + 1);
		n -= (int)(dl - 1);
	}
	return n;
}
