/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * seatuya frame codec.
 *
 * Clean-room C reimplementation of the Tuya local wire format.  The
 * framing constants and layout were read from gordonb3/tuyapp
 * (GPL-3.0) as a specification of the protocol; no code was copied,
 * and the structure here differs throughout -- ops tables instead of
 * virtuals, caller buffers instead of new[], explicit lengths instead
 * of NUL-terminated std::string, and snprintf instead of positional
 * replacement into template strings.
 *
 * That last difference is not cosmetic.  tuyapp builds payloads by
 * overwriting hardcoded byte offsets inside a template
 * ("@devid@" at index 9 and 27, and so on), which is exactly the
 * construction that produced malformed JSON for 22-character device
 * ids and required patch 0001.  Formatting the string removes the
 * class of bug rather than the instance.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_core.h"
#include "seatuya_crypto.h"
#include "seatuya_frame.h"
#include "sa.h"

#include <string.h>
#include <stdio.h>
#include <time.h>

/* ------------------------------------------------------------------ */
/*  Wire constants                                                    */
/* ------------------------------------------------------------------ */

enum {
	FRAME_PREFIX      = 0x000055aa,
	FRAME_SUFFIX      = 0x0000aa55,
	FRAME_HDR         = 16,   /* prefix, seqno, command, length      */
	FRAME_TRAILER     = 8,    /* crc32 + suffix                      */
	FRAME_RETCODE     = 4,    /* present in responses only           */
	V33_EXTRA_HDR     = 15    /* "3.3" + 12 zero bytes               */
};

static void put_be32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24);
	p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);
	p[3] = (uint8_t)v;
}

static uint32_t get_be32(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
	       ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

/*
 * The 32-bit length field at P plus EXTRA, or -1 when that is more than
 * LIMIT.  The field comes off the network: it is compared before it is
 * added, so no value of it can overflow an int (on 32-bit hosts too).
 */
static int field_len(const uint8_t *p, int extra, int limit)
{
	uint32_t v = get_be32(p);

	if (extra < 0 || limit < extra || v > (uint32_t)(limit - extra))
		return -1;
	return (int)v + extra;
}

/* ------------------------------------------------------------------ */
/*  Payload generation                                                */
/* ------------------------------------------------------------------ */

/*
 * Build the JSON body for a command.  Returns the length written, or
 * a negative TUYA_ERR_*.  dps is the caller's already-formed JSON
 * object for the CONTROL family and is ignored otherwise.
 *
 * A zero-length result is legitimate: UPDATEDPS carries no body, and
 * commands with no template return 0 rather than an error so that the
 * raw path can still frame them.
 */
int tuya_gen_payload(enum tuya_command cmd, const char *devid,
                     const char *dps, char *out, int cap)
{
	long now = (long)time(NULL);
	int n;

	if (!devid || !out || cap <= 0) return TUYA_ERR_INVAL;

	switch (cmd) {
	case TUYA_CMD_HEART_BEAT:
		n = snprintf(out, (size_t)cap,
		             "{\"gwId\":\"%s\",\"devId\":\"%s\"}", devid, devid);
		break;
	case TUYA_CMD_DP_QUERY:
		n = snprintf(out, (size_t)cap,
		             "{\"gwId\":\"%s\",\"devId\":\"%s\",\"uid\":\"%s\","
		             "\"t\":\"%ld\"}", devid, devid, devid, now);
		break;
	case TUYA_CMD_CONTROL:
		if (!dps) return TUYA_ERR_INVAL;
		n = snprintf(out, (size_t)cap,
		             "{\"devId\":\"%s\",\"uid\":\"%s\",\"dps\":%s,"
		             "\"t\":\"%ld\"}", devid, devid, dps, now);
		break;
	case TUYA_CMD_DP_QUERY_NEW:
		n = snprintf(out, (size_t)cap,
		             "{\"devId\":\"%s\",\"uid\":\"%s\",\"t\":\"%ld\"}",
		             devid, devid, now);
		break;
	case TUYA_CMD_CONTROL_NEW:
		if (!dps) return TUYA_ERR_INVAL;
		/* note: t is unquoted here and quoted above -- upstream's
		 * templates differ, and devices reject the wrong form */
		n = snprintf(out, (size_t)cap,
		             "{\"protocol\":5,\"t\":%ld,\"data\":{\"dps\":%s}}",
		             now, dps);
		break;
	default:
		out[0] = '\0';
		return 0;
	}

	if (n < 0) return TUYA_ERR_IO;
	if (n >= cap) return TUYA_ERR_NOSPACE;
	return n;
}

/* ------------------------------------------------------------------ */
/*  Protocol 3.3                                                      */
/* ------------------------------------------------------------------ */

/*
 * DP_QUERY and UPDATEDPS omit the 15-byte "3.3" sub-header; every
 * other command carries it.  Devices reject the wrong choice.
 */
static int v33_wants_extra(enum tuya_command cmd)
{
	return !(cmd == TUYA_CMD_DP_QUERY || cmd == TUYA_CMD_UPDATEDPS);
}

static int v33_build(struct tuya_frame_ctx *fc, enum tuya_command cmd,
                     const char *payload, int plen, uint8_t *out, int cap)
{
	int pos = 0, enc, total;
	uint32_t crc;

	if (!fc || !out) return TUYA_ERR_INVAL;
	if (plen < 0) plen = payload ? (int)strlen(payload) : 0;

	/* header + optional sub-header + padded ciphertext + trailer */
	total = FRAME_HDR + (v33_wants_extra(cmd) ? V33_EXTRA_HDR : 0)
	        + (plen + 16 - (plen % 16)) + FRAME_TRAILER;
	if (total > cap) return TUYA_ERR_NOSPACE;

	memset(out, 0, FRAME_HDR);
	put_be32(out, FRAME_PREFIX);
	put_be32(out + 4, ++fc->seqno);
	put_be32(out + 8, (uint32_t)cmd);
	pos = FRAME_HDR;

	if (v33_wants_extra(cmd)) {
		memset(out + pos, 0, V33_EXTRA_HDR);
		memcpy(out + pos, "3.3", 3);
		pos += V33_EXTRA_HDR;
	}

	enc = tuya_aes_ecb_encrypt(&fc->aes, (const uint8_t *)payload, plen,
	                           out + pos);
	if (enc < 0) return TUYA_ERR_CRYPTO;
	pos += enc;

	/* length field counts everything after the 16-byte header */
	put_be32(out + 12, (uint32_t)(pos + FRAME_TRAILER - FRAME_HDR));

	crc = tuya_crc32(out, pos);
	put_be32(out + pos, crc);
	put_be32(out + pos + 4, FRAME_SUFFIX);

	return pos + FRAME_TRAILER;
}

static int v33_decode(struct tuya_frame_ctx *fc, const uint8_t *in, int len,
                      char *out, int cap, int *retcode, int *consumed)
{
	int msgsize, plen, dec;
	const uint8_t *body;
	uint32_t crc_sent, crc;

	if (!fc || !in || !out || cap <= 0) return TUYA_ERR_INVAL;
	if (len < FRAME_HDR + FRAME_RETCODE + FRAME_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (get_be32(in) != FRAME_PREFIX) return TUYA_ERR_PROTOCOL;

	msgsize = field_len(in + 12, FRAME_HDR, len);
	if (msgsize > len || msgsize < FRAME_HDR + FRAME_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (consumed) *consumed = msgsize;

	if (retcode) *retcode = (int)get_be32(in + 16);
	if (get_be32(in + 16) != 0) {
		out[0] = '\0';
		return TUYA_ERR_DEVICE;
	}

	crc_sent = get_be32(in + msgsize - FRAME_TRAILER);
	crc = tuya_crc32(in, msgsize - FRAME_TRAILER);
	if (crc != crc_sent) return TUYA_ERR_PROTOCOL;

	body = in + FRAME_HDR + FRAME_RETCODE;
	plen = msgsize - FRAME_HDR - FRAME_RETCODE - FRAME_TRAILER;

	/*
	 * Responses may or may not carry the "3.3" sub-header.  Upstream
	 * detects it by testing the low bit of the length -- ciphertext
	 * is a multiple of 16, so retcode+trailer makes the length even
	 * and the 15-byte sub-header makes it odd.  Check the magic too
	 * rather than trusting arithmetic alone.
	 */
	/* an empty answer (an ack, a heartbeat's reply) has no ciphertext
	   at all: 28 bytes on the wire */
	if (plen == 0) { out[0] = '\0'; return 0; }

	if ((in[15] & 1) && plen > V33_EXTRA_HDR &&
	    body[0] == '3' && body[1] == '.' && body[2] == '3') {
		body += V33_EXTRA_HDR;
		plen -= V33_EXTRA_HDR;
	}

	if (plen <= 0 || plen % 16) return TUYA_ERR_PROTOCOL;
	if (plen + 1 > cap) return TUYA_ERR_NOSPACE;

	dec = tuya_aes_ecb_decrypt(&fc->aes, body, plen, (uint8_t *)out);
	if (dec < 0) return TUYA_ERR_CRYPTO;   /* almost always a bad key */
	out[dec] = '\0';
	return dec;
}

static const struct tuya_proto_ops OPS_V33 = {
	TUYA_PROTO_V33, "3.3", v33_build, v33_decode, NULL, NULL
};

static const struct tuya_proto_ops OPS_V31, OPS_V34, OPS_V35;

/* ------------------------------------------------------------------ */
/*  Dispatch                                                          */
/* ------------------------------------------------------------------ */

const struct tuya_proto_ops *tuya_proto_for(enum tuya_protocol p)
{
	switch (p) {
	case TUYA_PROTO_V31:       return &OPS_V31;
	case TUYA_PROTO_V33:       return &OPS_V33;
	case TUYA_PROTO_V34:       return &OPS_V34;
	case TUYA_PROTO_V35:       return &OPS_V35;
	default:                   return NULL;
	}
}

int tuya_frame_ctx_init(struct tuya_frame_ctx *fc, enum tuya_protocol p,
                        const char *local_key)
{
	if (!fc || !local_key) return TUYA_ERR_INVAL;
	if (strlen(local_key) != 16) return TUYA_ERR_INVAL;

	memset(fc, 0, sizeof *fc);
	fc->ops = tuya_proto_for(p);
	if (!fc->ops) return TUYA_ERR_INVAL;
	tuya_aes_init(&fc->aes, (const uint8_t *)local_key);
	memcpy(fc->key, local_key, 16);
	fc->key[16] = '\0';
	memcpy(fc->hmac_key, local_key, 16);
	fc->seqno = 0;
	fc->session = TUYA_SESSION_INVALID;
	return TUYA_OK;
}

/* ------------------------------------------------------------------ */
/*  base64 (3.1 only)                                                 */
/* ------------------------------------------------------------------ */

/*
 * Standard alphabet with padding.  First-party; too small to be worth
 * vendoring.  Returns the encoded length, or TUYA_ERR_NOSPACE.
 */
static int b64_encode(const uint8_t *in, int len, char *out, int cap)
{
	static const char A[] =
	    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	int i, o = 0, need = ((len + 2) / 3) * 4;

	if (need + 1 > cap) return TUYA_ERR_NOSPACE;

	for (i = 0; i < len; i += 3) {
		uint32_t v = (uint32_t)in[i] << 16;
		int rem = len - i;

		if (rem > 1) v |= (uint32_t)in[i + 1] << 8;
		if (rem > 2) v |= (uint32_t)in[i + 2];

		out[o++] = A[(v >> 18) & 0x3f];
		out[o++] = A[(v >> 12) & 0x3f];
		out[o++] = (rem > 1) ? A[(v >> 6) & 0x3f] : '=';
		out[o++] = (rem > 2) ? A[v & 0x3f]        : '=';
	}
	out[o] = '\0';
	return o;
}

/* ------------------------------------------------------------------ */
/*  Protocol 3.1                                                      */
/* ------------------------------------------------------------------ */

enum { V31_SIG_LEN = 16 };   /* see note below */

static int v31_build(struct tuya_frame_ctx *fc, enum tuya_command cmd,
                     const char *payload, int plen, uint8_t *out, int cap)
{
	uint8_t cipher[TUYA_MAX_FRAME];
	char b64[TUYA_MAX_FRAME], hex[33];
	tuya_sa_t pre = { 0 };
	uint8_t digest[16];
	int pos = 0, enc, b64len;

	if (!fc || !out) return TUYA_ERR_INVAL;
	if (plen < 0) plen = payload ? (int)strlen(payload) : 0;

	memset(out, 0, FRAME_HDR);
	put_be32(out, FRAME_PREFIX);
	put_be32(out + 4, ++fc->seqno);
	put_be32(out + 8, (uint32_t)cmd);
	pos = FRAME_HDR;

	enc = tuya_aes_ecb_encrypt(&fc->aes, (const uint8_t *)payload, plen,
	                           cipher);
	if (enc < 0) return TUYA_ERR_CRYPTO;

	b64len = b64_encode(cipher, enc, b64, (int)sizeof b64);
	if (b64len < 0) return b64len;

	/*
	 * Signature: md5("data=" || b64 || "||lpv=3.1||" || key), hex,
	 * then characters 8..23 -- SIXTEEN characters.
	 *
	 * tuypp takes &md5str[8] to the NUL, i.e. 24 characters, which
	 * makes its 3.1 header 8 bytes longer than the protocol
	 * specifies.  tinytuya uses hexdigest[8:][:16] and so does every
	 * other implementation consulted.  seatuya follows the
	 * specification; if a real 3.1 device ever disagrees, this
	 * constant is the thing to change.
	 */
	tuya_sa_cats(&pre, "data=");
	tuya_sa_catb(&pre, b64, (size_t)b64len);
	tuya_sa_cats(&pre, "||lpv=3.1||");
	tuya_sa_cats(&pre, fc->key);

	tuya_md5((const uint8_t *)pre.s, (int)pre.len, digest);
	if (pre.s) {
		volatile unsigned char *v = (volatile unsigned char *)pre.s;
		for (size_t wi = 0; wi < pre.len; wi++)
			v[wi] = 0;
	}
	tuya_sa_free(&pre);
	tuya_hex(digest, 16, hex);

	if (pos + 3 + V31_SIG_LEN + b64len + FRAME_TRAILER > cap)
		return TUYA_ERR_NOSPACE;

	memcpy(out + pos, "3.1", 3);
	pos += 3;
	memcpy(out + pos, hex + 8, V31_SIG_LEN);
	pos += V31_SIG_LEN;
	memcpy(out + pos, b64, (size_t)b64len);
	pos += b64len;

	put_be32(out + 12, (uint32_t)(pos + FRAME_TRAILER - FRAME_HDR));
	put_be32(out + pos, tuya_crc32(out, pos));
	put_be32(out + pos + 4, FRAME_SUFFIX);
	return pos + FRAME_TRAILER;
}

/*
 * 3.1 responses arrive as plaintext JSON: there is nothing to
 * decrypt, only to validate and copy out.
 */
static int v31_decode(struct tuya_frame_ctx *fc, const uint8_t *in, int len,
                      char *out, int cap, int *retcode, int *consumed)
{
	int msgsize, plen;

	(void)fc;
	if (!in || !out || cap <= 0) return TUYA_ERR_INVAL;
	if (len < FRAME_HDR + FRAME_RETCODE + FRAME_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (get_be32(in) != FRAME_PREFIX) return TUYA_ERR_PROTOCOL;

	msgsize = field_len(in + 12, FRAME_HDR, len);
	if (msgsize > len || msgsize < FRAME_HDR + FRAME_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (consumed) *consumed = msgsize;

	if (retcode) *retcode = (int)get_be32(in + 16);
	if (get_be32(in + 16) != 0) { out[0] = '\0'; return TUYA_ERR_DEVICE; }

	if (tuya_crc32(in, msgsize - FRAME_TRAILER) !=
	    get_be32(in + msgsize - FRAME_TRAILER))
		return TUYA_ERR_PROTOCOL;

	plen = msgsize - FRAME_HDR - FRAME_RETCODE - FRAME_TRAILER;
	if (plen < 0) return TUYA_ERR_PROTOCOL;
	if (plen + 1 > cap) return TUYA_ERR_NOSPACE;

	memcpy(out, in + FRAME_HDR + FRAME_RETCODE, (size_t)plen);
	out[plen] = '\0';
	return plen;
}

/* ------------------------------------------------------------------ */
/*  Protocol 3.4                                                      */
/* ------------------------------------------------------------------ */

enum {
	V34_TRAILER   = 36,        /* HMAC-SHA256 (32) + suffix (4)      */
	V34_EXTRA_HDR = 15,        /* "3.4" + 12 zero bytes              */
	SESS_NEG_START  = 3,
	SESS_NEG_RESP   = 4,
	SESS_NEG_FINISH = 5
};

static const tuya_aes_t *v34_key(const struct tuya_frame_ctx *fc)
{
	return (fc->session == TUYA_SESSION_ESTABLISHED)
	       ? &fc->session_aes : &fc->aes;
}

/*
 * The 3.4 HMAC key: the local key until the session is established, the
 * session key after it, as tinytuya has it (core.py: after negotiation
 * local_key becomes the session key, and pack_message signs with
 * local_key).  The FINISH frame is signed with the local key: it is built
 * before the session is established.
 */
static const uint8_t *v34_hmac(const struct tuya_frame_ctx *fc)
{
	return fc->session == TUYA_SESSION_ESTABLISHED
	       ? fc->session_key : fc->hmac_key;
}

static int v34_build(struct tuya_frame_ctx *fc, enum tuya_command cmd,
                     const char *payload, int plen, uint8_t *out, int cap)
{
	uint8_t body[TUYA_MAX_FRAME];
	int pos, blen, enc, total;

	if (!fc || !out) return TUYA_ERR_INVAL;
	if (plen < 0) plen = payload ? (int)strlen(payload) : 0;

	/* Before the session exists, only negotiation commands are legal. */
	if (fc->session != TUYA_SESSION_ESTABLISHED &&
	    (int)cmd != SESS_NEG_START && (int)cmd != SESS_NEG_RESP &&
	    (int)cmd != SESS_NEG_FINISH)
		return TUYA_ERR_STATE;

	/*
	 * Control commands carry a "3.4" + 12-NUL prefix inside the
	 * encrypted body.  tuyapp computes the prefixed length but then
	 * hands the encryptor the UNPREFIXED pointer, so it reads 15
	 * bytes past the payload and never transmits the prefix.  Build
	 * the prefixed buffer and encrypt that buffer.
	 */
	blen = 0;
	if (cmd == TUYA_CMD_CONTROL || cmd == TUYA_CMD_CONTROL_NEW) {
		if (plen + V34_EXTRA_HDR > (int)sizeof body) return TUYA_ERR_NOSPACE;
		memset(body, 0, V34_EXTRA_HDR);
		memcpy(body, "3.4", 3);
		blen = V34_EXTRA_HDR;
	}
	if (blen + plen > (int)sizeof body) return TUYA_ERR_NOSPACE;
	if (plen > 0) memcpy(body + blen, payload, (size_t)plen);
	blen += plen;

	total = FRAME_HDR + (blen + 16 - (blen % 16)) + V34_TRAILER;
	if (total > cap) return TUYA_ERR_NOSPACE;

	memset(out, 0, FRAME_HDR);
	put_be32(out, FRAME_PREFIX);
	put_be32(out + 4, ++fc->seqno);
	put_be32(out + 8, (uint32_t)cmd);
	pos = FRAME_HDR;

	enc = tuya_aes_ecb_encrypt(v34_key(fc), body, blen, out + pos);
	if (enc < 0) return TUYA_ERR_CRYPTO;
	pos += enc;

	put_be32(out + 12, (uint32_t)(pos + V34_TRAILER - FRAME_HDR));
	tuya_hmac_sha256(v34_hmac(fc), 16, out, pos, out + pos);
	put_be32(out + pos + 32, FRAME_SUFFIX);
	return pos + V34_TRAILER;
}

static int v34_decode(struct tuya_frame_ctx *fc, const uint8_t *in, int len,
                      char *out, int cap, int *retcode, int *consumed)
{
	uint8_t want[32];
	int msgsize, plen, dec;

	if (!fc || !in || !out || cap <= 0) return TUYA_ERR_INVAL;
	if (len < FRAME_HDR + FRAME_RETCODE + V34_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (get_be32(in) != FRAME_PREFIX) return TUYA_ERR_PROTOCOL;

	msgsize = field_len(in + 12, FRAME_HDR, len);
	if (msgsize > len || msgsize < FRAME_HDR + V34_TRAILER)
		return TUYA_ERR_PROTOCOL;
	if (consumed) *consumed = msgsize;

	if (retcode) *retcode = (int)get_be32(in + 16);
	if (get_be32(in + 16) != 0) { out[0] = '\0'; return TUYA_ERR_DEVICE; }

	/*
	 * Always verify.  tuyapp checks the HMAC only while the session
	 * is still being negotiated and skips it once ESTABLISHED, which
	 * leaves every subsequent frame unauthenticated -- the opposite
	 * of what 3.4 exists to provide.
	 */
	tuya_hmac_sha256(v34_hmac(fc), 16, in, msgsize - V34_TRAILER, want);
	if (tuya_ct_memcmp(want, in + msgsize - V34_TRAILER, 32) != 0)
		return TUYA_ERR_PROTOCOL;

	plen = msgsize - FRAME_HDR - FRAME_RETCODE - V34_TRAILER;
	if (plen <= 0 || plen % 16) return TUYA_ERR_PROTOCOL;
	if (plen + 1 > cap) return TUYA_ERR_NOSPACE;

	dec = tuya_aes_ecb_decrypt(v34_key(fc), in + FRAME_HDR + FRAME_RETCODE,
	                           plen, (uint8_t *)out);
	if (dec < 0) return TUYA_ERR_CRYPTO;

	/*
	 * Strip the "3.4" prefix by checking the magic, not by scanning
	 * for the first '{' as upstream does -- a JSON string containing
	 * a brace would defeat that heuristic.
	 */
	if (fc->session == TUYA_SESSION_ESTABLISHED && dec > V34_EXTRA_HDR &&
	    out[0] == '3' && out[1] == '.' && out[2] == '4') {
		memmove(out, out + V34_EXTRA_HDR, (size_t)(dec - V34_EXTRA_HDR));
		dec -= V34_EXTRA_HDR;
	}
	out[dec] = '\0';
	return dec;
}

static int v34_session_start(struct tuya_frame_ctx *fc, uint8_t *out, int cap)
{
	if (!fc || !out) return TUYA_ERR_INVAL;
	if (tuya_random(fc->local_nonce, 16) != 0) return TUYA_ERR_CRYPTO;

	fc->seqno = 0;
	fc->session = TUYA_SESSION_STARTING;
	return v34_build(fc, (enum tuya_command)SESS_NEG_START,
	                 (const char *)fc->local_nonce, 16, out, cap);
}

static int v34_session_finish(struct tuya_frame_ctx *fc,
                              const uint8_t *in, int len,
                              uint8_t *out, int cap)
{
	char body[512];
	uint8_t want[32], xor_nonce[16], sesskey[16], rhmac[32];
	int n, rc = 0, i;

	if (!fc || !in || !out) return TUYA_ERR_INVAL;
	fc->session = TUYA_SESSION_FINALIZING;

	n = v34_decode(fc, in, len, body, (int)sizeof body, &rc, NULL);
	if (n < 0) return n;
	if (n < 48) return TUYA_ERR_SESSION;

	memcpy(fc->remote_nonce, body, 16);

	/* The device proves key possession by HMAC-ing our nonce. */
	tuya_hmac_sha256(fc->hmac_key, 16, fc->local_nonce, 16, want);
	if (tuya_ct_memcmp(want, (const uint8_t *)body + 16, 32) != 0) {
		fc->session = TUYA_SESSION_INVALID;
		return TUYA_ERR_SESSION;
	}

	for (i = 0; i < 16; i++)
		xor_nonce[i] = (uint8_t)(fc->local_nonce[i] ^ fc->remote_nonce[i]);

	/* Session key is the raw block cipher over the XOR, not padded ECB. */
	tuya_aes_encrypt_block(&fc->aes, xor_nonce, sesskey);
	tuya_aes_init(&fc->session_aes, sesskey);
	memcpy(fc->session_key, sesskey, 16);

	/* We prove possession in return by HMAC-ing theirs. */
	tuya_hmac_sha256(fc->hmac_key, 16, fc->remote_nonce, 16, rhmac);
	n = v34_build(fc, (enum tuya_command)SESS_NEG_FINISH,
	              (const char *)rhmac, 32, out, cap);
	if (n < 0) { fc->session = TUYA_SESSION_INVALID; return n; }

	fc->session = TUYA_SESSION_ESTABLISHED;
	return n;
}

static const struct tuya_proto_ops OPS_V31 = {
	TUYA_PROTO_V31, "3.1", v31_build, v31_decode, NULL, NULL
};

static const struct tuya_proto_ops OPS_V34 = {
	TUYA_PROTO_V34, "3.4", v34_build, v34_decode,
	v34_session_start, v34_session_finish
};

/* ------------------------------------------------------------------ */
/*  Protocol 3.5                                                      */
/* ------------------------------------------------------------------ */

/*
 * Structurally unlike 3.1/3.3/3.4: an 18-byte header, no CRC or HMAC
 * trailer (GCM's tag authenticates), and the device's return code
 * carried INSIDE the encrypted payload rather than in the clear.
 */
enum {
	V35_PREFIX   = 0x00006699,
	V35_SUFFIX   = 0x00009966,
	V35_HDR      = 18,
	V35_TRAILER  = 4,          /* suffix only                        */
	V35_IV       = 12,
	V35_TAG      = 16,
	V35_EXTRA_HDR = 15         /* "3.5" + 12 zero bytes              */
};

static const tuya_aes_t *v35_key(const struct tuya_frame_ctx *fc)
{
	return (fc->session == TUYA_SESSION_ESTABLISHED)
	       ? &fc->session_aes : &fc->aes;
}

static int v35_build(struct tuya_frame_ctx *fc, enum tuya_command cmd,
                     const char *payload, int plen, uint8_t *out, int cap)
{
	uint8_t body[TUYA_MAX_FRAME], iv[V35_IV], tag[V35_TAG];
	int blen = 0, pos, total;

	if (!fc || !out) return TUYA_ERR_INVAL;
	if (plen < 0) plen = payload ? (int)strlen(payload) : 0;

	if (fc->session != TUYA_SESSION_ESTABLISHED &&
	    (int)cmd != SESS_NEG_START && (int)cmd != SESS_NEG_RESP &&
	    (int)cmd != SESS_NEG_FINISH)
		return TUYA_ERR_STATE;

	if (cmd == TUYA_CMD_CONTROL || cmd == TUYA_CMD_CONTROL_NEW) {
		if (plen + V35_EXTRA_HDR > (int)sizeof body) return TUYA_ERR_NOSPACE;
		memset(body, 0, V35_EXTRA_HDR);
		memcpy(body, "3.5", 3);
		blen = V35_EXTRA_HDR;
	}
	if (blen + plen > (int)sizeof body) return TUYA_ERR_NOSPACE;
	if (plen > 0) memcpy(body + blen, payload, (size_t)plen);
	blen += plen;

	/* GCM is a stream mode: ciphertext length equals plaintext length. */
	total = V35_HDR + V35_IV + blen + V35_TAG + V35_TRAILER;
	if (total > cap) return TUYA_ERR_NOSPACE;

	memset(out, 0, V35_HDR);
	put_be32(out, V35_PREFIX);
	/* bytes 4-5 reserved; seqno occupies 6-9, command byte 13 */
	put_be32(out + 6, ++fc->seqno);
	out[13] = (uint8_t)cmd;
	put_be32(out + 14, (uint32_t)(V35_IV + blen + V35_TAG));

	/*
	 * Before the session exists the IV is the fixed literal below --
	 * both ends must derive the same one, and there is no shared
	 * secret yet to derive it from.  Afterwards it is random per
	 * frame, which is what GCM requires for key reuse to be safe.
	 */
	if (fc->session != TUYA_SESSION_ESTABLISHED)
		memcpy(iv, "0123456789ab", V35_IV);
	else if (tuya_random(iv, V35_IV) != 0)
		return TUYA_ERR_CRYPTO;

	memcpy(out + V35_HDR, iv, V35_IV);
	pos = V35_HDR + V35_IV;

	/* AAD is the header after the prefix: bytes 4..17 inclusive. */
	tuya_aes_gcm_encrypt(v35_key(fc), iv, out + 4, V35_HDR - 4,
	                     body, blen, out + pos, tag);
	pos += blen;
	memcpy(out + pos, tag, V35_TAG);
	pos += V35_TAG;
	put_be32(out + pos, V35_SUFFIX);
	return pos + V35_TRAILER;
}

static int v35_decode(struct tuya_frame_ctx *fc, const uint8_t *in, int len,
                      char *out, int cap, int *retcode, int *consumed)
{
	uint8_t iv[V35_IV];
	int paylen, msgsize, ctlen, skip = 0;

	if (!fc || !in || !out || cap <= 0) return TUYA_ERR_INVAL;
	if (len < V35_HDR + V35_TRAILER) return TUYA_ERR_PROTOCOL;
	if (get_be32(in) != V35_PREFIX) return TUYA_ERR_PROTOCOL;

	paylen  = field_len(in + 14, 0, len - V35_HDR - V35_TRAILER);
	msgsize = paylen + V35_HDR + V35_TRAILER;
	if (paylen < V35_IV + V35_TAG || msgsize > len) return TUYA_ERR_PROTOCOL;
	if (consumed) *consumed = msgsize;

	memcpy(iv, in + V35_HDR, V35_IV);
	ctlen = paylen - V35_IV - V35_TAG;
	if (ctlen < 0 || ctlen + 1 > cap) return TUYA_ERR_NOSPACE;

	if (tuya_aes_gcm_decrypt(v35_key(fc), iv, in + 4, V35_HDR - 4,
	                         in + V35_HDR + V35_IV, ctlen,
	                         in + V35_HDR + V35_IV + ctlen,
	                         (uint8_t *)out) != 0)
		return TUYA_ERR_CRYPTO;   /* tag mismatch: bad key or tampering */

	/*
	 * The return code, when present, is a 4-byte big-endian word at
	 * the head of the plaintext.  Its presence is signalled only by
	 * two leading zero bytes -- there is no length or flag to key
	 * off, so this heuristic is the protocol, not a shortcut.
	 */
	if (retcode) *retcode = 0;
	if (ctlen >= 4 && out[0] == 0 && out[1] == 0) {
		int rc = ((int)(uint8_t)out[2] << 8) | (uint8_t)out[3];
		if (retcode) *retcode = rc;
		skip = 4;
		if (rc != 0) { out[0] = '\0'; return TUYA_ERR_DEVICE; }
	}

	/* Version prefix by magic, not by hunting for a brace. */
	if (ctlen - skip > V35_EXTRA_HDR &&
	    out[skip] == '3' && out[skip + 1] == '.' && out[skip + 2] == '5')
		skip += V35_EXTRA_HDR;

	if (skip > 0)
		memmove(out, out + skip, (size_t)(ctlen - skip));
	out[ctlen - skip] = '\0';
	return ctlen - skip;
}

static int v35_session_start(struct tuya_frame_ctx *fc, uint8_t *out, int cap)
{
	if (!fc || !out) return TUYA_ERR_INVAL;
	if (tuya_random(fc->local_nonce, 16) != 0) return TUYA_ERR_CRYPTO;

	fc->seqno = 0;
	fc->session = TUYA_SESSION_STARTING;
	return v35_build(fc, (enum tuya_command)SESS_NEG_START,
	                 (const char *)fc->local_nonce, 16, out, cap);
}

static int v35_session_finish(struct tuya_frame_ctx *fc,
                              const uint8_t *in, int len,
                              uint8_t *out, int cap)
{
	char body[512];
	uint8_t want[32], xor_nonce[16], sesskey[16], tag[16], rhmac[32];
	int n, rc = 0, i;

	if (!fc || !in || !out) return TUYA_ERR_INVAL;
	fc->session = TUYA_SESSION_FINALIZING;

	n = v35_decode(fc, in, len, body, (int)sizeof body, &rc, NULL);
	if (n < 0) return n;
	if (n < 48) return TUYA_ERR_SESSION;

	memcpy(fc->remote_nonce, body, 16);

	tuya_hmac_sha256(fc->hmac_key, 16, fc->local_nonce, 16, want);
	if (tuya_ct_memcmp(want, (const uint8_t *)body + 16, 32) != 0) {
		fc->session = TUYA_SESSION_INVALID;
		return TUYA_ERR_SESSION;
	}

	for (i = 0; i < 16; i++)
		xor_nonce[i] = (uint8_t)(fc->local_nonce[i] ^ fc->remote_nonce[i]);

	/*
	 * 3.5 derives the session key as the GCM CIPHERTEXT of the XOR'd
	 * nonces under the local key, with the first 12 bytes of the
	 * local nonce as IV and no AAD.  Upstream assembles
	 * nonce||ciphertext||tag and slices [12:28]; that slice is
	 * exactly the ciphertext, so take it directly.  (3.4 instead
	 * uses a raw ECB block -- the two are not interchangeable.)
	 */
	tuya_aes_gcm_encrypt(&fc->aes, fc->local_nonce, NULL, 0,
	                     xor_nonce, 16, sesskey, tag);
	tuya_aes_init(&fc->session_aes, sesskey);
	memcpy(fc->session_key, sesskey, 16);

	tuya_hmac_sha256(fc->hmac_key, 16, fc->remote_nonce, 16, rhmac);
	n = v35_build(fc, (enum tuya_command)SESS_NEG_FINISH,
	              (const char *)rhmac, 32, out, cap);
	if (n < 0) { fc->session = TUYA_SESSION_INVALID; return n; }

	fc->session = TUYA_SESSION_ESTABLISHED;
	return n;
}

static const struct tuya_proto_ops OPS_V35 = {
	TUYA_PROTO_V35, "3.5", v35_build, v35_decode,
	v35_session_start, v35_session_finish
};

/* ------------------------------------------------------------------ */
/*  Framing a byte stream                                             */
/* ------------------------------------------------------------------ */

int tuya_frame_size(const uint8_t *in, int len)
{
	uint32_t prefix;
	int size;

	if (!in || len < 4) return 0;
	prefix = get_be32(in);
	if (prefix == FRAME_PREFIX) {
		if (len < FRAME_HDR) return 0;
		size = field_len(in + 12, FRAME_HDR, TUYA_MAX_FRAME);
		if (size < 0) return TUYA_ERR_PROTOCOL;
		if (size < FRAME_HDR + FRAME_TRAILER) return TUYA_ERR_PROTOCOL;
	} else if (prefix == V35_PREFIX) {
		if (len < V35_HDR) return 0;
		size = field_len(in + 14, V35_HDR + V35_TRAILER, TUYA_MAX_FRAME);
		if (size < 0) return TUYA_ERR_PROTOCOL;
		if (size < V35_HDR + V35_IV + V35_TAG + V35_TRAILER)
			return TUYA_ERR_PROTOCOL;
	} else {
		return TUYA_ERR_PROTOCOL;
	}
	if (size > TUYA_MAX_FRAME) return TUYA_ERR_PROTOCOL;
	return size;
}
