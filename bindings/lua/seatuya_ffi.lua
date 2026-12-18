-- seatuya_ffi.lua -- the raw layer of seatuya's Lua binding.
-- Made by tools/genapi from api/seatuya.api (make api): do not edit.
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
--
-- Every call of libseatuya (seatuya(3)) through LuaJIT's ffi, under its C
-- name; F.C is the library itself.  The arguments are the C call's,
-- except: an out argument is not passed but returned after the result;
-- bytes are passed as one string (their length goes with them); a buffer
-- the call fills is given by its size (default 4096) and returned as a
-- string; an array is passed as one table; a callback is a Lua function,
-- and its ctx is NULL.  A string the caller must free is copied and freed
-- here.  The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer
-- is seatuya.lua.

local ffi = require("ffi")

ffi.cdef[[
const char *tuya_version(void);
int tuya_abi_version(void);
enum tuya_err { TUYA_OK = 0, TUYA_ERR_INVAL = -1, TUYA_ERR_NOMEM = -2, TUYA_ERR_STATE = -3, TUYA_ERR_RESOLVE = -4, TUYA_ERR_CONNECT = -5, TUYA_ERR_TIMEOUT = -6, TUYA_ERR_IO = -7, TUYA_ERR_PROTOCOL = -8, TUYA_ERR_CRYPTO = -9, TUYA_ERR_SESSION = -10, TUYA_ERR_DEVICE = -11, TUYA_ERR_NOSPACE = -12, TUYA_ERR_AGAIN = -13, TUYA_ERR_ABSENT = -14 };
const char *tuya_errstr(int err);
enum tuya_command { TUYA_CMD_UDP = 0, TUYA_CMD_AP_CONFIG = 1, TUYA_CMD_ACTIVE = 2, TUYA_CMD_BIND = 3, TUYA_CMD_RENAME_GW = 4, TUYA_CMD_RENAME_DEVICE = 5, TUYA_CMD_UNBIND = 6, TUYA_CMD_CONTROL = 7, TUYA_CMD_STATUS = 8, TUYA_CMD_HEART_BEAT = 9, TUYA_CMD_DP_QUERY = 10, TUYA_CMD_QUERY_WIFI = 11, TUYA_CMD_TOKEN_BIND = 12, TUYA_CMD_CONTROL_NEW = 13, TUYA_CMD_ENABLE_WIFI = 14, TUYA_CMD_DP_QUERY_NEW = 16, TUYA_CMD_SCENE_EXECUTE = 17, TUYA_CMD_UPDATEDPS = 18, TUYA_CMD_UDP_NEW = 19, TUYA_CMD_AP_CONFIG_NEW = 20, TUYA_CMD_GET_LOCAL_TIME = 28, TUYA_CMD_WEATHER_OPEN = 32, TUYA_CMD_WEATHER_DATA = 33, TUYA_CMD_STATE_UPLOAD_SYN = 34, TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35, TUYA_CMD_HEART_BEAT_STOP = 37, TUYA_CMD_STREAM_TRANS = 38, TUYA_CMD_GET_WIFI_STATUS = 43, TUYA_CMD_WIFI_CONNECT_TEST = 44, TUYA_CMD_GET_MAC = 45, TUYA_CMD_GET_IR_STATUS = 46, TUYA_CMD_IR_TX_RX_TEST = 47, TUYA_CMD_LAN_GW_ACTIVE = 240, TUYA_CMD_LAN_SUB_DEV_REQUEST = 241, TUYA_CMD_LAN_DELETE_SUB_DEV = 242, TUYA_CMD_LAN_REPORT_SUB_DEV = 243, TUYA_CMD_LAN_SCENE = 244, TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245, TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246, TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247, TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248, TUYA_CMD_LAN_REMOVE_GW = 249, TUYA_CMD_LAN_CHECK_GW_UPDATE = 250, TUYA_CMD_LAN_GW_UPDATE = 251, TUYA_CMD_LAN_SET_GW_CHANNEL = 252 };
enum tuya_protocol { TUYA_PROTO_V31 = 0, TUYA_PROTO_V33 = 1, TUYA_PROTO_V34 = 2, TUYA_PROTO_V35 = 3 };
enum tuya_session_state { TUYA_SESSION_INVALID = 0, TUYA_SESSION_STARTING = 1, TUYA_SESSION_FINALIZING = 2, TUYA_SESSION_ESTABLISHED = 3 };
enum tuya_socket_state { TUYA_SOCK_NO_SUCH_HOST = 0, TUYA_SOCK_NO_SOCK_AVAIL = 1, TUYA_SOCK_FAILED = 2, TUYA_SOCK_DISCONNECTED = 3, TUYA_SOCK_CONNECTING = 4, TUYA_SOCK_CONNECTED = 5, TUYA_SOCK_READY = 6, TUYA_SOCK_RECEIVING = 7 };
typedef struct tuya_device tuya_device_t;
enum { TUYA_DEFAULT_PORT = 6668 };
enum { TUYA_DEFAULT_RETRY_LIMIT = 5 };
enum { TUYA_DEFAULT_RETRY_DELAY_MS = 100 };
int tuya_protocol_parse(const char *s, enum tuya_protocol *out);
int tuya_protocol_name(enum tuya_protocol p, const char **out);
int tuya_new(tuya_device_t **out, const char *version);
int tuya_open(tuya_device_t **out, const char *device_id, const char *host, const char *local_key, const char *version);
void tuya_free(tuya_device_t *dev);
int tuya_set_protocol(tuya_device_t *dev, const char *version);
int tuya_overlay_apply(tuya_device_t *dev, const char *product_id, const char *config_stem);
int tuya_set_credentials(tuya_device_t *dev, const char *device_id, const char *local_key);
int tuya_device_id(const tuya_device_t *dev, const char **out);
int tuya_local_key(const tuya_device_t *dev, const char **out);
int tuya_host(const tuya_device_t *dev, const char **out);
enum tuya_protocol tuya_protocol(const tuya_device_t *dev);
enum tuya_session_state tuya_session(const tuya_device_t *dev);
enum tuya_socket_state tuya_socket(const tuya_device_t *dev);
int tuya_errno(const tuya_device_t *dev);
int tuya_connect(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);
void tuya_disconnect(tuya_device_t *dev);
int tuya_reconnect(tuya_device_t *dev);
intptr_t tuya_fd(const tuya_device_t *dev);
enum { TUYA_DEFAULT_TIMEOUT_MS = 1000 };
int tuya_set_timeout(tuya_device_t *dev, int ms);
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);
int tuya_set_nonblocking(tuya_device_t *dev, int enable);
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json);
bool tuya_is_device22(const tuya_device_t *dev);
enum tuya_value_type { TUYA_VAL_NONE = 0, TUYA_VAL_BOOL = 1, TUYA_VAL_INT = 2, TUYA_VAL_STR = 3, TUYA_VAL_JSON = 4, TUYA_VAL_NUMBER = 5 };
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
enum { TUYA_MAX_FRAME = 4096 };
int tuya_frame_build(tuya_device_t *dev, enum tuya_command cmd, const char *payload, unsigned char *out, int cap);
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
enum tuya_report_state { TUYA_REPORT_UNASKED = 0, TUYA_REPORT_DECLINED = 1, TUYA_REPORT_ACCEPTED = 2, TUYA_REPORT_SENT = 3 };
int tuya_report_make(tuya_cloud_t *c, const char *device_id, const char **out);
int tuya_report_install(tuya_cloud_t *c, const char **out);
int tuya_report_state(tuya_cloud_t *c, const char *product_id);
int tuya_report_answer(tuya_cloud_t *c, int yes);
int tuya_report_send(tuya_cloud_t *c, const char *product_id);
int tuya_report_set_url(tuya_cloud_t *c, const char *url);
int tuya_report_url(tuya_cloud_t *c, const char **out);
]]

local F = {}
local C = ffi.load(os.getenv("SEATUYA_LIB") or
  (ffi.os == "OSX" and "libseatuya.dylib" or
   ffi.os == "Windows" and "seatuya.dll" or "libseatuya.so.2"))
F.C = C

-- the C callbacks set, kept while they are, freed when replaced
local kept = {}

local function _keep(what, h, cb)
  local k = what .. ":" .. tostring(ffi.cast("intptr_t", h))
  if kept[k] then kept[k]:free() end
  kept[k] = cb
end


-- enum tuya_err
F.TUYA_OK = 0
F.TUYA_ERR_INVAL = -1
F.TUYA_ERR_NOMEM = -2
F.TUYA_ERR_STATE = -3
F.TUYA_ERR_RESOLVE = -4
F.TUYA_ERR_CONNECT = -5
F.TUYA_ERR_TIMEOUT = -6
F.TUYA_ERR_IO = -7
F.TUYA_ERR_PROTOCOL = -8
F.TUYA_ERR_CRYPTO = -9
F.TUYA_ERR_SESSION = -10
F.TUYA_ERR_DEVICE = -11
F.TUYA_ERR_NOSPACE = -12
F.TUYA_ERR_AGAIN = -13
F.TUYA_ERR_ABSENT = -14
F.Err = {
  OK = 0,
  ERR_INVAL = -1,
  ERR_NOMEM = -2,
  ERR_STATE = -3,
  ERR_RESOLVE = -4,
  ERR_CONNECT = -5,
  ERR_TIMEOUT = -6,
  ERR_IO = -7,
  ERR_PROTOCOL = -8,
  ERR_CRYPTO = -9,
  ERR_SESSION = -10,
  ERR_DEVICE = -11,
  ERR_NOSPACE = -12,
  ERR_AGAIN = -13,
  ERR_ABSENT = -14,
}

-- enum tuya_command
F.TUYA_CMD_UDP = 0
F.TUYA_CMD_AP_CONFIG = 1
F.TUYA_CMD_ACTIVE = 2
F.TUYA_CMD_BIND = 3
F.TUYA_CMD_RENAME_GW = 4
F.TUYA_CMD_RENAME_DEVICE = 5
F.TUYA_CMD_UNBIND = 6
F.TUYA_CMD_CONTROL = 7
F.TUYA_CMD_STATUS = 8
F.TUYA_CMD_HEART_BEAT = 9
F.TUYA_CMD_DP_QUERY = 10
F.TUYA_CMD_QUERY_WIFI = 11
F.TUYA_CMD_TOKEN_BIND = 12
F.TUYA_CMD_CONTROL_NEW = 13
F.TUYA_CMD_ENABLE_WIFI = 14
F.TUYA_CMD_DP_QUERY_NEW = 16
F.TUYA_CMD_SCENE_EXECUTE = 17
F.TUYA_CMD_UPDATEDPS = 18
F.TUYA_CMD_UDP_NEW = 19
F.TUYA_CMD_AP_CONFIG_NEW = 20
F.TUYA_CMD_GET_LOCAL_TIME = 28
F.TUYA_CMD_WEATHER_OPEN = 32
F.TUYA_CMD_WEATHER_DATA = 33
F.TUYA_CMD_STATE_UPLOAD_SYN = 34
F.TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
F.TUYA_CMD_HEART_BEAT_STOP = 37
F.TUYA_CMD_STREAM_TRANS = 38
F.TUYA_CMD_GET_WIFI_STATUS = 43
F.TUYA_CMD_WIFI_CONNECT_TEST = 44
F.TUYA_CMD_GET_MAC = 45
F.TUYA_CMD_GET_IR_STATUS = 46
F.TUYA_CMD_IR_TX_RX_TEST = 47
F.TUYA_CMD_LAN_GW_ACTIVE = 240
F.TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
F.TUYA_CMD_LAN_DELETE_SUB_DEV = 242
F.TUYA_CMD_LAN_REPORT_SUB_DEV = 243
F.TUYA_CMD_LAN_SCENE = 244
F.TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
F.TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
F.TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
F.TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
F.TUYA_CMD_LAN_REMOVE_GW = 249
F.TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
F.TUYA_CMD_LAN_GW_UPDATE = 251
F.TUYA_CMD_LAN_SET_GW_CHANNEL = 252
F.Command = {
  UDP = 0,
  AP_CONFIG = 1,
  ACTIVE = 2,
  BIND = 3,
  RENAME_GW = 4,
  RENAME_DEVICE = 5,
  UNBIND = 6,
  CONTROL = 7,
  STATUS = 8,
  HEART_BEAT = 9,
  DP_QUERY = 10,
  QUERY_WIFI = 11,
  TOKEN_BIND = 12,
  CONTROL_NEW = 13,
  ENABLE_WIFI = 14,
  DP_QUERY_NEW = 16,
  SCENE_EXECUTE = 17,
  UPDATEDPS = 18,
  UDP_NEW = 19,
  AP_CONFIG_NEW = 20,
  GET_LOCAL_TIME = 28,
  WEATHER_OPEN = 32,
  WEATHER_DATA = 33,
  STATE_UPLOAD_SYN = 34,
  STATE_UPLOAD_SYN_RECV = 35,
  HEART_BEAT_STOP = 37,
  STREAM_TRANS = 38,
  GET_WIFI_STATUS = 43,
  WIFI_CONNECT_TEST = 44,
  GET_MAC = 45,
  GET_IR_STATUS = 46,
  IR_TX_RX_TEST = 47,
  LAN_GW_ACTIVE = 240,
  LAN_SUB_DEV_REQUEST = 241,
  LAN_DELETE_SUB_DEV = 242,
  LAN_REPORT_SUB_DEV = 243,
  LAN_SCENE = 244,
  LAN_PUBLISH_CLOUD_CONFIG = 245,
  LAN_PUBLISH_APP_CONFIG = 246,
  LAN_EXPORT_APP_CONFIG = 247,
  LAN_PUBLISH_SCENE_PANEL = 248,
  LAN_REMOVE_GW = 249,
  LAN_CHECK_GW_UPDATE = 250,
  LAN_GW_UPDATE = 251,
  LAN_SET_GW_CHANNEL = 252,
}

-- enum tuya_protocol
F.TUYA_PROTO_V31 = 0
F.TUYA_PROTO_V33 = 1
F.TUYA_PROTO_V34 = 2
F.TUYA_PROTO_V35 = 3
F.Protocol = {
  V31 = 0,
  V33 = 1,
  V34 = 2,
  V35 = 3,
}

-- enum tuya_session_state
F.TUYA_SESSION_INVALID = 0
F.TUYA_SESSION_STARTING = 1
F.TUYA_SESSION_FINALIZING = 2
F.TUYA_SESSION_ESTABLISHED = 3
F.SessionState = {
  INVALID = 0,
  STARTING = 1,
  FINALIZING = 2,
  ESTABLISHED = 3,
}

-- enum tuya_socket_state
F.TUYA_SOCK_NO_SUCH_HOST = 0
F.TUYA_SOCK_NO_SOCK_AVAIL = 1
F.TUYA_SOCK_FAILED = 2
F.TUYA_SOCK_DISCONNECTED = 3
F.TUYA_SOCK_CONNECTING = 4
F.TUYA_SOCK_CONNECTED = 5
F.TUYA_SOCK_READY = 6
F.TUYA_SOCK_RECEIVING = 7
F.SocketState = {
  NO_SUCH_HOST = 0,
  NO_SOCK_AVAIL = 1,
  FAILED = 2,
  DISCONNECTED = 3,
  CONNECTING = 4,
  CONNECTED = 5,
  READY = 6,
  RECEIVING = 7,
}

F.TUYA_DEFAULT_PORT = 6668

F.TUYA_DEFAULT_RETRY_LIMIT = 5

F.TUYA_DEFAULT_RETRY_DELAY_MS = 100

F.TUYA_DEFAULT_TIMEOUT_MS = 1000

-- enum tuya_value_type
F.TUYA_VAL_NONE = 0
F.TUYA_VAL_BOOL = 1
F.TUYA_VAL_INT = 2
F.TUYA_VAL_STR = 3
F.TUYA_VAL_JSON = 4
F.TUYA_VAL_NUMBER = 5
F.ValueType = {
  NONE = 0,
  BOOL = 1,
  INT = 2,
  STR = 3,
  JSON = 4,
  NUMBER = 5,
}

F.TUYA_MAX_FRAME = 4096

-- enum tuya_report_state
F.TUYA_REPORT_UNASKED = 0
F.TUYA_REPORT_DECLINED = 1
F.TUYA_REPORT_ACCEPTED = 2
F.TUYA_REPORT_SENT = 3
F.ReportState = {
  UNASKED = 0,
  DECLINED = 1,
  ACCEPTED = 2,
  SENT = 3,
}

-- ---- Version ----

-- the library's version, "0.2.0"
function F.tuya_version()
  local r = C.tuya_version()
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the ABI generation, raised only when a symbol changes meaning or goes
function F.tuya_abi_version()
  local r = C.tuya_abi_version()
  return r
end

-- ---- Status codes ----

-- the words for a status code
function F.tuya_errstr(err)
  local r = C.tuya_errstr(err)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- ---- Rules ----

-- ---- Tuya command types ----

-- ---- Protocol versions ----

-- ---- Session state ----

-- ---- Socket state ----

-- ---- Opaque device handle ----

-- ---- Constants ----

-- ---- Protocol names ----

-- a protocol version from its name, "3.1" to "3.5"
function F.tuya_protocol_parse(s)
  local _out = ffi.new("enum tuya_protocol[1]")
  local r = C.tuya_protocol_parse(s, _out)
  return r, tonumber(_out[0])
end

-- the name of a protocol version, "3.3", into *out
function F.tuya_protocol_name(p)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_protocol_name(p, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- ---- Handles ----

-- a new handle, not connected, into *out
function F.tuya_new(version)
  local _out = ffi.new("tuya_device_t *[1]")
  local r = C.tuya_new(_out, version)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a new handle into *out, its credentials set, connected and negotiated
function F.tuya_open(device_id, host, local_key, version)
  local _out = ffi.new("tuya_device_t *[1]")
  local r = C.tuya_open(_out, device_id, host, local_key, version)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- disconnect and free a handle
function F.tuya_free(dev)
  C.tuya_free(dev)
end

-- change the protocol of a handle that is not connected
function F.tuya_set_protocol(dev, version)
  local r = C.tuya_set_protocol(dev, version)
  return r
end

-- set a handle's protocol and device22 from what is known of the product
function F.tuya_overlay_apply(dev, product_id, config_stem)
  local r = C.tuya_overlay_apply(dev, product_id, config_stem)
  return r
end

-- set the device id and local key
function F.tuya_set_credentials(dev, device_id, local_key)
  local r = C.tuya_set_credentials(dev, device_id, local_key)
  return r
end

-- the device id, into *out
function F.tuya_device_id(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_device_id(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the local key, into *out
function F.tuya_local_key(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_local_key(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the host it connects to, into *out
function F.tuya_host(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_host(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the protocol version
function F.tuya_protocol(dev)
  local r = C.tuya_protocol(dev)
  r = tonumber(r)
  return r
end

-- the state of the session
function F.tuya_session(dev)
  local r = C.tuya_session(dev)
  r = tonumber(r)
  return r
end

-- the state of the socket
function F.tuya_socket(dev)
  local r = C.tuya_socket(dev)
  r = tonumber(r)
  return r
end

-- the status code of the handle's last failing call, TUYA_OK when it succeeded
function F.tuya_errno(dev)
  local r = C.tuya_errno(dev)
  return r
end

-- ---- Connection ----

-- connect to a host and port and negotiate the session
function F.tuya_connect(dev, host, port)
  local r = C.tuya_connect(dev, host, port)
  return r
end

-- carry on a non-blocking connect
function F.tuya_connect_resume(dev)
  local r = C.tuya_connect_resume(dev)
  return r
end

-- close the connection
function F.tuya_disconnect(dev)
  C.tuya_disconnect(dev)
end

-- reconnect to the same host, with a status code
function F.tuya_reconnect(dev)
  local r = C.tuya_reconnect(dev)
  return r
end

-- the socket, for an event loop; -1 when not connected
function F.tuya_fd(dev)
  local r = C.tuya_fd(dev)
  r = tonumber(r)
  return r
end

-- ---- Timing and retry ----

-- the deadline of a round trip, in milliseconds
function F.tuya_set_timeout(dev, ms)
  local r = C.tuya_set_timeout(dev, ms)
  return r
end

-- how often, and how far apart, a failed exchange is retried
function F.tuya_set_retry(dev, limit, delay_ms)
  local r = C.tuya_set_retry(dev, limit, delay_ms)
  return r
end

-- the deadline of a round trip, in milliseconds
function F.tuya_timeout(dev)
  local r = C.tuya_timeout(dev)
  return r
end

-- how often a failed exchange is retried
function F.tuya_retry_limit(dev)
  local r = C.tuya_retry_limit(dev)
  return r
end

-- the milliseconds between retries
function F.tuya_retry_delay(dev)
  local r = C.tuya_retry_delay(dev)
  return r
end

-- non-blocking mode on (1) or off (0)
function F.tuya_set_nonblocking(dev, enable)
  local r = C.tuya_set_nonblocking(dev, enable)
  return r
end

-- ---- device22 ----

-- the data points a device22 status query asks for
function F.tuya_set_poll_dps(dev, dps)
  local _dps_n = #dps
  local _dps = ffi.new("uint16_t[?]", math.max(_dps_n, 1))
  for i = 1, _dps_n do _dps[i - 1] = dps[i] end
  local r = C.tuya_set_poll_dps(dev, _dps, _dps_n)
  return r
end

-- poll the data points named (device22 mode), or stop with NULL
function F.tuya_set_device22(dev, null_dps_json)
  C.tuya_set_device22(dev, null_dps_json)
end

-- whether device22 mode is on
function F.tuya_is_device22(dev)
  local r = C.tuya_is_device22(dev)
  return r
end

-- ---- Data points ----

-- ask the device for its data points and keep them on the handle
function F.tuya_refresh(dev)
  local r = C.tuya_refresh(dev)
  return r
end

-- a heartbeat: whether the device answers
function F.tuya_ping(dev)
  local r = C.tuya_ping(dev)
  return r
end

-- how many data points the handle holds
function F.tuya_dp_count(dev)
  local r = C.tuya_dp_count(dev)
  return r
end

-- the position of data point dp, or -1
function F.tuya_dp_index(dev, dp)
  local r = C.tuya_dp_index(dev, dp)
  return r
end

-- the id of the data point at position i
function F.tuya_dp_id_at(dev, i)
  local r = C.tuya_dp_id_at(dev, i)
  return r
end

-- the kind of the value at position i, enum tuya_value_type
function F.tuya_dp_type_at(dev, i)
  local r = C.tuya_dp_type_at(dev, i)
  return r
end

-- the value at position i, a bool or int
function F.tuya_dp_int_at(dev, i)
  local r = C.tuya_dp_int_at(dev, i)
  return r
end

-- the value at position i as text, into *out
function F.tuya_dp_str_at(dev, i)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_dp_str_at(dev, i, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the data points as the device sent them, JSON, into *out
function F.tuya_status_json(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_status_json(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- ---- Writing data points ----

-- open a batch of writes
function F.tuya_write_begin(dev)
  local r = C.tuya_write_begin(dev)
  return r
end

-- add a bool (0 or 1) to the batch
function F.tuya_write_bool(dev, dp, value)
  local r = C.tuya_write_bool(dev, dp, value)
  return r
end

-- add an integer to the batch
function F.tuya_write_int(dev, dp, value)
  local r = C.tuya_write_int(dev, dp, value)
  return r
end

-- add a string to the batch
function F.tuya_write_str(dev, dp, value)
  local r = C.tuya_write_str(dev, dp, value)
  return r
end

-- add a number, given as text, to the batch
function F.tuya_write_number(dev, dp, text)
  local r = C.tuya_write_number(dev, dp, text)
  return r
end

-- send the batch in one frame and keep the answer
function F.tuya_write_commit(dev)
  local r = C.tuya_write_commit(dev)
  return r
end

-- drop the batch
function F.tuya_write_abort(dev)
  C.tuya_write_abort(dev)
end

-- write one bool (0 or 1)
function F.tuya_set_bool(dev, dp, value)
  local r = C.tuya_set_bool(dev, dp, value)
  return r
end

-- write one integer
function F.tuya_set_int(dev, dp, value)
  local r = C.tuya_set_int(dev, dp, value)
  return r
end

-- write one string
function F.tuya_set_str(dev, dp, value)
  local r = C.tuya_set_str(dev, dp, value)
  return r
end

-- write one number, given as text
function F.tuya_set_number(dev, dp, text)
  local r = C.tuya_set_number(dev, dp, text)
  return r
end

-- ---- Raw frames ----

-- an encrypted frame for a command, into the caller's buffer
function F.tuya_frame_build(dev, cmd, payload, cap)
  cap = cap or 4096
  local _out_size = math.max(cap, 1)
  local _out = ffi.new("unsigned char[?]", _out_size)
  local r = C.tuya_frame_build(dev, cmd, payload, _out, _out_size)
  return r, (r > 0 and ffi.string(_out, r) or "")
end

-- decrypt a received frame and keep its data points
function F.tuya_frame_decode(dev, in_)
  local _in_s = tostring(in_)
  local _in = ffi.new("unsigned char[?]", math.max(#_in_s, 1))
  ffi.copy(_in, _in_s, #_in_s)
  local r = C.tuya_frame_decode(dev, _in, #_in_s)
  return r
end

-- send bytes as they are
function F.tuya_send(dev, buf)
  local _buf_s = tostring(buf)
  local _buf = ffi.new("unsigned char[?]", math.max(#_buf_s, 1))
  ffi.copy(_buf, _buf_s, #_buf_s)
  local r = C.tuya_send(dev, _buf, #_buf_s)
  return r
end

-- receive what bytes there are
function F.tuya_recv(dev, cap)
  cap = cap or 4096
  local _buf_size = math.max(cap, 1)
  local _buf = ffi.new("unsigned char[?]", _buf_size)
  local r = C.tuya_recv(dev, _buf, _buf_size)
  return r, (r > 0 and ffi.string(_buf, r) or "")
end

-- receive one whole frame
function F.tuya_recv_frame(dev, cap, minsize)
  cap = cap or 4096
  local _buf_size = math.max(cap, 1)
  local _buf = ffi.new("unsigned char[?]", _buf_size)
  local r = C.tuya_recv_frame(dev, _buf, _buf_size, minsize)
  return r, (r > 0 and ffi.string(_buf, r) or "")
end

-- 1 when a receive would not wait
function F.tuya_readable(dev)
  local r = C.tuya_readable(dev)
  return r
end

-- 1 when a send would not wait
function F.tuya_writable(dev)
  local r = C.tuya_writable(dev)
  return r
end

-- a function told of every frame, for debugging
function F.tuya_set_trace(dev, cb)
  local _cb = nil
  if cb ~= nil then
    local fn = cb
    _cb = ffi.cast("tuya_trace_fn", function(ctx, tx, buf, len)
      fn(ctx, tonumber(tx), ffi.string(buf, len))
    end)
  end
  C.tuya_set_trace(dev, _cb, nil)
  _keep("tuya_set_trace", dev, _cb)
end

-- ---- The handshake, step by step ----

-- connect to a host and port without the handshake
function F.tuya_connect_tcp(dev, host, port)
  local r = C.tuya_connect_tcp(dev, host, port)
  return r
end

-- send the handshake's opening frame
function F.tuya_session_begin(dev)
  local r = C.tuya_session_begin(dev)
  return r
end

-- check the device's answer and send the closing frame
function F.tuya_session_end(dev, in_)
  local _in_s = tostring(in_)
  local _in = ffi.new("unsigned char[?]", math.max(#_in_s, 1))
  ffi.copy(_in, _in_s, #_in_s)
  local r = C.tuya_session_end(dev, _in, #_in_s)
  return r
end

-- ---- Configuration files ----

-- read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
function F.tuya_conf_load(path)
  local _out = ffi.new("tuya_conf_t *[1]")
  local r = C.tuya_conf_load(path, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
function F.tuya_conf_load_tinytuya(path)
  local _out = ffi.new("tuya_conf_t *[1]")
  local r = C.tuya_conf_load_tinytuya(path, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- why the file was not read: the code, and the words into *out
function F.tuya_conf_error(conf)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_conf_error(conf, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the value of KEY in [TABLE], into *out
function F.tuya_conf_get(conf, table, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_conf_get(conf, table, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
function F.tuya_conf_set(path, table, key, value)
  local r = C.tuya_conf_set(path, table, key, value)
  return r
end

-- free the handle
function F.tuya_conf_free(conf)
  C.tuya_conf_free(conf)
end

-- ---- Models and entities ----

-- how many models there are
function F.tuya_model_count()
  local r = C.tuya_model_count()
  return r
end

-- the stem of the Ith model (0 up, in the order of the stems), into *out
function F.tuya_model_at(i)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_model_at(i, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the stem of the Ith model that lists the product id (run-time models first), into *out
function F.tuya_model_for_product(product_id, i)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_model_for_product(product_id, i, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a fact about the model of STEM, into *out
function F.tuya_model_info(stem, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_model_info(stem, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- load the models of a .device file, or of every one in a directory, over those held: how many
function F.tuya_model_load(path)
  local r = C.tuya_model_load(path)
  return r
end

-- what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
function F.tuya_model_error()
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_model_error(_out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- set a device's model, by stem or product id
function F.tuya_set_model(dev, stem_or_product)
  local r = C.tuya_set_model(dev, stem_or_product)
  return r
end

-- the stem of the model a product id would get on this device, into *out
function F.tuya_match_model(dev, product_id)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_match_model(dev, product_id, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the stem of a device's model, into *out
function F.tuya_device_model(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_device_model(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- how many entities a device's model has
function F.tuya_entity_count(dev)
  local r = C.tuya_entity_count(dev)
  return r
end

-- the key of the Ith entity, into *out
function F.tuya_entity_at(dev, i)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_entity_at(dev, i, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a fact about an entity, into *out
function F.tuya_entity_info(dev, ent, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_entity_info(dev, ent, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- how many properties an entity has
function F.tuya_prop_count(dev, ent)
  local r = C.tuya_prop_count(dev, ent)
  return r
end

-- the name of the Ith property of an entity, into *out
function F.tuya_prop_at(dev, ent, i)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_prop_at(dev, ent, i, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a fact about a property, into *out
function F.tuya_prop_info(dev, ent, prop, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_prop_info(dev, ent, prop, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the value of a property, into *out
function F.tuya_get(dev, ent, prop)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_get(dev, ent, prop, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- set a property to a value, by the rules of the model
function F.tuya_set(dev, ent, prop, value)
  local r = C.tuya_set(dev, ent, prop, value)
  return r
end

-- the ID=JSON lines tuya_set would write, into *out; writes nothing
function F.tuya_set_preview(dev, ent, prop, value)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_set_preview(dev, ent, prop, value, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- why the last entity call failed, into *out
function F.tuya_entity_error(dev)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_entity_error(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- TUYA_OK when a property has a value now
function F.tuya_prop_has_value(dev, ent, prop)
  local r = C.tuya_prop_has_value(dev, ent, prop)
  return r
end

-- a property's value as an int (0 when it has none)
function F.tuya_prop_int(dev, ent, prop)
  local r = C.tuya_prop_int(dev, ent, prop)
  return r
end

-- a property's value as a double (0 when it has none)
function F.tuya_prop_float(dev, ent, prop)
  local r = C.tuya_prop_float(dev, ent, prop)
  return r
end

-- a property's value as 0 or 1 (0 when it has none)
function F.tuya_prop_bool(dev, ent, prop)
  local r = C.tuya_prop_bool(dev, ent, prop)
  return r
end

-- set a property to an int, by the rules of the model
function F.tuya_prop_set_int(dev, ent, prop, value)
  local r = C.tuya_prop_set_int(dev, ent, prop, value)
  return r
end

-- set a property to a double, by the rules of the model
function F.tuya_prop_set_float(dev, ent, prop, value)
  local r = C.tuya_prop_set_float(dev, ent, prop, value)
  return r
end

-- set a property to 0 or 1, by the rules of the model
function F.tuya_prop_set_bool(dev, ent, prop, value)
  local r = C.tuya_prop_set_bool(dev, ent, prop, value)
  return r
end

-- ---- Device classes ----

-- an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
function F.tuya_obj_open(dev)
  local _out = ffi.new("tuya_obj_t *[1]")
  local r = C.tuya_obj_open(dev, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- free the handle
function F.tuya_obj_free(o)
  C.tuya_obj_free(o)
end

-- obj role dp (seatuya_class(3))
function F.tuya_obj_role_dp(o, role)
  local r = C.tuya_obj_role_dp(o, role)
  return r
end

-- obj has role (seatuya_class(3))
function F.tuya_obj_has_role(o, role)
  local r = C.tuya_obj_has_role(o, role)
  return r
end

-- is (seatuya_class(3))
function F.tuya_is(o, stem)
  local r = C.tuya_is(o, stem)
  return r
end

-- obj get num (seatuya_class(3))
function F.tuya_obj_get_num(o, role)
  local r = C.tuya_obj_get_num(o, role)
  return r
end

-- obj get bool (seatuya_class(3))
function F.tuya_obj_get_bool(o, role)
  local r = C.tuya_obj_get_bool(o, role)
  return r
end

-- switchable on (seatuya_class(3))
function F.tuya_switchable_on(o)
  local r = C.tuya_switchable_on(o)
  return r
end

-- switchable off (seatuya_class(3))
function F.tuya_switchable_off(o)
  local r = C.tuya_switchable_off(o)
  return r
end

-- switchable toggle (seatuya_class(3))
function F.tuya_switchable_toggle(o)
  local r = C.tuya_switchable_toggle(o)
  return r
end

-- switchable is on (seatuya_class(3))
function F.tuya_switchable_is_on(o)
  local r = C.tuya_switchable_is_on(o)
  return r
end

-- dimmable set percent (seatuya_class(3))
function F.tuya_dimmable_set_percent(o, pct)
  local r = C.tuya_dimmable_set_percent(o, pct)
  return r
end

-- dimmable get percent (seatuya_class(3))
function F.tuya_dimmable_get_percent(o)
  local r = C.tuya_dimmable_get_percent(o)
  return r
end

-- mode set (seatuya_class(3))
function F.tuya_mode_set(o, role, mode)
  local r = C.tuya_mode_set(o, role, mode)
  return r
end

-- climate set temp (seatuya_class(3))
function F.tuya_climate_set_temp(o, celsius)
  local r = C.tuya_climate_set_temp(o, celsius)
  return r
end

-- climate get temp (seatuya_class(3))
function F.tuya_climate_get_temp(o)
  local r = C.tuya_climate_get_temp(o)
  return r
end

-- climate set mode (seatuya_class(3))
function F.tuya_climate_set_mode(o, mode)
  local r = C.tuya_climate_set_mode(o, mode)
  return r
end

-- climate set preset (seatuya_class(3))
function F.tuya_climate_set_preset(o, preset)
  local r = C.tuya_climate_set_preset(o, preset)
  return r
end

-- bulb on (seatuya_class(3))
function F.tuya_bulb_on(o)
  local r = C.tuya_bulb_on(o)
  return r
end

-- bulb off (seatuya_class(3))
function F.tuya_bulb_off(o)
  local r = C.tuya_bulb_off(o)
  return r
end

-- bulb set brightness (seatuya_class(3))
function F.tuya_bulb_set_brightness(o, pct)
  local r = C.tuya_bulb_set_brightness(o, pct)
  return r
end

-- bulb set color temp (seatuya_class(3))
function F.tuya_bulb_set_color_temp(o, pct)
  local r = C.tuya_bulb_set_color_temp(o, pct)
  return r
end

-- outlet on (seatuya_class(3))
function F.tuya_outlet_on(o)
  local r = C.tuya_outlet_on(o)
  return r
end

-- outlet off (seatuya_class(3))
function F.tuya_outlet_off(o)
  local r = C.tuya_outlet_off(o)
  return r
end

-- outlet power w (seatuya_class(3))
function F.tuya_outlet_power_w(o)
  local r = C.tuya_outlet_power_w(o)
  return r
end

-- outlet energy kwh (seatuya_class(3))
function F.tuya_outlet_energy_kwh(o)
  local r = C.tuya_outlet_energy_kwh(o)
  return r
end

-- cover open (seatuya_class(3))
function F.tuya_cover_open(o)
  local r = C.tuya_cover_open(o)
  return r
end

-- cover close (seatuya_class(3))
function F.tuya_cover_close(o)
  local r = C.tuya_cover_close(o)
  return r
end

-- cover stop (seatuya_class(3))
function F.tuya_cover_stop(o)
  local r = C.tuya_cover_stop(o)
  return r
end

-- cover set position (seatuya_class(3))
function F.tuya_cover_set_position(o, pct)
  local r = C.tuya_cover_set_position(o, pct)
  return r
end

-- cover get position (seatuya_class(3))
function F.tuya_cover_get_position(o)
  local r = C.tuya_cover_get_position(o)
  return r
end

-- fan on (seatuya_class(3))
function F.tuya_fan_on(o)
  local r = C.tuya_fan_on(o)
  return r
end

-- fan off (seatuya_class(3))
function F.tuya_fan_off(o)
  local r = C.tuya_fan_off(o)
  return r
end

-- fan set speed (seatuya_class(3))
function F.tuya_fan_set_speed(o, pct)
  local r = C.tuya_fan_set_speed(o, pct)
  return r
end

-- fan set preset (seatuya_class(3))
function F.tuya_fan_set_preset(o, preset)
  local r = C.tuya_fan_set_preset(o, preset)
  return r
end

-- humidifier on (seatuya_class(3))
function F.tuya_humidifier_on(o)
  local r = C.tuya_humidifier_on(o)
  return r
end

-- humidifier off (seatuya_class(3))
function F.tuya_humidifier_off(o)
  local r = C.tuya_humidifier_off(o)
  return r
end

-- humidifier set target (seatuya_class(3))
function F.tuya_humidifier_set_target(o, rh)
  local r = C.tuya_humidifier_set_target(o, rh)
  return r
end

-- humidifier set mode (seatuya_class(3))
function F.tuya_humidifier_set_mode(o, mode)
  local r = C.tuya_humidifier_set_mode(o, mode)
  return r
end

-- vacuum start (seatuya_class(3))
function F.tuya_vacuum_start(o)
  local r = C.tuya_vacuum_start(o)
  return r
end

-- vacuum stop (seatuya_class(3))
function F.tuya_vacuum_stop(o)
  local r = C.tuya_vacuum_stop(o)
  return r
end

-- vacuum return to base (seatuya_class(3))
function F.tuya_vacuum_return_to_base(o)
  local r = C.tuya_vacuum_return_to_base(o)
  return r
end

-- lock unlock (seatuya_class(3))
function F.tuya_lock_unlock(o)
  local r = C.tuya_lock_unlock(o)
  return r
end

-- lock is locked (seatuya_class(3))
function F.tuya_lock_is_locked(o)
  local r = C.tuya_lock_is_locked(o)
  return r
end

-- water heater on (seatuya_class(3))
function F.tuya_water_heater_on(o)
  local r = C.tuya_water_heater_on(o)
  return r
end

-- water heater off (seatuya_class(3))
function F.tuya_water_heater_off(o)
  local r = C.tuya_water_heater_off(o)
  return r
end

-- water heater set temp (seatuya_class(3))
function F.tuya_water_heater_set_temp(o, celsius)
  local r = C.tuya_water_heater_set_temp(o, celsius)
  return r
end

-- water heater get temp (seatuya_class(3))
function F.tuya_water_heater_get_temp(o)
  local r = C.tuya_water_heater_get_temp(o)
  return r
end

-- valve open (seatuya_class(3))
function F.tuya_valve_open(o)
  local r = C.tuya_valve_open(o)
  return r
end

-- valve close (seatuya_class(3))
function F.tuya_valve_close(o)
  local r = C.tuya_valve_close(o)
  return r
end

-- siren on (seatuya_class(3))
function F.tuya_siren_on(o)
  local r = C.tuya_siren_on(o)
  return r
end

-- siren off (seatuya_class(3))
function F.tuya_siren_off(o)
  local r = C.tuya_siren_off(o)
  return r
end

-- siren set volume (seatuya_class(3))
function F.tuya_siren_set_volume(o, pct)
  local r = C.tuya_siren_set_volume(o, pct)
  return r
end

-- siren set tone (seatuya_class(3))
function F.tuya_siren_set_tone(o, tone)
  local r = C.tuya_siren_set_tone(o, tone)
  return r
end

-- ---- The Tuya cloud ----

-- a client of the Tuya cloud's OpenAPI, a handle into *out
function F.tuya_cloud_new(region, key, secret)
  local _out = ffi.new("tuya_cloud_t *[1]")
  local r = C.tuya_cloud_new(region, key, secret, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- free the handle
function F.tuya_cloud_free(c)
  C.tuya_cloud_free(c)
end

-- use the HTTPS transport of libseatuya_cloud
function F.tuya_cloud_use_https(c)
  local r = C.tuya_cloud_use_https(c)
  return r
end

-- a signed call of the OpenAPI, the result as JSON into *out
function F.tuya_cloud_call(c, method, path, body)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_cloud_call(c, method, path, body, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a fact of a device (local_key, name, ...) into *out
function F.tuya_cloud_device_info(c, device_id, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_cloud_device_info(c, device_id, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the devices of the account of a device: how many, or a negative code
function F.tuya_cloud_devices(c, device_id)
  local r = C.tuya_cloud_devices(c, device_id)
  return r
end

-- a fact of the I-th device listed by tuya_cloud_devices into *out
function F.tuya_cloud_device_at(c, i, key)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_cloud_device_at(c, i, key, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a device's thing model, as JSON text into *out
function F.tuya_cloud_thing_model(c, device_id)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_cloud_thing_model(c, device_id, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a thing model to the text of a .device file into *out
function F.tuya_thing2dev(c, model_json, product_id, product_name)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_thing2dev(c, model_json, product_id, product_name, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- why the last call failed: the code, and the words into *out
function F.tuya_cloud_error(c)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_cloud_error(c, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- make the report of a device product, the text of its .device into *out
function F.tuya_report_make(c, device_id)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_report_make(c, device_id, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- write the report made where tuya_model_load finds it, the path into *out
function F.tuya_report_install(c)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_report_install(c, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
function F.tuya_report_state(c, product_id)
  local r = C.tuya_report_state(c, product_id)
  return r
end

-- record the user's answer (1 yes, 0 no) for the report last made
function F.tuya_report_answer(c, yes)
  local r = C.tuya_report_answer(c, yes)
  return r
end

-- send the kept report of a product after a yes
function F.tuya_report_send(c, product_id)
  local r = C.tuya_report_send(c, product_id)
  return r
end

-- the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
function F.tuya_report_set_url(c, url)
  local r = C.tuya_report_set_url(c, url)
  return r
end

-- the address reports go to, into *out (empty when there is none)
function F.tuya_report_url(c)
  local _out = ffi.new("const char *[1]")
  local r = C.tuya_report_url(c, _out)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- A C call that may call back into Lua (the trace) must not be made from
-- compiled code; every call here waits on the network anyway, so none
-- of these wrappers is compiled.
if jit then
  for _, f in pairs(F) do
    if type(f) == "function" then jit.off(f) end
  end
end

return F
