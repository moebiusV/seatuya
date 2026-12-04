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
 * What the calls that came in with 0.2.0 return: TUYA_OK, or one of these,
 * all negative.  (v1's calls return bool, NULL or -1, and tuya_get_last_error
 * an errno value, as they always have.)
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
	TUYA_ERR_AGAIN    = -13
};

/*
 * The words for a status code, e.g. "timed out".  Static storage; never
 * NULL, "unknown error" for a value that is not one.
 */
const char *tuya_errstr(int err);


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
/*  Lifecycle                                                         */
/* ------------------------------------------------------------------ */

/*
 * Recommended buffer size for internal round-trip operations.
 * Used by high-level functions (set_value, status, etc.).
 */

/*
 * Create a device handle, store credentials, connect, and negotiate
 * session -- the full setup in one call.  Equivalent to tinytuya's
 * Device(dev_id, address, local_key, version) constructor.
 * Returns NULL on failure (invalid version, connection error, or
 * session negotiation failure).
 */
/* deprecated: use tuya_open */
tuya_device_t *tuya_create(const char *device_id, const char *address,
                           const char *local_key, const char *version);

/*
 * Allocate a device handle without connecting.
 * version: one of "3.1", "3.3", "3.4", "3.5"
 * Returns NULL on invalid version.
 * For incremental setup: call tuya_set_credentials() and
 * tuya_connect() separately.
 */
/* deprecated: use tuya_new */
tuya_device_t *tuya_alloc(const char *version);

/*
 * Destroy a device handle and free all resources.
 */
/* deprecated: use tuya_free */
void tuya_destroy(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Credentials                                                       */
/* ------------------------------------------------------------------ */

/*
 * Store device_id and local_key on the handle.
 * Call after create, before high-level operations.
 * Returns 0, or -1 when an argument is missing, the device id is 32
 * characters or more, or the key is not 16 characters.  It returned nothing
 * until the C core came in; callers that ignore the result may go on
 * doing so (POLICIES 3.10).
 */
int tuya_set_credentials(tuya_device_t *dev, const char *device_id,
                         const char *local_key);

/*
 * Credential getters (for FFI callers that need them).
 * Return internal pointers -- do not free.
 */
/* deprecated: use tuya_device_id */
const char *tuya_get_device_id(tuya_device_t *dev);
/* deprecated: use tuya_local_key */
const char *tuya_get_local_key(tuya_device_t *dev);
/* deprecated: use tuya_host */
const char *tuya_get_ip(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

/*
 * Connect to a Tuya device by hostname or IP address (port 6668).
 * Also stores the IP internally for reconnect.
 */
/* deprecated: use tuya_connect_port */
bool tuya_connect(tuya_device_t *dev, const char *hostname);

/*
 * Disconnect from the device.
 */
void tuya_disconnect(tuya_device_t *dev);

/*
 * Returns true if connected.
 */
/* deprecated: use tuya_fd, -1 when not connected */
bool tuya_is_connected(tuya_device_t *dev);

/*
 * Reconnect if connection dropped.
 * Re-negotiates session for protocol 3.4+.
 * Requires credentials and IP to have been set previously.
 */
/* deprecated: use tuya_reconnect_rc */
bool tuya_reconnect(tuya_device_t *dev);

/*
 * Connection retry settings for high-level round-trip operations.
 * On socket timeout or network error, round_trip disconnects and
 * retries up to retry_limit times with retry_delay_ms between
 * attempts (matching tinytuya's _send_receive behavior).
 *
 * Defaults: limit=5, delay=100ms.
 */
/* deprecated: use tuya_set_retry */
void tuya_set_retry_limit(tuya_device_t *dev, int limit);
/* deprecated: use tuya_set_retry */
void tuya_set_retry_delay(tuya_device_t *dev, int delay_ms);
/* deprecated: use tuya_retry_limit */
int tuya_get_retry_limit(tuya_device_t *dev);
/* deprecated: use tuya_retry_delay */
int tuya_get_retry_delay(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Session negotiation (required for protocol 3.4+)                  */
/* ------------------------------------------------------------------ */

/*
 * Perform full session negotiation (blocking).
 * For protocol 3.1/3.3 this is a no-op that returns success.
 */
/* deprecated: tuya_connect_port negotiates */
bool tuya_negotiate_session(tuya_device_t *dev, const char *local_key);

/*
 * Start session negotiation (async-friendly).
 */
/* deprecated: tuya_connect_port negotiates */
bool tuya_negotiate_session_start(tuya_device_t *dev, const char *local_key);

/*
 * Finalize session negotiation with device response data.
 * buf/size: the raw response received from the device.
 */
/* deprecated: tuya_connect_port negotiates */
bool tuya_negotiate_session_finalize(tuya_device_t *dev, unsigned char *buf,
                                     int size, const char *local_key);


/* ------------------------------------------------------------------ */
/*  State queries                                                     */
/* ------------------------------------------------------------------ */

/* deprecated: use tuya_protocol */
enum tuya_protocol tuya_get_protocol(tuya_device_t *dev);
/* deprecated: use tuya_session */
enum tuya_session_state tuya_get_session_state(tuya_device_t *dev);
/* deprecated: use tuya_socket */
enum tuya_socket_state tuya_get_socket_state(tuya_device_t *dev);
/* deprecated: use tuya_errno */
int tuya_get_last_error(tuya_device_t *dev);

/*
 * The status code (enum tuya_err) of the last call on the handle that
 * failed, or TUYA_OK when the last call succeeded.
 */
int tuya_errno(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Async mode                                                        */
/* ------------------------------------------------------------------ */

/*
 * Enable or disable asynchronous socket mode.
 * When enabled, receive() returns immediately if no data is available.
 */
/* deprecated: use tuya_set_nonblocking */
void tuya_set_async_mode(tuya_device_t *dev, bool async);

/*
 * Returns true if the socket has data available to read.
 */
/* deprecated: use tuya_readable */
bool tuya_is_socket_readable(tuya_device_t *dev);

/*
 * Returns true if the socket is ready for writing.
 */
/* deprecated: use tuya_writable */
bool tuya_is_socket_writable(tuya_device_t *dev);

/*
 * Mark the session as ready (call after connection + negotiation in
 * async mode for protocol 3.4+).
 */
/* deprecated: tuya_connect_port makes the session ready */
bool tuya_set_session_ready(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Message building and decoding                                     */
/* ------------------------------------------------------------------ */

/*
 * Build an encrypted Tuya protocol message.
 * buf:     output buffer (caller-allocated, recommend 1024+ bytes)
 * cmd:     Tuya command type
 * payload: JSON payload string
 * key:     device local key (encryption key)
 * Returns message size in bytes, or -1 on error.
 */
/* deprecated: use tuya_frame_build */
int tuya_build_message(tuya_device_t *dev, unsigned char *buf,
                       enum tuya_command cmd, const char *payload,
                       const char *key);

/*
 * Decode a received Tuya protocol message.
 * buf/size: raw received data
 * key:      device local key (encryption key)
 * Returns a newly allocated JSON string, or NULL on error.
 * Caller must free the result with tuya_free_string().
 */
/* deprecated: use tuya_frame_decode */
char *tuya_decode_message(tuya_device_t *dev, unsigned char *buf, int size,
                          const char *key);

/*
 * Generate a JSON payload for a command.
 * cmd:        Tuya command type
 * device_id:  device identifier
 * datapoints: JSON data points string (e.g. "{\"1\":true}")
 * Returns a newly allocated string, or NULL on error.
 * Caller must free the result with tuya_free_string().
 */
/* deprecated: use tuya_frame_build with a NULL payload */
char *tuya_generate_payload(tuya_device_t *dev, enum tuya_command cmd,
                            const char *device_id, const char *datapoints);


/* ------------------------------------------------------------------ */
/*  Raw send/receive                                                  */
/* ------------------------------------------------------------------ */

/*
 * Send raw bytes to the device.
 * Returns number of bytes sent, or -1 on error.
 */
/* deprecated: use tuya_send_raw */
int tuya_send(tuya_device_t *dev, unsigned char *buf, int size);

/*
 * Receive raw bytes from the device.
 * buf:     output buffer (caller-allocated)
 * maxsize: buffer capacity
 * minsize: minimum response size (use 0 for default of 30,
 *          ignored in async mode)
 * Returns number of bytes received, or -1 on error/no data.
 */
/* deprecated: use tuya_recv_frame */
int tuya_receive(tuya_device_t *dev, unsigned char *buf, int maxsize,
                 int minsize);


/* ------------------------------------------------------------------ */
/*  High-level round-trip operations                                  */
/* ------------------------------------------------------------------ */

/*
 * device22 mode.  Firmware found on many devices with 22-character
 * device ids reports protocol 3.3 but ignores DP_QUERY (10) and
 * CONTROL (7).  In device22 mode tuya_status() sends CONTROL_NEW
 * (13) with the null-valued DP map given here, and the tuya_set_*
 * family also uses CONTROL_NEW.  This is the same behavior tinytuya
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

/*
 * Set a single data point value.  Full round-trip: generate payload,
 * build message, send, receive, decode.
 * Returns a malloc'd JSON response string, or NULL on error.
 * Caller must free the result with tuya_free_string().
 * Requires credentials to have been set with tuya_set_credentials().
 */
/* deprecated: use tuya_set_bool */
char *tuya_set_value_bool(tuya_device_t *dev, int dp, bool value);
/* deprecated: use tuya_set_int */
char *tuya_set_value_int(tuya_device_t *dev, int dp, int value);
/* deprecated: use tuya_set_str */
char *tuya_set_value_string(tuya_device_t *dev, int dp, const char *value);
/* deprecated: use tuya_set_double */
char *tuya_set_value_float(tuya_device_t *dev, int dp, double value);

/*
 * Convenience wrappers (tinytuya equivalents).
 * Returns a malloc'd JSON response string, or NULL on error.
 * Caller must free the result with tuya_free_string().
 */
/* deprecated: use tuya_set_bool */
char *tuya_turn_on(tuya_device_t *dev, int switch_dp);
/* deprecated: use tuya_set_bool */
char *tuya_turn_off(tuya_device_t *dev, int switch_dp);
/* deprecated: use tuya_refresh and the tuya_dp_* accessors */
char *tuya_status(tuya_device_t *dev);
/* deprecated: use tuya_ping */
char *tuya_heartbeat(tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Memory management                                                 */
/* ------------------------------------------------------------------ */

/*
 * Free a string returned by tuya_decode_message(),
 * tuya_generate_payload(), or any high-level round-trip function.
 */
/* deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's */
void tuya_free_string(char *str);


/* ------------------------------------------------------------------ */
/*  Configuration files                                               */
/* ------------------------------------------------------------------ */

/*
 * The files a person writes: seatuya.conf (TOML, seatuya.conf(5)), the
 * devices' credentials, and tinytuya.json (JSON, tinytuya.json(5)), the
 * Tuya cloud credentials.  Their parsers are generated by hbnf from
 * grammars/seatuya.conf.hbnf and grammars/tinytuya.json.hbnf.
 *
 * A load always returns a handle (NULL only when memory runs out), to be
 * freed with tuya_conf_free().  tuya_conf_error() is NULL when the file
 * was read, else "FILE:LINE:COL: why" or "FILE: why".  tuya_conf_get()
 * gives the value of KEY in [TABLE] (TABLE NULL for tinytuya.json), or
 * NULL when it is not given or the file was not read; the string belongs
 * to the handle.
 */
typedef struct tuya_conf tuya_conf_t;

tuya_conf_t *tuya_conf_load(const char *path);
tuya_conf_t *tuya_conf_load_tinytuya(const char *path);
const char *tuya_conf_error(const tuya_conf_t *conf);
const char *tuya_conf_get(const tuya_conf_t *conf, const char *table,
                          const char *key);
void tuya_conf_free(tuya_conf_t *conf);


/* ------------------------------------------------------------------ */
/*  Constants                                                         */
/* ------------------------------------------------------------------ */

enum { TUYA_DEFAULT_PORT = 6668 };
enum { TUYA_RECOMMENDED_BUFSIZE = 1024 };
enum { TUYA_DEFAULT_RETRY_LIMIT = 5 };
enum { TUYA_DEFAULT_RETRY_DELAY_MS = 100 };


/* ------------------------------------------------------------------ */
/*  The 0.2.0 interface: rules                                        */
/* ------------------------------------------------------------------ */

/*
 * The calls below came in with 0.2.0, beside v1's (above), and follow
 * these rules.  A binding that obeys them needs no knowledge of any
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
 *    const char * (NUL-terminated UTF-8), the opaque tuya_device_t *,
 *    intptr_t for the socket, double for tuya_write_double and
 *    tuya_set_double alone, and unsigned char * for raw frames alone.
 *    No struct is passed or returned; no sizeof is needed.
 *
 * 3. Ownership never crosses.  Every const char * returned belongs to
 *    the handle (or is static), and nothing is the caller's to free.
 *    Copy a string that must outlive the next call on its handle: any
 *    call on a handle invalidates the strings it gave before, except
 *    the accessors, which only read: tuya_dp_count, tuya_dp_index,
 *    tuya_dp_id_at, tuya_dp_type_at, tuya_dp_int_at, tuya_dp_str_at,
 *    tuya_device_id, tuya_local_key, tuya_host, tuya_protocol,
 *    tuya_session, tuya_socket, tuya_fd, tuya_errno, tuya_status_json.
 *
 * 4. Accessors indexed by position are total on 0 <= i < count; out
 *    of range gives a documented zero value, not an error.
 *
 * 5. A handle is not thread-safe: one thread at a time on it.  Distinct
 *    handles are independent; the library keeps no global mutable
 *    state.
 */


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
 * The name of a protocol version, "3.3"; static, NULL for a value that is
 * not one.
 */
const char *tuya_protocol_name(enum tuya_protocol p);


/* ------------------------------------------------------------------ */
/*  Handles                                                           */
/* ------------------------------------------------------------------ */

/*
 * A new handle into *out, not connected, for protocol proto.  TUYA_OK,
 * or TUYA_ERR_INVAL / TUYA_ERR_NOMEM with *out NULL.  Free it with
 * tuya_free().
 */
int tuya_new(tuya_device_t **out, enum tuya_protocol proto);

/*
 * tuya_new, tuya_set_credentials and tuya_connect_port (the default port)
 * in one call.  On failure *out is NULL and nothing is left allocated.
 */
int tuya_open(tuya_device_t **out, const char *device_id, const char *host,
              const char *local_key, enum tuya_protocol proto);

/*
 * Disconnect if connected, then free the handle and every string it gave.
 * NULL is allowed.  (It is v1's tuya_destroy under the 0.2.0 name.)
 */
void tuya_free(tuya_device_t *dev);

/*
 * Change the protocol of a handle that is not connected: TUYA_OK, or
 * TUYA_ERR_STATE while connected.  With tuya_protocol_parse, a config
 * file's version string is applied in two calls.
 */
int tuya_set_protocol(tuya_device_t *dev, enum tuya_protocol proto);

/*
 * Accessors: the device id, the local key and the host, the handle's own
 * strings, or NULL when not set.
 */
const char *tuya_device_id(const tuya_device_t *dev);
const char *tuya_local_key(const tuya_device_t *dev);
const char *tuya_host(const tuya_device_t *dev);

/*
 * Accessors: the protocol, the state of the session and of the socket.
 */
enum tuya_protocol tuya_protocol(const tuya_device_t *dev);
enum tuya_session_state tuya_session(const tuya_device_t *dev);
enum tuya_socket_state tuya_socket(const tuya_device_t *dev);


/* ------------------------------------------------------------------ */
/*  Connection                                                        */
/* ------------------------------------------------------------------ */

/*
 * Resolve host, connect to port (TUYA_DEFAULT_PORT when 0) and, for 3.4
 * and 3.5, negotiate the session.  The host is kept for
 * tuya_reconnect_rc.  In non-blocking mode it may return TUYA_ERR_AGAIN:
 * wait until tuya_fd() is writable, then call tuya_connect_resume().
 */
int tuya_connect_port(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);

/*
 * Reconnect to the host kept by tuya_connect_port, negotiating again if
 * the protocol needs it: TUYA_OK, or TUYA_ERR_STATE when there is no host.
 * (v1's tuya_reconnect returns a bool.)
 */
int tuya_reconnect_rc(tuya_device_t *dev);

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
/*  Poll set (device22)                                               */
/* ------------------------------------------------------------------ */

/*
 * The data points a status query asks for under device22 firmware, which
 * has no "everything" query: n ids from dps, copied.  NULL and 0 clear
 * them.  Ignored by the other firmware.  (v1's tuya_set_device22 takes
 * them as JSON and switches device22 on; this takes them as ids, so no
 * binding has to write JSON.)
 */
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);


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
const char *tuya_dp_str_at(const tuya_device_t *dev, int i);

/*
 * The whole set as the device sent it, a JSON object, for a caller that
 * would rather use its own parser; nothing needs it.  The handle's; NULL
 * when there is no set.
 */
const char *tuya_status_json(const tuya_device_t *dev);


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
 * tuya_write_double writes a number with a fraction as v1's
 * tuya_set_value_float did ("%g", six significant digits, a point in every
 * locale), and refuses one that is not finite (TUYA_ERR_INVAL).
 */
int tuya_write_begin(tuya_device_t *dev);
int tuya_write_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_write_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_write_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_write_double(tuya_device_t *dev, uint16_t dp, double value);
int tuya_write_commit(tuya_device_t *dev);
void tuya_write_abort(tuya_device_t *dev);

/*
 * One data point: begin, write, commit.
 */
int tuya_set_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_set_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_set_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_set_double(tuya_device_t *dev, uint16_t dp, double value);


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
 * tuya_recv_raw first gives back what an exchange read beyond its frame.
 */
int tuya_send_raw(tuya_device_t *dev, const unsigned char *buf, int len);
int tuya_recv_raw(tuya_device_t *dev, unsigned char *buf, int cap);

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
 * wire (encrypted from 3.3 on).  The bytes of tuya_recv_raw are not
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
 * tuya_connect_port does in one call, a step at a time, so that a device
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


#ifdef __cplusplus
}
#endif

#endif /* TUYA_H */
