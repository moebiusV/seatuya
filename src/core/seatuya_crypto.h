/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef SEATUYA_CRYPTO_H
#define SEATUYA_CRYPTO_H

#include <stdint.h>
#include <stddef.h>

/*
 * seatuya internal crypto primitives.
 *
 * Self-contained: no OpenSSL, no mbedTLS, no libtls.  Everything the
 * Tuya local protocol needs and nothing else.  This keeps the
 * protocol path free of external dependencies, which matters for
 * static linking and for building in places where a package manager
 * is not available.
 *
 * NOT a general-purpose crypto library and not exported from the
 * shared object.  In particular: no constant-time guarantees beyond
 * what the table-driven AES gives, no side-channel hardening, and no
 * key management.  The threat model is a device on the local network
 * whose key you already possess.
 *
 * Provenance, precisely:
 *
 *   AES-128 block ops   vendored, tiny-AES-c (Unlicense/public domain)
 *   SHA-256, MD5        vendored, Brad Conte's crypto-algorithms
 *                       (public domain per its README; acknowledged in
 *                       vendor/README.seatuya as the author requests)
 *   GCM/GHASH, HMAC,    written for seatuya.  No public-domain GCM was
 *   CRC32, hex, ct-cmp  located to vendor, so GHASH is first-party code
 *                       verified against the NIST GCM test cases.
 *
 * Vendored files are unmodified.  See vendor/README.seatuya.
 *
 * Protocol usage:
 *   3.1  MD5 for the payload signature, AES-128-ECB, base64
 *   3.3  AES-128-ECB
 *   3.4  AES-128-ECB + HMAC-SHA256 session negotiation
 *   3.5  AES-128-GCM
 *   all  CRC32 over the frame
 */

/* ---------------- AES-128 ---------------- */

/*
 * Opaque: holds a vendored struct AES_ctx without exposing its layout
 * here, so tiny-AES-c's aes.h stays out of every consumer's include
 * path.  crypto.c static-asserts that this is large enough.
 */
typedef struct {
	uint8_t opaque[256];
} tuya_aes_t;

void tuya_aes_init(tuya_aes_t *a, const uint8_t key[16]);

/* Single 16-byte block. */
void tuya_aes_encrypt_block(const tuya_aes_t *a, const uint8_t in[16],
                            uint8_t out[16]);
void tuya_aes_decrypt_block(const tuya_aes_t *a, const uint8_t in[16],
                            uint8_t out[16]);

/*
 * ECB with PKCS#7 padding, as Tuya uses it.
 *
 * Encrypt: out must have room for len rounded up to the next multiple
 * of 16, which is len+16 when len is already a multiple.  Returns the
 * output length.
 *
 * Decrypt: returns the unpadded length, or -1 if len is not a
 * multiple of 16 or the padding is malformed.  A -1 here is the
 * normal signal for a wrong local key.
 */
int tuya_aes_ecb_encrypt(const tuya_aes_t *a, const uint8_t *in, int len,
                         uint8_t *out);
int tuya_aes_ecb_decrypt(const tuya_aes_t *a, const uint8_t *in, int len,
                         uint8_t *out);

/*
 * GCM, for protocol 3.5.  nonce is 12 bytes, tag is 16.
 * tuya_aes_gcm_decrypt returns 0 on success, -1 if the tag does not
 * verify; on failure out is not usable.  Tag comparison is
 * constant-time.
 */
void tuya_aes_gcm_encrypt(const tuya_aes_t *a,
                          const uint8_t nonce[12],
                          const uint8_t *aad, int aad_len,
                          const uint8_t *in, int len,
                          uint8_t *out, uint8_t tag[16]);
int  tuya_aes_gcm_decrypt(const tuya_aes_t *a,
                          const uint8_t nonce[12],
                          const uint8_t *aad, int aad_len,
                          const uint8_t *in, int len,
                          const uint8_t tag[16], uint8_t *out);

/* ---------------- Hashes ---------------- */

void tuya_md5(const uint8_t *data, int len, uint8_t out[16]);
void tuya_sha256(const uint8_t *data, int len, uint8_t out[32]);
void tuya_hmac_sha256(const uint8_t *key, int keylen,
                      const uint8_t *data, int len, uint8_t out[32]);

/* ---------------- Misc ---------------- */

uint32_t tuya_crc32(const uint8_t *data, int len);

/* Fills buf with cryptographic randomness.  Returns 0 or -1. */
int tuya_random(uint8_t *buf, int len);

/* Constant-time compare.  Returns 0 if equal. */
int tuya_ct_memcmp(const void *a, const void *b, int len);

/* Lowercase hex, writes 2*len chars plus NUL. */
void tuya_hex(const uint8_t *in, int len, char *out);

#endif /* SEATUYA_CRYPTO_H */
