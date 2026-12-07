/*
 * tool.c -- see tool.h.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "tool.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

void
die(const char *fmt, ...)
{
	va_list ap;
	fflush(stdout);
	fputs("seatuya: ", stderr);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
	exit(1);
}

void
write_file(const char *path, const tuya_sa_t *a)
{
	tuya_sa_t tmp = { 0 };
	const char *slash = strrchr(path, '/');
	if (slash)
		tuya_sa_catb(&tmp, path, (size_t)(slash - path + 1));
	tuya_sa_cats(&tmp, ".devtmp.XXXXXX");
	int fd = mkstemp(tmp.s);
	if (fd < 0)
		die("%s: %s", tmp.s, strerror(errno));
	/* mkstemp makes it 0600: give it the mode a new file would have */
	mode_t mask = umask(0);
	umask(mask);
	if (fchmod(fd, 0666 & ~mask) != 0)
		die("%s: %s", tmp.s, strerror(errno));
	FILE *f = fdopen(fd, "wb");
	if (!f)
		die("%s: %s", tmp.s, strerror(errno));
	if (a->len && fwrite(a->s, 1, a->len, f) != a->len)
		die("%s: %s", tmp.s, strerror(errno));
	if (fclose(f) != 0)
		die("%s: %s", tmp.s, strerror(errno));
	if (rename(tmp.s, path) != 0)
		die("%s: %s", path, strerror(errno));
	tuya_sa_free(&tmp);
}
