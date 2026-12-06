/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_frame.h"
#include "seatuya_crypto.h"
#include <stdio.h>
#include <string.h>

static int ran = 0, fails = 0;

static void ck(const char *name, int cond)
{
	ran++;
	if (!cond) { fails++; printf("  FAIL %s\n", name); }
	else printf("  ok   %s\n", name);
}

static void ck_int(const char *name, long got, long want)
{
	ran++;
	if (got != want) { fails++; printf("  FAIL %-38s got %ld want %ld\n", name, got, want); }
	else printf("  ok   %-38s %ld\n", name, got);
}

static uint32_t be32(const uint8_t *p)
{
	return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static void put32(uint8_t *p, uint32_t v)
{
	p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
	p[2]=(uint8_t)(v>>8);  p[3]=(uint8_t)v;
}

/*
 * Build a synthetic *response* frame: unlike a request it carries a
 * 4-byte retcode between the header and the ciphertext.  This is what
 * a device sends back, and what decode() must accept.
 */
static int make_response(const char *key, uint32_t seq, uint8_t cmd,
                         uint32_t retcode, const char *json,
                         int with_extra, uint8_t *out)
{
	tuya_aes_t a;
	int pos = 16, enc;

	tuya_aes_init(&a, (const uint8_t *)key);
	memset(out, 0, 16);
	put32(out, 0x000055aa);
	put32(out + 4, seq);
	put32(out + 8, cmd);
	put32(out + pos, retcode);
	pos += 4;
	if (with_extra) {
		memset(out + pos, 0, 15);
		memcpy(out + pos, "3.3", 3);
		pos += 15;
	}
	enc = tuya_aes_ecb_encrypt(&a, (const uint8_t *)json, (int)strlen(json),
	                           out + pos);
	pos += enc;
	put32(out + 12, (uint32_t)(pos + 8 - 16));
	put32(out + pos, tuya_crc32(out, pos));
	put32(out + pos + 4, 0x0000aa55);
	return pos + 8;
}

int main(void)
{
	const char *key   = "0123456789abcdef";
	const char *dev22 = "bfa1b2c3d4e5f60718293a";     /* 22 chars */
	const char *dev20 = "01234567890123456789";       /* 20 chars */
	struct tuya_frame_ctx fc;
	uint8_t buf[4096], resp[4096];
	char pay[1024], out[2048];
	int n, rc = 0, used = 0;

	printf("payload generation\n");
	n = tuya_gen_payload(TUYA_CMD_HEART_BEAT, dev22, NULL, pay, sizeof pay);
	ck("heartbeat, 22-char id, well-formed",
	   n > 0 && strcmp(pay,
	     "{\"gwId\":\"bfa1b2c3d4e5f60718293a\","
	     "\"devId\":\"bfa1b2c3d4e5f60718293a\"}") == 0);
	printf("       %s\n", pay);

	n = tuya_gen_payload(TUYA_CMD_HEART_BEAT, dev20, NULL, pay, sizeof pay);
	ck("heartbeat, 20-char id, well-formed",
	   n > 0 && strstr(pay, "\"gwId\":\"01234567890123456789\"") != NULL);

	n = tuya_gen_payload(TUYA_CMD_CONTROL, dev22, "{\"1\":true}", pay, sizeof pay);
	ck("control embeds dps verbatim",
	   n > 0 && strstr(pay, "\"dps\":{\"1\":true}") != NULL);

	n = tuya_gen_payload(TUYA_CMD_CONTROL_NEW, dev22, "{\"101\":null}",
	                     pay, sizeof pay);
	ck("control_new uses unquoted t",
	   n > 0 && strstr(pay, "\"protocol\":5") && strstr(pay, "\"t\":1"));

	ck_int("control without dps rejected",
	       tuya_gen_payload(TUYA_CMD_CONTROL, dev22, NULL, pay, sizeof pay),
	       TUYA_ERR_INVAL);
	ck_int("undersized buffer rejected",
	       tuya_gen_payload(TUYA_CMD_HEART_BEAT, dev22, NULL, pay, 8),
	       TUYA_ERR_NOSPACE);

	printf("\nframe context\n");
	ck_int("init ok", tuya_frame_ctx_init(&fc, TUYA_PROTO_V33, key), TUYA_OK);
	ck_int("short key rejected",
	       tuya_frame_ctx_init(&fc, TUYA_PROTO_V33, "tooshort"), TUYA_ERR_INVAL);
	ck_int("3.5 now implemented",
	       tuya_frame_ctx_init(&fc, TUYA_PROTO_V35, key), TUYA_OK);
	ck_int("out-of-range protocol rejected",
	       tuya_frame_ctx_init(&fc, (enum tuya_protocol)99, key),
	       TUYA_ERR_INVAL);
	tuya_frame_ctx_init(&fc, TUYA_PROTO_V33, key);

	printf("\nbuild (3.3)\n");
	n = tuya_gen_payload(TUYA_CMD_DP_QUERY, dev22, NULL, pay, sizeof pay);
	n = fc.ops->build(&fc, TUYA_CMD_DP_QUERY, pay, n, buf, sizeof buf);
	ck("dp_query framed", n > 0);
	ck_int("prefix", (long)be32(buf), 0x000055aaL);
	ck_int("suffix", (long)be32(buf + n - 4), 0x0000aa55L);
	ck_int("command in byte 11", buf[11], TUYA_CMD_DP_QUERY);
	ck_int("seqno starts at 1", (long)be32(buf + 4), 1L);
	ck_int("length field = total - 16", (long)be32(buf + 12), (long)(n - 16));
	ck_int("crc over everything before trailer",
	       (long)be32(buf + n - 8), (long)tuya_crc32(buf, n - 8));
	ck("dp_query omits the 3.3 sub-header",
	   memcmp(buf + 16, "3.3", 3) != 0);

	n = tuya_gen_payload(TUYA_CMD_CONTROL, dev22, "{\"1\":true}", pay, sizeof pay);
	n = fc.ops->build(&fc, TUYA_CMD_CONTROL, pay, n, buf, sizeof buf);
	ck("control carries the 3.3 sub-header",
	   memcmp(buf + 16, "3.3", 3) == 0);
	ck_int("seqno increments", (long)be32(buf + 4), 2L);
	ck_int("tiny buffer rejected",
	       fc.ops->build(&fc, TUYA_CMD_CONTROL, pay, n, buf, 8),
	       TUYA_ERR_NOSPACE);

	printf("\ndecode (3.3)\n");
	n = make_response(key, 5, TUYA_CMD_DP_QUERY, 0,
	                  "{\"dps\":{\"1\":true,\"2\":580}}", 0, resp);
	rc = -1;
	n = fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used);
	ck("payload recovered", n > 0 &&
	   strcmp(out, "{\"dps\":{\"1\":true,\"2\":580}}") == 0);
	ck_int("retcode 0", rc, 0);
	ck("consumed set", used > 0);
	printf("       %s\n", out);

	n = make_response(key, 6, TUYA_CMD_STATUS, 0, "{\"dps\":{\"101\":42}}", 1, resp);
	n = fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used);
	ck("sub-header stripped when present",
	   n > 0 && strcmp(out, "{\"dps\":{\"101\":42}}") == 0);

	printf("\ndecode error paths\n");
	n = make_response(key, 7, TUYA_CMD_DP_QUERY, 1, "{}", 0, resp);
	ck_int("device retcode surfaces",
	       fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used),
	       TUYA_ERR_DEVICE);
	ck_int("retcode value preserved", rc, 1);

	n = make_response(key, 8, TUYA_CMD_DP_QUERY, 0, "{\"a\":1}", 0, resp);
	resp[n - 6] ^= 0xff;                          /* corrupt the crc */
	ck_int("crc mismatch rejected",
	       fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used),
	       TUYA_ERR_PROTOCOL);

	n = make_response("ffffffffffffffff", 9, TUYA_CMD_DP_QUERY, 0,
	                  "{\"a\":1}", 0, resp);
	ck_int("wrong key -> CRYPTO not garbage",
	       fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used),
	       TUYA_ERR_CRYPTO);

	n = make_response(key, 10, TUYA_CMD_DP_QUERY, 0, "{\"a\":1}", 0, resp);
	ck_int("truncated frame rejected",
	       fc.ops->decode(&fc, resp, 12, out, sizeof out, &rc, &used),
	       TUYA_ERR_PROTOCOL);
	resp[0] = 0xde;
	ck_int("bad prefix rejected",
	       fc.ops->decode(&fc, resp, n, out, sizeof out, &rc, &used),
	       TUYA_ERR_PROTOCOL);

	/* a length field near 2^31 or 2^32 is refused, by every decoder and
	 * by tuya_frame_size: once it overflowed an int (found by make fuzz) */
	printf("\nlength fields that would overflow\n");
	{
		static const enum tuya_protocol pv[] = {
			TUYA_PROTO_V31, TUYA_PROTO_V33, TUYA_PROTO_V34, TUYA_PROTO_V35 };
		static const uint32_t lens[] = { 0x7fffffffu, 0x7ffffff0u, 0xffffffffu, 0x80000000u };
		struct tuya_frame_ctx t;
		size_t i, j;
		char name[96];

		for (i = 0; i < sizeof pv / sizeof pv[0]; i++)
			for (j = 0; j < sizeof lens / sizeof lens[0]; j++) {
				uint8_t f[128];
				int v35 = pv[i] == TUYA_PROTO_V35;

				memset(f, 0, sizeof f);
				put32(f, v35 ? 0x00006699u : 0x000055aau);
				put32(f + (v35 ? 14 : 12), lens[j]);
				tuya_frame_ctx_init(&t, pv[i], key);
				snprintf(name, sizeof name, "protocol %d, length 0x%08lx: refused",
				         (int)pv[i], (unsigned long)lens[j]);
				ck(name, t.ops->decode(&t, f, (int)sizeof f, out, sizeof out,
				                       &rc, &used) < 0);
				snprintf(name, sizeof name, "frame size, length 0x%08lx: refused",
				         (unsigned long)lens[j]);
				ck_int(name, tuya_frame_size(f, (int)sizeof f), TUYA_ERR_PROTOCOL);
			}
	}

	printf("\nmulti-frame read\n");
	{
		int a = make_response(key, 11, TUYA_CMD_DP_QUERY, 0, "{\"x\":1}", 0, resp);
		int b = make_response(key, 12, TUYA_CMD_STATUS, 0, "{\"y\":2}", 1, resp + a);
		int off = 0, got = 0;
		while (off < a + b) {
			int c = 0;
			if (fc.ops->decode(&fc, resp + off, a + b - off,
			                   out, sizeof out, &rc, &c) < 0) break;
			got++;
			off += c;
		}
		ck_int("two frames in one buffer", got, 2);
	}

	printf("\nframe size from the header (tuya_frame_size)\n");
	{
		int a = make_response(key, 13, TUYA_CMD_STATUS, 0, "{\"x\":1}", 0, resp);
		uint8_t bad[8] = { 0, 0, 0x12, 0x34, 0, 0, 0, 1 };
		uint8_t big[16] = { 0, 0, 0x55, 0xaa };
		uint8_t g35[18] = { 0, 0, 0x66, 0x99 };

		ck_int("nothing yet: read more", tuya_frame_size(resp, 0), 0);
		ck_int("prefix only: read more", tuya_frame_size(resp, 4), 0);
		ck_int("header but not the body: the whole size", tuya_frame_size(resp, 16), a);
		ck_int("the whole frame", tuya_frame_size(resp, a), a);
		ck_int("a frame and more after it", tuya_frame_size(resp, a + 7), a);
		ck_int("not a frame", tuya_frame_size(bad, 8), TUYA_ERR_PROTOCOL);
		big[12] = 0x7f;
		ck_int("too big to be a frame", tuya_frame_size(big, 16), TUYA_ERR_PROTOCOL);
		big[12] = 0; big[15] = 4;
		ck_int("too small to be a frame", tuya_frame_size(big, 16), TUYA_ERR_PROTOCOL);
		ck_int("6699 prefix only: read more", tuya_frame_size(g35, 17), 0);
		g35[17] = 40;   /* 12 IV + 12 data + 16 tag */
		ck_int("6699 size", tuya_frame_size(g35, 18), 18 + 40 + 4);
		g35[17] = 27;
		ck_int("6699 too small", tuya_frame_size(g35, 18), TUYA_ERR_PROTOCOL);
	}


	printf("\nprotocol 3.1\n");
	{
		struct tuya_frame_ctx f31;
		ck_int("3.1 init", tuya_frame_ctx_init(&f31, TUYA_PROTO_V31, key), TUYA_OK);
		n = tuya_gen_payload(TUYA_CMD_DP_QUERY, dev22, NULL, pay, sizeof pay);
		n = f31.ops->build(&f31, TUYA_CMD_DP_QUERY, pay, n, buf, sizeof buf);
		ck("3.1 frame built", n > 0);
		ck("3.1 version header present", memcmp(buf + 16, "3.1", 3) == 0);
		ck_int("3.1 signature is 16 chars, not 24",
		       (long)(strspn((const char *)buf + 19,
		                     "0123456789abcdef") >= 16), 1L);
		ck("3.1 base64 payload follows signature",
		   strspn((const char *)buf + 35,
		          "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
		          "0123456789+/=") > 0);
		ck_int("3.1 crc", (long)be32(buf + n - 8),
		       (long)tuya_crc32(buf, n - 8));
	}

	printf("\nprotocol 3.4 session negotiation\n");
	{
		struct tuya_frame_ctx cli, dev;
		uint8_t start[512], reply[512], finish[512];
		uint8_t remote_nonce[16], hm[32];
		char dbody[512];
		int sn, rn, fn, i;
		tuya_aes_t k;

		tuya_frame_ctx_init(&cli, TUYA_PROTO_V34, key);
		tuya_frame_ctx_init(&dev, TUYA_PROTO_V34, key);

		sn = cli.ops->session_start(&cli, start, sizeof start);
		ck("3.4 start frame built", sn > 0);
		ck_int("3.4 seqno reset to 1", (long)be32(start + 4), 1L);
		ck_int("3.4 command is NEG_START", start[11], 3);
		ck_int("3.4 trailer is 36 bytes",
		       (long)be32(start + 12), (long)(sn - 16));

		/*
		 * Device side.  A REQUEST has no retcode field -- that is
		 * only in responses -- so the body starts right after the
		 * 16-byte header and runs to the 36-byte trailer.  Unwrap
		 * it directly rather than with the response decoder.
		 */
		(void)dev;
		{
			int ms = (int)be32(start + 12) + 16;
			int cl = ms - 16 - 36;
			tuya_aes_init(&k, (const uint8_t *)key);
			rn = tuya_aes_ecb_decrypt(&k, start + 16, cl, (uint8_t *)dbody);
		}
		ck_int("3.4 device recovers 16-byte nonce", rn, 16);

		for (i = 0; i < 16; i++) remote_nonce[i] = (uint8_t)(0xA0 + i);
		tuya_hmac_sha256((const uint8_t *)key, 16,
		                 (const uint8_t *)dbody, 16, hm);
		memcpy(dbody, remote_nonce, 16);
		memcpy(dbody + 16, hm, 32);
		{
			/* frame it as the device would: retcode then ciphertext */
			uint8_t ct[512];
			int e, pos = 16;
			tuya_aes_init(&k, (const uint8_t *)key);
			memset(reply, 0, 16);
			put32(reply, 0x000055aa);
			put32(reply + 4, 1);
			put32(reply + 8, 4);
			put32(reply + pos, 0);
			pos += 4;
			e = tuya_aes_ecb_encrypt(&k, (const uint8_t *)dbody, 48, ct);
			memcpy(reply + pos, ct, (size_t)e);
			pos += e;
			put32(reply + 12, (uint32_t)(pos + 36 - 16));
			tuya_hmac_sha256((const uint8_t *)key, 16, reply, pos, reply + pos);
			put32(reply + pos + 32, 0x0000aa55);
			rn = pos + 36;
		}

		fn = cli.ops->session_finish(&cli, reply, rn, finish, sizeof finish);
		ck("3.4 session established", fn > 0);
		ck_int("3.4 finish command is NEG_FINISH", finish[11], 5);

		/* a control command now encrypts under the derived session key */
		n = tuya_gen_payload(TUYA_CMD_CONTROL, dev22, "{\"1\":true}",
		                     pay, sizeof pay);
		n = cli.ops->build(&cli, TUYA_CMD_CONTROL, pay, n, buf, sizeof buf);
		ck("3.4 control accepted once established", n > 0);

		/*
		 * What a device checks, worked out here apart from the core:
		 * the finish frame is signed with the local key; after it,
		 * the session key, AES-128 of (local nonce XOR remote nonce)
		 * under the local key, both signs and encrypts (tinytuya
		 * core.py, _negotiate_session_key_generate_finalize).
		 */
		{
			uint8_t x[16], skey[16], want[32];
			int ms;

			ms = (int)be32(finish + 12) + 16;
			tuya_hmac_sha256((const uint8_t *)key, 16, finish, ms - 36, want);
			ck("3.4 finish signed with the local key",
			   memcmp(want, finish + ms - 36, 32) == 0);

			for (i = 0; i < 16; i++) x[i] = (uint8_t)(cli.local_nonce[i] ^ remote_nonce[i]);
			tuya_aes_init(&k, (const uint8_t *)key);
			tuya_aes_encrypt_block(&k, x, skey);
			ms = (int)be32(buf + 12) + 16;
			ck_int("3.4 control frame size", n, ms);
			tuya_hmac_sha256(skey, 16, buf, ms - 36, want);
			ck("3.4 control signed with the session key",
			   memcmp(want, buf + ms - 36, 32) == 0);
			tuya_aes_init(&k, skey);
			ck("3.4 control decrypts under the session key",
			   tuya_aes_ecb_decrypt(&k, buf + 16, ms - 16 - 36,
			                        (uint8_t *)dbody) > 0 &&
			   memcmp(dbody, "3.4", 3) == 0);
		}

		/* tampering with the HMAC must be caught */
		reply[rn - 6] ^= 0xff;
		{
			struct tuya_frame_ctx t;
			tuya_frame_ctx_init(&t, TUYA_PROTO_V34, key);
			ck_int("3.4 bad HMAC rejected",
			       t.ops->decode(&t, reply, rn, out, sizeof out, &rc, &used),
			       TUYA_ERR_PROTOCOL);
		}

		/* control before negotiation must be refused */
		{
			struct tuya_frame_ctx t;
			tuya_frame_ctx_init(&t, TUYA_PROTO_V34, key);
			ck_int("3.4 control before session refused",
			       t.ops->build(&t, TUYA_CMD_CONTROL, "{}", 2, buf, sizeof buf),
			       TUYA_ERR_STATE);
		}
	}


	printf("\nprotocol 3.5 (GCM)\n");
	{
		struct tuya_frame_ctx c35, d35;
		uint8_t start[512], reply[512], finish[512];
		uint8_t rnonce[16], hm[32], tg[16], ct[512];
		char dbody[512];
		int sn, rn, fn, i, pos;

		ck_int("3.5 init", tuya_frame_ctx_init(&c35, TUYA_PROTO_V35, key), TUYA_OK);
		tuya_frame_ctx_init(&d35, TUYA_PROTO_V35, key);

		sn = c35.ops->session_start(&c35, start, sizeof start);
		ck("3.5 start frame built", sn > 0);
		ck_int("3.5 prefix", (long)be32(start), 0x00006699L);
		ck_int("3.5 suffix", (long)be32(start + sn - 4), 0x00009966L);
		ck_int("3.5 seqno at bytes 6-9", (long)be32(start + 6), 1L);
		ck_int("3.5 command in byte 13", start[13], 3);
		ck_int("3.5 length = iv+ct+tag", (long)be32(start + 14),
		       (long)(12 + 16 + 16));
		ck("3.5 pre-session IV is the fixed literal",
		   memcmp(start + 18, "0123456789ab", 12) == 0);

		/* device unwraps the request: GCM over AAD = header[4..17] */
		{
			tuya_aes_t k5;
			tuya_aes_init(&k5, (const uint8_t *)key);
			ck_int("3.5 device authenticates and decrypts",
			       tuya_aes_gcm_decrypt(&k5, start + 18, start + 4, 14,
			                            start + 30, 16, start + 46,
			                            (uint8_t *)dbody), 0);
		}

		for (i = 0; i < 16; i++) rnonce[i] = (uint8_t)(0x50 + i);
		tuya_hmac_sha256((const uint8_t *)key, 16,
		                 (const uint8_t *)dbody, 16, hm);
		memcpy(dbody, rnonce, 16);
		memcpy(dbody + 16, hm, 32);
		{
			tuya_aes_t k5;
			tuya_aes_init(&k5, (const uint8_t *)key);
			memset(reply, 0, 18);
			put32(reply, 0x00006699);
			put32(reply + 6, 1);
			reply[13] = 4;
			put32(reply + 14, (uint32_t)(12 + 48 + 16));
			memcpy(reply + 18, "0123456789ab", 12);
			tuya_aes_gcm_encrypt(&k5, reply + 18, reply + 4, 14,
			                     (const uint8_t *)dbody, 48, ct, tg);
			memcpy(reply + 30, ct, 48);
			memcpy(reply + 78, tg, 16);
			put32(reply + 94, 0x00009966);
			rn = 98;
		}

		fn = c35.ops->session_finish(&c35, reply, rn, finish, sizeof finish);
		ck("3.5 session established", fn > 0);
		ck_int("3.5 finish command", finish[13], 5);
		/*
		 * The FINISH frame is still part of negotiation -- the
		 * session only becomes ESTABLISHED once it is framed -- so
		 * it correctly uses the local key and the fixed IV.
		 */
		ck("3.5 finish frame still uses the negotiation IV",
		   memcmp(finish + 18, "0123456789ab", 12) == 0);

		/* round trip under the derived session key */
		n = tuya_gen_payload(TUYA_CMD_CONTROL, dev22, "{\"1\":true}",
		                     pay, sizeof pay);
		n = c35.ops->build(&c35, TUYA_CMD_CONTROL, pay, n, buf, sizeof buf);
		ck("3.5 control framed once established", n > 0);
		ck("3.5 established frames use a random IV",
		   memcmp(buf + 18, "0123456789ab", 12) != 0);
		{
			struct tuya_frame_ctx peer = c35;   /* same session key */
			peer.seqno = 0;
			pos = peer.ops->decode(&peer, buf, n, out, sizeof out, &rc, &used);
			ck("3.5 round trip recovers payload",
			   pos > 0 && strstr(out, "\"dps\":{\"1\":true}") != NULL);
			ck("3.5 version prefix stripped", pos > 0 && out[0] == '{');
		}

		/* a flipped bit anywhere must fail the tag */
		buf[n - 8] ^= 0x01;
		{
			struct tuya_frame_ctx peer = c35;
			ck_int("3.5 tampered frame rejected by GCM tag",
			       peer.ops->decode(&peer, buf, n, out, sizeof out, &rc, &used),
			       TUYA_ERR_CRYPTO);
		}
	}

	printf("\n%d checks, %d failures\n", ran, fails);
	return fails != 0;
}
