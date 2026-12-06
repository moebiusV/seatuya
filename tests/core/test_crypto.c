/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/* Vectors: FIPS-197, FIPS-180-4, RFC 1321, RFC 4231, NIST GCM spec. */
#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_crypto.h"
#include <stdio.h>
#include <string.h>

static int fails = 0, ran = 0;

static int unhex(const char *h, uint8_t *out)
{
	int n = 0;
	while (*h && h[1]) {
		int hi = (*h <= '9') ? *h - '0' : (*h | 32) - 'a' + 10;
		int lo = (h[1] <= '9') ? h[1] - '0' : (h[1] | 32) - 'a' + 10;
		out[n++] = (uint8_t)((hi << 4) | lo);
		h += 2;
	}
	return n;
}

static void check(const char *name, const uint8_t *got, const char *want_hex,
                  int len)
{
	char g[512];
	ran++;
	tuya_hex(got, len, g);
	if (strcmp(g, want_hex) != 0) {
		fails++;
		printf("  FAIL %-34s\n       got  %s\n       want %s\n", name, g, want_hex);
	} else {
		printf("  ok   %-34s %.32s%s\n", name, g, len > 16 ? "..." : "");
	}
}

static void check_int(const char *name, long got, long want)
{
	ran++;
	if (got != want) { fails++; printf("  FAIL %-34s got %ld want %ld\n", name, got, want); }
	else printf("  ok   %-34s %ld\n", name, got);
}

int main(void)
{
	uint8_t key[200], pt[128], ct[128], out[256], tag[16], aad[64], buf[256];
	tuya_aes_t a;
	int n;

	printf("AES-128 block (FIPS-197 C.1)\n");
	unhex("000102030405060708090a0b0c0d0e0f", key);
	unhex("00112233445566778899aabbccddeeff", pt);
	tuya_aes_init(&a, key);
	tuya_aes_encrypt_block(&a, pt, out);
	check("encrypt", out, "69c4e0d86a7b0430d8cdb78070b4c55a", 16);
	tuya_aes_decrypt_block(&a, out, buf);
	check("decrypt", buf, "00112233445566778899aabbccddeeff", 16);

	printf("\nAES-128-ECB + PKCS#7\n");
	unhex("2b7e151628aed2a6abf7158809cf4f3c", key);
	tuya_aes_init(&a, key);
	memcpy(pt, "hello world", 11);
	n = tuya_aes_ecb_encrypt(&a, pt, 11, ct);
	check_int("padded length (11 -> 16)", n, 16);
	n = tuya_aes_ecb_decrypt(&a, ct, n, out);
	check_int("unpadded length", n, 11);
	check_int("roundtrip content", memcmp(out, "hello world", 11), 0);
	/* exact multiple must gain a full block of padding */
	n = tuya_aes_ecb_encrypt(&a, pt, 16, ct);
	check_int("padded length (16 -> 32)", n, 32);
	check_int("unpad", tuya_aes_ecb_decrypt(&a, ct, 32, out), 16);
	/* wrong key must be detected by the padding check */
	unhex("00000000000000000000000000000000", key);
	tuya_aes_init(&a, key);
	check_int("wrong key -> -1", tuya_aes_ecb_decrypt(&a, ct, 32, out), -1);
	check_int("bad length -> -1", tuya_aes_ecb_decrypt(&a, ct, 17, out), -1);

	printf("\nSHA-256 (FIPS-180-4)\n");
	tuya_sha256((const uint8_t *)"abc", 3, out);
	check("\"abc\"", out,
	      "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", 32);
	tuya_sha256((const uint8_t *)"", 0, out);
	check("empty", out,
	      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", 32);
	memset(buf, 'a', 200);
	tuya_sha256(buf, 200, out);
	check("200 x 'a' (multi-block)", out,
	      "c2a908d98f5df987ade41b5fce213067efbcc21ef2240212a41e54b5e7c28ae5", 32);

	printf("\nMD5 (RFC 1321)\n");
	tuya_md5((const uint8_t *)"abc", 3, out);
	check("\"abc\"", out, "900150983cd24fb0d6963f7d28e17f72", 16);
	tuya_md5((const uint8_t *)"", 0, out);
	check("empty", out, "d41d8cd98f00b204e9800998ecf8427e", 16);
	tuya_md5((const uint8_t *)"12345678901234567890123456789012345678901234567890123456789012345678901234567890", 80, out);
	check("80 digits", out, "57edf4a22be3c955ac49da2e2107b67a", 16);

	printf("\nHMAC-SHA256 (RFC 4231)\n");
	memset(key, 0x0b, 20);
	tuya_hmac_sha256(key, 20, (const uint8_t *)"Hi There", 8, out);
	check("case 1", out,
	      "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7", 32);
	tuya_hmac_sha256((const uint8_t *)"Jefe", 4,
	                 (const uint8_t *)"what do ya want for nothing?", 28, out);
	check("case 2", out,
	      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", 32);
	memset(key, 0xaa, 131);
	tuya_hmac_sha256(key, 131,
	                 (const uint8_t *)"Test Using Larger Than Block-Size Key - Hash Key First", 54, out);
	check("case 6 (key > block)", out,
	      "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54", 32);

	printf("\nCRC32 (IEEE)\n");
	check_int("\"123456789\"", (long)tuya_crc32((const uint8_t *)"123456789", 9),
	          0xcbf43926L);
	check_int("empty", (long)tuya_crc32((const uint8_t *)"", 0), 0L);

	printf("\nAES-128-GCM (NIST)\n");
	memset(key, 0, 16); memset(buf, 0, 12);
	tuya_aes_init(&a, key);
	tuya_aes_gcm_encrypt(&a, buf, NULL, 0, NULL, 0, out, tag);
	check("case 1 tag (empty)", tag, "58e2fccefa7e3061367f1d57a4e7455a", 16);

	memset(pt, 0, 16);
	tuya_aes_gcm_encrypt(&a, buf, NULL, 0, pt, 16, out, tag);
	check("case 2 ct", out, "0388dace60b6a392f328c2b971b2fe78", 16);
	check("case 2 tag", tag, "ab6e47d42cec13bdf53a67b21257bddf", 16);

	unhex("feffe9928665731c6d6a8f9467308308", key);
	unhex("cafebabefacedbaddecaf888", buf);
	n = unhex("d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c"
	          "3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255", pt);
	tuya_aes_init(&a, key);
	tuya_aes_gcm_encrypt(&a, buf, NULL, 0, pt, n, out, tag);
	check_int("case 3 length", n, 64);
	check("case 3 tag", tag, "4d5c2af327cd64a62cf35abd2ba6fab4", 16);

	n = unhex("feedfacedeadbeeffeedfacedeadbeefabaddad2", aad);
	tuya_aes_gcm_encrypt(&a, buf, aad, n, pt, 60, out, tag);
	check("case 4 tag (with AAD)", tag, "5bc94fbc3221a5db94fae95ae7121a47", 16);

	check_int("decrypt verifies",
	          tuya_aes_gcm_decrypt(&a, buf, aad, n, out, 60, tag, ct), 0);
	check_int("decrypt content", memcmp(ct, pt, 60), 0);
	tag[0] ^= 1;
	check_int("tampered tag rejected",
	          tuya_aes_gcm_decrypt(&a, buf, aad, n, out, 60, tag, ct), -1);

	printf("\nmisc\n");
	check_int("ct_memcmp equal", tuya_ct_memcmp("abcd", "abcd", 4), 0);
	check_int("ct_memcmp differ", tuya_ct_memcmp("abcd", "abce", 4) != 0, 1);
	memset(out, 0, 32);
	check_int("random ok", tuya_random(out, 32), 0);
	{
		int i, nz = 0;
		for (i = 0; i < 32; i++) if (out[i]) nz++;
		check_int("random not all zero", nz > 0, 1);
	}

	printf("\n%d checks, %d failures\n", ran, fails);
	return fails != 0;
}
