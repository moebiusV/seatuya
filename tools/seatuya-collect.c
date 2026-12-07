/*
 * seatuya-collect -- a CGI program that receives the reports seatuya-report
 * sends (users' models of products seatuya does not know), checks each with
 * seatuya's own parser and builder, and stores it under its SHA-256, never
 * over another.  See seatuya-collect(8).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "collect.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

extern const char tuya_collect_default_dir[];   /* collect_dir.c, made by make */

/* the answer: a status and one line of text; 0 */
static int
reply(int status, const char *reason, const char *extra, const char *fmt, const char *arg)
{
	printf("Status: %d %s\r\nContent-Type: text/plain; charset=utf-8\r\n%s\r\n", status, reason,
	    extra ? extra : "");
	printf(fmt, arg ? arg : "");
	printf("\n");
	fflush(stdout);
	return 0;
}

static long long
now_ms(void)
{
	struct timespec ts;
	if (timespec_get(&ts, TIME_UTC) != TIME_UTC)
		return 0;
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int
main(void)
{
	const char *method = getenv("REQUEST_METHOD");
	const char *clen = getenv("CONTENT_LENGTH");
	const char *ctype = getenv("CONTENT_TYPE");
	const char *dir = getenv("SEATUYA_COLLECT_DIR");
	tuya_sa_t stem = { 0 }, product = { 0 }, err = { 0 };
	char sha[65], *body, *end;
	size_t n, got = 0;
	long long len;

	if (!dir || dir[0] != '/')
		dir = tuya_collect_default_dir;
	if (!method || strcmp(method, "POST") != 0)
		return reply(405, "Method Not Allowed", "Allow: POST\r\n",
		    "seatuya-collect takes reports by POST%s", NULL);
	if (!clen || !*clen)
		return reply(411, "Length Required", NULL, "a report is sent with its length%s", NULL);
	errno = 0;
	len = strtoll(clen, &end, 10);
	if (*end || errno || len < 0)
		return reply(400, "Bad Request", NULL, "a bad Content-Length%s", NULL);
	if (len > TUYA_COLLECT_MAX) {
		char most[32];
		snprintf(most, sizeof most, "%d", TUYA_COLLECT_MAX);
		return reply(413, "Content Too Large", NULL, "a report is at most %s bytes", most);
	}
	if (!ctype || strncasecmp(ctype, "text/plain", 10) != 0
	    || (ctype[10] && ctype[10] != ';' && ctype[10] != ' '))
		return reply(415, "Unsupported Media Type", NULL, "a report is text/plain%s", NULL);

	n = (size_t)len;
	body = malloc(n + 1);
	if (!body)
		return reply(500, "Internal Server Error", NULL, "out of memory%s", NULL);
	while (got < n) {
		size_t r = fread(body + got, 1, n - got, stdin);
		if (r == 0)
			break;
		got += r;
	}
	body[got] = 0;
	if (got != n) {
		free(body);
		return reply(400, "Bad Request", NULL, "the report is shorter than its length%s", NULL);
	}
	if (tuya_collect_check(body, n, &stem, &product, &err) != 0) {
		reply(400, "Bad Request", NULL, "not a report seatuya takes: %s", err.s);
		goto out;
	}
	int r = tuya_collect_store(dir, body, n, stem.s, product.s, now_ms(), sha, &err);
	if (r < 0) {
		/* the why is the server's (paths): to its log, not to the sender */
		fprintf(stderr, "seatuya-collect: %s\n", err.s);
		reply(500, "Internal Server Error", NULL, "the report could not be stored%s", NULL);
	} else if (r == 1)
		reply(201, "Created", NULL, "stored %s; thank you", sha);
	else
		reply(200, "OK", NULL, "held already: %s; thank you", sha);
out:
	free(body);
	tuya_sa_free(&stem);
	tuya_sa_free(&product);
	tuya_sa_free(&err);
	return 0;
}
