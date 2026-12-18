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
    public const TUYA_ERR_ABSENT = -14;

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

    // enum tuya_report_state
    public const TUYA_REPORT_UNASKED = 0;
    public const TUYA_REPORT_DECLINED = 1;
    public const TUYA_REPORT_ACCEPTED = 2;
    public const TUYA_REPORT_SENT = 3;

    /** the C declarations FFI::cdef() reads */
    private const CDEF = <<<'C'
const char *tuya_version(void);
int tuya_abi_version(void);
const char *tuya_errstr(int err);
typedef struct tuya_device tuya_device_t;
int tuya_protocol_parse(const char *s, int *out);
int tuya_protocol_name(int p, const char **out);
int tuya_new(tuya_device_t **out, const char *version);
int tuya_open(tuya_device_t **out, const char *device_id, const char *host, const char *local_key, const char *version);
void tuya_free(tuya_device_t *dev);
int tuya_set_protocol(tuya_device_t *dev, const char *version);
int tuya_overlay_apply(tuya_device_t *dev, const char *product_id, const char *config_stem);
int tuya_set_credentials(tuya_device_t *dev, const char *device_id, const char *local_key);
int tuya_device_id(const tuya_device_t *dev, const char **out);
int tuya_local_key(const tuya_device_t *dev, const char **out);
int tuya_host(const tuya_device_t *dev, const char **out);
int tuya_protocol(const tuya_device_t *dev);
int tuya_session(const tuya_device_t *dev);
int tuya_socket(const tuya_device_t *dev);
int tuya_errno(const tuya_device_t *dev);
int tuya_connect(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);
void tuya_disconnect(tuya_device_t *dev);
int tuya_reconnect(tuya_device_t *dev);
intptr_t tuya_fd(const tuya_device_t *dev);
int tuya_set_timeout(tuya_device_t *dev, int ms);
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);
int tuya_set_nonblocking(tuya_device_t *dev, int enable);
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json);
bool tuya_is_device22(const tuya_device_t *dev);
int tuya_refresh(tuya_device_t *dev);
int tuya_ping(tuya_device_t *dev);
int tuya_dp_count(const tuya_device_t *dev);
int tuya_dp_index(const tuya_device_t *dev, uint16_t dp);
uint16_t tuya_dp_id_at(const tuya_device_t *dev, int i);
int tuya_dp_type_at(const tuya_device_t *dev, int i);
int32_t tuya_dp_int_at(const tuya_device_t *dev, int i);
int tuya_dp_str_at(const tuya_device_t *dev, int i, const char **out);
int tuya_status_json(const tuya_device_t *dev, const char **out);
int tuya_write_begin(tuya_device_t *dev);
int tuya_write_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_write_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_write_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_write_number(tuya_device_t *dev, uint16_t dp, const char *text);
int tuya_write_commit(tuya_device_t *dev);
void tuya_write_abort(tuya_device_t *dev);
int tuya_set_bool(tuya_device_t *dev, uint16_t dp, int value);
int tuya_set_int(tuya_device_t *dev, uint16_t dp, int32_t value);
int tuya_set_str(tuya_device_t *dev, uint16_t dp, const char *value);
int tuya_set_number(tuya_device_t *dev, uint16_t dp, const char *text);
int tuya_frame_build(tuya_device_t *dev, int cmd, const char *payload, unsigned char *out, int cap);
int tuya_frame_decode(tuya_device_t *dev, const unsigned char *in, int len);
int tuya_send(tuya_device_t *dev, const unsigned char *buf, int len);
int tuya_recv(tuya_device_t *dev, unsigned char *buf, int cap);
int tuya_recv_frame(tuya_device_t *dev, unsigned char *buf, int cap, int minsize);
int tuya_readable(const tuya_device_t *dev);
int tuya_writable(const tuya_device_t *dev);
typedef void (*tuya_trace_fn)(void *ctx, int tx, const unsigned char *buf, int len);
void tuya_set_trace(tuya_device_t *dev, tuya_trace_fn cb, void *ctx);
int tuya_connect_tcp(tuya_device_t *dev, const char *host, int port);
int tuya_session_begin(tuya_device_t *dev);
int tuya_session_end(tuya_device_t *dev, const unsigned char *in, int len);
typedef struct tuya_conf tuya_conf_t;
int tuya_conf_load(const char *path, tuya_conf_t **out);
int tuya_conf_load_tinytuya(const char *path, tuya_conf_t **out);
int tuya_conf_error(const tuya_conf_t *conf, const char **out);
int tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key, const char **out);
int tuya_conf_set(const char *path, const char *table, const char *key, const char *value);
void tuya_conf_free(tuya_conf_t *conf);
int tuya_model_count(void);
int tuya_model_at(int i, const char **out);
int tuya_model_for_product(const char *product_id, int i, const char **out);
int tuya_model_info(const char *stem, const char *key, const char **out);
int tuya_model_load(const char *path);
int tuya_model_error(const char **out);
int tuya_set_model(tuya_device_t *dev, const char *stem_or_product);
int tuya_match_model(tuya_device_t *dev, const char *product_id, const char **out);
int tuya_device_model(tuya_device_t *dev, const char **out);
int tuya_entity_count(tuya_device_t *dev);
int tuya_entity_at(tuya_device_t *dev, int i, const char **out);
int tuya_entity_info(tuya_device_t *dev, const char *ent, const char *key, const char **out);
int tuya_prop_count(tuya_device_t *dev, const char *ent);
int tuya_prop_at(tuya_device_t *dev, const char *ent, int i, const char **out);
int tuya_prop_info(tuya_device_t *dev, const char *ent, const char *prop, const char *key, const char **out);
int tuya_get(tuya_device_t *dev, const char *ent, const char *prop, const char **out);
int tuya_set(tuya_device_t *dev, const char *ent, const char *prop, const char *value);
int tuya_set_preview(tuya_device_t *dev, const char *ent, const char *prop, const char *value, const char **out);
int tuya_entity_error(tuya_device_t *dev, const char **out);
int tuya_prop_has_value(tuya_device_t *dev, const char *ent, const char *prop);
int32_t tuya_prop_int(tuya_device_t *dev, const char *ent, const char *prop);
double tuya_prop_float(tuya_device_t *dev, const char *ent, const char *prop);
int tuya_prop_bool(tuya_device_t *dev, const char *ent, const char *prop);
int tuya_prop_set_int(tuya_device_t *dev, const char *ent, const char *prop, int32_t value);
int tuya_prop_set_float(tuya_device_t *dev, const char *ent, const char *prop, double value);
int tuya_prop_set_bool(tuya_device_t *dev, const char *ent, const char *prop, int value);
typedef struct tuya_obj tuya_obj_t;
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
typedef struct tuya_cloud tuya_cloud_t;
int tuya_cloud_new(const char *region, const char *key, const char *secret, tuya_cloud_t **out);
void tuya_cloud_free(tuya_cloud_t *c);
int tuya_cloud_use_https(tuya_cloud_t *c);
int tuya_cloud_call(tuya_cloud_t *c, const char *method, const char *path, const char *body, const char **out);
int tuya_cloud_device_info(tuya_cloud_t *c, const char *device_id, const char *key, const char **out);
int tuya_cloud_devices(tuya_cloud_t *c, const char *device_id);
int tuya_cloud_device_at(tuya_cloud_t *c, int i, const char *key, const char **out);
int tuya_cloud_thing_model(tuya_cloud_t *c, const char *device_id, const char **out);
int tuya_thing2dev(tuya_cloud_t *c, const char *model_json, const char *product_id, const char *product_name, const char **out);
int tuya_cloud_error(tuya_cloud_t *c, const char **out);
int tuya_report_make(tuya_cloud_t *c, const char *device_id, const char **out);
int tuya_report_install(tuya_cloud_t *c, const char **out);
int tuya_report_state(tuya_cloud_t *c, const char *product_id);
int tuya_report_answer(tuya_cloud_t *c, int yes);
int tuya_report_send(tuya_cloud_t *c, const char *product_id);
int tuya_report_set_url(tuya_cloud_t *c, const char *url);
int tuya_report_url(tuya_cloud_t *c, const char **out);
C;

    /** the FFI object, made on first use */
    public static function ffi(): \FFI
    {
        if (self::$ffi === null) {
            $lib = getenv('SEATUYA_LIB') ?: match (PHP_OS_FAMILY) {
                'Darwin' => 'libseatuya.dylib',
                'Windows' => 'seatuya.dll',
                default => 'libseatuya.so.2',
            };
            self::$ffi = \FFI::cdef(self::CDEF, $lib);
        }
        return self::$ffi;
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

    // ---- Rules ----

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Constants ----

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
     * the name of a protocol version, "3.3", into *out
     */
    public static function tuya_protocol_name(int $p): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_protocol_name($p, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    // ---- Handles ----

    /**
     * a new handle, not connected, into *out
     */
    public static function tuya_new(?string $version): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_device_t *');
        $r = $f->tuya_new(\FFI::addr($_out), $version);
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a new handle into *out, its credentials set, connected and negotiated
     */
    public static function tuya_open(?string $device_id, ?string $host, ?string $local_key, ?string $version): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_device_t *');
        $r = $f->tuya_open(\FFI::addr($_out), $device_id, $host, $local_key, $version);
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
    public static function tuya_set_protocol(\FFI\CData $dev, ?string $version): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_protocol($dev, $version);
        return $r;
    }

    /**
     * set a handle's protocol and device22 from what is known of the product
     */
    public static function tuya_overlay_apply(\FFI\CData $dev, ?string $product_id, ?string $config_stem): int
    {
        $f = self::ffi();
        $r = $f->tuya_overlay_apply($dev, $product_id, $config_stem);
        return $r;
    }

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
     * the device id, into *out
     */
    public static function tuya_device_id(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_device_id($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the local key, into *out
     */
    public static function tuya_local_key(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_local_key($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the host it connects to, into *out
     */
    public static function tuya_host(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_host($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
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

    /**
     * the status code of the handle's last failing call, TUYA_OK when it succeeded
     */
    public static function tuya_errno(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_errno($dev);
        return $r;
    }

    // ---- Connection ----

    /**
     * connect to a host and port and negotiate the session
     */
    public static function tuya_connect(\FFI\CData $dev, ?string $host, int $port): int
    {
        $f = self::ffi();
        $r = $f->tuya_connect($dev, $host, $port);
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
     * close the connection
     */
    public static function tuya_disconnect(\FFI\CData $dev): void
    {
        $f = self::ffi();
        $f->tuya_disconnect($dev);
    }

    /**
     * reconnect to the same host, with a status code
     */
    public static function tuya_reconnect(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_reconnect($dev);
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

    // ---- device22 ----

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
     * the value at position i as text, into *out
     */
    public static function tuya_dp_str_at(\FFI\CData $dev, int $i): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_dp_str_at($dev, $i, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the data points as the device sent them, JSON, into *out
     */
    public static function tuya_status_json(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_status_json($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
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
     * add a number, given as text, to the batch
     */
    public static function tuya_write_number(\FFI\CData $dev, int $dp, ?string $text): int
    {
        $f = self::ffi();
        $r = $f->tuya_write_number($dev, $dp, $text);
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
     * write one number, given as text
     */
    public static function tuya_set_number(\FFI\CData $dev, int $dp, ?string $text): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_number($dev, $dp, $text);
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
     * receive what bytes there are
     */
    public static function tuya_recv(\FFI\CData $dev, int $cap = 4096): array
    {
        $f = self::ffi();
        $_buf_size = max($cap, 1);
        $_buf = $f->new("unsigned char[$_buf_size]");
        $r = $f->tuya_recv($dev, $_buf, $_buf_size);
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

    // ---- Configuration files ----

    /**
     * read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
     */
    public static function tuya_conf_load(?string $path): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_conf_t *');
        $r = $f->tuya_conf_load($path, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
     */
    public static function tuya_conf_load_tinytuya(?string $path): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_conf_t *');
        $r = $f->tuya_conf_load_tinytuya($path, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * why the file was not read: the code, and the words into *out
     */
    public static function tuya_conf_error(\FFI\CData $conf): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_conf_error($conf, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the value of KEY in [TABLE], into *out
     */
    public static function tuya_conf_get(\FFI\CData $conf, ?string $table, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_conf_get($conf, $table, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
     */
    public static function tuya_conf_set(?string $path, ?string $table, ?string $key, ?string $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_conf_set($path, $table, $key, $value);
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

    // ---- Models and entities ----

    /**
     * how many models there are
     */
    public static function tuya_model_count(): int
    {
        $f = self::ffi();
        $r = $f->tuya_model_count();
        return $r;
    }

    /**
     * the stem of the Ith model (0 up, in the order of the stems), into *out
     */
    public static function tuya_model_at(int $i): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_model_at($i, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the stem of the Ith model that lists the product id (run-time models first), into *out
     */
    public static function tuya_model_for_product(?string $product_id, int $i): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_model_for_product($product_id, $i, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a fact about the model of STEM, into *out
     */
    public static function tuya_model_info(?string $stem, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_model_info($stem, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * load the models of a .device file, or of every one in a directory, over those held: how many
     */
    public static function tuya_model_load(?string $path): int
    {
        $f = self::ffi();
        $r = $f->tuya_model_load($path);
        return $r;
    }

    /**
     * what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
     */
    public static function tuya_model_error(): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_model_error(\FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * set a device's model, by stem or product id
     */
    public static function tuya_set_model(\FFI\CData $dev, ?string $stem_or_product): int
    {
        $f = self::ffi();
        $r = $f->tuya_set_model($dev, $stem_or_product);
        return $r;
    }

    /**
     * the stem of the model a product id would get on this device, into *out
     */
    public static function tuya_match_model(\FFI\CData $dev, ?string $product_id): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_match_model($dev, $product_id, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the stem of a device's model, into *out
     */
    public static function tuya_device_model(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_device_model($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * how many entities a device's model has
     */
    public static function tuya_entity_count(\FFI\CData $dev): int
    {
        $f = self::ffi();
        $r = $f->tuya_entity_count($dev);
        return $r;
    }

    /**
     * the key of the Ith entity, into *out
     */
    public static function tuya_entity_at(\FFI\CData $dev, int $i): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_entity_at($dev, $i, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a fact about an entity, into *out
     */
    public static function tuya_entity_info(\FFI\CData $dev, ?string $ent, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_entity_info($dev, $ent, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * how many properties an entity has
     */
    public static function tuya_prop_count(\FFI\CData $dev, ?string $ent): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_count($dev, $ent);
        return $r;
    }

    /**
     * the name of the Ith property of an entity, into *out
     */
    public static function tuya_prop_at(\FFI\CData $dev, ?string $ent, int $i): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_prop_at($dev, $ent, $i, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a fact about a property, into *out
     */
    public static function tuya_prop_info(\FFI\CData $dev, ?string $ent, ?string $prop, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_prop_info($dev, $ent, $prop, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the value of a property, into *out
     */
    public static function tuya_get(\FFI\CData $dev, ?string $ent, ?string $prop): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_get($dev, $ent, $prop, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * set a property to a value, by the rules of the model
     */
    public static function tuya_set(\FFI\CData $dev, ?string $ent, ?string $prop, ?string $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_set($dev, $ent, $prop, $value);
        return $r;
    }

    /**
     * the ID=JSON lines tuya_set would write, into *out; writes nothing
     */
    public static function tuya_set_preview(\FFI\CData $dev, ?string $ent, ?string $prop, ?string $value): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_set_preview($dev, $ent, $prop, $value, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * why the last entity call failed, into *out
     */
    public static function tuya_entity_error(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_entity_error($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * TUYA_OK when a property has a value now
     */
    public static function tuya_prop_has_value(\FFI\CData $dev, ?string $ent, ?string $prop): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_has_value($dev, $ent, $prop);
        return $r;
    }

    /**
     * a property's value as an int (0 when it has none)
     */
    public static function tuya_prop_int(\FFI\CData $dev, ?string $ent, ?string $prop): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_int($dev, $ent, $prop);
        return $r;
    }

    /**
     * a property's value as a double (0 when it has none)
     */
    public static function tuya_prop_float(\FFI\CData $dev, ?string $ent, ?string $prop): float
    {
        $f = self::ffi();
        $r = $f->tuya_prop_float($dev, $ent, $prop);
        return $r;
    }

    /**
     * a property's value as 0 or 1 (0 when it has none)
     */
    public static function tuya_prop_bool(\FFI\CData $dev, ?string $ent, ?string $prop): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_bool($dev, $ent, $prop);
        return $r;
    }

    /**
     * set a property to an int, by the rules of the model
     */
    public static function tuya_prop_set_int(\FFI\CData $dev, ?string $ent, ?string $prop, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_set_int($dev, $ent, $prop, $value);
        return $r;
    }

    /**
     * set a property to a double, by the rules of the model
     */
    public static function tuya_prop_set_float(\FFI\CData $dev, ?string $ent, ?string $prop, float $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_set_float($dev, $ent, $prop, $value);
        return $r;
    }

    /**
     * set a property to 0 or 1, by the rules of the model
     */
    public static function tuya_prop_set_bool(\FFI\CData $dev, ?string $ent, ?string $prop, int $value): int
    {
        $f = self::ffi();
        $r = $f->tuya_prop_set_bool($dev, $ent, $prop, $value);
        return $r;
    }

    // ---- Device classes ----

    /**
     * an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
     */
    public static function tuya_obj_open(\FFI\CData $dev): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_obj_t *');
        $r = $f->tuya_obj_open($dev, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * free the handle
     */
    public static function tuya_obj_free(\FFI\CData $o): void
    {
        $f = self::ffi();
        $f->tuya_obj_free($o);
    }

    /**
     * obj role dp (seatuya_class(3))
     */
    public static function tuya_obj_role_dp(\FFI\CData $o, ?string $role): int
    {
        $f = self::ffi();
        $r = $f->tuya_obj_role_dp($o, $role);
        return $r;
    }

    /**
     * obj has role (seatuya_class(3))
     */
    public static function tuya_obj_has_role(\FFI\CData $o, ?string $role): int
    {
        $f = self::ffi();
        $r = $f->tuya_obj_has_role($o, $role);
        return $r;
    }

    /**
     * is (seatuya_class(3))
     */
    public static function tuya_is(\FFI\CData $o, ?string $stem): int
    {
        $f = self::ffi();
        $r = $f->tuya_is($o, $stem);
        return $r;
    }

    /**
     * obj get num (seatuya_class(3))
     */
    public static function tuya_obj_get_num(\FFI\CData $o, ?string $role): float
    {
        $f = self::ffi();
        $r = $f->tuya_obj_get_num($o, $role);
        return $r;
    }

    /**
     * obj get bool (seatuya_class(3))
     */
    public static function tuya_obj_get_bool(\FFI\CData $o, ?string $role): int
    {
        $f = self::ffi();
        $r = $f->tuya_obj_get_bool($o, $role);
        return $r;
    }

    /**
     * switchable on (seatuya_class(3))
     */
    public static function tuya_switchable_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_switchable_on($o);
        return $r;
    }

    /**
     * switchable off (seatuya_class(3))
     */
    public static function tuya_switchable_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_switchable_off($o);
        return $r;
    }

    /**
     * switchable toggle (seatuya_class(3))
     */
    public static function tuya_switchable_toggle(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_switchable_toggle($o);
        return $r;
    }

    /**
     * switchable is on (seatuya_class(3))
     */
    public static function tuya_switchable_is_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_switchable_is_on($o);
        return $r;
    }

    /**
     * dimmable set percent (seatuya_class(3))
     */
    public static function tuya_dimmable_set_percent(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_dimmable_set_percent($o, $pct);
        return $r;
    }

    /**
     * dimmable get percent (seatuya_class(3))
     */
    public static function tuya_dimmable_get_percent(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_dimmable_get_percent($o);
        return $r;
    }

    /**
     * mode set (seatuya_class(3))
     */
    public static function tuya_mode_set(\FFI\CData $o, ?string $role, ?string $mode): int
    {
        $f = self::ffi();
        $r = $f->tuya_mode_set($o, $role, $mode);
        return $r;
    }

    /**
     * climate set temp (seatuya_class(3))
     */
    public static function tuya_climate_set_temp(\FFI\CData $o, float $celsius): int
    {
        $f = self::ffi();
        $r = $f->tuya_climate_set_temp($o, $celsius);
        return $r;
    }

    /**
     * climate get temp (seatuya_class(3))
     */
    public static function tuya_climate_get_temp(\FFI\CData $o): float
    {
        $f = self::ffi();
        $r = $f->tuya_climate_get_temp($o);
        return $r;
    }

    /**
     * climate set mode (seatuya_class(3))
     */
    public static function tuya_climate_set_mode(\FFI\CData $o, ?string $mode): int
    {
        $f = self::ffi();
        $r = $f->tuya_climate_set_mode($o, $mode);
        return $r;
    }

    /**
     * climate set preset (seatuya_class(3))
     */
    public static function tuya_climate_set_preset(\FFI\CData $o, ?string $preset): int
    {
        $f = self::ffi();
        $r = $f->tuya_climate_set_preset($o, $preset);
        return $r;
    }

    /**
     * bulb on (seatuya_class(3))
     */
    public static function tuya_bulb_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_bulb_on($o);
        return $r;
    }

    /**
     * bulb off (seatuya_class(3))
     */
    public static function tuya_bulb_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_bulb_off($o);
        return $r;
    }

    /**
     * bulb set brightness (seatuya_class(3))
     */
    public static function tuya_bulb_set_brightness(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_bulb_set_brightness($o, $pct);
        return $r;
    }

    /**
     * bulb set color temp (seatuya_class(3))
     */
    public static function tuya_bulb_set_color_temp(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_bulb_set_color_temp($o, $pct);
        return $r;
    }

    /**
     * outlet on (seatuya_class(3))
     */
    public static function tuya_outlet_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_outlet_on($o);
        return $r;
    }

    /**
     * outlet off (seatuya_class(3))
     */
    public static function tuya_outlet_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_outlet_off($o);
        return $r;
    }

    /**
     * outlet power w (seatuya_class(3))
     */
    public static function tuya_outlet_power_w(\FFI\CData $o): float
    {
        $f = self::ffi();
        $r = $f->tuya_outlet_power_w($o);
        return $r;
    }

    /**
     * outlet energy kwh (seatuya_class(3))
     */
    public static function tuya_outlet_energy_kwh(\FFI\CData $o): float
    {
        $f = self::ffi();
        $r = $f->tuya_outlet_energy_kwh($o);
        return $r;
    }

    /**
     * cover open (seatuya_class(3))
     */
    public static function tuya_cover_open(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_cover_open($o);
        return $r;
    }

    /**
     * cover close (seatuya_class(3))
     */
    public static function tuya_cover_close(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_cover_close($o);
        return $r;
    }

    /**
     * cover stop (seatuya_class(3))
     */
    public static function tuya_cover_stop(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_cover_stop($o);
        return $r;
    }

    /**
     * cover set position (seatuya_class(3))
     */
    public static function tuya_cover_set_position(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_cover_set_position($o, $pct);
        return $r;
    }

    /**
     * cover get position (seatuya_class(3))
     */
    public static function tuya_cover_get_position(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_cover_get_position($o);
        return $r;
    }

    /**
     * fan on (seatuya_class(3))
     */
    public static function tuya_fan_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_fan_on($o);
        return $r;
    }

    /**
     * fan off (seatuya_class(3))
     */
    public static function tuya_fan_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_fan_off($o);
        return $r;
    }

    /**
     * fan set speed (seatuya_class(3))
     */
    public static function tuya_fan_set_speed(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_fan_set_speed($o, $pct);
        return $r;
    }

    /**
     * fan set preset (seatuya_class(3))
     */
    public static function tuya_fan_set_preset(\FFI\CData $o, ?string $preset): int
    {
        $f = self::ffi();
        $r = $f->tuya_fan_set_preset($o, $preset);
        return $r;
    }

    /**
     * humidifier on (seatuya_class(3))
     */
    public static function tuya_humidifier_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_humidifier_on($o);
        return $r;
    }

    /**
     * humidifier off (seatuya_class(3))
     */
    public static function tuya_humidifier_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_humidifier_off($o);
        return $r;
    }

    /**
     * humidifier set target (seatuya_class(3))
     */
    public static function tuya_humidifier_set_target(\FFI\CData $o, int $rh): int
    {
        $f = self::ffi();
        $r = $f->tuya_humidifier_set_target($o, $rh);
        return $r;
    }

    /**
     * humidifier set mode (seatuya_class(3))
     */
    public static function tuya_humidifier_set_mode(\FFI\CData $o, ?string $mode): int
    {
        $f = self::ffi();
        $r = $f->tuya_humidifier_set_mode($o, $mode);
        return $r;
    }

    /**
     * vacuum start (seatuya_class(3))
     */
    public static function tuya_vacuum_start(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_vacuum_start($o);
        return $r;
    }

    /**
     * vacuum stop (seatuya_class(3))
     */
    public static function tuya_vacuum_stop(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_vacuum_stop($o);
        return $r;
    }

    /**
     * vacuum return to base (seatuya_class(3))
     */
    public static function tuya_vacuum_return_to_base(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_vacuum_return_to_base($o);
        return $r;
    }

    /**
     * lock unlock (seatuya_class(3))
     */
    public static function tuya_lock_unlock(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_lock_unlock($o);
        return $r;
    }

    /**
     * lock is locked (seatuya_class(3))
     */
    public static function tuya_lock_is_locked(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_lock_is_locked($o);
        return $r;
    }

    /**
     * water heater on (seatuya_class(3))
     */
    public static function tuya_water_heater_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_water_heater_on($o);
        return $r;
    }

    /**
     * water heater off (seatuya_class(3))
     */
    public static function tuya_water_heater_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_water_heater_off($o);
        return $r;
    }

    /**
     * water heater set temp (seatuya_class(3))
     */
    public static function tuya_water_heater_set_temp(\FFI\CData $o, float $celsius): int
    {
        $f = self::ffi();
        $r = $f->tuya_water_heater_set_temp($o, $celsius);
        return $r;
    }

    /**
     * water heater get temp (seatuya_class(3))
     */
    public static function tuya_water_heater_get_temp(\FFI\CData $o): float
    {
        $f = self::ffi();
        $r = $f->tuya_water_heater_get_temp($o);
        return $r;
    }

    /**
     * valve open (seatuya_class(3))
     */
    public static function tuya_valve_open(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_valve_open($o);
        return $r;
    }

    /**
     * valve close (seatuya_class(3))
     */
    public static function tuya_valve_close(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_valve_close($o);
        return $r;
    }

    /**
     * siren on (seatuya_class(3))
     */
    public static function tuya_siren_on(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_siren_on($o);
        return $r;
    }

    /**
     * siren off (seatuya_class(3))
     */
    public static function tuya_siren_off(\FFI\CData $o): int
    {
        $f = self::ffi();
        $r = $f->tuya_siren_off($o);
        return $r;
    }

    /**
     * siren set volume (seatuya_class(3))
     */
    public static function tuya_siren_set_volume(\FFI\CData $o, int $pct): int
    {
        $f = self::ffi();
        $r = $f->tuya_siren_set_volume($o, $pct);
        return $r;
    }

    /**
     * siren set tone (seatuya_class(3))
     */
    public static function tuya_siren_set_tone(\FFI\CData $o, ?string $tone): int
    {
        $f = self::ffi();
        $r = $f->tuya_siren_set_tone($o, $tone);
        return $r;
    }

    // ---- The Tuya cloud ----

    /**
     * a client of the Tuya cloud's OpenAPI, a handle into *out
     */
    public static function tuya_cloud_new(?string $region, ?string $key, ?string $secret): array
    {
        $f = self::ffi();
        $_out = $f->new('tuya_cloud_t *');
        $r = $f->tuya_cloud_new($region, $key, $secret, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * free the handle
     */
    public static function tuya_cloud_free(\FFI\CData $c): void
    {
        $f = self::ffi();
        $f->tuya_cloud_free($c);
    }

    /**
     * use the HTTPS transport of libseatuya_cloud
     */
    public static function tuya_cloud_use_https(\FFI\CData $c): int
    {
        $f = self::ffi();
        $r = $f->tuya_cloud_use_https($c);
        return $r;
    }

    /**
     * a signed call of the OpenAPI, the result as JSON into *out
     */
    public static function tuya_cloud_call(\FFI\CData $c, ?string $method, ?string $path, ?string $body): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_cloud_call($c, $method, $path, $body, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a fact of a device (local_key, name, ...) into *out
     */
    public static function tuya_cloud_device_info(\FFI\CData $c, ?string $device_id, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_cloud_device_info($c, $device_id, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the devices of the account of a device: how many, or a negative code
     */
    public static function tuya_cloud_devices(\FFI\CData $c, ?string $device_id): int
    {
        $f = self::ffi();
        $r = $f->tuya_cloud_devices($c, $device_id);
        return $r;
    }

    /**
     * a fact of the I-th device listed by tuya_cloud_devices into *out
     */
    public static function tuya_cloud_device_at(\FFI\CData $c, int $i, ?string $key): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_cloud_device_at($c, $i, $key, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a device's thing model, as JSON text into *out
     */
    public static function tuya_cloud_thing_model(\FFI\CData $c, ?string $device_id): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_cloud_thing_model($c, $device_id, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * a thing model to the text of a .device file into *out
     */
    public static function tuya_thing2dev(\FFI\CData $c, ?string $model_json, ?string $product_id, ?string $product_name): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_thing2dev($c, $model_json, $product_id, $product_name, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * why the last call failed: the code, and the words into *out
     */
    public static function tuya_cloud_error(\FFI\CData $c): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_cloud_error($c, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * make the report of a device product, the text of its .device into *out
     */
    public static function tuya_report_make(\FFI\CData $c, ?string $device_id): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_report_make($c, $device_id, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * write the report made where tuya_model_load finds it, the path into *out
     */
    public static function tuya_report_install(\FFI\CData $c): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_report_install($c, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
    }

    /**
     * the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
     */
    public static function tuya_report_state(\FFI\CData $c, ?string $product_id): int
    {
        $f = self::ffi();
        $r = $f->tuya_report_state($c, $product_id);
        return $r;
    }

    /**
     * record the user's answer (1 yes, 0 no) for the report last made
     */
    public static function tuya_report_answer(\FFI\CData $c, int $yes): int
    {
        $f = self::ffi();
        $r = $f->tuya_report_answer($c, $yes);
        return $r;
    }

    /**
     * send the kept report of a product after a yes
     */
    public static function tuya_report_send(\FFI\CData $c, ?string $product_id): int
    {
        $f = self::ffi();
        $r = $f->tuya_report_send($c, $product_id);
        return $r;
    }

    /**
     * the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
     */
    public static function tuya_report_set_url(\FFI\CData $c, ?string $url): int
    {
        $f = self::ffi();
        $r = $f->tuya_report_set_url($c, $url);
        return $r;
    }

    /**
     * the address reports go to, into *out (empty when there is none)
     */
    public static function tuya_report_url(\FFI\CData $c): array
    {
        $f = self::ffi();
        $_out = $f->new('const char *');
        $r = $f->tuya_report_url($c, \FFI::addr($_out));
        return [$r, (\FFI::isNull($_out) ? null : $_out)];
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
    case ERR_ABSENT = -14;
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

/** enum tuya_report_state */
enum ReportState: int
{
    case UNASKED = 0;
    case DECLINED = 1;
    case ACCEPTED = 2;
    case SENT = 3;
}

}
