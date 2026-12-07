/*
 * fake_https.c -- a tuya_cloud_https that answers from canned replies, for
 * tests/report/run.sh, which links seatuya-report with it in place of
 * libseatuya_cloud (seatuya loads it by SEATUYA_CLOUD_LIB).  The thing model is $FAKE_MODEL, tests/cloud/isv300w-thing-model.json
 * (made up); a POST (a report) is answered 201, its size written to the
 * standard error and its body to $FAKE_POST_FILE when that is set.  $FAKE_PRODUCT, when set, is the devices' product id.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_cloud.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* plain C only: libseatuya exports no string helpers */

static void
answer(tuya_cloud_t *c, int status, const char *body)
{
	char head[128];
	snprintf(head, sizeof head, "HTTP/1.1 %d X\r\nContent-Length: %zu\r\n\r\n", status, strlen(body));
	tuya_cloud_reply(c, head, (int)strlen(head));
	tuya_cloud_reply(c, body, (int)strlen(body));
}

/* the thing model's text with its newlines dropped and its quotes escaped, as a JSON string body */
static char *
quoted_model(const char *path)
{
	FILE *f = fopen(path, "r");
	char *out, *q;
	int ch;
	size_t cap = 1 << 16;
	if (!f)
		return NULL;
	if (!(out = malloc(cap)))
		return fclose(f), NULL;
	q = out;
	while ((ch = fgetc(f)) != EOF && (size_t)(q - out) + 3 < cap) {
		if (ch == '\n')
			continue;
		if (ch == '"' || ch == '\\')
			*q++ = '\\';
		*q++ = (char)ch;
	}
	*q = 0;
	fclose(f);
	return out;
}

int
tuya_cloud_https(void *arg, tuya_cloud_t *c, const char *host, const char *req, int len)
{
	const char *product = getenv("FAKE_PRODUCT"), *model = getenv("FAKE_MODEL");
	char b[1024];
	(void)arg;
	(void)host;
	(void)len;
	if (!product)
		product = "zztestisv300w01";
	if (strncmp(req, "POST ", 5) == 0) {
		const char *body = strstr(req, "\r\n\r\n") + 4, *keep = getenv("FAKE_POST_FILE");
		fprintf(stderr, "[the fake server got a report of %zu bytes]\n", strlen(body));
		FILE *f = keep ? fopen(keep, "w") : NULL;
		if (f) {
			fputs(body, f);
			fclose(f);
		}
		answer(c, 201, "");
	} else if (strncmp(req, "GET /v1.0/token", 15) == 0) {
		answer(c, 200, "{\"result\":{\"access_token\":\"faketoken0123456789\",\"expire_time\":7200},"
		    "\"success\":true}");
	} else if (strncmp(req, "GET /v1.0/devices/", 18) == 0) {
		snprintf(b, sizeof b, "{\"result\":{\"id\":\"fakedevice0000000001\",\"name\":\"Kitchen cooker\","
		    "\"uid\":\"fakeuid0001\",\"product_id\":\"%s\",\"product_name\":\"ISV-300W\","
		    "\"category\":\"mzj\",\"local_key\":\"fakelocalkey0000\",\"ip\":\"192.168.1.50\"},"
		    "\"success\":true}", product);
		answer(c, 200, b);
	} else if (strncmp(req, "GET /v1.0/users/", 16) == 0) {
		answer(c, 200, "{\"result\":[{\"id\":\"fakedevice0000000001\"},{\"id\":\"fakedevice0000000002\"}],"
		    "\"success\":true}");
	} else if (strncmp(req, "GET /v2.0/cloud/thing/", 22) == 0 && model) {
		char *q = quoted_model(model);
		size_t n = q ? strlen(q) + 64 : 0;
		char *r = q ? malloc(n) : NULL;
		if (r) {
			snprintf(r, n, "{\"result\":{\"model\":\"%s\"},\"success\":true}", q);
			answer(c, 200, r);
		} else
			answer(c, 200, "{\"success\":false,\"code\":1,\"msg\":\"no model\"}");
		free(r);
		free(q);
	} else {
		answer(c, 200, "{\"success\":false,\"code\":1,\"msg\":\"unknown to the fake\"}");
	}
	return TUYA_OK;
}
