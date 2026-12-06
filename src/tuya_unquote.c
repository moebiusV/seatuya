/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * tuya_unquote.c -- the values of TOML's and JSON's string tokens, for the
 * parsers hbnf generates: the library's (seatuya.conf, tinytuya.json) and
 * tools/genapi's (api/seatuya.api).  Moved out of tuya_conf.c on 2026-12-03
 * so that both build it; nothing in it changed.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tuya_unquote.h"

static void *
xalloc(size_t n)
{
	void *p = calloc(1, n);

	if (p == NULL) {
		perror("seatuya");
		abort();
	}
	return p;
}

char *
tuya_conf_strndup(const char *s, size_t n)
{
	char *d = xalloc(n + 1);

	memcpy(d, s, n);
	return d;
}

static void
put_utf8(char **o, unsigned long c)
{
	unsigned char *u = (unsigned char *)*o;

	if (c < 0x80)
		*u++ = c;
	else if (c < 0x800) {
		*u++ = 0xC0 | c >> 6;
		*u++ = 0x80 | (c & 0x3F);
	} else if (c < 0x10000) {
		*u++ = 0xE0 | c >> 12;
		*u++ = 0x80 | (c >> 6 & 0x3F);
		*u++ = 0x80 | (c & 0x3F);
	} else {
		*u++ = 0xF0 | c >> 18;
		*u++ = 0x80 | (c >> 12 & 0x3F);
		*u++ = 0x80 | (c >> 6 & 0x3F);
		*u++ = 0x80 | (c & 0x3F);
	}
	*o = (char *)u;
}

static unsigned long
hex(const char *p, int k)
{
	unsigned long c = 0;
	int i;

	for (i = 0; i < k; i++)
		c = c * 16 + (p[i] <= '9' ? p[i] - '0' : (p[i] | 0x20) - 'a' + 10);
	return c;
}

char *
tuya_conf_unquote(const char *s, size_t n)
{
	int basic = s[0] == '"';
	int multi = n >= 6 && s[1] == s[0] && s[2] == s[0];
	size_t q = multi ? 3 : 1;
	const char *p = s + q, *e = s + n - q;
	char *out = xalloc(n + 1), *o = out;  /* a value is never longer */
	unsigned long c, lo;

	if (multi && p < e && *p == '\n')
		p++;
	else if (multi && p + 1 < e && p[0] == '\r' && p[1] == '\n')
		p += 2;
	while (p < e) {
		if (!basic || *p != '\\') {
			*o++ = *p++;
			continue;
		}
		switch (*++p) {
		case 'b': *o++ = '\b'; p++; break;
		case 't': *o++ = '\t'; p++; break;
		case 'n': *o++ = '\n'; p++; break;
		case 'f': *o++ = '\f'; p++; break;
		case 'r': *o++ = '\r'; p++; break;
		case '"': *o++ = '"'; p++; break;
		case '\\': *o++ = '\\'; p++; break;
		case '/': *o++ = '/'; p++; break;
		case 'U':
			put_utf8(&o, hex(p + 1, 8));
			p += 9;
			break;
		case 'u':
			c = hex(p + 1, 4);
			p += 5;
			/* JSON writes a character above U+FFFF as a surrogate pair */
			if (c >= 0xD800 && c < 0xDC00 && e - p >= 6 && p[0] == '\\' &&
			    p[1] == 'u' && (lo = hex(p + 2, 4)) >= 0xDC00 && lo < 0xE000) {
				c = 0x10000 + ((c - 0xD800) << 10) + (lo - 0xDC00);
				p += 6;
			}
			put_utf8(&o, c);
			break;
		default:  /* TOML: a backslash at the end of a line */
			while (p < e && (*p == ' ' || *p == '\t' || *p == '\r' ||
			    *p == '\n'))
				p++;
		}
	}
	*o = '\0';
	return out;
}
