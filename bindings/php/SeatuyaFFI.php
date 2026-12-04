<?php

/*
 * SeatuyaFFI.php -- the raw layer of seatuya's PHP binding: SeatuyaFFI.
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * Every call of libseatuya (seatuya(3)) through PHP's FFI extension, under
 * its C name, as a static method of SeatuyaFFI; SeatuyaFFI::ffi() is the
 * FFI object itself.  The arguments are the C call's, except: an out
 * argument is not passed but returned; bytes are passed as one string
 * (their length goes with them); a buffer the call fills is given by its
 * size (default 4096) and returned as a string; an array is passed as one
 * array.  A call with outputs returns [result, output, ...], or the output
 * alone when it returns nothing.  A string the caller must free is copied
 * and freed here.  Each enum is also a backed enum, SeatuyaFFI\Protocol.
 * The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer is
 * Device.php.
 */

declare(strict_types=1);

namespace {

final class SeatuyaFFI
{
    private static ?\FFI $ffi = null;

    /** the callbacks set, kept alive while they are */
    private static array $callbacks = [];

    // enum tuya_err
    public const TUYA_OK = 0;
    public const TUYA_ERR_INVAL = -1;
    public const TUYA_ERR_NOMEM = -2;
    public const TUYA_ERR_STATE = -3;
    public const TUYA_ERR_RESOLVE = -4;
    public const TUYA_ERR_CONNECT = -5;
    public const TUYA_ERR_TIMEOUT = -6;
    public const TUYA_ERR_IO = -7;
    public const TUYA_ERR_PROTOCOL = -8;
    public const TUYA_ERR_CRYPTO = -9;
    public const TUYA_ERR_SESSION = -10;
    public const TUYA_ERR_DEVICE = -11;
    public const TUYA_ERR_NOSPACE = -12;
    public const TUYA_ERR_AGAIN = -13;

    // enum tuya_command
    public const TUYA_CMD_UDP = 0;
    public const TUYA_CMD_AP_CONFIG = 1;
    public const TUYA_CMD_ACTIVE = 2;
    public const TUYA_CMD_BIND = 3;
    public const TUYA_CMD_RENAME_GW = 4;
    public const TUYA_CMD_RENAME_DEVICE = 5;
    public const TUYA_CMD_UNBIND = 6;
    public const TUYA_CMD_CONTROL = 7;
    public const TUYA_CMD_STATUS = 8;
    public const TUYA_CMD_HEART_BEAT = 9;
    public const TUYA_CMD_DP_QUERY = 10;
    public const TUYA_CMD_QUERY_WIFI = 11;
    public const TUYA_CMD_TOKEN_BIND = 12;
    public const TUYA_CMD_CONTROL_NEW = 13;
    public const TUYA_CMD_ENABLE_WIFI = 14;
    public const TUYA_CMD_DP_QUERY_NEW = 16;
    public const TUYA_CMD_SCENE_EXECUTE = 17;
    public const TUYA_CMD_UPDATEDPS = 18;
    public const TUYA_CMD_UDP_NEW = 19;
    public const TUYA_CMD_AP_CONFIG_NEW = 20;
    public const TUYA_CMD_GET_LOCAL_TIME = 28;
    public const TUYA_CMD_WEATHER_OPEN = 32;
    public const TUYA_CMD_WEATHER_DATA = 33;
    public const TUYA_CMD_STATE_UPLOAD_SYN = 34;
    public const TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
    public const TUYA_CMD_HEART_BEAT_STOP = 37;
    public const TUYA_CMD_STREAM_TRANS = 38;
    public const TUYA_CMD_GET_WIFI_STATUS = 43;
    public const TUYA_CMD_WIFI_CONNECT_TEST = 44;
    public const TUYA_CMD_GET_MAC = 45;
    public const TUYA_CMD_GET_IR_STATUS = 46;
    public const TUYA_CMD_IR_TX_RX_TEST = 47;
    public const TUYA_CMD_LAN_GW_ACTIVE = 240;
    public const TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
    public const TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
    public const TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
    public const TUYA_CMD_LAN_SCENE = 244;
    public const TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
    public const TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
    public const TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
    public const TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
    public const TUYA_CMD_LAN_REMOVE_GW = 249;
    public const TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
    public const TUYA_CMD_LAN_GW_UPDATE = 251;
    public const TUYA_CMD_LAN_SET_GW_CHANNEL = 252;

    // enum tuya_protocol
    public const TUYA_PROTO_V31 = 0;
    public const TUYA_PROTO_V33 = 1;
    public const TUYA_PROTO_V34 = 2;
    public const TUYA_PROTO_V35 = 3;

    // enum tuya_session_state
    public const TUYA_SESSION_INVALID = 0;
    public const TUYA_SESSION_STARTING = 1;
    public const TUYA_SESSION_FINALIZING = 2;
    public const TUYA_SESSION_ESTABLISHED = 3;

    // enum tuya_socket_state
    public const TUYA_SOCK_NO_SUCH_HOST = 0;
    public const TUYA_SOCK_NO_SOCK_AVAIL = 1;
    public const TUYA_SOCK_FAILED = 2;
    public const TUYA_SOCK_DISCONNECTED = 3;
    public const TUYA_SOCK_CONNECTING = 4;
    public const TUYA_SOCK_CONNECTED = 5;
    public const TUYA_SOCK_READY = 6;
    public const TUYA_SOCK_RECEIVING = 7;

    public const TUYA_DEFAULT_PORT = 6668;

    public const TUYA_RECOMMENDED_BUFSIZE = 1024;

    public const TUYA_DEFAULT_RETRY_LIMIT = 5;

    public const TUYA_DEFAULT_RETRY_DELAY_MS = 100;

    public const TUYA_DEFAULT_TIMEOUT_MS = 1000;

    // enum tuya_value_type
    public const TUYA_VAL_NONE = 0;
    public const TUYA_VAL_BOOL = 1;
    public const TUYA_VAL_INT = 2;
    public const TUYA_VAL_STR = 3;
    public const TUYA_VAL_JSON = 4;
    public const TUYA_VAL_NUMBER = 5;

    public const TUYA_MAX_FRAME = 4096;

    /** the C declarations FFI::cdef() reads */
    private const CDEF = <<<'C'
const char *tuya_version(void);
int tuya_abi_version(void);
const char *tuya_errstr(int err);
typedef struct tuya_device tuya_device_t;
tuya_device_t *tuya_create(const char *device_id, const char *address, const char *local_key, const char *version);
tuya_device_t *tuya_alloc(const char *version);
void tuya_destroy(tuya_device_t *dev);
int tuya_set_credentials(tuya_device_t *dev, const char *device_id, const char *local_key);
const char *tuya_get_device_id(tuya_device_t *dev);
const char *tuya_get_local_key(tuya_device_t *dev);
const char *tuya_get_ip(tuya_device_t *dev);
bool tuya_connect(tuya_device_t *dev, const char *hostname);
void tuya_disconnect(tuya_device_t *dev);
bool tuya_is_connected(tuya_device_t *dev);
bool tuya_reconnect(tuya_device_t *dev);
void tuya_set_retry_limit(tuya_device_t *dev, int limit);
void tuya_set_retry_delay(tuya_device_t *dev, int delay_ms);
int tuya_get_retry_limit(tuya_device_t *dev);
int tuya_get_retry_delay(tuya_device_t *dev);
bool tuya_negotiate_session(tuya_device_t *dev, const char *local_key);
bool tuya_negotiate_session_start(tuya_device_t *dev, const char *local_key);
bool tuya_negotiate_session_finalize(tuya_device_t *dev, unsigned char *buf, int size, const char *local_key);
int tuya_get_protocol(tuya_device_t *dev);
int tuya_get_session_state(tuya_device_t *dev);
int tuya_get_socket_state(tuya_device_t *dev);
int tuya_get_last_error(tuya_device_t *dev);
int tuya_errno(const tuya_device_t *dev);
void tuya_set_async_mode(tuya_device_t *dev, bool async);
bool tuya_is_socket_readable(tuya_device_t *dev);
bool tuya_is_socket_writable(tuya_device_t *dev);
bool tuya_set_session_ready(tuya_device_t *dev);
int tuya_build_message(tuya_device_t *dev, unsigned char *buf, int cmd, const char *payload, const char *key);
void *tuya_decode_message(tuya_device_t *dev, unsigned char *buf, int size, const char *key);
void *tuya_generate_payload(tuya_device_t *dev, int cmd, const char *device_id, const char *datapoints);
int tuya_send(tuya_device_t *dev, unsigned char *buf, int size);
int tuya_receive(tuya_device_t *dev, unsigned char *buf, int maxsize, int minsize);
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json);
bool tuya_is_device22(const tuya_device_t *dev);
void *tuya_set_value_bool(tuya_device_t *dev, int dp, bool value);
void *tuya_set_value_int(tuya_device_t *dev, int dp, int value);
void *tuya_set_value_string(tuya_device_t *dev, int dp, const char *value);
void *tuya_set_value_float(tuya_device_t *dev, int dp, double value);
void *tuya_turn_on(tuya_device_t *dev, int switch_dp);
void *tuya_turn_off(tuya_device_t *dev, int switch_dp);
void *tuya_status(tuya_device_t *dev);
void *tuya_heartbeat(tuya_device_t *dev);
void tuya_free_string(char *str);
typedef struct tuya_conf tuya_conf_t;
tuya_conf_t *tuya_conf_load(const char *path);
tuya_conf_t *tuya_conf_load_tinytuya(const char *path);
const char *tuya_conf_error(const tuya_conf_t *conf);
const char *tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key);
void tuya_conf_free(tuya_conf_t *conf);
int tuya_protocol_parse(const char *s, int *out);
const char *tuya_protocol_name(int p);
int tuya_new(tuya_device_t **out, int proto);
int tuya_open(tuya_device_t **out, const char *device_id, const char *host, const char *local_key, int proto);
void tuya_free(tuya_device_t *dev);
int tuya_set_protocol(tuya_device_t *dev, int proto);
const char *tuya_device_id(const tuya_device_t *dev);
const char *tuya_local_key(const tuya_device_t *dev);
const char *tuya_host(const tuya_device_t *dev);
int tuya_protocol(const tuya_device_t *dev);
int tuya_session(const tuya_device_t *dev);
int tuya_socket(const tuya_device_t *dev);
int tuya_connect_port(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);
int tuya_reconnect_rc(tuya_device_t *dev);
intptr_t tuya_fd(const tuya_device_t *dev);
int tuya_set_timeout(tuya_device_t *dev, int ms);
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);
int tuya_set_nonblocking(tuya_device_t *dev, int enable);
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);
int tuya_refresh(tuya_device_t *dev);
int tuya_ping(tuya_device_t *dev);
int tuya_dp_count(const tuya_device_t *dev);
int tuya_dp_index(const tuya_device_t *dev, uint16_t dp);
uint16_t tuya_dp_id_at(const tuya_device_t *dev, int i);
int tuya_dp_type_at(const tuya_device_t *dev, int i);
int32_t tuya_dp_int_at(const tuya_device_t *dev, int i);
const char *tuya_dp_str_at(const tuya_device_t *dev, int i);
const char *tuya_status_json(const tuya_device_t *dev);
int tuya_write_begin(tuya_device_t *dev);
int tuya_write_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_write_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_write_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_write_double(tuya_device_t *dev, uint16_t dp, double value);
int tuya_write_commit(tuya_device_t *dev);
void tuya_write_abort(tuya_device_t *dev);
int tuya_set_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_set_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_set_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_set_double(tuya_device_t *dev, uint16_t dp, double value);
int tuya_frame_build(tuya_device_t *dev, int cmd, const char *payload, unsigned char *out, int cap);
int tuya_frame_decode(tuya_device_t *dev, const unsigned char *in, int len);
int tuya_send_raw(tuya_device_t *dev, const unsigned char *buf, int len);
int tuya_recv_raw(tuya_device_t *dev, unsigned char *buf, int cap);
int tuya_recv_frame(tuya_device_t *dev, unsigned char *buf, int cap, int minsize);
int tuya_readable(const tuya_device_t *dev);
int tuya_writable(const tuya_device_t *dev);
typedef void (*tuya_trace_fn)(void *ctx, int tx, const unsigned char *buf, int len);
void tuya_set_trace(tuya_device_t *dev, tuya_trace_fn cb, void *ctx);
int tuya_connect_tcp(tuya_device_t *dev, const char *host, int port);
int tuya_session_begin(tuya_device_t *dev);
int tuya_session_end(tuya_device_t *dev, const unsigned char *in, int len);
C;

    /** the FFI object, made on first use */
    public static function ffi(): \FFI
    {
        if (self::$ffi === null) {
            $lib = getenv('SEATUYA_LIB') ?: match (PHP_OS_FAMILY) {
                'Darwin' => 'libseatuya.dylib',
                'Windows' => 'seatuya.dll',
                default => 'libseatuya.so.0',
            };
            self::$ffi = \FFI::cdef(self::CDEF, $lib);
        }
        return self::$ffi;
    }

    /** a string the caller frees: copied, then freed */
    private static function take(?\FFI\CData $p): ?string
    {
        if ($p === null || \FFI::isNull($p)) {
            return null;
        }
        $s = \FFI::string(self::ffi()->cast('char *', $p));
        self::ffi()->tuya_free_string(self::ffi()->cast('char *', $p));
        return $s;
    }

    /** a handle's address, for the table of callbacks */
    public static function address(\FFI\CData $h): int
    {
        return self::ffi()->cast('intptr_t', $h)->cdata;
    }

    /** a PHP callable as a tuya_trace_fn (null: NULL); bytes come as a string */
    private static function _tuya_trace_fn(?callable $fn): ?\Closure
    {
        if ($fn === null) {
            return null;
        }
        return static function ($ctx, $tx, $buf, $len) use ($fn): void {
            $fn($ctx, $tx, \FFI::string($buf, $len));
        };
    }

    // ---- Version ----

    /**
     * the library's version, "0.2.0"
     */
    public static function tuya_version(): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_version();
        return $r;
    }

    /**
     * the ABI generation, raised only when a symbol changes meaning or goes
     */
    public static function tuya_abi_version(): int
    {
        $f = self::ffi();
        $r = $f->tuya_abi_version();
        return $r;
    }

    // ---- Status codes ----

    /**
     * the words for a status code
     */
    public static function tuya_errstr(int $err): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_errstr($err);
        return $r;
    }

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Lifecycle ----

    /**
     * a handle for a device, connected and its session negotiated
     *
     * @deprecated use tuya_open
     */
    public static function tuya_create(?string $device_id, ?string $address, ?string $local_key, ?string $version): ?\FFI\CData
    {
        $f = self::ffi();
        $r = $f->tuya_create($device_id, $address, $local_key, $version);
        $r = \FFI::isNull($r) ? null : $r;
        return $r;
    }

    /**
     * a handle for a device that speaks VERSION, not connected
     *
     * @deprecated use tuya_new
     */
    public static function tuya_alloc(?string $version): ?\FFI\CData
    {
        $f = self::ffi();
        $r = $f->tuya_alloc($version);
        $r = \FFI::isNull($r) ? null : $r;
        return $r;
    }

    /**
     * disconnect and free the handle
     *
     * @deprecated use tuya_free
     */
    public static function tuya_destroy(\FFI\CData $dev): void
    {
        $f = self::ffi();
        $f->tuya_destroy($dev);
    }

    // ---- Credentials ----

    /**
     * set the device id and local key
     */
    public static function tuya_set_credentials(\FFI\CData $dev, ?string $device_id, ?string $local_key): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_credentials($dev, $device_id, $local_key);
        return $r;
    }

    /**
     * the device id set
     *
     * @deprecated use tuya_device_id
     */
    public static function tuya_get_device_id(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_get_device_id($dev);
        return $r;
    }

    /**
     * the local key set
     *
     * @deprecated use tuya_local_key
     */
    public static function tuya_get_local_key(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_get_local_key($dev);
        return $r;
    }

    /**
     * the address connected to
     *
     * @deprecated use tuya_host
     */
    public static function tuya_get_ip(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_get_ip($dev);
        return $r;
    }

    // ---- Connection ----

    /**
     * connect to the device at HOSTNAME, port 6668
     *
     * @deprecated use tuya_connect_port
     */
    public static function tuya_connect(\FFI\CData $dev, ?string $hostname): bool
    {
        $f = self::ffi();
        $r = $f->tuya_connect($dev, $hostname);
        return $r;
    }

    /**
     * close the connection
     */
    public static function tuya_disconnect(\FFI\CData $dev): void
    {
        $f = self::ffi();
        $f->tuya_disconnect($dev);
    }

    /**
     * whether it is connected
     *
     * @deprecated use tuya_fd, -1 when not connected
     */
    public static function tuya_is_connected(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_is_connected($dev);
        return $r;
    }

    /**
     * connect again, and negotiate the session again in 3.4 and 3.5
     *
     * @deprecated use tuya_reconnect_rc
     */
    public static function tuya_reconnect(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_reconnect($dev);
        return $r;
    }

    /**
     * how many times a round trip retries
     *
     * @deprecated use tuya_set_retry
     */
    public static function tuya_set_retry_limit(\FFI\CData $dev, int $limit): void
    {
        $f = self::ffi();
        $f->tuya_set_retry_limit($dev, $limit);
    }

    /**
     * the milliseconds between retries
     *
     * @deprecated use tuya_set_retry
     */
    public static function tuya_set_retry_delay(\FFI\CData $dev, int $delay_ms): void
    {
        $f = self::ffi();
        $f->tuya_set_retry_delay($dev, $delay_ms);
    }

    /**
     * how many times a round trip retries
     *
     * @deprecated use tuya_retry_limit
     */
    public static function tuya_get_retry_limit(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_retry_limit($dev);
        return $r;
    }

    /**
     * the milliseconds between retries
     *
     * @deprecated use tuya_retry_delay
     */
    public static function tuya_get_retry_delay(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_retry_delay($dev);
        return $r;
    }

    // ---- Session negotiation (required for protocol 3.4+) ----

    /**
     * negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
     *
     * @deprecated tuya_connect_port negotiates
     */
    public static function tuya_negotiate_session(\FFI\CData $dev, ?string $local_key): bool
    {
        $f = self::ffi();
        $r = $f->tuya_negotiate_session($dev, $local_key);
        return $r;
    }

    /**
     * send the first message of the negotiation
     *
     * @deprecated tuya_connect_port negotiates
     */
    public static function tuya_negotiate_session_start(\FFI\CData $dev, ?string $local_key): bool
    {
        $f = self::ffi();
        $r = $f->tuya_negotiate_session_start($dev, $local_key);
        return $r;
    }

    /**
     * finish the negotiation with the device's answer
     *
     * @deprecated tuya_connect_port negotiates
     */
    public static function tuya_negotiate_session_finalize(\FFI\CData $dev, string $buf, ?string $local_key): bool
    {
        $f = self::ffi();
        $_buf_len = strlen($buf);
        $_buf = $f->new('unsigned char[' . max($_buf_len, 1) . ']');
        \FFI::memcpy($_buf, $buf, $_buf_len);
        $r = $f->tuya_negotiate_session_finalize($dev, $_buf, $_buf_len, $local_key);
        return $r;
    }

    // ---- State queries ----

    /**
     * the protocol version
     *
     * @deprecated use tuya_protocol
     */
    public static function tuya_get_protocol(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_protocol($dev);
        return $r;
    }

    /**
     * the state of the session
     *
     * @deprecated use tuya_session
     */
    public static function tuya_get_session_state(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_session_state($dev);
        return $r;
    }

    /**
     * the state of the connection
     *
     * @deprecated use tuya_socket
     */
    public static function tuya_get_socket_state(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_socket_state($dev);
        return $r;
    }

    /**
     * the last error of the connection, an errno value
     *
     * @deprecated use tuya_errno
     */
    public static function tuya_get_last_error(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_get_last_error($dev);
        return $r;
    }

    /**
     * the status code of the handle's last failing call, TUYA_OK when it succeeded
     */
    public static function tuya_errno(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_errno($dev);
        return $r;
    }

    // ---- Async mode ----

    /**
     * make receives return at once when nothing is waiting
     *
     * @deprecated use tuya_set_nonblocking
     */
    public static function tuya_set_async_mode(\FFI\CData $dev, bool $async): void
    {
        $f = self::ffi();
        $f->tuya_set_async_mode($dev, $async);
    }

    /**
     * whether something is waiting to be read
     *
     * @deprecated use tuya_readable
     */
    public static function tuya_is_socket_readable(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_is_socket_readable($dev);
        return $r;
    }

    /**
     * whether the connection can be written
     *
     * @deprecated use tuya_writable
     */
    public static function tuya_is_socket_writable(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_is_socket_writable($dev);
        return $r;
    }

    /**
     * mark the session ready (async use, 3.4 and 3.5)
     *
     * @deprecated tuya_connect_port makes the session ready
     */
    public static function tuya_set_session_ready(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_set_session_ready($dev);
        return $r;
    }

    // ---- Message building and decoding ----

    /**
     * a frame for CMD carrying PAYLOAD, into BUF
     *
     * @deprecated use tuya_frame_build
     */
    public static function tuya_build_message(\FFI\CData $dev, int $cmd, ?string $payload, ?string $key): array
    {
        $f = self::ffi();
        $_buf_size = 1024;
        $_buf = $f->new("unsigned char[$_buf_size]");
        $r = $f->tuya_build_message($dev, $_buf, $cmd, $payload, $key);
        return [$r, ($r > 0 ? \FFI::string($_buf, $r) : '')];
    }

    /**
     * the payload of the frames in BUF
     *
     * @deprecated use tuya_frame_decode
     */
    public static function tuya_decode_message(\FFI\CData $dev, string $buf, ?string $key): ?string
    {
        $f = self::ffi();
        $_buf_len = strlen($buf);
        $_buf = $f->new('unsigned char[' . max($_buf_len, 1) . ']');
        \FFI::memcpy($_buf, $buf, $_buf_len);
        $r = $f->tuya_decode_message($dev, $_buf, $_buf_len, $key);
        $r = self::take($r);
        return $r;
    }

    /**
     * the JSON payload of CMD for a device
     *
     * @deprecated use tuya_frame_build with a NULL payload
     */
    public static function tuya_generate_payload(\FFI\CData $dev, int $cmd, ?string $device_id, ?string $datapoints): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_generate_payload($dev, $cmd, $device_id, $datapoints);
        $r = self::take($r);
        return $r;
    }

    // ---- Raw send/receive ----

    /**
     * send bytes as they are
     *
     * @deprecated use tuya_send_raw
     */
    public static function tuya_send(\FFI\CData $dev, string $buf): int
    {
        $f = self::ffi();
        $_buf_len = strlen($buf);
        $_buf = $f->new('unsigned char[' . max($_buf_len, 1) . ']');
        \FFI::memcpy($_buf, $buf, $_buf_len);
        $r = $f->tuya_send($dev, $_buf, $_buf_len);
        return $r;
    }

    /**
     * receive bytes as they come
     *
     * @deprecated use tuya_recv_frame
     */
    public static function tuya_receive(\FFI\CData $dev, int $maxsize, int $minsize): array
    {
        $f = self::ffi();
        $_buf_size = max($maxsize, 1);
        $_buf = $f->new("unsigned char[$_buf_size]");
        $r = $f->tuya_receive($dev, $_buf, $_buf_size, $minsize);
        return [$r, ($r > 0 ? \FFI::string($_buf, $r) : '')];
    }

    // ---- High-level round-trip operations ----

    /**
     * poll the data points named (device22 mode), or stop with NULL
     */
    public static function tuya_set_device22(\FFI\CData $dev, ?string $null_dps_json): void
    {
        $f = self::ffi();
        $f->tuya_set_device22($dev, $null_dps_json);
    }

    /**
     * whether device22 mode is on
     */
    public static function tuya_is_device22(\FFI\CData $dev): bool
    {
        $f = self::ffi();
        $r = $f->tuya_is_device22($dev);
        return $r;
    }

    /**
     * set data point DP to a boolean
     *
     * @deprecated use tuya_set_bool
     */
    public static function tuya_set_value_bool(\FFI\CData $dev, int $dp, bool $value): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_set_value_bool($dev, $dp, $value);
        $r = self::take($r);
        return $r;
    }

    /**
     * set data point DP to an integer
     *
     * @deprecated use tuya_set_int
     */
    public static function tuya_set_value_int(\FFI\CData $dev, int $dp, int $value): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_set_value_int($dev, $dp, $value);
        $r = self::take($r);
        return $r;
    }

    /**
     * set data point DP to a string
     *
     * @deprecated use tuya_set_str
     */
    public static function tuya_set_value_string(\FFI\CData $dev, int $dp, ?string $value): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_set_value_string($dev, $dp, $value);
        $r = self::take($r);
        return $r;
    }

    /**
     * set data point DP to a number
     *
     * @deprecated use tuya_set_double
     */
    public static function tuya_set_value_float(\FFI\CData $dev, int $dp, float $value): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_set_value_float($dev, $dp, $value);
        $r = self::take($r);
        return $r;
    }

    /**
     * set the switch data point to true
     *
     * @deprecated use tuya_set_bool
     */
    public static function tuya_turn_on(\FFI\CData $dev, int $switch_dp): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_turn_on($dev, $switch_dp);
        $r = self::take($r);
        return $r;
    }

    /**
     * set the switch data point to false
     *
     * @deprecated use tuya_set_bool
     */
    public static function tuya_turn_off(\FFI\CData $dev, int $switch_dp): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_turn_off($dev, $switch_dp);
        $r = self::take($r);
        return $r;
    }

    /**
     * the device's data points
     *
     * @deprecated use tuya_refresh and the tuya_dp_* accessors
     */
    public static function tuya_status(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_status($dev);
        $r = self::take($r);
        return $r;
    }

    /**
     * send a heartbeat
     *
     * @deprecated use tuya_ping
     */
    public static function tuya_heartbeat(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_heartbeat($dev);
        $r = self::take($r);
        return $r;
    }

    // ---- Memory management ----

    /**
     * free a string the library returned to the caller
     *
     * @deprecated only for v1's strings; the 0.2.0 calls' strings are the handle's
     */
    public static function tuya_free_string(?string $str): void
    {
        $f = self::ffi();
        $f->tuya_free_string($str);
    }

    // ---- Configuration files ----

    /**
     * read seatuya.conf at PATH
     */
    public static function tuya_conf_load(?string $path): ?\FFI\CData
    {
        $f = self::ffi();
        $r = $f->tuya_conf_load($path);
        $r = \FFI::isNull($r) ? null : $r;
        return $r;
    }

    /**
     * read tinytuya.json at PATH
     */
    public static function tuya_conf_load_tinytuya(?string $path): ?\FFI\CData
    {
        $f = self::ffi();
        $r = $f->tuya_conf_load_tinytuya($path);
        $r = \FFI::isNull($r) ? null : $r;
        return $r;
    }

    /**
     * why the file was not read, or NULL
     */
    public static function tuya_conf_error(\FFI\CData $conf): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_conf_error($conf);
        return $r;
    }

    /**
     * the value of KEY in [TABLE]
     */
    public static function tuya_conf_get(\FFI\CData $conf, ?string $table, ?string $key): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_conf_get($conf, $table, $key);
        return $r;
    }

    /**
     * free the handle
     */
    public static function tuya_conf_free(\FFI\CData $conf): void
    {
        $f = self::ffi();
        $f->tuya_conf_free($conf);
    }

    // ---- Constants ----

    // ---- The 0.2.0 interface: rules ----

    // ---- Protocol names ----

    /**
     * a protocol version from its name, "3.1" to "3.5"
     */
    public static function tuya_protocol_parse(?string $s): array
    {
        $f = self::ffi();
        $_out = $f->new('int');
        $r = $f->tuya_protocol_parse($s, \FFI::addr($_out));
        return [$r, $_out->cdata];
    }

    /**
     * the name of a protocol version, "3.3"
     */
    public static function tuya_protocol_name(int $p): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_protocol_name($p);
        return $r;
    }

    // ---- Handles ----

    /**
     * a new handle, not connected, into *out
     */
    public static function tuya_new(int $proto): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_device_t *');
        $r = $f->tuya_new(\FFI::addr($_out), $proto);
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a new handle into *out, its credentials set, connected and negotiated
     */
    public static function tuya_open(?string $device_id, ?string $host, ?string $local_key, int $proto): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_device_t *');
        $r = $f->tuya_open(\FFI::addr($_out), $device_id, $host, $local_key, $proto);
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * disconnect and free a handle
     */
    public static function tuya_free(\FFI\CData $dev): void
    {
        $f = self::ffi();
        $f->tuya_free($dev);
    }

    /**
     * change the protocol of a handle that is not connected
     */
    public static function tuya_set_protocol(\FFI\CData $dev, int $proto): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_protocol($dev, $proto);
        return $r;
    }

    /**
     * the device id
     */
    public static function tuya_device_id(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_device_id($dev);
        return $r;
    }

    /**
     * the local key
     */
    public static function tuya_local_key(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_local_key($dev);
        return $r;
    }

    /**
     * the host it connects to
     */
    public static function tuya_host(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_host($dev);
        return $r;
    }

    /**
     * the protocol version
     */
    public static function tuya_protocol(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_protocol($dev);
        return $r;
    }

    /**
     * the state of the session
     */
    public static function tuya_session(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_session($dev);
        return $r;
    }

    /**
     * the state of the socket
     */
    public static function tuya_socket(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_socket($dev);
        return $r;
    }

    // ---- Connection ----

    /**
     * connect to a host and port and negotiate the session
     */
    public static function tuya_connect_port(\FFI\CData $dev, ?string $host, int $port): int
    {
        $f = self::ffi();
        $r = $f->tuya_connect_port($dev, $host, $port);
        return $r;
    }

    /**
     * carry on a non-blocking connect
     */
    public static function tuya_connect_resume(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_connect_resume($dev);
        return $r;
    }

    /**
     * reconnect to the same host, with a status code
     */
    public static function tuya_reconnect_rc(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_reconnect_rc($dev);
        return $r;
    }

    /**
     * the socket, for an event loop; -1 when not connected
     */
    public static function tuya_fd(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_fd($dev);
        return $r;
    }

    // ---- Timing and retry ----

    /**
     * the deadline of a round trip, in milliseconds
     */
    public static function tuya_set_timeout(\FFI\CData $dev, int $ms): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_timeout($dev, $ms);
        return $r;
    }

    /**
     * how often, and how far apart, a failed exchange is retried
     */
    public static function tuya_set_retry(\FFI\CData $dev, int $limit, int $delay_ms): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_retry($dev, $limit, $delay_ms);
        return $r;
    }

    /**
     * the deadline of a round trip, in milliseconds
     */
    public static function tuya_timeout(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_timeout($dev);
        return $r;
    }

    /**
     * how often a failed exchange is retried
     */
    public static function tuya_retry_limit(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_retry_limit($dev);
        return $r;
    }

    /**
     * the milliseconds between retries
     */
    public static function tuya_retry_delay(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_retry_delay($dev);
        return $r;
    }

    /**
     * non-blocking mode on (1) or off (0)
     */
    public static function tuya_set_nonblocking(\FFI\CData $dev, int $enable): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_nonblocking($dev, $enable);
        return $r;
    }

    // ---- Poll set (device22) ----

    /**
     * the data points a device22 status query asks for
     */
    public static function tuya_set_poll_dps(\FFI\CData $dev, array $dps): int
    {
        $f = self::ffi();
        $_dps_a = array_values($dps);
        $_dps = $f->new('uint16_t[' . max(count($_dps_a), 1) . ']');
        foreach ($_dps_a as $i => $v) {
            $_dps[$i] = $v;
        }
        $r = $f->tuya_set_poll_dps($dev, $_dps, count($_dps_a));
        return $r;
    }

    // ---- Data points ----

    /**
     * ask the device for its data points and keep them on the handle
     */
    public static function tuya_refresh(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_refresh($dev);
        return $r;
    }

    /**
     * a heartbeat: whether the device answers
     */
    public static function tuya_ping(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_ping($dev);
        return $r;
    }

    /**
     * how many data points the handle holds
     */
    public static function tuya_dp_count(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_dp_count($dev);
        return $r;
    }

    /**
     * the position of data point dp, or -1
     */
    public static function tuya_dp_index(\FFI\CData $dev, int $dp): int
    {
        $f = self::ffi();
        $r = $f->tuya_dp_index($dev, $dp);
        return $r;
    }

    /**
     * the id of the data point at position i
     */
    public static function tuya_dp_id_at(\FFI\CData $dev, int $i): int
    {
        $f = self::ffi();
        $r = $f->tuya_dp_id_at($dev, $i);
        return $r;
    }

    /**
     * the kind of the value at position i, enum tuya_value_type
     */
    public static function tuya_dp_type_at(\FFI\CData $dev, int $i): int
    {
        $f = self::ffi();
        $r = $f->tuya_dp_type_at($dev, $i);
        return $r;
    }

    /**
     * the value at position i, a bool or int
     */
    public static function tuya_dp_int_at(\FFI\CData $dev, int $i): int
    {
        $f = self::ffi();
        $r = $f->tuya_dp_int_at($dev, $i);
        return $r;
    }

    /**
     * the value at position i as text
     */
    public static function tuya_dp_str_at(\FFI\CData $dev, int $i): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_dp_str_at($dev, $i);
        return $r;
    }

    /**
     * the data points as the device sent them, JSON
     */
    public static function tuya_status_json(\FFI\CData $dev): ?string
    {
        $f = self::ffi();
        $r = $f->tuya_status_json($dev);
        return $r;
    }

    // ---- Writing data points ----

    /**
     * open a batch of writes
     */
    public static function tuya_write_begin(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_begin($dev);
        return $r;
    }

    /**
     * add a bool (0 or 1) to the batch
     */
    public static function tuya_write_bool(\FFI\CData $dev, int $dp, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_bool($dev, $dp, $value);
        return $r;
    }

    /**
     * add an integer to the batch
     */
    public static function tuya_write_int(\FFI\CData $dev, int $dp, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_int($dev, $dp, $value);
        return $r;
    }

    /**
     * add a string to the batch
     */
    public static function tuya_write_str(\FFI\CData $dev, int $dp, ?string $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_str($dev, $dp, $value);
        return $r;
    }

    /**
     * add a number with a fraction to the batch
     */
    public static function tuya_write_double(\FFI\CData $dev, int $dp, float $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_double($dev, $dp, $value);
        return $r;
    }

    /**
     * send the batch in one frame and keep the answer
     */
    public static function tuya_write_commit(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_commit($dev);
        return $r;
    }

    /**
     * drop the batch
     */
    public static function tuya_write_abort(\FFI\CData $dev): void
    {
        $f = self::ffi();
        $f->tuya_write_abort($dev);
    }

    /**
     * write one bool (0 or 1)
     */
    public static function tuya_set_bool(\FFI\CData $dev, int $dp, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_bool($dev, $dp, $value);
        return $r;
    }

    /**
     * write one integer
     */
    public static function tuya_set_int(\FFI\CData $dev, int $dp, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_int($dev, $dp, $value);
        return $r;
    }

    /**
     * write one string
     */
    public static function tuya_set_str(\FFI\CData $dev, int $dp, ?string $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_str($dev, $dp, $value);
        return $r;
    }

    /**
     * write one number with a fraction
     */
    public static function tuya_set_double(\FFI\CData $dev, int $dp, float $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_double($dev, $dp, $value);
        return $r;
    }

    // ---- Raw frames ----

    /**
     * an encrypted frame for a command, into the caller's buffer
     */
    public static function tuya_frame_build(\FFI\CData $dev, int $cmd, ?string $payload, int $cap = 4096): array
    {
        $f = self::ffi();
        $_out_size = max($cap, 1);
        $_out = $f->new("unsigned char[$_out_size]");
        $r = $f->tuya_frame_build($dev, $cmd, $payload, $_out, $_out_size);
        return [$r, ($r > 0 ? \FFI::string($_out, $r) : '')];
    }

    /**
     * decrypt a received frame and keep its data points
     */
    public static function tuya_frame_decode(\FFI\CData $dev, string $in): int
    {
        $f = self::ffi();
        $_in_len = strlen($in);
        $_in = $f->new('unsigned char[' . max($_in_len, 1) . ']');
        \FFI::memcpy($_in, $in, $_in_len);
        $r = $f->tuya_frame_decode($dev, $_in, $_in_len);
        return $r;
    }

    /**
     * send bytes as they are
     */
    public static function tuya_send_raw(\FFI\CData $dev, string $buf): int
    {
        $f = self::ffi();
        $_buf_len = strlen($buf);
        $_buf = $f->new('unsigned char[' . max($_buf_len, 1) . ']');
        \FFI::memcpy($_buf, $buf, $_buf_len);
        $r = $f->tuya_send_raw($dev, $_buf, $_buf_len);
        return $r;
    }

    /**
     * receive what bytes there are
     */
    public static function tuya_recv_raw(\FFI\CData $dev, int $cap = 4096): array
    {
        $f = self::ffi();
        $_buf_size = max($cap, 1);
        $_buf = $f->new("unsigned char[$_buf_size]");
        $r = $f->tuya_recv_raw($dev, $_buf, $_buf_size);
        return [$r, ($r > 0 ? \FFI::string($_buf, $r) : '')];
    }

    /**
     * receive one whole frame
     */
    public static function tuya_recv_frame(\FFI\CData $dev, int $cap, int $minsize): array
    {
        $f = self::ffi();
        $_buf_size = max($cap, 1);
        $_buf = $f->new("unsigned char[$_buf_size]");
        $r = $f->tuya_recv_frame($dev, $_buf, $_buf_size, $minsize);
        return [$r, ($r > 0 ? \FFI::string($_buf, $r) : '')];
    }

    /**
     * 1 when a receive would not wait
     */
    public static function tuya_readable(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_readable($dev);
        return $r;
    }

    /**
     * 1 when a send would not wait
     */
    public static function tuya_writable(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_writable($dev);
        return $r;
    }

    /**
     * a function told of every frame, for debugging
     */
    public static function tuya_set_trace(\FFI\CData $dev, ?callable $cb, mixed $ctx): void
    {
        $f = self::ffi();
        $_cb = self::_tuya_trace_fn($cb);
        $f->tuya_set_trace($dev, $_cb, $ctx);
        $_key = 'tuya_set_trace:' . self::address($dev);
        if ($_cb === null) {
            unset(self::$callbacks[$_key]);
        } else {
            self::$callbacks[$_key] = $_cb;
        }
    }

    // ---- The handshake, step by step ----

    /**
     * connect to a host and port without the handshake
     */
    public static function tuya_connect_tcp(\FFI\CData $dev, ?string $host, int $port): int
    {
        $f = self::ffi();
        $r = $f->tuya_connect_tcp($dev, $host, $port);
        return $r;
    }

    /**
     * send the handshake's opening frame
     */
    public static function tuya_session_begin(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_session_begin($dev);
        return $r;
    }

    /**
     * check the device's answer and send the closing frame
     */
    public static function tuya_session_end(\FFI\CData $dev, string $in): int
    {
        $f = self::ffi();
        $_in_len = strlen($in);
        $_in = $f->new('unsigned char[' . max($_in_len, 1) . ']');
        \FFI::memcpy($_in, $in, $_in_len);
        $r = $f->tuya_session_end($dev, $_in, $_in_len);
        return $r;
    }
}

}

namespace SeatuyaFFI {

/** enum tuya_err */
enum Err: int
{
    case OK = 0;
    case ERR_INVAL = -1;
    case ERR_NOMEM = -2;
    case ERR_STATE = -3;
    case ERR_RESOLVE = -4;
    case ERR_CONNECT = -5;
    case ERR_TIMEOUT = -6;
    case ERR_IO = -7;
    case ERR_PROTOCOL = -8;
    case ERR_CRYPTO = -9;
    case ERR_SESSION = -10;
    case ERR_DEVICE = -11;
    case ERR_NOSPACE = -12;
    case ERR_AGAIN = -13;
}

/** enum tuya_command */
enum Command: int
{
    case UDP = 0;
    case AP_CONFIG = 1;
    case ACTIVE = 2;
    case BIND = 3;
    case RENAME_GW = 4;
    case RENAME_DEVICE = 5;
    case UNBIND = 6;
    case CONTROL = 7;
    case STATUS = 8;
    case HEART_BEAT = 9;
    case DP_QUERY = 10;
    case QUERY_WIFI = 11;
    case TOKEN_BIND = 12;
    case CONTROL_NEW = 13;
    case ENABLE_WIFI = 14;
    case DP_QUERY_NEW = 16;
    case SCENE_EXECUTE = 17;
    case UPDATEDPS = 18;
    case UDP_NEW = 19;
    case AP_CONFIG_NEW = 20;
    case GET_LOCAL_TIME = 28;
    case WEATHER_OPEN = 32;
    case WEATHER_DATA = 33;
    case STATE_UPLOAD_SYN = 34;
    case STATE_UPLOAD_SYN_RECV = 35;
    case HEART_BEAT_STOP = 37;
    case STREAM_TRANS = 38;
    case GET_WIFI_STATUS = 43;
    case WIFI_CONNECT_TEST = 44;
    case GET_MAC = 45;
    case GET_IR_STATUS = 46;
    case IR_TX_RX_TEST = 47;
    case LAN_GW_ACTIVE = 240;
    case LAN_SUB_DEV_REQUEST = 241;
    case LAN_DELETE_SUB_DEV = 242;
    case LAN_REPORT_SUB_DEV = 243;
    case LAN_SCENE = 244;
    case LAN_PUBLISH_CLOUD_CONFIG = 245;
    case LAN_PUBLISH_APP_CONFIG = 246;
    case LAN_EXPORT_APP_CONFIG = 247;
    case LAN_PUBLISH_SCENE_PANEL = 248;
    case LAN_REMOVE_GW = 249;
    case LAN_CHECK_GW_UPDATE = 250;
    case LAN_GW_UPDATE = 251;
    case LAN_SET_GW_CHANNEL = 252;
}

/** enum tuya_protocol */
enum Protocol: int
{
    case V31 = 0;
    case V33 = 1;
    case V34 = 2;
    case V35 = 3;
}

/** enum tuya_session_state */
enum SessionState: int
{
    case INVALID = 0;
    case STARTING = 1;
    case FINALIZING = 2;
    case ESTABLISHED = 3;
}

/** enum tuya_socket_state */
enum SocketState: int
{
    case NO_SUCH_HOST = 0;
    case NO_SOCK_AVAIL = 1;
    case FAILED = 2;
    case DISCONNECTED = 3;
    case CONNECTING = 4;
    case CONNECTED = 5;
    case READY = 6;
    case RECEIVING = 7;
}

/** enum tuya_value_type */
enum ValueType: int
{
    case NONE = 0;
    case BOOL = 1;
    case INT = 2;
    case STR = 3;
    case JSON = 4;
    case NUMBER = 5;
}

}
