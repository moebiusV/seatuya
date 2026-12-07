/*
 * tool.h -- what the build's tools share beyond the library's model code:
 * fatal errors, and writing a file by way of a temporary name.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef TOOL_H
#define TOOL_H

#include "devmodel.h"

/* print "seatuya: ..." and exit 1 */
void die(const char *fmt, ...);
/* write A to PATH: a temporary file made by mkstemp in PATH's directory,
   then a rename; any error is fatal */
void write_file(const char *path, const tuya_sa_t *a);

#endif /* TOOL_H */
