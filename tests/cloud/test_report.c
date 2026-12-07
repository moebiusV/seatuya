/*
 * test_report.c -- reports of unknown models (report.c), on a fake
 * transport and in a new $XDG_STATE_HOME and $XDG_DATA_HOME (under
 * test_report_prog.d, which make clean removes): what a
 * report holds and does not hold, the install, the answers, sending only
 * after a yes, and the journal: random answers and sends, the state of
 * every product after each step, replayed from the journal to every step
 * and compared (POLICIES: the events are kept).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int checks, failures;

static void
ck(const char *what, int okay)
{
	checks++;
	if (!okay)
		failures++;
	printf("  %s %s\n", okay ? "ok  " : "FAIL", what);
}

static int
streq(const char *a, const char *b)
{
	return a && b && strcmp(a, b) == 0;
}

static const char KEY[] = "fakeaccessid00000001";
static const char SECRET[] = "fakesecret0123456789abcdef012345";
static const char DEVID[] = "fakedevice0000000001";

struct fake {
	const char *replies[64];
	int n, next;
	char *last;   /* the last request */
	char host[256];
	int nreq;
};

static int
fake_send(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len)
{
	struct fake *f = arg;
	snprintf(f->host, sizeof f->host, "%s", host);
	free(f->last);
	f->last = malloc((size_t)len + 1);
	memcpy(f->last, request, (size_t)len);
	f->last[len] = 0;
	f->nreq++;
	if (f->next >= f->n)
		return TUYA_ERR_CONNECT;
	const char *r = f->replies[f->next++];
	tuya_cloud_reply(c, r, (int)strlen(r));
	return TUYA_OK;
}

static const char R_TOKEN[] = "HTTP/1.1 200 OK\r\n\r\n"
	"{\"result\":{\"access_token\":\"faketoken0123456789\",\"expire_time\":7200,"
	"\"uid\":\"fakeuid0001\"},\"success\":true,\"t\":1}";
static const char R_DEVICE[] = "HTTP/1.1 200 OK\r\n\r\n"
	"{\"result\":{\"id\":\"fakedevice0000000001\",\"name\":\"Kitchen cooker\",\"uid\":\"fakeuid0001\","
	"\"product_id\":\"zztestisv300w01\",\"product_name\":\"ISV-300W\",\"category\":\"mzj\","
	"\"local_key\":\"fakelocalkey0000\",\"ip\":\"192.168.1.50\",\"owner_id\":\"fakeowner01\"},"
	"\"success\":true,\"t\":1}";
static const char R_201[] = "HTTP/1.1 201 Created\r\nContent-Length: 0\r\n\r\n";
static const char R_500[] = "HTTP/1.1 500 Oops\r\nContent-Length: 0\r\n\r\n";

static char *
slurp(const char *path)
{
	tuya_sa_t a = { 0 };
	if (tuya_read_file(path, &a) != 0)
		return NULL;
	return a.s;
}

static char *
model_reply(void)
{
	tuya_sa_t a = { 0 };
	char mp[600];
	const char *sd = getenv("srcdir");
	snprintf(mp, sizeof mp, "%s/tests/cloud/isv300w-thing-model.json", sd && *sd ? sd : ".");
	char *m = slurp(mp);
	if (!m) {
		fprintf(stderr, "test_report: cannot read %s\n", mp);
		exit(2);
	}
	tuya_sa_cats(&a, "HTTP/1.1 200 OK\r\n\r\n{\"result\":{\"model\":\"");
	for (const char *p = m; *p; p++) {
		if (*p == '\n')
			continue;
		if (*p == '"' || *p == '\\')
			tuya_sa_catc(&a, '\\');
		tuya_sa_catc(&a, *p);
	}
	tuya_sa_cats(&a, "\"},\"success\":true,\"t\":1}");
	free(m);
	return a.s;
}

static long
journal_lines(const char *base)
{
	char p[700];
	snprintf(p, sizeof p, "%s/state/seatuya/report.journal", base);
	char *t = slurp(p);
	long n = 0;
	for (char *q = t; q && *q; q++)
		n += *q == '\n';
	free(t);
	return n;
}

/* a report of PRODUCT, as tuya_report_make leaves it, without the cloud */
static void
fake_report(tuya_cloud_t *c, const char *product)
{
	c->rep.len = 0;
	tuya_sa_printf(&c->rep, "# a report\nmodel cloud_%s {\n}\n", product);
	free(c->rep_product);
	c->rep_product = tuya_xstrdup(product);
}

/* Marsaglia's xorshift32: draws that do not depend on each other */
static unsigned
xorshift(unsigned *x)
{
	*x ^= *x << 13;
	*x ^= *x >> 17;
	*x ^= *x << 5;
	return *x;
}

static void
test_replay(tuya_cloud_t *c, struct fake *f, const char *base)
{
	static const char *const products[] = { "zzp0", "zzp1", "zzp2", "zzp3" };
	enum { NP = 4, STEPS = 300 };
	long lines[STEPS + 1];
	int states[STEPS + 1][NP];
	int steps = 0, bad = 0;
	unsigned seed = 12345;

	printf("the journal, replayed to every step\n");
	tuya_report_set_url(c, "https://reports.example.org/seatuya/report");
	lines[0] = journal_lines(base);
	for (int k = 0; k < NP; k++)
		states[0][k] = tuya_report_state(c, products[k]);
	for (int s = 1; s <= STEPS; s++) {
		int k = (int)(xorshift(&seed) % NP), op = (int)(xorshift(&seed) % 4);
		if (op < 2) {
			fake_report(c, products[k]);
			tuya_report_answer(c, op == 1);
		} else {
			f->replies[0] = op == 2 ? R_201 : R_500;
			f->n = 1;
			f->next = 0;
			tuya_report_send(c, products[k]);
		}
		lines[s] = journal_lines(base);
		for (int j = 0; j < NP; j++)
			states[s][j] = tuya_report_state(c, products[j]);
		steps++;
	}
	for (int s = 0; s <= STEPS; s++)
		for (int j = 0; j < NP; j++)
			if (tuya_report_state_upto(c, products[j], lines[s]) != states[s][j])
				bad++;
	ck("every step's state, replayed from the journal, is what it was", bad == 0 && steps == STEPS);
	int sent = 0;
	for (int j = 0; j < NP; j++)
		sent += states[STEPS][j] == TUYA_REPORT_SENT;
	ck("  and the walk reached every kind of line", lines[STEPS] > lines[0] + 100 && sent > 0);
}

int
main(void)
{
	/* a new directory under test_report_prog.d, which make clean removes */
	char base[600] = "test_report_prog.d/unit.XXXXXX", p[700];
	struct fake f = { 0 };
	tuya_cloud_t *c;
	const char *v = "";
	const char *e = "";

	mkdir("test_report_prog.d", 0700);
	if (!mkdtemp(base)) {
		perror("mkdtemp");
		return 2;
	}
	char *abs = realpath(base, NULL);
	if (!abs || strlen(abs) >= sizeof base) {
		perror("realpath");
		return 2;
	}
	snprintf(base, sizeof base, "%s", abs);
	free(abs);
	snprintf(p, sizeof p, "%s/state", base);
	setenv("XDG_STATE_HOME", p, 1);
	snprintf(p, sizeof p, "%s/data", base);
	setenv("XDG_DATA_HOME", p, 1);
	setenv("XDG_DATA_DIRS", "/nonexistent/test_report", 1);

	char *model = model_reply();
	tuya_cloud_new("us", KEY, SECRET, &c);
	tuya_cloud_fix_time(c, 1764763200000ll);
	tuya_cloud_set_transport(c, fake_send, &f);
	f.replies[f.n++] = R_TOKEN;
	f.replies[f.n++] = R_DEVICE;
	f.replies[f.n++] = model;

	printf("a report\n");
	ck("nothing made yet", tuya_report_answer(c, 1) == TUYA_ERR_STATE && tuya_report_install(c, &v) != TUYA_OK);
	ck("made", tuya_report_make(c, DEVID, &v) == TUYA_OK);
	char *text = tuya_xstrdup(v);
	ck("  seatuya's version", strstr(text, "\n# seatuya " PACKAGE_VERSION "\n") != NULL);
	ck("  the category", strstr(text, "\n# category mzj\n") != NULL);
	ck("  the product and its name", strstr(text, "\tproduct zztestisv300w01\n")
	    && strstr(text, "\tname ISV-300W\n"));
	ck("  the model", strstr(text, "map { raw 4 value \"E3\" }") != NULL);
	ck("  no device id, key, address, account, token, secret, or the user's name for it",
	    !strstr(text, DEVID) && !strstr(text, "fakelocalkey") && !strstr(text, "192.168")
	    && !strstr(text, "fakeuid") && !strstr(text, "fakeowner") && !strstr(text, "faketoken")
	    && !strstr(text, KEY) && !strstr(text, SECRET) && !strstr(text, "Kitchen"));
	int nreq = f.nreq;

	tuya_report_install(c, &v);
	snprintf(p, sizeof p, "%s/data/seatuya/devices/cloud_zztestisv300w01.device", base);
	ck("installed in $XDG_DATA_HOME", streq(v, p));
	char *inst = slurp(p);
	ck("  the report's text", streq(inst, text));
	free(inst);

	printf("answers\n");
	ck("never asked", tuya_report_state(c, "zztestisv300w01") == TUYA_REPORT_UNASKED);
	ck("not sent before a yes", tuya_report_send(c, "zztestisv300w01") == TUYA_ERR_STATE
	    && f.nreq == nreq);
	ck("no", tuya_report_answer(c, 0) == TUYA_OK
	    && tuya_report_state(c, "zztestisv300w01") == TUYA_REPORT_DECLINED);
	ck("  nothing sent", tuya_report_send(c, "zztestisv300w01") == TUYA_ERR_STATE && f.nreq == nreq);
	snprintf(p, sizeof p, "%s/state/seatuya/report.journal", base);
	char *j = slurp(p);
	ck("  a line of the journal", j && strstr(j, "{\"t\":\"2025-12-03T12:00:00.000Z\",\"by\":\"seatuya "
	    PACKAGE_VERSION "\",\"product\":\"zztestisv300w01\",\"event\":\"no\",\"before\":\"unasked\","
	    "\"after\":\"declined\",\"sha256\":\"") == j);
	free(j);
	ck("yes, later", tuya_report_answer(c, 1) == TUYA_OK
	    && tuya_report_state(c, "zztestisv300w01") == TUYA_REPORT_ACCEPTED);
	snprintf(p, sizeof p, "%s/state/seatuya/reports/zztestisv300w01.device", base);
	inst = slurp(p);
	ck("  kept to send", streq(inst, text));
	free(inst);

	printf("sending\n");
	ck("no address built in", tuya_report_url(c, &v) == TUYA_OK && streq(v, ""));
	ck("  nothing sent without one", tuya_report_send(c, "zztestisv300w01") == TUYA_ERR_STATE
	    && f.nreq == nreq && tuya_cloud_error(c, &e) != 99 && strstr(e, "no address"));
	ck("not https", tuya_report_set_url(c, "http://reports.example.org/x") == TUYA_ERR_INVAL);
	ck("no path", tuya_report_set_url(c, "https://reports.example.org") == TUYA_ERR_INVAL);
	ck("a blank", tuya_report_set_url(c, "https://reports.example.org/a b") == TUYA_ERR_INVAL);
	ck("an address", tuya_report_set_url(c, "https://reports.example.org/seatuya/report") == TUYA_OK
	    && tuya_report_url(c, &v) == TUYA_OK && streq(v, "https://reports.example.org/seatuya/report"));
	f.replies[f.n++] = R_500;
	ck("the server fails", tuya_report_send(c, "zztestisv300w01") == TUYA_ERR_IO
	    && tuya_cloud_error(c, &e) != 99 && strstr(e, "HTTP 500")
	    && tuya_report_state(c, "zztestisv300w01") == TUYA_REPORT_ACCEPTED);
	f.replies[f.n++] = R_201;
	ck("sent", tuya_report_send(c, "zztestisv300w01") == TUYA_OK
	    && tuya_report_state(c, "zztestisv300w01") == TUYA_REPORT_SENT);
	ck("  to the address", streq(f.host, "reports.example.org")
	    && strncmp(f.last, "POST /seatuya/report HTTP/1.1\r\nHost: reports.example.org\r\n", 58) == 0);
	char *body = f.last ? strstr(f.last, "\r\n\r\n") : NULL;
	ck("  exactly the text shown", body && streq(body + 4, text));
	ck("  once", tuya_report_send(c, "zztestisv300w01") == TUYA_ERR_STATE);
	ck("a bad product id", tuya_report_state(c, "../x") == TUYA_ERR_INVAL);

	test_replay(c, &f, base);

	printf("a damaged journal\n");
	snprintf(p, sizeof p, "%s/state/seatuya/report.journal", base);
	FILE *jf = fopen(p, "a");
	fputs("not json\n", jf);
	fclose(jf);
	ck("is refused, not guessed at", tuya_report_state(c, "zztestisv300w01") == TUYA_ERR_PROTOCOL
	    && tuya_cloud_error(c, &e) != 99 && strstr(e, "not a line of the journal"));

	tuya_cloud_free(c);
	free(f.last);
	free(model);
	free(text);
	printf("%d checks, %d failures\n", checks, failures);
	return failures != 0;
}
