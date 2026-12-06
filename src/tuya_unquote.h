/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef TUYA_UNQUOTE_H
#define TUYA_UNQUOTE_H

/*
 * tuya_unquote.h -- the values of string tokens, for the parsers hbnf
 * generates: the library's (tuya_conf_internal.h includes this) and
 * tools/genapi's.  Not installed.
 */

#include <stddef.h>

/*
 * The value of a string token, quotes included, that the grammar has checked:
 * TOML basic ("...", """..."""), with its escapes, or literal ('...',
 * '''...'''), as written; or JSON ("..."), with its escapes and surrogate
 * pairs.  A new string, NUL-terminated; a \u0000 ends it.
 */
char *tuya_conf_unquote(const char *s, size_t n);

/* A copy of N bytes of S, NUL-terminated. */
char *tuya_conf_strndup(const char *s, size_t n);

#endif /* TUYA_UNQUOTE_H */
