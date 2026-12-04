/*
 * compat.c -- v1's calls (seatuya.h), over the C core (src/core).
 *
 * Until 2026-12-03 these calls were src/seatuya.cpp, C++ over tuyapp.  They
 * keep their names, arguments and meaning (POLICIES 3.9: kept until the
 * author retires them), and are now thin: the handle is the core's, and
 * each call is one or two of the core's.  Where v1 departed from what
 * devices do on the wire, the wire wins, and NEWS says what changed.
 *
 * Results: a call that returns a JSON string returns what the device
 * answered, decrypted, as v1 did, in a string the caller frees with
 * tuya_free_string(); NULL when the exchange failed; "" when the device
 * answered and its answer was empty (a heartbeat; a write that changed
 * nothing, which a device acknowledges and does not report).
 *
 * A call that takes a key (tuya_build_message, tuya_decode_message, the
 * negotiation) takes it to be the key on the handle: the core keeps one
 * key per handle, and refuses a different one (-1, NULL or false) rather
 * than use a key it was not given.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */

#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_core.h"   /* the core, and seatuya.h */
#include "seatuya_frame.h"
#include "device_link.h"
#include "vendor/jsmn.h"

#include <stdlib.h>
#include <string.h>

/* v1's buffer for a frame (tuya_build_message has no capacity argument) */
enum { V1_BUFSIZE = TUYA_RECOMMENDED_BUFSIZE };

/* tuyapp's minimum size for tuya_receive when none is given */
enum { V1_MINSIZE = 30 };

static char *dup_str(const char *s)
{
	size_t n;
	char *out;

	if (!s) return NULL;
	n = strlen(s);
	out = malloc(n + 1);
	if (out) memcpy(out, s, n + 1);
	return out;
}

/* KEY is the handle's key */
static int same_key(const tuya_device_t *d, const char *key)
{
	const char *k = tuya_local_key(d);
	return key && k && strcmp(key, k) == 0;
}

/* after an exchange that returned RC: the device's answer, for the caller
   to free; "" when it was empty; NULL when the exchange failed */
static char *answer(tuya_device_t *d, int rc)
{
	const char *j;

	if (rc != TUYA_OK) return NULL;
	j = tuya_status_json(d);
	return dup_str(j ? j : "");
}


/* ------------------------------------------------------------------ */
/*  Lifecycle                                                         */
/* ------------------------------------------------------------------ */

tuya_device_t *tuya_create(const char *device_id, const char *address,
                           const char *local_key, const char *version)
{
	tuya_device_t *d = tuya_alloc(version);

	if (!d) return NULL;
	tuya_set_credentials(d, device_id, local_key);
	if (!tuya_connect(d, address) || !tuya_negotiate_session(d, local_key)) {
		tuya_destroy(d);
		return NULL;
	}
	return d;
}

tuya_device_t *tuya_alloc(const char *version)
{
	enum tuya_protocol p;
	tuya_device_t *d;

	if (tuya_protocol_parse(version, &p) != TUYA_OK) return NULL;
	if (tuya_new(&d, p) != TUYA_OK) return NULL;
	return d;
}

void tuya_destroy(tuya_device_t *dev)
{
	tuya_free(dev);
}


/* ------------------------------------------------------------------ */
/*  Credentials                                                       */
/* ------------------------------------------------------------------ */

/* tuya_set_credentials is the core's (POLICIES 3.10: it returns int) */

const char *tuya_get_device_id(tuya_device_t *dev) { return tuya_device_id(dev); }
const char *tuya_get_local_key(tuya_device_t *dev) { return tuya_local_key(dev); }
const char *tuya_get_ip(tuya_device_t *dev)        { return tuya_host(dev); }


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

bool tuya_connect(tuya_device_t *dev, const char *hostname)
{
	return tuya_connect_tcp(dev, hostname, 0) == TUYA_OK;
}

bool tuya_reconnect(tuya_device_t *dev)
{
	if (!dev || !tuya_host(dev)) return false;
	if (tuya_fd(dev) >= 0) return true;
	return tuya_reconnect_rc(dev) == TUYA_OK;
}

/* tuya_disconnect is the core's */

bool tuya_is_connected(tuya_device_t *dev)
{
	return tuya_fd(dev) >= 0;
}

void tuya_set_retry_limit(tuya_device_t *dev, int limit)
{
	if (dev) tuya_set_retry(dev, limit, tuya_retry_delay(dev));
}

void tuya_set_retry_delay(tuya_device_t *dev, int delay_ms)
{
	if (dev) tuya_set_retry(dev, tuya_retry_limit(dev), delay_ms);
}

int tuya_get_retry_limit(tuya_device_t *dev)
{
	return dev ? tuya_retry_limit(dev) : 0;
}

int tuya_get_retry_delay(tuya_device_t *dev)
{
	return dev ? tuya_retry_delay(dev) : 0;
}


/* ------------------------------------------------------------------ */
/*  Session negotiation                                               */
/* ------------------------------------------------------------------ */

bool tuya_negotiate_session(tuya_device_t *dev, const char *local_key)
{
	if (!same_key(dev, local_key)) return false;
	return tuya_negotiate(dev) == TUYA_OK;
}

bool tuya_negotiate_session_start(tuya_device_t *dev, const char *local_key)
{
	if (!same_key(dev, local_key)) return false;
	return tuya_session_begin(dev) == TUYA_OK;
}

bool tuya_negotiate_session_finalize(tuya_device_t *dev, unsigned char *buf,
                                     int size, const char *local_key)
{
	if (!buf || !same_key(dev, local_key)) return false;
	return tuya_session_end(dev, buf, size) == TUYA_OK;
}


/* ------------------------------------------------------------------ */
/*  State                                                             */
/* ------------------------------------------------------------------ */

enum tuya_protocol tuya_get_protocol(tuya_device_t *dev)
{
	return tuya_protocol(dev);
}

enum tuya_session_state tuya_get_session_state(tuya_device_t *dev)
{
	return tuya_session(dev);
}

enum tuya_socket_state tuya_get_socket_state(tuya_device_t *dev)
{
	return tuya_socket(dev);
}

/* the core's code for the last call on the handle: 0, or a negative
   TUYA_ERR_* (tuyapp gave errno) */
int tuya_get_last_error(tuya_device_t *dev)
{
	return dev ? tuya_errno(dev) : -1;
}


/* ------------------------------------------------------------------ */
/*  Async mode                                                        */
/* ------------------------------------------------------------------ */

void tuya_set_async_mode(tuya_device_t *dev, bool async)
{
	if (dev) tuya_device_link(dev)->v1_async = async ? 1 : 0;
}

bool tuya_is_socket_readable(tuya_device_t *dev)
{
	return tuya_readable(dev) == 1;
}

bool tuya_is_socket_writable(tuya_device_t *dev)
{
	return tuya_writable(dev) == 1;
}

bool tuya_set_session_ready(tuya_device_t *dev)
{
	return tuya_sock_set_ready(dev) == 1;
}


/* ------------------------------------------------------------------ */
/*  Messages                                                          */
/* ------------------------------------------------------------------ */

int tuya_build_message(tuya_device_t *dev, unsigned char *buf,
                       enum tuya_command cmd, const char *payload,
                       const char *key)
{
	int n;

	if (!dev || !buf || !payload || !same_key(dev, key)) return -1;
	n = tuya_frame_build(dev, cmd, payload, buf, V1_BUFSIZE);
	return n < 0 ? -1 : n;
}

char *tuya_decode_message(tuya_device_t *dev, unsigned char *buf, int size,
                          const char *key)
{
	const char *j;

	if (!dev || !buf || !same_key(dev, key)) return NULL;
	if (tuya_frame_decode(dev, buf, size) != TUYA_OK) return NULL;
	j = tuya_status_json(dev);
	return j && *j ? dup_str(j) : NULL;
}

char *tuya_generate_payload(tuya_device_t *dev, enum tuya_command cmd,
                            const char *device_id, const char *datapoints)
{
	char buf[2048];
	int n;

	if (!dev || !device_id) return NULL;
	n = tuya_gen_payload(cmd, device_id,
	                     datapoints && *datapoints ? datapoints : NULL,
	                     buf, (int)sizeof buf);
	if (n <= 0) return NULL;
	return dup_str(buf);
}


/* ------------------------------------------------------------------ */
/*  Raw send and receive                                              */
/* ------------------------------------------------------------------ */

int tuya_send(tuya_device_t *dev, unsigned char *buf, int size)
{
	int n;

	if (!dev || !buf) return -1;
	n = tuya_send_raw(dev, buf, size);
	return n < 0 ? -1 : n;
}

/* one whole frame of at least MINSIZE bytes (30 when 0 is given); in
   async mode, -1 at once when nothing has come */
int tuya_receive(tuya_device_t *dev, unsigned char *buf, int maxsize,
                 int minsize)
{
	int n;

	if (!dev || !buf) return -1;
	if (tuya_device_link(dev)->v1_async && !tuya_readable(dev)) return -1;
	n = tuya_recv_frame(dev, buf, maxsize, minsize > 0 ? minsize : V1_MINSIZE);
	return n < 0 ? -1 : n;
}


/* ------------------------------------------------------------------ */
/*  Round trips                                                       */
/* ------------------------------------------------------------------ */

/*
 * NULL_DPS_JSON names the data points to ask for, as {"101":null,...}:
 * its keys become the core's poll set (tuya_set_poll_dps), which asks for
 * them in the same form.  NULL turns device22 off.
 */
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json)
{
	jsmn_parser p;
	jsmntok_t tok[130];
	uint16_t ids[64];
	int n, i, k = 0;

	if (!dev) return;
	if (!null_dps_json) {
		tuya_device22_enable(dev, 0);
		tuya_set_poll_dps(dev, NULL, 0);
		return;
	}
	jsmn_init(&p);
	n = jsmn_parse(&p, null_dps_json, strlen(null_dps_json), tok,
	               sizeof tok / sizeof *tok);
	if (n > 0 && tok[0].type == JSMN_OBJECT) {
		/* the keys of the top object: every other token, values flat */
		for (i = 1; i + 1 < n && k < (int)(sizeof ids / sizeof *ids); i += 2) {
			char num[8];
			int len = tok[i].end - tok[i].start;
			long v;
			char *end;

			if (tok[i].type != JSMN_STRING || len <= 0 || len >= (int)sizeof num)
				continue;
			memcpy(num, null_dps_json + tok[i].start, (size_t)len);
			num[len] = '\0';
			v = strtol(num, &end, 10);
			if (*end == '\0' && v > 0 && v <= 65535) ids[k++] = (uint16_t)v;
		}
	}
	if (k == 0) ids[k++] = 1;      /* v1 asked for {"1":null} then */
	tuya_set_poll_dps(dev, ids, k);
	tuya_device22_enable(dev, 1);
}

bool tuya_is_device22(const tuya_device_t *dev)
{
	return tuya_device22_enabled(dev) == 1;
}

/* a dp number v1 took as int, checked for the core's uint16_t */
static int dp_ok(int dp) { return dp >= 0 && dp <= 65535; }

char *tuya_set_value_bool(tuya_device_t *dev, int dp, bool value)
{
	if (!dev || !dp_ok(dp)) return NULL;
	return answer(dev, tuya_set_bool(dev, (uint16_t)dp, value ? 1 : 0));
}

char *tuya_set_value_int(tuya_device_t *dev, int dp, int value)
{
	if (!dev || !dp_ok(dp)) return NULL;
	return answer(dev, tuya_set_int(dev, (uint16_t)dp, (int32_t)value));
}

char *tuya_set_value_string(tuya_device_t *dev, int dp, const char *value)
{
	if (!dev || !dp_ok(dp) || !value) return NULL;
	return answer(dev, tuya_set_str(dev, (uint16_t)dp, value));
}

char *tuya_set_value_float(tuya_device_t *dev, int dp, double value)
{
	if (!dev || !dp_ok(dp)) return NULL;
	return answer(dev, tuya_set_double(dev, (uint16_t)dp, value));
}

char *tuya_turn_on(tuya_device_t *dev, int switch_dp)
{
	return tuya_set_value_bool(dev, switch_dp, true);
}

char *tuya_turn_off(tuya_device_t *dev, int switch_dp)
{
	return tuya_set_value_bool(dev, switch_dp, false);
}

char *tuya_status(tuya_device_t *dev)
{
	if (!dev) return NULL;
	return answer(dev, tuya_refresh(dev));
}

char *tuya_heartbeat(tuya_device_t *dev)
{
	if (!dev) return NULL;
	return answer(dev, tuya_ping(dev));
}


/* ------------------------------------------------------------------ */
/*  Memory                                                            */
/* ------------------------------------------------------------------ */

void tuya_free_string(char *str)
{
	free(str);
}
