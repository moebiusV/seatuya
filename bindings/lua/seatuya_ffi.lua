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
enum tuya_err { TUYA_OK = 0, TUYA_ERR_INVAL = -1, TUYA_ERR_NOMEM = -2, TUYA_ERR_STATE = -3, TUYA_ERR_RESOLVE = -4, TUYA_ERR_CONNECT = -5, TUYA_ERR_TIMEOUT = -6, TUYA_ERR_IO = -7, TUYA_ERR_PROTOCOL = -8, TUYA_ERR_CRYPTO = -9, TUYA_ERR_SESSION = -10, TUYA_ERR_DEVICE = -11, TUYA_ERR_NOSPACE = -12, TUYA_ERR_AGAIN = -13 };
const char *tuya_errstr(int err);
enum tuya_command { TUYA_CMD_UDP = 0, TUYA_CMD_AP_CONFIG = 1, TUYA_CMD_ACTIVE = 2, TUYA_CMD_BIND = 3, TUYA_CMD_RENAME_GW = 4, TUYA_CMD_RENAME_DEVICE = 5, TUYA_CMD_UNBIND = 6, TUYA_CMD_CONTROL = 7, TUYA_CMD_STATUS = 8, TUYA_CMD_HEART_BEAT = 9, TUYA_CMD_DP_QUERY = 10, TUYA_CMD_QUERY_WIFI = 11, TUYA_CMD_TOKEN_BIND = 12, TUYA_CMD_CONTROL_NEW = 13, TUYA_CMD_ENABLE_WIFI = 14, TUYA_CMD_DP_QUERY_NEW = 16, TUYA_CMD_SCENE_EXECUTE = 17, TUYA_CMD_UPDATEDPS = 18, TUYA_CMD_UDP_NEW = 19, TUYA_CMD_AP_CONFIG_NEW = 20, TUYA_CMD_GET_LOCAL_TIME = 28, TUYA_CMD_WEATHER_OPEN = 32, TUYA_CMD_WEATHER_DATA = 33, TUYA_CMD_STATE_UPLOAD_SYN = 34, TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35, TUYA_CMD_HEART_BEAT_STOP = 37, TUYA_CMD_STREAM_TRANS = 38, TUYA_CMD_GET_WIFI_STATUS = 43, TUYA_CMD_WIFI_CONNECT_TEST = 44, TUYA_CMD_GET_MAC = 45, TUYA_CMD_GET_IR_STATUS = 46, TUYA_CMD_IR_TX_RX_TEST = 47, TUYA_CMD_LAN_GW_ACTIVE = 240, TUYA_CMD_LAN_SUB_DEV_REQUEST = 241, TUYA_CMD_LAN_DELETE_SUB_DEV = 242, TUYA_CMD_LAN_REPORT_SUB_DEV = 243, TUYA_CMD_LAN_SCENE = 244, TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245, TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246, TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247, TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248, TUYA_CMD_LAN_REMOVE_GW = 249, TUYA_CMD_LAN_CHECK_GW_UPDATE = 250, TUYA_CMD_LAN_GW_UPDATE = 251, TUYA_CMD_LAN_SET_GW_CHANNEL = 252 };
enum tuya_protocol { TUYA_PROTO_V31 = 0, TUYA_PROTO_V33 = 1, TUYA_PROTO_V34 = 2, TUYA_PROTO_V35 = 3 };
enum tuya_session_state { TUYA_SESSION_INVALID = 0, TUYA_SESSION_STARTING = 1, TUYA_SESSION_FINALIZING = 2, TUYA_SESSION_ESTABLISHED = 3 };
enum tuya_socket_state { TUYA_SOCK_NO_SUCH_HOST = 0, TUYA_SOCK_NO_SOCK_AVAIL = 1, TUYA_SOCK_FAILED = 2, TUYA_SOCK_DISCONNECTED = 3, TUYA_SOCK_CONNECTING = 4, TUYA_SOCK_CONNECTED = 5, TUYA_SOCK_READY = 6, TUYA_SOCK_RECEIVING = 7 };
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
enum tuya_protocol tuya_get_protocol(tuya_device_t *dev);
enum tuya_session_state tuya_get_session_state(tuya_device_t *dev);
enum tuya_socket_state tuya_get_socket_state(tuya_device_t *dev);
int tuya_get_last_error(tuya_device_t *dev);
int tuya_errno(const tuya_device_t *dev);
void tuya_set_async_mode(tuya_device_t *dev, bool async);
bool tuya_is_socket_readable(tuya_device_t *dev);
bool tuya_is_socket_writable(tuya_device_t *dev);
bool tuya_set_session_ready(tuya_device_t *dev);
int tuya_build_message(tuya_device_t *dev, unsigned char *buf, enum tuya_command cmd, const char *payload, const char *key);
char *tuya_decode_message(tuya_device_t *dev, unsigned char *buf, int size, const char *key);
char *tuya_generate_payload(tuya_device_t *dev, enum tuya_command cmd, const char *device_id, const char *datapoints);
int tuya_send(tuya_device_t *dev, unsigned char *buf, int size);
int tuya_receive(tuya_device_t *dev, unsigned char *buf, int maxsize, int minsize);
void tuya_set_device22(tuya_device_t *dev, const char *null_dps_json);
bool tuya_is_device22(const tuya_device_t *dev);
char *tuya_set_value_bool(tuya_device_t *dev, int dp, bool value);
char *tuya_set_value_int(tuya_device_t *dev, int dp, int value);
char *tuya_set_value_string(tuya_device_t *dev, int dp, const char *value);
char *tuya_set_value_float(tuya_device_t *dev, int dp, double value);
char *tuya_turn_on(tuya_device_t *dev, int switch_dp);
char *tuya_turn_off(tuya_device_t *dev, int switch_dp);
char *tuya_status(tuya_device_t *dev);
char *tuya_heartbeat(tuya_device_t *dev);
void tuya_free_string(char *str);
typedef struct tuya_conf tuya_conf_t;
tuya_conf_t *tuya_conf_load(const char *path);
tuya_conf_t *tuya_conf_load_tinytuya(const char *path);
const char *tuya_conf_error(const tuya_conf_t *conf);
const char *tuya_conf_get(const tuya_conf_t *conf, const char *table, const char *key);
void tuya_conf_free(tuya_conf_t *conf);
enum { TUYA_DEFAULT_PORT = 6668 };
enum { TUYA_RECOMMENDED_BUFSIZE = 1024 };
enum { TUYA_DEFAULT_RETRY_LIMIT = 5 };
enum { TUYA_DEFAULT_RETRY_DELAY_MS = 100 };
int tuya_protocol_parse(const char *s, enum tuya_protocol *out);
const char *tuya_protocol_name(enum tuya_protocol p);
int tuya_new(tuya_device_t **out, enum tuya_protocol proto);
int tuya_open(tuya_device_t **out, const char *device_id, const char *host, const char *local_key, enum tuya_protocol proto);
void tuya_free(tuya_device_t *dev);
int tuya_set_protocol(tuya_device_t *dev, enum tuya_protocol proto);
const char *tuya_device_id(const tuya_device_t *dev);
const char *tuya_local_key(const tuya_device_t *dev);
const char *tuya_host(const tuya_device_t *dev);
enum tuya_protocol tuya_protocol(const tuya_device_t *dev);
enum tuya_session_state tuya_session(const tuya_device_t *dev);
enum tuya_socket_state tuya_socket(const tuya_device_t *dev);
int tuya_connect_port(tuya_device_t *dev, const char *host, int port);
int tuya_connect_resume(tuya_device_t *dev);
int tuya_reconnect_rc(tuya_device_t *dev);
intptr_t tuya_fd(const tuya_device_t *dev);
enum { TUYA_DEFAULT_TIMEOUT_MS = 1000 };
int tuya_set_timeout(tuya_device_t *dev, int ms);
int tuya_set_retry(tuya_device_t *dev, int limit, int delay_ms);
int tuya_timeout(const tuya_device_t *dev);
int tuya_retry_limit(const tuya_device_t *dev);
int tuya_retry_delay(const tuya_device_t *dev);
int tuya_set_nonblocking(tuya_device_t *dev, int enable);
int tuya_set_poll_dps(tuya_device_t *dev, const uint16_t *dps, int n);
enum tuya_value_type { TUYA_VAL_NONE = 0, TUYA_VAL_BOOL = 1, TUYA_VAL_INT = 2, TUYA_VAL_STR = 3, TUYA_VAL_JSON = 4, TUYA_VAL_NUMBER = 5 };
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
enum { TUYA_MAX_FRAME = 4096 };
int tuya_frame_build(tuya_device_t *dev, enum tuya_command cmd, const char *payload, unsigned char *out, int cap);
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
]]

local F = {}
local C = ffi.load(os.getenv("SEATUYA_LIB") or
  (ffi.os == "OSX" and "libseatuya.dylib" or
   ffi.os == "Windows" and "seatuya.dll" or "libseatuya.so.0"))
F.C = C

-- the C callbacks set, kept while they are, freed when replaced
local kept = {}

local function _keep(what, h, cb)
  local k = what .. ":" .. tostring(ffi.cast("intptr_t", h))
  if kept[k] then kept[k]:free() end
  kept[k] = cb
end

-- a string the caller frees: copied, then freed
local function _take(p)
  if p == nil then return nil end
  local s = ffi.string(p)
  C.tuya_free_string(p)
  return s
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

F.TUYA_RECOMMENDED_BUFSIZE = 1024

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

-- ---- Tuya command types ----

-- ---- Protocol versions ----

-- ---- Session state ----

-- ---- Socket state ----

-- ---- Opaque device handle ----

-- ---- Lifecycle ----

-- a handle for a device, connected and its session negotiated
-- Deprecated: use tuya_open.
function F.tuya_create(device_id, address, local_key, version)
  local r = C.tuya_create(device_id, address, local_key, version)
  if r == nil then r = nil end
  return r
end

-- a handle for a device that speaks VERSION, not connected
-- Deprecated: use tuya_new.
function F.tuya_alloc(version)
  local r = C.tuya_alloc(version)
  if r == nil then r = nil end
  return r
end

-- disconnect and free the handle
-- Deprecated: use tuya_free.
function F.tuya_destroy(dev)
  C.tuya_destroy(dev)
end

-- ---- Credentials ----

-- set the device id and local key
function F.tuya_set_credentials(dev, device_id, local_key)
  local r = C.tuya_set_credentials(dev, device_id, local_key)
  return r
end

-- the device id set
-- Deprecated: use tuya_device_id.
function F.tuya_get_device_id(dev)
  local r = C.tuya_get_device_id(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the local key set
-- Deprecated: use tuya_local_key.
function F.tuya_get_local_key(dev)
  local r = C.tuya_get_local_key(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the address connected to
-- Deprecated: use tuya_host.
function F.tuya_get_ip(dev)
  local r = C.tuya_get_ip(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- ---- Connection ----

-- connect to the device at HOSTNAME, port 6668
-- Deprecated: use tuya_connect_port.
function F.tuya_connect(dev, hostname)
  local r = C.tuya_connect(dev, hostname)
  return r
end

-- close the connection
function F.tuya_disconnect(dev)
  C.tuya_disconnect(dev)
end

-- whether it is connected
-- Deprecated: use tuya_fd, -1 when not connected.
function F.tuya_is_connected(dev)
  local r = C.tuya_is_connected(dev)
  return r
end

-- connect again, and negotiate the session again in 3.4 and 3.5
-- Deprecated: use tuya_reconnect_rc.
function F.tuya_reconnect(dev)
  local r = C.tuya_reconnect(dev)
  return r
end

-- how many times a round trip retries
-- Deprecated: use tuya_set_retry.
function F.tuya_set_retry_limit(dev, limit)
  C.tuya_set_retry_limit(dev, limit)
end

-- the milliseconds between retries
-- Deprecated: use tuya_set_retry.
function F.tuya_set_retry_delay(dev, delay_ms)
  C.tuya_set_retry_delay(dev, delay_ms)
end

-- how many times a round trip retries
-- Deprecated: use tuya_retry_limit.
function F.tuya_get_retry_limit(dev)
  local r = C.tuya_get_retry_limit(dev)
  return r
end

-- the milliseconds between retries
-- Deprecated: use tuya_retry_delay.
function F.tuya_get_retry_delay(dev)
  local r = C.tuya_get_retry_delay(dev)
  return r
end

-- ---- Session negotiation (required for protocol 3.4+) ----

-- negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
-- Deprecated: tuya_connect_port negotiates.
function F.tuya_negotiate_session(dev, local_key)
  local r = C.tuya_negotiate_session(dev, local_key)
  return r
end

-- send the first message of the negotiation
-- Deprecated: tuya_connect_port negotiates.
function F.tuya_negotiate_session_start(dev, local_key)
  local r = C.tuya_negotiate_session_start(dev, local_key)
  return r
end

-- finish the negotiation with the device's answer
-- Deprecated: tuya_connect_port negotiates.
function F.tuya_negotiate_session_finalize(dev, buf, local_key)
  local _buf_s = tostring(buf)
  local _buf = ffi.new("unsigned char[?]", math.max(#_buf_s, 1))
  ffi.copy(_buf, _buf_s, #_buf_s)
  local r = C.tuya_negotiate_session_finalize(dev, _buf, #_buf_s, local_key)
  return r
end

-- ---- State queries ----

-- the protocol version
-- Deprecated: use tuya_protocol.
function F.tuya_get_protocol(dev)
  local r = C.tuya_get_protocol(dev)
  r = tonumber(r)
  return r
end

-- the state of the session
-- Deprecated: use tuya_session.
function F.tuya_get_session_state(dev)
  local r = C.tuya_get_session_state(dev)
  r = tonumber(r)
  return r
end

-- the state of the connection
-- Deprecated: use tuya_socket.
function F.tuya_get_socket_state(dev)
  local r = C.tuya_get_socket_state(dev)
  r = tonumber(r)
  return r
end

-- the last error of the connection, an errno value
-- Deprecated: use tuya_errno.
function F.tuya_get_last_error(dev)
  local r = C.tuya_get_last_error(dev)
  return r
end

-- the status code of the handle's last failing call, TUYA_OK when it succeeded
function F.tuya_errno(dev)
  local r = C.tuya_errno(dev)
  return r
end

-- ---- Async mode ----

-- make receives return at once when nothing is waiting
-- Deprecated: use tuya_set_nonblocking.
function F.tuya_set_async_mode(dev, async)
  C.tuya_set_async_mode(dev, async)
end

-- whether something is waiting to be read
-- Deprecated: use tuya_readable.
function F.tuya_is_socket_readable(dev)
  local r = C.tuya_is_socket_readable(dev)
  return r
end

-- whether the connection can be written
-- Deprecated: use tuya_writable.
function F.tuya_is_socket_writable(dev)
  local r = C.tuya_is_socket_writable(dev)
  return r
end

-- mark the session ready (async use, 3.4 and 3.5)
-- Deprecated: tuya_connect_port makes the session ready.
function F.tuya_set_session_ready(dev)
  local r = C.tuya_set_session_ready(dev)
  return r
end

-- ---- Message building and decoding ----

-- a frame for CMD carrying PAYLOAD, into BUF
-- Deprecated: use tuya_frame_build.
function F.tuya_build_message(dev, cmd, payload, key)
  local _buf = ffi.new("unsigned char[?]", 1024)
  local r = C.tuya_build_message(dev, _buf, cmd, payload, key)
  return r, (r > 0 and ffi.string(_buf, r) or "")
end

-- the payload of the frames in BUF
-- Deprecated: use tuya_frame_decode.
function F.tuya_decode_message(dev, buf, key)
  local _buf_s = tostring(buf)
  local _buf = ffi.new("unsigned char[?]", math.max(#_buf_s, 1))
  ffi.copy(_buf, _buf_s, #_buf_s)
  local r = C.tuya_decode_message(dev, _buf, #_buf_s, key)
  r = _take(r)
  return r
end

-- the JSON payload of CMD for a device
-- Deprecated: use tuya_frame_build with a NULL payload.
function F.tuya_generate_payload(dev, cmd, device_id, datapoints)
  local r = C.tuya_generate_payload(dev, cmd, device_id, datapoints)
  r = _take(r)
  return r
end

-- ---- Raw send/receive ----

-- send bytes as they are
-- Deprecated: use tuya_send_raw.
function F.tuya_send(dev, buf)
  local _buf_s = tostring(buf)
  local _buf = ffi.new("unsigned char[?]", math.max(#_buf_s, 1))
  ffi.copy(_buf, _buf_s, #_buf_s)
  local r = C.tuya_send(dev, _buf, #_buf_s)
  return r
end

-- receive bytes as they come
-- Deprecated: use tuya_recv_frame.
function F.tuya_receive(dev, maxsize, minsize)
  maxsize = maxsize or 4096
  local _buf_size = math.max(maxsize, 1)
  local _buf = ffi.new("unsigned char[?]", _buf_size)
  local r = C.tuya_receive(dev, _buf, _buf_size, minsize)
  return r, (r > 0 and ffi.string(_buf, r) or "")
end

-- ---- High-level round-trip operations ----

-- poll the data points named (device22 mode), or stop with NULL
function F.tuya_set_device22(dev, null_dps_json)
  C.tuya_set_device22(dev, null_dps_json)
end

-- whether device22 mode is on
function F.tuya_is_device22(dev)
  local r = C.tuya_is_device22(dev)
  return r
end

-- set data point DP to a boolean
-- Deprecated: use tuya_set_bool.
function F.tuya_set_value_bool(dev, dp, value)
  local r = C.tuya_set_value_bool(dev, dp, value)
  r = _take(r)
  return r
end

-- set data point DP to an integer
-- Deprecated: use tuya_set_int.
function F.tuya_set_value_int(dev, dp, value)
  local r = C.tuya_set_value_int(dev, dp, value)
  r = _take(r)
  return r
end

-- set data point DP to a string
-- Deprecated: use tuya_set_str.
function F.tuya_set_value_string(dev, dp, value)
  local r = C.tuya_set_value_string(dev, dp, value)
  r = _take(r)
  return r
end

-- set data point DP to a number
-- Deprecated: use tuya_set_double.
function F.tuya_set_value_float(dev, dp, value)
  local r = C.tuya_set_value_float(dev, dp, value)
  r = _take(r)
  return r
end

-- set the switch data point to true
-- Deprecated: use tuya_set_bool.
function F.tuya_turn_on(dev, switch_dp)
  local r = C.tuya_turn_on(dev, switch_dp)
  r = _take(r)
  return r
end

-- set the switch data point to false
-- Deprecated: use tuya_set_bool.
function F.tuya_turn_off(dev, switch_dp)
  local r = C.tuya_turn_off(dev, switch_dp)
  r = _take(r)
  return r
end

-- the device's data points
-- Deprecated: use tuya_refresh and the tuya_dp_* accessors.
function F.tuya_status(dev)
  local r = C.tuya_status(dev)
  r = _take(r)
  return r
end

-- send a heartbeat
-- Deprecated: use tuya_ping.
function F.tuya_heartbeat(dev)
  local r = C.tuya_heartbeat(dev)
  r = _take(r)
  return r
end

-- ---- Memory management ----

-- free a string the library returned to the caller
-- Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's.
function F.tuya_free_string(str)
  C.tuya_free_string(str)
end

-- ---- Configuration files ----

-- read seatuya.conf at PATH
function F.tuya_conf_load(path)
  local r = C.tuya_conf_load(path)
  if r == nil then r = nil end
  return r
end

-- read tinytuya.json at PATH
function F.tuya_conf_load_tinytuya(path)
  local r = C.tuya_conf_load_tinytuya(path)
  if r == nil then r = nil end
  return r
end

-- why the file was not read, or NULL
function F.tuya_conf_error(conf)
  local r = C.tuya_conf_error(conf)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the value of KEY in [TABLE]
function F.tuya_conf_get(conf, table, key)
  local r = C.tuya_conf_get(conf, table, key)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- free the handle
function F.tuya_conf_free(conf)
  C.tuya_conf_free(conf)
end

-- ---- Constants ----

-- ---- The 0.2.0 interface: rules ----

-- ---- Protocol names ----

-- a protocol version from its name, "3.1" to "3.5"
function F.tuya_protocol_parse(s)
  local _out = ffi.new("enum tuya_protocol[1]")
  local r = C.tuya_protocol_parse(s, _out)
  return r, tonumber(_out[0])
end

-- the name of a protocol version, "3.3"
function F.tuya_protocol_name(p)
  local r = C.tuya_protocol_name(p)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- ---- Handles ----

-- a new handle, not connected, into *out
function F.tuya_new(proto)
  local _out = ffi.new("tuya_device_t *[1]")
  local r = C.tuya_new(_out, proto)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- a new handle into *out, its credentials set, connected and negotiated
function F.tuya_open(device_id, host, local_key, proto)
  local _out = ffi.new("tuya_device_t *[1]")
  local r = C.tuya_open(_out, device_id, host, local_key, proto)
  return r, (_out[0] ~= nil and _out[0] or nil)
end

-- disconnect and free a handle
function F.tuya_free(dev)
  C.tuya_free(dev)
end

-- change the protocol of a handle that is not connected
function F.tuya_set_protocol(dev, proto)
  local r = C.tuya_set_protocol(dev, proto)
  return r
end

-- the device id
function F.tuya_device_id(dev)
  local r = C.tuya_device_id(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the local key
function F.tuya_local_key(dev)
  local r = C.tuya_local_key(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the host it connects to
function F.tuya_host(dev)
  local r = C.tuya_host(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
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

-- ---- Connection ----

-- connect to a host and port and negotiate the session
function F.tuya_connect_port(dev, host, port)
  local r = C.tuya_connect_port(dev, host, port)
  return r
end

-- carry on a non-blocking connect
function F.tuya_connect_resume(dev)
  local r = C.tuya_connect_resume(dev)
  return r
end

-- reconnect to the same host, with a status code
function F.tuya_reconnect_rc(dev)
  local r = C.tuya_reconnect_rc(dev)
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

-- ---- Poll set (device22) ----

-- the data points a device22 status query asks for
function F.tuya_set_poll_dps(dev, dps)
  local _dps_n = #dps
  local _dps = ffi.new("uint16_t[?]", math.max(_dps_n, 1))
  for i = 1, _dps_n do _dps[i - 1] = dps[i] end
  local r = C.tuya_set_poll_dps(dev, _dps, _dps_n)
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

-- the value at position i as text
function F.tuya_dp_str_at(dev, i)
  local r = C.tuya_dp_str_at(dev, i)
  r = r ~= nil and ffi.string(r) or nil
  return r
end

-- the data points as the device sent them, JSON
function F.tuya_status_json(dev)
  local r = C.tuya_status_json(dev)
  r = r ~= nil and ffi.string(r) or nil
  return r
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

-- add a number with a fraction to the batch
function F.tuya_write_double(dev, dp, value)
  local r = C.tuya_write_double(dev, dp, value)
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

-- write one number with a fraction
function F.tuya_set_double(dev, dp, value)
  local r = C.tuya_set_double(dev, dp, value)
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
function F.tuya_send_raw(dev, buf)
  local _buf_s = tostring(buf)
  local _buf = ffi.new("unsigned char[?]", math.max(#_buf_s, 1))
  ffi.copy(_buf, _buf_s, #_buf_s)
  local r = C.tuya_send_raw(dev, _buf, #_buf_s)
  return r
end

-- receive what bytes there are
function F.tuya_recv_raw(dev, cap)
  cap = cap or 4096
  local _buf_size = math.max(cap, 1)
  local _buf = ffi.new("unsigned char[?]", _buf_size)
  local r = C.tuya_recv_raw(dev, _buf, _buf_size)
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

-- A C call that may call back into Lua (the trace) must not be made from
-- compiled code; every call here waits on the network anyway, so none
-- of these wrappers is compiled.
if jit then
  for _, f in pairs(F) do
    if type(f) == "function" then jit.off(f) end
  end
end

return F
