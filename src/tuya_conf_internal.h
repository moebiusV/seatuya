/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef TUYA_CONF_INTERNAL_H
#define TUYA_CONF_INTERNAL_H

/*
 * tuya_conf_internal.h -- what the generated parsers of seatuya.conf and
 * tinytuya.json (seatuya_conf.c, tinytuya_conf.c, from grammars/) share with
 * tuya_conf.c.  Not installed.
 */

#include <stddef.h>
#include "seatuya.h"
#include "tuya_unquote.h"   /* tuya_conf_unquote, tuya_conf_strndup */

/*
 * Walk the text of PATH, already read, into CONF: 0 when it is good, else
 * nonzero with CONF's error set.  Each is in the C block of its grammar.
 */
int tuya_conf_walk_toml(tuya_conf_t *conf, const char *path, const char *text);
int tuya_conf_walk_json(tuya_conf_t *conf, const char *path, const char *text);

/*
 * The tree of TEXT (already read by tuya_conf_walk_toml) written out again
 * into *OUT (malloc'd), with the value of KEY in [TABLE] replaced by QUOTED,
 * a TOML string with its quotes.  0: written; 1: does not parse; 2: no
 * memory; 3: KEY is not in [TABLE].  In the grammar of seatuya.conf.
 */
int tuya_conf_emit_toml(const char *text, const char *table, const char *key,
    const char *quoted, char **out);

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

#endif /* TUYA_CONF_INTERNAL_H */
