/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * seatuya crypto.  See seatuya_crypto.h for scope and provenance.
 *
 * Thin wrappers over vendored public-domain primitives, plus the
 * pieces no vendorable public-domain implementation was found for:
 * GHASH/GCM, HMAC, CRC32.
 *
 * Deliberately does NOT include <windows.h>.  Brad Conte's headers
 * typedef WORD as 32-bit; Win32's windef.h typedefs it as 16-bit, and
 * including both in one translation unit is a hard error.  The only
 * code needing windows.h is the CSPRNG, which lives in random.c.
 */

#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_crypto.h"
#include "vendor/aes.h"
#include "vendor/sha256.h"
#include "vendor/md5.h"
#include <string.h>

_Static_assert(sizeof(struct AES_ctx) <= sizeof(((tuya_aes_t *)0)->opaque),
               "tuya_aes_t.opaque too small for vendored struct AES_ctx");

static struct AES_ctx *ctx_of(const tuya_aes_t *a)
{
	/* cast away const: tiny-AES takes a const ctx for ECB anyway */
	return (struct AES_ctx *)(void *)a->opaque;
}

void tuya_aes_init(tuya_aes_t *a, const uint8_t key[16])
{
	memset(a->opaque, 0, sizeof a->opaque);
	AES_init_ctx(ctx_of(a), key);
}

void tuya_aes_encrypt_block(const tuya_aes_t *a, const uint8_t in[16],
                            uint8_t out[16])
{
	memcpy(out, in, 16);
	AES_ECB_encrypt(ctx_of(a), out);
}

void tuya_aes_decrypt_block(const tuya_aes_t *a, const uint8_t in[16],
                            uint8_t out[16])
{
	memcpy(out, in, 16);
	AES_ECB_decrypt(ctx_of(a), out);
}

int tuya_aes_ecb_encrypt(const tuya_aes_t *a, const uint8_t *in, int len,
                         uint8_t *out)
{
	int pad = 16 - (len % 16);      /* PKCS#7: always 1..16 */
	int total = len + pad;
	int i;

	if (len < 0) return -1;
	memcpy(out, in, (size_t)len);
	for (i = len; i < total; i++) out[i] = (uint8_t)pad;
	for (i = 0; i < total; i += 16)
		tuya_aes_encrypt_block(a, out + i, out + i);
	return total;
}

int tuya_aes_ecb_decrypt(const tuya_aes_t *a, const uint8_t *in, int len,
                         uint8_t *out)
{
	int i, pad;

	if (len <= 0 || len % 16) return -1;
	for (i = 0; i < len; i += 16)
		tuya_aes_decrypt_block(a, in + i, out + i);

	pad = out[len - 1];
	if (pad < 1 || pad > 16 || pad > len) return -1;
	for (i = len - pad; i < len; i++)
		if (out[i] != (uint8_t)pad) return -1;
	return len - pad;
}

/* ---------------- GCM ---------------- */

/*
 * GHASH over GF(2^128), bit-serial.  Slower than a table but ~30
 * lines and has no cache-timing footprint.  Frames are under 4 KB, so
 * the cost is irrelevant next to a network round trip.
 */
static void ghash_mul(uint8_t y[16], const uint8_t h[16])
{
	uint8_t z[16], v[16];
	int i, b;

	memset(z, 0, 16);
	memcpy(v, h, 16);

	for (i = 0; i < 16; i++) {
		for (b = 7; b >= 0; b--) {
			if ((y[i] >> b) & 1) {
				int j;
				for (j = 0; j < 16; j++) z[j] ^= v[j];
			}
			{
				int lsb = v[15] & 1, j;
				for (j = 15; j > 0; j--)
					v[j] = (uint8_t)((v[j] >> 1) | ((v[j-1] & 1) << 7));
				v[0] >>= 1;
				if (lsb) v[0] ^= 0xe1;
			}
		}
	}
	memcpy(y, z, 16);
}

static void ghash_update(uint8_t y[16], const uint8_t h[16],
                         const uint8_t *data, int len)
{
	int i, n;
	for (i = 0; i < len; i += 16) {
		n = (len - i < 16) ? len - i : 16;
		{
			int j;
			for (j = 0; j < n; j++) y[j] ^= data[i + j];
		}
		ghash_mul(y, h);
	}
}

static void gcm_core(const tuya_aes_t *a, const uint8_t nonce[12],
                     const uint8_t *aad, int aad_len,
                     const uint8_t *in, int len,
                     uint8_t *out, uint8_t tag[16], int encrypting)
{
	uint8_t h[16], j0[16], ctr[16], ks[16], y[16], lenblk[16];
	uint64_t abits, cbits;
	int i, n;

	memset(h, 0, 16);
	tuya_aes_encrypt_block(a, h, h);

	memcpy(j0, nonce, 12);
	j0[12] = 0; j0[13] = 0; j0[14] = 0; j0[15] = 1;

	memcpy(ctr, j0, 16);
	for (i = 0; i < len; i += 16) {
		int j;
		/* increment the 32-bit counter first: CTR starts at J0+1 */
		for (j = 15; j >= 12; j--) if (++ctr[j]) break;
		tuya_aes_encrypt_block(a, ctr, ks);
		n = (len - i < 16) ? len - i : 16;
		for (j = 0; j < n; j++) out[i + j] = (uint8_t)(in[i + j] ^ ks[j]);
	}

	memset(y, 0, 16);
	if (aad_len > 0) ghash_update(y, h, aad, aad_len);
	ghash_update(y, h, encrypting ? out : in, len);

	abits = (uint64_t)aad_len * 8;
	cbits = (uint64_t)len * 8;
	for (i = 0; i < 8; i++) {
		lenblk[i]     = (uint8_t)(abits >> (56 - 8 * i));
		lenblk[8 + i] = (uint8_t)(cbits >> (56 - 8 * i));
	}
	for (i = 0; i < 16; i++) y[i] ^= lenblk[i];
	ghash_mul(y, h);

	tuya_aes_encrypt_block(a, j0, ks);
	for (i = 0; i < 16; i++) tag[i] = (uint8_t)(y[i] ^ ks[i]);
}

void tuya_aes_gcm_encrypt(const tuya_aes_t *a, const uint8_t nonce[12],
                          const uint8_t *aad, int aad_len,
                          const uint8_t *in, int len,
                          uint8_t *out, uint8_t tag[16])
{
	gcm_core(a, nonce, aad, aad_len, in, len, out, tag, 1);
}

int tuya_aes_gcm_decrypt(const tuya_aes_t *a, const uint8_t nonce[12],
                         const uint8_t *aad, int aad_len,
                         const uint8_t *in, int len,
                         const uint8_t tag[16], uint8_t *out)
{
	uint8_t want[16];
	gcm_core(a, nonce, aad, aad_len, in, len, out, want, 0);
	return tuya_ct_memcmp(want, tag, 16) == 0 ? 0 : -1;
}

/* ================================================================== */
/*  Hashes (vendored cores)                                           */
/* ================================================================== */

void tuya_sha256(const uint8_t *data, int len, uint8_t out[32])
{
	SHA256_CTX c;
	sha256_init(&c);
	sha256_update(&c, data, (size_t)len);
	sha256_final(&c, out);
}

void tuya_md5(const uint8_t *data, int len, uint8_t out[16])
{
	MD5_CTX c;
	md5_init(&c);
	md5_update(&c, data, (size_t)len);
	md5_final(&c, out);
}

/*
 * HMAC-SHA256, RFC 2104.  Streaming, so there is no bound on input
 * length -- the vendored SHA-256 has an init/update/final API, which
 * removed the fixed 4 KB stack buffer an earlier single-shot version
 * needed.
 */
static void secure_zero(void *p, size_t n)
{
	volatile unsigned char *v = p;
	while (n--)
		*v++ = 0;
}

void tuya_hmac_sha256(const uint8_t *key, int keylen,
                      const uint8_t *data, int len, uint8_t out[32])
{
	uint8_t k[64], pad[64], inner[32];
	SHA256_CTX c;
	int i;

	memset(k, 0, sizeof k);
	if (keylen > 64) tuya_sha256(key, keylen, k);
	else if (keylen > 0) memcpy(k, key, (size_t)keylen);

	for (i = 0; i < 64; i++) pad[i] = (uint8_t)(k[i] ^ 0x36);
	sha256_init(&c);
	sha256_update(&c, pad, 64);
	sha256_update(&c, data, (size_t)len);
	sha256_final(&c, inner);

	for (i = 0; i < 64; i++) pad[i] = (uint8_t)(k[i] ^ 0x5c);
	sha256_init(&c);
	sha256_update(&c, pad, 64);
	sha256_update(&c, inner, 32);
	sha256_final(&c, out);

	secure_zero(k, sizeof k);
	secure_zero(pad, sizeof pad);
	secure_zero(inner, sizeof inner);
}

/* ================================================================== */
/*  CRC32 (IEEE, reflected) and misc                                  */
/* ================================================================== */

uint32_t tuya_crc32(const uint8_t *data, int len)
{
	uint32_t crc = 0xffffffffu;
	int i, b;

	for (i = 0; i < len; i++) {
		crc ^= data[i];
		for (b = 0; b < 8; b++)
			crc = (crc >> 1) ^ (0xedb88320u & (uint32_t)(-(int32_t)(crc & 1)));
	}
	return crc ^ 0xffffffffu;
}

int tuya_ct_memcmp(const void *a, const void *b, int len)
{
	const uint8_t *x = (const uint8_t *)a, *y = (const uint8_t *)b;
	uint8_t diff = 0;
	int i;
	for (i = 0; i < len; i++) diff |= (uint8_t)(x[i] ^ y[i]);
	return diff;
}

void tuya_hex(const uint8_t *in, int len, char *out)
{
	static const char H[] = "0123456789abcdef";
	int i;
	for (i = 0; i < len; i++) {
		out[i*2]   = H[in[i] >> 4];
		out[i*2+1] = H[in[i] & 15];
	}
	out[len*2] = '\0';
}
