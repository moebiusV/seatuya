/**
 * seatuya.js -- the JavaScript binding of libseatuya: the idiomatic layer.
 *
 * Over seatuya_ffi.js, every C call under its C name, which tools/genapi
 * makes from api/seatuya.api.  Requires Node 18 or later and koffi
 * (npm install koffi).  Copyright (c) 2026 David Walther.  ISC licence:
 * see COPYING.
 *
 * The 0.2.0 way:
 *   const { Device } = require('./seatuya.js');
 *   const d = new Device(deviceId, '192.168.1.50', localKey, '3.5');
 *   console.log(d.refresh());          // Map { 1 => true, 2 => 450, ... }
 *   d.set(1, true);                    // one data point
 *   d.write({ 1: true, 2: 500 });      // several, in one frame
 *   d.close();
 *   const k = Device.fromConfig('sousvide');   // from seatuya.conf
 *
 * A failed call throws SeatuyaError, whose .code is the TUYA_ERR_* status.
 * v1's functions (create, status, turnOn, setValue, destroy and the rest)
 * keep their names and work as before; they are deprecated with the C
 * calls under them, and seatuya(3) says what replaces each.  The strings
 * they return are now freed (they leaked before), and they run on koffi,
 * since ffi-napi no longer builds on current Node.
 */

'use strict';

const F = require('./seatuya_ffi.js');

/* ------------------------------------------------------------------ */
/*  v1: constants                                                      */
/* ------------------------------------------------------------------ */

const Command = F.Command;
const Protocol = F.Protocol;
const SessionState = F.SessionState;
const SocketState = F.SocketState;

const DEFAULT_PORT = F.TUYA_DEFAULT_PORT;
const BUFSIZE = F.TUYA_RECOMMENDED_BUFSIZE;
const DEFAULT_RETRY_LIMIT = F.TUYA_DEFAULT_RETRY_LIMIT;
const DEFAULT_RETRY_DELAY_MS = F.TUYA_DEFAULT_RETRY_DELAY_MS;

/* ------------------------------------------------------------------ */
/*  v1: functions, kept by name                                        */
/* ------------------------------------------------------------------ */

function version() { return F.tuya_version(); }
function create(deviceId, address, localKey, ver) { return F.tuya_create(deviceId, address, localKey, ver); }
function alloc(ver) { return F.tuya_alloc(ver); }
function destroy(dev) { F.tuya_destroy(dev); }
function connect(dev, hostname) { return Boolean(F.tuya_connect(dev, hostname)); }
function disconnect(dev) { F.tuya_disconnect(dev); }
function reconnect(dev) { return Boolean(F.tuya_reconnect(dev)); }
function setCredentials(dev, deviceId, localKey) { F.tuya_set_credentials(dev, deviceId, localKey); }
function getDeviceId(dev) { return F.tuya_get_device_id(dev); }
function getLocalKey(dev) { return F.tuya_get_local_key(dev); }
function getIp(dev) { return F.tuya_get_ip(dev); }
function setRetryLimit(dev, limit) { F.tuya_set_retry_limit(dev, limit); }
function setRetryDelay(dev, delayMs) { F.tuya_set_retry_delay(dev, delayMs); }
function getRetryLimit(dev) { return F.tuya_get_retry_limit(dev); }
function getRetryDelay(dev) { return F.tuya_get_retry_delay(dev); }
function negotiateSession(dev, key) { return Boolean(F.tuya_negotiate_session(dev, key)); }
function negotiateSessionStart(dev, key) { return Boolean(F.tuya_negotiate_session_start(dev, key)); }
function negotiateSessionFinalize(dev, buf, key) { return Boolean(F.tuya_negotiate_session_finalize(dev, buf, key)); }
function getProtocol(dev) { return F.tuya_get_protocol(dev); }
function getSessionState(dev) { return F.tuya_get_session_state(dev); }
function getSocketState(dev) { return F.tuya_get_socket_state(dev); }
function getLastError(dev) { return F.tuya_get_last_error(dev); }
function setAsyncMode(dev, flag) { F.tuya_set_async_mode(dev, Boolean(flag)); }
function isSocketReadable(dev) { return Boolean(F.tuya_is_socket_readable(dev)); }
function isSocketWritable(dev) { return Boolean(F.tuya_is_socket_writable(dev)); }
function setSessionReady(dev) { return Boolean(F.tuya_set_session_ready(dev)); }

function buildMessage(dev, cmd, payload, key) {
  const [n, frame] = F.tuya_build_message(dev, cmd, payload, key);
  return n > 0 ? frame : null;
}

function decodeMessage(dev, buf, key) { return F.tuya_decode_message(dev, buf, key); }
function generatePayload(dev, cmd, deviceId, datapoints) {
  return F.tuya_generate_payload(dev, cmd, deviceId, datapoints || '');
}
function send(dev, buf) { return F.tuya_send(dev, buf); }

function receive(dev, maxsize, minsize) {
  const [n, buf] = F.tuya_receive(dev, maxsize || BUFSIZE, minsize || 0);
  return n > 0 ? buf : null;
}

function setValue(dev, dp, value) {
  switch (typeof value) {
    case 'boolean':
      return F.tuya_set_value_bool(dev, dp, value);
    case 'number':
      if (Number.isInteger(value))
        return F.tuya_set_value_int(dev, dp, value);
      return F.tuya_set_value_float(dev, dp, value);
    default:
      return F.tuya_set_value_string(dev, dp, String(value));
  }
}

function turnOn(dev, switchDp) { return F.tuya_turn_on(dev, switchDp || 1); }
function turnOff(dev, switchDp) { return F.tuya_turn_off(dev, switchDp || 1); }
function status(dev) { return F.tuya_status(dev); }
function heartbeat(dev) { return F.tuya_heartbeat(dev); }
function setDevice22(dev, nullDpsJson) { F.tuya_set_device22(dev, nullDpsJson || null); }
function isDevice22(dev) { return Boolean(F.tuya_is_device22(dev)); }
function isConnected(dev) { return Boolean(F.tuya_is_connected(dev)); }

/* ------------------------------------------------------------------ */
/*  0.2.0                                                              */
/* ------------------------------------------------------------------ */

/** a call failed: .code is its status, a negative TUYA_ERR_* */
class SeatuyaError extends Error {
  constructor(code, what) {
    const msg = F.tuya_errstr(code);
    super(what ? `${what}: ${msg}` : msg);
    this.name = 'SeatuyaError';
    this.code = code;
  }
}

function check(rc, what) {
  if (rc < 0) throw new SeatuyaError(rc, what);
  return rc;
}

function parseProtocol(v) {
  if (typeof v === 'number') return v;
  const [rc, p] = F.tuya_protocol_parse(String(v));
  check(rc, `protocol ${JSON.stringify(v)}`);
  return p;
}

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json */
class Config {
  constructor(path = null, { tinytuya = false } = {}) {
    this._c = tinytuya ? F.tuya_conf_load_tinytuya(path) : F.tuya_conf_load(path);
    if (this._c === null) throw new Error('seatuya: no memory for the configuration');
    const err = F.tuya_conf_error(this._c);
    if (err) {
      this.close();
      throw new Error(err);
    }
  }

  /** KEY in [TABLE] (null: tinytuya.json's top level), or null */
  get(table, key) { return F.tuya_conf_get(this._c, table, key); }

  close() {
    if (this._c) F.tuya_conf_free(this._c);
    this._c = null;
  }
}

/* a device dropped without close() is freed when it is collected */
const reaper = new FinalizationRegistry((h) => F.tuya_free(h));

function valueAt(h, i) {
  switch (F.tuya_dp_type_at(h, i)) {
    case F.TUYA_VAL_BOOL: return F.tuya_dp_int_at(h, i) !== 0;
    case F.TUYA_VAL_INT: return F.tuya_dp_int_at(h, i);
    case F.TUYA_VAL_NUMBER: return Number(F.tuya_dp_str_at(h, i));
    case F.TUYA_VAL_JSON: return JSON.parse(F.tuya_dp_str_at(h, i));
    case F.TUYA_VAL_STR: return F.tuya_dp_str_at(h, i);
    default: return null;
  }
}

/** one device, connected; freed by close(), or when it is collected */
class Device {
  constructor(deviceId, host, localKey, ver = '3.3', { port = 0, timeoutMs, connect: conn = true } = {}) {
    const [rc, h] = F.tuya_new(parseProtocol(ver));
    check(rc, 'tuya_new');
    this._h = h;
    reaper.register(this, h, this);
    try {
      check(F.tuya_set_credentials(h, deviceId, localKey), 'credentials');
      if (timeoutMs != null) check(F.tuya_set_timeout(h, timeoutMs), 'timeout');
      if (conn) check(F.tuya_connect_port(h, host, port), `connect ${host}`);
    } catch (e) {
      this.close();
      throw e;
    }
  }

  /** the device [NAME] of seatuya.conf (PATH, or the usual place) */
  static fromConfig(name, path = null, opts = {}) {
    const c = new Config(path);
    const v = {};
    try {
      for (const k of ['device_id', 'ip', 'local_key', 'version']) v[k] = c.get(name, k);
    } finally {
      c.close();
    }
    const missing = ['device_id', 'ip', 'local_key'].filter((k) => v[k] == null);
    if (missing.length) throw new Error(`[${name}] lacks ${missing.join(', ')}`);
    return new Device(v.device_id, v.ip, v.local_key, v.version || '3.3', opts);
  }

  /** the raw handle, for seatuya_ffi's calls: the layers stay open */
  get handle() {
    if (!this._h) throw new SeatuyaError(F.TUYA_ERR_STATE, 'closed');
    return this._h;
  }

  close() {
    const h = this._h;
    if (!h) return;
    this._h = null;
    reaper.unregister(this);
    F.tuya_set_trace(h, null, null);
    F.tuya_free(h);
  }

  [Symbol.dispose || Symbol.for('nodejs.dispose')]() { this.close(); }

  // -- connection
  reconnect() { check(F.tuya_reconnect_rc(this.handle), 'reconnect'); }
  disconnect() { F.tuya_disconnect(this.handle); }
  get deviceId() { return F.tuya_device_id(this.handle); }
  get localKey() { return F.tuya_local_key(this.handle); }
  get host() { return F.tuya_host(this.handle); }
  get protocol() { return F.tuya_protocol_name(F.tuya_protocol(this.handle)); }
  get session() { return F.tuya_session(this.handle); }
  get socket() { return F.tuya_socket(this.handle); }
  get fd() { return F.tuya_fd(this.handle); }
  get connected() { return this.fd >= 0; }
  get established() { return this.session === F.TUYA_SESSION_ESTABLISHED; }
  get timeoutMs() { return F.tuya_timeout(this.handle); }
  set timeoutMs(ms) { check(F.tuya_set_timeout(this.handle, ms), 'timeout'); }
  setRetry(limit, delayMs) { check(F.tuya_set_retry(this.handle, limit, delayMs), 'retry'); }

  // -- data points
  /** ask the device for its data points: Map dp -> value */
  refresh() {
    check(F.tuya_refresh(this.handle), 'refresh');
    return this.dps();
  }

  /** the data points the last exchange left, Map dp -> value */
  dps() {
    const h = this.handle;
    const m = new Map();
    const n = F.tuya_dp_count(h);
    for (let i = 0; i < n; i++) m.set(F.tuya_dp_id_at(h, i), valueAt(h, i));
    return m;
  }

  /** one data point's value; throws when there is none */
  get(dp) {
    const i = F.tuya_dp_index(this.handle, dp);
    if (i < 0) throw new RangeError(`no data point ${dp}`);
    return valueAt(this.handle, i);
  }

  set(dp, value) { this.write([[dp, value]]); }

  /**
   * write {dp: value} (an object, a Map or [dp, value] pairs) in one frame:
   * a boolean, a number (an integer is an int, else a raw number), a string
   */
  write(values) {
    const h = this.handle;
    const pairs = values instanceof Map || Array.isArray(values) ? [...values] : Object.entries(values);
    check(F.tuya_write_begin(h), 'write');
    try {
      for (const [k, v] of pairs) {
        const dp = Number(k);
        let rc;
        if (typeof v === 'boolean') rc = F.tuya_write_bool(h, dp, v ? 1 : 0);
        else if (typeof v === 'number') rc = Number.isInteger(v) ? F.tuya_write_int(h, dp, v) : F.tuya_write_double(h, dp, v);
        else rc = F.tuya_write_str(h, dp, String(v));
        check(rc, `dp ${dp}`);
      }
    } catch (e) {
      F.tuya_write_abort(h);
      throw e;
    }
    check(F.tuya_write_commit(h), 'write');
  }

  ping() { check(F.tuya_ping(this.handle), 'ping'); }

  /** the last answer as the device sent it, or null */
  statusJson() { return F.tuya_status_json(this.handle); }

  // -- frames and bytes (the lower layers)
  frameBuild(cmd, payload = null) {
    const [rc, frame] = F.tuya_frame_build(this.handle, cmd, payload, F.TUYA_MAX_FRAME);
    check(rc, 'frameBuild');
    return frame;
  }

  frameDecode(frame) { check(F.tuya_frame_decode(this.handle, frame), 'frameDecode'); }
  sendRaw(data) { return check(F.tuya_send_raw(this.handle, data), 'sendRaw'); }

  recvFrame(minsize = 0) {
    const [rc, frame] = F.tuya_recv_frame(this.handle, F.TUYA_MAX_FRAME, minsize);
    check(rc, 'recvFrame');
    return frame;
  }

  /** fn(sent, frame) for every frame sent (true) or received; null stops */
  trace(fn) {
    F.tuya_set_trace(this.handle, fn ? (_ctx, tx, frame) => fn(tx !== 0, frame) : null, null);
  }
}

/* ------------------------------------------------------------------ */
/*  Exports                                                            */
/* ------------------------------------------------------------------ */

module.exports = {
  // v1: constants
  Command,
  Protocol,
  SessionState,
  SocketState,
  DEFAULT_PORT,
  BUFSIZE,
  DEFAULT_RETRY_LIMIT,
  DEFAULT_RETRY_DELAY_MS,
  // v1: lifecycle
  version,
  create,
  alloc,
  destroy,
  // v1: credentials
  setCredentials,
  getDeviceId,
  getLocalKey,
  getIp,
  // v1: connection
  connect,
  disconnect,
  isConnected,
  reconnect,
  setRetryLimit,
  setRetryDelay,
  getRetryLimit,
  getRetryDelay,
  // v1: session negotiation
  negotiateSession,
  negotiateSessionStart,
  negotiateSessionFinalize,
  // v1: state queries
  getProtocol,
  getSessionState,
  getSocketState,
  getLastError,
  // v1: async mode
  setAsyncMode,
  isSocketReadable,
  isSocketWritable,
  setSessionReady,
  // v1: low-level
  buildMessage,
  decodeMessage,
  generatePayload,
  send,
  receive,
  // v1: high-level
  setValue,
  turnOn,
  turnOff,
  status,
  heartbeat,
  // v1: device22
  setDevice22,
  isDevice22,
  // v1: the raw library (now koffi's)
  _lib: F.lib,
  // 0.2.0
  ffi: F,
  Err: F.Err,
  ValueType: F.ValueType,
  MAX_FRAME: F.TUYA_MAX_FRAME,
  SeatuyaError,
  Config,
  Device,
  parseProtocol,
};
