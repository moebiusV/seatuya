/*
 * out.h -- a growing string, for genapi and the bindings it writes.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef SEATUYA_TOOLS_OUT_H
#define SEATUYA_TOOLS_OUT_H

#include <stddef.h>

struct out {
	char *s;
	size_t len, cap;
};

/* append N bytes of S; on no memory, say so and exit 1 */
void put(struct out *o, const char *s, size_t n);
/* append the string S */
void puts_(struct out *o, const char *s);
/* append the strings given, up to a NULL */
void putv(struct out *o, ...);
/* append N spaces */
void pad(struct out *o, size_t n);
/* append V in decimal */
void putd(struct out *o, long v);

#endif /* SEATUYA_TOOLS_OUT_H */
