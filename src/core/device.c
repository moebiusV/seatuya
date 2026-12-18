/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * seatuya device layer.
 *
 * Turns the frame codec into the accessor ABI published in
 * <seatuya.h>: one handle, a fixed result set, index accessors, and
 * round trips against a real deadline.
 *
 * No allocation anywhere.  The corpus maximum is 122 data points on
 * one device (holman_wx2_taptimer), so a 128-entry result set covers
 * every device in tuya-local with room to spare; overflow truncates
 * and is reported rather than growing a buffer.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_core.h"
#include "seatuya_frame.h"
#include "seatuya_plat.h"
#include "seatuya_crypto.h"
#include "device_link.h"

#include "vendor/jsmn.h"

#include <errno.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

enum {
	MAX_DPS      = 128,   /* corpus max is 122                        */
	MAX_STRLEN   = 256,   /* corpus max string is 230                 */
	MAX_TOKENS   = 512,
	MAX_POLL_DPS = 64,
	HOSTLEN      = 128
};

struct tuya_dp {
	uint16_t id;
	int      type;                 /* enum tuya_value_type            */
	int32_t  ival;
	int      soff;                 /* offset into strpool, -1 if none */
};

struct tuya_device {
	unsigned refs;       /* handles that use it: tuya_free lets go of one (an object keeps one) */
	/* configuration */
	char        device_id[32];
	char        local_key[17];
	char        host[HOSTLEN];
	int         port;
	enum tuya_protocol proto;
	int         device22;
	uint16_t    poll_dps[MAX_POLL_DPS];
	int         n_poll_dps;

	/* transport */
	tuya_sock_t sock;
	enum tuya_socket_state sockstate;
	int         connected;
	int         nonblocking;
	int         timeout_ms;
	int         retry_limit;
	int         retry_delay_ms;
	int         last_err;

	/* optional wire trace (debugging) */
	void      (*trace)(void *ctx, int tx, const unsigned char *buf, int len);
	void       *trace_ctx;

	/* codec */
	struct tuya_frame_ctx fc;

	/* result set */
	struct tuya_dp dps[MAX_DPS];
	int         n_dps;
	int         truncated;
	char        strpool[4096];
	int         strused;
	char        valbuf[32];   /* scratch for dp_str_at on integer DPs */

	/* scratch, all handle-owned; see the invalidation rule */
	char        json[TUYA_MAX_FRAME];
	int         jsonlen;
	uint8_t     wire[TUYA_MAX_FRAME];
	/* bytes received and not yet used: the rest of a read that held
	   more than one frame, or the start of a frame still arriving */
	uint8_t     rx[2 * TUYA_MAX_FRAME];
	int         rxlen;
	char        dpsbuf[2048];      /* pending batched write           */
	int         dpsused;
	int         batching;

	/* the entity layer's (device_link.h) */
	tuya_link_t link;
};

static int sock_send_traced(tuya_device_t *d, const unsigned char *buf, int n);
static int next_frame(tuya_device_t *d, int64_t deadline);
static void drop_frame(tuya_device_t *d, int n);


/* ------------------------------------------------------------------ */
/*  Small helpers                                                     */
/* ------------------------------------------------------------------ */

static int fail(tuya_device_t *d, int err)
{
	d->last_err = err;
	return err;
}

static int ok(tuya_device_t *d)
{
	d->last_err = TUYA_OK;
	return TUYA_OK;
}

const char *tuya_version(void)     { return PACKAGE_VERSION; }
int         tuya_abi_version(void) { return 2; }

const char *tuya_errstr(int err)
{
	switch (err) {
	case TUYA_OK:            return "ok";
	case TUYA_ERR_INVAL:     return "invalid argument";
	case TUYA_ERR_NOMEM:     return "out of memory";
	case TUYA_ERR_STATE:     return "wrong state";
	case TUYA_ERR_RESOLVE:   return "host did not resolve";
	case TUYA_ERR_CONNECT:   return "connection failed";
	case TUYA_ERR_TIMEOUT:   return "timed out";
	case TUYA_ERR_IO:        return "i/o error";
	case TUYA_ERR_PROTOCOL:  return "malformed frame";
	case TUYA_ERR_CRYPTO:    return "decryption failed (wrong local key?)";
	case TUYA_ERR_SESSION:   return "session negotiation failed";
	case TUYA_ERR_DEVICE:    return "device reported an error";
	case TUYA_ERR_NOSPACE:   return "buffer too small";
	case TUYA_ERR_AGAIN:     return "would block";
	case TUYA_ERR_ABSENT:    return "not set";
	default:                 return "unknown error";
	}
}

int tuya_protocol_parse(const char *s, enum tuya_protocol *out)
{
	if (!s || !out) return TUYA_ERR_INVAL;
	if (!strcmp(s, "3.1")) { *out = TUYA_PROTO_V31; return TUYA_OK; }
	if (!strcmp(s, "3.3")) { *out = TUYA_PROTO_V33; return TUYA_OK; }
	if (!strcmp(s, "3.4")) { *out = TUYA_PROTO_V34; return TUYA_OK; }
	if (!strcmp(s, "3.5")) { *out = TUYA_PROTO_V35; return TUYA_OK; }
	/*
	 * "3.22" is deliberately NOT accepted here.  It is a tuya-local
	 * spelling for 3.3 firmware needing the device22 remapping, and
	 * it is resolved into a version plus a flag by the catalogue
	 * generator when the YAML is read.  Nothing downstream of that
	 * read should ever see it.
	 */
	return TUYA_ERR_INVAL;
}

int tuya_set_protocol(tuya_device_t *d, const char *version)
{
	enum tuya_protocol proto;

	if (!d) return TUYA_ERR_INVAL;
	if (d->connected) return fail(d, TUYA_ERR_STATE);
	if (tuya_protocol_parse(version, &proto) != TUYA_OK ||
	    !tuya_proto_for(proto))
		return fail(d, TUYA_ERR_INVAL);

	d->proto = proto;
	if (d->local_key[0] &&
	    tuya_frame_ctx_init(&d->fc, proto, d->local_key) != TUYA_OK)
		return fail(d, TUYA_ERR_INVAL);
	return ok(d);
}

int tuya_protocol_name(enum tuya_protocol p, const char **out)
{
	const struct tuya_proto_ops *o = tuya_proto_for(p);

	if (!out) return TUYA_ERR_INVAL;
	*out = o ? o->name : "";
	return o ? TUYA_OK : TUYA_ERR_INVAL;
}

/* ------------------------------------------------------------------ */
/*  Lifecycle                                                         */
/* ------------------------------------------------------------------ */

int tuya_new(tuya_device_t **out, const char *version)
{
	tuya_device_t *d;
	enum tuya_protocol proto;

	if (!out) return TUYA_ERR_INVAL;
	*out = NULL;
	if (tuya_protocol_parse(version, &proto) != TUYA_OK ||
	    !tuya_proto_for(proto))
		return TUYA_ERR_INVAL;

	d = (tuya_device_t *)calloc(1, sizeof *d);
	if (!d) return TUYA_ERR_NOMEM;

	if (tuya_plat_init() != TUYA_OK) { free(d); return TUYA_ERR_STATE; }

	d->refs           = 1;
	d->proto          = proto;
	d->sock           = TUYA_SOCK_INVALID;
	d->sockstate      = TUYA_SOCK_DISCONNECTED;
	d->port           = TUYA_DEFAULT_PORT;
	d->timeout_ms     = TUYA_DEFAULT_TIMEOUT_MS;
	d->retry_limit    = TUYA_DEFAULT_RETRY_LIMIT;
	d->retry_delay_ms = TUYA_DEFAULT_RETRY_DELAY_MS;
	*out = d;
	return TUYA_OK;
}

static void secure_zero(void *p, size_t n)
{
	volatile unsigned char *v = p;
	while (n--)
		*v++ = 0;
}

void tuya_device_retain(tuya_device_t *d)
{
	if (d) d->refs++;
}

void tuya_free(tuya_device_t *d)
{
	if (!d) return;
	if (d->refs > 1) { d->refs--; return; }
	if (d->connected) tuya_disconnect(d);
	/* the key is the only secret here; do not leave it in freed memory */
	secure_zero(d->local_key, sizeof d->local_key);
	secure_zero(&d->fc, sizeof d->fc);
	if (d->link.free_es)
		d->link.free_es(d->link.es);
	tuya_plat_cleanup();
	free(d);
}

int tuya_set_credentials(tuya_device_t *d, const char *device_id,
                         const char *local_key)
{
	if (!d || !device_id || !local_key) return TUYA_ERR_INVAL;
	if (strlen(device_id) >= sizeof d->device_id) return fail(d, TUYA_ERR_INVAL);
	if (strlen(local_key) != 16) return fail(d, TUYA_ERR_INVAL);

	snprintf(d->device_id, sizeof d->device_id, "%s", device_id);
	memcpy(d->local_key, local_key, 16);
	d->local_key[16] = '\0';

	if (tuya_frame_ctx_init(&d->fc, d->proto, d->local_key) != TUYA_OK)
		return fail(d, TUYA_ERR_INVAL);
	return ok(d);
}

/*
 * A string handed out through *OUT is always a string: S when it holds
 * something, else "" with TUYA_ERR_ABSENT; "" with TUYA_ERR_STATE when
 * there is no handle at all.  A caller that ignores the code never holds
 * a NULL.
 */
static int string_out(const tuya_device_t *d, const char *s, const char **out)
{
	if (!out) return TUYA_ERR_INVAL;
	*out = "";
	if (!d) return TUYA_ERR_STATE;
	if (!s || !s[0]) return TUYA_ERR_ABSENT;
	*out = s;
	return TUYA_OK;
}

int tuya_device_id(const tuya_device_t *d, const char **out)
{
	return string_out(d, d ? d->device_id : NULL, out);
}
int tuya_local_key(const tuya_device_t *d, const char **out)
{
	return string_out(d, d ? d->local_key : NULL, out);
}
int tuya_host(const tuya_device_t *d, const char **out)
{
	return string_out(d, d ? d->host : NULL, out);
}

/* ------------------------------------------------------------------ */
/*  Settings                                                          */
/* ------------------------------------------------------------------ */

int tuya_set_timeout(tuya_device_t *d, int ms)
{
	if (!d || ms < 0) return TUYA_ERR_INVAL;
	d->timeout_ms = ms;
	return ok(d);
}

int tuya_set_retry(tuya_device_t *d, int limit, int delay_ms)
{
	if (!d || limit < 0 || delay_ms < 0) return TUYA_ERR_INVAL;
	d->retry_limit = limit;
	d->retry_delay_ms = delay_ms;
	return ok(d);
}

int tuya_timeout(const tuya_device_t *d)
{
	return d ? d->timeout_ms : TUYA_ERR_INVAL;
}
int tuya_retry_limit(const tuya_device_t *d)
{
	return d ? d->retry_limit : TUYA_ERR_INVAL;
}
int tuya_retry_delay(const tuya_device_t *d)
{
	return d ? d->retry_delay_ms : TUYA_ERR_INVAL;
}

int tuya_set_nonblocking(tuya_device_t *d, int enable)
{
	if (!d) return TUYA_ERR_INVAL;
	d->nonblocking = enable ? 1 : 0;
	if (d->connected) tuya_sock_nonblocking(d->sock, d->nonblocking);
	return ok(d);
}

int tuya_device22_enable(tuya_device_t *d, int enable)
{
	if (!d) return TUYA_ERR_INVAL;
	d->device22 = enable ? 1 : 0;
	return ok(d);
}

int tuya_device22_enabled(const tuya_device_t *d)
{
	return d ? d->device22 : 0;
}

/* tuya_set_device22, tuya_is_device22: seatuya.h.  The poll set is the
   keys of null_dps_json's top object; jsmn tokenises it without
   allocating. */
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json)
{
	jsmn_parser p;
	jsmntok_t tok[130];
	uint16_t ids[64];
	int n, i, k = 0;

	if (!dev) return;
	if (!null_dps_json) {
		tuya_device22_enable(dev, 0);
		tuya_set_poll_dps(dev, NULL, 0);
		return;
	}
	jsmn_init(&p);
	n = jsmn_parse(&p, null_dps_json, strlen(null_dps_json), tok,
	               sizeof tok / sizeof *tok);
	if (n > 0 && tok[0].type == JSMN_OBJECT) {
		/* the keys of the top object: every other token, values flat */
		for (i = 1; i + 1 < n && k < (int)(sizeof ids / sizeof *ids); i += 2) {
			char num[8];
			int len = tok[i].end - tok[i].start;
			long v;
			char *end;

			if (tok[i].type != JSMN_STRING || len <= 0 || len >= (int)sizeof num)
				continue;
			memcpy(num, null_dps_json + tok[i].start, (size_t)len);
			num[len] = '\0';
			v = strtol(num, &end, 10);
			if (*end == '\0' && v > 0 && v <= 65535) ids[k++] = (uint16_t)v;
		}
	}
	if (k == 0) ids[k++] = 1;      /* no key: {"1":null}, as before */
	tuya_set_poll_dps(dev, ids, k);
	tuya_device22_enable(dev, 1);
}


bool tuya_is_device22(const tuya_device_t *dev)
{
	return tuya_device22_enabled(dev) == 1;
}

int tuya_set_poll_dps(tuya_device_t *d, const uint16_t *dps, int n)
{
	if (!d) return TUYA_ERR_INVAL;
	if (n < 0 || n > MAX_POLL_DPS) return fail(d, TUYA_ERR_INVAL);
	if (n > 0 && !dps) return fail(d, TUYA_ERR_INVAL);

	d->n_poll_dps = n;
	if (n > 0) memcpy(d->poll_dps, dps, (size_t)n * sizeof *dps);
	return ok(d);
}

intptr_t tuya_fd(const tuya_device_t *d)
{
	return (d && d->connected) ? d->sock : -1;
}
enum tuya_protocol tuya_protocol(const tuya_device_t *d)
{
	return d ? d->proto : TUYA_PROTO_V33;
}
enum tuya_session_state tuya_session(const tuya_device_t *d)
{
	return d ? (enum tuya_session_state)d->fc.session : TUYA_SESSION_INVALID;
}
enum tuya_socket_state tuya_socket(const tuya_device_t *d)
{
	return d ? d->sockstate : TUYA_SOCK_DISCONNECTED;
}
int tuya_sock_set_ready(tuya_device_t *d)
{
	if (!d || d->sockstate != TUYA_SOCK_CONNECTED) return 0;
	d->sockstate = TUYA_SOCK_READY;
	return 1;
}

/* the state a failed connect leaves, from its error */
static enum tuya_socket_state connect_failed(int rc)
{
	if (rc == TUYA_ERR_RESOLVE) return TUYA_SOCK_NO_SUCH_HOST;
	if (rc == TUYA_ERR_NOMEM)   return TUYA_SOCK_NO_SOCK_AVAIL;
	if (rc == TUYA_ERR_AGAIN)   return TUYA_SOCK_CONNECTING;
	return TUYA_SOCK_FAILED;
}
int tuya_errno(const tuya_device_t *d)
{
	return d ? d->last_err : TUYA_ERR_INVAL;
}

/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

static int negotiate(tuya_device_t *d)
{
	int n, rc;

	if (!d->fc.ops->session_start) {
		d->fc.session = TUYA_SESSION_ESTABLISHED;
		return TUYA_OK;
	}

	n = d->fc.ops->session_start(&d->fc, d->wire, (int)sizeof d->wire);
	if (n < 0) return n;
	if (sock_send_traced(d, d->wire, n) != n) return TUYA_ERR_IO;

	n = next_frame(d, tuya_now_ms() + d->timeout_ms);
	if (n < 0) return n;

	rc = d->fc.ops->session_finish(&d->fc, d->rx, n,
	                               d->wire, (int)sizeof d->wire);
	drop_frame(d, n);
	if (rc < 0) return rc;
	n = rc;
	if (sock_send_traced(d, d->wire, n) != n) return TUYA_ERR_IO;
	return TUYA_OK;
}

int tuya_connect(tuya_device_t *d, const char *host, int port)
{
	int rc = tuya_connect_tcp(d, host, port);

	if (rc != TUYA_OK) return rc;
	return tuya_negotiate(d);
}

int tuya_negotiate(tuya_device_t *d)
{
	int rc;

	if (!d) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);
	rc = negotiate(d);
	if (rc != TUYA_OK) { tuya_disconnect(d); return fail(d, rc); }
	return ok(d);
}

int tuya_session_begin(tuya_device_t *d)
{
	int n;

	if (!d) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);
	if (!d->fc.ops->session_start) {
		d->fc.session = TUYA_SESSION_ESTABLISHED;
		return ok(d);
	}
	n = d->fc.ops->session_start(&d->fc, d->wire, (int)sizeof d->wire);
	if (n < 0) return fail(d, n);
	if (sock_send_traced(d, d->wire, n) != n) return fail(d, TUYA_ERR_IO);
	return ok(d);
}

int tuya_session_end(tuya_device_t *d, const unsigned char *in, int len)
{
	int n;

	if (!d || !in) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);
	if (!d->fc.ops->session_finish) {
		d->fc.session = TUYA_SESSION_ESTABLISHED;
		return ok(d);
	}
	if (d->fc.session != TUYA_SESSION_STARTING)
		return fail(d, TUYA_ERR_STATE);
	n = d->fc.ops->session_finish(&d->fc, in, len,
	                              d->wire, (int)sizeof d->wire);
	if (n < 0) return fail(d, n);
	if (sock_send_traced(d, d->wire, n) != n) return fail(d, TUYA_ERR_IO);
	return ok(d);
}

int tuya_connect_tcp(tuya_device_t *d, const char *host, int port)
{
	int rc;

	if (!d || !host) return TUYA_ERR_INVAL;
	if (!d->device_id[0] || !d->local_key[0]) return fail(d, TUYA_ERR_STATE);
	if (d->connected) tuya_disconnect(d);

	if (host != d->host)            /* tuya_reconnect passes d->host */
		snprintf(d->host, sizeof d->host, "%s", host);
	d->port = port ? port : TUYA_DEFAULT_PORT;

	rc = tuya_tcp_connect(d->host, d->port, d->timeout_ms,
	                      d->nonblocking, &d->sock);
	if (rc != TUYA_OK) {
		d->sockstate = connect_failed(rc);
		d->connected = 0;
		return fail(d, rc);
	}

	d->connected = 1;
	d->sockstate = TUYA_SOCK_CONNECTED;
	d->fc.session = TUYA_SESSION_INVALID;
	d->fc.seqno = 0;
	return ok(d);
}

int tuya_connect_resume(tuya_device_t *d)
{
	int rc;

	if (!d) return TUYA_ERR_INVAL;
	if (d->sock == TUYA_SOCK_INVALID) return fail(d, TUYA_ERR_STATE);

	rc = tuya_tcp_connect_finish(d->sock);
	if (rc != TUYA_OK) { d->sockstate = TUYA_SOCK_FAILED; return fail(d, rc); }

	d->connected = 1;
	d->sockstate = TUYA_SOCK_CONNECTED;
	rc = negotiate(d);
	if (rc != TUYA_OK) { tuya_disconnect(d); return fail(d, rc); }
	return ok(d);
}

int tuya_reconnect(tuya_device_t *d)
{
	if (!d) return TUYA_ERR_INVAL;
	if (!d->host[0]) return fail(d, TUYA_ERR_STATE);
	return tuya_connect(d, d->host, d->port);
}

void tuya_disconnect(tuya_device_t *d)
{
	if (!d) return;
	if (d->sock != TUYA_SOCK_INVALID) tuya_sock_close(d->sock);
	d->sock = TUYA_SOCK_INVALID;
	d->connected = 0;
	d->fc.session = TUYA_SESSION_INVALID;
	d->rxlen = 0;
	/* as tuyapp's disconnect: a connect in flight has failed; a line
	   that was up is down; a failure stays a failure */
	if (d->sockstate == TUYA_SOCK_CONNECTING)
		d->sockstate = TUYA_SOCK_FAILED;
	else if (d->sockstate == TUYA_SOCK_CONNECTED ||
	         d->sockstate == TUYA_SOCK_READY ||
	         d->sockstate == TUYA_SOCK_RECEIVING)
		d->sockstate = TUYA_SOCK_DISCONNECTED;
}

/* ------------------------------------------------------------------ */
/*  Result set                                                        */
/* ------------------------------------------------------------------ */

static void result_clear(tuya_device_t *d)
{
	d->n_dps = 0;
	d->strused = 0;
	d->truncated = 0;
}

static int str_intern(tuya_device_t *d, const char *s, int len)
{
	int off = d->strused;

	if (len < 0) len = 0;
	if (len > MAX_STRLEN) len = MAX_STRLEN;
	if (off + len + 1 > (int)sizeof d->strpool) return -1;

	memcpy(d->strpool + off, s, (size_t)len);
	d->strpool[off + len] = '\0';
	d->strused = off + len + 1;
	return off;
}

/* Advance past the token at IDX and all of its nested descendants. */
static int jsmn_skip(const jsmntok_t *tok, int n, int idx)
{
	int i, next;

	if (idx >= n) return n;
	next = idx + 1;
	if (tok[idx].type == JSMN_OBJECT) {
		for (i = 0; i < tok[idx].size && next < n; i++) {
			next = jsmn_skip(tok, n, next); /* key */
			next = jsmn_skip(tok, n, next); /* value */
		}
	} else if (tok[idx].type == JSMN_ARRAY) {
		for (i = 0; i < tok[idx].size && next < n; i++)
			next = jsmn_skip(tok, n, next);
	}
	return next;
}

/*
 * Walk the "dps" object of a decoded response into the result set.
 * jsmn tokenises without allocating; we never build a document.
 */
static int parse_dps(tuya_device_t *d, const char *json, int len)
{
	jsmn_parser p;
	jsmntok_t tok[MAX_TOKENS];
	int n, i, dps_at = -1, count, k;

	result_clear(d);

	jsmn_init(&p);
	n = jsmn_parse(&p, json, (size_t)len, tok, MAX_TOKENS);
	if (n < 0) return TUYA_ERR_PROTOCOL;

	/* find the "dps" key at any depth; devices nest it under "data" */
	for (i = 0; i < n - 1; i++) {
		if (tok[i].type == JSMN_STRING &&
		    tok[i].end - tok[i].start == 3 &&
		    strncmp(json + tok[i].start, "dps", 3) == 0 &&
		    tok[i + 1].type == JSMN_OBJECT) {
			dps_at = i + 1;
			break;
		}
	}
	if (dps_at < 0) return TUYA_OK;          /* valid, simply no dps */

	count = tok[dps_at].size;
	k = dps_at + 1;

	for (i = 0; i < count && k + 1 < n; i++) {
		const jsmntok_t *kt = &tok[k], *vt = &tok[k + 1];
		struct tuya_dp *dp;
		char idbuf[16];
		int klen = kt->end - kt->start, vlen = vt->end - vt->start;

		k = jsmn_skip(tok, n, k + 1);

		if (d->n_dps >= MAX_DPS) { d->truncated = 1; break; }
		if (klen <= 0 || klen >= (int)sizeof idbuf) continue;

		memcpy(idbuf, json + kt->start, (size_t)klen);
		idbuf[klen] = '\0';

		dp = &d->dps[d->n_dps];
		dp->id = (uint16_t)strtoul(idbuf, NULL, 10);
		dp->soff = -1;
		dp->ival = 0;

		switch (vt->type) {
		case JSMN_PRIMITIVE:
			if (json[vt->start] == 't')      { dp->type = TUYA_VAL_BOOL; dp->ival = 1; }
			else if (json[vt->start] == 'f') { dp->type = TUYA_VAL_BOOL; dp->ival = 0; }
			else if (json[vt->start] == 'n') { dp->type = TUYA_VAL_NONE; }
			else {
				/* a whole number that fits int32 is INT; any other
				   number (2.5, 1e3, 3000000000) keeps its text as
				   NUMBER, where strtol would have cut it */
				char nb[32], *end = nb;
				long long v = 0;
				int whole = vlen > 0 && vlen < (int)sizeof nb;
				if (whole) {
					memcpy(nb, json + vt->start, (size_t)vlen);
					nb[vlen] = '\0';
					errno = 0;
					v = strtoll(nb, &end, 10);
					whole = *end == '\0' && errno == 0 &&
					    v >= INT32_MIN && v <= INT32_MAX;
				}
				if (whole) {
					dp->type = TUYA_VAL_INT;
					dp->ival = (int32_t)v;
				} else {
					dp->type = TUYA_VAL_NUMBER;
					dp->soff = str_intern(d, json + vt->start, vlen);
				}
			}
			break;
		case JSMN_STRING:
			dp->type = TUYA_VAL_STR;
			dp->soff = str_intern(d, json + vt->start, vlen);
			break;
		default:
			dp->type = TUYA_VAL_JSON;
			dp->soff = str_intern(d, json + vt->start, vlen);
			break;
		}
		d->n_dps++;
	}
	if (d->link.on_result)
		d->link.on_result(d);
	return TUYA_OK;
}

tuya_link_t *tuya_device_link(tuya_device_t *d) { return d ? &d->link : NULL; }
int tuya_device_fail(tuya_device_t *d, int err) { return d ? fail(d, err) : err; }

int tuya_dp_count(const tuya_device_t *d) { return d ? d->n_dps : 0; }

int tuya_dp_index(const tuya_device_t *d, uint16_t dp)
{
	int i;
	if (!d) return -1;
	for (i = 0; i < d->n_dps; i++) if (d->dps[i].id == dp) return i;
	return -1;
}

static const struct tuya_dp *at(const tuya_device_t *d, int i)
{
	if (!d || i < 0 || i >= d->n_dps) return NULL;
	return &d->dps[i];
}

uint16_t tuya_dp_id_at(const tuya_device_t *d, int i)
{
	const struct tuya_dp *p = at(d, i);
	return p ? p->id : 0;
}
int tuya_dp_type_at(const tuya_device_t *d, int i)
{
	const struct tuya_dp *p = at(d, i);
	return p ? p->type : TUYA_VAL_NONE;
}
int32_t tuya_dp_int_at(const tuya_device_t *d, int i)
{
	const struct tuya_dp *p = at(d, i);
	return p ? p->ival : 0;
}
int tuya_dp_str_at(const tuya_device_t *d, int i, const char **out)
{
	const struct tuya_dp *p = at(d, i);

	if (!out) return TUYA_ERR_INVAL;
	*out = "";
	if (!p) return TUYA_ERR_INVAL;
	if (p->soff >= 0) {
		*out = d->strpool + p->soff;
		return TUYA_OK;
	}
	/* integer dp: format into the scratch buffer so every caller
	 * that treats dp_str_at as a universal raw-value accessor
	 * (class layer, bitfield reader) works without a separate
	 * int/str branch.  valbuf is the ONLY mutable field behind a
	 * const pointer; it exists exactly for this. */
	if (p->type == TUYA_VAL_BOOL || p->type == TUYA_VAL_INT) {
		struct tuya_device *dw = (struct tuya_device *)d;
		snprintf(dw->valbuf, sizeof(dw->valbuf), "%d", (int)p->ival);
		*out = dw->valbuf;
		return TUYA_OK;
	}
	return TUYA_ERR_ABSENT;
}
int tuya_status_json(const tuya_device_t *d, const char **out)
{
	return string_out(d, (d && d->jsonlen > 0) ? d->json : NULL, out);
}

/* ------------------------------------------------------------------ */
/*  Round trip                                                        */
/* ------------------------------------------------------------------ */

static int exchange(tuya_device_t *d, enum tuya_command cmd, const char *dps)
{
	char payload[2048];
	int n, rc = 0, used = 0, attempt;
	int is_query = (cmd == TUYA_CMD_DP_QUERY || cmd == TUYA_CMD_DP_QUERY_NEW);
	int recv_attempts = is_query ? 3 : 1;

	if (!d->connected) return fail(d, TUYA_ERR_STATE);

	/* whole frames that came before the request cannot answer it (a
	   push, or a late reply to an earlier one): let them go; the start
	   of a frame still arriving stays, to keep the stream in step */
	for (;;) {
		n = tuya_frame_size(d->rx, d->rxlen);
		if (n <= 0 || n > d->rxlen) break;
		drop_frame(d, n);
	}

	for (attempt = 0; ; attempt++) {
		n = tuya_gen_payload(cmd, d->device_id, dps,
		                     payload, (int)sizeof payload);
		if (n < 0) return fail(d, n);

		n = d->fc.ops->build(&d->fc, cmd, payload, n,
		                     d->wire, (int)sizeof d->wire);
		if (n < 0) return fail(d, n);

		if (sock_send_traced(d, d->wire, n) == n) {
			/*
			 * Mirror tinytuya's _send_receive(): 200 ms settle
			 * before reading, multiple receive attempts for
			 * queries (3), single for writes (1).  Queries skip
			 * empty acks and retry; device22 CONTROL_NEW acks
			 * are empty so we keep reading until deadline.
			 * Each attempt gets a fresh timeout (original uses
			 * 30 s per receive; we use the device timeout). */
			int acked = 0;          /* an empty frame came back */

			for (int r = 0; r < recv_attempts; r++) {
				int64_t att_deadline;
				tuya_sleep_ms(200);
				att_deadline = tuya_now_ms() + d->timeout_ms;
				for (;;) {
					int code = 0;

					n = next_frame(d, att_deadline);
					if (n == TUYA_ERR_TIMEOUT && acked && !is_query) {
						/* a write the device acked and
						   did not answer: it changed
						   nothing to report (a value set
						   to what it was) */
						d->jsonlen = 0;
						d->json[0] = '\0';
						result_clear(d);
						return ok(d);
					}
					if (n < 0) { rc = n; break; }

					rc = d->fc.ops->decode(&d->fc, d->rx, n, d->json,
					                       (int)sizeof d->json, &code, &used);
					drop_frame(d, n);
					if (rc >= 0) {
						if (rc == 0) acked = 1;
						/* an empty frame is an ack: the
						   answer comes after it; but a
						   heartbeat's answer is empty */
						if (rc == 0 && cmd != TUYA_CMD_HEART_BEAT &&
						    tuya_now_ms() < att_deadline)
							continue;
						/* query: skip empty ack, try next attempt */
						if (is_query && rc == 0 && r + 1 < recv_attempts)
							break;
						d->jsonlen = rc;
						parse_dps(d, d->json, rc);
						return ok(d);
					}
					break;
				}
				if (rc != TUYA_ERR_TIMEOUT && rc != TUYA_ERR_IO)
					break;
			}
		} else {
			rc = TUYA_ERR_IO;
		}

		if (attempt >= d->retry_limit) return fail(d, rc);
		if (rc != TUYA_ERR_IO && rc != TUYA_ERR_TIMEOUT)
			return fail(d, rc);

		tuya_disconnect(d);
		tuya_sleep_ms(d->retry_delay_ms);
		if (tuya_reconnect(d) != TUYA_OK) return fail(d, rc);
	}
}

int tuya_refresh(tuya_device_t *d)
{
	if (!d) return TUYA_ERR_INVAL;

	if (d->device22) {
		/*
		 * No "give me everything" query exists on this firmware, so
		 * ask for a named set with null values.  The JSON is built
		 * here rather than accepted from the caller: an ABI that
		 * takes JSON forces every binding to emit JSON.
		 */
		/* Holds up to MAX_POLL_DPS (64) 5-digit DP IDs: 64*13 + 3 = 835 bytes */
		char m[1024];
		int i, o = 0, w;

		if (d->n_poll_dps <= 0) return fail(d, TUYA_ERR_STATE);
		w = snprintf(m + o, sizeof m - (size_t)o, "{");
		if (w < 0 || (size_t)w >= sizeof m - (size_t)o) return fail(d, TUYA_ERR_NOSPACE);
		o += w;
		for (i = 0; i < d->n_poll_dps; i++) {
			w = snprintf(m + o, sizeof m - (size_t)o, "%s\"%u\":null",
			             i ? "," : "", (unsigned)d->poll_dps[i]);
			if (w < 0 || (size_t)w >= sizeof m - (size_t)o) return fail(d, TUYA_ERR_NOSPACE);
			o += w;
		}
		w = snprintf(m + o, sizeof m - (size_t)o, "}");
		if (w < 0 || (size_t)w >= sizeof m - (size_t)o) return fail(d, TUYA_ERR_NOSPACE);
		return exchange(d, TUYA_CMD_CONTROL_NEW, m);
	}
	{
		enum tuya_command qcmd = TUYA_CMD_DP_QUERY;
		if (d->proto == TUYA_PROTO_V34 || d->proto == TUYA_PROTO_V35)
			qcmd = TUYA_CMD_DP_QUERY_NEW;
		return exchange(d, qcmd, NULL);
	}
}

int tuya_ping(tuya_device_t *d)
{
	if (!d) return TUYA_ERR_INVAL;
	return exchange(d, TUYA_CMD_HEART_BEAT, NULL);
}

/* ------------------------------------------------------------------ */
/*  Writes                                                            */
/* ------------------------------------------------------------------ */

int tuya_write_begin(tuya_device_t *d)
{
	if (!d) return TUYA_ERR_INVAL;
	d->dpsused = 0;
	d->batching = 1;
	d->dpsbuf[0] = '\0';
	return ok(d);
}

void tuya_write_abort(tuya_device_t *d)
{
	if (!d) return;
	d->batching = 0;
	d->dpsused = 0;
}

/*
 * Append "<dp>":<literal>, where literal is already valid JSON.
 * Callers format the value; nothing here interprets a format string
 * whose argument list varies by type.
 */
static int write_add(tuya_device_t *d, uint16_t dp, const char *literal)
{
	int n, room;

	if (!d || !literal) return TUYA_ERR_INVAL;
	if (!d->batching) return fail(d, TUYA_ERR_STATE);

	room = (int)sizeof d->dpsbuf - d->dpsused;
	n = snprintf(d->dpsbuf + d->dpsused, (size_t)room, "%s\"%u\":%s",
	             d->dpsused ? "," : "", (unsigned)dp, literal);

	if (n < 0 || n >= room) {
		d->dpsbuf[d->dpsused] = '\0';
		return fail(d, TUYA_ERR_NOSPACE);
	}
	d->dpsused += n;
	return ok(d);
}

/*
 * Quote and escape per RFC 8259.  A device name or wifi SSID may
 * legitimately contain a quote or backslash, and an unescaped one
 * would produce a payload the device rejects -- or, worse, one it
 * misparses.
 */
static int json_quote(const char *in, char *out, int cap)
{
	int i = 0, o = 0;

	if (o + 1 >= cap) return TUYA_ERR_NOSPACE;
	out[o++] = '"';
	for (i = 0; in[i]; i++) {
		unsigned char c = (unsigned char)in[i];
		if (c == '"' || c == '\\') {
			if (o + 2 >= cap) return TUYA_ERR_NOSPACE;
			out[o++] = '\\';
			out[o++] = (char)c;
		} else if (c < 0x20) {
			if (o + 6 >= cap) return TUYA_ERR_NOSPACE;
			o += snprintf(out + o, (size_t)(cap - o), "\\u%04x", c);
		} else {
			if (o + 2 >= cap) return TUYA_ERR_NOSPACE;
			out[o++] = (char)c;
		}
	}
	if (o + 2 > cap) return TUYA_ERR_NOSPACE;
	out[o++] = '"';
	out[o] = '\0';
	return o;
}

int tuya_write_bool(tuya_device_t *d, uint16_t dp, int value)
{
	return write_add(d, dp, value ? "true" : "false");
}

int tuya_write_int(tuya_device_t *d, uint16_t dp, int32_t value)
{
	char lit[16];
	snprintf(lit, sizeof lit, "%ld", (long)value);
	return write_add(d, dp, lit);
}

/* 1 when S is a JSON number: -?(0|[1-9][0-9]*)(.[0-9]+)?([eE][+-]?[0-9]+)? */
static int json_number(const char *s)
{
	if (*s == '-') s++;
	if (*s == '0') s++;
	else if (*s >= '1' && *s <= '9')
		while (*s >= '0' && *s <= '9') s++;
	else return 0;
	if (*s == '.') {
		s++;
		if (*s < '0' || *s > '9') return 0;
		while (*s >= '0' && *s <= '9') s++;
	}
	if (*s == 'e' || *s == 'E') {
		s++;
		if (*s == '+' || *s == '-') s++;
		if (*s < '0' || *s > '9') return 0;
		while (*s >= '0' && *s <= '9') s++;
	}
	return *s == '\0';
}

/*
 * A number given as text goes into the frame exactly as given, so no
 * digit is lost and no locale can change the point; it must be a JSON
 * number (so never inf or nan), and short.
 */
int tuya_write_number(tuya_device_t *d, uint16_t dp, const char *text)
{
	if (!d) return TUYA_ERR_INVAL;
	if (!text || strlen(text) > 40 || !json_number(text))
		return fail(d, TUYA_ERR_INVAL);
	return write_add(d, dp, text);
}

int tuya_write_str(tuya_device_t *d, uint16_t dp, const char *value)
{
	char lit[MAX_STRLEN * 6 + 3];      /* worst case: every byte -> \u00xx */
	int n;

	if (!value) return TUYA_ERR_INVAL;
	n = json_quote(value, lit, (int)sizeof lit);
	if (n < 0) return fail(d, n);
	return write_add(d, dp, lit);
}

int tuya_write_commit(tuya_device_t *d)
{
	char obj[sizeof ((tuya_device_t *)0)->dpsbuf + 4];   /* room for {} */
	int rc;

	if (!d) return TUYA_ERR_INVAL;
	if (!d->batching) return fail(d, TUYA_ERR_STATE);
	if (d->dpsused == 0) { d->batching = 0; return fail(d, TUYA_ERR_INVAL); }

	snprintf(obj, sizeof obj, "{%s}", d->dpsbuf);
	d->batching = 0;
	d->dpsused = 0;

	{
		enum tuya_command wcmd = TUYA_CMD_CONTROL;
		if (d->device22 || d->proto == TUYA_PROTO_V34 ||
		    d->proto == TUYA_PROTO_V35)
			wcmd = TUYA_CMD_CONTROL_NEW;
		rc = exchange(d, wcmd, obj);
	}
	return rc;
}

int tuya_set_bool(tuya_device_t *d, uint16_t dp, int v)
{
	int rc = tuya_write_begin(d);
	if (rc != TUYA_OK) return rc;
	rc = tuya_write_bool(d, dp, v);
	if (rc != TUYA_OK) { tuya_write_abort(d); return rc; }
	return tuya_write_commit(d);
}
int tuya_set_int(tuya_device_t *d, uint16_t dp, int32_t v)
{
	int rc = tuya_write_begin(d);
	if (rc != TUYA_OK) return rc;
	rc = tuya_write_int(d, dp, v);
	if (rc != TUYA_OK) { tuya_write_abort(d); return rc; }
	return tuya_write_commit(d);
}
int tuya_set_number(tuya_device_t *d, uint16_t dp, const char *text)
{
	int rc = tuya_write_begin(d);
	if (rc != TUYA_OK) return rc;
	rc = tuya_write_number(d, dp, text);
	if (rc != TUYA_OK) { tuya_write_abort(d); return rc; }
	return tuya_write_commit(d);
}
int tuya_set_str(tuya_device_t *d, uint16_t dp, const char *v)
{
	int rc = tuya_write_begin(d);
	if (rc != TUYA_OK) return rc;
	rc = tuya_write_str(d, dp, v);
	if (rc != TUYA_OK) { tuya_write_abort(d); return rc; }
	return tuya_write_commit(d);
}

/* ------------------------------------------------------------------ */
/*  Raw frame access                                                  */
/* ------------------------------------------------------------------ */

int tuya_frame_build(tuya_device_t *d, enum tuya_command cmd,
                     const char *payload, unsigned char *out, int cap)
{
	char gen[2048];
	int n;

	if (!d || !out) return TUYA_ERR_INVAL;
	if (!d->fc.ops) return fail(d, TUYA_ERR_STATE);   /* no credentials, no codec yet */
	if (!payload) {
		n = tuya_gen_payload(cmd, d->device_id, NULL, gen, (int)sizeof gen);
		if (n < 0) return fail(d, n);
		payload = gen;
	} else {
		n = (int)strlen(payload);
	}
	n = d->fc.ops->build(&d->fc, cmd, payload, n, out, cap);
	if (n < 0) return fail(d, n);
	return n;
}

int tuya_frame_decode(tuya_device_t *d, const unsigned char *in, int len)
{
	int rc, used = 0, code = 0;

	if (!d || !in) return TUYA_ERR_INVAL;
	if (!d->fc.ops) return fail(d, TUYA_ERR_STATE);
	rc = d->fc.ops->decode(&d->fc, in, len, d->json, (int)sizeof d->json,
	                       &code, &used);
	if (rc < 0) return fail(d, rc);
	d->jsonlen = rc;
	parse_dps(d, d->json, rc);
	return ok(d);
}

/* a send that fires the trace hook (tx = 1) if set; received frames are
   traced as they are used (drop_frame) */
static int sock_send_traced(tuya_device_t *d, const unsigned char *buf, int n)
{
	if (d->trace) d->trace(d->trace_ctx, 1, buf, n);
	if (d->sockstate == TUYA_SOCK_READY) d->sockstate = TUYA_SOCK_RECEIVING;
	return tuya_sock_send(d->sock, buf, n);
}

/*
 * Make sure a whole frame starts at d->rx[0], reading until DEADLINE as
 * needed; returns its size, TUYA_ERR_TIMEOUT, TUYA_ERR_IO, or
 * TUYA_ERR_PROTOCOL when the bytes there do not start a frame (they are
 * thrown away: the stream has lost its place).  A read may bring several
 * frames, or part of one; what is left after this frame waits in d->rx for
 * the next call.  There is always room for a whole frame: a frame is at
 * most TUYA_MAX_FRAME bytes and d->rx holds two.
 */
static int next_frame(tuya_device_t *d, int64_t deadline)
{
	for (;;) {
		int n = tuya_frame_size(d->rx, d->rxlen), got, remain, rc;

		if (n < 0) { d->rxlen = 0; return n; }
		if (n > 0 && n <= d->rxlen) {
			if (d->sockstate == TUYA_SOCK_RECEIVING)
				d->sockstate = TUYA_SOCK_READY;
			return n;
		}

		remain = (int)(deadline - tuya_now_ms());
		if (remain < 0) remain = 0;
		rc = tuya_sock_wait(d->sock, 0, remain);
		if (rc == 0) return TUYA_ERR_TIMEOUT;
		if (rc < 0)  { d->sockstate = TUYA_SOCK_FAILED; return rc; }

		got = tuya_sock_recv(d->sock, d->rx + d->rxlen,
		                     (int)sizeof d->rx - d->rxlen);
		if (got <= 0) { d->sockstate = TUYA_SOCK_FAILED; return TUYA_ERR_IO; }
		d->rxlen += got;
	}
}

/* The frame of N bytes at d->rx[0] is used: trace it and let it go. */
static void drop_frame(tuya_device_t *d, int n)
{
	if (n <= 0 || n > d->rxlen) return;
	if (d->trace) d->trace(d->trace_ctx, 0, d->rx, n);
	d->rxlen -= n;
	memmove(d->rx, d->rx + n, (size_t)d->rxlen);
}

void tuya_set_trace(tuya_device_t *d, tuya_trace_fn cb,
        void *ctx)
{
	if (!d) return;
	d->trace = cb;
	d->trace_ctx = ctx;
}

int tuya_send(tuya_device_t *d, const unsigned char *buf, int len)
{
	if (!d || !buf) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);
	return sock_send_traced(d, buf, len);
}

int tuya_recv(tuya_device_t *d, unsigned char *buf, int cap)
{
	if (!d || !buf) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);
	if (d->rxlen > 0) {
		/* bytes an exchange read past its frame come first */
		int n = cap < d->rxlen ? cap : d->rxlen;
		if (n <= 0) return 0;
		memcpy(buf, d->rx, (size_t)n);
		d->rxlen -= n;
		memmove(d->rx, d->rx + n, (size_t)d->rxlen);
		if (d->sockstate == TUYA_SOCK_RECEIVING) d->sockstate = TUYA_SOCK_READY;
		return n;
	}
	{
		int n = tuya_sock_recv(d->sock, buf, cap);
		if (n > 0 && d->sockstate == TUYA_SOCK_RECEIVING)
			d->sockstate = TUYA_SOCK_READY;
		if (n == 0 || (n < 0 && n != TUYA_ERR_AGAIN))
			d->sockstate = TUYA_SOCK_FAILED;
		return n;
	}
}

int tuya_recv_frame(tuya_device_t *d, unsigned char *buf, int cap,
                    int minsize)
{
	int64_t deadline;

	if (!d || !buf || cap < 0) return TUYA_ERR_INVAL;
	if (!d->connected) return fail(d, TUYA_ERR_STATE);

	deadline = tuya_now_ms() + (d->nonblocking ? 0 : d->timeout_ms);
	for (;;) {
		int n = next_frame(d, deadline);

		if (n == TUYA_ERR_TIMEOUT && d->nonblocking)
			return fail(d, TUYA_ERR_AGAIN);
		if (n < 0) return fail(d, n);
		if (n < minsize) { drop_frame(d, n); continue; }   /* an ack */
		if (n > cap) return fail(d, TUYA_ERR_NOSPACE);     /* it stays */
		memcpy(buf, d->rx, (size_t)n);
		drop_frame(d, n);
		ok(d);
		return n;
	}
}

int tuya_readable(const tuya_device_t *d)
{
	if (!d || !d->connected) return 0;
	if (d->rxlen > 0) return 1;
	return tuya_sock_wait(d->sock, 0, 0) == 1;
}

int tuya_writable(const tuya_device_t *d)
{
	if (!d || !d->connected) return 0;
	return tuya_sock_wait(d->sock, 1, 0) == 1;
}

int tuya_open(tuya_device_t **out, const char *device_id, const char *host,
              const char *local_key, const char *version)
{
	tuya_device_t *d;
	int rc;

	if (!out) return TUYA_ERR_INVAL;
	*out = NULL;

	rc = tuya_new(&d, version);
	if (rc != TUYA_OK) return rc;

	rc = tuya_set_credentials(d, device_id, local_key);
	if (rc != TUYA_OK) { tuya_free(d); return rc; }

	rc = tuya_connect(d, host, 0);
	if (rc != TUYA_OK) { tuya_free(d); return rc; }

	*out = d;
	return TUYA_OK;
}
