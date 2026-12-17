/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#ifndef TUYA_H
#define TUYA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * seatuya - local control of Tuya devices, in C
 *
 * A plain C API for local Tuya device communication over all
 * supported protocol versions (3.1, 3.3, 3.4, 3.5).
 */


/* ------------------------------------------------------------------ */
/*  Version                                                           */
/* ------------------------------------------------------------------ */

const char *tuya_version(void);

/*
 * ABI generation.  Incremented only when an existing symbol changes
 * meaning or disappears; adding symbols does not bump it.  A binding
 * may assert it at load time.
 */
int tuya_abi_version(void);


/* ------------------------------------------------------------------ */
/*  Status codes                                                      */
/* ------------------------------------------------------------------ */

/*
 * What a call that can fail returns: TUYA_OK, or one of these, all
 * negative.
 *
 *   TUYA_OK            ok
 *   TUYA_ERR_INVAL     a bad argument from the caller
 *   TUYA_ERR_NOMEM     out of memory
 *   TUYA_ERR_STATE     the wrong state for the call, e.g. not connected
 *   TUYA_ERR_RESOLVE   the host did not resolve
 *   TUYA_ERR_CONNECT   the TCP connect failed
 *   TUYA_ERR_TIMEOUT   no reply within the timeout
 *   TUYA_ERR_IO        a send or receive failed in the middle of an exchange
 *   TUYA_ERR_PROTOCOL  a frame did not parse
 *   TUYA_ERR_CRYPTO    decryption failed; usually the wrong local key
 *   TUYA_ERR_SESSION   3.4 or 3.5 session negotiation failed
 *   TUYA_ERR_DEVICE    the device answered with an error
 *   TUYA_ERR_NOSPACE   the caller's buffer is too small
 *   TUYA_ERR_AGAIN     non-blocking, and nothing yet: try again later
 *   TUYA_ERR_ABSENT    nothing there: a value not set, a key not given
 */

enum tuya_err {
	TUYA_OK           = 0,
	TUYA_ERR_INVAL    = -1,
	TUYA_ERR_NOMEM    = -2,
	TUYA_ERR_STATE    = -3,
	TUYA_ERR_RESOLVE  = -4,
	TUYA_ERR_CONNECT  = -5,
	TUYA_ERR_TIMEOUT  = -6,
	TUYA_ERR_IO       = -7,
	TUYA_ERR_PROTOCOL = -8,
	TUYA_ERR_CRYPTO   = -9,
	TUYA_ERR_SESSION  = -10,
	TUYA_ERR_DEVICE   = -11,
	TUYA_ERR_NOSPACE  = -12,
	TUYA_ERR_AGAIN    = -13,
	TUYA_ERR_ABSENT   = -14
};

/*
 * The words for a status code, e.g. "timed out".  Static storage; never
 * NULL, "unknown error" for a value that is not one.
 */
const char *tuya_errstr(int err);


/* ------------------------------------------------------------------ */
/*  Rules                                                             */
/* ------------------------------------------------------------------ */

/*
 * Every call follows these rules.  A binding that obeys them needs no knowledge of any
 * internal layout.
 *
 * 1. A call that can fail returns int: TUYA_OK (0), or a negative
 *    TUYA_ERR_* (Status codes).  Values come back through
 *    out-parameters or the accessors.  No call confuses "failed" with
 *    "succeeded and found nothing".  The handle keeps the code of the
 *    last failure: tuya_errno().
 *
 * 2. Few types cross: int (codes, counts, indices, 0/1 booleans),
 *    uint16_t (a data point's id), int32_t (a data point's integer),
 *    const char * (NUL-terminated UTF-8; handed out only through a
 *    const char ** output), the opaque tuya_device_t * and tuya_conf_t *,
 *    intptr_t for the socket, and unsigned char * for raw frames alone.
 *    No struct is passed or returned; no sizeof is needed; no floating
 *    point crosses (a number with a fraction goes as text,
 *    tuya_write_number).
 *
 * 3. Ownership never crosses.  Every string a call hands out, through a
 *    const char ** output, belongs to the handle (or is static), and
 *    nothing is the caller's to free.  The output is always set, to ""
 *    when there is nothing, the return code saying why (TUYA_ERR_ABSENT),
 *    so a caller that ignores the code never holds a NULL.  A string
 *    that must outlive the next call on its handle is copied: any
 *    call on a handle invalidates the strings it gave before, except
 *    the accessors, which only read: tuya_dp_count, tuya_dp_index,
 *    tuya_dp_id_at, tuya_dp_type_at, tuya_dp_int_at, tuya_dp_str_at,
 *    tuya_device_id, tuya_local_key, tuya_host, tuya_protocol,
 *    tuya_session, tuya_socket, tuya_fd, tuya_errno, tuya_status_json.
 *
 * 4. Accessors indexed by position are total on 0 <= i < count; out
 *    of range gives a documented zero value (0, TUYA_VAL_NONE), and
 *    tuya_dp_str_at gives TUYA_ERR_INVAL with the output "".
 *
 * 5. A handle is not thread-safe: one thread at a time on it.  Distinct
 *    handles are independent; the library keeps no global mutable
 *    state.
 */


/* ------------------------------------------------------------------ */
/*  Tuya command types                                                */
/* ------------------------------------------------------------------ */

enum tuya_command {
	TUYA_CMD_UDP                      = 0,
	TUYA_CMD_AP_CONFIG                = 1,
	TUYA_CMD_ACTIVE                   = 2,
	TUYA_CMD_BIND                     = 3,
	TUYA_CMD_RENAME_GW                = 4,
	TUYA_CMD_RENAME_DEVICE            = 5,
	TUYA_CMD_UNBIND                   = 6,
	TUYA_CMD_CONTROL                  = 7,
	TUYA_CMD_STATUS                   = 8,
	TUYA_CMD_HEART_BEAT               = 9,
	TUYA_CMD_DP_QUERY                 = 10,
	TUYA_CMD_QUERY_WIFI               = 11,
	TUYA_CMD_TOKEN_BIND               = 12,
	TUYA_CMD_CONTROL_NEW              = 13,
	TUYA_CMD_ENABLE_WIFI              = 14,
	TUYA_CMD_DP_QUERY_NEW             = 16,
	TUYA_CMD_SCENE_EXECUTE            = 17,
	TUYA_CMD_UPDATEDPS                = 18,
	TUYA_CMD_UDP_NEW                  = 19,
	TUYA_CMD_AP_CONFIG_NEW            = 20,
	TUYA_CMD_GET_LOCAL_TIME           = 28,
	TUYA_CMD_WEATHER_OPEN             = 32,
	TUYA_CMD_WEATHER_DATA             = 33,
	TUYA_CMD_STATE_UPLOAD_SYN         = 34,
	TUYA_CMD_STATE_UPLOAD_SYN_RECV    = 35,
	TUYA_CMD_HEART_BEAT_STOP          = 37,
	TUYA_CMD_STREAM_TRANS             = 38,
	TUYA_CMD_GET_WIFI_STATUS          = 43,
	TUYA_CMD_WIFI_CONNECT_TEST        = 44,
	TUYA_CMD_GET_MAC                  = 45,
	TUYA_CMD_GET_IR_STATUS            = 46,
	TUYA_CMD_IR_TX_RX_TEST            = 47,
	TUYA_CMD_LAN_GW_ACTIVE            = 240,
	TUYA_CMD_LAN_SUB_DEV_REQUEST      = 241,
	TUYA_CMD_LAN_DELETE_SUB_DEV       = 242,
	TUYA_CMD_LAN_REPORT_SUB_DEV       = 243,
	TUYA_CMD_LAN_SCENE                = 244,
	TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245,
	TUYA_CMD_LAN_PUBLISH_APP_CONFIG   = 246,
	TUYA_CMD_LAN_EXPORT_APP_CONFIG    = 247,
	TUYA_CMD_LAN_PUBLISH_SCENE_PANEL  = 248,
	TUYA_CMD_LAN_REMOVE_GW            = 249,
	TUYA_CMD_LAN_CHECK_GW_UPDATE      = 250,
	TUYA_CMD_LAN_GW_UPDATE            = 251,
	TUYA_CMD_LAN_SET_GW_CHANNEL       = 252
};


/* ------------------------------------------------------------------ */
/*  Protocol versions                                                 */
/* ------------------------------------------------------------------ */

enum tuya_protocol {
	TUYA_PROTO_V31,
	TUYA_PROTO_V33,
	TUYA_PROTO_V34,
	TUYA_PROTO_V35
};


/* ------------------------------------------------------------------ */
/*  Session state                                                     */
/* ------------------------------------------------------------------ */

enum tuya_session_state {
	TUYA_SESSION_INVALID,
	TUYA_SESSION_STARTING,
	TUYA_SESSION_FINALIZING,
	TUYA_SESSION_ESTABLISHED
};


/* ------------------------------------------------------------------ */
/*  Socket state                                                      */
/* ------------------------------------------------------------------ */

enum tuya_socket_state {
	TUYA_SOCK_NO_SUCH_HOST,
	TUYA_SOCK_NO_SOCK_AVAIL,
	TUYA_SOCK_FAILED,
	TUYA_SOCK_DISCONNECTED,
	TUYA_SOCK_CONNECTING,
	TUYA_SOCK_CONNECTED,
	TUYA_SOCK_READY,
	TUYA_SOCK_RECEIVING
};


/* ------------------------------------------------------------------ */
/*  Opaque device handle                                              */
/* ------------------------------------------------------------------ */

typedef struct tuya_device tuya_device_t;


/* ------------------------------------------------------------------ */
/*  Constants                                                         */
/* ------------------------------------------------------------------ */

enum { TUYA_DEFAULT_PORT = 6668 };
enum { TUYA_DEFAULT_RETRY_LIMIT = 5 };
enum { TUYA_DEFAULT_RETRY_DELAY_MS = 100 };


/* ------------------------------------------------------------------ */
/*  Protocol names                                                    */
/* ------------------------------------------------------------------ */

/*
 * "3.1", "3.3", "3.4" or "3.5" into *out: TUYA_OK, or TUYA_ERR_INVAL for
 * anything else.  Wire versions only: device22 is not a version
 * (tuya_set_device22), and tuya-local's "3.22" is not taken.
 */
int tuya_protocol_parse(const char *s, enum tuya_protocol *out);

/*
 * The name of a protocol version, "3.3", into *out; static.  TUYA_ERR_INVAL
 * (with *out "") for a value that is not one.
 */
int tuya_protocol_name(enum tuya_protocol p, const char **out);


/* ------------------------------------------------------------------ */
/*  Handles                                                           */
/* ------------------------------------------------------------------ */

/*
 * A new handle into *out, not connected, for the protocol named by
 * version, "3.1", "3.3", "3.4" or "3.5".  TUYA_OK, or TUYA_ERR_INVAL (a
 * version that is not one of them) / TUYA_ERR_NOMEM with *out NULL.  Free
 * it with tuya_free().
 */
int tuya_new(tuya_device_t **out, const char *version);

/*
 * tuya_new, tuya_set_credentials and tuya_connect (the default port)
 * in one call.  On failure *out is NULL and nothing is left allocated.
 */
int tuya_open(tuya_device_t **out, const char *device_id, const char *host,
              const char *local_key, const char *version);

/*
 * Disconnect if connected, then free the handle and every string it gave.
 * NULL is allowed.
 */
void tuya_free(tuya_device_t *dev);

/*
 * Change the protocol of a handle that is not connected to the one named
 * by version: TUYA_OK, TUYA_ERR_INVAL for a version that is not one, or
 * TUYA_ERR_STATE while connected.
 */
int tuya_set_protocol(tuya_device_t *dev, const char *version);
int tuya_overlay_apply(tuya_device_t *dev, const char *product_id,
                       const char *config_stem);

/*
 * tuya_overlay_apply: tuya-local's files say nothing of the wire protocol a
 * product speaks, or whether it needs device22; that knowledge comes from
 * talking to the hardware, and the library keeps it in a small table of
 * observed devices, by device id, then product id, then model stem (the
 * handle's own id is used; PRODUCT_ID and CONFIG_STEM may be NULL).  Sets
 * the protocol (not while connected), and for a device22 row the poll set
 * and device22 mode.  TUYA_OK when a row matched; TUYA_ERR_ABSENT when none
 * did, in which case the defaults (3.3, no device22) were applied, which is
 * a valid configuration, not a failure.
 */

/*
 * Store device_id and local_key on the handle, before it connects:
 * TUYA_OK, or TUYA_ERR_INVAL when an argument is missing, the device id is
 * 32 characters or more, or the key is not 16 characters.
 */
int tuya_set_credentials(tuya_device_t *dev, const char *device_id,
                         const char *local_key);

/*
 * Accessors: the device id, the local key and the host, the handle's own
 * strings, into *out: TUYA_OK, or TUYA_ERR_ABSENT (with *out "") when not
 * set, TUYA_ERR_STATE for no handle.
 */
int tuya_device_id(const tuya_device_t *dev, const char **out);
int tuya_local_key(const tuya_device_t *dev, const char **out);
int tuya_host(const tuya_device_t *dev, const char **out);

/*
 * Accessors: the protocol, the state of the session and of the socket.
 */
enum tuya_protocol tuya_protocol(const tuya_device_t *dev);
enum tuya_session_state tuya_session(const tuya_device_t *dev);
enum tuya_socket_state tuya_socket(const tuya_device_t *dev);

/*
 * The status code (enum tuya_err) of the last call on the handle that
 * failed, or TUYA_OK when the last call succeeded.
 */
int tuya_errno(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

/*
 * Resolve host, connect to port (TUYA_DEFAULT_PORT when 0) and, for 3.4
 * and 3.5, negotiate the session.  The host is kept for
 * tuya_reconnect.  In non-blocking mode it may return TUYA_ERR_AGAIN:
 * wait until tuya_fd() is writable, then call tuya_connect_resume().
 */
int tuya_connect(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);

/*
 * Close the connection; the handle keeps its host for tuya_reconnect.
 */
void tuya_disconnect(tuya_device_t *dev);

/*
 * Reconnect to the host kept by tuya_connect, negotiating again if
 * the protocol needs it: TUYA_OK, or TUYA_ERR_STATE when there is no host.
 */
int tuya_reconnect(tuya_device_t *dev);

/*
 * The socket, for select(), poll(), kqueue() or epoll(); -1 when not
 * connected.  intptr_t because a Win64 SOCKET may not fit in 32 bits.  It
 * belongs to the handle: never close, read or write it.
 */
intptr_t tuya_fd(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Timing and retry                                                  */
/* ------------------------------------------------------------------ */

enum { TUYA_DEFAULT_TIMEOUT_MS = 1000 };

/*
 * The deadline of a round trip, in milliseconds: a call that would wait
 * longer returns TUYA_ERR_TIMEOUT.  A real deadline on the socket, not a
 * sleep: a device that answers in 8 ms costs 8 ms.
 */
int tuya_set_timeout(tuya_device_t *dev, int ms);

/*
 * On TUYA_ERR_IO or TUYA_ERR_TIMEOUT in the middle of an exchange,
 * disconnect and retry up to limit times, delay_ms apart.  limit 0 fails
 * at once, for a caller with a retry policy of its own.
 */
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);

/*
 * What tuya_set_timeout and tuya_set_retry set, or the defaults;
 * TUYA_ERR_INVAL for a NULL handle.
 */
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);

/*
 * Non-blocking mode (enable 1; 0, the default, blocks): a call that would
 * wait returns TUYA_ERR_AGAIN, to be carried on when tuya_fd() is ready.
 */
int tuya_set_nonblocking(tuya_device_t *dev, int enable);


/* ------------------------------------------------------------------ */
/*  device22                                                          */
/* ------------------------------------------------------------------ */

/*
 * The data points a status query asks for under device22 firmware, which
 * has no "everything" query: n ids from dps, copied.  NULL and 0 clear
 * them.  Ignored by the other firmware.  (tuya_set_device22, below, takes
 * them as JSON and also switches device22 on.)
 */
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);

/*
 * device22 mode.  Firmware found on many devices with 22-character
 * device ids reports protocol 3.3 but ignores DP_QUERY (10) and
 * CONTROL (7).  In device22 mode tuya_refresh() sends CONTROL_NEW
 * (13) with the null-valued DP map given here, and the writes
 * (tuya_write_*, tuya_set_*) also use CONTROL_NEW.  This is the same behavior tinytuya
 * calls dev_type="device22" and tuya-local exposes as protocol
 * "3.22".
 *
 * null_dps_json names the data points to poll, all null, e.g.:
 *     {"101":null,"102":null,"103":null,"104":null}
 * Pass NULL to disable device22 mode.
 *
 * Enable explicitly for devices with 22-character ids; there is no
 * reliable auto-detection (see tuya-local's changelog on why theirs
 * was made explicit).
 */
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json);
bool tuya_is_device22(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Data points                                                       */
/* ------------------------------------------------------------------ */

/*
 * The kinds of value the wire has.  Anything richer (bitfields, base64,
 * enum labels, scale and units) is the meaning a device's model gives a
 * raw value, not a property of the frame.
 *
 *   TUYA_VAL_NONE    absent, null, or an index out of range
 *   TUYA_VAL_BOOL    tuya_dp_int_at: 0 or 1
 *   TUYA_VAL_INT     a whole number that fits int32: tuya_dp_int_at
 *   TUYA_VAL_STR     a string: tuya_dp_str_at
 *   TUYA_VAL_JSON    an object or array: tuya_dp_str_at, its JSON text
 *   TUYA_VAL_NUMBER  any other number (2.5, 1e3, 3000000000):
 *                    tuya_dp_str_at, its text as the device wrote it
 */
enum tuya_value_type {
	TUYA_VAL_NONE = 0,
	TUYA_VAL_BOOL,
	TUYA_VAL_INT,
	TUYA_VAL_STR,
	TUYA_VAL_JSON,
	TUYA_VAL_NUMBER
};

/*
 * Ask the device for its data points and replace the handle's set with
 * them.  TUYA_OK even when it reports none: tuya_dp_count says how many.
 * A device22 device's answer, which comes in a frame of its own, is waited
 * for within the timeout.
 */
int tuya_refresh(tuya_device_t *dev);

/*
 * A heartbeat: whether the device is there and answers.
 */
int tuya_ping(tuya_device_t *dev);

/*
 * Accessors: the data points the last tuya_refresh, tuya_write_commit or
 * tuya_frame_decode left, by position 0 <= i < tuya_dp_count.  Out of
 * range gives 0, TUYA_VAL_NONE or NULL, not an error.  tuya_dp_index gives
 * the position of data point dp, or -1.  tuya_dp_str_at gives every kind
 * as text (a bool or int as its digits); the string is the handle's.
 */
int tuya_dp_count(const tuya_device_t *dev);
int tuya_dp_index(const tuya_device_t *dev, uint16_t dp);
uint16_t tuya_dp_id_at(const tuya_device_t *dev, int i);
int tuya_dp_type_at(const tuya_device_t *dev, int i);
int32_t tuya_dp_int_at(const tuya_device_t *dev, int i);
int tuya_dp_str_at(const tuya_device_t *dev, int i, const char **out);

/*
 * The whole set as the device sent it, a JSON object, for a caller that
 * would rather use its own parser; nothing needs it.  The handle's, into
 * *out; TUYA_ERR_ABSENT (with *out "") when there is no set.
 */
int tuya_status_json(const tuya_device_t *dev, const char **out);


/* ------------------------------------------------------------------ */
/*  Writing data points                                               */
/* ------------------------------------------------------------------ */

/*
 * A batch of writes, sent in one frame: a device takes several data
 * points in one CONTROL, and sending them one at a time is slower and lets
 * it act on half the set.
 *
 *     tuya_write_begin(dev);
 *     tuya_write_int(dev, 106, 5500);
 *     tuya_write_bool(dev, 1, 1);
 *     tuya_write_commit(dev);
 *
 * tuya_write_commit sends the frame and replaces the handle's data points
 * with what the device answered, so the accessors read back what it took;
 * a device that only acknowledges (a value set to what it was) leaves
 * none.  tuya_write_abort drops a batch; a begin drops one already open.
 * tuya_write_number writes a number given as text, "2.5" or "-1e3", exactly
 * as given: a JSON number (an integer, a fraction, an exponent), and
 * TUYA_ERR_INVAL for text that is not one.
 */
int tuya_write_begin(tuya_device_t *dev);
int tuya_write_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_write_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_write_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_write_number(tuya_device_t *dev, uint16_t dp, const char *text);
int tuya_write_commit(tuya_device_t *dev);
void tuya_write_abort(tuya_device_t *dev);

/*
 * One data point: begin, write, commit.
 */
int tuya_set_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_set_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_set_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_set_number(tuya_device_t *dev, uint16_t dp, const char *text);


/* ------------------------------------------------------------------ */
/*  Raw frames                                                        */
/* ------------------------------------------------------------------ */

/*
 * For commands this API does not model, replaying captures, and tests.
 * The key is always the handle's.  A frame is at most TUYA_MAX_FRAME
 * bytes: a buffer of that size never gets TUYA_ERR_NOSPACE.
 */
enum { TUYA_MAX_FRAME = 4096 };

/*
 * An encrypted frame of command cmd into out (cap bytes): its length, or a
 * status code (TUYA_ERR_NOSPACE when cap is too small).  payload NULL
 * gives the command's usual payload for the handle's device.
 */
int tuya_frame_build(tuya_device_t *dev, enum tuya_command cmd,
                     const char *payload, unsigned char *out, int cap);

/*
 * Decrypt and read a frame received, replacing the handle's data points
 * with what it holds: TUYA_OK, TUYA_ERR_CRYPTO or TUYA_ERR_PROTOCOL.
 */
int tuya_frame_decode(tuya_device_t *dev, const unsigned char *in, int len);

/*
 * The socket, raw: the bytes moved, or a status code.  A short read is
 * not an error; TUYA_ERR_AGAIN in non-blocking mode means nothing yet.
 * tuya_recv first gives back what an exchange read beyond its frame.
 */
int tuya_send(tuya_device_t *dev, const unsigned char *buf, int len);
int tuya_recv(tuya_device_t *dev, unsigned char *buf, int cap);

/*
 * One whole frame into buf, joined from as many reads as it takes,
 * passing over frames shorter than minsize (an empty acknowledgement is
 * 28 bytes in 3.1 and 3.3): its length; TUYA_ERR_TIMEOUT when none came in
 * time, TUYA_ERR_AGAIN at once in non-blocking mode; TUYA_ERR_NOSPACE when
 * it is longer than cap, and then it waits for the next call, as do the
 * frames that came after it.
 */
int tuya_recv_frame(tuya_device_t *dev, unsigned char *buf, int cap,
                    int minsize);

/*
 * 1 when a receive would find something at once (bytes already read
 * count) or a send would not wait; 0 otherwise and when not connected.
 * They never wait.
 */
int tuya_readable(const tuya_device_t *dev);
int tuya_writable(const tuya_device_t *dev);

/*
 * A wire trace, for debugging: cb is called with every frame as it is
 * sent (tx 1) or as a received one is used (tx 0), the bytes as on the
 * wire (encrypted from 3.3 on).  The bytes of tuya_recv are not
 * traced: they need not be frames.  cb is called inside the call on the
 * handle and must not call the library on it.  NULL turns it off.
 */
typedef void (*tuya_trace_fn)(void *ctx, int tx, const unsigned char *buf,
                              int len);
void tuya_set_trace(tuya_device_t *dev, tuya_trace_fn cb, void *ctx);


/* ------------------------------------------------------------------ */
/*  The handshake, step by step                                       */
/* ------------------------------------------------------------------ */

/*
 * For diagnosis (tuyaprobe), the 3.4 and 3.5 handshake that
 * tuya_connect does in one call, a step at a time, so that a device
 * that does not answer, one that answers, and one whose answer shows the
 * key is wrong can be told apart:
 *
 *     tuya_connect_tcp(dev, host, 0);           connected, no session
 *     tuya_session_begin(dev);                  the opening frame sent
 *     n = tuya_recv_frame(dev, buf, sizeof buf, 0);
 *                                               TUYA_ERR_TIMEOUT: silence
 *     tuya_session_end(dev, buf, n);            TUYA_ERR_SESSION or
 *                                               TUYA_ERR_CRYPTO: the key
 *
 * tuya_connect_tcp connects to port (TUYA_DEFAULT_PORT when 0) and keeps
 * the host, and leaves the session TUYA_SESSION_INVALID.
 * tuya_session_begin sends the opening frame (the session STARTING);
 * tuya_session_end checks the device's answer and sends the closing frame
 * (ESTABLISHED).  In 3.1 and 3.3, which have no handshake, both make the
 * session ESTABLISHED at once and send nothing.
 */
int tuya_connect_tcp(tuya_device_t *dev, const char *host, int port);
int tuya_session_begin(tuya_device_t *dev);
int tuya_session_end(tuya_device_t *dev, const unsigned char *in, int len);


/* ------------------------------------------------------------------ */
/*  Configuration files                                               */
/* ------------------------------------------------------------------ */

/*
 * The files a person writes: seatuya.conf (TOML, seatuya.conf(5)), the
 * devices' credentials, and tinytuya.json (JSON, tinytuya.json(5)), the
 * Tuya cloud credentials.  Their parsers are generated by hbnf from
 * grammars/seatuya.conf.hbnf and grammars/tinytuya.json.hbnf.
 *
 * A load puts a handle into *out, to be freed with tuya_conf_free(), and
 * returns TUYA_OK when the file was read; TUYA_ERR_IO when it could not be
 * (missing, unreadable, no place to look); TUYA_ERR_PROTOCOL when it was
 * read and is not good; TUYA_ERR_NOMEM, with *out NULL, when memory ran
 * out.  After an IO or PROTOCOL failure the handle holds the reason:
 * tuya_conf_error() gives that code and, in *out, "FILE:LINE:COL: why" or
 * "FILE: why" ("" when the file was read).  tuya_conf_get() gives the
 * value of KEY in [TABLE] (TABLE NULL for tinytuya.json) into *out:
 * TUYA_OK, or TUYA_ERR_ABSENT (with *out "") when it is not given or the
 * file was not read; the string belongs to the handle.
 */
typedef struct tuya_conf tuya_conf_t;

int tuya_conf_load(const char *path, tuya_conf_t **out);
int tuya_conf_load_tinytuya(const char *path, tuya_conf_t **out);
int tuya_conf_error(const tuya_conf_t *conf, const char **out);
int tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key,
                  const char **out);
int tuya_conf_set(const char *path, const char *table, const char *key,
                  const char *value);
void tuya_conf_free(tuya_conf_t *conf);


/* ------------------------------------------------------------------ */
/*  Models and entities                                               */
/* ------------------------------------------------------------------ */

/*
 * A model is what seatuya knows of one kind of device (seatuya-device(5)):
 * its products, entities and data points.  The registry holds the models
 * found at run time in .device files under $XDG_DATA_HOME/seatuya/devices,
 * then each $XDG_DATA_DIRS/seatuya/devices (%APPDATA%\\seatuya\\devices on
 * Windows), and those compiled into the program (libseatuya_catalog.a); a
 * model of an earlier directory beats a later one of the same stem, and a
 * run-time model beats a compiled one.  A model is named by its stem
 * ("inkbird_sousvide_cooker"): no model pointer crosses.  The registry is
 * filled on the first call and by tuya_model_load, and is not safe to fill
 * from two threads at once: call tuya_model_count once before starting
 * threads.  The strings belong to the registry and last until the next call
 * that gives a string.
 */
int tuya_model_count(void);
int tuya_model_at(int i, const char **out);
int tuya_model_for_product(const char *product_id, int i, const char **out);
int tuya_model_info(const char *stem, const char *key, const char **out);
int tuya_model_load(const char *path);
int tuya_model_error(const char **out);
int tuya_set_model(tuya_device_t *dev, const char *stem_or_product);
int tuya_match_model(tuya_device_t *dev, const char *product_id,
                     const char **out);
int tuya_device_model(tuya_device_t *dev, const char **out);

/*
 * tuya_model_info keys: "stem", "name", "legacy" (tuya-local's legacy_type),
 * "products" (the product ids, each ended by a newline), "source"
 * ("compiled", or the file it was loaded from).  TUYA_ERR_ABSENT when no
 * model has the stem, TUYA_ERR_INVAL for another key.  tuya_model_load
 * gives the number loaded, or TUYA_ERR_IO when PATH cannot be read; a file
 * that does not parse is skipped, and tuya_model_error says why.
 * tuya_set_model takes a stem or a product id (TUYA_ERR_INVAL when no model has it); a product that several
 * models list is decided as tuya-local decides it, by the types of the dps
 * the device has reported (tuya_match_model says which it would take).  The
 * model is the device's until another is set.
 *
 * A model's entities are named by tuya-local's keys ("climate",
 * "switch_outlet_2", "sensor_temperature"), each entity's properties by
 * the names of its dps ("temperature", "hvac_mode").  Values are text:
 * "55.5", "heat", "true".  They are read and written by tuya-local's rules
 * (its helpers/device_config.py): maps, conditions, redirects, mirrors,
 * scales, steps, ranges, inversions, masks of packed values.  The device
 * keeps the last value of every dp it has reported (every frame is merged
 * from the moment a model is set), and the rules read that.
 *
 * tuya_get gives the value into *out: TUYA_ERR_ABSENT (with "") when there
 * is none (never reported, or not valid now), TUYA_ERR_STATE when the
 * device has no model, TUYA_ERR_INVAL for an entity or property the model
 * lacks; tuya_entity_error says why.  tuya_set writes every dp the rules
 * ask for (a condition may set a second one) in one frame;
 * tuya_set_preview gives which, as "ID=JSON" lines, writing nothing.
 * tuya_entity_count and tuya_prop_count give a length, or a negative code
 * when the device has no model.
 *
 * The *_info keys.  Entity: "kind", "name", "class", "category",
 * "translation", "translation-only", "hidden" (true, false, unavailable),
 * "deprecated" (what replaces it), "mode" (box, slider).  Property: "dp",
 * "type", "unit", "class", "readonly", "optional", "hidden", "min", "max",
 * "step", "scale" (as they are now: they may depend on another dp),
 * "precision", "values" (the labels a person may choose now, each ended by
 * a newline).  "" when a key has no value; TUYA_ERR_INVAL for an unknown
 * key.
 */
int tuya_entity_count(tuya_device_t *dev);
int tuya_entity_at(tuya_device_t *dev, int i, const char **out);
int tuya_entity_info(tuya_device_t *dev, const char *ent, const char *key,
                     const char **out);
int tuya_prop_count(tuya_device_t *dev, const char *ent);
int tuya_prop_at(tuya_device_t *dev, const char *ent, int i, const char **out);
int tuya_prop_info(tuya_device_t *dev, const char *ent, const char *prop,
                   const char *key, const char **out);
int tuya_get(tuya_device_t *dev, const char *ent, const char *prop,
             const char **out);
int tuya_set(tuya_device_t *dev, const char *ent, const char *prop,
             const char *value);
int tuya_set_preview(tuya_device_t *dev, const char *ent, const char *prop,
                     const char *value, const char **out);
int tuya_entity_error(tuya_device_t *dev, const char **out);

/*
 * A property as the type it has.  A property that is a whole number is an
 * int, one with a scale or a fraction a double, a switch a boolean (0 or 1);
 * tuya_prop_info says which ("type").  The readers are accessors, as
 * tuya_dp_int_at is: they never fail, and give 0 when there is no value, so
 * ask first: tuya_prop_has_value is TUYA_OK when the property has a value
 * now, TUYA_ERR_ABSENT when it has none (never reported, or not valid
 * now), TUYA_ERR_STATE when the device has no model, TUYA_ERR_INVAL for an
 * entity or property the model lacks.  tuya_prop_int is the value rounded
 * to the nearest int (saturating).  The *_set_* calls write by the rules of
 * the model, as tuya_set does; the double goes in exactly (the shortest text
 * that reads back as the same number, whatever the locale).
 */
int tuya_prop_has_value(tuya_device_t *dev, const char *ent, const char *prop);
int32_t tuya_prop_int(tuya_device_t *dev, const char *ent, const char *prop);
double tuya_prop_float(tuya_device_t *dev, const char *ent, const char *prop);
int tuya_prop_bool(tuya_device_t *dev, const char *ent, const char *prop);
int tuya_prop_set_int(tuya_device_t *dev, const char *ent, const char *prop,
                      int32_t value);
int tuya_prop_set_float(tuya_device_t *dev, const char *ent, const char *prop,
                        double value);
int tuya_prop_set_bool(tuya_device_t *dev, const char *ent, const char *prop,
                       int value);


/* ------------------------------------------------------------------ */
/*  Device classes                                                    */
/* ------------------------------------------------------------------ */
typedef struct tuya_obj tuya_obj_t;

/*
 * A device seen by role (seatuya_class(3)): an object made from a device
 * that has a model, and verbs that hide the data point numbers, "turn on",
 * "set the temperature", one set for each kind of entity (switchable,
 * dimmable, climate, bulb, outlet, cover, fan, humidifier, vacuum, lock,
 * water heater, valve, siren).  They return what tuya_set returns
 * (TUYA_OK or a negative code) and the readers give a value, -1 or NaN
 * where the device has none.  The names and signatures are the class
 * layer's own; a C program that has a catalogue entry makes the object
 * with tuya_obj_new instead (seatuya_class.h), and the calls that pass a
 * tuya_value_t or a catalogue pointer are C only.
 */
int tuya_obj_open(tuya_device_t *dev, tuya_obj_t **out);
void tuya_obj_free(tuya_obj_t *o);
int tuya_obj_role_dp(const tuya_obj_t *o, const char *role);
int tuya_obj_has_role(const tuya_obj_t *o, const char *role);
int tuya_is(const tuya_obj_t *o, const char *stem);
double tuya_obj_get_num(tuya_obj_t *o, const char *role);
int tuya_obj_get_bool(tuya_obj_t *o, const char *role);
int tuya_switchable_on(tuya_obj_t *o);
int tuya_switchable_off(tuya_obj_t *o);
int tuya_switchable_toggle(tuya_obj_t *o);
int tuya_switchable_is_on(tuya_obj_t *o);
int tuya_dimmable_set_percent(tuya_obj_t *o, int pct);
int tuya_dimmable_get_percent(tuya_obj_t *o);
int tuya_mode_set(tuya_obj_t *o, const char *role, const char *mode);
int tuya_climate_set_temp(tuya_obj_t *o, double celsius);
double tuya_climate_get_temp(tuya_obj_t *o);
int tuya_climate_set_mode(tuya_obj_t *o, const char *mode);
int tuya_climate_set_preset(tuya_obj_t *o, const char *preset);
int tuya_bulb_on(tuya_obj_t *o);
int tuya_bulb_off(tuya_obj_t *o);
int tuya_bulb_set_brightness(tuya_obj_t *o, int pct);
int tuya_bulb_set_color_temp(tuya_obj_t *o, int pct);
int tuya_outlet_on(tuya_obj_t *o);
int tuya_outlet_off(tuya_obj_t *o);
double tuya_outlet_power_w(tuya_obj_t *o);
double tuya_outlet_energy_kwh(tuya_obj_t *o);
int tuya_cover_open(tuya_obj_t *o);
int tuya_cover_close(tuya_obj_t *o);
int tuya_cover_stop(tuya_obj_t *o);
int tuya_cover_set_position(tuya_obj_t *o, int pct);
int tuya_cover_get_position(tuya_obj_t *o);
int tuya_fan_on(tuya_obj_t *o);
int tuya_fan_off(tuya_obj_t *o);
int tuya_fan_set_speed(tuya_obj_t *o, int pct);
int tuya_fan_set_preset(tuya_obj_t *o, const char *preset);
int tuya_humidifier_on(tuya_obj_t *o);
int tuya_humidifier_off(tuya_obj_t *o);
int tuya_humidifier_set_target(tuya_obj_t *o, int rh);
int tuya_humidifier_set_mode(tuya_obj_t *o, const char *mode);
int tuya_vacuum_start(tuya_obj_t *o);
int tuya_vacuum_stop(tuya_obj_t *o);
int tuya_vacuum_return_to_base(tuya_obj_t *o);
int tuya_lock_unlock(tuya_obj_t *o);
int tuya_lock_is_locked(tuya_obj_t *o);
int tuya_water_heater_on(tuya_obj_t *o);
int tuya_water_heater_off(tuya_obj_t *o);
int tuya_water_heater_set_temp(tuya_obj_t *o, double celsius);
double tuya_water_heater_get_temp(tuya_obj_t *o);
int tuya_valve_open(tuya_obj_t *o);
int tuya_valve_close(tuya_obj_t *o);
int tuya_siren_on(tuya_obj_t *o);
int tuya_siren_off(tuya_obj_t *o);
int tuya_siren_set_volume(tuya_obj_t *o, int pct);
int tuya_siren_set_tone(tuya_obj_t *o, const char *tone);


/* ------------------------------------------------------------------ */
/*  The Tuya cloud                                                    */
/* ------------------------------------------------------------------ */
typedef struct tuya_cloud tuya_cloud_t;

/*
 * A client of the Tuya cloud's OpenAPI (an IoT platform project's access id
 * and secret, as tinytuya.json holds them): signed calls, the token and its
 * renewal, a device's facts, the account's devices, a device's thing model;
 * and tuya_thing2dev, a thing model to the text of a .device file
 * (seatuya-device(5)), which tuya_model_load reads.  tuya_cloud(3) says it
 * all.  The library makes the requests and reads the replies; the bytes go
 * through a transport.  tuya_cloud_use_https sets the one in libseatuya_cloud
 * (TLS by libtls or OpenSSL); a C program may give its own
 * (seatuya_cloud.h).  REGION is a data centre ("us", "us-e", "eu", "eu-w",
 * "cn", "in", "sg") or a host name; KEY and SECRET may be NULL for a handle
 * that only runs tuya_thing2dev.  A string comes out through *out, always set
 * (to "" on a failure), and belongs to the handle until its next call that
 * gives a string; the code says why, and tuya_cloud_error gives the words.
 * tuya_cloud_device_info(c, id, "local_key") is a device's local key: a
 * secret.
 */
int tuya_cloud_new(const char *region, const char *key, const char *secret,
                   tuya_cloud_t **out);
void tuya_cloud_free(tuya_cloud_t *c);
int tuya_cloud_use_https(tuya_cloud_t *c);
int tuya_cloud_call(tuya_cloud_t *c, const char *method, const char *path,
                    const char *body, const char **out);
int tuya_cloud_device_info(tuya_cloud_t *c, const char *device_id,
                           const char *key, const char **out);
int tuya_cloud_devices(tuya_cloud_t *c, const char *device_id);
int tuya_cloud_device_at(tuya_cloud_t *c, int i, const char *key,
                         const char **out);
int tuya_cloud_thing_model(tuya_cloud_t *c, const char *device_id,
                           const char **out);
int tuya_thing2dev(tuya_cloud_t *c, const char *model_json,
                   const char *product_id, const char *product_name,
                   const char **out);
int tuya_cloud_error(tuya_cloud_t *c, const char **out);

enum tuya_report_state {
	TUYA_REPORT_UNASKED  = 0,
	TUYA_REPORT_DECLINED = 1,
	TUYA_REPORT_ACCEPTED = 2,
	TUYA_REPORT_SENT     = 3
};

/*
 * Reports of models seatuya does not know (tuya_report(3)).  A report is the
 * text of a .device made from a device's thing model, with seatuya's version
 * and the product's category: no device id, local key, address, account or
 * token, nor the name the user gave the device.  It is sent only after the
 * user's yes, given to tuya_report_answer, and only by tuya_report_send.
 * Every answer and every send is kept in an append-only journal,
 * $XDG_STATE_HOME/seatuya/report.journal (seatuya-report.journal(5)), so a
 * product is asked about once.  tuya_report_make makes the report of a
 * device's product and keeps it on the handle; tuya_report_install writes its
 * model where tuya_model_load finds it, and gives the file's path.
 * tuya_report_state is TUYA_REPORT_* for a product, or a negative code.
 * tuya_report_answer records the user's answer for the report last made (a
 * yes keeps the report to send); tuya_report_send sends a kept report by
 * HTTPS POST to tuya_report_url, which configure --with-report-url gives, or
 * tuya_report_set_url (https://HOST/PATH).
 */
int tuya_report_make(tuya_cloud_t *c, const char *device_id, const char **out);
int tuya_report_install(tuya_cloud_t *c, const char **out);
int tuya_report_state(tuya_cloud_t *c, const char *product_id);
int tuya_report_answer(tuya_cloud_t *c, int yes);
int tuya_report_send(tuya_cloud_t *c, const char *product_id);
int tuya_report_set_url(tuya_cloud_t *c, const char *url);
int tuya_report_url(tuya_cloud_t *c, const char **out);


#ifdef __cplusplus
}
#endif

#endif /* TUYA_H */
