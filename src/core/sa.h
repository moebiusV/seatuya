/*
 * sa.h -- counted strings that grow, and allocation that aborts when memory
 * runs out, for the core.  Internal to the library (not installed).
 *
 * Carved unchanged out of seatuya2's devmodel.h on 2026-12-03.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef SA_H
#define SA_H

#include <stddef.h>

typedef struct tuya_sa {
	char *s;
	size_t len, cap;
} tuya_sa_t;

void tuya_sa_ready(tuya_sa_t *a, size_t more);
void tuya_sa_catb(tuya_sa_t *a, const char *p, size_t n);
void tuya_sa_cats(tuya_sa_t *a, const char *p);
void tuya_sa_catc(tuya_sa_t *a, char c);
void tuya_sa_copyb(tuya_sa_t *a, const char *p, size_t n);
void tuya_sa_copys(tuya_sa_t *a, const char *p);
void tuya_sa_catu(tuya_sa_t *a, unsigned long long v);
void tuya_sa_cati(tuya_sa_t *a, long long v);
void tuya_sa_catx4(tuya_sa_t *a, unsigned v, int upper);
void tuya_sa_cathex(tuya_sa_t *a, const unsigned char *p, size_t n, int upper);
void tuya_sa_printf(tuya_sa_t *a, const char *fmt, ...);
void tuya_sa_free(tuya_sa_t *a);

/* strtod, and the %e form of snprintf, with "." as the decimal point whatever the
   program's locale (a program that called setlocale for a language that writes
   55,5 must not change what a model or a value means); the end is as strtod's */
double tuya_strtod(const char *s, char **end);
int tuya_snprintf_e(char *buf, size_t cap, int prec, double x);

void *tuya_xrealloc(void *p, size_t n);
char *tuya_xstrdup(const char *s);
char *tuya_xstrndup(const char *s, size_t n);
/* grow an array of SIZE-byte items to hold item N */
void *tuya_grow(void *p, size_t *cap, size_t n, size_t size);

#endif /* SA_H */
