/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * fuzz_frame.c -- a libFuzzer target for what the core reads off the
 * network: tuya_frame_size, the decoders of 3.1, 3.3, 3.4 and 3.5, the
 * 3.4 and 3.5 negotiation replies, and the dps walker behind
 * tuya_frame_decode.  make fuzz builds it with clang under ASan and UBSan
 * and runs it (POLICIES 6.7).
 *
 * The first byte chooses what is done with the rest:
 *   bits 0-1  the version: 3.1, 3.3, 3.4, 3.5
 *   bits 2-3  0  raw: the bytes, as they come, to tuya_frame_size and a
 *                decoder, walking frame after frame as a reader would
 *             1  sealed: the bytes are a plaintext, wrapped here in a
 *                frame a device could have sent (CRC, ECB, HMAC or GCM
 *                with the right key), so that random bytes reach what
 *                lies past the checks: decryption, the padding, the
 *                return code, the version header, the JSON
 *             2  the sealed frame through tuya_frame_decode on a handle,
 *                and so through the dps walker
 *             3  the negotiation: a session started, the bytes (sealed
 *                as the device's reply when bit 5 is set) to its finish
 *   bit 4     the session already established (raw and sealed)
 *   bit 5     3.3: the "3.3" header in the clear; negotiation: sealed
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_frame.h"
#include "seatuya_crypto.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

static const char KEY[] = "0123456789abcdef";
static const char DEV[] = "bfa1b2c3d4e5f60718293a";

enum { MAXPLAIN = 2048 };

static void put32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24);
	p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);
	p[3] = (uint8_t)v;
}

/* P (N bytes) as a device's reply in version V, with command CMD; the
   frame's length, written to OUT (room for TUYA_MAX_FRAME) */
static int seal(int v, int hdr33, int cmd, const uint8_t *p, int n,
                uint8_t *out)
{
	tuya_aes_t a;
	int pos;

	tuya_aes_init(&a, (const uint8_t *)KEY);
	if (v == 3) {                                   /* 3.5 */
		static const uint8_t iv[12] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
		memset(out, 0, 18);
		put32(out, 0x00006699);
		put32(out + 6, 1);
		put32(out + 10, (uint32_t)cmd);
		put32(out + 14, (uint32_t)(12 + n + 16));
		memcpy(out + 18, iv, 12);
		tuya_aes_gcm_encrypt(&a, iv, out + 4, 14, p, n, out + 30,
		                     out + 30 + n);
		put32(out + 30 + n + 16, 0x00009966);
		return 30 + n + 16 + 4;
	}
	memset(out, 0, 20);
	put32(out, 0x000055aa);
	put32(out + 4, 1);
	put32(out + 8, (uint32_t)cmd);
	pos = 20;                                        /* after the retcode */
	if (v == 0) {                                    /* 3.1: plaintext */
		memcpy(out + pos, p, (size_t)n);
		pos += n;
	} else {
		if (v == 1 && hdr33) {
			memcpy(out + pos, "3.3", 3);
			memset(out + pos + 3, 0, 12);
			pos += 15;
		}
		pos += tuya_aes_ecb_encrypt(&a, p, n, out + pos);
	}
	if (v == 2) {                                    /* 3.4: HMAC */
		put32(out + 12, (uint32_t)(pos + 36 - 16));
		tuya_hmac_sha256((const uint8_t *)KEY, 16, out, pos, out + pos);
		put32(out + pos + 32, 0x0000aa55);
		return pos + 36;
	}
	put32(out + 12, (uint32_t)(pos + 8 - 16));
	put32(out + pos, tuya_crc32(out, pos));
	put32(out + pos + 4, 0x0000aa55);
	return pos + 8;
}

/* a frame context for version V; established: the session key is the
   local key, so that sealed frames still open */
static void context(struct tuya_frame_ctx *fc, int v, int established)
{
	static const enum tuya_protocol p[] = {
		TUYA_PROTO_V31, TUYA_PROTO_V33, TUYA_PROTO_V34, TUYA_PROTO_V35
	};
	tuya_frame_ctx_init(fc, p[v], KEY);
	if (established) {
		fc->session = TUYA_SESSION_ESTABLISHED;
		tuya_aes_init(&fc->session_aes, (const uint8_t *)KEY);
		memcpy(fc->session_key, KEY, 16);
	}
}

/* every frame in IN, as a reader walks them */
static void walk(struct tuya_frame_ctx *fc, const uint8_t *in, int len)
{
	char out[TUYA_MAX_FRAME];
	int off = 0;

	while (off < len) {
		int n = tuya_frame_size(in + off, len - off), rc = 0, used = 0;
		if (n <= 0 || n > len - off) {
			/* what a decoder makes of a part frame or of noise */
			fc->ops->decode(fc, in + off, len - off, out, sizeof out,
			                &rc, &used);
			return;
		}
		fc->ops->decode(fc, in + off, n, out, sizeof out, &rc, &used);
		off += n;
	}
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	static uint8_t frame[TUYA_MAX_FRAME];
	struct tuya_frame_ctx fc;
	int v, mode, established, flag, n, len;

	if (size < 1) return 0;
	v = data[0] & 3;
	mode = (data[0] >> 2) & 3;
	established = (data[0] >> 4) & 1;
	flag = (data[0] >> 5) & 1;
	data++;
	size--;
	if (size > MAXPLAIN) size = MAXPLAIN;
	len = (int)size;

	switch (mode) {
	case 0:
		context(&fc, v, established);
		walk(&fc, data, len);
		break;
	case 1:
		context(&fc, v, established);
		n = seal(v, flag, 8, data, len, frame);
		walk(&fc, frame, n);
		break;
	case 2: {
		tuya_device_t *d;
		static const char *const p[] = { "3.1", "3.3", "3.4", "3.5" };
		if (tuya_new(&d, p[v]) != TUYA_OK) break;
		tuya_set_credentials(d, DEV, KEY);
		n = seal(v, flag, 8, data, len, frame);
		tuya_frame_decode(d, frame, n);
		for (int i = 0; i < tuya_dp_count(d); i++) {
			(void)tuya_dp_id_at(d, i);
			{ const char *t; (void)tuya_dp_str_at(d, i, &t); }
		}
		{ const char *t; (void)tuya_status_json(d, &t); }
		tuya_free(d);
		break;
	}
	case 3: {
		uint8_t start[512], fin[512];
		if (v < 2) v += 2;                       /* 3.4 and 3.5 only */
		context(&fc, v, 0);
		if (fc.ops->session_start(&fc, start, sizeof start) < 0) break;
		if (flag) {
			n = seal(v, 0, 4, data, len, frame);
			fc.ops->session_finish(&fc, frame, n, fin, sizeof fin);
		} else {
			fc.ops->session_finish(&fc, data, len, fin, sizeof fin);
		}
		break;
	}
	}
	return 0;
}
