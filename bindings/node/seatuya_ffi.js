// seatuya_ffi.js -- the raw layer of seatuya's JavaScript binding.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Every call of libseatuya (seatuya(3)) through koffi, under its C name;
// c.NAME is the bare C function.  The arguments are the C call's, except:
// an out argument is not passed but returned; bytes are passed as one
// Buffer or string (their length goes with them); a buffer the call fills
// is given by its size (default 4096) and returned as a Buffer; an array
// is passed as one Array.  A call with outputs returns [result, output,
// ...], or the output alone when it returns nothing.  A string the caller
// must free is copied and freed here.  The idiomatic layer is seatuya.js.

'use strict';

const koffi = require('koffi');

const lib = koffi.load(process.env.SEATUYA_LIB ||
  (process.platform === 'darwin' ? 'libseatuya.dylib' :
   process.platform === 'win32' ? 'seatuya.dll' : 'libseatuya.so.0'));
const c = {};

// callbacks, kept alive while they are set: "call address" -> registered
const CALLBACKS = new Map();
function _keep(call, handle, cb) {
  const k = call + ' ' + koffi.address(handle);
  const old = CALLBACKS.get(k);
  if (old) koffi.unregister(old);
  if (cb) CALLBACKS.set(k, cb); else CALLBACKS.delete(k);
}

// a Buffer of what the caller passed as bytes
function _bytes(v) {
  if (v == null) return Buffer.alloc(0);
  return Buffer.isBuffer(v) ? v : typeof v === 'string' ? Buffer.from(v) : Buffer.from(v);
}

// N bytes at P, copied
function _copy(p, n) {
  return n > 0 && p ? Buffer.from(koffi.decode(p, koffi.array('uint8_t', n))) : Buffer.alloc(0);
}

koffi.opaque('tuya_device_t');

koffi.opaque('tuya_conf_t');

c.tuya_free_string = lib.func('void tuya_free_string(void *)');

// a string the caller frees: copied, then freed
function _take(p) {
  if (p === null) return null;
  const s = koffi.decode(p, 'char', -1);
  c.tuya_free_string(p);
  return s;
}

// enum tuya_err
const TUYA_OK = 0;
const TUYA_ERR_INVAL = -1;
const TUYA_ERR_NOMEM = -2;
const TUYA_ERR_STATE = -3;
const TUYA_ERR_RESOLVE = -4;
const TUYA_ERR_CONNECT = -5;
const TUYA_ERR_TIMEOUT = -6;
const TUYA_ERR_IO = -7;
const TUYA_ERR_PROTOCOL = -8;
const TUYA_ERR_CRYPTO = -9;
const TUYA_ERR_SESSION = -10;
const TUYA_ERR_DEVICE = -11;
const TUYA_ERR_NOSPACE = -12;
const TUYA_ERR_AGAIN = -13;
const Err = Object.freeze({
  OK: 0,
  ERR_INVAL: -1,
  ERR_NOMEM: -2,
  ERR_STATE: -3,
  ERR_RESOLVE: -4,
  ERR_CONNECT: -5,
  ERR_TIMEOUT: -6,
  ERR_IO: -7,
  ERR_PROTOCOL: -8,
  ERR_CRYPTO: -9,
  ERR_SESSION: -10,
  ERR_DEVICE: -11,
  ERR_NOSPACE: -12,
  ERR_AGAIN: -13,
});

// enum tuya_command
const TUYA_CMD_UDP = 0;
const TUYA_CMD_AP_CONFIG = 1;
const TUYA_CMD_ACTIVE = 2;
const TUYA_CMD_BIND = 3;
const TUYA_CMD_RENAME_GW = 4;
const TUYA_CMD_RENAME_DEVICE = 5;
const TUYA_CMD_UNBIND = 6;
const TUYA_CMD_CONTROL = 7;
const TUYA_CMD_STATUS = 8;
const TUYA_CMD_HEART_BEAT = 9;
const TUYA_CMD_DP_QUERY = 10;
const TUYA_CMD_QUERY_WIFI = 11;
const TUYA_CMD_TOKEN_BIND = 12;
const TUYA_CMD_CONTROL_NEW = 13;
const TUYA_CMD_ENABLE_WIFI = 14;
const TUYA_CMD_DP_QUERY_NEW = 16;
const TUYA_CMD_SCENE_EXECUTE = 17;
const TUYA_CMD_UPDATEDPS = 18;
const TUYA_CMD_UDP_NEW = 19;
const TUYA_CMD_AP_CONFIG_NEW = 20;
const TUYA_CMD_GET_LOCAL_TIME = 28;
const TUYA_CMD_WEATHER_OPEN = 32;
const TUYA_CMD_WEATHER_DATA = 33;
const TUYA_CMD_STATE_UPLOAD_SYN = 34;
const TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
const TUYA_CMD_HEART_BEAT_STOP = 37;
const TUYA_CMD_STREAM_TRANS = 38;
const TUYA_CMD_GET_WIFI_STATUS = 43;
const TUYA_CMD_WIFI_CONNECT_TEST = 44;
const TUYA_CMD_GET_MAC = 45;
const TUYA_CMD_GET_IR_STATUS = 46;
const TUYA_CMD_IR_TX_RX_TEST = 47;
const TUYA_CMD_LAN_GW_ACTIVE = 240;
const TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
const TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
const TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
const TUYA_CMD_LAN_SCENE = 244;
const TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
const TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
const TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
const TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
const TUYA_CMD_LAN_REMOVE_GW = 249;
const TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
const TUYA_CMD_LAN_GW_UPDATE = 251;
const TUYA_CMD_LAN_SET_GW_CHANNEL = 252;
const Command = Object.freeze({
  UDP: 0,
  AP_CONFIG: 1,
  ACTIVE: 2,
  BIND: 3,
  RENAME_GW: 4,
  RENAME_DEVICE: 5,
  UNBIND: 6,
  CONTROL: 7,
  STATUS: 8,
  HEART_BEAT: 9,
  DP_QUERY: 10,
  QUERY_WIFI: 11,
  TOKEN_BIND: 12,
  CONTROL_NEW: 13,
  ENABLE_WIFI: 14,
  DP_QUERY_NEW: 16,
  SCENE_EXECUTE: 17,
  UPDATEDPS: 18,
  UDP_NEW: 19,
  AP_CONFIG_NEW: 20,
  GET_LOCAL_TIME: 28,
  WEATHER_OPEN: 32,
  WEATHER_DATA: 33,
  STATE_UPLOAD_SYN: 34,
  STATE_UPLOAD_SYN_RECV: 35,
  HEART_BEAT_STOP: 37,
  STREAM_TRANS: 38,
  GET_WIFI_STATUS: 43,
  WIFI_CONNECT_TEST: 44,
  GET_MAC: 45,
  GET_IR_STATUS: 46,
  IR_TX_RX_TEST: 47,
  LAN_GW_ACTIVE: 240,
  LAN_SUB_DEV_REQUEST: 241,
  LAN_DELETE_SUB_DEV: 242,
  LAN_REPORT_SUB_DEV: 243,
  LAN_SCENE: 244,
  LAN_PUBLISH_CLOUD_CONFIG: 245,
  LAN_PUBLISH_APP_CONFIG: 246,
  LAN_EXPORT_APP_CONFIG: 247,
  LAN_PUBLISH_SCENE_PANEL: 248,
  LAN_REMOVE_GW: 249,
  LAN_CHECK_GW_UPDATE: 250,
  LAN_GW_UPDATE: 251,
  LAN_SET_GW_CHANNEL: 252,
});

// enum tuya_protocol
const TUYA_PROTO_V31 = 0;
const TUYA_PROTO_V33 = 1;
const TUYA_PROTO_V34 = 2;
const TUYA_PROTO_V35 = 3;
const Protocol = Object.freeze({
  V31: 0,
  V33: 1,
  V34: 2,
  V35: 3,
});

// enum tuya_session_state
const TUYA_SESSION_INVALID = 0;
const TUYA_SESSION_STARTING = 1;
const TUYA_SESSION_FINALIZING = 2;
const TUYA_SESSION_ESTABLISHED = 3;
const SessionState = Object.freeze({
  INVALID: 0,
  STARTING: 1,
  FINALIZING: 2,
  ESTABLISHED: 3,
});

// enum tuya_socket_state
const TUYA_SOCK_NO_SUCH_HOST = 0;
const TUYA_SOCK_NO_SOCK_AVAIL = 1;
const TUYA_SOCK_FAILED = 2;
const TUYA_SOCK_DISCONNECTED = 3;
const TUYA_SOCK_CONNECTING = 4;
const TUYA_SOCK_CONNECTED = 5;
const TUYA_SOCK_READY = 6;
const TUYA_SOCK_RECEIVING = 7;
const SocketState = Object.freeze({
  NO_SUCH_HOST: 0,
  NO_SOCK_AVAIL: 1,
  FAILED: 2,
  DISCONNECTED: 3,
  CONNECTING: 4,
  CONNECTED: 5,
  READY: 6,
  RECEIVING: 7,
});

const TUYA_DEFAULT_PORT = 6668;

const TUYA_RECOMMENDED_BUFSIZE = 1024;

const TUYA_DEFAULT_RETRY_LIMIT = 5;

const TUYA_DEFAULT_RETRY_DELAY_MS = 100;

const TUYA_DEFAULT_TIMEOUT_MS = 1000;

// enum tuya_value_type
const TUYA_VAL_NONE = 0;
const TUYA_VAL_BOOL = 1;
const TUYA_VAL_INT = 2;
const TUYA_VAL_STR = 3;
const TUYA_VAL_JSON = 4;
const TUYA_VAL_NUMBER = 5;
const ValueType = Object.freeze({
  NONE: 0,
  BOOL: 1,
  INT: 2,
  STR: 3,
  JSON: 4,
  NUMBER: 5,
});

const TUYA_MAX_FRAME = 4096;

/** told of each frame sent or received */
koffi.proto('void tuya_trace_fn(void *, int, const uint8_t *, int)');

/* a JavaScript function as a tuya_trace_fn (null: NULL); bytes come as a Buffer */
function _tuya_trace_fn(fn) {
  if (fn == null) return null;
  return koffi.register((ctx, tx, buf, len) => fn(ctx, tx, _copy(buf, len)), koffi.pointer('tuya_trace_fn'));
}

// ---- Version ----

c.tuya_version = lib.func('const char *tuya_version()');

/** the library's version, "0.2.0" */
function tuya_version() {
  let r = c.tuya_version();
  return r;
}

c.tuya_abi_version = lib.func('int tuya_abi_version()');

/** the ABI generation, raised only when a symbol changes meaning or goes */
function tuya_abi_version() {
  let r = c.tuya_abi_version();
  return r;
}

// ---- Status codes ----

c.tuya_errstr = lib.func('const char *tuya_errstr(int)');

/** the words for a status code */
function tuya_errstr(err) {
  let r = c.tuya_errstr(err);
  return r;
}

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Lifecycle ----

c.tuya_create = lib.func('tuya_device_t *tuya_create(const char *, const char *, const char *, const char *)');

/** a handle for a device, connected and its session negotiated
 * @deprecated use tuya_open. */
function tuya_create(device_id, address, local_key, version) {
  let r = c.tuya_create(device_id, address, local_key, version);
  if (r === null) return null;
  return r;
}

c.tuya_alloc = lib.func('tuya_device_t *tuya_alloc(const char *)');

/** a handle for a device that speaks VERSION, not connected
 * @deprecated use tuya_new. */
function tuya_alloc(version) {
  let r = c.tuya_alloc(version);
  if (r === null) return null;
  return r;
}

c.tuya_destroy = lib.func('void tuya_destroy(tuya_device_t *)');

/** disconnect and free the handle
 * @deprecated use tuya_free. */
function tuya_destroy(dev) {
  c.tuya_destroy(dev);
}

// ---- Credentials ----

c.tuya_set_credentials = lib.func('int tuya_set_credentials(tuya_device_t *, const char *, const char *)');

/** set the device id and local key */
function tuya_set_credentials(dev, device_id, local_key) {
  let r = c.tuya_set_credentials(dev, device_id, local_key);
  return r;
}

c.tuya_get_device_id = lib.func('const char *tuya_get_device_id(tuya_device_t *)');

/** the device id set
 * @deprecated use tuya_device_id. */
function tuya_get_device_id(dev) {
  let r = c.tuya_get_device_id(dev);
  return r;
}

c.tuya_get_local_key = lib.func('const char *tuya_get_local_key(tuya_device_t *)');

/** the local key set
 * @deprecated use tuya_local_key. */
function tuya_get_local_key(dev) {
  let r = c.tuya_get_local_key(dev);
  return r;
}

c.tuya_get_ip = lib.func('const char *tuya_get_ip(tuya_device_t *)');

/** the address connected to
 * @deprecated use tuya_host. */
function tuya_get_ip(dev) {
  let r = c.tuya_get_ip(dev);
  return r;
}

// ---- Connection ----

c.tuya_connect = lib.func('bool tuya_connect(tuya_device_t *, const char *)');

/** connect to the device at HOSTNAME, port 6668
 * @deprecated use tuya_connect_port. */
function tuya_connect(dev, hostname) {
  let r = c.tuya_connect(dev, hostname);
  return r;
}

c.tuya_disconnect = lib.func('void tuya_disconnect(tuya_device_t *)');

/** close the connection */
function tuya_disconnect(dev) {
  c.tuya_disconnect(dev);
}

c.tuya_is_connected = lib.func('bool tuya_is_connected(tuya_device_t *)');

/** whether it is connected
 * @deprecated use tuya_fd, -1 when not connected. */
function tuya_is_connected(dev) {
  let r = c.tuya_is_connected(dev);
  return r;
}

c.tuya_reconnect = lib.func('bool tuya_reconnect(tuya_device_t *)');

/** connect again, and negotiate the session again in 3.4 and 3.5
 * @deprecated use tuya_reconnect_rc. */
function tuya_reconnect(dev) {
  let r = c.tuya_reconnect(dev);
  return r;
}

c.tuya_set_retry_limit = lib.func('void tuya_set_retry_limit(tuya_device_t *, int)');

/** how many times a round trip retries
 * @deprecated use tuya_set_retry. */
function tuya_set_retry_limit(dev, limit) {
  c.tuya_set_retry_limit(dev, limit);
}

c.tuya_set_retry_delay = lib.func('void tuya_set_retry_delay(tuya_device_t *, int)');

/** the milliseconds between retries
 * @deprecated use tuya_set_retry. */
function tuya_set_retry_delay(dev, delay_ms) {
  c.tuya_set_retry_delay(dev, delay_ms);
}

c.tuya_get_retry_limit = lib.func('int tuya_get_retry_limit(tuya_device_t *)');

/** how many times a round trip retries
 * @deprecated use tuya_retry_limit. */
function tuya_get_retry_limit(dev) {
  let r = c.tuya_get_retry_limit(dev);
  return r;
}

c.tuya_get_retry_delay = lib.func('int tuya_get_retry_delay(tuya_device_t *)');

/** the milliseconds between retries
 * @deprecated use tuya_retry_delay. */
function tuya_get_retry_delay(dev) {
  let r = c.tuya_get_retry_delay(dev);
  return r;
}

// ---- Session negotiation (required for protocol 3.4+) ----

c.tuya_negotiate_session = lib.func('bool tuya_negotiate_session(tuya_device_t *, const char *)');

/** negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
 * @deprecated tuya_connect_port negotiates. */
function tuya_negotiate_session(dev, local_key) {
  let r = c.tuya_negotiate_session(dev, local_key);
  return r;
}

c.tuya_negotiate_session_start = lib.func('bool tuya_negotiate_session_start(tuya_device_t *, const char *)');

/** send the first message of the negotiation
 * @deprecated tuya_connect_port negotiates. */
function tuya_negotiate_session_start(dev, local_key) {
  let r = c.tuya_negotiate_session_start(dev, local_key);
  return r;
}

c.tuya_negotiate_session_finalize = lib.func('bool tuya_negotiate_session_finalize(tuya_device_t *, uint8_t *, int, const char *)');

/** finish the negotiation with the device's answer
 * @deprecated tuya_connect_port negotiates. */
function tuya_negotiate_session_finalize(dev, buf, local_key) {
  const _buf = _bytes(buf);
  let r = c.tuya_negotiate_session_finalize(dev, _buf, _buf.length, local_key);
  return r;
}

// ---- State queries ----

c.tuya_get_protocol = lib.func('int tuya_get_protocol(tuya_device_t *)');

/** the protocol version
 * @deprecated use tuya_protocol. */
function tuya_get_protocol(dev) {
  let r = c.tuya_get_protocol(dev);
  return r;
}

c.tuya_get_session_state = lib.func('int tuya_get_session_state(tuya_device_t *)');

/** the state of the session
 * @deprecated use tuya_session. */
function tuya_get_session_state(dev) {
  let r = c.tuya_get_session_state(dev);
  return r;
}

c.tuya_get_socket_state = lib.func('int tuya_get_socket_state(tuya_device_t *)');

/** the state of the connection
 * @deprecated use tuya_socket. */
function tuya_get_socket_state(dev) {
  let r = c.tuya_get_socket_state(dev);
  return r;
}

c.tuya_get_last_error = lib.func('int tuya_get_last_error(tuya_device_t *)');

/** the last error of the connection, an errno value
 * @deprecated use tuya_errno. */
function tuya_get_last_error(dev) {
  let r = c.tuya_get_last_error(dev);
  return r;
}

c.tuya_errno = lib.func('int tuya_errno(const tuya_device_t *)');

/** the status code of the handle's last failing call, TUYA_OK when it succeeded */
function tuya_errno(dev) {
  let r = c.tuya_errno(dev);
  return r;
}

// ---- Async mode ----

c.tuya_set_async_mode = lib.func('void tuya_set_async_mode(tuya_device_t *, bool)');

/** make receives return at once when nothing is waiting
 * @deprecated use tuya_set_nonblocking. */
function tuya_set_async_mode(dev, async) {
  c.tuya_set_async_mode(dev, async);
}

c.tuya_is_socket_readable = lib.func('bool tuya_is_socket_readable(tuya_device_t *)');

/** whether something is waiting to be read
 * @deprecated use tuya_readable. */
function tuya_is_socket_readable(dev) {
  let r = c.tuya_is_socket_readable(dev);
  return r;
}

c.tuya_is_socket_writable = lib.func('bool tuya_is_socket_writable(tuya_device_t *)');

/** whether the connection can be written
 * @deprecated use tuya_writable. */
function tuya_is_socket_writable(dev) {
  let r = c.tuya_is_socket_writable(dev);
  return r;
}

c.tuya_set_session_ready = lib.func('bool tuya_set_session_ready(tuya_device_t *)');

/** mark the session ready (async use, 3.4 and 3.5)
 * @deprecated tuya_connect_port makes the session ready. */
function tuya_set_session_ready(dev) {
  let r = c.tuya_set_session_ready(dev);
  return r;
}

// ---- Message building and decoding ----

c.tuya_build_message = lib.func('int tuya_build_message(tuya_device_t *, uint8_t *, int, const char *, const char *)');

/** a frame for CMD carrying PAYLOAD, into BUF
 * @deprecated use tuya_frame_build. */
function tuya_build_message(dev, cmd, payload, key) {
  const _buf = Buffer.alloc(1024);
  let r = c.tuya_build_message(dev, _buf, cmd, payload, key);
  return [r, (r > 0 ? Buffer.from(_buf.subarray(0, r)) : Buffer.alloc(0))];
}

c.tuya_decode_message = lib.func('void *tuya_decode_message(tuya_device_t *, uint8_t *, int, const char *)');

/** the payload of the frames in BUF
 * @deprecated use tuya_frame_decode. */
function tuya_decode_message(dev, buf, key) {
  const _buf = _bytes(buf);
  let r = c.tuya_decode_message(dev, _buf, _buf.length, key);
  r = _take(r);
  return r;
}

c.tuya_generate_payload = lib.func('void *tuya_generate_payload(tuya_device_t *, int, const char *, const char *)');

/** the JSON payload of CMD for a device
 * @deprecated use tuya_frame_build with a NULL payload. */
function tuya_generate_payload(dev, cmd, device_id, datapoints) {
  let r = c.tuya_generate_payload(dev, cmd, device_id, datapoints);
  r = _take(r);
  return r;
}

// ---- Raw send/receive ----

c.tuya_send = lib.func('int tuya_send(tuya_device_t *, uint8_t *, int)');

/** send bytes as they are
 * @deprecated use tuya_send_raw. */
function tuya_send(dev, buf) {
  const _buf = _bytes(buf);
  let r = c.tuya_send(dev, _buf, _buf.length);
  return r;
}

c.tuya_receive = lib.func('int tuya_receive(tuya_device_t *, uint8_t *, int, int)');

/** receive bytes as they come
 * @deprecated use tuya_recv_frame. */
function tuya_receive(dev, maxsize, minsize) {
  const _buf = Buffer.alloc(Math.max(Number(maxsize), 1));
  let r = c.tuya_receive(dev, _buf, _buf.length, minsize);
  return [r, (r > 0 ? Buffer.from(_buf.subarray(0, r)) : Buffer.alloc(0))];
}

// ---- High-level round-trip operations ----

c.tuya_set_device22 = lib.func('void tuya_set_device22(tuya_device_t *, const char *)');

/** poll the data points named (device22 mode), or stop with NULL */
function tuya_set_device22(dev, null_dps_json) {
  c.tuya_set_device22(dev, null_dps_json);
}

c.tuya_is_device22 = lib.func('bool tuya_is_device22(const tuya_device_t *)');

/** whether device22 mode is on */
function tuya_is_device22(dev) {
  let r = c.tuya_is_device22(dev);
  return r;
}

c.tuya_set_value_bool = lib.func('void *tuya_set_value_bool(tuya_device_t *, int, bool)');

/** set data point DP to a boolean
 * @deprecated use tuya_set_bool. */
function tuya_set_value_bool(dev, dp, value) {
  let r = c.tuya_set_value_bool(dev, dp, value);
  r = _take(r);
  return r;
}

c.tuya_set_value_int = lib.func('void *tuya_set_value_int(tuya_device_t *, int, int)');

/** set data point DP to an integer
 * @deprecated use tuya_set_int. */
function tuya_set_value_int(dev, dp, value) {
  let r = c.tuya_set_value_int(dev, dp, value);
  r = _take(r);
  return r;
}

c.tuya_set_value_string = lib.func('void *tuya_set_value_string(tuya_device_t *, int, const char *)');

/** set data point DP to a string
 * @deprecated use tuya_set_str. */
function tuya_set_value_string(dev, dp, value) {
  let r = c.tuya_set_value_string(dev, dp, value);
  r = _take(r);
  return r;
}

c.tuya_set_value_float = lib.func('void *tuya_set_value_float(tuya_device_t *, int, double)');

/** set data point DP to a number
 * @deprecated use tuya_set_double. */
function tuya_set_value_float(dev, dp, value) {
  let r = c.tuya_set_value_float(dev, dp, value);
  r = _take(r);
  return r;
}

c.tuya_turn_on = lib.func('void *tuya_turn_on(tuya_device_t *, int)');

/** set the switch data point to true
 * @deprecated use tuya_set_bool. */
function tuya_turn_on(dev, switch_dp) {
  let r = c.tuya_turn_on(dev, switch_dp);
  r = _take(r);
  return r;
}

c.tuya_turn_off = lib.func('void *tuya_turn_off(tuya_device_t *, int)');

/** set the switch data point to false
 * @deprecated use tuya_set_bool. */
function tuya_turn_off(dev, switch_dp) {
  let r = c.tuya_turn_off(dev, switch_dp);
  r = _take(r);
  return r;
}

c.tuya_status = lib.func('void *tuya_status(tuya_device_t *)');

/** the device's data points
 * @deprecated use tuya_refresh and the tuya_dp_* accessors. */
function tuya_status(dev) {
  let r = c.tuya_status(dev);
  r = _take(r);
  return r;
}

c.tuya_heartbeat = lib.func('void *tuya_heartbeat(tuya_device_t *)');

/** send a heartbeat
 * @deprecated use tuya_ping. */
function tuya_heartbeat(dev) {
  let r = c.tuya_heartbeat(dev);
  r = _take(r);
  return r;
}

// ---- Memory management ----

/** free a string the library returned to the caller */
function tuya_free_string(str) {
  c.tuya_free_string(str);
}

// ---- Configuration files ----

c.tuya_conf_load = lib.func('tuya_conf_t *tuya_conf_load(const char *)');

/** read seatuya.conf at PATH */
function tuya_conf_load(path) {
  let r = c.tuya_conf_load(path);
  if (r === null) return null;
  return r;
}

c.tuya_conf_load_tinytuya = lib.func('tuya_conf_t *tuya_conf_load_tinytuya(const char *)');

/** read tinytuya.json at PATH */
function tuya_conf_load_tinytuya(path) {
  let r = c.tuya_conf_load_tinytuya(path);
  if (r === null) return null;
  return r;
}

c.tuya_conf_error = lib.func('const char *tuya_conf_error(const tuya_conf_t *)');

/** why the file was not read, or NULL */
function tuya_conf_error(conf) {
  let r = c.tuya_conf_error(conf);
  return r;
}

c.tuya_conf_get = lib.func('const char *tuya_conf_get(const tuya_conf_t *, const char *, const char *)');

/** the value of KEY in [TABLE] */
function tuya_conf_get(conf, table, key) {
  let r = c.tuya_conf_get(conf, table, key);
  return r;
}

c.tuya_conf_free = lib.func('void tuya_conf_free(tuya_conf_t *)');

/** free the handle */
function tuya_conf_free(conf) {
  c.tuya_conf_free(conf);
}

// ---- Constants ----

// ---- The 0.2.0 interface: rules ----

// ---- Protocol names ----

c.tuya_protocol_parse = lib.func('int tuya_protocol_parse(const char *, _Out_ int *)');

/** a protocol version from its name, "3.1" to "3.5" */
function tuya_protocol_parse(s) {
  const _out = [null];
  let r = c.tuya_protocol_parse(s, _out);
  return [r, _out[0]];
}

c.tuya_protocol_name = lib.func('const char *tuya_protocol_name(int)');

/** the name of a protocol version, "3.3" */
function tuya_protocol_name(p) {
  let r = c.tuya_protocol_name(p);
  return r;
}

// ---- Handles ----

c.tuya_new = lib.func('int tuya_new(_Out_ tuya_device_t **, int)');

/** a new handle, not connected, into *out */
function tuya_new(proto) {
  const _out = [null];
  let r = c.tuya_new(_out, proto);
  return [r, _out[0]];
}

c.tuya_open = lib.func('int tuya_open(_Out_ tuya_device_t **, const char *, const char *, const char *, int)');

/** a new handle into *out, its credentials set, connected and negotiated */
function tuya_open(device_id, host, local_key, proto) {
  const _out = [null];
  let r = c.tuya_open(_out, device_id, host, local_key, proto);
  return [r, _out[0]];
}

c.tuya_free = lib.func('void tuya_free(tuya_device_t *)');

/** disconnect and free a handle */
function tuya_free(dev) {
  c.tuya_free(dev);
}

c.tuya_set_protocol = lib.func('int tuya_set_protocol(tuya_device_t *, int)');

/** change the protocol of a handle that is not connected */
function tuya_set_protocol(dev, proto) {
  let r = c.tuya_set_protocol(dev, proto);
  return r;
}

c.tuya_device_id = lib.func('const char *tuya_device_id(const tuya_device_t *)');

/** the device id */
function tuya_device_id(dev) {
  let r = c.tuya_device_id(dev);
  return r;
}

c.tuya_local_key = lib.func('const char *tuya_local_key(const tuya_device_t *)');

/** the local key */
function tuya_local_key(dev) {
  let r = c.tuya_local_key(dev);
  return r;
}

c.tuya_host = lib.func('const char *tuya_host(const tuya_device_t *)');

/** the host it connects to */
function tuya_host(dev) {
  let r = c.tuya_host(dev);
  return r;
}

c.tuya_protocol = lib.func('int tuya_protocol(const tuya_device_t *)');

/** the protocol version */
function tuya_protocol(dev) {
  let r = c.tuya_protocol(dev);
  return r;
}

c.tuya_session = lib.func('int tuya_session(const tuya_device_t *)');

/** the state of the session */
function tuya_session(dev) {
  let r = c.tuya_session(dev);
  return r;
}

c.tuya_socket = lib.func('int tuya_socket(const tuya_device_t *)');

/** the state of the socket */
function tuya_socket(dev) {
  let r = c.tuya_socket(dev);
  return r;
}

// ---- Connection ----

c.tuya_connect_port = lib.func('int tuya_connect_port(tuya_device_t *, const char *, int)');

/** connect to a host and port and negotiate the session */
function tuya_connect_port(dev, host, port) {
  let r = c.tuya_connect_port(dev, host, port);
  return r;
}

c.tuya_connect_resume = lib.func('int tuya_connect_resume(tuya_device_t *)');

/** carry on a non-blocking connect */
function tuya_connect_resume(dev) {
  let r = c.tuya_connect_resume(dev);
  return r;
}

c.tuya_reconnect_rc = lib.func('int tuya_reconnect_rc(tuya_device_t *)');

/** reconnect to the same host, with a status code */
function tuya_reconnect_rc(dev) {
  let r = c.tuya_reconnect_rc(dev);
  return r;
}

c.tuya_fd = lib.func('intptr_t tuya_fd(const tuya_device_t *)');

/** the socket, for an event loop; -1 when not connected */
function tuya_fd(dev) {
  let r = c.tuya_fd(dev);
  return r;
}

// ---- Timing and retry ----

c.tuya_set_timeout = lib.func('int tuya_set_timeout(tuya_device_t *, int)');

/** the deadline of a round trip, in milliseconds */
function tuya_set_timeout(dev, ms) {
  let r = c.tuya_set_timeout(dev, ms);
  return r;
}

c.tuya_set_retry = lib.func('int tuya_set_retry(tuya_device_t *, int, int)');

/** how often, and how far apart, a failed exchange is retried */
function tuya_set_retry(dev, limit, delay_ms) {
  let r = c.tuya_set_retry(dev, limit, delay_ms);
  return r;
}

c.tuya_timeout = lib.func('int tuya_timeout(const tuya_device_t *)');

/** the deadline of a round trip, in milliseconds */
function tuya_timeout(dev) {
  let r = c.tuya_timeout(dev);
  return r;
}

c.tuya_retry_limit = lib.func('int tuya_retry_limit(const tuya_device_t *)');

/** how often a failed exchange is retried */
function tuya_retry_limit(dev) {
  let r = c.tuya_retry_limit(dev);
  return r;
}

c.tuya_retry_delay = lib.func('int tuya_retry_delay(const tuya_device_t *)');

/** the milliseconds between retries */
function tuya_retry_delay(dev) {
  let r = c.tuya_retry_delay(dev);
  return r;
}

c.tuya_set_nonblocking = lib.func('int tuya_set_nonblocking(tuya_device_t *, int)');

/** non-blocking mode on (1) or off (0) */
function tuya_set_nonblocking(dev, enable) {
  let r = c.tuya_set_nonblocking(dev, enable);
  return r;
}

// ---- Poll set (device22) ----

c.tuya_set_poll_dps = lib.func('int tuya_set_poll_dps(tuya_device_t *, const uint16_t *, int)');

/** the data points a device22 status query asks for */
function tuya_set_poll_dps(dev, dps) {
  const _dps = Uint16Array.from(dps || []);
  let r = c.tuya_set_poll_dps(dev, _dps, _dps.length);
  return r;
}

// ---- Data points ----

c.tuya_refresh = lib.func('int tuya_refresh(tuya_device_t *)');

/** ask the device for its data points and keep them on the handle */
function tuya_refresh(dev) {
  let r = c.tuya_refresh(dev);
  return r;
}

c.tuya_ping = lib.func('int tuya_ping(tuya_device_t *)');

/** a heartbeat: whether the device answers */
function tuya_ping(dev) {
  let r = c.tuya_ping(dev);
  return r;
}

c.tuya_dp_count = lib.func('int tuya_dp_count(const tuya_device_t *)');

/** how many data points the handle holds */
function tuya_dp_count(dev) {
  let r = c.tuya_dp_count(dev);
  return r;
}

c.tuya_dp_index = lib.func('int tuya_dp_index(const tuya_device_t *, uint16_t)');

/** the position of data point dp, or -1 */
function tuya_dp_index(dev, dp) {
  let r = c.tuya_dp_index(dev, dp);
  return r;
}

c.tuya_dp_id_at = lib.func('uint16_t tuya_dp_id_at(const tuya_device_t *, int)');

/** the id of the data point at position i */
function tuya_dp_id_at(dev, i) {
  let r = c.tuya_dp_id_at(dev, i);
  return r;
}

c.tuya_dp_type_at = lib.func('int tuya_dp_type_at(const tuya_device_t *, int)');

/** the kind of the value at position i, enum tuya_value_type */
function tuya_dp_type_at(dev, i) {
  let r = c.tuya_dp_type_at(dev, i);
  return r;
}

c.tuya_dp_int_at = lib.func('int32_t tuya_dp_int_at(const tuya_device_t *, int)');

/** the value at position i, a bool or int */
function tuya_dp_int_at(dev, i) {
  let r = c.tuya_dp_int_at(dev, i);
  return r;
}

c.tuya_dp_str_at = lib.func('const char *tuya_dp_str_at(const tuya_device_t *, int)');

/** the value at position i as text */
function tuya_dp_str_at(dev, i) {
  let r = c.tuya_dp_str_at(dev, i);
  return r;
}

c.tuya_status_json = lib.func('const char *tuya_status_json(const tuya_device_t *)');

/** the data points as the device sent them, JSON */
function tuya_status_json(dev) {
  let r = c.tuya_status_json(dev);
  return r;
}

// ---- Writing data points ----

c.tuya_write_begin = lib.func('int tuya_write_begin(tuya_device_t *)');

/** open a batch of writes */
function tuya_write_begin(dev) {
  let r = c.tuya_write_begin(dev);
  return r;
}

c.tuya_write_bool = lib.func('int tuya_write_bool(tuya_device_t *, uint16_t, int)');

/** add a bool (0 or 1) to the batch */
function tuya_write_bool(dev, dp, value) {
  let r = c.tuya_write_bool(dev, dp, value);
  return r;
}

c.tuya_write_int = lib.func('int tuya_write_int(tuya_device_t *, uint16_t, int32_t)');

/** add an integer to the batch */
function tuya_write_int(dev, dp, value) {
  let r = c.tuya_write_int(dev, dp, value);
  return r;
}

c.tuya_write_str = lib.func('int tuya_write_str(tuya_device_t *, uint16_t, const char *)');

/** add a string to the batch */
function tuya_write_str(dev, dp, value) {
  let r = c.tuya_write_str(dev, dp, value);
  return r;
}

c.tuya_write_double = lib.func('int tuya_write_double(tuya_device_t *, uint16_t, double)');

/** add a number with a fraction to the batch */
function tuya_write_double(dev, dp, value) {
  let r = c.tuya_write_double(dev, dp, value);
  return r;
}

c.tuya_write_commit = lib.func('int tuya_write_commit(tuya_device_t *)');

/** send the batch in one frame and keep the answer */
function tuya_write_commit(dev) {
  let r = c.tuya_write_commit(dev);
  return r;
}

c.tuya_write_abort = lib.func('void tuya_write_abort(tuya_device_t *)');

/** drop the batch */
function tuya_write_abort(dev) {
  c.tuya_write_abort(dev);
}

c.tuya_set_bool = lib.func('int tuya_set_bool(tuya_device_t *, uint16_t, int)');

/** write one bool (0 or 1) */
function tuya_set_bool(dev, dp, value) {
  let r = c.tuya_set_bool(dev, dp, value);
  return r;
}

c.tuya_set_int = lib.func('int tuya_set_int(tuya_device_t *, uint16_t, int32_t)');

/** write one integer */
function tuya_set_int(dev, dp, value) {
  let r = c.tuya_set_int(dev, dp, value);
  return r;
}

c.tuya_set_str = lib.func('int tuya_set_str(tuya_device_t *, uint16_t, const char *)');

/** write one string */
function tuya_set_str(dev, dp, value) {
  let r = c.tuya_set_str(dev, dp, value);
  return r;
}

c.tuya_set_double = lib.func('int tuya_set_double(tuya_device_t *, uint16_t, double)');

/** write one number with a fraction */
function tuya_set_double(dev, dp, value) {
  let r = c.tuya_set_double(dev, dp, value);
  return r;
}

// ---- Raw frames ----

c.tuya_frame_build = lib.func('int tuya_frame_build(tuya_device_t *, int, const char *, uint8_t *, int)');

/** an encrypted frame for a command, into the caller's buffer */
function tuya_frame_build(dev, cmd, payload, cap = 4096) {
  const _out = Buffer.alloc(Math.max(Number(cap), 1));
  let r = c.tuya_frame_build(dev, cmd, payload, _out, _out.length);
  return [r, (r > 0 ? Buffer.from(_out.subarray(0, r)) : Buffer.alloc(0))];
}

c.tuya_frame_decode = lib.func('int tuya_frame_decode(tuya_device_t *, const uint8_t *, int)');

/** decrypt a received frame and keep its data points */
function tuya_frame_decode(dev, in_) {
  const _in = _bytes(in_);
  let r = c.tuya_frame_decode(dev, _in, _in.length);
  return r;
}

c.tuya_send_raw = lib.func('int tuya_send_raw(tuya_device_t *, const uint8_t *, int)');

/** send bytes as they are */
function tuya_send_raw(dev, buf) {
  const _buf = _bytes(buf);
  let r = c.tuya_send_raw(dev, _buf, _buf.length);
  return r;
}

c.tuya_recv_raw = lib.func('int tuya_recv_raw(tuya_device_t *, uint8_t *, int)');

/** receive what bytes there are */
function tuya_recv_raw(dev, cap = 4096) {
  const _buf = Buffer.alloc(Math.max(Number(cap), 1));
  let r = c.tuya_recv_raw(dev, _buf, _buf.length);
  return [r, (r > 0 ? Buffer.from(_buf.subarray(0, r)) : Buffer.alloc(0))];
}

c.tuya_recv_frame = lib.func('int tuya_recv_frame(tuya_device_t *, uint8_t *, int, int)');

/** receive one whole frame */
function tuya_recv_frame(dev, cap, minsize) {
  const _buf = Buffer.alloc(Math.max(Number(cap), 1));
  let r = c.tuya_recv_frame(dev, _buf, _buf.length, minsize);
  return [r, (r > 0 ? Buffer.from(_buf.subarray(0, r)) : Buffer.alloc(0))];
}

c.tuya_readable = lib.func('int tuya_readable(const tuya_device_t *)');

/** 1 when a receive would not wait */
function tuya_readable(dev) {
  let r = c.tuya_readable(dev);
  return r;
}

c.tuya_writable = lib.func('int tuya_writable(const tuya_device_t *)');

/** 1 when a send would not wait */
function tuya_writable(dev) {
  let r = c.tuya_writable(dev);
  return r;
}

c.tuya_set_trace = lib.func('void tuya_set_trace(tuya_device_t *, tuya_trace_fn *, void *)');

/** a function told of every frame, for debugging */
function tuya_set_trace(dev, cb, ctx) {
  const _cb = _tuya_trace_fn(cb);
  c.tuya_set_trace(dev, _cb, ctx);
  _keep('tuya_set_trace', dev, _cb);
}

// ---- The handshake, step by step ----

c.tuya_connect_tcp = lib.func('int tuya_connect_tcp(tuya_device_t *, const char *, int)');

/** connect to a host and port without the handshake */
function tuya_connect_tcp(dev, host, port) {
  let r = c.tuya_connect_tcp(dev, host, port);
  return r;
}

c.tuya_session_begin = lib.func('int tuya_session_begin(tuya_device_t *)');

/** send the handshake's opening frame */
function tuya_session_begin(dev) {
  let r = c.tuya_session_begin(dev);
  return r;
}

c.tuya_session_end = lib.func('int tuya_session_end(tuya_device_t *, const uint8_t *, int)');

/** check the device's answer and send the closing frame */
function tuya_session_end(dev, in_) {
  const _in = _bytes(in_);
  let r = c.tuya_session_end(dev, _in, _in.length);
  return r;
}

module.exports = {
  koffi,
  lib,
  c,
  CALLBACKS,
  tuya_version,
  tuya_abi_version,
  TUYA_OK,
  TUYA_ERR_INVAL,
  TUYA_ERR_NOMEM,
  TUYA_ERR_STATE,
  TUYA_ERR_RESOLVE,
  TUYA_ERR_CONNECT,
  TUYA_ERR_TIMEOUT,
  TUYA_ERR_IO,
  TUYA_ERR_PROTOCOL,
  TUYA_ERR_CRYPTO,
  TUYA_ERR_SESSION,
  TUYA_ERR_DEVICE,
  TUYA_ERR_NOSPACE,
  TUYA_ERR_AGAIN,
  Err,
  tuya_errstr,
  TUYA_CMD_UDP,
  TUYA_CMD_AP_CONFIG,
  TUYA_CMD_ACTIVE,
  TUYA_CMD_BIND,
  TUYA_CMD_RENAME_GW,
  TUYA_CMD_RENAME_DEVICE,
  TUYA_CMD_UNBIND,
  TUYA_CMD_CONTROL,
  TUYA_CMD_STATUS,
  TUYA_CMD_HEART_BEAT,
  TUYA_CMD_DP_QUERY,
  TUYA_CMD_QUERY_WIFI,
  TUYA_CMD_TOKEN_BIND,
  TUYA_CMD_CONTROL_NEW,
  TUYA_CMD_ENABLE_WIFI,
  TUYA_CMD_DP_QUERY_NEW,
  TUYA_CMD_SCENE_EXECUTE,
  TUYA_CMD_UPDATEDPS,
  TUYA_CMD_UDP_NEW,
  TUYA_CMD_AP_CONFIG_NEW,
  TUYA_CMD_GET_LOCAL_TIME,
  TUYA_CMD_WEATHER_OPEN,
  TUYA_CMD_WEATHER_DATA,
  TUYA_CMD_STATE_UPLOAD_SYN,
  TUYA_CMD_STATE_UPLOAD_SYN_RECV,
  TUYA_CMD_HEART_BEAT_STOP,
  TUYA_CMD_STREAM_TRANS,
  TUYA_CMD_GET_WIFI_STATUS,
  TUYA_CMD_WIFI_CONNECT_TEST,
  TUYA_CMD_GET_MAC,
  TUYA_CMD_GET_IR_STATUS,
  TUYA_CMD_IR_TX_RX_TEST,
  TUYA_CMD_LAN_GW_ACTIVE,
  TUYA_CMD_LAN_SUB_DEV_REQUEST,
  TUYA_CMD_LAN_DELETE_SUB_DEV,
  TUYA_CMD_LAN_REPORT_SUB_DEV,
  TUYA_CMD_LAN_SCENE,
  TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG,
  TUYA_CMD_LAN_PUBLISH_APP_CONFIG,
  TUYA_CMD_LAN_EXPORT_APP_CONFIG,
  TUYA_CMD_LAN_PUBLISH_SCENE_PANEL,
  TUYA_CMD_LAN_REMOVE_GW,
  TUYA_CMD_LAN_CHECK_GW_UPDATE,
  TUYA_CMD_LAN_GW_UPDATE,
  TUYA_CMD_LAN_SET_GW_CHANNEL,
  Command,
  TUYA_PROTO_V31,
  TUYA_PROTO_V33,
  TUYA_PROTO_V34,
  TUYA_PROTO_V35,
  Protocol,
  TUYA_SESSION_INVALID,
  TUYA_SESSION_STARTING,
  TUYA_SESSION_FINALIZING,
  TUYA_SESSION_ESTABLISHED,
  SessionState,
  TUYA_SOCK_NO_SUCH_HOST,
  TUYA_SOCK_NO_SOCK_AVAIL,
  TUYA_SOCK_FAILED,
  TUYA_SOCK_DISCONNECTED,
  TUYA_SOCK_CONNECTING,
  TUYA_SOCK_CONNECTED,
  TUYA_SOCK_READY,
  TUYA_SOCK_RECEIVING,
  SocketState,
  tuya_create,
  tuya_alloc,
  tuya_destroy,
  tuya_set_credentials,
  tuya_get_device_id,
  tuya_get_local_key,
  tuya_get_ip,
  tuya_connect,
  tuya_disconnect,
  tuya_is_connected,
  tuya_reconnect,
  tuya_set_retry_limit,
  tuya_set_retry_delay,
  tuya_get_retry_limit,
  tuya_get_retry_delay,
  tuya_negotiate_session,
  tuya_negotiate_session_start,
  tuya_negotiate_session_finalize,
  tuya_get_protocol,
  tuya_get_session_state,
  tuya_get_socket_state,
  tuya_get_last_error,
  tuya_errno,
  tuya_set_async_mode,
  tuya_is_socket_readable,
  tuya_is_socket_writable,
  tuya_set_session_ready,
  tuya_build_message,
  tuya_decode_message,
  tuya_generate_payload,
  tuya_send,
  tuya_receive,
  tuya_set_device22,
  tuya_is_device22,
  tuya_set_value_bool,
  tuya_set_value_int,
  tuya_set_value_string,
  tuya_set_value_float,
  tuya_turn_on,
  tuya_turn_off,
  tuya_status,
  tuya_heartbeat,
  tuya_free_string,
  tuya_conf_load,
  tuya_conf_load_tinytuya,
  tuya_conf_error,
  tuya_conf_get,
  tuya_conf_free,
  TUYA_DEFAULT_PORT,
  TUYA_RECOMMENDED_BUFSIZE,
  TUYA_DEFAULT_RETRY_LIMIT,
  TUYA_DEFAULT_RETRY_DELAY_MS,
  tuya_protocol_parse,
  tuya_protocol_name,
  tuya_new,
  tuya_open,
  tuya_free,
  tuya_set_protocol,
  tuya_device_id,
  tuya_local_key,
  tuya_host,
  tuya_protocol,
  tuya_session,
  tuya_socket,
  tuya_connect_port,
  tuya_connect_resume,
  tuya_reconnect_rc,
  tuya_fd,
  TUYA_DEFAULT_TIMEOUT_MS,
  tuya_set_timeout,
  tuya_set_retry,
  tuya_timeout,
  tuya_retry_limit,
  tuya_retry_delay,
  tuya_set_nonblocking,
  tuya_set_poll_dps,
  TUYA_VAL_NONE,
  TUYA_VAL_BOOL,
  TUYA_VAL_INT,
  TUYA_VAL_STR,
  TUYA_VAL_JSON,
  TUYA_VAL_NUMBER,
  ValueType,
  tuya_refresh,
  tuya_ping,
  tuya_dp_count,
  tuya_dp_index,
  tuya_dp_id_at,
  tuya_dp_type_at,
  tuya_dp_int_at,
  tuya_dp_str_at,
  tuya_status_json,
  tuya_write_begin,
  tuya_write_bool,
  tuya_write_int,
  tuya_write_str,
  tuya_write_double,
  tuya_write_commit,
  tuya_write_abort,
  tuya_set_bool,
  tuya_set_int,
  tuya_set_str,
  tuya_set_double,
  TUYA_MAX_FRAME,
  tuya_frame_build,
  tuya_frame_decode,
  tuya_send_raw,
  tuya_recv_raw,
  tuya_recv_frame,
  tuya_readable,
  tuya_writable,
  tuya_set_trace,
  tuya_connect_tcp,
  tuya_session_begin,
  tuya_session_end,
};
