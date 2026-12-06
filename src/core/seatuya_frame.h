/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef SEATUYA_FRAME_H
#define SEATUYA_FRAME_H

#include <stdint.h>
#include "seatuya_core.h"
#include "seatuya_crypto.h"

/*
 * Internal frame codec.  Not exported.
 *
 * One ops table per protocol version, four static instances, no
 * virtuals and no allocation.  Callers supply every buffer.
 */

struct tuya_frame_ctx;

struct tuya_proto_ops {
	enum tuya_protocol version;
	const char *name;

	/* Returns frame length written to out, or negative TUYA_ERR_*. */
	int (*build)(struct tuya_frame_ctx *fc, enum tuya_command cmd,
	             const char *payload, int plen, uint8_t *out, int cap);

	/*
	 * Decodes one frame from in[0..len).  Writes a NUL-terminated
	 * JSON body to out and returns its length, or negative
	 * TUYA_ERR_*.  *consumed receives the wire bytes used, so a
	 * caller can walk several frames in one read.  *retcode receives
	 * the device's status word.
	 */
	int (*decode)(struct tuya_frame_ctx *fc, const uint8_t *in, int len,
	              char *out, int cap, int *retcode, int *consumed);

	/*
	 * 3.4/3.5 only; NULL means no negotiation is required.
	 *
	 * session_start writes the opening frame to out and returns its
	 * length.  session_finish consumes the device's reply, derives
	 * the session key, writes the closing frame to out, and returns
	 * its length.  Both return negative TUYA_ERR_* on failure.
	 */
	int (*session_start)(struct tuya_frame_ctx *fc, uint8_t *out, int cap);
	int (*session_finish)(struct tuya_frame_ctx *fc,
	                      const uint8_t *in, int len,
	                      uint8_t *out, int cap);
};

struct tuya_frame_ctx {
	const struct tuya_proto_ops *ops;
	tuya_aes_t aes;                  /* keyed with the local key     */
	tuya_aes_t session_aes;          /* 3.4/3.5 negotiated key       */
	uint32_t   seqno;
	int        session;              /* enum tuya_session_state      */
	uint8_t    local_nonce[16];
	uint8_t    remote_nonce[16];
	char       key[17];              /* local key, NUL-terminated    */
	uint8_t    hmac_key[16];         /* the local key, for HMACs     */
	uint8_t    session_key[16];      /* 3.4/3.5 negotiated key       */
};

const struct tuya_proto_ops *tuya_proto_for(enum tuya_protocol p);

int tuya_frame_ctx_init(struct tuya_frame_ctx *fc, enum tuya_protocol p,
                        const char *local_key);

/*
 * The size of the frame that starts at in[0], from its header: 0 while
 * fewer bytes are there than the header needs (read more), the frame's
 * whole size (which may be more than len: read more), or
 * TUYA_ERR_PROTOCOL when in[0] does not start a frame (neither 55aa nor
 * 6699, or a size too small or above TUYA_MAX_FRAME): the stream has
 * lost its place.  Nothing is decrypted or checked but the header.
 */
int tuya_frame_size(const uint8_t *in, int len);

int tuya_gen_payload(enum tuya_command cmd, const char *devid,
                     const char *dps, char *out, int cap);

#endif /* SEATUYA_FRAME_H */
