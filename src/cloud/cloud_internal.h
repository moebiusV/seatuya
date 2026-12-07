/*
 * cloud_internal.h -- what cloud.c shares with its generated JSON parser
 * (cloud_json.c, from grammars/tuya-cloud.json.hbnf) and with the tests:
 * not part of seatuya.h.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef CLOUD_INTERNAL_H
#define CLOUD_INTERNAL_H

#include <stddef.h>

#include "devmodel.h"
#include "seatuya.h"
#include "seatuya_cloud.h"
#include "sa.h"

/* a JSON text as a tree: node 0 is the root; children and siblings by index, -1 for none */
enum { TUYA_J_OBJ, TUYA_J_ARR, TUYA_J_STR, TUYA_J_NUM, TUYA_J_TRUE, TUYA_J_FALSE, TUYA_J_NULL };

typedef struct {
	int kind;
	char *key;    /* a member's name, unescaped; NULL in an array and at the root */
	char *text;   /* TUYA_J_STR: unescaped (UTF-8); TUYA_J_NUM: as written */
	int child, next;
} tuya_jnode_t;

typedef struct {
	tuya_jnode_t *n;
	size_t len, cap;
} tuya_json_t;

/* 0, or -1 with "LINE:COL: why" in err; the tree is emptied first */
int tuya_json_parse(tuya_json_t *j, const char *text, tuya_sa_t *err);
void tuya_json_free(tuya_json_t *j);
int tuya_json_get(const tuya_json_t *j, int node, const char *key);  /* a member, or -1 */
const char *tuya_json_text(const tuya_json_t *j, int node);  /* a scalar as text, or NULL */
void tuya_json_write(const tuya_json_t *j, int node, tuya_sa_t *out);  /* compact JSON */

/*
 * An HTTP/1.x response: its status and its body (Content-Length,
 * chunked, or to the end).  0, or -1 with why in err.
 */
int tuya_http_body(const char *resp, size_t n, int *status, tuya_sa_t *body, tuya_sa_t *err);

/* src/cloud/https: a TCP connection to HOST:PORT, SECS the limit on each step; a socket, or a
   TUYA_ERR_* */
int tuya_cloud_tcp(const char *host, const char *port, int secs);

/* the handle, shared by cloud.c and report.c */
struct tuya_cloud {
	char *host, *key, *secret;
	char *token;
	long long token_until;   /* ms; 0: no token */
	long long fixed_ms;
	tuya_cloud_send_t send;
	void *arg;
	int replying;            /* inside a send: tuya_cloud_reply is allowed */
	tuya_sa_t reply;         /* the transport's bytes */
	tuya_sa_t body;
	tuya_json_t j;           /* the last reply */
	tuya_json_t dev;         /* the last device's facts */
	char *dev_id;
	tuya_json_t devs;        /* the account's devices */
	int *devv;
	size_t ndevs, capdevs;
	tuya_sa_t out;           /* the string last returned */
	tuya_sa_t err;
	int failed;
	int code;                /* a TUYA_ERR_* for the failure */
	/* report.c: the last report made, its product, the address reports go to (NULL: the
	   built-in one) */
	tuya_sa_t rep;
	char *rep_product;
	char *url;
};

/* the why of a failure (printf-style): -1; a string returned: kept in c->out, the error cleared */
int tuya_cloud_fail(tuya_cloud_t *c, const char *fmt, ...);
int tuya_cloud_failc(tuya_cloud_t *c, int code, const char *fmt, ...);   /* with its code */
const char *tuya_cloud_ok(tuya_cloud_t *c, const char *s);
long long tuya_cloud_now_ms(const tuya_cloud_t *c);
/* REQ to HOST through the transport; the reply's status, and its body in c->body.  0 or -1 */
int tuya_cloud_exchange(tuya_cloud_t *c, const char *host, const char *req, size_t len, int *status);

/* report.c: a product's state from the first N lines of the journal (N < 0: all of it) */
int tuya_report_state_upto(tuya_cloud_t *c, const char *product, long n);

/* report.c, shared with seatuya-collect: the SHA-256 of S in hex; MS (since 1970) as
   "2026-12-03T13:40:00.123Z" */
void tuya_sha256_hex(const char *s, size_t n, char out[65]);
void tuya_iso_time(long long ms, char out[64]);

/* tests: sign with this time (milliseconds since 1970) instead of the clock; 0: the clock */
void tuya_cloud_fix_time(tuya_cloud_t *c, long long ms);

#endif /* CLOUD_INTERNAL_H */
