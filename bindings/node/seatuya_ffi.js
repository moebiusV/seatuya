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
   process.platform === 'win32' ? 'seatuya.dll' : 'libseatuya.so.2'));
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

koffi.opaque('tuya_obj_t');

koffi.opaque('tuya_cloud_t');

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
const TUYA_ERR_ABSENT = -14;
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
  ERR_ABSENT: -14,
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

// enum tuya_report_state
const TUYA_REPORT_UNASKED = 0;
const TUYA_REPORT_DECLINED = 1;
const TUYA_REPORT_ACCEPTED = 2;
const TUYA_REPORT_SENT = 3;
const ReportState = Object.freeze({
  UNASKED: 0,
  DECLINED: 1,
  ACCEPTED: 2,
  SENT: 3,
});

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

// ---- Rules ----

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Constants ----

// ---- Protocol names ----

c.tuya_protocol_parse = lib.func('int tuya_protocol_parse(const char *, _Out_ int *)');

/** a protocol version from its name, "3.1" to "3.5" */
function tuya_protocol_parse(s) {
  const _out = [null];
  let r = c.tuya_protocol_parse(s, _out);
  return [r, _out[0]];
}

c.tuya_protocol_name = lib.func('int tuya_protocol_name(int, _Out_ const char **)');

/** the name of a protocol version, "3.3", into *out */
function tuya_protocol_name(p) {
  const _out = [null];
  let r = c.tuya_protocol_name(p, _out);
  return [r, _out[0]];
}

// ---- Handles ----

c.tuya_new = lib.func('int tuya_new(_Out_ tuya_device_t **, const char *)');

/** a new handle, not connected, into *out */
function tuya_new(version) {
  const _out = [null];
  let r = c.tuya_new(_out, version);
  return [r, _out[0]];
}

c.tuya_open = lib.func('int tuya_open(_Out_ tuya_device_t **, const char *, const char *, const char *, const char *)');

/** a new handle into *out, its credentials set, connected and negotiated */
function tuya_open(device_id, host, local_key, version) {
  const _out = [null];
  let r = c.tuya_open(_out, device_id, host, local_key, version);
  return [r, _out[0]];
}

c.tuya_free = lib.func('void tuya_free(tuya_device_t *)');

/** disconnect and free a handle */
function tuya_free(dev) {
  c.tuya_free(dev);
}

c.tuya_set_protocol = lib.func('int tuya_set_protocol(tuya_device_t *, const char *)');

/** change the protocol of a handle that is not connected */
function tuya_set_protocol(dev, version) {
  let r = c.tuya_set_protocol(dev, version);
  return r;
}

c.tuya_overlay_apply = lib.func('int tuya_overlay_apply(tuya_device_t *, const char *, const char *)');

/** set a handle's protocol and device22 from what is known of the product */
function tuya_overlay_apply(dev, product_id, config_stem) {
  let r = c.tuya_overlay_apply(dev, product_id, config_stem);
  return r;
}

c.tuya_set_credentials = lib.func('int tuya_set_credentials(tuya_device_t *, const char *, const char *)');

/** set the device id and local key */
function tuya_set_credentials(dev, device_id, local_key) {
  let r = c.tuya_set_credentials(dev, device_id, local_key);
  return r;
}

c.tuya_device_id = lib.func('int tuya_device_id(const tuya_device_t *, _Out_ const char **)');

/** the device id, into *out */
function tuya_device_id(dev) {
  const _out = [null];
  let r = c.tuya_device_id(dev, _out);
  return [r, _out[0]];
}

c.tuya_local_key = lib.func('int tuya_local_key(const tuya_device_t *, _Out_ const char **)');

/** the local key, into *out */
function tuya_local_key(dev) {
  const _out = [null];
  let r = c.tuya_local_key(dev, _out);
  return [r, _out[0]];
}

c.tuya_host = lib.func('int tuya_host(const tuya_device_t *, _Out_ const char **)');

/** the host it connects to, into *out */
function tuya_host(dev) {
  const _out = [null];
  let r = c.tuya_host(dev, _out);
  return [r, _out[0]];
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

c.tuya_errno = lib.func('int tuya_errno(const tuya_device_t *)');

/** the status code of the handle's last failing call, TUYA_OK when it succeeded */
function tuya_errno(dev) {
  let r = c.tuya_errno(dev);
  return r;
}

// ---- Connection ----

c.tuya_connect = lib.func('int tuya_connect(tuya_device_t *, const char *, int)');

/** connect to a host and port and negotiate the session */
function tuya_connect(dev, host, port) {
  let r = c.tuya_connect(dev, host, port);
  return r;
}

c.tuya_connect_resume = lib.func('int tuya_connect_resume(tuya_device_t *)');

/** carry on a non-blocking connect */
function tuya_connect_resume(dev) {
  let r = c.tuya_connect_resume(dev);
  return r;
}

c.tuya_disconnect = lib.func('void tuya_disconnect(tuya_device_t *)');

/** close the connection */
function tuya_disconnect(dev) {
  c.tuya_disconnect(dev);
}

c.tuya_reconnect = lib.func('int tuya_reconnect(tuya_device_t *)');

/** reconnect to the same host, with a status code */
function tuya_reconnect(dev) {
  let r = c.tuya_reconnect(dev);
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

// ---- device22 ----

c.tuya_set_poll_dps = lib.func('int tuya_set_poll_dps(tuya_device_t *, const uint16_t *, int)');

/** the data points a device22 status query asks for */
function tuya_set_poll_dps(dev, dps) {
  const _dps = Uint16Array.from(dps || []);
  let r = c.tuya_set_poll_dps(dev, _dps, _dps.length);
  return r;
}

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

c.tuya_dp_str_at = lib.func('int tuya_dp_str_at(const tuya_device_t *, int, _Out_ const char **)');

/** the value at position i as text, into *out */
function tuya_dp_str_at(dev, i) {
  const _out = [null];
  let r = c.tuya_dp_str_at(dev, i, _out);
  return [r, _out[0]];
}

c.tuya_status_json = lib.func('int tuya_status_json(const tuya_device_t *, _Out_ const char **)');

/** the data points as the device sent them, JSON, into *out */
function tuya_status_json(dev) {
  const _out = [null];
  let r = c.tuya_status_json(dev, _out);
  return [r, _out[0]];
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

c.tuya_write_number = lib.func('int tuya_write_number(tuya_device_t *, uint16_t, const char *)');

/** add a number, given as text, to the batch */
function tuya_write_number(dev, dp, text) {
  let r = c.tuya_write_number(dev, dp, text);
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

c.tuya_set_number = lib.func('int tuya_set_number(tuya_device_t *, uint16_t, const char *)');

/** write one number, given as text */
function tuya_set_number(dev, dp, text) {
  let r = c.tuya_set_number(dev, dp, text);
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

c.tuya_send = lib.func('int tuya_send(tuya_device_t *, const uint8_t *, int)');

/** send bytes as they are */
function tuya_send(dev, buf) {
  const _buf = _bytes(buf);
  let r = c.tuya_send(dev, _buf, _buf.length);
  return r;
}

c.tuya_recv = lib.func('int tuya_recv(tuya_device_t *, uint8_t *, int)');

/** receive what bytes there are */
function tuya_recv(dev, cap = 4096) {
  const _buf = Buffer.alloc(Math.max(Number(cap), 1));
  let r = c.tuya_recv(dev, _buf, _buf.length);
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

// ---- Configuration files ----

c.tuya_conf_load = lib.func('int tuya_conf_load(const char *, _Out_ tuya_conf_t **)');

/** read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
function tuya_conf_load(path) {
  const _out = [null];
  let r = c.tuya_conf_load(path, _out);
  return [r, _out[0]];
}

c.tuya_conf_load_tinytuya = lib.func('int tuya_conf_load_tinytuya(const char *, _Out_ tuya_conf_t **)');

/** read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
function tuya_conf_load_tinytuya(path) {
  const _out = [null];
  let r = c.tuya_conf_load_tinytuya(path, _out);
  return [r, _out[0]];
}

c.tuya_conf_error = lib.func('int tuya_conf_error(const tuya_conf_t *, _Out_ const char **)');

/** why the file was not read: the code, and the words into *out */
function tuya_conf_error(conf) {
  const _out = [null];
  let r = c.tuya_conf_error(conf, _out);
  return [r, _out[0]];
}

c.tuya_conf_get = lib.func('int tuya_conf_get(const tuya_conf_t *, const char *, const char *, _Out_ const char **)');

/** the value of KEY in [TABLE], into *out */
function tuya_conf_get(conf, table, key) {
  const _out = [null];
  let r = c.tuya_conf_get(conf, table, key, _out);
  return [r, _out[0]];
}

c.tuya_conf_set = lib.func('int tuya_conf_set(const char *, const char *, const char *, const char *)');

/** write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
function tuya_conf_set(path, table, key, value) {
  let r = c.tuya_conf_set(path, table, key, value);
  return r;
}

c.tuya_conf_free = lib.func('void tuya_conf_free(tuya_conf_t *)');

/** free the handle */
function tuya_conf_free(conf) {
  c.tuya_conf_free(conf);
}

// ---- Models and entities ----

c.tuya_model_count = lib.func('int tuya_model_count()');

/** how many models there are */
function tuya_model_count() {
  let r = c.tuya_model_count();
  return r;
}

c.tuya_model_at = lib.func('int tuya_model_at(int, _Out_ const char **)');

/** the stem of the Ith model (0 up, in the order of the stems), into *out */
function tuya_model_at(i) {
  const _out = [null];
  let r = c.tuya_model_at(i, _out);
  return [r, _out[0]];
}

c.tuya_model_for_product = lib.func('int tuya_model_for_product(const char *, int, _Out_ const char **)');

/** the stem of the Ith model that lists the product id (run-time models first), into *out */
function tuya_model_for_product(product_id, i) {
  const _out = [null];
  let r = c.tuya_model_for_product(product_id, i, _out);
  return [r, _out[0]];
}

c.tuya_model_info = lib.func('int tuya_model_info(const char *, const char *, _Out_ const char **)');

/** a fact about the model of STEM, into *out */
function tuya_model_info(stem, key) {
  const _out = [null];
  let r = c.tuya_model_info(stem, key, _out);
  return [r, _out[0]];
}

c.tuya_model_load = lib.func('int tuya_model_load(const char *)');

/** load the models of a .device file, or of every one in a directory, over those held: how many */
function tuya_model_load(path) {
  let r = c.tuya_model_load(path);
  return r;
}

c.tuya_model_error = lib.func('int tuya_model_error(_Out_ const char **)');

/** what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
function tuya_model_error() {
  const _out = [null];
  let r = c.tuya_model_error(_out);
  return [r, _out[0]];
}

c.tuya_set_model = lib.func('int tuya_set_model(tuya_device_t *, const char *)');

/** set a device's model, by stem or product id */
function tuya_set_model(dev, stem_or_product) {
  let r = c.tuya_set_model(dev, stem_or_product);
  return r;
}

c.tuya_match_model = lib.func('int tuya_match_model(tuya_device_t *, const char *, _Out_ const char **)');

/** the stem of the model a product id would get on this device, into *out */
function tuya_match_model(dev, product_id) {
  const _out = [null];
  let r = c.tuya_match_model(dev, product_id, _out);
  return [r, _out[0]];
}

c.tuya_device_model = lib.func('int tuya_device_model(tuya_device_t *, _Out_ const char **)');

/** the stem of a device's model, into *out */
function tuya_device_model(dev) {
  const _out = [null];
  let r = c.tuya_device_model(dev, _out);
  return [r, _out[0]];
}

c.tuya_entity_count = lib.func('int tuya_entity_count(tuya_device_t *)');

/** how many entities a device's model has */
function tuya_entity_count(dev) {
  let r = c.tuya_entity_count(dev);
  return r;
}

c.tuya_entity_at = lib.func('int tuya_entity_at(tuya_device_t *, int, _Out_ const char **)');

/** the key of the Ith entity, into *out */
function tuya_entity_at(dev, i) {
  const _out = [null];
  let r = c.tuya_entity_at(dev, i, _out);
  return [r, _out[0]];
}

c.tuya_entity_info = lib.func('int tuya_entity_info(tuya_device_t *, const char *, const char *, _Out_ const char **)');

/** a fact about an entity, into *out */
function tuya_entity_info(dev, ent, key) {
  const _out = [null];
  let r = c.tuya_entity_info(dev, ent, key, _out);
  return [r, _out[0]];
}

c.tuya_prop_count = lib.func('int tuya_prop_count(tuya_device_t *, const char *)');

/** how many properties an entity has */
function tuya_prop_count(dev, ent) {
  let r = c.tuya_prop_count(dev, ent);
  return r;
}

c.tuya_prop_at = lib.func('int tuya_prop_at(tuya_device_t *, const char *, int, _Out_ const char **)');

/** the name of the Ith property of an entity, into *out */
function tuya_prop_at(dev, ent, i) {
  const _out = [null];
  let r = c.tuya_prop_at(dev, ent, i, _out);
  return [r, _out[0]];
}

c.tuya_prop_info = lib.func('int tuya_prop_info(tuya_device_t *, const char *, const char *, const char *, _Out_ const char **)');

/** a fact about a property, into *out */
function tuya_prop_info(dev, ent, prop, key) {
  const _out = [null];
  let r = c.tuya_prop_info(dev, ent, prop, key, _out);
  return [r, _out[0]];
}

c.tuya_get = lib.func('int tuya_get(tuya_device_t *, const char *, const char *, _Out_ const char **)');

/** the value of a property, into *out */
function tuya_get(dev, ent, prop) {
  const _out = [null];
  let r = c.tuya_get(dev, ent, prop, _out);
  return [r, _out[0]];
}

c.tuya_set = lib.func('int tuya_set(tuya_device_t *, const char *, const char *, const char *)');

/** set a property to a value, by the rules of the model */
function tuya_set(dev, ent, prop, value) {
  let r = c.tuya_set(dev, ent, prop, value);
  return r;
}

c.tuya_set_preview = lib.func('int tuya_set_preview(tuya_device_t *, const char *, const char *, const char *, _Out_ const char **)');

/** the ID=JSON lines tuya_set would write, into *out; writes nothing */
function tuya_set_preview(dev, ent, prop, value) {
  const _out = [null];
  let r = c.tuya_set_preview(dev, ent, prop, value, _out);
  return [r, _out[0]];
}

c.tuya_entity_error = lib.func('int tuya_entity_error(tuya_device_t *, _Out_ const char **)');

/** why the last entity call failed, into *out */
function tuya_entity_error(dev) {
  const _out = [null];
  let r = c.tuya_entity_error(dev, _out);
  return [r, _out[0]];
}

c.tuya_prop_has_value = lib.func('int tuya_prop_has_value(tuya_device_t *, const char *, const char *)');

/** TUYA_OK when a property has a value now */
function tuya_prop_has_value(dev, ent, prop) {
  let r = c.tuya_prop_has_value(dev, ent, prop);
  return r;
}

c.tuya_prop_int = lib.func('int32_t tuya_prop_int(tuya_device_t *, const char *, const char *)');

/** a property's value as an int (0 when it has none) */
function tuya_prop_int(dev, ent, prop) {
  let r = c.tuya_prop_int(dev, ent, prop);
  return r;
}

c.tuya_prop_float = lib.func('double tuya_prop_float(tuya_device_t *, const char *, const char *)');

/** a property's value as a double (0 when it has none) */
function tuya_prop_float(dev, ent, prop) {
  let r = c.tuya_prop_float(dev, ent, prop);
  return r;
}

c.tuya_prop_bool = lib.func('int tuya_prop_bool(tuya_device_t *, const char *, const char *)');

/** a property's value as 0 or 1 (0 when it has none) */
function tuya_prop_bool(dev, ent, prop) {
  let r = c.tuya_prop_bool(dev, ent, prop);
  return r;
}

c.tuya_prop_set_int = lib.func('int tuya_prop_set_int(tuya_device_t *, const char *, const char *, int32_t)');

/** set a property to an int, by the rules of the model */
function tuya_prop_set_int(dev, ent, prop, value) {
  let r = c.tuya_prop_set_int(dev, ent, prop, value);
  return r;
}

c.tuya_prop_set_float = lib.func('int tuya_prop_set_float(tuya_device_t *, const char *, const char *, double)');

/** set a property to a double, by the rules of the model */
function tuya_prop_set_float(dev, ent, prop, value) {
  let r = c.tuya_prop_set_float(dev, ent, prop, value);
  return r;
}

c.tuya_prop_set_bool = lib.func('int tuya_prop_set_bool(tuya_device_t *, const char *, const char *, int)');

/** set a property to 0 or 1, by the rules of the model */
function tuya_prop_set_bool(dev, ent, prop, value) {
  let r = c.tuya_prop_set_bool(dev, ent, prop, value);
  return r;
}

// ---- Device classes ----

c.tuya_obj_open = lib.func('int tuya_obj_open(tuya_device_t *, _Out_ tuya_obj_t **)');

/** an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
function tuya_obj_open(dev) {
  const _out = [null];
  let r = c.tuya_obj_open(dev, _out);
  return [r, _out[0]];
}

c.tuya_obj_free = lib.func('void tuya_obj_free(tuya_obj_t *)');

/** free the handle */
function tuya_obj_free(o) {
  c.tuya_obj_free(o);
}

c.tuya_obj_role_dp = lib.func('int tuya_obj_role_dp(const tuya_obj_t *, const char *)');

/** obj role dp (seatuya_class(3)) */
function tuya_obj_role_dp(o, role) {
  let r = c.tuya_obj_role_dp(o, role);
  return r;
}

c.tuya_obj_has_role = lib.func('int tuya_obj_has_role(const tuya_obj_t *, const char *)');

/** obj has role (seatuya_class(3)) */
function tuya_obj_has_role(o, role) {
  let r = c.tuya_obj_has_role(o, role);
  return r;
}

c.tuya_is = lib.func('int tuya_is(const tuya_obj_t *, const char *)');

/** is (seatuya_class(3)) */
function tuya_is(o, stem) {
  let r = c.tuya_is(o, stem);
  return r;
}

c.tuya_obj_get_num = lib.func('double tuya_obj_get_num(tuya_obj_t *, const char *)');

/** obj get num (seatuya_class(3)) */
function tuya_obj_get_num(o, role) {
  let r = c.tuya_obj_get_num(o, role);
  return r;
}

c.tuya_obj_get_bool = lib.func('int tuya_obj_get_bool(tuya_obj_t *, const char *)');

/** obj get bool (seatuya_class(3)) */
function tuya_obj_get_bool(o, role) {
  let r = c.tuya_obj_get_bool(o, role);
  return r;
}

c.tuya_switchable_on = lib.func('int tuya_switchable_on(tuya_obj_t *)');

/** switchable on (seatuya_class(3)) */
function tuya_switchable_on(o) {
  let r = c.tuya_switchable_on(o);
  return r;
}

c.tuya_switchable_off = lib.func('int tuya_switchable_off(tuya_obj_t *)');

/** switchable off (seatuya_class(3)) */
function tuya_switchable_off(o) {
  let r = c.tuya_switchable_off(o);
  return r;
}

c.tuya_switchable_toggle = lib.func('int tuya_switchable_toggle(tuya_obj_t *)');

/** switchable toggle (seatuya_class(3)) */
function tuya_switchable_toggle(o) {
  let r = c.tuya_switchable_toggle(o);
  return r;
}

c.tuya_switchable_is_on = lib.func('int tuya_switchable_is_on(tuya_obj_t *)');

/** switchable is on (seatuya_class(3)) */
function tuya_switchable_is_on(o) {
  let r = c.tuya_switchable_is_on(o);
  return r;
}

c.tuya_dimmable_set_percent = lib.func('int tuya_dimmable_set_percent(tuya_obj_t *, int)');

/** dimmable set percent (seatuya_class(3)) */
function tuya_dimmable_set_percent(o, pct) {
  let r = c.tuya_dimmable_set_percent(o, pct);
  return r;
}

c.tuya_dimmable_get_percent = lib.func('int tuya_dimmable_get_percent(tuya_obj_t *)');

/** dimmable get percent (seatuya_class(3)) */
function tuya_dimmable_get_percent(o) {
  let r = c.tuya_dimmable_get_percent(o);
  return r;
}

c.tuya_mode_set = lib.func('int tuya_mode_set(tuya_obj_t *, const char *, const char *)');

/** mode set (seatuya_class(3)) */
function tuya_mode_set(o, role, mode) {
  let r = c.tuya_mode_set(o, role, mode);
  return r;
}

c.tuya_climate_set_temp = lib.func('int tuya_climate_set_temp(tuya_obj_t *, double)');

/** climate set temp (seatuya_class(3)) */
function tuya_climate_set_temp(o, celsius) {
  let r = c.tuya_climate_set_temp(o, celsius);
  return r;
}

c.tuya_climate_get_temp = lib.func('double tuya_climate_get_temp(tuya_obj_t *)');

/** climate get temp (seatuya_class(3)) */
function tuya_climate_get_temp(o) {
  let r = c.tuya_climate_get_temp(o);
  return r;
}

c.tuya_climate_set_mode = lib.func('int tuya_climate_set_mode(tuya_obj_t *, const char *)');

/** climate set mode (seatuya_class(3)) */
function tuya_climate_set_mode(o, mode) {
  let r = c.tuya_climate_set_mode(o, mode);
  return r;
}

c.tuya_climate_set_preset = lib.func('int tuya_climate_set_preset(tuya_obj_t *, const char *)');

/** climate set preset (seatuya_class(3)) */
function tuya_climate_set_preset(o, preset) {
  let r = c.tuya_climate_set_preset(o, preset);
  return r;
}

c.tuya_bulb_on = lib.func('int tuya_bulb_on(tuya_obj_t *)');

/** bulb on (seatuya_class(3)) */
function tuya_bulb_on(o) {
  let r = c.tuya_bulb_on(o);
  return r;
}

c.tuya_bulb_off = lib.func('int tuya_bulb_off(tuya_obj_t *)');

/** bulb off (seatuya_class(3)) */
function tuya_bulb_off(o) {
  let r = c.tuya_bulb_off(o);
  return r;
}

c.tuya_bulb_set_brightness = lib.func('int tuya_bulb_set_brightness(tuya_obj_t *, int)');

/** bulb set brightness (seatuya_class(3)) */
function tuya_bulb_set_brightness(o, pct) {
  let r = c.tuya_bulb_set_brightness(o, pct);
  return r;
}

c.tuya_bulb_set_color_temp = lib.func('int tuya_bulb_set_color_temp(tuya_obj_t *, int)');

/** bulb set color temp (seatuya_class(3)) */
function tuya_bulb_set_color_temp(o, pct) {
  let r = c.tuya_bulb_set_color_temp(o, pct);
  return r;
}

c.tuya_outlet_on = lib.func('int tuya_outlet_on(tuya_obj_t *)');

/** outlet on (seatuya_class(3)) */
function tuya_outlet_on(o) {
  let r = c.tuya_outlet_on(o);
  return r;
}

c.tuya_outlet_off = lib.func('int tuya_outlet_off(tuya_obj_t *)');

/** outlet off (seatuya_class(3)) */
function tuya_outlet_off(o) {
  let r = c.tuya_outlet_off(o);
  return r;
}

c.tuya_outlet_power_w = lib.func('double tuya_outlet_power_w(tuya_obj_t *)');

/** outlet power w (seatuya_class(3)) */
function tuya_outlet_power_w(o) {
  let r = c.tuya_outlet_power_w(o);
  return r;
}

c.tuya_outlet_energy_kwh = lib.func('double tuya_outlet_energy_kwh(tuya_obj_t *)');

/** outlet energy kwh (seatuya_class(3)) */
function tuya_outlet_energy_kwh(o) {
  let r = c.tuya_outlet_energy_kwh(o);
  return r;
}

c.tuya_cover_open = lib.func('int tuya_cover_open(tuya_obj_t *)');

/** cover open (seatuya_class(3)) */
function tuya_cover_open(o) {
  let r = c.tuya_cover_open(o);
  return r;
}

c.tuya_cover_close = lib.func('int tuya_cover_close(tuya_obj_t *)');

/** cover close (seatuya_class(3)) */
function tuya_cover_close(o) {
  let r = c.tuya_cover_close(o);
  return r;
}

c.tuya_cover_stop = lib.func('int tuya_cover_stop(tuya_obj_t *)');

/** cover stop (seatuya_class(3)) */
function tuya_cover_stop(o) {
  let r = c.tuya_cover_stop(o);
  return r;
}

c.tuya_cover_set_position = lib.func('int tuya_cover_set_position(tuya_obj_t *, int)');

/** cover set position (seatuya_class(3)) */
function tuya_cover_set_position(o, pct) {
  let r = c.tuya_cover_set_position(o, pct);
  return r;
}

c.tuya_cover_get_position = lib.func('int tuya_cover_get_position(tuya_obj_t *)');

/** cover get position (seatuya_class(3)) */
function tuya_cover_get_position(o) {
  let r = c.tuya_cover_get_position(o);
  return r;
}

c.tuya_fan_on = lib.func('int tuya_fan_on(tuya_obj_t *)');

/** fan on (seatuya_class(3)) */
function tuya_fan_on(o) {
  let r = c.tuya_fan_on(o);
  return r;
}

c.tuya_fan_off = lib.func('int tuya_fan_off(tuya_obj_t *)');

/** fan off (seatuya_class(3)) */
function tuya_fan_off(o) {
  let r = c.tuya_fan_off(o);
  return r;
}

c.tuya_fan_set_speed = lib.func('int tuya_fan_set_speed(tuya_obj_t *, int)');

/** fan set speed (seatuya_class(3)) */
function tuya_fan_set_speed(o, pct) {
  let r = c.tuya_fan_set_speed(o, pct);
  return r;
}

c.tuya_fan_set_preset = lib.func('int tuya_fan_set_preset(tuya_obj_t *, const char *)');

/** fan set preset (seatuya_class(3)) */
function tuya_fan_set_preset(o, preset) {
  let r = c.tuya_fan_set_preset(o, preset);
  return r;
}

c.tuya_humidifier_on = lib.func('int tuya_humidifier_on(tuya_obj_t *)');

/** humidifier on (seatuya_class(3)) */
function tuya_humidifier_on(o) {
  let r = c.tuya_humidifier_on(o);
  return r;
}

c.tuya_humidifier_off = lib.func('int tuya_humidifier_off(tuya_obj_t *)');

/** humidifier off (seatuya_class(3)) */
function tuya_humidifier_off(o) {
  let r = c.tuya_humidifier_off(o);
  return r;
}

c.tuya_humidifier_set_target = lib.func('int tuya_humidifier_set_target(tuya_obj_t *, int)');

/** humidifier set target (seatuya_class(3)) */
function tuya_humidifier_set_target(o, rh) {
  let r = c.tuya_humidifier_set_target(o, rh);
  return r;
}

c.tuya_humidifier_set_mode = lib.func('int tuya_humidifier_set_mode(tuya_obj_t *, const char *)');

/** humidifier set mode (seatuya_class(3)) */
function tuya_humidifier_set_mode(o, mode) {
  let r = c.tuya_humidifier_set_mode(o, mode);
  return r;
}

c.tuya_vacuum_start = lib.func('int tuya_vacuum_start(tuya_obj_t *)');

/** vacuum start (seatuya_class(3)) */
function tuya_vacuum_start(o) {
  let r = c.tuya_vacuum_start(o);
  return r;
}

c.tuya_vacuum_stop = lib.func('int tuya_vacuum_stop(tuya_obj_t *)');

/** vacuum stop (seatuya_class(3)) */
function tuya_vacuum_stop(o) {
  let r = c.tuya_vacuum_stop(o);
  return r;
}

c.tuya_vacuum_return_to_base = lib.func('int tuya_vacuum_return_to_base(tuya_obj_t *)');

/** vacuum return to base (seatuya_class(3)) */
function tuya_vacuum_return_to_base(o) {
  let r = c.tuya_vacuum_return_to_base(o);
  return r;
}

c.tuya_lock_unlock = lib.func('int tuya_lock_unlock(tuya_obj_t *)');

/** lock unlock (seatuya_class(3)) */
function tuya_lock_unlock(o) {
  let r = c.tuya_lock_unlock(o);
  return r;
}

c.tuya_lock_is_locked = lib.func('int tuya_lock_is_locked(tuya_obj_t *)');

/** lock is locked (seatuya_class(3)) */
function tuya_lock_is_locked(o) {
  let r = c.tuya_lock_is_locked(o);
  return r;
}

c.tuya_water_heater_on = lib.func('int tuya_water_heater_on(tuya_obj_t *)');

/** water heater on (seatuya_class(3)) */
function tuya_water_heater_on(o) {
  let r = c.tuya_water_heater_on(o);
  return r;
}

c.tuya_water_heater_off = lib.func('int tuya_water_heater_off(tuya_obj_t *)');

/** water heater off (seatuya_class(3)) */
function tuya_water_heater_off(o) {
  let r = c.tuya_water_heater_off(o);
  return r;
}

c.tuya_water_heater_set_temp = lib.func('int tuya_water_heater_set_temp(tuya_obj_t *, double)');

/** water heater set temp (seatuya_class(3)) */
function tuya_water_heater_set_temp(o, celsius) {
  let r = c.tuya_water_heater_set_temp(o, celsius);
  return r;
}

c.tuya_water_heater_get_temp = lib.func('double tuya_water_heater_get_temp(tuya_obj_t *)');

/** water heater get temp (seatuya_class(3)) */
function tuya_water_heater_get_temp(o) {
  let r = c.tuya_water_heater_get_temp(o);
  return r;
}

c.tuya_valve_open = lib.func('int tuya_valve_open(tuya_obj_t *)');

/** valve open (seatuya_class(3)) */
function tuya_valve_open(o) {
  let r = c.tuya_valve_open(o);
  return r;
}

c.tuya_valve_close = lib.func('int tuya_valve_close(tuya_obj_t *)');

/** valve close (seatuya_class(3)) */
function tuya_valve_close(o) {
  let r = c.tuya_valve_close(o);
  return r;
}

c.tuya_siren_on = lib.func('int tuya_siren_on(tuya_obj_t *)');

/** siren on (seatuya_class(3)) */
function tuya_siren_on(o) {
  let r = c.tuya_siren_on(o);
  return r;
}

c.tuya_siren_off = lib.func('int tuya_siren_off(tuya_obj_t *)');

/** siren off (seatuya_class(3)) */
function tuya_siren_off(o) {
  let r = c.tuya_siren_off(o);
  return r;
}

c.tuya_siren_set_volume = lib.func('int tuya_siren_set_volume(tuya_obj_t *, int)');

/** siren set volume (seatuya_class(3)) */
function tuya_siren_set_volume(o, pct) {
  let r = c.tuya_siren_set_volume(o, pct);
  return r;
}

c.tuya_siren_set_tone = lib.func('int tuya_siren_set_tone(tuya_obj_t *, const char *)');

/** siren set tone (seatuya_class(3)) */
function tuya_siren_set_tone(o, tone) {
  let r = c.tuya_siren_set_tone(o, tone);
  return r;
}

// ---- The Tuya cloud ----

c.tuya_cloud_new = lib.func('int tuya_cloud_new(const char *, const char *, const char *, _Out_ tuya_cloud_t **)');

/** a client of the Tuya cloud's OpenAPI, a handle into *out */
function tuya_cloud_new(region, key, secret) {
  const _out = [null];
  let r = c.tuya_cloud_new(region, key, secret, _out);
  return [r, _out[0]];
}

c.tuya_cloud_free = lib.func('void tuya_cloud_free(tuya_cloud_t *)');

/** free the handle */
function tuya_cloud_free(c) {
  c.tuya_cloud_free(c);
}

c.tuya_cloud_use_https = lib.func('int tuya_cloud_use_https(tuya_cloud_t *)');

/** use the HTTPS transport of libseatuya_cloud */
function tuya_cloud_use_https(c) {
  let r = c.tuya_cloud_use_https(c);
  return r;
}

c.tuya_cloud_call = lib.func('int tuya_cloud_call(tuya_cloud_t *, const char *, const char *, const char *, _Out_ const char **)');

/** a signed call of the OpenAPI, the result as JSON into *out */
function tuya_cloud_call(c, method, path, body) {
  const _out = [null];
  let r = c.tuya_cloud_call(c, method, path, body, _out);
  return [r, _out[0]];
}

c.tuya_cloud_device_info = lib.func('int tuya_cloud_device_info(tuya_cloud_t *, const char *, const char *, _Out_ const char **)');

/** a fact of a device (local_key, name, ...) into *out */
function tuya_cloud_device_info(c, device_id, key) {
  const _out = [null];
  let r = c.tuya_cloud_device_info(c, device_id, key, _out);
  return [r, _out[0]];
}

c.tuya_cloud_devices = lib.func('int tuya_cloud_devices(tuya_cloud_t *, const char *)');

/** the devices of the account of a device: how many, or a negative code */
function tuya_cloud_devices(c, device_id) {
  let r = c.tuya_cloud_devices(c, device_id);
  return r;
}

c.tuya_cloud_device_at = lib.func('int tuya_cloud_device_at(tuya_cloud_t *, int, const char *, _Out_ const char **)');

/** a fact of the I-th device listed by tuya_cloud_devices into *out */
function tuya_cloud_device_at(c, i, key) {
  const _out = [null];
  let r = c.tuya_cloud_device_at(c, i, key, _out);
  return [r, _out[0]];
}

c.tuya_cloud_thing_model = lib.func('int tuya_cloud_thing_model(tuya_cloud_t *, const char *, _Out_ const char **)');

/** a device's thing model, as JSON text into *out */
function tuya_cloud_thing_model(c, device_id) {
  const _out = [null];
  let r = c.tuya_cloud_thing_model(c, device_id, _out);
  return [r, _out[0]];
}

c.tuya_thing2dev = lib.func('int tuya_thing2dev(tuya_cloud_t *, const char *, const char *, const char *, _Out_ const char **)');

/** a thing model to the text of a .device file into *out */
function tuya_thing2dev(c, model_json, product_id, product_name) {
  const _out = [null];
  let r = c.tuya_thing2dev(c, model_json, product_id, product_name, _out);
  return [r, _out[0]];
}

c.tuya_cloud_error = lib.func('int tuya_cloud_error(tuya_cloud_t *, _Out_ const char **)');

/** why the last call failed: the code, and the words into *out */
function tuya_cloud_error(c) {
  const _out = [null];
  let r = c.tuya_cloud_error(c, _out);
  return [r, _out[0]];
}

c.tuya_report_make = lib.func('int tuya_report_make(tuya_cloud_t *, const char *, _Out_ const char **)');

/** make the report of a device product, the text of its .device into *out */
function tuya_report_make(c, device_id) {
  const _out = [null];
  let r = c.tuya_report_make(c, device_id, _out);
  return [r, _out[0]];
}

c.tuya_report_install = lib.func('int tuya_report_install(tuya_cloud_t *, _Out_ const char **)');

/** write the report made where tuya_model_load finds it, the path into *out */
function tuya_report_install(c) {
  const _out = [null];
  let r = c.tuya_report_install(c, _out);
  return [r, _out[0]];
}

c.tuya_report_state = lib.func('int tuya_report_state(tuya_cloud_t *, const char *)');

/** the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
function tuya_report_state(c, product_id) {
  let r = c.tuya_report_state(c, product_id);
  return r;
}

c.tuya_report_answer = lib.func('int tuya_report_answer(tuya_cloud_t *, int)');

/** record the user's answer (1 yes, 0 no) for the report last made */
function tuya_report_answer(c, yes) {
  let r = c.tuya_report_answer(c, yes);
  return r;
}

c.tuya_report_send = lib.func('int tuya_report_send(tuya_cloud_t *, const char *)');

/** send the kept report of a product after a yes */
function tuya_report_send(c, product_id) {
  let r = c.tuya_report_send(c, product_id);
  return r;
}

c.tuya_report_set_url = lib.func('int tuya_report_set_url(tuya_cloud_t *, const char *)');

/** the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
function tuya_report_set_url(c, url) {
  let r = c.tuya_report_set_url(c, url);
  return r;
}

c.tuya_report_url = lib.func('int tuya_report_url(tuya_cloud_t *, _Out_ const char **)');

/** the address reports go to, into *out (empty when there is none) */
function tuya_report_url(c) {
  const _out = [null];
  let r = c.tuya_report_url(c, _out);
  return [r, _out[0]];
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
  TUYA_ERR_ABSENT,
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
  TUYA_DEFAULT_PORT,
  TUYA_DEFAULT_RETRY_LIMIT,
  TUYA_DEFAULT_RETRY_DELAY_MS,
  tuya_protocol_parse,
  tuya_protocol_name,
  tuya_new,
  tuya_open,
  tuya_free,
  tuya_set_protocol,
  tuya_overlay_apply,
  tuya_set_credentials,
  tuya_device_id,
  tuya_local_key,
  tuya_host,
  tuya_protocol,
  tuya_session,
  tuya_socket,
  tuya_errno,
  tuya_connect,
  tuya_connect_resume,
  tuya_disconnect,
  tuya_reconnect,
  tuya_fd,
  TUYA_DEFAULT_TIMEOUT_MS,
  tuya_set_timeout,
  tuya_set_retry,
  tuya_timeout,
  tuya_retry_limit,
  tuya_retry_delay,
  tuya_set_nonblocking,
  tuya_set_poll_dps,
  tuya_set_device22,
  tuya_is_device22,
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
  tuya_write_number,
  tuya_write_commit,
  tuya_write_abort,
  tuya_set_bool,
  tuya_set_int,
  tuya_set_str,
  tuya_set_number,
  TUYA_MAX_FRAME,
  tuya_frame_build,
  tuya_frame_decode,
  tuya_send,
  tuya_recv,
  tuya_recv_frame,
  tuya_readable,
  tuya_writable,
  tuya_set_trace,
  tuya_connect_tcp,
  tuya_session_begin,
  tuya_session_end,
  tuya_conf_load,
  tuya_conf_load_tinytuya,
  tuya_conf_error,
  tuya_conf_get,
  tuya_conf_set,
  tuya_conf_free,
  tuya_model_count,
  tuya_model_at,
  tuya_model_for_product,
  tuya_model_info,
  tuya_model_load,
  tuya_model_error,
  tuya_set_model,
  tuya_match_model,
  tuya_device_model,
  tuya_entity_count,
  tuya_entity_at,
  tuya_entity_info,
  tuya_prop_count,
  tuya_prop_at,
  tuya_prop_info,
  tuya_get,
  tuya_set,
  tuya_set_preview,
  tuya_entity_error,
  tuya_prop_has_value,
  tuya_prop_int,
  tuya_prop_float,
  tuya_prop_bool,
  tuya_prop_set_int,
  tuya_prop_set_float,
  tuya_prop_set_bool,
  tuya_obj_open,
  tuya_obj_free,
  tuya_obj_role_dp,
  tuya_obj_has_role,
  tuya_is,
  tuya_obj_get_num,
  tuya_obj_get_bool,
  tuya_switchable_on,
  tuya_switchable_off,
  tuya_switchable_toggle,
  tuya_switchable_is_on,
  tuya_dimmable_set_percent,
  tuya_dimmable_get_percent,
  tuya_mode_set,
  tuya_climate_set_temp,
  tuya_climate_get_temp,
  tuya_climate_set_mode,
  tuya_climate_set_preset,
  tuya_bulb_on,
  tuya_bulb_off,
  tuya_bulb_set_brightness,
  tuya_bulb_set_color_temp,
  tuya_outlet_on,
  tuya_outlet_off,
  tuya_outlet_power_w,
  tuya_outlet_energy_kwh,
  tuya_cover_open,
  tuya_cover_close,
  tuya_cover_stop,
  tuya_cover_set_position,
  tuya_cover_get_position,
  tuya_fan_on,
  tuya_fan_off,
  tuya_fan_set_speed,
  tuya_fan_set_preset,
  tuya_humidifier_on,
  tuya_humidifier_off,
  tuya_humidifier_set_target,
  tuya_humidifier_set_mode,
  tuya_vacuum_start,
  tuya_vacuum_stop,
  tuya_vacuum_return_to_base,
  tuya_lock_unlock,
  tuya_lock_is_locked,
  tuya_water_heater_on,
  tuya_water_heater_off,
  tuya_water_heater_set_temp,
  tuya_water_heater_get_temp,
  tuya_valve_open,
  tuya_valve_close,
  tuya_siren_on,
  tuya_siren_off,
  tuya_siren_set_volume,
  tuya_siren_set_tone,
  tuya_cloud_new,
  tuya_cloud_free,
  tuya_cloud_use_https,
  tuya_cloud_call,
  tuya_cloud_device_info,
  tuya_cloud_devices,
  tuya_cloud_device_at,
  tuya_cloud_thing_model,
  tuya_thing2dev,
  tuya_cloud_error,
  TUYA_REPORT_UNASKED,
  TUYA_REPORT_DECLINED,
  TUYA_REPORT_ACCEPTED,
  TUYA_REPORT_SENT,
  ReportState,
  tuya_report_make,
  tuya_report_install,
  tuya_report_state,
  tuya_report_answer,
  tuya_report_send,
  tuya_report_set_url,
  tuya_report_url,
};
