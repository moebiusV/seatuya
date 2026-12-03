/*
 * tuya_conf.c -- seatuya.conf and tinytuya.json: the handle, its values and
 * its error, for the parsers that hbnf generates (seatuya_conf.c,
 * tinytuya_conf.c).  Nothing here parses: the grammars have checked every
 * token this file turns into a value.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "seatuya.h"
#include "tuya_conf_internal.h"

struct tuya_conf_value {
	char *table;            /* NULL: no table */
	char *key;
	char *value;
	struct tuya_conf_value *next;
};

struct tuya_conf {
	struct tuya_conf_value *values;  /* in the order of the file */
	struct tuya_conf_value **tail;
	char *error;                     /* NULL: read */
};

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
drop_values(tuya_conf_t *conf)
{
	struct tuya_conf_value *v, *next;

	for (v = conf->values; v != NULL; v = next) {
		next = v->next;
		free(v->table);
		free(v->key);
		free(v->value);
		free(v);
	}
	conf->values = NULL;
	conf->tail = &conf->values;
}

void
tuya_conf_put(tuya_conf_t *conf, const char *table, const char *key,
    char *value)
{
	struct tuya_conf_value *v = xalloc(sizeof(*v));

	v->table = table ? tuya_conf_strndup(table, strlen(table)) : NULL;
	v->key = tuya_conf_strndup(key, strlen(key));
	v->value = value;
	*conf->tail = v;
	conf->tail = &v->next;
}

static void
set_error(tuya_conf_t *conf, const char *msg)
{
	free(conf->error);
	conf->error = tuya_conf_strndup(msg, strlen(msg));
	drop_values(conf);
}

int
tuya_conf_fail(tuya_conf_t *conf, const char *path, const char *text,
    const char *at, const char *fmt, const char *arg)
{
	char why[512], msg[1024];
	size_t line = 1, col = 1;
	const char *s;

	snprintf(why, sizeof(why), fmt, arg);
	if (at != NULL && text != NULL && at >= text &&
	    at <= text + strlen(text)) {
		for (s = text; s < at; s++) {
			if (*s == '\n') {
				line++;
				col = 1;
			} else
				col++;
		}
		snprintf(msg, sizeof(msg), "%s:%zu:%zu: %s", path, line, col,
		    why);
	} else
		snprintf(msg, sizeof(msg), "%s: %s", path, why);
	set_error(conf, msg);
	return 1;
}

int
tuya_conf_fail_parse(tuya_conf_t *conf, const char *path, size_t line,
    size_t col, const char *msg)
{
	char out[1536];
	const char *m = msg;

	/* the parser's message begins with its own LINE:COL...: place */
	while (*m >= '0' && *m <= '9') {
		while (*m >= '0' && *m <= '9')
			m++;
		if (*m == ':')
			m++;
	}
	if (m != msg && *m == ' ')
		m++;
	snprintf(out, sizeof(out), "%s:%zu:%zu: %s", path, line, col, m);
	set_error(conf, out);
	return 1;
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

/* PATH's text, NUL-terminated, or NULL with CONF's error set */
static char *
read_file(tuya_conf_t *conf, const char *path)
{
	FILE *fp;
	char *text = NULL, *t;
	size_t len = 0, cap = 0, n;

	if ((fp = fopen(path, "rb")) == NULL) {
		tuya_conf_fail(conf, path, NULL, NULL, "%s", strerror(errno));
		return NULL;
	}
	do {
		if (cap - len < 4096) {
			cap = cap ? cap * 2 : 8192;
			if ((t = realloc(text, cap)) == NULL) {
				perror("seatuya");
				abort();
			}
			text = t;
		}
		n = fread(text + len, 1, cap - len - 1, fp);
		len += n;
	} while (n > 0);
	text[len] = '\0';
	if (ferror(fp)) {
		tuya_conf_fail(conf, path, NULL, NULL, "%s", "cannot be read");
		fclose(fp);
		free(text);
		return NULL;
	}
	fclose(fp);
	if (memchr(text, '\0', len) != NULL) {
		tuya_conf_fail(conf, path, NULL, NULL, "%s", "holds a NUL byte");
		free(text);
		return NULL;
	}
	return text;
}

static tuya_conf_t *
load(const char *path,
    int (*walk)(tuya_conf_t *, const char *, const char *))
{
	tuya_conf_t *conf = calloc(1, sizeof(*conf));
	char *text;

	if (conf == NULL)
		return NULL;
	conf->tail = &conf->values;
	if ((text = read_file(conf, path)) != NULL) {
		walk(conf, path, text);
		free(text);
	}
	return conf;
}

tuya_conf_t *
tuya_conf_load(const char *path)
{
	return load(path, tuya_conf_walk_toml);
}

tuya_conf_t *
tuya_conf_load_tinytuya(const char *path)
{
	return load(path, tuya_conf_walk_json);
}

const char *
tuya_conf_error(const tuya_conf_t *conf)
{
	return conf == NULL ? "out of memory" : conf->error;
}

const char *
tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key)
{
	struct tuya_conf_value *v;

	if (conf == NULL || key == NULL)
		return NULL;
	for (v = conf->values; v != NULL; v = v->next)
		if (strcmp(v->key, key) == 0 &&
		    (table == NULL ? v->table == NULL :
		    v->table != NULL && strcmp(v->table, table) == 0))
			return v->value;
	return NULL;
}

void
tuya_conf_free(tuya_conf_t *conf)
{
	if (conf == NULL)
		return;
	drop_values(conf);
	free(conf->error);
	free(conf);
}
