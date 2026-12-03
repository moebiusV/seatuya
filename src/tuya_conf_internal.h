#ifndef TUYA_CONF_INTERNAL_H
#define TUYA_CONF_INTERNAL_H

/*
 * tuya_conf_internal.h -- what the generated parsers of seatuya.conf and
 * tinytuya.json (seatuya_conf.c, tinytuya_conf.c, from grammars/) share with
 * tuya_conf.c.  Not installed.
 */

#include <stddef.h>
#include "seatuya.h"

/*
 * Walk the text of PATH, already read, into CONF: 0 when it is good, else
 * nonzero with CONF's error set.  Each is in the C block of its grammar.
 */
int tuya_conf_walk_toml(tuya_conf_t *conf, const char *path, const char *text);
int tuya_conf_walk_json(tuya_conf_t *conf, const char *path, const char *text);

/* Keep VALUE (which CONF now owns) as KEY in TABLE (NULL: no table). */
void tuya_conf_put(tuya_conf_t *conf, const char *table, const char *key,
    char *value);

/*
 * Set CONF's error to "PATH:LINE:COL: " and FMT with ARG, the place being AT,
 * a pointer into TEXT (or NULL: no place); returns 1.
 */
int tuya_conf_fail(tuya_conf_t *conf, const char *path, const char *text,
    const char *at, const char *fmt, const char *arg);

/*
 * The same for a parser's own message, which begins with its own
 * LINE:COL...: place; LINE and COL replace it.
 */
int tuya_conf_fail_parse(tuya_conf_t *conf, const char *path, size_t line,
    size_t col, const char *msg);

/*
 * The value of a string token, quotes included, that the grammar has checked:
 * TOML basic ("...", """..."""), with its escapes, or literal ('...',
 * '''...'''), as written; or JSON ("..."), with its escapes and surrogate
 * pairs.  A new string, NUL-terminated; a \u0000 ends it.
 */
char *tuya_conf_unquote(const char *s, size_t n);

/* A copy of N bytes of S, NUL-terminated. */
char *tuya_conf_strndup(const char *s, size_t n);

#endif /* TUYA_CONF_INTERNAL_H */
