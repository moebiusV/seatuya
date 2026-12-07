/*
 * cloud2dev -- a device's thing model, from the Tuya cloud, as a .device
 * file (seatuya-device(5)) that seatuya reads at run time.  See cloud2dev(1).
 *
 *     cloud2dev [-c tinytuya.json] [-o file] device-id
 *     cloud2dev -f model.json -p product [-n name] [-o file]
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *prog = "cloud2dev";

static void
usage(void)
{
	fprintf(stderr, "usage: %s [-c tinytuya.json] [-o file] device-id\n"
	    "       %s -f model.json -p product [-n name] [-o file]\n", prog, prog);
	exit(2);
}

static void
die(const char *what, const char *why)
{
	fprintf(stderr, "%s: %s%s%s\n", prog, what, why ? ": " : "", why ? why : "");
	exit(1);
}

/* $XDG_CONFIG_HOME/seatuya/tinytuya.json, else ./tinytuya.json (where tinytuya keeps it) */
static void
default_conf(char *buf, size_t cap)
{
	const char *x = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
	if (x && x[0] == '/')
		snprintf(buf, cap, "%s/seatuya/tinytuya.json", x);
	else
		snprintf(buf, cap, "%s/.config/seatuya/tinytuya.json", home ? home : ".");
	if (access(buf, R_OK) != 0)
		snprintf(buf, cap, "tinytuya.json");
}

/* TEXT to PATH: a temporary file beside it, renamed into place */
static void
write_out(const char *path, const char *text)
{
	tuya_sa_t tmp = { 0 };
	if (!path) {
		if (fputs(text, stdout) == EOF || fflush(stdout) != 0)
			die("standard output", "cannot write");
		return;
	}
	tuya_sa_printf(&tmp, "%s.XXXXXX", path);
	int fd = mkstemp(tmp.s);
	if (fd < 0)
		die(path, "cannot make a temporary file beside it");
	FILE *f = fdopen(fd, "w");
	if (!f || fputs(text, f) == EOF || fflush(f) != 0 || fsync(fd) != 0 || fclose(f) != 0
	    || rename(tmp.s, path) != 0) {
		unlink(tmp.s);
		die(path, "cannot write");
	}
	tuya_sa_free(&tmp);
}

/* a saved thing model: the model itself, or a whole reply holding it as result.model */
static char *
model_of(const char *text)
{
	tuya_json_t j = { 0 };
	tuya_sa_t err = { 0 };
	char *m = NULL;
	if (tuya_json_parse(&j, text, &err) == 0) {
		int r = tuya_json_get(&j, 0, "result");
		int mm = tuya_json_get(&j, r, "model");
		if (mm >= 0 && j.n[mm].kind == TUYA_J_STR)
			m = tuya_xstrdup(j.n[mm].text);
	}
	tuya_json_free(&j);
	tuya_sa_free(&err);
	return m ? m : tuya_xstrdup(text);
}

int
main(int argc, char **argv)
{
	const char *conf_path = NULL, *out = NULL, *file = NULL, *product = NULL, *name = NULL;
	char conf_buf[4096];
	tuya_cloud_t *c;
	int ch;

	while ((ch = getopt(argc, argv, "c:o:f:p:n:")) != -1)
		switch (ch) {
		case 'c': conf_path = optarg; break;
		case 'o': out = optarg; break;
		case 'f': file = optarg; break;
		case 'p': product = optarg; break;
		case 'n': name = optarg; break;
		default: usage();
		}
	argc -= optind;
	argv += optind;

	if (file) {   /* offline: a saved thing model */
		tuya_sa_t text = { 0 };
		if (argc != 0 || !product)
			usage();
		if (tuya_read_file(file, &text) != 0)
			die(file, "cannot read");
		char *model = model_of(text.s);
		const char *dev = "", *why = "";
		if (tuya_cloud_new(NULL, NULL, NULL, &c) != TUYA_OK)
			die("tuya_cloud_new", "failed");
		if (tuya_thing2dev(c, model, product, name, &dev) != TUYA_OK) {
			tuya_cloud_error(c, &why);
			die(file, why);
		}
		write_out(out, dev);
		tuya_cloud_free(c);
		free(model);
		tuya_sa_free(&text);
		return 0;
	}

	if (argc != 1 || product || name)
		usage();
	const char *id = argv[0];
	if (!conf_path) {
		default_conf(conf_buf, sizeof conf_buf);
		conf_path = conf_buf;
	}
	tuya_conf_t *conf = NULL;
	const char *key = "", *secret = "", *region = "", *v = "", *why = "", *dev = "";
	if (tuya_conf_load_tinytuya(conf_path, &conf) != TUYA_OK) {
		tuya_conf_error(conf, &why);
		die(why, NULL);
	}
	tuya_conf_get(conf, NULL, "apiKey", &key);
	tuya_conf_get(conf, NULL, "apiSecret", &secret);
	tuya_conf_get(conf, NULL, "apiRegion", &region);
	if (!*key || !*secret)
		die(conf_path, "it gives no apiKey or apiSecret");
	if (tuya_cloud_new(*region ? region : NULL, key, secret, &c) != TUYA_OK)
		die(conf_path, "an unknown apiRegion");
	tuya_conf_free(conf);
	if (tuya_cloud_use_https(c) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		die("HTTPS", why);
	}

	/* each string lasts until the next call: kept */
	if (tuya_cloud_device_info(c, id, "product_id", &v) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		die(id, why);
	}
	char *prod = tuya_xstrdup(v);
	char *pname = tuya_cloud_device_info(c, id, "product_name", &v) == TUYA_OK ? tuya_xstrdup(v) : NULL;
	if (tuya_cloud_thing_model(c, id, &v) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		die(id, why);
	}
	char *model = tuya_xstrdup(v);
	if (tuya_thing2dev(c, model, prod, pname, &dev) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		die(id, why);
	}
	write_out(out, dev);
	free(prod);
	free(pname);
	free(model);
	tuya_cloud_free(c);
	return 0;
}
