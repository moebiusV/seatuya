/*
 * report.c -- reports of models seatuya does not know: made from the
 * cloud's thing model, sent only after the user's yes (seatuya.h,
 * tuya_report(3)).
 *
 * The answers are kept as events, never as a state to overwrite (POLICIES:
 * the events are kept): $XDG_STATE_HOME/seatuya/report.journal, one JSON
 * object a line (seatuya-report.journal(5)), appended to and never
 * changed.  A product's state is the "after" of its last line, found by
 * reading the journal from the start; the journal's lines are read by the
 * parser hbnf made for the cloud's JSON.  A report the user accepted is
 * kept in $XDG_STATE_HOME/seatuya/reports/PRODUCT.device until it is sent,
 * and after.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "cloud_internal.h"
#include "seatuya_plat.h"
#include "seatuya_cloud.h"
#include "vendor/sha256.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const char tuya_report_default_url[];   /* report_url.c, made by configure */

static const char *const state_names[] = { "unasked", "declined", "accepted", "sent" };

/* a product id, or a category: letters, digits, '_', '-' */
static int
valid_word(const char *s)
{
	if (!s || !*s || strlen(s) > 64)
		return 0;
	for (; *s; s++)
		if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-')
			return 0;
	return 1;
}

static int
state_dir(tuya_cloud_t *c, tuya_sa_t *out, const char *rest)
{
	out->len = 0;
	tuya_sa_cats(out, "");
	tuya_plat_state_dir(out);
	if (out->len == 0)
		return tuya_cloud_failc(c, TUYA_ERR_IO, "no directory for seatuya's state ($XDG_STATE_HOME, $HOME)");
	if (tuya_plat_mkdirs(out->s) != 0)
		return tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot make it", out->s);
	if (rest) {
		tuya_sa_cats(out, "/");
		tuya_sa_cats(out, rest);
	}
	return 0;
}

void
tuya_sha256_hex(const char *s, size_t n, char out[65])
{
	static const char H[] = "0123456789abcdef";
	SHA256_CTX x;
	unsigned char h[32];
	sha256_init(&x);
	sha256_update(&x, (const BC_BYTE *)s, n);
	sha256_final(&x, h);
	for (int i = 0; i < 32; i++) {
		out[2 * i] = H[(h[i] >> 4) & 0xf];
		out[2 * i + 1] = H[h[i] & 0xf];
	}
	out[64] = '\0';
}

/* milliseconds since 1970 as UTC, "2026-12-03T13:40:00.123Z" (Howard Hinnant's civil_from_days) */
void
tuya_iso_time(long long ms, char out[64])
{
	long long s = ms / 1000, days = s / 86400, sod = s % 86400;
	long long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
	long long doe = z - era * 146097;
	long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	long long y = yoe + era * 400, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	long long mp = (5 * doy + 2) / 153, d = doy - (153 * mp + 2) / 5 + 1;
	long long m = mp < 10 ? mp + 3 : mp - 9;
	snprintf(out, 64, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lld.%03lldZ", y + (m <= 2), m, d,
	    sod / 3600, sod / 60 % 60, sod % 60, ms % 1000);
}

static void
json_str(tuya_sa_t *o, const char *s)
{
	tuya_sa_catc(o, '"');
	for (; *s; s++) {
		unsigned char ch = (unsigned char)*s;
		if (ch == '"' || ch == '\\')
			tuya_sa_printf(o, "\\%c", ch);
		else if (ch < 0x20)
			tuya_sa_printf(o, "\\u%04x", ch);
		else
			tuya_sa_catc(o, (char)ch);
	}
	tuya_sa_catc(o, '"');
}

/* one line appended to the journal */
static int
journal(tuya_cloud_t *c, const char *product, int before, int after, const char *event,
    const char *sha, const char *why)
{
	tuya_sa_t path = { 0 }, line = { 0 };
	char t[64];
	int rc = 0;
	if (state_dir(c, &path, "report.journal") != 0) {
		tuya_sa_free(&path);
		return -1;
	}
	tuya_iso_time(tuya_cloud_now_ms(c), t);
	tuya_sa_printf(&line, "{\"t\":\"%s\",\"by\":\"seatuya %s\",\"product\":", t, PACKAGE_VERSION);
	json_str(&line, product);
	tuya_sa_printf(&line, ",\"event\":\"%s\",\"before\":\"%s\",\"after\":\"%s\"", event,
	    state_names[before], state_names[after]);
	if (sha)
		tuya_sa_printf(&line, ",\"sha256\":\"%s\"", sha);
	if (why) {
		tuya_sa_cats(&line, ",\"why\":");
		json_str(&line, why);
	}
	tuya_sa_cats(&line, "}\n");
	/* appended, one write: the program never changes a line it wrote */
	FILE *f = fopen(path.s, "ab");
	if (!f || fwrite(line.s, 1, line.len, f) != line.len || fclose(f) != 0) {
		if (f)
			fclose(f);
		rc = tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot append to it", path.s);
	}
	tuya_sa_free(&path);
	tuya_sa_free(&line);
	return rc;
}

/*
 * A product's state: the "after" of its last line.  Only the first N lines
 * are read when N >= 0 (the tests replay the journal to every step).
 */
int
tuya_report_state_upto(tuya_cloud_t *c, const char *product, long n)
{
	tuya_sa_t path = { 0 }, text = { 0 }, err = { 0 };
	tuya_json_t j = { 0 };
	int state = TUYA_REPORT_UNASKED;
	long lineno = 0;

	if (!valid_word(product)) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "a bad product id");
		return TUYA_ERR_INVAL;
	}
	if (state_dir(c, &path, "report.journal") != 0) {
		tuya_sa_free(&path);
		return TUYA_ERR_IO;
	}
	if (tuya_read_file(path.s, &text) != 0) {   /* no journal: never asked */
		tuya_sa_free(&path);
		c->failed = 0;
		return TUYA_REPORT_UNASKED;
	}
	for (char *p = text.s, *e; p && *p && (n < 0 || lineno < n); p = e ? e + 1 : NULL) {
		e = strchr(p, '\n');
		if (e)
			*e = 0;
		lineno++;
		if (!*p)
			continue;
		err.len = 0;
		tuya_sa_cats(&err, "");
		const char *pr = NULL, *after = NULL;
		if (tuya_json_parse(&j, p, &err) == 0) {
			pr = tuya_json_text(&j, tuya_json_get(&j, 0, "product"));
			after = tuya_json_text(&j, tuya_json_get(&j, 0, "after"));
		}
		int k = -1;
		for (int i = 0; after && i < 4; i++)
			if (strcmp(after, state_names[i]) == 0)
				k = i;
		if (!pr || k < 0) {
			tuya_cloud_fail(c, "%s:%ld: not a line of the journal", path.s, lineno);
			state = TUYA_ERR_PROTOCOL;
			break;
		}
		if (strcmp(pr, product) == 0)
			state = k;
	}
	if (state >= 0)
		c->failed = 0;
	tuya_json_free(&j);
	tuya_sa_free(&path);
	tuya_sa_free(&text);
	tuya_sa_free(&err);
	return state;
}

int
tuya_report_state(tuya_cloud_t *c, const char *product)
{
	if (!c)
		return TUYA_ERR_STATE;
	return tuya_report_state_upto(c, product, -1);
}

static const char *
make_s(tuya_cloud_t *c, const char *device_id)
{
	const char *v = "";
	char *product = NULL, *pname = NULL, *cat = NULL, *model = NULL;
	const char *ret = NULL;

	if (tuya_cloud_device_info(c, device_id, "product_id", &v) != TUYA_OK || !valid_word(v)) {
		if (c->failed == 0)
			tuya_cloud_fail(c, "the device's product id is not one seatuya can use");
		return NULL;
	}
	product = tuya_xstrdup(v);
	if (tuya_cloud_device_info(c, device_id, "product_name", &v) == TUYA_OK)
		pname = tuya_xstrdup(v);
	if (tuya_cloud_device_info(c, device_id, "category", &v) == TUYA_OK && valid_word(v))
		cat = tuya_xstrdup(v);
	if (tuya_cloud_thing_model(c, device_id, &v) != TUYA_OK)
		goto out;
	model = tuya_xstrdup(v);
	if (tuya_thing2dev(c, model, product, pname, &v) != TUYA_OK)
		goto out;

	c->rep.len = 0;
	tuya_sa_printf(&c->rep, "# a report to seatuya: a model it does not know, sent on the user's yes\n"
	    "# seatuya %s\n", PACKAGE_VERSION);
	if (cat)
		tuya_sa_printf(&c->rep, "# category %s\n", cat);
	tuya_sa_cats(&c->rep, v);
	free(c->rep_product);
	c->rep_product = product;
	product = NULL;
	ret = tuya_cloud_ok(c, c->rep.s);
out:
	free(product);
	free(pname);
	free(cat);
	free(model);
	return ret;
}

static const char *
install_s(tuya_cloud_t *c)
{
	tuya_sa_t dirs = { 0 }, path = { 0 };
	const char *ret = NULL;
	if (!c->rep_product) {
		tuya_cloud_failc(c, TUYA_ERR_STATE, "no report made");
		return NULL;
	}
	tuya_plat_model_dirs(&dirs);
	char *nl = dirs.s ? strchr(dirs.s, '\n') : NULL;
	if (!nl) {
		tuya_cloud_failc(c, TUYA_ERR_IO, "no directory for models ($XDG_DATA_HOME, $HOME)");
		goto out;
	}
	tuya_sa_catb(&path, dirs.s, (size_t)(nl - dirs.s));
	if (tuya_plat_mkdirs(path.s) != 0) {
		tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot make it", path.s);
		goto out;
	}
	tuya_sa_cats(&path, "/cloud_");
	for (const char *p = c->rep_product; *p; p++)
		tuya_sa_catc(&path, isalnum((unsigned char)*p) ? (char)tolower((unsigned char)*p) : '_');
	tuya_sa_cats(&path, ".device");
	if (tuya_plat_write_file(path.s, c->rep.s, c->rep.len) != 0) {
		tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot write it", path.s);
		goto out;
	}
	ret = tuya_cloud_ok(c, path.s);
out:
	tuya_sa_free(&dirs);
	tuya_sa_free(&path);
	return ret;
}

int
tuya_report_answer(tuya_cloud_t *c, int yes)
{
	tuya_sa_t path = { 0 };
	char sha[65];
	int before, rc = TUYA_OK;
	if (!c->rep_product) {
		tuya_cloud_failc(c, TUYA_ERR_STATE, "no report made");
		return TUYA_ERR_STATE;
	}
	if ((before = tuya_report_state(c, c->rep_product)) < 0)
		return before;
	tuya_sha256_hex(c->rep.s, c->rep.len, sha);
	if (yes) {
		/* kept, to be sent now or later */
		if (state_dir(c, &path, "reports") != 0 || tuya_plat_mkdirs(path.s) != 0) {
			tuya_sa_free(&path);
			return TUYA_ERR_IO;
		}
		tuya_sa_printf(&path, "/%s.device", c->rep_product);
		if (tuya_plat_write_file(path.s, c->rep.s, c->rep.len) != 0) {
			tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot write it", path.s);
			rc = TUYA_ERR_IO;
		}
		tuya_sa_free(&path);
		if (rc)
			return rc;
	}
	if (journal(c, c->rep_product, before, yes ? TUYA_REPORT_ACCEPTED : TUYA_REPORT_DECLINED,
	    yes ? "yes" : "no", sha, NULL) != 0)
		return TUYA_ERR_IO;
	c->failed = 0;
	return TUYA_OK;
}

/* https://HOST/PATH: HOST letters, digits, '.', '-'; PATH printable, no blank */
static int
split_url(const char *url, tuya_sa_t *host, const char **path)
{
	if (!url || strncmp(url, "https://", 8) != 0)
		return -1;
	const char *h = url + 8, *p = strchr(h, '/');
	if (!p || p == h || p - h > 253)
		return -1;
	for (const char *q = h; q < p; q++)
		if (!isalnum((unsigned char)*q) && *q != '.' && *q != '-')
			return -1;
	for (const char *q = p; *q; q++)
		if ((unsigned char)*q <= 0x20 || (unsigned char)*q >= 0x7f)
			return -1;
	host->len = 0;
	tuya_sa_catb(host, h, (size_t)(p - h));
	*path = p;
	return 0;
}

int
tuya_report_set_url(tuya_cloud_t *c, const char *url)
{
	tuya_sa_t host = { 0 };
	const char *path;
	int bad = url && *url && split_url(url, &host, &path) != 0;
	tuya_sa_free(&host);
	if (bad) {
		tuya_cloud_failc(c, TUYA_ERR_INVAL, "not an address of the form https://HOST/PATH");
		return TUYA_ERR_INVAL;
	}
	free(c->url);
	c->url = url && *url ? tuya_xstrdup(url) : NULL;
	c->failed = 0;
	return TUYA_OK;
}


int
tuya_report_send(tuya_cloud_t *c, const char *product)
{
	tuya_sa_t path = { 0 }, text = { 0 }, host = { 0 }, req = { 0 };
	const char *url = c->url ? c->url : tuya_report_default_url, *upath;
	char sha[65];
	int state, status = 0, rc = TUYA_ERR_IO;

	if ((state = tuya_report_state(c, product)) < 0)
		return state;
	if (state != TUYA_REPORT_ACCEPTED) {
		tuya_cloud_failc(c, TUYA_ERR_STATE, "%s: %s", product, state == TUYA_REPORT_SENT ? "sent already"
		    : "the user has not said yes to sending it");
		return TUYA_ERR_STATE;
	}
	if (!*url || split_url(url, &host, &upath) != 0) {
		tuya_cloud_failc(c, TUYA_ERR_STATE, "no address to send reports to (configure --with-report-url, or "
		    "tuya_report_set_url)");
		rc = TUYA_ERR_STATE;
		goto out;
	}
	if (state_dir(c, &path, "reports") != 0)
		goto out;
	tuya_sa_printf(&path, "/%s.device", product);
	if (tuya_read_file(path.s, &text) != 0) {
		tuya_cloud_failc(c, TUYA_ERR_IO, "%s: cannot read the report kept there", path.s);
		goto out;
	}
	tuya_sha256_hex(text.s, text.len, sha);
	tuya_sa_printf(&req, "POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: seatuya/%s\r\n"
	    "Content-Type: text/plain; charset=utf-8\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
	    upath, host.s, PACKAGE_VERSION, text.len);
	tuya_sa_catb(&req, text.s, text.len);
	if (tuya_cloud_exchange(c, host.s, req.s, req.len, &status) != 0 || status < 200
	    || status > 299) {
		char *why;
		if (status && (status < 200 || status > 299))
			tuya_cloud_fail(c, "%s: HTTP %d", host.s, status);
		why = tuya_xstrdup(c->err.s ? c->err.s : "");
		journal(c, product, state, state, "send failed", sha, why);
		tuya_cloud_fail(c, "%s", why);
		free(why);
		goto out;
	}
	if (journal(c, product, state, TUYA_REPORT_SENT, "sent", sha, NULL) != 0)
		goto out;
	c->failed = 0;
	rc = TUYA_OK;
out:
	tuya_sa_free(&path);
	tuya_sa_free(&text);
	tuya_sa_free(&host);
	tuya_sa_free(&req);
	return rc;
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
tuya_report_make(tuya_cloud_t *c, const char *device_id, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, make_s(c, device_id), out);
}

int
tuya_report_install(tuya_cloud_t *c, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, install_s(c), out);
}

int
tuya_report_url(tuya_cloud_t *c, const char **out)
{
	if (!out)
		return TUYA_ERR_INVAL;
	*out = "";
	if (!c)
		return TUYA_ERR_STATE;
	return give(c, tuya_cloud_ok(c, c->url ? c->url : tuya_report_default_url), out);
}
