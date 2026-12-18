/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * tuya_conf.c -- seatuya.conf and tinytuya.json: the handle, its values and
 * its error, for the parsers that hbnf generates (seatuya_conf.c,
 * tinytuya_conf.c).  Nothing here parses: the grammars have checked every
 * token this file turns into a value.
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "seatuya.h"
#include "seatuya_plat.h"
#include "tuya_conf_internal.h"
#include "sa.h"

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
	int status;                      /* with error: TUYA_ERR_IO or _PROTOCOL */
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
	tuya_sa_t why = { 0 }, msg = { 0 };
	size_t line = 1, col = 1;
	const char *s;

	tuya_sa_printf(&why, fmt, arg);
	tuya_sa_cats(&msg, path);
	tuya_sa_catc(&msg, ':');
	if (at != NULL && text != NULL && at >= text &&
	    at <= text + strlen(text)) {
		for (s = text; s < at; s++) {
			if (*s == '\n') {
				line++;
				col = 1;
			} else
				col++;
		}
		tuya_sa_catu(&msg, line);
		tuya_sa_catc(&msg, ':');
		tuya_sa_catu(&msg, col);
		tuya_sa_cats(&msg, ": ");
	} else
		tuya_sa_catc(&msg, ' ');
	tuya_sa_catb(&msg, why.s ? why.s : "", why.len);
	set_error(conf, msg.s);
	tuya_sa_free(&why);
	tuya_sa_free(&msg);
	conf->status = TUYA_ERR_PROTOCOL;
	return 1;
}

int
tuya_conf_fail_parse(tuya_conf_t *conf, const char *path, size_t line,
    size_t col, const char *msg)
{
	tuya_sa_t out = { 0 };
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
	tuya_sa_cats(&out, path);
	tuya_sa_catc(&out, ':');
	tuya_sa_catu(&out, line);
	tuya_sa_catc(&out, ':');
	tuya_sa_catu(&out, col);
	tuya_sa_cats(&out, ": ");
	tuya_sa_cats(&out, m);
	set_error(conf, out.s);
	tuya_sa_free(&out);
	conf->status = TUYA_ERR_PROTOCOL;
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
		conf->status = TUYA_ERR_IO;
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
		conf->status = TUYA_ERR_IO;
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

/*
 * where seatuya.conf usually is (seatuya.conf(5)), allocated:
 * $XDG_CONFIG_HOME/seatuya/seatuya.conf, or ~/.config/seatuya/seatuya.conf
 * when XDG_CONFIG_HOME is unset, empty or not an absolute path; NULL when
 * HOME is needed and unset, or on no memory
 */
static char *
usual_conf(void)
{
	const char *xdg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	const char *base, *tail;
	size_t nb, nt;
	char *p;

	if (xdg != NULL && xdg[0] == '/') {
		base = xdg;
		tail = "/seatuya/seatuya.conf";
	} else if (home != NULL && home[0] != '\0') {
		base = home;
		tail = "/.config/seatuya/seatuya.conf";
	} else
		return NULL;
	nb = strlen(base);
	nt = strlen(tail);
	if (nb > SIZE_MAX - nt - 1 || (p = malloc(nb + nt + 1)) == NULL)
		return NULL;
	memcpy(p, base, nb);
	memcpy(p + nb, tail, nt + 1);
	return p;
}

/* the file at PATH read by WALK; PATH NULL or "": the usual seatuya.conf
   when USUAL is NULL, else USUAL */
static tuya_conf_t *
load(const char *path, const char *usual,
    int (*walk)(tuya_conf_t *, const char *, const char *))
{
	tuya_conf_t *conf = calloc(1, sizeof(*conf));
	char *text, *found = NULL;

	if (conf == NULL)
		return NULL;
	conf->tail = &conf->values;
	if (path == NULL || path[0] == '\0') {
		if (usual != NULL)
			path = usual;
		else if ((path = found = usual_conf()) == NULL) {
			set_error(conf, "seatuya.conf: neither XDG_CONFIG_HOME (absolute) nor HOME is set");
			conf->status = TUYA_ERR_IO;
			return conf;
		}
	}
	if ((text = read_file(conf, path)) != NULL) {
		walk(conf, path, text);
		free(text);
	}
	free(found);
	return conf;
}

/* the code for a load: OK when read, else why not */
static int
loaded(tuya_conf_t *conf, tuya_conf_t **out)
{
	*out = conf;
	if (conf == NULL)
		return TUYA_ERR_NOMEM;
	if (conf->error == NULL)
		return TUYA_OK;
	return conf->status != 0 ? conf->status : TUYA_ERR_IO;
}

int
tuya_conf_load(const char *path, tuya_conf_t **out)
{
	if (out == NULL)
		return TUYA_ERR_INVAL;
	return loaded(load(path, NULL, tuya_conf_walk_toml), out);
}

int
tuya_conf_load_tinytuya(const char *path, tuya_conf_t **out)
{
	if (out == NULL)
		return TUYA_ERR_INVAL;
	return loaded(load(path, "tinytuya.json", tuya_conf_walk_json), out);
}

int
tuya_conf_error(const tuya_conf_t *conf, const char **out)
{
	if (out == NULL)
		return TUYA_ERR_INVAL;
	*out = "";
	if (conf == NULL)
		return TUYA_ERR_STATE;
	if (conf->error == NULL)
		return TUYA_OK;
	*out = conf->error;
	return conf->status != 0 ? conf->status : TUYA_ERR_IO;
}

int
tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key,
    const char **out)
{
	struct tuya_conf_value *v;

	if (out == NULL)
		return TUYA_ERR_INVAL;
	*out = "";
	if (conf == NULL)
		return TUYA_ERR_STATE;
	if (key == NULL)
		return TUYA_ERR_INVAL;
	for (v = conf->values; v != NULL; v = v->next)
		if (strcmp(v->key, key) == 0 &&
		    (table == NULL ? v->table == NULL :
		    v->table != NULL && strcmp(v->table, table) == 0)) {
			*out = v->value;
			return TUYA_OK;
		}
	return TUYA_ERR_ABSENT;
}

/* VALUE as a TOML basic string, quotes included; malloc'd */
static char *
toml_quote(const char *s)
{
	tuya_sa_t out = { 0 };
	const char *p;

	tuya_sa_catc(&out, '"');
	for (p = s; *p != '\0'; p++) {
		unsigned char c = (unsigned char)*p;

		if (c == '"' || c == '\\') {
			tuya_sa_catc(&out, '\\');
			tuya_sa_catc(&out, (char)c);
		} else if (c == '\n') {
			tuya_sa_cats(&out, "\\n");
		} else if (c == '\t') {
			tuya_sa_cats(&out, "\\t");
		} else if (c < 0x20 || c == 0x7f) {
			tuya_sa_cats(&out, "\\u");
			tuya_sa_catx4(&out, c, 1);
		} else {
			tuya_sa_catc(&out, (char)c);
		}
	}
	tuya_sa_catc(&out, '"');
	return out.s;
}

/* the two lists hold the same table, key and value, in the same order,
   except that the one value at WHICH (counted from 0) is WANT in B */
static int
same_but(const tuya_conf_t *a, const tuya_conf_t *b, size_t which,
    const char *want)
{
	const struct tuya_conf_value *x = a->values, *y = b->values;
	size_t i;

	for (i = 0; x != NULL && y != NULL; i++, x = x->next, y = y->next) {
		if ((x->table == NULL) != (y->table == NULL) ||
		    (x->table != NULL && strcmp(x->table, y->table) != 0) ||
		    strcmp(x->key, y->key) != 0 ||
		    strcmp(i == which ? want : x->value, y->value) != 0)
			return 0;
	}
	return x == NULL && y == NULL;
}

int
tuya_conf_set(const char *path, const char *table, const char *key,
    const char *value)
{
	tuya_conf_t *conf, *chk;
	struct tuya_conf_value *v;
	char *text, *found = NULL, *quoted, *out = NULL;
	size_t which = 0;
	int rc;

	if (table == NULL || key == NULL || value == NULL)
		return TUYA_ERR_INVAL;
	if ((conf = calloc(1, sizeof(*conf))) == NULL)
		return TUYA_ERR_NOMEM;
	conf->tail = &conf->values;
	if (path == NULL || path[0] == '\0') {
		if ((path = found = usual_conf()) == NULL) {
			tuya_conf_free(conf);
			return TUYA_ERR_IO;
		}
	}
	if ((text = read_file(conf, path)) == NULL) {
		rc = conf->status != 0 ? conf->status : TUYA_ERR_IO;
		goto done;
	}
	if (tuya_conf_walk_toml(conf, path, text) != 0) {
		rc = TUYA_ERR_PROTOCOL;       /* not good: never rewritten */
		goto done;
	}
	for (v = conf->values; v != NULL; v = v->next, which++)
		if (strcmp(v->key, key) == 0 && v->table != NULL &&
		    strcmp(v->table, table) == 0)
			break;
	if (v == NULL) {
		rc = TUYA_ERR_ABSENT;
		goto done;
	}
	if ((quoted = toml_quote(value)) == NULL) {
		rc = TUYA_ERR_NOMEM;
		goto done;
	}
	rc = tuya_conf_emit_toml(text, table, key, quoted, &out);
	free(quoted);
	if (rc != 0) {
		rc = rc == 2 ? TUYA_ERR_NOMEM : TUYA_ERR_PROTOCOL;
		goto done;
	}
	/* read what was written once more: it must be the file as it was,
	   but for this one value */
	if ((chk = calloc(1, sizeof(*chk))) == NULL) {
		rc = TUYA_ERR_NOMEM;
		goto done;
	}
	chk->tail = &chk->values;
	if (tuya_conf_walk_toml(chk, path, out) != 0 ||
	    !same_but(conf, chk, which, value))
		rc = TUYA_ERR_PROTOCOL;
	else if (tuya_plat_write_file(path, out, strlen(out)) != 0)
		rc = TUYA_ERR_IO;
	else
		rc = TUYA_OK;
	tuya_conf_free(chk);
done:
	free(out);
	free(text);
	free(found);
	tuya_conf_free(conf);
	return rc;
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
