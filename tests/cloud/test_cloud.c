/*
 * test_cloud.c -- the Tuya cloud client (cloud.c) on a fake transport:
 * the JSON tree, the HTTP decoder, the signature against Python's hmac
 * (research/2026-12-03-cloud/sign.py), the token and its renewal,
 * errors, the calls, and tuya_thing2dev on a made-up thing model
 * (tests/cloud), whose .device is then loaded and read.
 *
 *     ./test_cloud              the tests
 *     ./test_cloud --device     print what tuya_thing2dev makes of the made-up model
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"
#include "devfile.h"
#include "entity_internal.h"
#include "seatuya_cloud.h"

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

/* the library's calls give a status and a string through an output; the checks below read
   a string or NULL, as the version-2 calls gave them */
static const char *
t_str(int rc, const char *o)
{
	return rc == TUYA_OK ? o : NULL;
}
static const char *
t_info(tuya_cloud_t *c, const char *id, const char *key)
{
	const char *o = "";
	int rc = tuya_cloud_device_info(c, id, key, &o);
	return t_str(rc, o);
}
static const char *
t_at(tuya_cloud_t *c, int i, const char *key)
{
	const char *o = "";
	int rc = tuya_cloud_device_at(c, i, key, &o);
	return t_str(rc, o);
}
static const char *
t_call(tuya_cloud_t *c, const char *method, const char *path, const char *body)
{
	const char *o = "";
	int rc = tuya_cloud_call(c, method, path, body, &o);
	return t_str(rc, o);
}
static const char *
t_model(tuya_cloud_t *c, const char *id)
{
	const char *o = "";
	int rc = tuya_cloud_thing_model(c, id, &o);
	return t_str(rc, o);
}
static const char *
t_dev(tuya_cloud_t *c, const char *model, const char *product, const char *name)
{
	const char *o = "";
	int rc = tuya_thing2dev(c, model, product, name, &o);
	return t_str(rc, o);
}
static const char *
t_err(tuya_cloud_t *c)   /* NULL when the last call succeeded */
{
	const char *o = "";
	return tuya_cloud_error(c, &o) == TUYA_OK ? NULL : o;
}
static int
t_new(tuya_cloud_t **c, const char *region, const char *key, const char *secret)
{
	return tuya_cloud_new(region, key, secret, c);
}

static const char *
g_get(tuya_device_t *d, const char *ent, const char *prop)
{
	const char *o = "";
	return tuya_get(d, ent, prop, &o) == TUYA_OK ? o : NULL;
}
static const char *
g_prev(tuya_device_t *d, const char *ent, const char *prop, const char *v)
{
	const char *o = "";
	return tuya_set_preview(d, ent, prop, v, &o) == TUYA_OK ? o : NULL;
}
static const char *
g_info(tuya_device_t *d, const char *ent, const char *prop, const char *key)
{
	const char *o = "";
	return tuya_prop_info(d, ent, prop, key, &o) == TUYA_OK ? o : NULL;
}
static const char *
g_stem(tuya_device_t *d)
{
	const char *m = "", *o = "";
	if (tuya_device_model(d, &m) != TUYA_OK || tuya_model_info(m, "stem", &o) != TUYA_OK)
		return NULL;
	return o;
}

/* a data file of tests/cloud, from the source directory */
static const char *
data(const char *name)
{
	static char path[512];
	const char *d = getenv("srcdir");
	snprintf(path, sizeof path, "%s/tests/cloud/%s", d && *d ? d : ".", name);
	return path;
}

static int
streq(const char *a, const char *b)
{
	return a && b && strcmp(a, b) == 0;
}

static const char KEY[] = "fakeaccessid00000001";
static const char SECRET[] = "fakesecret0123456789abcdef012345";
static const char TOKEN[] = "faketoken0123456789";
static const char DEVID[] = "fakedevice0000000001";
static const long long T = 1764763200000ll;

/* research/2026-12-03-cloud/sign.out */
static const char SIGN_TOKEN[] = "6053EB8ED5FBECA7B3C84C670B5D24317F0765253250139E864E00B820010712";
static const char SIGN_DEVICE[] = "BB116701D18E1F4FE2D21052623F2C48D4AEA51B5F822706C4B4B54E950280D5";
static const char SIGN_ISSUE[] = "BA31D4D0AFA3F25F87206EE9071DC3068B1DE58129C188604A822EA45368958E";

/* ---- the fake transport: answers in order, keeps the requests ---- */

struct fake {
	const char *replies[16];
	int n, next;
	char *requests[16];
	int nreq;
	char host[256];
};

static int
fake_send(void *arg, tuya_cloud_t *c, const char *host, const char *request, int len)
{
	struct fake *f = arg;
	snprintf(f->host, sizeof f->host, "%s", host);
	if (f->nreq < 16) {
		f->requests[f->nreq] = malloc((size_t)len + 1);
		memcpy(f->requests[f->nreq], request, (size_t)len);
		f->requests[f->nreq++][len] = 0;
	}
	if (f->next >= f->n)
		return TUYA_ERR_CONNECT;
	const char *r = f->replies[f->next++];
	/* in two pieces, as a transport reads them */
	int half = (int)strlen(r) / 2;
	tuya_cloud_reply(c, r, half);
	tuya_cloud_reply(c, r + half, (int)strlen(r) - half);
	return TUYA_OK;
}

static void
fake_reset(struct fake *f)
{
	for (int i = 0; i < f->nreq; i++)
		free(f->requests[i]);
	memset(f, 0, sizeof *f);
}

/* the value of a request's header, into buf */
static const char *
header(const char *req, const char *name, char *buf, size_t n)
{
	size_t nl = strlen(name);
	if (!req)
		return NULL;
	for (const char *p = strstr(req, "\r\n"); p; p = strstr(p + 2, "\r\n")) {
		if (strncmp(p + 2, name, nl) == 0 && p[2 + nl] == ':') {
			const char *v = p + 2 + nl + 1;
			while (*v == ' ')
				v++;
			size_t vl = strcspn(v, "\r");
			if (vl >= n)
				vl = n - 1;
			memcpy(buf, v, vl);
			buf[vl] = 0;
			return buf;
		}
	}
	return NULL;
}

static const char R_TOKEN[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 151\r\n\r\n"
	"{\"result\":{\"access_token\":\"faketoken0123456789\",\"expire_time\":7200,"
	"\"refresh_token\":\"fakerefresh\",\"uid\":\"fakeuid0001\"},\"success\":true,\"t\":1764763200001}";
static const char R_DEVICE[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n"
	"46\r\n{\"result\":{\"id\":\"fakedevice0000000001\",\"name\":\"Sous vide\",\"uid\":\"fakeu\r\n"
	"a9\r\nid0001\",\"product_id\":\"zztestisv300w01\",\"product_name\":\"ISV-300W\",\"category\":\"mzj\","
	"\"local_key\":\"fakelocalkey0000\",\"online\":true,\"ip\":\"192.168.1.50\"},\"success\":true,\"t\":1}\r\n"
	"0\r\n\r\n";
static const char R_DEVICES[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\n\r\n"
	"{\"result\":[{\"id\":\"fakedevice0000000001\",\"name\":\"Sous vide\",\"product_id\":\"zztestisv300w01\"},"
	"{\"id\":\"fakedevice0000000002\",\"name\":\"Plug \\u00e9\",\"product_id\":\"zzplug\",\"sub\":false}],"
	"\"success\":true,\"t\":1}";
static const char R_INVALID[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n"
	"{\"code\":1010,\"msg\":\"token invalid\",\"success\":false,\"t\":1}";
static const char R_DENIED[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n"
	"{\"code\":1106,\"msg\":\"permission deny\",\"success\":false,\"t\":1}";
static const char R_ISSUE[] = "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n{\"result\":{},\"success\":true,\"t\":1}";
static const char R_500[] = "HTTP/1.1 500 Internal Server Error\r\nContent-Length: 2\r\n\r\nno";

static char *
slurp(const char *path)
{
	tuya_sa_t a = { 0 };
	if (tuya_read_file(path, &a) != 0) {
		fprintf(stderr, "test_cloud: cannot read %s\n", path);
		exit(2);
	}
	return a.s;
}

/* the thing model as the cloud wraps it: a string in the result */
static char *
wrapped(const char *model)
{
	tuya_sa_t a = { 0 };
	tuya_sa_cats(&a, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n{\"result\":{\"model\":\"");
	for (const char *p = model; *p; p++) {
		if (*p == '\n')
			continue;
		if (*p == '"' || *p == '\\')
			tuya_sa_catc(&a, '\\');
		tuya_sa_catc(&a, *p);
	}
	tuya_sa_cats(&a, "\"},\"success\":true,\"t\":1}");
	return a.s;
}

static void
test_json(void)
{
	tuya_json_t j = { 0 };
	tuya_sa_t e = { 0 }, w = { 0 };
	printf("the JSON tree\n");
	ck("parses", tuya_json_parse(&j, "{\"a\":[1,-2.5e3,\"x\\u00e9\\n\\ud83d\\ude00\"],"
	    "\"b\":{\"c\":true,\"d\":null},\"e\":false}", &e) == 0);
	int a = tuya_json_get(&j, 0, "a");
	ck("a member", a > 0 && j.n[a].kind == TUYA_J_ARR);
	int x = j.n[j.n[j.n[a].child].next].next;
	ck("escapes unescaped, a surrogate pair joined",
	    streq(tuya_json_text(&j, x), "x\xc3\xa9\n\xf0\x9f\x98\x80"));
	ck("a number as written", streq(tuya_json_text(&j, j.n[j.n[a].child].next), "-2.5e3"));
	ck("nested", streq(tuya_json_text(&j, tuya_json_get(&j, tuya_json_get(&j, 0, "b"), "c")),
	    "true"));
	ck("null has no text", tuya_json_text(&j, tuya_json_get(&j, tuya_json_get(&j, 0, "b"), "d"))
	    == NULL);
	ck("no such member", tuya_json_get(&j, 0, "z") == -1);
	tuya_json_write(&j, 0, &w);
	ck("written back", streq(w.s, "{\"a\":[1,-2.5e3,\"x\xc3\xa9\\u000a\xf0\x9f\x98\x80\"],"
	    "\"b\":{\"c\":true,\"d\":null},\"e\":false}"));
	e.len = 0;
	ck("not JSON is refused", tuya_json_parse(&j, "{\"a\":}", &e) == -1 && e.len > 0);
	char deep[200];
	memset(deep, '[', 100);
	memset(deep + 100, ']', 99);
	deep[199] = 0;
	ck("too deep is refused", tuya_json_parse(&j, deep, &e) == -1);
	ck("64 deep is read", tuya_json_parse(&j, "[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[["
	    "[[[[[[[[[[[[[[]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]", &e) == 0);
	tuya_json_free(&j);
	tuya_sa_free(&e);
	tuya_sa_free(&w);
}

static void
test_http(void)
{
	tuya_sa_t b = { 0 }, e = { 0 };
	int st = 0;
	static const char chunked[] = "HTTP/1.1 200 OK\r\nTRANSFER-ENCODING:  Chunked\r\n\r\n"
	    "5;ext=1\r\nhello\r\n6\r\n world\r\n0\r\n\r\n";
	printf("HTTP replies\n");
	ck("Content-Length", tuya_http_body(R_TOKEN, strlen(R_TOKEN), &st, &b, &e) == 0
	    && st == 200 && b.len == 151 && b.s[0] == '{' && b.s[150] == '}');
	ck("chunked, any case, an extension", tuya_http_body(chunked, strlen(chunked), &st, &b, &e)
	    == 0 && streq(b.s, "hello world"));
	ck("to the end", tuya_http_body(R_DEVICES, strlen(R_DEVICES), &st, &b, &e) == 0
	    && b.s[0] == '{' && b.s[b.len - 1] == '}');
	ck("the status", tuya_http_body(R_500, strlen(R_500), &st, &b, &e) == 0 && st == 500);
	ck("not HTTP", tuya_http_body("SSH-2.0\r\n\r\n", 11, &st, &b, &e) == -1);
	ck("short of its length", tuya_http_body("HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\nabc",
	    40, &st, &b, &e) == -1);
	ck("a chunk cut off", tuya_http_body("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
	    "ff\r\nabc", 56, &st, &b, &e) == -1);
	ck("headers that do not end", tuya_http_body("HTTP/1.1 200 OK\r\nA: b", 21, &st, &b, &e)
	    == -1);
	tuya_sa_free(&b);
	tuya_sa_free(&e);
}

static void
test_calls(void)
{
	tuya_cloud_t *c;
	struct fake f = { 0 };
	char h[256];
	const char *v;

	printf("calls\n");
	ck("a bad region", t_new(&c, "xx", KEY, SECRET) == TUYA_ERR_INVAL && !c);
	ck("a host for a region", t_new(&c, "openapi.example.com", KEY, SECRET) == TUYA_OK);
	tuya_cloud_free(c);
	ck("a handle", t_new(&c, "eu", KEY, SECRET) == TUYA_OK);
	tuya_cloud_fix_time(c, T);
	ck("no transport, no call", t_info(c, DEVID, "name") == NULL
	    && strstr(t_err(c), "libseatuya_cloud"));

	f.replies[f.n++] = R_TOKEN;
	f.replies[f.n++] = R_DEVICE;
	tuya_cloud_set_transport(c, fake_send, &f);
	v = t_info(c, DEVID, "product_id");
	ck("a device's product (a chunked reply)", streq(v, "zztestisv300w01"));
	ck("  no error", t_err(c) == NULL);
	ck("  to the region's host", streq(f.host, "openapi.tuyaeu.com"));
	ck("two requests: the token, then the device", f.nreq == 2
	    && strncmp(f.requests[0], "GET /v1.0/token?grant_type=1 HTTP/1.1\r\n", 39) == 0
	    && strncmp(f.requests[1], "GET /v1.0/devices/fakedevice0000000001 HTTP/1.1\r\n", 49) == 0);
	ck("the token's signature is Python's", streq(header(f.requests[0], "sign", h, sizeof h),
	    SIGN_TOKEN));
	ck("  t", streq(header(f.requests[0], "t", h, sizeof h), "1764763200000"));
	ck("  no access_token, no secret sent", !header(f.requests[0], "access_token", h, sizeof h)
	    && !header(f.requests[0], "secret", h, sizeof h) && !strstr(f.requests[0], SECRET));
	ck("the device's signature is Python's", streq(header(f.requests[1], "sign", h, sizeof h),
	    SIGN_DEVICE));
	ck("  with the token", streq(header(f.requests[1], "access_token", h, sizeof h), TOKEN));
	ck("  the Host", streq(header(f.requests[1], "Host", h, sizeof h), "openapi.tuyaeu.com"));
	ck("the same device again: no request", streq(t_info(c, DEVID, "category"),
	    "mzj") && f.nreq == 2);
	ck("its local key (the caller's secret)", streq(t_info(c, DEVID, "local_key"),
	    "fakelocalkey0000"));
	ck("a fact it lacks", t_info(c, DEVID, "colour") == NULL
	    && strstr(t_err(c), "colour"));
	ck("a bad id is not sent", t_info(c, "../x", "name") == NULL && f.nreq == 2);

	/* the account's devices */
	f.replies[f.n++] = R_DEVICES;
	ck("the account's devices", tuya_cloud_devices(c, DEVID) == 2 && f.nreq == 3
	    && strncmp(f.requests[2], "GET /v1.0/users/fakeuid0001/devices HTTP", 40) == 0);
	ck("  the second's name, unescaped", streq(t_at(c, 1, "name"),
	    "Plug \xc3\xa9"));
	ck("  false as text", streq(t_at(c, 1, "sub"), "false"));
	ck("  past the end", t_at(c, 2, "id") == NULL);

	/* a POST: signed with its body */
	f.replies[f.n++] = R_ISSUE;
	v = t_call(c, "POST", "/v2.0/cloud/thing/fakedevice0000000001/shadow/properties/issue",
	    "{\"properties\":\"{\\\"temp_set\\\":550}\"}");
	ck("a POST", streq(v, "{}"));
	ck("  its signature is Python's", streq(header(f.requests[3], "sign", h, sizeof h), SIGN_ISSUE));
	ck("  its length", streq(header(f.requests[3], "Content-Length", h, sizeof h), "35"));
	ck("  its body", strstr(f.requests[3], "\r\n\r\n{\"properties\":") != NULL);
	ck("a bad path is refused", t_call(c, "GET", "v1.0/x", NULL) == NULL
	    && t_call(c, "GET", "/v1.0/x y", NULL) == NULL
	    && t_call(c, "PATCH", "/v1.0/x", NULL) == NULL && f.nreq == 4);

	/* the token found invalid: renewed once, the call made again */
	f.replies[f.n++] = R_INVALID;
	f.replies[f.n++] = R_TOKEN;
	f.replies[f.n++] = R_ISSUE;
	ck("token invalid: renewed and called again",
	    streq(t_call(c, "GET", "/v1.0/anything", NULL), "{}") && f.nreq == 7
	    && strncmp(f.requests[5], "GET /v1.0/token", 15) == 0);
	f.replies[f.n++] = R_INVALID;
	f.replies[f.n++] = R_TOKEN;
	f.replies[f.n++] = R_INVALID;
	ck("  but only once", t_call(c, "GET", "/v1.0/anything", NULL) == NULL
	    && f.nreq == 10 && strstr(t_err(c), "1010: token invalid"));

	/* errors */
	f.replies[f.n++] = R_TOKEN;
	f.replies[f.n++] = R_DENIED;
	ck("an error of the cloud", t_call(c, "GET", "/v1.0/x", NULL) == NULL
	    && streq(t_err(c), "the Tuya cloud: 1106: permission deny"));
	f.replies[f.n++] = R_500;
	ck("HTTP 500", t_call(c, "GET", "/v1.0/x", NULL) == NULL
	    && strstr(t_err(c), "HTTP 500"));
	ck("the transport fails", t_call(c, "GET", "/v1.0/x", NULL) == NULL
	    && strstr(t_err(c), "openapi.tuyaeu.com"));
	ck("reply only inside a send", tuya_cloud_reply(c, "x", 1) == TUYA_ERR_STATE);

	/* the thing model */
	char *model = slurp(data("isv300w-thing-model.json"));
	char *reply = wrapped(model);
	f.replies[f.n++] = reply;
	v = t_model(c, DEVID);
	ck("the thing model, a string in the result", v && strncmp(v, "{\"modelId\": \"zz0000\"", 20) == 0);
	ck("  from /v2.0/cloud/thing", strstr(f.requests[f.nreq - 1],
	    "GET /v2.0/cloud/thing/fakedevice0000000001/model HTTP/1.1") != NULL);
	free(reply);
	free(model);

	tuya_cloud_free(c);
	ck("no key, no call", t_new(&c, NULL, NULL, NULL) == TUYA_OK
	    && t_call(c, "GET", "/v1.0/x", NULL) == NULL);
	tuya_cloud_free(c);
	fake_reset(&f);
}

static void
put(const char *path, const char *text)
{
	FILE *f = fopen(path, "w");
	if (!f || fputs(text, f) == EOF || fclose(f) != 0) {
		fprintf(stderr, "test_cloud: cannot write %s\n", path);
		exit(2);
	}
}

static void
test_thing2dev(void)
{
	tuya_cloud_t *c;
	char *model = slurp(data("isv300w-thing-model.json"));
	char *want = slurp(data("isv300w.device"));
	tuya_sa_t err = { 0 };
	tuya_dfile_t df = { 0 };

	printf("a thing model to a .device\n");
	t_new(&c, NULL, NULL, NULL);
	const char *dev = t_dev(c, model, "zztestisv300w01", "ISV-300W");
	ck("made", dev != NULL);
	ck("  as tests/cloud/isv300w.device", streq(dev, want));
	if (dev && !streq(dev, want))
		printf("--- made:\n%s---\n", dev);
	ck("  the raw property is listed as skipped", dev && strstr(dev, "# skipped: recipe_data"));
	ck("  it parses", dev && tuya_dfile_parse(&df, "made", dev, strlen(dev), &err) == 0
	    && df.nmodels == 1);
	ck("  no secret in it", dev && !strstr(dev, KEY) && !strstr(dev, SECRET) && !strstr(dev, TOKEN)
	    && !strstr(dev, DEVID) && !strstr(dev, "192.168"));
	tuya_dfile_free(&df);

	/* loaded at run time, used by a device */
	char dir[] = "/tmp/test_cloud.XXXXXX", p[600];
	if (!mkdtemp(dir)) {
		perror("mkdtemp");
		exit(2);
	}
	snprintf(p, sizeof p, "%s/zztestisv300w01.device", dir);
	put(p, dev ? dev : "");
	ck("loaded", tuya_model_load(p) == 1);
	tuya_device_t *d;
	tuya_new(&d, "3.3");
	ck("chosen by its product", tuya_set_model(d, "zztestisv300w01") == TUYA_OK
	    && streq(g_stem(d), "cloud_zztestisv300w01"));
	tuya_entity_put(d, 107, "i:4");
	ck("fault 4 reads as E3", streq(g_get(d, "sensor_fault", "sensor"), "E3"));
	ck("  and as a problem", streq(g_get(d, "binary_sensor_fault", "sensor"), "true"));
	tuya_entity_put(d, 107, "i:0");
	ck("fault 0 is no problem", streq(g_get(d, "binary_sensor_fault", "sensor"), "false"));
	tuya_entity_put(d, 103, "i:555");
	ck("temp_set 555 reads as 55.5", streq(g_get(d, "number_temp_set", "value"), "55.5"));
	ck("55.5 writes 555", streq(g_prev(d, "number_temp_set", "value", "55.5"), "103=555\n"));
	ck("a step of 0.5", streq(g_prev(d, "number_temp_set", "value", "55.7"), "103=555\n"));
	ck("out of range", g_prev(d, "number_temp_set", "value", "97") == NULL);
	ck("a select's options", streq(g_info(d, "sensor_work_state", "sensor", "dp"), "102"));
	tuya_entity_put(d, 101, "b:1");
	ck("the switch", streq(g_get(d, "switch_switch", "switch"), "true"));
	tuya_free(d);
	unlink(p);
	rmdir(dir);

	ck("not JSON", t_dev(c, "{", "zz", NULL) == NULL && t_err(c));
	ck("no services", t_dev(c, "{\"modelId\":\"x\"}", "zz", NULL) == NULL);
	ck("a bad product id", t_dev(c, model, "a/b", NULL) == NULL);
	ck("nothing usable", t_dev(c, "{\"services\":[{\"properties\":[{\"abilityId\":1,"
	    "\"code\":\"x\",\"typeSpec\":{\"type\":\"raw\"}}]}]}", "zz", NULL) == NULL);
	tuya_cloud_free(c);
	free(model);
	free(want);
	tuya_sa_free(&err);
}

static void
test_https(void)
{
	tuya_cloud_t *c = NULL;
	const char *o = "x";
	int rc;
	printf("HTTPS, by libseatuya_cloud (no network needed)\n");
	ck("new", tuya_cloud_new("nonexistent.invalid", "k", "s", &c) == TUYA_OK);
	rc = tuya_cloud_use_https(c);
	if (rc == TUYA_ERR_STATE) {
		const char *why = "";
		tuya_cloud_error(c, &why);
		printf("  skip libseatuya_cloud not found: %s\n", why);
		tuya_cloud_free(c);
		return;
	}
	ck("the transport is found", rc == TUYA_OK);
	rc = tuya_cloud_call(c, "GET", "/v1.0/x", NULL, &o);
	ck("a host that does not exist fails by its own code", rc == TUYA_ERR_RESOLVE || rc == TUYA_ERR_CONNECT);
	{
		const char *why = "";
		ck("  and says which host", tuya_cloud_error(c, &why) == rc && strstr(why, "nonexistent.invalid"));
	}
	tuya_cloud_free(c);
}

static void
test_codes(void)
{
	tuya_cloud_t *c = NULL;
	const char *o = "x";
	printf("the status codes\n");
	ck("new: no out", tuya_cloud_new("eu", NULL, NULL, NULL) == TUYA_ERR_INVAL);
	ck("no handle: call", tuya_cloud_call(NULL, "GET", "/v1.0/x", NULL, &o) == TUYA_ERR_STATE && *o == '\0');
	ck("no out: call", tuya_cloud_call(NULL, "GET", "/v1.0/x", NULL, NULL) == TUYA_ERR_INVAL);
	ck("new", tuya_cloud_new("eu", "k", "s", &c) == TUYA_OK);
	ck("a bad path: INVAL", tuya_cloud_call(c, "GET", "v1.0/x", NULL, &o) == TUYA_ERR_INVAL && *o == '\0');
	ck("  error says so", tuya_cloud_error(c, &o) == TUYA_ERR_INVAL && strstr(o, "bad method"));
	ck("no transport: STATE", tuya_cloud_call(c, "GET", "/v1.0/x", NULL, &o) == TUYA_ERR_STATE);
	ck("a bad device id: INVAL", tuya_cloud_device_info(c, "../x", "name", &o) == TUYA_ERR_INVAL);
	ck("past the end: ABSENT", tuya_cloud_device_at(c, 0, "id", &o) == TUYA_ERR_ABSENT);
	ck("no handle: use_https", tuya_cloud_use_https(NULL) == TUYA_ERR_STATE);
	tuya_cloud_free(c);
}

int
main(int argc, char **argv)
{
	if (argc > 1 && strcmp(argv[1], "--device") == 0) {
		tuya_cloud_t *c;
		tuya_sa_t m = { 0 };
		tuya_read_file(data("isv300w-thing-model.json"), &m);
		t_new(&c, NULL, NULL, NULL);
		const char *d = t_dev(c, m.s, "zztestisv300w01", "ISV-300W");
		fputs(d ? d : t_err(c), d ? stdout : stderr);
		tuya_cloud_free(c);
		tuya_sa_free(&m);
		return d ? 0 : 1;
	}
	/* no model from this user's own directories */
	setenv("XDG_DATA_HOME", "/nonexistent/test_cloud", 1);
	setenv("XDG_DATA_DIRS", "/nonexistent/test_cloud", 1);
	test_json();
	test_http();
	test_calls();
	test_thing2dev();
	test_codes();
	test_https();
	printf("%d checks, %d failures\n", checks, failures);
	return failures != 0;
}
