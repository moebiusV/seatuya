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
