/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * conf_test.c -- the readers of seatuya.conf and tinytuya.json (seatuya.h:
 * tuya_conf_*).  Each FILE.conf or FILE.json in $srcdir/conf is read, and what
 * was read, or the error, is compared with FILE.conf.out or FILE.json.out.
 *
 * conf_test            run every case; exit 0 when all pass
 * conf_test FILE ...   print what each FILE gives (to write its .out)
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <seatuya.h>

static const char *const tables[] = { "sousvide", "kettle" };
static const char *const conf_keys[] = { "device_id", "local_key", "ip", "mac", "version" };
static const char *const json_keys[] = { "apiKey", "apiSecret", "apiRegion", "apiDeviceID" };

static int
ends_with(const char *s, const char *suffix)
{
	size_t n = strlen(s), k = strlen(suffix);

	return n >= k && strcmp(s + n - k, suffix) == 0;
}

/* what PATH gives, written to FP */
static void
show(const char *path, FILE *fp)
{
	int json = ends_with(path, ".json");
	tuya_conf_t *conf = NULL;
	int rc = json ? tuya_conf_load_tinytuya(path, &conf) : tuya_conf_load(path, &conf);
	const char *v = "", *why = "";
	size_t t, k;

	if (rc != TUYA_OK) {
		int ec = tuya_conf_error(conf, &why);

		fprintf(fp, "error: %s\n", why);
		if (ec != rc || (rc != TUYA_ERR_IO && rc != TUYA_ERR_PROTOCOL))
			fprintf(fp, "wrong: code %d, then %d\n", rc, ec);
	} else if (json) {
		for (k = 0; k < sizeof(json_keys) / sizeof(json_keys[0]); k++)
			if (tuya_conf_get(conf, NULL, json_keys[k], &v) == TUYA_OK)
				fprintf(fp, "%s=%s\n", json_keys[k], v);
	} else
		for (t = 0; t < sizeof(tables) / sizeof(tables[0]); t++)
			for (k = 0; k < sizeof(conf_keys) / sizeof(conf_keys[0]); k++)
				if (tuya_conf_get(conf, tables[t], conf_keys[k], &v) == TUYA_OK)
					fprintf(fp, "[%s] %s=%s\n", tables[t], conf_keys[k], v);
	/* no table for a .conf, a table for a .json: nothing, and "" */
	if (tuya_conf_get(conf, json ? "sousvide" : NULL, json ? "apiKey" : "ip", &v) != TUYA_ERR_ABSENT
	    && rc == TUYA_OK)
		fprintf(fp, "wrong: a value outside its place\n");
	if (v == NULL || v[0] != '\0')
		fprintf(fp, "wrong: an absent value is not \"\"\n");
	tuya_conf_free(conf);
}

/* PATH gives [sousvide] ip = IP (NULL: an error); OK is the setup's */
static int
usual(const char *name, int ok, const char *path, const char *ip)
{
	tuya_conf_t *conf = NULL;
	const char *got = NULL, *why = NULL;
	int rc = tuya_conf_load(path, &conf);
	int found = tuya_conf_get(conf, "sousvide", "ip", &got) == TUYA_OK;

	ok = ok && (ip != NULL ? rc == TUYA_OK && found && strcmp(got, ip) == 0
	    : rc != TUYA_OK && !found && got != NULL && got[0] == '\0'
	    && tuya_conf_error(conf, &why) == rc && why[0] != '\0');
	printf("%s: the usual place: %s\n", ok ? "PASS" : "FAIL", name);
	tuya_conf_free(conf);
	return ok;
}

static char *
slurp(FILE *fp)
{
	char *s = NULL;
	size_t n = 0, cap = 0, r;

	for (;;) {
		if (cap - n < 1024 && (s = realloc(s, cap = cap * 2 + 4096)) == NULL)
			abort();
		if ((r = fread(s + n, 1, cap - n - 1, fp)) == 0)
			break;
		n += r;
	}
	s[n] = '\0';
	return s;
}

static int
run_case(const char *name)
{
	char outname[512];
	FILE *got_fp = tmpfile(), *want_fp;
	char *got, *want;
	int ok;

	snprintf(outname, sizeof(outname), "%s.out", name);
	if (got_fp == NULL || (want_fp = fopen(outname, "r")) == NULL) {
		printf("FAIL: %s: no %s\n", name, outname);
		return 0;
	}
	show(name, got_fp);
	rewind(got_fp);
	got = slurp(got_fp);
	want = slurp(want_fp);
	fclose(got_fp);
	fclose(want_fp);
	ok = strcmp(got, want) == 0;
	if (ok)
		printf("PASS: %s\n", name);
	else
		printf("FAIL: %s\n--- want\n%s--- got\n%s", name, want, got);
	free(got);
	free(want);
	return ok;
}

int
main(int argc, char **argv)
{
	const char *srcdir = getenv("srcdir");
	char dir[1024];
	DIR *d;
	struct dirent *e;
	int i, n = 0, failed = 0;
	tuya_conf_t *conf;

	if (argc > 1) {
		for (i = 1; i < argc; i++)
			show(argv[i], stdout);
		return 0;
	}
	snprintf(dir, sizeof(dir), "%s/conf", srcdir ? srcdir : ".");
	if (chdir(dir) != 0 || (d = opendir(".")) == NULL) {
		perror(dir);
		return 1;
	}
	while ((e = readdir(d)) != NULL)
		if (ends_with(e->d_name, ".conf") || ends_with(e->d_name, ".json")) {
			n++;
			failed += !run_case(e->d_name);
		}
	closedir(d);

	/* a file that is not there */
	{
		const char *why = NULL, *v = NULL;
		int rc = tuya_conf_load("no-such-file.conf", &conf);

		n++;
		if (rc == TUYA_ERR_IO && tuya_conf_error(conf, &why) == TUYA_ERR_IO &&
		    strncmp(why, "no-such-file.conf: ", 19) == 0 &&
		    tuya_conf_get(conf, "sousvide", "ip", &v) == TUYA_ERR_ABSENT && v[0] == '\0')
			printf("PASS: no-such-file.conf\n");
		else {
			printf("FAIL: no-such-file.conf\n");
			failed++;
		}
	}
	tuya_conf_free(conf);

	/* NULL and "" for the path: the usual place */
	{
		char dir[] = "/tmp/conf_test.XXXXXX", p[256];
		const char *rel = "[sousvide]\nip = \"10.0.0.2\"\n", *abs = "[sousvide]\nip = \"10.0.0.1\"\n";
		FILE *fp;
		int ok = mkdtemp(dir) != NULL;

		/* DIR/seatuya/seatuya.conf, by XDG_CONFIG_HOME; DIR/.config/..., by HOME */
		snprintf(p, sizeof p, "%s/seatuya", dir);
		ok = ok && mkdir(p, 0700) == 0;
		snprintf(p, sizeof p, "%s/seatuya/seatuya.conf", dir);
		ok = ok && (fp = fopen(p, "w")) != NULL && fputs(abs, fp) >= 0 && fclose(fp) == 0;
		snprintf(p, sizeof p, "%s/.config", dir);
		ok = ok && mkdir(p, 0700) == 0;
		snprintf(p, sizeof p, "%s/.config/seatuya", dir);
		ok = ok && mkdir(p, 0700) == 0;
		snprintf(p, sizeof p, "%s/.config/seatuya/seatuya.conf", dir);
		ok = ok && (fp = fopen(p, "w")) != NULL && fputs(rel, fp) >= 0 && fclose(fp) == 0;
		ok = ok && setenv("XDG_CONFIG_HOME", dir, 1) == 0 && setenv("HOME", dir, 1) == 0;
		n++;
		failed += !usual("XDG_CONFIG_HOME, NULL", ok, NULL, "10.0.0.1");
		n++;
		failed += !usual("XDG_CONFIG_HOME, \"\"", ok, "", "10.0.0.1");
		ok = ok && setenv("XDG_CONFIG_HOME", "relative", 1) == 0;
		n++;
		failed += !usual("a relative XDG_CONFIG_HOME: HOME", ok, NULL, "10.0.0.2");
		ok = ok && unsetenv("XDG_CONFIG_HOME") == 0;
		n++;
		failed += !usual("no XDG_CONFIG_HOME: HOME", ok, NULL, "10.0.0.2");
		ok = ok && unsetenv("HOME") == 0;
		n++;
		failed += !usual("neither", ok, NULL, NULL);
		snprintf(p, sizeof p, "%s/.config/seatuya/seatuya.conf", dir);
		unlink(p);
		snprintf(p, sizeof p, "%s/.config/seatuya", dir);
		rmdir(p);
		snprintf(p, sizeof p, "%s/.config", dir);
		rmdir(p);
		snprintf(p, sizeof p, "%s/seatuya/seatuya.conf", dir);
		unlink(p);
		snprintf(p, sizeof p, "%s/seatuya", dir);
		rmdir(p);
		rmdir(dir);
	}

	/* NULL is safe */
	n++;
	{
		const char *v = NULL, *why = NULL;

		if (tuya_conf_get(NULL, "sousvide", "ip", &v) == TUYA_ERR_STATE && v[0] == '\0'
		    && tuya_conf_error(NULL, &why) == TUYA_ERR_STATE && why[0] == '\0'
		    && tuya_conf_load("x", NULL) == TUYA_ERR_INVAL) {
			tuya_conf_free(NULL);
			printf("PASS: NULL handle\n");
		} else {
			printf("FAIL: NULL handle\n");
			failed++;
		}
	}

	printf("%d of %d failed\n", failed, n);
	return failed != 0;
}
