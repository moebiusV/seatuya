/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * fakedev -- a pretend Tuya device on 127.0.0.1:6668, for seatuya's tests.
 *
 *     fakedev -v VERSION -k KEY -i DEVID -l LOG [-s DPS] [-1] [-T TIME]
 *             [-t SECS]
 *
 *   -v VERSION  3.1, 3.3, 3.4 or 3.5: the protocol it speaks
 *   -k KEY      the local key, 16 characters
 *   -i DEVID    the device id it reports
 *   -l LOG      every request, one line each (below)
 *   -s DPS      the data points it starts with, a flat JSON object
 *               (default {"1":false,"2":0,"3":"hello"})
 *   -1          answer a write with one frame at a time: the
 *               acknowledgement, then the status in a write of its own
 *               (by default both go in one write, as devices often do)
 *   -T TIME     the time it reports in "t", always TIME (default: the
 *               clock), so that every frame is the same on every run
 *   -t SECS     exit after SECS seconds (default 300), in case it is
 *               left behind
 *
 * It speaks the protocol as real devices do, with tinytuya (the
 * reference implementation, research/2026-12-03-tinytuya) as the
 * description of the device's side:
 *   3.1  plaintext JSON, except CONTROL: base64 of AES-128-ECB, signed
 *        with 16 characters of an MD5 hex digest; replies in plaintext
 *   3.3  AES-128-ECB with the local key; a "3.3" + 12-byte header in the
 *        clear on every command but DP_QUERY and UPDATEDPS
 *   3.4  a session key negotiated first (SESS_KEY_NEG_START/RESP/
 *        FINISH); AES-128-ECB and an HMAC-SHA256 trailer, both with the
 *        local key during negotiation and the session key after it; a
 *        "3.4" + 12-byte header inside the encryption on most commands
 *   3.5  the same negotiation; 6699 frames in AES-128-GCM; the device's
 *        return code is the first 4 bytes of its plaintext
 * Where a client departs from that in a way a device might forgive, the
 * fake accepts it and logs a NOTE, so a test sees exactly where it
 * departs: a 3.1 signature of 24 characters, a 3.4 control without its
 * header, a 3.4 HMAC with the local key after the session.  A frame no
 * device could read (bad CRC, bad HMAC, bad tag) is logged BAD and
 * dropped.
 *
 * The log, one line per event, each begun with the number of its
 * connection (1 for the first accepted, and so on), so that a reader can
 * put each connection's lines together however the events interleave:
 *   CONNECT, CLOSE
 *   NEG_START, NEG_FINISH ok, NEG_FINISH BAD
 *   QUERY (DP_QUERY or DP_QUERY_NEW), UPDATEDPS, HEART_BEAT
 *   CONTROL 1=true 2=5        the data points written, as sent
 *   UNKNOWN cmd N
 *   NOTE ..., BAD ...
 *
 * One state, shared by up to four connections at once.  It prints
 * "ready" when it listens.
 */

#include "config.h"
#include "seatuya_crypto.h"

#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>

enum {
	PORT = 6668, MAXFRAME = 8192, MAXCLIENTS = 4, MAXDPS = 32,
	P55AA = 0x000055aa, S55AA = 0x0000aa55,
	P6699 = 0x00006699, S6699 = 0x00009966,
	CMD_NEG_START = 3, CMD_NEG_RESP = 4, CMD_NEG_FINISH = 5,
	CMD_CONTROL = 7, CMD_STATUS = 8, CMD_HEART_BEAT = 9,
	CMD_DP_QUERY = 10, CMD_CONTROL_NEW = 13, CMD_DP_QUERY_NEW = 16,
	CMD_UPDATEDPS = 18
};

enum ver { V31, V33, V34, V35 };

struct client {
	int fd;
	uint8_t buf[MAXFRAME];
	size_t have;
	/* the session, 3.4 and 3.5 */
	int established;
	uint8_t client_nonce[16], device_nonce[16];
	tuya_aes_t session;
	uint8_t session_key[16];
	uint32_t seq;
	int id;                         /* its number, for the log */
};

static enum ver ver;
static char key[17], devid[64];
static tuya_aes_t local_aes;
static FILE *reqlog;
static int split_writes;
static long fixed_time;

static long
now(void)
{
	return fixed_time ? fixed_time : (long)time(NULL);
}

static struct { char id[8]; char val[128]; } dps[MAXDPS];
static int ndps;

/* ---------------------------------------------------------------- */

static void
put_be32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

static uint32_t
get_be32(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
	    | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static volatile sig_atomic_t stopping;

static void
on_term(int sig)
{
	(void)sig;
	stopping = 1;
}

static int conn_id;                     /* the connection being served */

static void
note(const char *fmt, const char *a)
{
	fprintf(reqlog, "%d ", conn_id);
	fprintf(reqlog, fmt, a);
	fputc('\n', reqlog);
	fflush(reqlog);
}

static void
random_bytes(uint8_t *p, size_t n)
{
	int fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
	if (fd < 0 || read(fd, p, n) != (ssize_t)n) {
		fprintf(stderr, "fakedev: no /dev/urandom\n");
		exit(2);
	}
	close(fd);
}

/* ---------------------------------------------------------------- */
/*  Data points: a flat object of id -> JSON value text              */

static void
dp_set(const char *id, const char *val)
{
	int i;
	for (i = 0; i < ndps; i++)
		if (strcmp(dps[i].id, id) == 0)
			break;
	if (i == ndps) {
		if (ndps == MAXDPS)
			return;
		snprintf(dps[ndps].id, sizeof dps[ndps].id, "%s", id);
		ndps++;
	}
	snprintf(dps[i].val, sizeof dps[i].val, "%s", val);
}

/* the pairs of the first object after "dps" (or of S itself when it has
   none): "id": value, with value true, false, a number or a string.
   Calls FN for each; returns how many. */
static int
dp_walk(const char *s, void (*fn)(const char *, const char *, void *), void *arg)
{
	const char *p = strstr(s, "\"dps\"");
	int n = 0;
	p = p ? strchr(p, '{') : strchr(s, '{');
	if (!p)
		return 0;
	p++;
	for (;;) {
		char id[8], val[128];
		size_t k = 0;
		while (*p == ' ' || *p == ',')
			p++;
		if (*p != '"')
			break;
		p++;
		while (*p && *p != '"' && k < sizeof id - 1)
			id[k++] = *p++;
		id[k] = '\0';
		if (*p++ != '"')
			break;
		while (*p == ' ' || *p == ':')
			p++;
		k = 0;
		if (*p == '"') {
			val[k++] = *p++;
			while (*p && *p != '"' && k < sizeof val - 2) {
				if (*p == '\\' && p[1])
					val[k++] = *p++;
				val[k++] = *p++;
			}
			if (*p != '"')
				break;
			val[k++] = *p++;
		} else
			while (*p && *p != ',' && *p != '}' && *p != ' '
			    && k < sizeof val - 1)
				val[k++] = *p++;
		val[k] = '\0';
		if (k == 0)
			break;
		fn(id, val, arg);
		n++;
	}
	return n;
}

/* a write; null asks for the value and changes nothing (device22's
   query is a CONTROL_NEW of {"1":null,...}) */
static void
set_one(const char *id, const char *val, void *arg)
{
	(void)arg;
	if (strcmp(val, "null") != 0)
		dp_set(id, val);
}

/* the data points written, as JSON, into ARG (a 1024-byte buffer) */
static void
add_one(const char *id, const char *val, void *arg)
{
	char *out = arg;
	size_t n = strlen(out);
	if (strcmp(val, "null") == 0)           /* answered with what it is */
		for (int i = 0; i < ndps; i++)
			if (strcmp(dps[i].id, id) == 0)
				val = dps[i].val;
	snprintf(out + n, 1024 - n, "%s\"%s\":%s", out[1] ? "," : "", id, val);
}

static void
dps_json(char *out, size_t cap)
{
	size_t n = (size_t)snprintf(out, cap, "{");
	for (int i = 0; i < ndps && n < cap; i++)
		n += (size_t)snprintf(out + n, cap - n, "%s\"%s\":%s",
		    i ? "," : "", dps[i].id, dps[i].val);
	if (n < cap)
		snprintf(out + n, cap - n, "}");
}

/* ---------------------------------------------------------------- */
/*  Frames from the device                                           */

static const char *const VHDR[] = { "3.1", "3.3", "3.4", "3.5" };

/* a frame for C's client, CMD, carrying JSON (may be empty); returns its
   length in OUT */
static int
build(struct client *c, uint32_t seq, int cmd, const char *json, int with_hdr,
    uint8_t *out)
{
	uint8_t plain[MAXFRAME];
	int plen = 0, jlen = (int)strlen(json), pos;
	const tuya_aes_t *aes = c->established ? &c->session : &local_aes;

	if (ver == V35) {
		uint8_t iv[12], tag[16];
		memset(plain, 0, 4);                    /* the return code */
		plen = 4;
		if (with_hdr) {
			memset(plain + plen, 0, 15);
			memcpy(plain + plen, "3.5", 3);
			plen += 15;
		}
		memcpy(plain + plen, json, (size_t)jlen);
		plen += jlen;
		memset(out, 0, 18);
		put_be32(out, P6699);
		put_be32(out + 6, seq);
		put_be32(out + 10, (uint32_t)cmd);
		put_be32(out + 14, (uint32_t)(12 + plen + 16));
		random_bytes(iv, sizeof iv);
		memcpy(out + 18, iv, 12);
		tuya_aes_gcm_encrypt(aes, iv, out + 4, 14, plain, plen,
		    out + 30, tag);
		memcpy(out + 30 + plen, tag, 16);
		put_be32(out + 46 + plen, S6699);
		return 50 + plen;
	}

	put_be32(out, P55AA);
	put_be32(out + 4, seq);
	put_be32(out + 8, (uint32_t)cmd);
	memset(out + 16, 0, 4);                         /* the return code */
	pos = 20;
	if (ver == V31) {
		memcpy(out + pos, json, (size_t)jlen);
		pos += jlen;
	} else if (ver == V33) {
		if (with_hdr) {
			memset(out + pos, 0, 15);
			memcpy(out + pos, "3.3", 3);
			pos += 15;
		}
		/* nothing to say is said with no ciphertext at all: the
		   28-byte acknowledgement tuyapp's receive() skips */
		if (jlen > 0)
			pos += tuya_aes_ecb_encrypt(&local_aes,
			    (const uint8_t *)json, jlen, out + pos);
	} else {                                        /* 3.4 */
		if (with_hdr) {
			memset(plain, 0, 15);
			memcpy(plain, "3.4", 3);
			plen = 15;
		}
		memcpy(plain + plen, json, (size_t)jlen);
		plen += jlen;
		pos += tuya_aes_ecb_encrypt(aes, plain, plen, out + pos);
	}
	if (ver == V34) {
		put_be32(out + 12, (uint32_t)(pos + 36 - 16));
		tuya_hmac_sha256(c->established ? c->session_key
		    : (const uint8_t *)key, 16, out, pos, out + pos);
		put_be32(out + pos + 32, S55AA);
		return pos + 36;
	}
	put_be32(out + 12, (uint32_t)(pos + 8 - 16));
	put_be32(out + pos, tuya_crc32(out, pos));
	put_be32(out + pos + 4, S55AA);
	return pos + 8;
}

/* the negotiation reply: the device's nonce and the HMAC of the
   client's, under the local key (no version header, no JSON) */
static int
build_neg_resp(struct client *c, uint32_t seq, uint8_t *out)
{
	uint8_t body[48];
	char raw[49];
	memcpy(body, c->device_nonce, 16);
	tuya_hmac_sha256((const uint8_t *)key, 16, c->client_nonce, 16,
	    body + 16);
	/* build() takes a C string; the body is binary, so frame it here */
	(void)raw;
	if (ver == V35) {
		uint8_t plain[52], iv[12], tag[16];
		memset(plain, 0, 4);
		memcpy(plain + 4, body, 48);
		memset(out, 0, 18);
		put_be32(out, P6699);
		put_be32(out + 6, seq);
		put_be32(out + 10, CMD_NEG_RESP);
		put_be32(out + 14, 12 + 52 + 16);
		random_bytes(iv, sizeof iv);
		memcpy(out + 18, iv, 12);
		tuya_aes_gcm_encrypt(&local_aes, iv, out + 4, 14, plain, 52,
		    out + 30, tag);
		memcpy(out + 82, tag, 16);
		put_be32(out + 98, S6699);
		return 102;
	}
	put_be32(out, P55AA);
	put_be32(out + 4, seq);
	put_be32(out + 8, CMD_NEG_RESP);
	memset(out + 16, 0, 4);
	int pos = 20 + tuya_aes_ecb_encrypt(&local_aes, body, 48, out + 20);
	put_be32(out + 12, (uint32_t)(pos + 36 - 16));
	tuya_hmac_sha256((const uint8_t *)key, 16, out, pos, out + pos);
	put_be32(out + pos + 32, S55AA);
	return pos + 36;
}

static void
send_all(int fd, const uint8_t *p, int n)
{
	while (n > 0) {
		ssize_t w = write(fd, p, (size_t)n);
		if (w <= 0)
			return;
		p += w;
		n -= (int)w;
	}
}

/* ---------------------------------------------------------------- */
/*  Frames from the client                                           */

/* the commands that carry no "3.x" header in 3.4 and 3.5 (tinytuya's
   NO_PROTOCOL_HEADER_CMDS) */
static int
no_header(int cmd)
{
	return cmd == CMD_DP_QUERY || cmd == CMD_DP_QUERY_NEW
	    || cmd == CMD_UPDATEDPS || cmd == CMD_HEART_BEAT
	    || cmd == CMD_NEG_START || cmd == CMD_NEG_RESP
	    || cmd == CMD_NEG_FINISH;
}

static int
b64_decode(const char *in, int len, uint8_t *out)
{
	int n = 0, bits = 0;
	uint32_t acc = 0;
	for (int i = 0; i < len; i++) {
		const char *A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		const char *p;
		if (in[i] == '=')
			break;
		if (!(p = strchr(A, in[i])) || !in[i])
			return -1;
		acc = (acc << 6) | (uint32_t)(p - A);
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			out[n++] = (uint8_t)(acc >> bits);
		}
	}
	return n;
}

/* the plaintext of one whole client frame IN (LEN bytes), into PLAIN
   (NUL-terminated); its command in *CMD and sequence number in *SEQ;
   -1 when no device could read it */
static int
decode(struct client *c, const uint8_t *in, int len, char *plain, int *cmd,
    uint32_t *seq)
{
	int n;
	if (ver == V35) {
		const tuya_aes_t *aes = c->established ? &c->session : &local_aes;
		/* header 18, IV 12, ciphertext, tag 16, suffix 4: a frame
		   in another version's layout (tuyaprobe sends them) must
		   not be decrypted past what came in */
		if (len < 18 + 12 + 16 + 4) {
			note("BAD 3.5 frame (short)%s", "");
			return -1;
		}
		int ct = (int)get_be32(in + 14) - 12 - 16;
		*seq = get_be32(in + 6);
		*cmd = (int)get_be32(in + 10);
		if (ct < 0 || ct > len - (18 + 12 + 16 + 4) || ct >= MAXFRAME) {
			note("BAD 3.5 frame (length)%s", "");
			return -1;
		}
		if (tuya_aes_gcm_decrypt(aes, in + 18, in + 4, 14,
		    in + 30, ct, in + 30 + ct, (uint8_t *)plain) != 0) {
			note("BAD 3.5 frame (tag)%s", "");
			return -1;
		}
		n = ct;
		plain[n] = '\0';
		if (n >= 15 && memcmp(plain, "3.5", 3) == 0) {
			memmove(plain, plain + 15, (size_t)(n - 15));
			n -= 15;
		} else if (!no_header(*cmd))
			note("NOTE 3.5 command without its 3.5 header%s", "");
		plain[n] = '\0';
		return n;
	}

	*seq = get_be32(in + 4);
	*cmd = (int)get_be32(in + 8);
	const uint8_t *body = in + 16;
	int blen;
	if (len < 16 + 8 || (ver == V34 && len < 16 + 36)) {
		note("BAD frame (short)%s", "");
		return -1;
	}
	if (ver == V34) {
		uint8_t want[32];
		blen = len - 16 - 36;
		const uint8_t *k = c->established ? c->session_key
		    : (const uint8_t *)key;
		tuya_hmac_sha256(k, 16, in, len - 36, want);
		if (memcmp(want, in + len - 36, 32) != 0) {
			tuya_hmac_sha256((const uint8_t *)key, 16, in, len - 36,
			    want);
			if (c->established && memcmp(want, in + len - 36, 32) == 0)
				note("NOTE 3.4 HMAC with the local key after the"
				    " session%s", "");
			else {
				note("BAD 3.4 frame (HMAC)%s", "");
				return -1;
			}
		}
		n = tuya_aes_ecb_decrypt(c->established ? &c->session : &local_aes,
		    body, blen, (uint8_t *)plain);
		if (n < 0) {
			note("BAD 3.4 frame (padding)%s", "");
			return -1;
		}
		plain[n] = '\0';
		if (n >= 15 && memcmp(plain, "3.4", 3) == 0) {
			memmove(plain, plain + 15, (size_t)(n - 15));
			n -= 15;
		} else if (!no_header(*cmd) && c->established)
			note("NOTE 3.4 command without its 3.4 header%s", "");
		plain[n] = '\0';
		return n;
	}

	blen = len - 16 - 8;
	if (tuya_crc32(in, len - 8) != get_be32(in + len - 8)) {
		note("BAD frame (CRC)%s", "");
		return -1;
	}
	if (ver == V33) {
		if (blen >= 15 && memcmp(body, "3.3", 3) == 0) {
			body += 15;
			blen -= 15;
		} else if (*cmd != CMD_DP_QUERY && *cmd != CMD_UPDATEDPS)
			note("NOTE 3.3 command without its 3.3 header%s", "");
		n = blen == 0 ? 0 : tuya_aes_ecb_decrypt(&local_aes, body, blen,
		    (uint8_t *)plain);
		if (n < 0) {
			note("BAD 3.3 frame (padding)%s", "");
			return -1;
		}
		plain[n] = '\0';
		return n;
	}
	/* 3.1: signed and encrypted, or plaintext */
	if (blen >= 3 && memcmp(body, "3.1", 3) == 0) {
		uint8_t cipher[MAXFRAME], digest[16];
		char pre[MAXFRAME], hex[33];
		for (int sig = 16; sig <= 24; sig += 8) {
			const char *b64 = (const char *)body + 3 + sig;
			int b64len = blen - 3 - sig, cl;
			if (b64len <= 0)
				continue;
			int m = snprintf(pre, sizeof pre, "data=%.*s||lpv=3.1||%s",
			    b64len, b64, key);
			tuya_md5((const uint8_t *)pre, m, digest);
			tuya_hex(digest, 16, hex);
			if (memcmp(hex + 8, body + 3, (size_t)sig) != 0)
				continue;
			if (sig == 24)
				note("NOTE 3.1 signature of 24 characters%s", "");
			cl = b64_decode(b64, b64len, cipher);
			n = cl < 0 ? -1 : tuya_aes_ecb_decrypt(&local_aes, cipher,
			    cl, (uint8_t *)plain);
			if (n < 0)
				break;
			plain[n] = '\0';
			return n;
		}
		note("BAD 3.1 frame (signature)%s", "");
		return -1;
	}
	memcpy(plain, body, (size_t)blen);
	plain[blen] = '\0';
	return blen;
}

/* ---------------------------------------------------------------- */

static void
serve_frame(struct client *c, const uint8_t *in, int len)
{
	char plain[MAXFRAME], json[1200], changed[1024], all[1024];
	uint8_t out[3 * MAXFRAME];
	uint32_t seq;
	int cmd, n, o = 0;

	if (decode(c, in, len, plain, &cmd, &seq) < 0)
		return;

	switch (cmd) {
	case CMD_NEG_START:
		if (ver != V34 && ver != V35) {
			note("UNKNOWN cmd 3 (negotiation, in %s)", VHDR[ver]);
			return;
		}
		note("NEG_START%s", "");
		memcpy(c->client_nonce, plain, 16);
		random_bytes(c->device_nonce, 16);
		c->established = 0;
		n = build_neg_resp(c, seq, out);
		send_all(c->fd, out, n);
		return;
	case CMD_NEG_FINISH: {
		uint8_t want[32], x[16], tag[16];
		tuya_hmac_sha256((const uint8_t *)key, 16, c->device_nonce, 16,
		    want);
		if (memcmp(want, plain, 32) != 0) {
			note("NEG_FINISH BAD%s", "");
			return;
		}
		for (int i = 0; i < 16; i++)
			x[i] = (uint8_t)(c->client_nonce[i] ^ c->device_nonce[i]);
		if (ver == V34)
			tuya_aes_encrypt_block(&local_aes, x, c->session_key);
		else
			tuya_aes_gcm_encrypt(&local_aes, c->client_nonce, NULL, 0,
			    x, 16, c->session_key, tag);
		tuya_aes_init(&c->session, c->session_key);
		c->established = 1;
		note("NEG_FINISH ok%s", "");
		return;
	}
	case CMD_HEART_BEAT:
		note("HEART_BEAT%s", "");
		n = build(c, seq, CMD_HEART_BEAT, "", 0, out);
		send_all(c->fd, out, n);
		return;
	case CMD_DP_QUERY:
	case CMD_DP_QUERY_NEW:
	case CMD_UPDATEDPS:
		note(cmd == CMD_UPDATEDPS ? "UPDATEDPS" : "QUERY", "");
		dps_json(all, sizeof all);
		if (ver >= V34)
			snprintf(json, sizeof json, "{\"dps\":%s}", all);
		else
			snprintf(json, sizeof json, "{\"devId\":\"%s\",\"dps\":%s}",
			    devid, all);
		n = build(c, seq, cmd == CMD_UPDATEDPS ? CMD_STATUS : cmd, json,
		    0, out);
		send_all(c->fd, out, n);
		return;
	case CMD_CONTROL:
	case CMD_CONTROL_NEW: {
		char line[1100] = "CONTROL";
		changed[0] = '{';
		changed[1] = '\0';
		dp_walk(plain, add_one, changed);
		strcat(changed, "}");
		dp_walk(plain, set_one, NULL);
		for (char *p = changed + 1; *p && *p != '}'; ) {
			/* the log: id=value pairs */
			char id[8], val[128];
			if (sscanf(p, "\"%7[^\"]\":%127[^,}]", id, val) != 2)
				break;
			size_t l = strlen(line);
			snprintf(line + l, sizeof line - l, " %s=%s", id, val);
			p = strchr(p, ',');
			if (!p)
				break;
			p++;
		}
		note("%s", line);
		/* the acknowledgement, then the status of what changed */
		o = build(c, seq, cmd, "", 0, out);
		if (ver >= V34)
			snprintf(json, sizeof json, "{\"protocol\":4,\"t\":%ld,"
			    "\"data\":{\"dps\":%s}}", now(), changed);
		else
			snprintf(json, sizeof json, "{\"devId\":\"%s\",\"dps\":%s,"
			    "\"t\":%ld}", devid, changed, now());
		if (split_writes) {
			send_all(c->fd, out, o);
			o = 0;
			usleep(50000);
		}
		n = build(c, ++c->seq, CMD_STATUS, json, 1, out + o);
		send_all(c->fd, out, o + n);
		return;
	}
	default: {
		char num[16];
		snprintf(num, sizeof num, "%d", cmd);
		note("UNKNOWN cmd %s", num);
		return;
	}
	}
}

/* what one client sent: every whole frame in its buffer; -1 when it
   has gone */
static int
serve(struct client *c)
{
	ssize_t r = read(c->fd, c->buf + c->have, sizeof c->buf - c->have);
	if (r <= 0)
		return -1;
	c->have += (size_t)r;
	for (;;) {
		size_t total;
		if (c->have < 18)
			break;
		uint32_t pre = get_be32(c->buf);
		if (pre == P6699)
			total = 18 + get_be32(c->buf + 14) + 4;
		else if (pre == P55AA)
			total = 16 + get_be32(c->buf + 12);
		else {
			note("BAD frame (prefix)%s", "");
			c->have = 0;
			break;
		}
		if (total > sizeof c->buf || total < 24) {
			note("BAD frame (length)%s", "");
			c->have = 0;
			break;
		}
		if (c->have < total)
			break;
		serve_frame(c, c->buf, (int)total);
		memmove(c->buf, c->buf + total, c->have - total);
		c->have -= total;
	}
	return 0;
}

int
main(int argc, char **argv)
{
	const char *logpath = NULL, *start = "{\"1\":false,\"2\":0,\"3\":\"hello\"}";
	int opt, secs = 300;
	char *v = NULL;

	while ((opt = getopt(argc, argv, "v:k:i:l:s:1T:t:")) != -1) {
		switch (opt) {
		case 'v': v = optarg; break;
		case 'k': snprintf(key, sizeof key, "%s", optarg); break;
		case 'i': snprintf(devid, sizeof devid, "%s", optarg); break;
		case 'l': logpath = optarg; break;
		case 's': start = optarg; break;
		case 'T': fixed_time = atol(optarg); break;
		case '1': split_writes = 1; break;
		case 't': secs = atoi(optarg); break;
		default: goto usage;
		}
	}
	if (!v || strlen(key) != 16 || !devid[0] || !logpath)
		goto usage;
	if (strcmp(v, "3.1") == 0) ver = V31;
	else if (strcmp(v, "3.3") == 0) ver = V33;
	else if (strcmp(v, "3.4") == 0) ver = V34;
	else if (strcmp(v, "3.5") == 0) ver = V35;
	else goto usage;

	if (!(reqlog = fopen(logpath, "w"))) {
		perror(logpath);
		return 2;
	}
	tuya_aes_init(&local_aes, (const uint8_t *)key);
	dp_walk(start, set_one, NULL);
	signal(SIGPIPE, SIG_IGN);
	signal(SIGTERM, on_term);
	alarm((unsigned)secs);

	int ls = socket(AF_INET, SOCK_STREAM, 0), one = 1;
	struct sockaddr_in a;
	memset(&a, 0, sizeof a);
	a.sin_family = AF_INET;
	a.sin_port = htons(PORT);
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
	if (bind(ls, (struct sockaddr *)&a, sizeof a) != 0 || listen(ls, 4) != 0) {
		perror("fakedev: 127.0.0.1:6668");
		return 3;
	}
	printf("ready\n");
	fflush(stdout);

	static struct client cl[MAXCLIENTS];
	int accepted = 0;
	for (int i = 0; i < MAXCLIENTS; i++)
		cl[i].fd = -1;
	for (;;) {
		struct pollfd pf[MAXCLIENTS + 1];
		pf[0].fd = ls;
		pf[0].events = POLLIN;
		for (int i = 0; i < MAXCLIENTS; i++) {
			pf[i + 1].fd = cl[i].fd;
			pf[i + 1].events = POLLIN;
		}
		/* told to stop: what is already waiting (a close, above all)
		   is still handled and logged, then it exits */
		int r = poll(pf, MAXCLIENTS + 1, stopping ? 200 : -1);
		if (r < 0 && errno == EINTR)
			continue;
		if (r < 0)
			return 1;
		if (r == 0 && stopping)
			return 0;
		for (int i = 0; i < MAXCLIENTS; i++)
			if (cl[i].fd >= 0
			    && (pf[i + 1].revents & (POLLIN | POLLHUP | POLLERR))
			    && (conn_id = cl[i].id, serve(&cl[i]) != 0)) {
				close(cl[i].fd);
				cl[i].fd = -1;
				note("CLOSE%s", "");
			}
		if (pf[0].revents & POLLIN) {
			int fd = accept(ls, NULL, NULL), i;
			for (i = 0; fd >= 0 && i < MAXCLIENTS && cl[i].fd >= 0; i++)
				;
			if (fd >= 0 && i == MAXCLIENTS)
				close(fd);
			else if (fd >= 0) {
				memset(&cl[i], 0, sizeof cl[i]);
				cl[i].fd = fd;
				cl[i].seq = 1000;
				cl[i].id = conn_id = ++accepted;
				note("CONNECT%s", "");
			}
		}
	}

usage:
	fprintf(stderr, "usage: fakedev -v VERSION -k KEY -i DEVID -l LOG"
	    " [-s DPS] [-1] [-T TIME] [-t SECS]\n");
	return 2;
}
