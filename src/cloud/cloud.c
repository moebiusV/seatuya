/*
 * cloud.c -- a client of the Tuya cloud's OpenAPI, and tuya_thing2dev,
 * a thing model to a .device file (seatuya.h: "The Tuya cloud";
 * tuya_cloud(3)).
 *
 * The requests are signed as tinytuya signs them (its Cloud._tuyaplatform,
 * Tuya's "new" signature): HMAC-SHA256, keyed by the secret, of
 *
 *     key [token] t METHOD \n SHA256(body) \n [Content-type:application/json\n] \n PATH
 *
 * in upper-case hex.  The bytes go through a transport the program gives
 * (tuya_cloud_https in libseatuya_cloud, or its own); this file needs no
 * TLS.  The replies are read by the parser hbnf generated from
 * grammars/tuya-cloud.json.hbnf (cloud_json.c).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"
#include "devmodel.h"
#include "vendor/sha256.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- the JSON tree ---- */

void
tuya_json_free(tuya_json_t *j)
{
	for (size_t i = 0; i < j->len; i++) {
		free(j->n[i].key);
		free(j->n[i].text);
	}
	free(j->n);
	j->n = NULL;
	j->len = j->cap = 0;
}

int
tuya_json_get(const tuya_json_t *j, int node, const char *key)
{
	if (node < 0 || (size_t)node >= j->len || j->n[node].kind != TUYA_J_OBJ)
		return -1;
	for (int c = j->n[node].child; c >= 0; c = j->n[c].next)
		if (strcmp(j->n[c].key, key) == 0)
			return c;
	return -1;
}

const char *
tuya_json_text(const tuya_json_t *j, int node)
{
	if (node < 0 || (size_t)node >= j->len)
		return NULL;
	switch (j->n[node].kind) {
	case TUYA_J_STR:
	case TUYA_J_NUM: return j->n[node].text;
	case TUYA_J_TRUE: return "true";
	case TUYA_J_FALSE: return "false";
	default: return NULL;
	}
}

static void
json_str(tuya_sa_t *o, const char *s)
{
	tuya_sa_catc(o, '"');
	for (; *s; s++) {
		unsigned char c = (unsigned char)*s;
		if (c == '"' || c == '\\') {
			tuya_sa_catc(o, '\\');
			tuya_sa_catc(o, (char)c);
		} else if (c < 0x20)
			tuya_sa_printf(o, "\\u%04x", c);
		else
			tuya_sa_catc(o, (char)c);
	}
	tuya_sa_catc(o, '"');
}

void
tuya_json_write(const tuya_json_t *j, int node, tuya_sa_t *out)
{
	if (node < 0 || (size_t)node >= j->len) {
		tuya_sa_cats(out, "null");
		return;
	}
	const tuya_jnode_t *n = &j->n[node];
	switch (n->kind) {
	case TUYA_J_OBJ:
	case TUYA_J_ARR:
		tuya_sa_catc(out, n->kind == TUYA_J_OBJ ? '{' : '[');
		for (int c = n->child; c >= 0; c = j->n[c].next) {
			if (c != n->child)
				tuya_sa_catc(out, ',');
			if (n->kind == TUYA_J_OBJ) {
				json_str(out, j->n[c].key);
				tuya_sa_catc(out, ':');
			}
			tuya_json_write(j, c, out);
		}
		tuya_sa_catc(out, n->kind == TUYA_J_OBJ ? '}' : ']');
		break;
	case TUYA_J_STR: json_str(out, n->text); break;
	case TUYA_J_NUM: tuya_sa_cats(out, n->text); break;
	case TUYA_J_TRUE: tuya_sa_cats(out, "true"); break;
	case TUYA_J_FALSE: tuya_sa_cats(out, "false"); break;
	default: tuya_sa_cats(out, "null");
	}
}

/* ---- HTTP ---- */

static int
ci_prefix(const char *p, const char *e, const char *word)
{
	size_t n = strlen(word);
	if ((size_t)(e - p) < n)
		return 0;
	for (size_t i = 0; i < n; i++)
		if (tolower((unsigned char)p[i]) != word[i])
			return 0;
	return 1;
}

/* the value of a header line, its blanks trimmed: [*v, *ve) */
static void
header_value(const char *p, const char *e, const char **v, const char **ve)
{
	p = (const char *)memchr(p, ':', (size_t)(e - p)) + 1;
	while (p < e && (*p == ' ' || *p == '\t'))
		p++;
	while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
		e--;
	*v = p;
	*ve = e;
}

int
tuya_http_body(const char *resp, size_t n, int *status, tuya_sa_t *body, tuya_sa_t *err)
{
	const char *p = resp, *e = resp + n;
	const char *eol;
	long long clen = -1;
	int chunked = 0;

	body->len = 0;
	tuya_sa_cats(body, "");
	if (n < 12 || memcmp(p, "HTTP/1.", 7) != 0 || p[8] != ' ' || !isdigit((unsigned char)p[9])
	    || !isdigit((unsigned char)p[10]) || !isdigit((unsigned char)p[11])) {
		tuya_sa_cats(err, "the reply is not HTTP/1.x");
		return -1;
	}
	*status = (p[9] - '0') * 100 + (p[10] - '0') * 10 + (p[11] - '0');
	for (;;) {
		if (!(eol = memchr(p, '\n', (size_t)(e - p)))) {
			tuya_sa_cats(err, "the reply's headers do not end");
			return -1;
		}
		p = eol + 1;
		if (p < e && *p == '\n') {
			p++;
			break;
		}
		if (e - p >= 2 && p[0] == '\r' && p[1] == '\n') {
			p += 2;
			break;
		}
		const char *le = memchr(p, '\n', (size_t)(e - p));
		if (!le)
			le = e;
		if (!memchr(p, ':', (size_t)(le - p)))
			continue;
		const char *v, *ve;
		if (ci_prefix(p, le, "transfer-encoding:")) {
			header_value(p, le, &v, &ve);
			chunked = ci_prefix(v, ve, "chunked");
		} else if (ci_prefix(p, le, "content-length:")) {
			header_value(p, le, &v, &ve);
			clen = 0;
			for (; v < ve; v++) {
				if (!isdigit((unsigned char)*v) || clen > (1ll << 40)) {
					tuya_sa_cats(err, "a bad Content-Length");
					return -1;
				}
				clen = clen * 10 + (*v - '0');
			}
		}
	}
	if (chunked) {
		for (;;) {
			unsigned long long size = 0;
			int digits = 0;
			for (; p < e && isxdigit((unsigned char)*p); p++, digits++) {
				if (size > (1ull << 40)) {
					tuya_sa_cats(err, "a chunk too big");
					return -1;
				}
				size = size * 16 + (unsigned)(isdigit((unsigned char)*p) ? *p - '0'
				    : tolower((unsigned char)*p) - 'a' + 10);
			}
			if (!digits || !(eol = memchr(p, '\n', (size_t)(e - p)))) {
				tuya_sa_cats(err, "a bad chunk");
				return -1;
			}
			p = eol + 1;
			if (size == 0)
				return 0;
			if ((unsigned long long)(e - p) < size) {
				tuya_sa_cats(err, "the reply ends inside a chunk");
				return -1;
			}
			tuya_sa_catb(body, p, (size_t)size);
			p += size;
			if (p < e && *p == '\r')
				p++;
			if (p < e && *p == '\n')
				p++;
		}
	}
	if (clen >= 0) {
		if ((long long)(e - p) < clen) {
			tuya_sa_cats(err, "the reply is shorter than its Content-Length");
			return -1;
		}
		e = p + clen;
	}
	tuya_sa_catb(body, p, (size_t)(e - p));
	return 0;
}

/* ---- HMAC-SHA256 (RFC 2104) ---- */

static void
sha256(const void *a, size_t an, const void *b, size_t bn, unsigned char out[32])
{
	SHA256_CTX c;
	sha256_init(&c);
	sha256_update(&c, a, an);
	if (bn)
		sha256_update(&c, b, bn);
	sha256_final(&c, out);
}

static void
hmac_sha256(const char *key, size_t kn, const char *msg, size_t mn, unsigned char out[32])
{
	unsigned char k[64] = { 0 }, pad[64], inner[32];
	if (kn > 64)
		sha256(key, kn, NULL, 0, k);
	else
		memcpy(k, key, kn);
	for (int i = 0; i < 64; i++)
		pad[i] = k[i] ^ 0x36;
	sha256(pad, 64, msg, mn, inner);
	for (int i = 0; i < 64; i++)
		pad[i] = k[i] ^ 0x5c;
	sha256(pad, 64, inner, 32, out);
}

static void
hex(const unsigned char *b, size_t n, int upper, char *out)
{
	const char *d = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	for (size_t i = 0; i < n; i++) {
		out[2 * i] = d[b[i] >> 4];
		out[2 * i + 1] = d[b[i] & 15];
	}
	out[2 * n] = 0;
}

/* ---- the handle ---- */


static const struct {
	const char *region, *host;
} regions[] = {
	{ "us", "openapi.tuyaus.com" },
	{ "az", "openapi.tuyaus.com" },
	{ "us-e", "openapi-ueaz.tuyaus.com" },
	{ "ue", "openapi-ueaz.tuyaus.com" },
	{ "eu", "openapi.tuyaeu.com" },
	{ "eu-w", "openapi-weaz.tuyaeu.com" },
	{ "we", "openapi-weaz.tuyaeu.com" },
	{ "cn", "openapi.tuyacn.com" },
	{ "ay", "openapi.tuyacn.com" },
	{ "in", "openapi.tuyain.com" },
	{ "sg", "openapi-sg.iotbing.com" },
};

static int
fail_v(tuya_cloud_t *c, int code, const char *fmt, va_list ap)
{
	char buf[512];
	vsnprintf(buf, sizeof buf, fmt, ap);
	c->err.len = 0;
	tuya_sa_cats(&c->err, buf);
	c->failed = 1;
	c->code = code;
	return -1;
}

int
tuya_cloud_fail(tuya_cloud_t *c, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	fail_v(c, TUYA_ERR_PROTOCOL, fmt, ap);
	va_end(ap);
	return -1;
}

int
tuya_cloud_failc(tuya_cloud_t *c, int code, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	fail_v(c, code, fmt, ap);
	va_end(ap);
	return -1;
}

const char *
tuya_cloud_ok(tuya_cloud_t *c, const char *s)
{
	c->failed = 0;
	c->code = TUYA_OK;
	if (s != c->out.s) {
		c->out.len = 0;
		tuya_sa_cats(&c->out, s);
	}
	return c->out.s;
}

/* a host name: letters, digits, '.', '-' */
static int
valid_host(const char *s)
{
	if (!*s || strlen(s) > 253)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '.' && *s != '-')
			return 0;
	return 1;
}

/* an id that goes into a path: letters, digits, '_', '-' */
static int
valid_id(const char *s)
{
	if (!s || !*s || strlen(s) > 64)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-')
			return 0;
	return 1;
}

int
tuya_cloud_new(const char *region, const char *key, const char *secret, tuya_cloud_t **out)
{
	const char *host = NULL;
	if (!out)
		return TUYA_ERR_INVAL;
	*out = NULL;
	if (region == NULL)
		region = "us";
	for (size_t i = 0; i < sizeof regions / sizeof regions[0] && !host; i++)
		if (strcmp(regions[i].region, region) == 0)
			host = regions[i].host;
	if (!host && strchr(region, '.') && valid_host(region))
		host = region;
	if (!host)
		return TUYA_ERR_INVAL;
	tuya_cloud_t *c = calloc(1, sizeof *c);
	if (!c)
		return TUYA_ERR_NOMEM;
	c->host = tuya_xstrdup(host);
	c->key = key ? tuya_xstrdup(key) : NULL;
	c->secret = secret ? tuya_xstrdup(secret) : NULL;
	*out = c;
	return TUYA_OK;
}

static void
wipe(char *s)
{
	if (s) {
		volatile char *v = s;
		while (*v)
			*v++ = 0;
		free(s);
	}
}

void
tuya_cloud_free(tuya_cloud_t *c)
{
	if (!c)
		return;
	free(c->host);
	free(c->key);
	wipe(c->secret);
	wipe(c->token);
	tuya_sa_free(&c->reply);
	tuya_sa_free(&c->body);
	tuya_json_free(&c->j);
	tuya_json_free(&c->dev);
	free(c->dev_id);
	tuya_json_free(&c->devs);
	free(c->devv);
	tuya_sa_free(&c->out);
	tuya_sa_free(&c->err);
	tuya_sa_free(&c->rep);
	free(c->rep_product);
	free(c->url);
	free(c);
}

void
tuya_cloud_set_transport(tuya_cloud_t *c, tuya_cloud_send_t send, void *arg)
{
	c->send = send;
	c->arg = arg;
}

void
tuya_cloud_fix_time(tuya_cloud_t *c, long long ms)
{
	c->fixed_ms = ms;
}

int
tuya_cloud_reply(tuya_cloud_t *c, const char *bytes, int len)
{
	if (!c->replying || len < 0)
		return TUYA_ERR_STATE;
	if (c->reply.len + (size_t)len > (16u << 20))
		return TUYA_ERR_NOSPACE;   /* no reply of the OpenAPI is near 16 MB */
	tuya_sa_catb(&c->reply, bytes, (size_t)len);
	return TUYA_OK;
}


long long
tuya_cloud_now_ms(const tuya_cloud_t *c)
{
	struct timespec ts;
	if (c->fixed_ms)
		return c->fixed_ms;
	if (timespec_get(&ts, TIME_UTC) != TIME_UTC)
		return 0;
	return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int
tuya_cloud_exchange(tuya_cloud_t *c, const char *host, const char *req, size_t len, int *status)
{
	int rc;
	if (!c->send)
		return tuya_cloud_failc(c, TUYA_ERR_STATE, "no transport: link libseatuya_cloud and call "
		    "tuya_cloud_use_https(c)");
	if (len > 0x7fffffff)
		return tuya_cloud_failc(c, TUYA_ERR_NOSPACE, "a request too long");
	c->reply.len = 0;
	tuya_sa_cats(&c->reply, "");
	c->replying = 1;
	rc = c->send(c->arg, c, host, req, (int)len);
	c->replying = 0;
	if (rc != TUYA_OK)
		return tuya_cloud_failc(c, rc, "%s: %s", host, tuya_errstr(rc));
	c->err.len = 0;
	tuya_sa_cats(&c->err, "");
	if (tuya_http_body(c->reply.s, c->reply.len, status, &c->body, &c->err) != 0) {
		char *why = tuya_xstrdup(c->err.s ? c->err.s : "");
		int err = tuya_cloud_fail(c, "%s: %s", host, why);
		free(why);
		return err;
	}
	return 0;
}

/*
 * One signed request; its reply in c->j.  Returns the node of "result",
 * or -1 (the why in c->err).  *code: Tuya's error code, 0 when none.
 */
static int
request(tuya_cloud_t *c, const char *method, const char *path, const char *body, int with_token,
    int *code)
{
	tuya_sa_t sts = { 0 }, req = { 0 };
	unsigned char mac[32], bh[32];
	char sig[65], bhex[65], ts[24];
	int has_body = body && *body;
	int rc, status = 0, r = -1;

	*code = 0;
	if (!c->send)
		return tuya_cloud_failc(c, TUYA_ERR_STATE, "no transport: link libseatuya_cloud and call "
		    "tuya_cloud_use_https(c)");
	snprintf(ts, sizeof ts, "%lld", tuya_cloud_now_ms(c));
	sha256(has_body ? body : "", has_body ? strlen(body) : 0, NULL, 0, bh);
	hex(bh, 32, 0, bhex);

	tuya_sa_cats(&sts, c->key);
	if (with_token)
		tuya_sa_cats(&sts, c->token);
	tuya_sa_printf(&sts, "%s%s\n%s\n%s\n%s", ts, method, bhex,
	    has_body ? "Content-type:application/json\n" : "", path);
	hmac_sha256(c->secret, strlen(c->secret), sts.s, sts.len, mac);
	hex(mac, 32, 1, sig);
	tuya_sa_free(&sts);

	tuya_sa_printf(&req, "%s %s HTTP/1.1\r\nHost: %s\r\nclient_id: %s\r\nsign: %s\r\nt: %s\r\n"
	    "sign_method: HMAC-SHA256\r\nmode: cors\r\n", method, path, c->host, c->key, sig, ts);
	if (with_token)
		tuya_sa_printf(&req, "access_token: %s\r\n", c->token);
	if (has_body)
		tuya_sa_printf(&req, "Content-type: application/json\r\nSignature-Headers: Content-type\r\n"
		    "Content-Length: %zu\r\n", strlen(body));
	tuya_sa_cats(&req, "Connection: close\r\n\r\n");
	if (has_body)
		tuya_sa_cats(&req, body);

	rc = tuya_cloud_exchange(c, c->host, req.s, req.len, &status);
	/* the request held the token: leave no copy */
	if (req.s) {
		volatile unsigned char *v = (volatile unsigned char *)req.s;
		for (size_t wi = 0; wi < req.len; wi++)
			v[wi] = 0;
	}
	tuya_sa_free(&req);
	if (rc != 0)
		return -1;
	if (status != 200)
		return tuya_cloud_failc(c, TUYA_ERR_DEVICE, "%s: HTTP %d", c->host, status);
	if (tuya_json_parse(&c->j, c->body.s, &c->err) != 0) {
		char *why = tuya_xstrdup(c->err.s ? c->err.s : "");
		int err = tuya_cloud_fail(c, "%s: the reply is not JSON: %s", c->host, why);
		free(why);
		return err;
	}
	if (c->j.len == 0 || c->j.n[0].kind != TUYA_J_OBJ)
		return tuya_cloud_fail(c, "%s: the reply is not an object", c->host);
	const char *success = tuya_json_text(&c->j, tuya_json_get(&c->j, 0, "success"));
	if (!success || strcmp(success, "true") != 0) {
		const char *cd = tuya_json_text(&c->j, tuya_json_get(&c->j, 0, "code"));
		const char *msg = tuya_json_text(&c->j, tuya_json_get(&c->j, 0, "msg"));
		*code = cd ? atoi(cd) : 0;
		return tuya_cloud_failc(c, TUYA_ERR_DEVICE, "the Tuya cloud: %s%s%s", cd ? cd : "", cd ? ": " : "",
		    msg ? msg : "it did not succeed");
	}
	r = tuya_json_get(&c->j, 0, "result");
	if (r < 0)
		return tuya_cloud_fail(c, "the Tuya cloud: the reply has no result");
	c->failed = 0;
	return r;
}

/* the token: GET /v1.0/token?grant_type=1, its expire_time in seconds */
static int
token(tuya_cloud_t *c)
{
	int code, r;
	wipe(c->token);
	c->token = NULL;
	c->token_until = 0;
	if ((r = request(c, "GET", "/v1.0/token?grant_type=1", NULL, 0, &code)) < 0)
		return -1;
	const char *t = tuya_json_text(&c->j, tuya_json_get(&c->j, r, "access_token"));
	const char *ex = tuya_json_text(&c->j, tuya_json_get(&c->j, r, "expire_time"));
	if (!t || !*t)
		return tuya_cloud_fail(c, "the Tuya cloud: no access_token in the reply");
	c->token = tuya_xstrdup(t);
	/* renewed a minute before it ends; a reply without expire_time: an hour */
	long long secs = ex ? atoll(ex) : 3600;
	c->token_until = tuya_cloud_now_ms(c) + (secs > 120 ? secs - 60 : secs) * 1000;
	return 0;
}

/* a call with the token, renewed when it is old or the cloud says it is invalid */
static int
call(tuya_cloud_t *c, const char *method, const char *path, const char *body)
{
	int code, r;
	if (!c->key || !c->secret)
		return tuya_cloud_failc(c, TUYA_ERR_INVAL, "no access id or secret");
	for (int attempt = 0; attempt < 2; attempt++) {
		if ((!c->token || tuya_cloud_now_ms(c) >= c->token_until) && token(c) != 0)
			return -1;
		r = request(c, method, path, body, 1, &code);
		/* 1010: "token invalid"; 1011: "token expired" */
		if (r >= 0 || (code != 1010 && code != 1011))
			return r;
		c->token_until = 0;
	}
	return -1;
}

static const char *
call_s(tuya_cloud_t *c, const char *method, const char *path, const char *body)
{
	if (!method || !path || path[0] != '/' || strpbrk(path, " \r\n")
	    || (strcmp(method, "GET") && strcmp(method, "POST") && strcmp(method, "PUT")
	    && strcmp(method, "DELETE"))) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "a bad method or path");
		return NULL;
	}
	int r = call(c, method, path, body);
	if (r < 0)
		return NULL;
	c->out.len = 0;
	tuya_sa_cats(&c->out, "");
	tuya_json_write(&c->j, r, &c->out);
	return tuya_cloud_ok(c, c->out.s);
}

/* the result of the last call, kept in J: its node there (0) */
static int
keep(tuya_cloud_t *c, int r, tuya_json_t *j)
{
	tuya_sa_t t = { 0 }, e = { 0 };
	tuya_json_write(&c->j, r, &t);
	int rc = tuya_json_parse(j, t.s, &e);
	tuya_sa_free(&t);
	tuya_sa_free(&e);
	return rc;
}

static int
fetch_device(tuya_cloud_t *c, const char *id)
{
	tuya_sa_t path = { 0 };
	if (!valid_id(id))
		return tuya_cloud_failc(c, TUYA_ERR_INVAL, "a bad device id");
	if (c->dev_id && strcmp(c->dev_id, id) == 0 && c->dev.len)
		return 0;
	tuya_sa_cats(&path, "/v1.0/devices/");
	tuya_sa_cats(&path, id);
	int r = call(c, "GET", path.s, NULL);
	tuya_sa_free(&path);
	if (r < 0)
		return -1;
	if (c->j.n[r].kind != TUYA_J_OBJ)
		return tuya_cloud_fail(c, "the Tuya cloud: the device's result is not an object");
	free(c->dev_id);
	c->dev_id = NULL;
	if (keep(c, r, &c->dev) != 0)
		return tuya_cloud_fail(c, "the Tuya cloud: the device's facts");
	c->dev_id = tuya_xstrdup(id);
	return 0;
}

static const char *
device_info_s(tuya_cloud_t *c, const char *device_id, const char *key)
{
	if (!key) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "no key");
		return NULL;
	}
	if (fetch_device(c, device_id) != 0)
		return NULL;
	const char *v = tuya_json_text(&c->dev, tuya_json_get(&c->dev, 0, key));
	if (!v) {
		tuya_cloud_failc(c, TUYA_ERR_ABSENT, "the device has no %s", key);
		return NULL;
	}
	return tuya_cloud_ok(c, v);
}

int
tuya_cloud_devices(tuya_cloud_t *c, const char *device_id)
{
	tuya_sa_t path = { 0 };
	c->ndevs = 0;
	if (fetch_device(c, device_id) != 0)
		return c->code ? c->code : TUYA_ERR_INVAL;
	const char *uid = tuya_json_text(&c->dev, tuya_json_get(&c->dev, 0, "uid"));
	if (!valid_id(uid)) {
		tuya_cloud_failc(c, TUYA_ERR_ABSENT, "the device has no account (uid)");
		return TUYA_ERR_DEVICE;
	}
	tuya_sa_cats(&path, "/v1.0/users/");
	tuya_sa_cats(&path, uid);
	tuya_sa_cats(&path, "/devices");
	int r = call(c, "GET", path.s, NULL);
	tuya_sa_free(&path);
	if (r < 0)
		return TUYA_ERR_DEVICE;
	if (c->j.n[r].kind != TUYA_J_ARR) {
		tuya_cloud_fail(c, "the Tuya cloud: the devices' result is not a list");
		return TUYA_ERR_PROTOCOL;
	}
	if (keep(c, r, &c->devs) != 0) {
		tuya_cloud_fail(c, "the Tuya cloud: the devices");
		return TUYA_ERR_PROTOCOL;
	}
	for (int d = c->devs.n[0].child; d >= 0; d = c->devs.n[d].next)
		if (c->devs.n[d].kind == TUYA_J_OBJ) {
			c->devv = tuya_grow(c->devv, &c->capdevs, c->ndevs + 1, sizeof *c->devv);
			c->devv[c->ndevs++] = d;
		}
	c->failed = 0;
	return (int)c->ndevs;
}

static const char *
device_at_s(tuya_cloud_t *c, int i, const char *key)
{
	if (i < 0 || (size_t)i >= c->ndevs || !key) {
		tuya_cloud_failc(c, TUYA_ERR_ABSENT, "no device %d", i);
		return NULL;
	}
	const char *v = tuya_json_text(&c->devs, tuya_json_get(&c->devs, c->devv[i], key));
	if (!v) {
		tuya_cloud_failc(c, TUYA_ERR_ABSENT, "device %d has no %s", i, key);
		return NULL;
	}
	return tuya_cloud_ok(c, v);
}

static const char *
thing_model_s(tuya_cloud_t *c, const char *device_id)
{
	tuya_sa_t path = { 0 };
	if (!valid_id(device_id)) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "a bad device id");
		return NULL;
	}
	tuya_sa_cats(&path, "/v2.0/cloud/thing/");
	tuya_sa_cats(&path, device_id);
	tuya_sa_cats(&path, "/model");
	int r = call(c, "GET", path.s, NULL);
	tuya_sa_free(&path);
	if (r < 0)
		return NULL;
	const char *m = tuya_json_text(&c->j, tuya_json_get(&c->j, r, "model"));
	if (!m || c->j.n[tuya_json_get(&c->j, r, "model")].kind != TUYA_J_STR) {
		tuya_cloud_failc(c, TUYA_ERR_ABSENT, "the Tuya cloud: the reply has no model");
		return NULL;
	}
	return tuya_cloud_ok(c, m);
}

/* ---- a thing model to a .device ---- */

static tuya_dval_t
dv_int(long long n)
{
	char b[24];
	snprintf(b, sizeof b, "%lld", n);
	return tuya_dval_number(b, strlen(b));
}

static tuya_dval_t
dv_str(const char *s)
{
	tuya_dval_t v = { V_STR, tuya_xstrdup(s), 0, 0 };
	return v;
}

static tuya_dval_t
dv_bool(int b)
{
	tuya_dval_t v = { b ? V_TRUE : V_FALSE, NULL, 0, 0 };
	return v;
}

static int
type_index(const char *t)
{
	for (int i = 0; tuya_device_types[i]; i++)
		if (strcmp(tuya_device_types[i], t) == 0)
			return i;
	return 0;
}

/* an integer member of a typeSpec: 0, or -1 when it is absent or not a whole number */
static int
spec_int(const tuya_json_t *j, int spec, const char *key, long long *out)
{
	int n = tuya_json_get(j, spec, key);
	char *e;
	if (n < 0 || j->n[n].kind != TUYA_J_NUM)
		return -1;
	errno = 0;
	*out = strtoll(j->n[n].text, &e, 10);
	return *e || errno ? -1 : 0;
}

/* a Tuya code: lower-case letters, digits, '_' */
static int
valid_code(const char *s)
{
	if (!s || !*s || strlen(s) > 64)
		return 0;
	for (; *s; s++)
		if (!islower((unsigned char)*s) && !isdigit((unsigned char)*s) && *s != '_')
			return 0;
	return 1;
}

/* "temp_set" as a name: "Temp set" */
static char *
code_name(const char *code)
{
	char *s = tuya_xstrdup(code);
	for (char *p = s; *p; p++)
		if (*p == '_')
			*p = ' ';
	s[0] = (char)toupper((unsigned char)s[0]);
	return s;
}

static tuya_dent_t *
new_entity(tuya_dmodel_t *m, const char *kind, const char *code, const char *class_,
    const char *category)
{
	tuya_dent_t *e = tuya_dent_add(m);
	e->kind = tuya_xstrdup(kind);
	e->name = code_name(code);
	if (class_)
		e->class_ = tuya_xstrdup(class_);
	if (category)
		e->category = tuya_xstrdup(category);
	return e;
}

static tuya_ddp_t *
new_dp(tuya_dent_t *e, long long id, const char *type, const char *name)
{
	tuya_ddp_t *d = tuya_ddp_add(e);
	d->id = dv_int(id);
	d->type = type_index(type);
	d->name = tuya_xstrdup(name);
	return d;
}

static tuya_dmap_t *
new_map(tuya_ddp_t *d)
{
	return tuya_dmap_add(&d->maps, &d->nmaps, &d->capmaps);
}

static void
raw_value(tuya_ddp_t *d, tuya_dval_t raw, tuya_dval_t value)
{
	tuya_dmap_t *mp = new_map(d);
	mp->has_raw = 1;
	mp->raw = raw;
	mp->value = value;
}

static const char *
unit_of(const char *u)
{
	if (strcmp(u, "\xe2\x84\x83") == 0 || strcmp(u, "\xc2\xb0" "C") == 0)   /* U+2103, degree C */
		return "C";
	if (strcmp(u, "\xe2\x84\x89") == 0 || strcmp(u, "\xc2\xb0" "F") == 0)   /* U+2109, degree F */
		return "F";
	return u;
}

static int
says_fault(const char *code)
{
	return strstr(code, "fault") || strstr(code, "alarm") || strstr(code, "error");
}

/* one property of the thing model; 0, or -1 when skipped (why in note) */
static int
property(tuya_dmodel_t *m, const tuya_json_t *j, int p, tuya_sa_t *note)
{
	long long id;
	const char *code = tuya_json_text(j, tuya_json_get(j, p, "code"));
	const char *mode = tuya_json_text(j, tuya_json_get(j, p, "accessMode"));
	int spec = tuya_json_get(j, p, "typeSpec");
	const char *type = tuya_json_text(j, tuya_json_get(j, spec, "type"));
	if (!valid_code(code)) {
		tuya_sa_cats(note, "# skipped: a property without a code seatuya can use\n");
		return -1;
	}
	if (spec_int(j, p, "abilityId", &id) != 0 || id < 1 || id > 65535 || !type) {
		tuya_sa_printf(note, "# skipped: %s (no dp id or no type)\n", code);
		return -1;
	}
	int ro = mode && strcmp(mode, "ro") == 0;
	const char *unit = tuya_json_text(j, tuya_json_get(j, spec, "unit"));
	tuya_dent_t *e;
	tuya_ddp_t *d;

	if (strcmp(type, "bool") == 0) {
		e = new_entity(m, ro ? "binary_sensor" : "switch", code, NULL, NULL);
		new_dp(e, id, "boolean", ro ? "sensor" : "switch");
	} else if (strcmp(type, "value") == 0) {
		long long mn, mx, scale = 0, step = 1;
		e = new_entity(m, ro ? "sensor" : "number", code, NULL, NULL);
		d = new_dp(e, id, "integer", ro ? "sensor" : "value");
		if (unit && *unit)
			d->unit = tuya_xstrdup(unit_of(unit));
		if (spec_int(j, spec, "min", &mn) == 0 && spec_int(j, spec, "max", &mx) == 0
		    && mn <= mx) {
			d->has_range = 1;
			d->min = dv_int(mn);
			d->max = dv_int(mx);
		}
		spec_int(j, spec, "scale", &scale);
		spec_int(j, spec, "step", &step);
		if ((scale > 0 && scale <= 9) || step > 1) {
			tuya_dmap_t *mp = new_map(d);
			if (scale > 0 && scale <= 9) {
				long long f = 1;
				for (long long i = 0; i < scale; i++)
					f *= 10;
				mp->scale = dv_int(f);
			}
			if (step > 1)
				mp->step = dv_int(step);
		}
	} else if (strcmp(type, "enum") == 0) {
		int r = tuya_json_get(j, spec, "range");
		e = new_entity(m, ro ? "sensor" : "select", code, NULL, NULL);
		d = new_dp(e, id, "string", ro ? "sensor" : "option");
		if (!ro && r >= 0)
			for (int v = j->n[r].child; v >= 0; v = j->n[v].next)
				if (j->n[v].kind == TUYA_J_STR)
					raw_value(d, dv_str(j->n[v].text), dv_str(j->n[v].text));
	} else if (strcmp(type, "bitmap") == 0) {
		int l = tuya_json_get(j, spec, "label"), bit = 0;
		e = new_entity(m, "sensor", code, NULL, "diagnostic");
		d = new_dp(e, id, "bitfield", "sensor");
		if (l >= 0)
			for (int v = j->n[l].child; v >= 0; v = j->n[v].next, bit++) {
				if (bit > 30) {
					tuya_sa_printf(note, "# skipped: %s's labels above bit 30\n", code);
					break;
				}
				if (j->n[v].kind == TUYA_J_STR)
					raw_value(d, dv_int(1ll << bit), dv_str(j->n[v].text));
			}
		if (says_fault(code)) {
			e = new_entity(m, "binary_sensor", code, "problem", "diagnostic");
			d = new_dp(e, id, "bitfield", "sensor");
			raw_value(d, dv_int(0), dv_bool(0));
			new_map(d)->value = dv_bool(1);
		}
	} else if (strcmp(type, "string") == 0) {
		e = new_entity(m, ro ? "sensor" : "text", code, NULL, NULL);
		new_dp(e, id, "string", ro ? "sensor" : "value");
	} else {
		tuya_sa_printf(note, "# skipped: %s (dp %lld, type %s)\n", code, id, type);
		return -1;
	}
	return 0;
}

static const char *
thing2dev_s(tuya_cloud_t *c, const char *model_json, const char *product,
    const char *product_name)
{
	tuya_json_t j = { 0 };
	tuya_dmodel_t m = { 0 };
	tuya_sa_t note = { 0 }, text = { 0 }, stem = { 0 };
	const char *ret = NULL;

	if (!model_json || !valid_id(product)) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "no thing model, or a bad product id");
		return NULL;
	}
	c->err.len = 0;
	tuya_sa_cats(&c->err, "");
	if (tuya_json_parse(&j, model_json, &c->err) != 0) {
		char *why = tuya_xstrdup(c->err.s ? c->err.s : "");
		tuya_cloud_fail(c, "the thing model is not JSON: %s", why);
		free(why);
		goto out;
	}
	if (j.n[0].kind != TUYA_J_OBJ || tuya_json_get(&j, 0, "services") < 0) {
		tuya_cloud_fail(c, "the thing model has no services");
		goto out;
	}

	tuya_sa_cats(&stem, "cloud_");
	for (const char *p = product; *p; p++)
		tuya_sa_catc(&stem, isalnum((unsigned char)*p) ? (char)tolower((unsigned char)*p) : '_');
	m.stem = tuya_xstrdup(stem.s);
	m.name = tuya_xstrdup(product_name && *product_name ? product_name : product);
	m.origin = tuya_xstrdup("cloud");
	const char *mid = tuya_json_text(&j, tuya_json_get(&j, 0, "modelId"));
	if (mid)
		m.origin_ver = tuya_xstrdup(mid);
	tuya_dprod_t *pr = tuya_dprod_add(&m);
	pr->id = tuya_xstrdup(product);

	int services = tuya_json_get(&j, 0, "services");
	for (int s = j.n[services].child; s >= 0; s = j.n[s].next) {
		int props = tuya_json_get(&j, s, "properties");
		if (props < 0 || j.n[props].kind != TUYA_J_ARR)
			continue;
		for (int p = j.n[props].child; p >= 0; p = j.n[p].next)
			if (j.n[p].kind == TUYA_J_OBJ)
				property(&m, &j, p, &note);
	}
	if (m.nents == 0) {
		tuya_cloud_fail(c, "the thing model has no property seatuya can use");
		goto out;
	}

	tuya_dmodel_write(&m, DW_NONE, &text);   /* no checksum: it is not an import */
	/* the notes after the first line, "# STEM: seatuya-device(5)" */
	const char *nl = strchr(text.s, '\n');
	c->out.len = 0;
	tuya_sa_catb(&c->out, text.s, (size_t)(nl + 1 - text.s));
	tuya_sa_cats(&c->out, "# made by tuya_thing2dev from the Tuya cloud's thing model\n");
	if (note.len)
		tuya_sa_catb(&c->out, note.s, note.len);
	tuya_sa_cats(&c->out, nl + 1);
	ret = tuya_cloud_ok(c, c->out.s);
out:
	tuya_json_free(&j);
	tuya_dmodel_free(&m);
	tuya_sa_free(&note);
	tuya_sa_free(&text);
	tuya_sa_free(&stem);
	return ret;
}

/* ---- the calls of seatuya.h: a status, and the string through *OUT (always set) ---- */

static int
give(tuya_cloud_t *c, const char *s, const char **out)
{
	*out = s ? s : "";
	if (s)
		return TUYA_OK;
	return c->code ? c->code : TUYA_ERR_PROTOCOL;
}

int
tuya_cloud_call(tuya_cloud_t *c, const char *method, const char *path, const char *body,
    const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, call_s(c, method, path, body), out);
}

int
tuya_cloud_device_info(tuya_cloud_t *c, const char *device_id, const char *key, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, device_info_s(c, device_id, key), out);
}

int
tuya_cloud_device_at(tuya_cloud_t *c, int i, const char *key, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, device_at_s(c, i, key), out);
}

int
tuya_cloud_thing_model(tuya_cloud_t *c, const char *device_id, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, thing_model_s(c, device_id), out);
}

int
tuya_thing2dev(tuya_cloud_t *c, const char *model_json, const char *product_id,
    const char *product_name, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, thing2dev_s(c, model_json, product_id, product_name), out);
}

int
tuya_cloud_error(tuya_cloud_t *c, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	if (!c->failed)
		return TUYA_OK;
	*out = c->err.s ? c->err.s : "";
	return c->code ? c->code : TUYA_ERR_PROTOCOL;
}
