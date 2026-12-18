/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Device-layer tests.  The network path is exercised against a forked
 * child acting as a Tuya 3.3 device on loopback: a real socket, real
 * framing, real crypto.  POSIX only; the Windows build is verified by
 * cross-compilation, not by running this.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_core.h"
#include "seatuya_crypto.h"
#include "device_link.h"        /* the core's internal calls */
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static int ran = 0, fails = 0;

static void ck(const char *n, int c)
{
	ran++;
	if (!c) { fails++; printf("  FAIL %s\n", n); } else printf("  ok   %s\n", n);
}
static void ck_int(const char *n, long g, long w)
{
	ran++;
	if (g != w) { fails++; printf("  FAIL %-40s got %ld want %ld\n", n, g, w); }
	else printf("  ok   %-40s %ld\n", n, g);
}

/* a string getter's text, "" when it gave a code */
static const char *str_of(int (*get)(const tuya_device_t *, const char **),
    const tuya_device_t *d)
{
	const char *s = NULL;

	get(d, &s);
	return s;
}
static const char *dp_text(const tuya_device_t *d, int i)
{
	const char *s = NULL;

	tuya_dp_str_at(d, i, &s);
	return s;
}

static const char *KEY = "0123456789abcdef";
static const char *DEV = "bfa1b2c3d4e5f60718293a";

static void put32(uint8_t *p, uint32_t v)
{
	p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
	p[2]=(uint8_t)(v>>8);  p[3]=(uint8_t)v;
}
static uint32_t be32(const uint8_t *p)
{
	return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}

/* Frame a 3.3 response the way a device would: retcode, then ciphertext. */
static int dev_response(const char *json, int with_hdr, uint8_t *out)
{
	tuya_aes_t a;
	int pos = 16, enc;

	tuya_aes_init(&a, (const uint8_t *)KEY);
	memset(out, 0, 16);
	put32(out, 0x000055aa);
	put32(out + 4, 1);
	put32(out + 8, 8);              /* STATUS */
	put32(out + pos, 0);
	pos += 4;
	if (with_hdr) { memset(out + pos, 0, 15); memcpy(out + pos, "3.3", 3); pos += 15; }
	enc = tuya_aes_ecb_encrypt(&a, (const uint8_t *)json, (int)strlen(json), out + pos);
	pos += enc;
	put32(out + 12, (uint32_t)(pos + 8 - 16));
	put32(out + pos, tuya_crc32(out, pos));
	put32(out + pos + 4, 0x0000aa55);
	return pos + 8;
}

/* An empty ack as 3.3 devices send it: no ciphertext at all, 28 bytes. */
static int dev_ack(uint8_t *out)
{
	memset(out, 0, 20);
	put32(out, 0x000055aa);
	put32(out + 4, 1);
	put32(out + 8, 7);              /* CONTROL */
	put32(out + 12, 12);            /* retcode + crc + suffix */
	put32(out + 20, tuya_crc32(out, 20));
	put32(out + 24, 0x0000aa55);
	return 28;
}

/* Recover the plaintext request a client sent us. */
static int dev_request(const uint8_t *in, int len, char *out)
{
	tuya_aes_t a;
	int msgsize, off = 16, plen;

	if (len < 24) return -1;
	msgsize = (int)be32(in + 12) + 16;
	if (in[off] == '3' && in[off+1] == '.' && in[off+2] == '3') off += 15;
	plen = msgsize - off - 8;
	if (plen <= 0 || plen % 16) return -1;
	tuya_aes_init(&a, (const uint8_t *)KEY);
	return tuya_aes_ecb_decrypt(&a, in + off, plen, (uint8_t *)out);
}

int main(void)
{
	tuya_device_t *d = NULL;
	enum tuya_protocol p;

	printf("lifecycle\n");
	ck_int("new", tuya_new(&d, "3.3"), TUYA_OK);
	ck("handle non-null", d != NULL);
	{
		/* separate handle: a failed tuya_new nulls its out-param,
		 * which would otherwise clobber the good one above */
		tuya_device_t *bad = NULL;
		ck_int("bad protocol refused",
		       tuya_new(&bad, "9.9"), TUYA_ERR_INVAL);
		ck("failed new leaves out-param NULL", bad == NULL);
	}
	ck_int("short key refused",
	       tuya_set_credentials(d, DEV, "short"), TUYA_ERR_INVAL);
	ck_int("credentials", tuya_set_credentials(d, DEV, KEY), TUYA_OK);
	ck("device id readback", !strcmp(str_of(tuya_device_id, d), DEV));
	{
		const char *h = NULL;

		ck_int("host unset before connect", tuya_host(d, &h), TUYA_ERR_ABSENT);
		ck("and is \"\"", h && !*h);
	}
	ck_int("fd is -1 before connect", (long)tuya_fd(d), -1L);
	ck_int("refresh without connection",
	       tuya_refresh(d), TUYA_ERR_STATE);
	ck_int("errno records last failure", tuya_errno(d), TUYA_ERR_STATE);

	printf("\nprotocol names\n");
	ck_int("parse 3.3", tuya_protocol_parse("3.3", &p), TUYA_OK);
	ck_int("3.3 maps to V33", p, TUYA_PROTO_V33);
	ck_int("3.22 refused: not a wire version",
	       tuya_protocol_parse("3.22", &p), TUYA_ERR_INVAL);
	ck_int("parse junk", tuya_protocol_parse("9.9", &p), TUYA_ERR_INVAL);
	ck("name round trip", !strcmp(({ const char *n = NULL; tuya_protocol_name(TUYA_PROTO_V35, &n); n; }), "3.5"));
	ck("errstr never null", tuya_errstr(-999) != NULL);
	ck("crypto error names the likely cause",
	   strstr(tuya_errstr(TUYA_ERR_CRYPTO), "local key") != NULL);

	printf("\nresult set from a synthetic frame\n");
	{
		uint8_t f[512];
		int n = dev_response("{\"dps\":{\"1\":true,\"2\":580,\"101\":\"auto\",\"107\":0}}", 1, f);
		ck_int("decode", tuya_frame_decode(d, f, n), TUYA_OK);
		ck_int("count", tuya_dp_count(d), 4);
		ck_int("dp 1 is bool", tuya_dp_type_at(d, 0), TUYA_VAL_BOOL);
		ck_int("dp 1 value", tuya_dp_int_at(d, 0), 1);
		ck_int("dp 2 is int", tuya_dp_type_at(d, 1), TUYA_VAL_INT);
		ck_int("dp 2 value", tuya_dp_int_at(d, 1), 580);
		ck_int("dp 101 is string", tuya_dp_type_at(d, 2), TUYA_VAL_STR);
		ck("dp 101 value", !strcmp(dp_text(d, 2), "auto"));
		ck_int("lookup by id", tuya_dp_index(d, 107), 3);
		ck_int("missing id", tuya_dp_index(d, 999), -1);
		ck_int("out of range id", (long)tuya_dp_id_at(d, 99), 0L);
		ck_int("out of range type", tuya_dp_type_at(d, 99), TUYA_VAL_NONE);
		{
			const char *o = NULL;

			ck_int("out of range str", tuya_dp_str_at(d, 99, &o), TUYA_ERR_INVAL);
			ck("and is \"\"", o && !*o);
		}
		ck_int("status_json available", ({ const char *j; tuya_status_json(d, &j); }), TUYA_OK);
	}

	printf("\nnumbers that are not a whole int32 keep their text\n");
	{
		uint8_t f[512];
		int n = dev_response("{\"dps\":{\"4\":2.5,\"5\":3000000000,\"6\":-2147483648,"
		                     "\"7\":1e3,\"8\":-7}}", 1, f);
		ck_int("decode", tuya_frame_decode(d, f, n), TUYA_OK);
		ck_int("count", tuya_dp_count(d), 5);
		ck_int("2.5 is a number", tuya_dp_type_at(d, 0), TUYA_VAL_NUMBER);
		ck("2.5 as written", !strcmp(dp_text(d, 0), "2.5"));
		ck_int("2.5 has no int", tuya_dp_int_at(d, 0), 0);
		ck_int("3000000000 is a number", tuya_dp_type_at(d, 1), TUYA_VAL_NUMBER);
		ck("3000000000 as written", !strcmp(dp_text(d, 1), "3000000000"));
		ck_int("INT32_MIN is an int", tuya_dp_type_at(d, 2), TUYA_VAL_INT);
		ck_int("INT32_MIN", tuya_dp_int_at(d, 2), INT32_MIN);
		ck_int("1e3 is a number", tuya_dp_type_at(d, 3), TUYA_VAL_NUMBER);
		ck_int("-7 is an int", tuya_dp_int_at(d, 4), -7);
		ck("-7 as text", !strcmp(dp_text(d, 4), "-7"));
	}

	printf("\nnested dps (device22 style reply)\n");
	{
		uint8_t f[512];
		int n = dev_response("{\"protocol\":5,\"data\":{\"dps\":{\"101\":42}}}", 1, f);
		ck_int("decode", tuya_frame_decode(d, f, n), TUYA_OK);
		ck_int("dps found under data", tuya_dp_count(d), 1);
		ck_int("value", tuya_dp_int_at(d, 0), 42);
	}

	printf("\nnested arrays and objects in dps (regression)\n");
	{
		uint8_t f[512];
		int n = dev_response("{\"dps\":{\"1\":[10,20,30],\"2\":{\"a\":{\"b\":[1,2]}},\"3\":42}}", 1, f);
		ck_int("decode nested", tuya_frame_decode(d, f, n), TUYA_OK);
		ck_int("count with nested array and object", tuya_dp_count(d), 3);
		ck_int("sibling dp 3 index after nested", tuya_dp_index(d, 3), 2);
		ck_int("sibling dp 3 value after nested", tuya_dp_int_at(d, 2), 42);
	}

	printf("\nno dps in reply is not an error\n");
	{
		uint8_t f[512];
		int n = dev_response("{\"t\":123}", 1, f);
		ck_int("decode ok", tuya_frame_decode(d, f, n), TUYA_OK);
		ck_int("count zero", tuya_dp_count(d), 0);
	}

	printf("\nsettings read back\n");
	ck_int("timeout default", tuya_timeout(d), TUYA_DEFAULT_TIMEOUT_MS);
	ck_int("retry limit default", tuya_retry_limit(d), TUYA_DEFAULT_RETRY_LIMIT);
	ck_int("retry delay default", tuya_retry_delay(d), TUYA_DEFAULT_RETRY_DELAY_MS);
	tuya_set_timeout(d, 2500);
	tuya_set_retry(d, 7, 300);
	ck_int("timeout set", tuya_timeout(d), 2500);
	ck_int("retry limit set", tuya_retry_limit(d), 7);
	ck_int("retry delay set", tuya_retry_delay(d), 300);
	ck_int("a bad retry leaves them", tuya_set_retry(d, -1, 5), TUYA_ERR_INVAL);
	ck_int("retry limit kept", tuya_retry_limit(d), 7);
	ck_int("NULL handle", tuya_retry_limit(NULL), TUYA_ERR_INVAL);
	ck_int("device22 off by default", tuya_device22_enabled(d), 0);
	tuya_device22_enable(d, 5);
	ck_int("device22 on", tuya_device22_enabled(d), 1);
	tuya_device22_enable(d, 0);
	ck_int("device22 off again", tuya_device22_enabled(d), 0);
	ck_int("device22 of NULL", tuya_device22_enabled(NULL), 0);

	printf("\nwrite batching state machine\n");
	ck_int("write without begin", tuya_write_int(d, 1, 5), TUYA_ERR_STATE);
	ck_int("begin", tuya_write_begin(d), TUYA_OK);
	ck_int("add bool", tuya_write_bool(d, 1, 1), TUYA_OK);
	ck_int("add int", tuya_write_int(d, 2, 580), TUYA_OK);
	tuya_write_abort(d);
	ck_int("abort then write refused", tuya_write_bool(d, 1, 1), TUYA_ERR_STATE);
	tuya_write_begin(d);
	ck_int("empty commit refused", tuya_write_commit(d), TUYA_ERR_INVAL);

	tuya_free(d);

	printf("\nsocket states, v1's values\n");
	{
		int lsock, port, c;
		struct sockaddr_in sa;
		socklen_t slen = sizeof sa;
		pid_t pid;
		int st = 0;

		ck_int("v1's numbering", TUYA_SOCK_CONNECTED, 5);
		tuya_new(&d, "3.3");
		tuya_set_credentials(d, DEV, KEY);
		tuya_set_timeout(d, 1000);
		tuya_set_retry(d, 0, 0);
		ck_int("new: disconnected", tuya_socket(d), TUYA_SOCK_DISCONNECTED);
		ck_int("not ready before a connect", tuya_sock_set_ready(d), 0);

		ck_int("no such host", tuya_connect(d, "no-such-host.invalid", 6668),
		       TUYA_ERR_RESOLVE);
		ck_int("state: no such host", tuya_socket(d), TUYA_SOCK_NO_SUCH_HOST);

		/* a port nothing listens on: bind one, then close it */
		lsock = socket(AF_INET, SOCK_STREAM, 0);
		memset(&sa, 0, sizeof sa);
		sa.sin_family = AF_INET;
		sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		bind(lsock, (struct sockaddr *)&sa, sizeof sa);
		getsockname(lsock, (struct sockaddr *)&sa, &slen);
		port = ntohs(sa.sin_port);
		close(lsock);
		ck("refused", tuya_connect(d, "127.0.0.1", port) != TUYA_OK);
		ck_int("state: failed", tuya_socket(d), TUYA_SOCK_FAILED);

		/* no descriptor left for a socket: in a child, whose exit
		   status is the state it saw */
		pid = fork();
		if (pid == 0) {
			struct rlimit rl = { 0, 0 };
			int rc;
			setrlimit(RLIMIT_NOFILE, &rl);
			rc = tuya_connect(d, "127.0.0.1", port);
			_exit(rc == TUYA_ERR_NOMEM ? (int)tuya_socket(d) : 100);
		}
		waitpid(pid, &st, 0);
		ck_int("state: no socket available",
		       WIFEXITED(st) ? WEXITSTATUS(st) : -1, TUYA_SOCK_NO_SOCK_AVAIL);

		/* a device that answers one query, then hangs up */
		lsock = socket(AF_INET, SOCK_STREAM, 0);
		sa.sin_port = 0;
		bind(lsock, (struct sockaddr *)&sa, sizeof sa);
		listen(lsock, 1);
		slen = sizeof sa;
		getsockname(lsock, (struct sockaddr *)&sa, &slen);
		port = ntohs(sa.sin_port);
		pid = fork();
		if (pid == 0) {
			uint8_t in[4096], outb[512];
			int n;
			c = accept(lsock, NULL, NULL);
			n = (int)recv(c, in, sizeof in, 0);
			n = dev_response("{\"dps\":{\"1\":true}}", 0, outb);
			send(c, outb, (size_t)n, 0);
			n = (int)recv(c, in, sizeof in, 0);
			close(c);
			close(lsock);
			_exit(0);
		}
		close(lsock);

		ck_int("connect", tuya_connect(d, "127.0.0.1", port), TUYA_OK);
		ck_int("state: connected", tuya_socket(d), TUYA_SOCK_CONNECTED);
		ck_int("set ready", tuya_sock_set_ready(d), 1);
		ck_int("state: ready", tuya_socket(d), TUYA_SOCK_READY);
		ck_int("ready only once", tuya_sock_set_ready(d), 0);
		ck_int("refresh", tuya_refresh(d), TUYA_OK);
		ck_int("state: ready again after the reply", tuya_socket(d), TUYA_SOCK_READY);
		ck("refresh on a line that is gone", tuya_refresh(d) != TUYA_OK);
		ck_int("state: failed", tuya_socket(d), TUYA_SOCK_FAILED);
		tuya_disconnect(d);
		ck_int("a failure stays one after disconnect", tuya_socket(d), TUYA_SOCK_FAILED);
		waitpid(pid, NULL, 0);
		tuya_free(d);
	}

	printf("\nraw frames: receive, readable, writable\n");
	{
		int lsock, port;
		struct sockaddr_in sa;
		socklen_t slen = sizeof sa;
		pid_t pid;
		uint8_t fb[TUYA_MAX_FRAME], small[16];
		int n;

		lsock = socket(AF_INET, SOCK_STREAM, 0);
		memset(&sa, 0, sizeof sa);
		sa.sin_family = AF_INET;
		sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		bind(lsock, (struct sockaddr *)&sa, sizeof sa);
		listen(lsock, 1);
		getsockname(lsock, (struct sockaddr *)&sa, &slen);
		port = ntohs(sa.sin_port);
		pid = fork();
		if (pid == 0) {
			uint8_t in[4096], outb[1024];
			int c = accept(lsock, NULL, NULL), k;
			/* a query: an ack at once, the status a little later */
			k = (int)recv(c, in, sizeof in, 0);
			k = dev_ack(outb);
			send(c, outb, (size_t)k, 0);
			usleep(50000);
			k = dev_response("{\"dps\":{\"7\":77}}", 0, outb);
			send(c, outb, (size_t)k, 0);
			/* a second query: the status alone */
			k = (int)recv(c, in, sizeof in, 0);
			k = dev_response("{\"dps\":{\"8\":88}}", 0, outb);
			send(c, outb, (size_t)k, 0);
			k = (int)recv(c, in, sizeof in, 0);
			close(c);
			close(lsock);
			_exit(0);
		}
		close(lsock);

		tuya_new(&d, "3.3");
		tuya_set_credentials(d, DEV, KEY);
		tuya_set_timeout(d, 2000);
		ck_int("not readable when not connected", tuya_readable(d), 0);
		ck_int("receive when not connected", tuya_recv_frame(d, fb, (int)sizeof fb, 30),
		       TUYA_ERR_STATE);
		ck_int("connect", tuya_connect(d, "127.0.0.1", port), TUYA_OK);
		ck_int("writable", tuya_writable(d), 1);
		ck_int("not readable: nothing sent", tuya_readable(d), 0);

		n = tuya_frame_build(d, TUYA_CMD_DP_QUERY, NULL, fb, (int)sizeof fb);
		ck_int("send a query", tuya_send(d, fb, n), n);
		n = tuya_recv_frame(d, fb, (int)sizeof fb, 30);
		ck("the ack passed over, the status received", n > 30);
		ck_int("decode it", tuya_frame_decode(d, fb, n), TUYA_OK);
		ck_int("dp 7", tuya_dp_int_at(d, 0), 77);

		n = tuya_frame_build(d, TUYA_CMD_DP_QUERY, NULL, fb, (int)sizeof fb);
		tuya_send(d, fb, n);
		usleep(100000);
		ck_int("readable: the status has come", tuya_readable(d), 1);
		ck_int("too small a buffer", tuya_recv_frame(d, small, (int)sizeof small, 30),
		       TUYA_ERR_NOSPACE);
		ck_int("still readable: the frame stays", tuya_readable(d), 1);
		n = tuya_recv_frame(d, fb, (int)sizeof fb, 30);
		ck_int("then received whole", tuya_frame_decode(d, fb, n), TUYA_OK);
		ck_int("dp 8", tuya_dp_int_at(d, 0), 88);

		tuya_set_nonblocking(d, 1);
		ck_int("nothing there, non-blocking", tuya_recv_frame(d, fb, (int)sizeof fb, 30),
		       TUYA_ERR_AGAIN);
		tuya_set_nonblocking(d, 0);
		tuya_set_timeout(d, 100);
		ck_int("nothing there, blocking", tuya_recv_frame(d, fb, (int)sizeof fb, 30),
		       TUYA_ERR_TIMEOUT);
		tuya_disconnect(d);
		waitpid(pid, NULL, 0);
		tuya_free(d);
	}

	printf("\nend to end over loopback\n");
	{
		int lsock, port;
		struct sockaddr_in sa;
		socklen_t slen = sizeof sa;
		pid_t pid;

		lsock = socket(AF_INET, SOCK_STREAM, 0);
		memset(&sa, 0, sizeof sa);
		sa.sin_family = AF_INET;
		sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		sa.sin_port = 0;
		bind(lsock, (struct sockaddr *)&sa, sizeof sa);
		listen(lsock, 1);
		getsockname(lsock, (struct sockaddr *)&sa, &slen);
		port = ntohs(sa.sin_port);

		pid = fork();
		if (pid == 0) {
			/* child: the device */
			uint8_t in[4096], outb[4096];
			char req[2048];
			int c, n, rl;

			c = accept(lsock, NULL, NULL);
			/* request 1: DP_QUERY */
			n = (int)recv(c, in, sizeof in, 0);
			rl = dev_request(in, n, req);
			(void)rl;
			n = dev_response("{\"dps\":{\"1\":true,\"2\":580}}", 0, outb);
			send(c, outb, (size_t)n, 0);

			/* request 2: CONTROL -- echo what we were told to set */
			n = (int)recv(c, in, sizeof in, 0);
			rl = dev_request(in, n, req);
			if (rl > 0) req[rl] = '\0';
			{
				char reply[1024];
				/* report back whether the dps we saw were well formed */
				snprintf(reply, sizeof reply,
				         "{\"dps\":{\"1\":%s,\"9\":%s}}",
				         strstr(req, "\"1\":true") ? "true" : "false",
				         strstr(req, "\"9\":\"a\\\"b\"") ? "true" : "false");
				n = dev_response(reply, 1, outb);
				send(c, outb, (size_t)n, 0);
			}

			/* request 3: DP_QUERY, answered in two pieces with a
			   pause between, the split inside the header */
			n = (int)recv(c, in, sizeof in, 0);
			n = dev_response("{\"dps\":{\"3\":33}}", 0, outb);
			send(c, outb, 10, 0);
			usleep(100000);
			send(c, outb + 10, (size_t)n - 10, 0);

			/* request 4: CONTROL, answered by an empty ack, the
			   status and a push, all three in one send */
			n = (int)recv(c, in, sizeof in, 0);
			n = dev_response("", 0, outb);
			n += dev_response("{\"dps\":{\"4\":44}}", 0, outb + n);
			rl = dev_response("{\"dps\":{\"5\":55}}", 0, outb + n);
			send(c, outb, (size_t)(n + rl), 0);

			/* request 5: CONTROL with numbers that have fractions */
			n = (int)recv(c, in, sizeof in, 0);
			rl = dev_request(in, n, req);
			if (rl > 0) req[rl] = '\0';
			{
				char reply[256];
				snprintf(reply, sizeof reply, "{\"dps\":{\"6\":%s}}",
				         rl > 0 && strstr(req, "{\"6\":2.5,\"7\":-0.001,\"8\":123456789,\"10\":1e-3}")
				         ? "true" : "false");
				n = dev_response(reply, 0, outb);
				send(c, outb, (size_t)n, 0);
			}

			/* request 6: CONTROL, answered by the ack alone, as a
			   device answers a write that changes nothing */
			n = (int)recv(c, in, sizeof in, 0);
			n = dev_ack(outb);
			send(c, outb, (size_t)n, 0);

			/* request 7: device22 refresh with 64 5-digit poll DPs */
			n = (int)recv(c, in, sizeof in, 0);
			rl = dev_request(in, n, req);
			if (rl > 0) req[rl] = '\0';
			{
				char reply[128];
				snprintf(reply, sizeof reply, "{\"dps\":{\"10000\":%s}}",
				         rl > 0 && strstr(req, "\"10063\":null") ? "1" : "0");
				n = dev_response(reply, 1, outb);
				send(c, outb, (size_t)n, 0);
			}
			/* hold the line until the client has read it all */
			n = (int)recv(c, in, sizeof in, 0);
			close(c);
			close(lsock);
			_exit(0);
		}

		close(lsock);
		tuya_new(&d, "3.3");
		tuya_set_credentials(d, DEV, KEY);
		tuya_set_timeout(d, 2000);
		tuya_set_retry(d, 0, 0);

		ck_int("connect", tuya_connect(d, "127.0.0.1", port), TUYA_OK);
		ck("fd exposed for event loops", tuya_fd(d) >= 0);
		ck_int("socket state", tuya_socket(d), TUYA_SOCK_CONNECTED);

		ck_int("refresh", tuya_refresh(d), TUYA_OK);
		ck_int("dps parsed from the wire", tuya_dp_count(d), 2);
		ck_int("dp 1", tuya_dp_int_at(d, 0), 1);
		ck_int("dp 2", tuya_dp_int_at(d, 1), 580);

		/* batched write, including a string needing JSON escaping */
		tuya_write_begin(d);
		tuya_write_bool(d, 1, 1);
		tuya_write_str(d, 9, "a\"b");
		ck_int("commit", tuya_write_commit(d), TUYA_OK);
		ck_int("device saw dp 1 correctly", tuya_dp_int_at(d, 0), 1);
		ck_int("device saw the escaped string correctly",
		       tuya_dp_int_at(d, 1), 1);

		ck_int("refresh, reply split in two reads", tuya_refresh(d), TUYA_OK);
		ck_int("dp 3 from the joined frame", tuya_dp_int_at(d, 0), 33);

		ck_int("write, three frames in one read", tuya_set_int(d, 4, 44), TUYA_OK);
		ck_int("the ack is passed over for the status", tuya_dp_id_at(d, 0), 4);
		ck_int("dp 4", tuya_dp_int_at(d, 0), 44);
		{
			uint8_t rest[256];
			int left = tuya_recv(d, rest, (int)sizeof rest);
			ck_int("the push waits, whole, for the next read",
			       left, (long)dev_response("{\"dps\":{\"5\":55}}", 0, rest));
		}

		/* fractions, written with a point even where the locale
		   writes a comma (when such a locale is installed) */
		{
			static const char *const comma[] = {
				"de_DE.UTF-8", "de_DE.utf8", "fr_FR.UTF-8", "fr_FR.utf8",
				"nl_NL.UTF-8", "ru_RU.UTF-8"
			};
			size_t k;
			const char *got = NULL;
			for (k = 0; !got && k < sizeof comma / sizeof *comma; k++)
				got = setlocale(LC_NUMERIC, comma[k]);
			printf("  (numbers written under %s)\n", got ? got : "the C locale");
			tuya_write_begin(d);
			ck_int("write 2.5", tuya_write_number(d, 6, "2.5"), TUYA_OK);
			ck_int("write -0.001", tuya_write_number(d, 7, "-0.001"), TUYA_OK);
			ck_int("write 123456789, every digit", tuya_write_number(d, 8, "123456789"), TUYA_OK);
			ck_int("write 1e-3", tuya_write_number(d, 10, "1e-3"), TUYA_OK);
			ck_int("inf refused", tuya_write_number(d, 9, "inf"), TUYA_ERR_INVAL);
			ck_int("nan refused", tuya_write_number(d, 9, "nan"), TUYA_ERR_INVAL);
			ck_int("a comma refused", tuya_write_number(d, 9, "2,5"), TUYA_ERR_INVAL);
			ck_int("empty refused", tuya_write_number(d, 9, ""), TUYA_ERR_INVAL);
			ck_int("a leading zero refused", tuya_write_number(d, 9, "012"), TUYA_ERR_INVAL);
			ck_int("a bare point refused", tuya_write_number(d, 9, "2."), TUYA_ERR_INVAL);
			ck_int("commit", tuya_write_commit(d), TUYA_OK);
			ck_int("the device read them as JSON numbers, with points",
			       tuya_dp_int_at(d, 0), 1);
			setlocale(LC_NUMERIC, "C");
		}

		ck_int("a write answered by the ack alone succeeds",
		       tuya_set_int(d, 2, 580), TUYA_OK);
		ck_int("and reports nothing", tuya_dp_count(d), 0);
		ck_int("with an empty answer", ({ const char *j; tuya_status_json(d, &j); }), TUYA_ERR_ABSENT);

		{
			uint16_t poll_dps[64];
			for (int pk = 0; pk < 64; pk++)
				poll_dps[pk] = (uint16_t)(10000 + pk);
			ck_int("set 64 5-digit poll dps", tuya_set_poll_dps(d, poll_dps, 64), TUYA_OK);
			ck_int("enable device22", tuya_device22_enable(d, 1), TUYA_OK);
			ck_int("device22 refresh with 64 5-digit dps", tuya_refresh(d), TUYA_OK);
			ck_int("device22 query carried dp 10063", tuya_dp_int_at(d, 0), 1);
			tuya_device22_enable(d, 0);
		}

		tuya_disconnect(d);
		ck_int("fd gone after disconnect", (long)tuya_fd(d), -1L);
		ck_int("state: disconnected", tuya_socket(d), TUYA_SOCK_DISCONNECTED);
		tuya_free(d);
		waitpid(pid, NULL, 0);
	}

	printf("\n%d checks, %d failures\n", ran, fails);
	return fails != 0;
}
