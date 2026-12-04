// seatuya.dart -- the Dart binding of libseatuya, through dart:ffi.
//
// The idiomatic layer, over the generated raw layer seatuya_ffi.dart
// (which this library also exports):
//
//   import 'package:seatuya/seatuya.dart';
//   final d = Device.open(deviceId, '192.168.1.50', localKey, '3.5');
//   final dps = d.refresh();              // {1: true, 2: 450, 3: 'hello'}
//   d.set(1, true);                       // one data point
//   d.write({1: true, 2: 500});           // several, in one frame
//   d.close();                            // or let it be collected
//   final k = Device.fromConfig('sousvide');   // from seatuya.conf
//
// A failed call throws a SeatuyaException, whose code is the TUYA_ERR_*
// status.  v1's functions and constants keep their names and work as
// they were written to (v1's file did not compile: it used package:ffi
// without importing it); their C calls are deprecated, and seatuya(3)
// says what replaces each.
//
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

// ignore_for_file: deprecated_member_use_from_same_package

library;

import 'dart:convert';
import 'dart:ffi';
import 'dart:typed_data';

import 'seatuya_ffi.dart';

export 'seatuya_ffi.dart';

// ---- v1 ----

// ── Constants ──
class Command { static const control = 7, dpQuery = 10, heartBeat = 9, controlNew = 13, dpQueryNew = 16, status = 8; }
const defaultPort = 6668, bufsize = 1024, defaultRetryLimit = 5, defaultRetryDelay = 100;
class Proto { static const v31 = 0, v33 = 1, v34 = 2, v35 = 3; }

// v1's handles are Pointer<Void>
Pointer<TuyaDevice> _d(Pointer<Void> dev) => dev.cast<TuyaDevice>();

String version() => tuya_version() ?? '';

Pointer<Void> create(String deviceId, String address, String localKey, String ver) =>
    tuya_create(deviceId, address, localKey, ver).cast<Void>();

Pointer<Void> alloc(String ver) => tuya_alloc(ver).cast<Void>();
void destroy(Pointer<Void> dev) => tuya_destroy(_d(dev));

void setCredentials(Pointer<Void> dev, String id, String key) => tuya_set_credentials(_d(dev), id, key);

String getDeviceId(Pointer<Void> dev) => tuya_get_device_id(_d(dev)) ?? '';
String getLocalKey(Pointer<Void> dev) => tuya_get_local_key(_d(dev)) ?? '';
String getIp(Pointer<Void> dev) => tuya_get_ip(_d(dev)) ?? '';

bool doConnect(Pointer<Void> dev, String host) => tuya_connect(_d(dev), host);
void doDisconnect(Pointer<Void> dev) => tuya_disconnect(_d(dev));
bool isConnected(Pointer<Void> dev) => tuya_is_connected(_d(dev));
bool reconnect(Pointer<Void> dev) => tuya_reconnect(_d(dev));
bool negotiateSession(Pointer<Void> dev, String key) => tuya_negotiate_session(_d(dev), key);

int getProtocol(Pointer<Void> dev) => tuya_get_protocol(_d(dev));
int getSessionState(Pointer<Void> dev) => tuya_get_session_state(_d(dev));
int getSocketState(Pointer<Void> dev) => tuya_get_socket_state(_d(dev));
int getLastError(Pointer<Void> dev) => tuya_get_last_error(_d(dev));
void setAsyncMode(Pointer<Void> dev, bool flag) => tuya_set_async_mode(_d(dev), flag);

String? setValue(Pointer<Void> dev, int dp, Object value) {
  if (value is bool) return tuya_set_value_bool(_d(dev), dp, value);
  if (value is int) return tuya_set_value_int(_d(dev), dp, value);
  if (value is double) return tuya_set_value_float(_d(dev), dp, value);
  return tuya_set_value_string(_d(dev), dp, value.toString());
}

String? turnOn(Pointer<Void> dev, [int dp = 1]) => tuya_turn_on(_d(dev), dp);
String? turnOff(Pointer<Void> dev, [int dp = 1]) => tuya_turn_off(_d(dev), dp);
String? status(Pointer<Void> dev) => tuya_status(_d(dev));
String? heartbeat(Pointer<Void> dev) => tuya_heartbeat(_d(dev));

void setDevice22(Pointer<Void> dev, String json) => tuya_set_device22(_d(dev), json);
bool isDevice22(Pointer<Void> dev) => tuya_is_device22(_d(dev));

Uint8List? sendFrame(Pointer<Void> dev, Uint8List data) {
  final n = tuya_send(_d(dev), data);
  return n > 0 ? Uint8List.sublistView(data, 0, n) : null;
}

Uint8List? receiveFrame(Pointer<Void> dev, [int maxsize = bufsize, int minsize = 0]) {
  final (n, buf) = tuya_receive(_d(dev), minsize, maxsize);
  return n > 0 ? buf : null;
}

// ---- 0.2.0 ----

/// A failed call: [code] is its status, a negative TUYA_ERR_*.
class SeatuyaException implements Exception {
  final int code;
  final String? what;
  SeatuyaException(this.code, [this.what]);

  String get message {
    final m = tuya_errstr(code) ?? 'error $code';
    return what == null ? m : '$what: $m';
  }

  @override
  String toString() => 'SeatuyaException: $message';
}

int _check(int rc, [String? what]) {
  if (rc < 0) throw SeatuyaException(rc, what);
  return rc;
}

/// seatuya.conf (seatuya.conf(5)), or a tinytuya.json.
class Config {
  Pointer<TuyaConf> _c;

  Config._(this._c);

  /// The file at [path] (null: the usual place); throws [StateError] with
  /// the reason when it cannot be read.
  factory Config.load([String? path, bool tinytuya = false]) {
    final c = tinytuya ? tuya_conf_load_tinytuya(path) : tuya_conf_load(path);
    if (c == nullptr) throw StateError('seatuya: no memory for the configuration');
    final err = tuya_conf_error(c);
    if (err != null) {
      tuya_conf_free(c);
      throw StateError(err);
    }
    return Config._(c);
  }

  /// [key] in [table] (null: tinytuya.json's top level), or null.
  String? get(String? table, String key) => _c == nullptr ? null : tuya_conf_get(_c, table, key);

  /// Frees it; it may be called more than once.
  void close() {
    if (_c == nullptr) return;
    tuya_conf_free(_c);
    _c = nullptr;
  }
}

final _finalizer = NativeFinalizer(seatuyaLib.lookup<NativeFunction<Void Function(Pointer<Void>)>>('tuya_free'));

/// One device.
class Device implements Finalizable {
  Pointer<TuyaDevice> _h;

  Device._(this._h) {
    _finalizer.attach(this, _h.cast(), detach: this);
  }

  /// "3.5" (or a TUYA_PROTO_* value as a string) as a TUYA_PROTO_* value.
  static int parseProtocol(String version) {
    final (rc, p) = tuya_protocol_parse(version);
    _check(rc, 'protocol "$version"');
    return p;
  }

  /// A device, connected to [host] ([port] 0: the default) in protocol
  /// [version], unless [connect] is false.
  factory Device.open(String deviceId, String host, String localKey,
      [String version = '3.3', int port = 0, int? timeoutMs, bool connect = true]) {
    final (rc, h) = tuya_new(parseProtocol(version));
    _check(rc, 'tuya_new');
    try {
      _check(tuya_set_credentials(h, deviceId, localKey), 'credentials');
      if (timeoutMs != null) _check(tuya_set_timeout(h, timeoutMs), 'timeout');
      if (connect) _check(tuya_connect_port(h, host, port), 'connect $host');
    } catch (_) {
      tuya_free(h);
      rethrow;
    }
    return Device._(h);
  }

  /// The device [name] of seatuya.conf at [path] (null: the usual place).
  factory Device.fromConfig(String name, [String? path]) {
    final c = Config.load(path);
    final String? id, ip, key, ver;
    try {
      id = c.get(name, 'device_id');
      ip = c.get(name, 'ip');
      key = c.get(name, 'local_key');
      ver = c.get(name, 'version');
    } finally {
      c.close();
    }
    if (id == null || ip == null || key == null) {
      final missing = [if (id == null) 'device_id', if (ip == null) 'ip', if (key == null) 'local_key'];
      throw StateError('seatuya: [$name] lacks ${missing.join(' ')}');
    }
    return Device.open(id, ip, key, ver ?? '3.3');
  }

  /// The raw handle, for the calls of seatuya_ffi: the layers stay open.
  Pointer<TuyaDevice> get handle {
    if (_h == nullptr) throw StateError('seatuya: the device is closed');
    return _h;
  }

  /// Frees the device; it may be called more than once.
  void close() {
    if (_h == nullptr) return;
    tuya_set_trace(_h, null);
    _finalizer.detach(this);
    tuya_free(_h);
    _h = nullptr;
  }

  // connection
  void reconnect() => _check(tuya_reconnect_rc(handle), 'reconnect');
  void disconnect() => tuya_disconnect(handle);
  String? get deviceId => tuya_device_id(handle);
  String? get localKey => tuya_local_key(handle);
  String? get host => tuya_host(handle);

  /// The protocol's name, "3.5".
  String? get protocol => tuya_protocol_name(tuya_protocol(handle));
  int get session => tuya_session(handle);
  int get socket => tuya_socket(handle);

  /// The socket, or -1.
  int get fd => tuya_fd(handle);
  bool get isConnected => fd >= 0;
  bool get isEstablished => session == TUYA_SESSION_ESTABLISHED;
  int get timeoutMs => tuya_timeout(handle);
  set timeoutMs(int ms) => _check(tuya_set_timeout(handle, ms), 'timeout');
  void setRetry(int limit, int delayMs) => _check(tuya_set_retry(handle, limit, delayMs), 'retry');

  // data points: a bool, an int, a double, a String, or decoded JSON
  Object? _valueAt(int i) {
    final h = handle;
    final t = tuya_dp_type_at(h, i);
    if (t == TUYA_VAL_BOOL) return tuya_dp_int_at(h, i) != 0;
    if (t == TUYA_VAL_INT) return tuya_dp_int_at(h, i);
    if (t == TUYA_VAL_NUMBER) return double.parse(tuya_dp_str_at(h, i) ?? 'NaN');
    if (t == TUYA_VAL_JSON) return jsonDecode(tuya_dp_str_at(h, i) ?? 'null');
    if (t == TUYA_VAL_STR) return tuya_dp_str_at(h, i);
    return null;
  }

  /// Asks the device for its data points.
  Map<int, Object?> refresh() {
    _check(tuya_refresh(handle), 'refresh');
    return dps;
  }

  /// The data points the last exchange left.
  Map<int, Object?> get dps =>
      {for (var i = 0; i < tuya_dp_count(handle); i++) tuya_dp_id_at(handle, i): _valueAt(i)};

  /// One data point's value, or null.
  Object? operator [](int dp) {
    final i = tuya_dp_index(handle, dp);
    return i < 0 ? null : _valueAt(i);
  }

  /// One data point's value, or null.
  Object? get(int dp) => this[dp];

  /// Writes one data point.
  void set(int dp, Object value) => write({dp: value});

  /// Writes one data point.
  void operator []=(int dp, Object value) => set(dp, value);

  /// Writes [values] in one frame, in the order of their numbers: a bool,
  /// an int, a double, a String, or anything else as its JSON.
  void write(Map<int, Object> values) {
    final h = handle;
    _check(tuya_write_begin(h), 'write');
    try {
      for (final dp in values.keys.toList()..sort()) {
        final v = values[dp]!;
        final rc = switch (v) {
          bool b => tuya_write_bool(h, dp, b ? 1 : 0),
          int n => tuya_write_int(h, dp, n),
          double x => tuya_write_double(h, dp, x),
          String s => tuya_write_str(h, dp, s),
          _ => tuya_write_str(h, dp, jsonEncode(v)),
        };
        _check(rc, 'dp $dp');
      }
    } catch (_) {
      tuya_write_abort(h);
      rethrow;
    }
    _check(tuya_write_commit(h), 'write');
  }

  /// Sends a heartbeat and waits for its answer.
  void ping() => _check(tuya_ping(handle), 'ping');

  /// The last answer as the device sent it, or null.
  String? get statusJson => tuya_status_json(handle);

  // frames and bytes (the lower layers)

  /// An encrypted frame for [cmd], with [payload] (null: the command's own).
  Uint8List frameBuild(int cmd, [String? payload]) {
    final (rc, frame) = tuya_frame_build(handle, cmd, payload, TUYA_MAX_FRAME);
    _check(rc, 'frame_build');
    return frame;
  }

  /// Decrypts a received frame and keeps its data points.
  void frameDecode(Uint8List frame) => _check(tuya_frame_decode(handle, frame), 'frame_decode');

  /// Sends bytes as they are; how many were sent.
  int sendRaw(Uint8List bytes) => _check(tuya_send_raw(handle, bytes), 'send_raw');

  /// Receives one whole frame.
  Uint8List recvFrame([int minsize = 0]) {
    final (rc, frame) = tuya_recv_frame(handle, minsize, TUYA_MAX_FRAME);
    _check(rc, 'recv_frame');
    return frame;
  }

  /// [fn](sent, frame) for every frame sent (true) or received; null stops it.
  void trace(void Function(bool sent, Uint8List frame)? fn) =>
      tuya_set_trace(handle, fn == null ? null : (int tx, Uint8List frame) => fn(tx != 0, frame));
}
