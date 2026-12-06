/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * fuzz_conf.c -- a libFuzzer target for the two configuration readers,
 * seatuya.conf (TOML) and tinytuya.json, and the unquoting behind them
 * (POLICIES 6.7).  The first byte chooses the format; the rest is the
 * file, written to a temporary file and read by tuya_conf_load or
 * tuya_conf_load_tinytuya, then queried and freed.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include <seatuya.h>

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static char path[] = "/tmp/fuzz_conf.XXXXXX";
static int fd = -1;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	tuya_conf_t *conf = NULL;
	const char *v;
	int json, rc;

	if (size < 1)
		return 0;
	if (fd < 0) {
		fd = mkstemp(path);
		if (fd < 0)
			abort();
	}
	json = data[0] & 1;
	if (ftruncate(fd, 0) != 0 || lseek(fd, 0, SEEK_SET) < 0)
		abort();
	if (size > 1 && write(fd, data + 1, size - 1) != (ssize_t)(size - 1))
		abort();
	rc = json ? tuya_conf_load_tinytuya(path, &conf)
	          : tuya_conf_load(path, &conf);
	if (conf) {
		(void)tuya_conf_error(conf, &v);
		(void)tuya_conf_get(conf, NULL, "apiKey", &v);
		(void)tuya_conf_get(conf, "kitchen", "local_key", &v);
		(void)tuya_conf_get(conf, "kitchen", "version", &v);
		tuya_conf_free(conf);
	}
	(void)rc;
	return 0;
}
