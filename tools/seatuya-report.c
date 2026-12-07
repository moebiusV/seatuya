/*
 * seatuya-report -- for each of the user's devices whose product seatuya
 * does not know: fetch its model from the Tuya cloud, install it so the
 * device works at once, show the user exactly what a report would hold,
 * and send it only if they say yes.  See seatuya-report(1).
 *
 *     seatuya-report [-n] [-c tinytuya.json] [-u https://host/path] [device-id ...]
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *prog = "seatuya-report";

static void
usage(void)
{
	fprintf(stderr, "usage: %s [-n] [-c tinytuya.json] [-u https://host/path] [device-id ...]\n",
	    prog);
	exit(2);
}

static char *
xdup(const char *s)
{
	char *d = s ? strdup(s) : NULL;
	if (s && !d) {
		fprintf(stderr, "%s: out of memory\n", prog);
		exit(1);
	}
	return d;
}

/* $XDG_CONFIG_HOME/seatuya/tinytuya.json, else ./tinytuya.json */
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

/* the user's answer, read from the terminal: 1 yes, 0 no; -1 when there is no terminal */
static int
ask(FILE *tty, const char *product, const char *pname, const char *path, const char *text,
    const char *url)
{
	char line[64];
	fprintf(tty, "\nseatuya does not know the product %s (%s).\n"
	    "Its model, from the Tuya cloud, is now in %s,\nso the device works with seatuya now.\n\n",
	    product, pname ? pname : "no name", path);
	if (*url)
		fprintf(tty, "This is everything a report would send to %s:\n", url);
	else
		fprintf(tty, "No address for reports is set yet; a yes keeps this report, and it is\n"
		    "sent when one is (seatuya-report -u).  This is everything it holds:\n");
	fprintf(tty, "----------------------------------------------------------------------\n%s"
	    "----------------------------------------------------------------------\n"
	    "It holds no device id, key, address, account or token.\n"
	    "Send it to help make seatuya better? [y/N] ", text);
	fflush(tty);
	if (!fgets(line, sizeof line, tty))
		return 0;
	return line[0] == 'y' || line[0] == 'Y';
}

/*
 * Which models list PRODUCT: 2 when one is seatuya's own (compiled, or a
 * file of its database), else 1 when one came from the cloud (stem
 * cloud_*, as tuya_thing2dev names them), else 0.
 */
static int
known(const char *product)
{
	int k = 0;
	const char *stem = "";
	for (int i = 0; tuya_model_for_product(product, i, &stem) == TUYA_OK; i++) {
		if (strncmp(stem, "cloud_", 6) == 0)
			k = k ? k : 1;
		else
			k = 2;
	}
	return k;
}

/* one device: 0, or 1 on an error */
static int
one(tuya_cloud_t *c, FILE *tty, const char *id, int noask)
{
	const char *v = "", *why = "";
	int rc = 0;
	if (tuya_cloud_device_info(c, id, "product_id", &v) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s: %s\n", prog, id, why);
		return 1;
	}
	char *product = xdup(v);
	char *pname = tuya_cloud_device_info(c, id, "product_name", &v) == TUYA_OK ? xdup(v) : NULL;
	char *path = NULL, *text = NULL;
	tuya_report_url(c, &v);
	char *url = xdup(v);
	int state = tuya_report_state(c, product);

	if (state < 0) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s\n", prog, why);
		rc = 1;
		goto out;
	}
	int k = known(product);
	if (k == 2) {
		printf("%s: %s is known\n", id, product);
		goto send;
	}
	if (k == 1 && (state != TUYA_REPORT_UNASKED || noask || !tty)) {
		printf("%s: %s has a model from the cloud\n", id, product);
		goto send;   /* answered before: nothing to make again */
	}
	if (tuya_report_make(c, id, &v) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s: %s\n", prog, id, why);
		rc = 1;
		goto out;
	}
	text = xdup(v);
	if (tuya_report_install(c, &v) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s: %s\n", prog, id, why);
		rc = 1;
		goto out;
	}
	if (tuya_model_load(v) < 1) {
		tuya_model_error(&why);
		fprintf(stderr, "%s: %s: %s\n", prog, id, why);
		rc = 1;
		goto out;
	}
	path = xdup(v);
	printf("%s: %s was not known; its model is now in %s\n", id, product, path);
	if (state != TUYA_REPORT_UNASKED || noask)
		goto send;
	if (!tty) {
		printf("%s: no terminal to ask on: nothing is sent\n", id);
		goto out;
	}
	int yes = ask(tty, product, pname, path, text, url);
	if (tuya_report_answer(c, yes) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s\n", prog, why);
		rc = 1;
		goto out;
	}
	if (!yes) {
		printf("%s: not sent, and you will not be asked about %s again\n", id, product);
		goto out;
	}
	state = TUYA_REPORT_ACCEPTED;
send:
	/* a yes given before and not yet sent: sent now, if there is an address */
	if (state == TUYA_REPORT_ACCEPTED || tuya_report_state(c, product) == TUYA_REPORT_ACCEPTED) {
		if (!*url)
			printf("%s: the report of %s is kept, to send when there is an address\n", id,
			    product);
		else if (tuya_report_send(c, product) == TUYA_OK)
			printf("%s: the report of %s is sent; thank you\n", id, product);
		else {
			tuya_cloud_error(c, &why);
			fprintf(stderr, "%s: %s: %s (kept, to send again)\n", prog, product, why);
			rc = 1;
		}
	}
out:
	free(product);
	free(pname);
	free(path);
	free(text);
	free(url);
	return rc;
}

int
main(int argc, char **argv)
{
	const char *conf_path = NULL, *url = NULL;
	char conf_buf[4096];
	int ch, noask = 0, rc = 0;

	while ((ch = getopt(argc, argv, "nc:u:")) != -1)
		switch (ch) {
		case 'n': noask = 1; break;
		case 'c': conf_path = optarg; break;
		case 'u': url = optarg; break;
		default: usage();
		}
	argc -= optind;
	argv += optind;
	if (!conf_path) {
		default_conf(conf_buf, sizeof conf_buf);
		conf_path = conf_buf;
	}
	tuya_conf_t *conf = NULL;
	const char *key = "", *secret = "", *region = "", *anyid = "", *why = "";
	if (tuya_conf_load_tinytuya(conf_path, &conf) != TUYA_OK) {
		tuya_conf_error(conf, &why);
		fprintf(stderr, "%s: %s\n", prog, why);
		return 1;
	}
	tuya_conf_get(conf, NULL, "apiKey", &key);
	tuya_conf_get(conf, NULL, "apiSecret", &secret);
	tuya_conf_get(conf, NULL, "apiRegion", &region);
	tuya_conf_get(conf, NULL, "apiDeviceID", &anyid);
	char *any = *anyid ? xdup(anyid) : NULL;
	tuya_cloud_t *c = NULL;
	if (!*key || !*secret || tuya_cloud_new(*region ? region : NULL, key, secret, &c) != TUYA_OK) {
		fprintf(stderr, "%s: %s: no apiKey or apiSecret, or an unknown apiRegion\n", prog,
		    conf_path);
		return 1;
	}
	tuya_conf_free(conf);
	if (tuya_cloud_use_https(c) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: %s\n", prog, why);
		return 1;
	}
	if (url && tuya_report_set_url(c, url) != TUYA_OK) {
		tuya_cloud_error(c, &why);
		fprintf(stderr, "%s: -u %s: %s\n", prog, url, why);
		return 2;
	}
	FILE *tty = noask ? NULL : fopen("/dev/tty", "r+");
	tuya_model_count();   /* the registry, with the models already installed */

	if (argc > 0) {
		for (int i = 0; i < argc; i++)
			rc |= one(c, tty, argv[i], noask);
	} else {
		if (!any) {
			fprintf(stderr, "%s: %s gives no apiDeviceID to find the account by: "
			    "name the devices\n", prog, conf_path);
			return 2;
		}
		int n = tuya_cloud_devices(c, any);
		if (n < 0) {
			tuya_cloud_error(c, &why);
			fprintf(stderr, "%s: %s\n", prog, why);
			return 1;
		}
		char **ids = calloc((size_t)n + 1, sizeof *ids);
		for (int i = 0; i < n; i++)
			ids[i] = tuya_cloud_device_at(c, i, "id", &why) == TUYA_OK ? xdup(why) : NULL;
		for (int i = 0; i < n; i++)
			if (ids[i])
				rc |= one(c, tty, ids[i], noask);
		for (int i = 0; i < n; i++)
			free(ids[i]);
		free(ids);
	}
	if (tty)
		fclose(tty);
	free(any);
	tuya_cloud_free(c);
	return rc;
}
