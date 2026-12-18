// seatuya_ffi.dart -- the raw layer of seatuya's Dart binding.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Every call of libseatuya (seatuya(3)) through dart:ffi, under its C
// name; c_NAME is the bare C function.  The arguments are the C call's,
// except: an out argument is not passed but returned after the result, in
// a record; bytes are one Uint8List (their length goes with them); a buffer
// the call fills is given by its size (default 4096) and returned as a
// Uint8List; an array is one List<int>; a callback is a Dart function, and
// its ctx is not given.  A string the caller must free is copied and freed
// here.  The library is SEATUYA_LIB, or libseatuya.  The idiomatic layer
// is seatuya.dart.

// ignore_for_file: non_constant_identifier_names, constant_identifier_names, camel_case_types, deprecated_member_use_from_same_package

library;

import 'dart:convert';
import 'dart:ffi';
import 'dart:io';
import 'dart:typed_data';

/// libseatuya: SEATUYA_LIB, or the system's
final DynamicLibrary seatuyaLib = DynamicLibrary.open(
    Platform.environment['SEATUYA_LIB'] ??
        (Platform.isMacOS
            ? 'libseatuya.dylib'
            : Platform.isWindows
                ? 'seatuya.dll'
                : 'libseatuya.so.2'));

// C's malloc and free, for what is passed: dart:ffi alone has none
final DynamicLibrary _libc = Platform.isWindows
    ? DynamicLibrary.open('ucrtbase.dll')
    : DynamicLibrary.process();
final Pointer<Void> Function(int) _malloc = _libc
    .lookupFunction<Pointer<Void> Function(Size), Pointer<Void> Function(int)>('malloc');
final void Function(Pointer<Void>) _cfree = _libc
    .lookupFunction<Void Function(Pointer<Void>), void Function(Pointer<Void>)>('free');

Pointer<T> _alloc<T extends NativeType>(int size) {
  final p = _malloc(size);
  if (p == nullptr) throw StateError('seatuya: no memory');
  return p.cast<T>();
}

void _free(Pointer p) {
  if (p != nullptr) _cfree(p.cast<Void>());
}

// S as a C string, UTF-8; null is NULL
Pointer<Uint8> _cstr(String? s) {
  if (s == null) return nullptr;
  final b = utf8.encode(s);
  final p = _alloc<Uint8>(b.length + 1);
  p.asTypedList(b.length).setAll(0, b);
  p[b.length] = 0;
  return p;
}

// a C string, or null
String? _str(Pointer<Uint8> p) {
  if (p == nullptr) return null;
  var n = 0;
  while (p[n] != 0) {
    n++;
  }
  return utf8.decode(p.asTypedList(n), allowMalformed: true);
}

// bytes, copied to C, and their length; null is none
(Pointer<Uint8>, int) _bytes(Uint8List? b) {
  if (b == null) return (nullptr, 0);
  final p = _alloc<Uint8>(b.isEmpty ? 1 : b.length);
  p.asTypedList(b.length).setAll(0, b);
  return (p, b.length);
}

// numbers as uint16_t values, and how many
(Pointer<Uint16>, int) _uint16s(List<int>? v) {
  if (v == null) return (nullptr, 0);
  final p = _alloc<Uint16>(2 * (v.isEmpty ? 1 : v.length));
  for (var i = 0; i < v.length; i++) {
    p[i] = v[i];
  }
  return (p, v.length);
}

// the callbacks set, kept while they are, by handle
final Map<int, NativeCallable> _callbacks = {};

// enum tuya_err
const int TUYA_OK = 0;
const int TUYA_ERR_INVAL = -1;
const int TUYA_ERR_NOMEM = -2;
const int TUYA_ERR_STATE = -3;
const int TUYA_ERR_RESOLVE = -4;
const int TUYA_ERR_CONNECT = -5;
const int TUYA_ERR_TIMEOUT = -6;
const int TUYA_ERR_IO = -7;
const int TUYA_ERR_PROTOCOL = -8;
const int TUYA_ERR_CRYPTO = -9;
const int TUYA_ERR_SESSION = -10;
const int TUYA_ERR_DEVICE = -11;
const int TUYA_ERR_NOSPACE = -12;
const int TUYA_ERR_AGAIN = -13;
const int TUYA_ERR_ABSENT = -14;

/// enum tuya_err
abstract final class TuyaErr {
  static const int OK = 0;
  static const int ERR_INVAL = -1;
  static const int ERR_NOMEM = -2;
  static const int ERR_STATE = -3;
  static const int ERR_RESOLVE = -4;
  static const int ERR_CONNECT = -5;
  static const int ERR_TIMEOUT = -6;
  static const int ERR_IO = -7;
  static const int ERR_PROTOCOL = -8;
  static const int ERR_CRYPTO = -9;
  static const int ERR_SESSION = -10;
  static const int ERR_DEVICE = -11;
  static const int ERR_NOSPACE = -12;
  static const int ERR_AGAIN = -13;
  static const int ERR_ABSENT = -14;
}

// enum tuya_command
const int TUYA_CMD_UDP = 0;
const int TUYA_CMD_AP_CONFIG = 1;
const int TUYA_CMD_ACTIVE = 2;
const int TUYA_CMD_BIND = 3;
const int TUYA_CMD_RENAME_GW = 4;
const int TUYA_CMD_RENAME_DEVICE = 5;
const int TUYA_CMD_UNBIND = 6;
const int TUYA_CMD_CONTROL = 7;
const int TUYA_CMD_STATUS = 8;
const int TUYA_CMD_HEART_BEAT = 9;
const int TUYA_CMD_DP_QUERY = 10;
const int TUYA_CMD_QUERY_WIFI = 11;
const int TUYA_CMD_TOKEN_BIND = 12;
const int TUYA_CMD_CONTROL_NEW = 13;
const int TUYA_CMD_ENABLE_WIFI = 14;
const int TUYA_CMD_DP_QUERY_NEW = 16;
const int TUYA_CMD_SCENE_EXECUTE = 17;
const int TUYA_CMD_UPDATEDPS = 18;
const int TUYA_CMD_UDP_NEW = 19;
const int TUYA_CMD_AP_CONFIG_NEW = 20;
const int TUYA_CMD_GET_LOCAL_TIME = 28;
const int TUYA_CMD_WEATHER_OPEN = 32;
const int TUYA_CMD_WEATHER_DATA = 33;
const int TUYA_CMD_STATE_UPLOAD_SYN = 34;
const int TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
const int TUYA_CMD_HEART_BEAT_STOP = 37;
const int TUYA_CMD_STREAM_TRANS = 38;
const int TUYA_CMD_GET_WIFI_STATUS = 43;
const int TUYA_CMD_WIFI_CONNECT_TEST = 44;
const int TUYA_CMD_GET_MAC = 45;
const int TUYA_CMD_GET_IR_STATUS = 46;
const int TUYA_CMD_IR_TX_RX_TEST = 47;
const int TUYA_CMD_LAN_GW_ACTIVE = 240;
const int TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
const int TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
const int TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
const int TUYA_CMD_LAN_SCENE = 244;
const int TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
const int TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
const int TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
const int TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
const int TUYA_CMD_LAN_REMOVE_GW = 249;
const int TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
const int TUYA_CMD_LAN_GW_UPDATE = 251;
const int TUYA_CMD_LAN_SET_GW_CHANNEL = 252;

/// enum tuya_command
abstract final class TuyaCommand {
  static const int UDP = 0;
  static const int AP_CONFIG = 1;
  static const int ACTIVE = 2;
  static const int BIND = 3;
  static const int RENAME_GW = 4;
  static const int RENAME_DEVICE = 5;
  static const int UNBIND = 6;
  static const int CONTROL = 7;
  static const int STATUS = 8;
  static const int HEART_BEAT = 9;
  static const int DP_QUERY = 10;
  static const int QUERY_WIFI = 11;
  static const int TOKEN_BIND = 12;
  static const int CONTROL_NEW = 13;
  static const int ENABLE_WIFI = 14;
  static const int DP_QUERY_NEW = 16;
  static const int SCENE_EXECUTE = 17;
  static const int UPDATEDPS = 18;
  static const int UDP_NEW = 19;
  static const int AP_CONFIG_NEW = 20;
  static const int GET_LOCAL_TIME = 28;
  static const int WEATHER_OPEN = 32;
  static const int WEATHER_DATA = 33;
  static const int STATE_UPLOAD_SYN = 34;
  static const int STATE_UPLOAD_SYN_RECV = 35;
  static const int HEART_BEAT_STOP = 37;
  static const int STREAM_TRANS = 38;
  static const int GET_WIFI_STATUS = 43;
  static const int WIFI_CONNECT_TEST = 44;
  static const int GET_MAC = 45;
  static const int GET_IR_STATUS = 46;
  static const int IR_TX_RX_TEST = 47;
  static const int LAN_GW_ACTIVE = 240;
  static const int LAN_SUB_DEV_REQUEST = 241;
  static const int LAN_DELETE_SUB_DEV = 242;
  static const int LAN_REPORT_SUB_DEV = 243;
  static const int LAN_SCENE = 244;
  static const int LAN_PUBLISH_CLOUD_CONFIG = 245;
  static const int LAN_PUBLISH_APP_CONFIG = 246;
  static const int LAN_EXPORT_APP_CONFIG = 247;
  static const int LAN_PUBLISH_SCENE_PANEL = 248;
  static const int LAN_REMOVE_GW = 249;
  static const int LAN_CHECK_GW_UPDATE = 250;
  static const int LAN_GW_UPDATE = 251;
  static const int LAN_SET_GW_CHANNEL = 252;
}

// enum tuya_protocol
const int TUYA_PROTO_V31 = 0;
const int TUYA_PROTO_V33 = 1;
const int TUYA_PROTO_V34 = 2;
const int TUYA_PROTO_V35 = 3;

/// enum tuya_protocol
abstract final class TuyaProtocol {
  static const int V31 = 0;
  static const int V33 = 1;
  static const int V34 = 2;
  static const int V35 = 3;
}

// enum tuya_session_state
const int TUYA_SESSION_INVALID = 0;
const int TUYA_SESSION_STARTING = 1;
const int TUYA_SESSION_FINALIZING = 2;
const int TUYA_SESSION_ESTABLISHED = 3;

/// enum tuya_session_state
abstract final class TuyaSessionState {
  static const int INVALID = 0;
  static const int STARTING = 1;
  static const int FINALIZING = 2;
  static const int ESTABLISHED = 3;
}

// enum tuya_socket_state
const int TUYA_SOCK_NO_SUCH_HOST = 0;
const int TUYA_SOCK_NO_SOCK_AVAIL = 1;
const int TUYA_SOCK_FAILED = 2;
const int TUYA_SOCK_DISCONNECTED = 3;
const int TUYA_SOCK_CONNECTING = 4;
const int TUYA_SOCK_CONNECTED = 5;
const int TUYA_SOCK_READY = 6;
const int TUYA_SOCK_RECEIVING = 7;

/// enum tuya_socket_state
abstract final class TuyaSocketState {
  static const int NO_SUCH_HOST = 0;
  static const int NO_SOCK_AVAIL = 1;
  static const int FAILED = 2;
  static const int DISCONNECTED = 3;
  static const int CONNECTING = 4;
  static const int CONNECTED = 5;
  static const int READY = 6;
  static const int RECEIVING = 7;
}

/// tuya_device_t, a handle
final class TuyaDevice extends Opaque {}

const int TUYA_DEFAULT_PORT = 6668;

const int TUYA_DEFAULT_RETRY_LIMIT = 5;

const int TUYA_DEFAULT_RETRY_DELAY_MS = 100;

const int TUYA_DEFAULT_TIMEOUT_MS = 1000;

// enum tuya_value_type
const int TUYA_VAL_NONE = 0;
const int TUYA_VAL_BOOL = 1;
const int TUYA_VAL_INT = 2;
const int TUYA_VAL_STR = 3;
const int TUYA_VAL_JSON = 4;
const int TUYA_VAL_NUMBER = 5;

/// enum tuya_value_type
abstract final class TuyaValueType {
  static const int NONE = 0;
  static const int BOOL = 1;
  static const int INT = 2;
  static const int STR = 3;
  static const int JSON = 4;
  static const int NUMBER = 5;
}

const int TUYA_MAX_FRAME = 4096;

/// told of each frame sent or received
typedef tuya_trace_fn_native = Void Function(Pointer<Void>, Int32, Pointer<Uint8>, Int32);

/// tuya_conf_t, a handle
final class TuyaConf extends Opaque {}

/// tuya_obj_t, a handle
final class TuyaObj extends Opaque {}

/// tuya_cloud_t, a handle
final class TuyaCloud extends Opaque {}

// enum tuya_report_state
const int TUYA_REPORT_UNASKED = 0;
const int TUYA_REPORT_DECLINED = 1;
const int TUYA_REPORT_ACCEPTED = 2;
const int TUYA_REPORT_SENT = 3;

/// enum tuya_report_state
abstract final class TuyaReportState {
  static const int UNASKED = 0;
  static const int DECLINED = 1;
  static const int ACCEPTED = 2;
  static const int SENT = 3;
}

// ---- Version ----

final Pointer<Uint8> Function() c_tuya_version = seatuyaLib.lookupFunction<Pointer<Uint8> Function(), Pointer<Uint8> Function()>('tuya_version');

/// the library's version, "0.2.0"
String? tuya_version() {
  final r = c_tuya_version();
  return _str(r);
}

final int Function() c_tuya_abi_version = seatuyaLib.lookupFunction<Int32 Function(), int Function()>('tuya_abi_version');

/// the ABI generation, raised only when a symbol changes meaning or goes
int tuya_abi_version() {
  final r = c_tuya_abi_version();
  return r;
}

// ---- Status codes ----

final Pointer<Uint8> Function(int) c_tuya_errstr = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Int32), Pointer<Uint8> Function(int)>('tuya_errstr');

/// the words for a status code
String? tuya_errstr(int err) {
  final r = c_tuya_errstr(err);
  return _str(r);
}

// ---- Rules ----

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Constants ----

// ---- Protocol names ----

final int Function(Pointer<Uint8>, Pointer<Int32>) c_tuya_protocol_parse = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Int32>), int Function(Pointer<Uint8>, Pointer<Int32>)>('tuya_protocol_parse');

/// a protocol version from its name, "3.1" to "3.5"
(int value, int out) tuya_protocol_parse(String? s) {
  final _s = _cstr(s);
  final _out = _alloc<Int32>(4);
  try {
    final r = c_tuya_protocol_parse(_s, _out);
    return (r, _out.value);
  } finally {
    _free(_s);
    _free(_out);
  }
}

final int Function(int, Pointer<Pointer<Uint8>>) c_tuya_protocol_name = seatuyaLib.lookupFunction<Int32 Function(Int32, Pointer<Pointer<Uint8>>), int Function(int, Pointer<Pointer<Uint8>>)>('tuya_protocol_name');

/// the name of a protocol version, "3.3", into *out
(int value, String? out) tuya_protocol_name(int p) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_protocol_name(p, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

// ---- Handles ----

final int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>) c_tuya_new = seatuyaLib.lookupFunction<Int32 Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>), int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>)>('tuya_new');

/// a new handle, not connected, into *out
(int value, Pointer<TuyaDevice> out) tuya_new(String? version) {
  final _out = _alloc<Pointer<TuyaDevice>>(sizeOf<Pointer<Void>>());
  final _version = _cstr(version);
  try {
    final r = c_tuya_new(_out, _version);
    return (r, _out.value);
  } finally {
    _free(_out);
    _free(_version);
  }
}

final int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_open = seatuyaLib.lookupFunction<Int32 Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_open');

/// a new handle into *out, its credentials set, connected and negotiated
(int value, Pointer<TuyaDevice> out) tuya_open(String? device_id, String? host, String? local_key, String? version) {
  final _out = _alloc<Pointer<TuyaDevice>>(sizeOf<Pointer<Void>>());
  final _device_id = _cstr(device_id);
  final _host = _cstr(host);
  final _local_key = _cstr(local_key);
  final _version = _cstr(version);
  try {
    final r = c_tuya_open(_out, _device_id, _host, _local_key, _version);
    return (r, _out.value);
  } finally {
    _free(_out);
    _free(_device_id);
    _free(_host);
    _free(_local_key);
    _free(_version);
  }
}

final void Function(Pointer<TuyaDevice>) c_tuya_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_free');

/// disconnect and free a handle
void tuya_free(Pointer<TuyaDevice> dev) {
  c_tuya_free(dev);
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_set_protocol = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_set_protocol');

/// change the protocol of a handle that is not connected
int tuya_set_protocol(Pointer<TuyaDevice> dev, String? version) {
  final _version = _cstr(version);
  try {
    final r = c_tuya_set_protocol(dev, _version);
    return r;
  } finally {
    _free(_version);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_overlay_apply = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_overlay_apply');

/// set a handle's protocol and device22 from what is known of the product
int tuya_overlay_apply(Pointer<TuyaDevice> dev, String? product_id, String? config_stem) {
  final _product_id = _cstr(product_id);
  final _config_stem = _cstr(config_stem);
  try {
    final r = c_tuya_overlay_apply(dev, _product_id, _config_stem);
    return r;
  } finally {
    _free(_product_id);
    _free(_config_stem);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_set_credentials = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_set_credentials');

/// set the device id and local key
int tuya_set_credentials(Pointer<TuyaDevice> dev, String? device_id, String? local_key) {
  final _device_id = _cstr(device_id);
  final _local_key = _cstr(local_key);
  try {
    final r = c_tuya_set_credentials(dev, _device_id, _local_key);
    return r;
  } finally {
    _free(_device_id);
    _free(_local_key);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_device_id = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_device_id');

/// the device id, into *out
(int value, String? out) tuya_device_id(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_device_id(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_local_key = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_local_key');

/// the local key, into *out
(int value, String? out) tuya_local_key(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_local_key(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_host = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_host');

/// the host it connects to, into *out
(int value, String? out) tuya_host(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_host(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_protocol = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_protocol');

/// the protocol version
int tuya_protocol(Pointer<TuyaDevice> dev) {
  final r = c_tuya_protocol(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_session = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_session');

/// the state of the session
int tuya_session(Pointer<TuyaDevice> dev) {
  final r = c_tuya_session(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_socket = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_socket');

/// the state of the socket
int tuya_socket(Pointer<TuyaDevice> dev) {
  final r = c_tuya_socket(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_errno = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_errno');

/// the status code of the handle's last failing call, TUYA_OK when it succeeded
int tuya_errno(Pointer<TuyaDevice> dev) {
  final r = c_tuya_errno(dev);
  return r;
}

// ---- Connection ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_connect = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_connect');

/// connect to a host and port and negotiate the session
int tuya_connect(Pointer<TuyaDevice> dev, String? host, int port) {
  final _host = _cstr(host);
  try {
    final r = c_tuya_connect(dev, _host, port);
    return r;
  } finally {
    _free(_host);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_connect_resume = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_connect_resume');

/// carry on a non-blocking connect
int tuya_connect_resume(Pointer<TuyaDevice> dev) {
  final r = c_tuya_connect_resume(dev);
  return r;
}

final void Function(Pointer<TuyaDevice>) c_tuya_disconnect = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_disconnect');

/// close the connection
void tuya_disconnect(Pointer<TuyaDevice> dev) {
  c_tuya_disconnect(dev);
}

final int Function(Pointer<TuyaDevice>) c_tuya_reconnect = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_reconnect');

/// reconnect to the same host, with a status code
int tuya_reconnect(Pointer<TuyaDevice> dev) {
  final r = c_tuya_reconnect(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_fd = seatuyaLib.lookupFunction<IntPtr Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_fd');

/// the socket, for an event loop; -1 when not connected
int tuya_fd(Pointer<TuyaDevice> dev) {
  final r = c_tuya_fd(dev);
  return r;
}

// ---- Timing and retry ----

final int Function(Pointer<TuyaDevice>, int) c_tuya_set_timeout = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_set_timeout');

/// the deadline of a round trip, in milliseconds
int tuya_set_timeout(Pointer<TuyaDevice> dev, int ms) {
  final r = c_tuya_set_timeout(dev, ms);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, int) c_tuya_set_retry = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32, Int32), int Function(Pointer<TuyaDevice>, int, int)>('tuya_set_retry');

/// how often, and how far apart, a failed exchange is retried
int tuya_set_retry(Pointer<TuyaDevice> dev, int limit, int delay_ms) {
  final r = c_tuya_set_retry(dev, limit, delay_ms);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_timeout = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_timeout');

/// the deadline of a round trip, in milliseconds
int tuya_timeout(Pointer<TuyaDevice> dev) {
  final r = c_tuya_timeout(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_retry_limit = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_retry_limit');

/// how often a failed exchange is retried
int tuya_retry_limit(Pointer<TuyaDevice> dev) {
  final r = c_tuya_retry_limit(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_retry_delay = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_retry_delay');

/// the milliseconds between retries
int tuya_retry_delay(Pointer<TuyaDevice> dev) {
  final r = c_tuya_retry_delay(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_set_nonblocking = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_set_nonblocking');

/// non-blocking mode on (1) or off (0)
int tuya_set_nonblocking(Pointer<TuyaDevice> dev, int enable) {
  final r = c_tuya_set_nonblocking(dev, enable);
  return r;
}

// ---- device22 ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint16>, int) c_tuya_set_poll_dps = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint16>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint16>, int)>('tuya_set_poll_dps');

/// the data points a device22 status query asks for
int tuya_set_poll_dps(Pointer<TuyaDevice> dev, List<int>? dps) {
  final _dps = _uint16s(dps);
  try {
    final r = c_tuya_set_poll_dps(dev, _dps.$1, _dps.$2);
    return r;
  } finally {
    _free(_dps.$1);
  }
}

final void Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_set_device22 = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>, Pointer<Uint8>), void Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_set_device22');

/// poll the data points named (device22 mode), or stop with NULL
void tuya_set_device22(Pointer<TuyaDevice> dev, String? null_dps_json) {
  final _null_dps_json = _cstr(null_dps_json);
  try {
    c_tuya_set_device22(dev, _null_dps_json);
  } finally {
    _free(_null_dps_json);
  }
}

final bool Function(Pointer<TuyaDevice>) c_tuya_is_device22 = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_is_device22');

/// whether device22 mode is on
bool tuya_is_device22(Pointer<TuyaDevice> dev) {
  final r = c_tuya_is_device22(dev);
  return r;
}

// ---- Data points ----

final int Function(Pointer<TuyaDevice>) c_tuya_refresh = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_refresh');

/// ask the device for its data points and keep them on the handle
int tuya_refresh(Pointer<TuyaDevice> dev) {
  final r = c_tuya_refresh(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_ping = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_ping');

/// a heartbeat: whether the device answers
int tuya_ping(Pointer<TuyaDevice> dev) {
  final r = c_tuya_ping(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_dp_count = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_dp_count');

/// how many data points the handle holds
int tuya_dp_count(Pointer<TuyaDevice> dev) {
  final r = c_tuya_dp_count(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_dp_index = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16), int Function(Pointer<TuyaDevice>, int)>('tuya_dp_index');

/// the position of data point dp, or -1
int tuya_dp_index(Pointer<TuyaDevice> dev, int dp) {
  final r = c_tuya_dp_index(dev, dp);
  return r;
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_dp_id_at = seatuyaLib.lookupFunction<Uint16 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_dp_id_at');

/// the id of the data point at position i
int tuya_dp_id_at(Pointer<TuyaDevice> dev, int i) {
  final r = c_tuya_dp_id_at(dev, i);
  return r;
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_dp_type_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_dp_type_at');

/// the kind of the value at position i, enum tuya_value_type
int tuya_dp_type_at(Pointer<TuyaDevice> dev, int i) {
  final r = c_tuya_dp_type_at(dev, i);
  return r;
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_dp_int_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_dp_int_at');

/// the value at position i, a bool or int
int tuya_dp_int_at(Pointer<TuyaDevice> dev, int i) {
  final r = c_tuya_dp_int_at(dev, i);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Pointer<Uint8>>) c_tuya_dp_str_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, int, Pointer<Pointer<Uint8>>)>('tuya_dp_str_at');

/// the value at position i as text, into *out
(int value, String? out) tuya_dp_str_at(Pointer<TuyaDevice> dev, int i) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_dp_str_at(dev, i, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_status_json = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_status_json');

/// the data points as the device sent them, JSON, into *out
(int value, String? out) tuya_status_json(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_status_json(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

// ---- Writing data points ----

final int Function(Pointer<TuyaDevice>) c_tuya_write_begin = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_write_begin');

/// open a batch of writes
int tuya_write_begin(Pointer<TuyaDevice> dev) {
  final r = c_tuya_write_begin(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, int) c_tuya_write_bool = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Int32), int Function(Pointer<TuyaDevice>, int, int)>('tuya_write_bool');

/// add a bool (0 or 1) to the batch
int tuya_write_bool(Pointer<TuyaDevice> dev, int dp, int value) {
  final r = c_tuya_write_bool(dev, dp, value);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, int) c_tuya_write_int = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Int32), int Function(Pointer<TuyaDevice>, int, int)>('tuya_write_int');

/// add an integer to the batch
int tuya_write_int(Pointer<TuyaDevice> dev, int dp, int value) {
  final r = c_tuya_write_int(dev, dp, value);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>) c_tuya_write_str = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>)>('tuya_write_str');

/// add a string to the batch
int tuya_write_str(Pointer<TuyaDevice> dev, int dp, String? value) {
  final _value = _cstr(value);
  try {
    final r = c_tuya_write_str(dev, dp, _value);
    return r;
  } finally {
    _free(_value);
  }
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>) c_tuya_write_number = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>)>('tuya_write_number');

/// add a number, given as text, to the batch
int tuya_write_number(Pointer<TuyaDevice> dev, int dp, String? text) {
  final _text = _cstr(text);
  try {
    final r = c_tuya_write_number(dev, dp, _text);
    return r;
  } finally {
    _free(_text);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_write_commit = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_write_commit');

/// send the batch in one frame and keep the answer
int tuya_write_commit(Pointer<TuyaDevice> dev) {
  final r = c_tuya_write_commit(dev);
  return r;
}

final void Function(Pointer<TuyaDevice>) c_tuya_write_abort = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_write_abort');

/// drop the batch
void tuya_write_abort(Pointer<TuyaDevice> dev) {
  c_tuya_write_abort(dev);
}

final int Function(Pointer<TuyaDevice>, int, int) c_tuya_set_bool = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Int32), int Function(Pointer<TuyaDevice>, int, int)>('tuya_set_bool');

/// write one bool (0 or 1)
int tuya_set_bool(Pointer<TuyaDevice> dev, int dp, int value) {
  final r = c_tuya_set_bool(dev, dp, value);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, int) c_tuya_set_int = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Int32), int Function(Pointer<TuyaDevice>, int, int)>('tuya_set_int');

/// write one integer
int tuya_set_int(Pointer<TuyaDevice> dev, int dp, int value) {
  final r = c_tuya_set_int(dev, dp, value);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>) c_tuya_set_str = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>)>('tuya_set_str');

/// write one string
int tuya_set_str(Pointer<TuyaDevice> dev, int dp, String? value) {
  final _value = _cstr(value);
  try {
    final r = c_tuya_set_str(dev, dp, _value);
    return r;
  } finally {
    _free(_value);
  }
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>) c_tuya_set_number = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>)>('tuya_set_number');

/// write one number, given as text
int tuya_set_number(Pointer<TuyaDevice> dev, int dp, String? text) {
  final _text = _cstr(text);
  try {
    final r = c_tuya_set_number(dev, dp, _text);
    return r;
  } finally {
    _free(_text);
  }
}

// ---- Raw frames ----

final int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>, Pointer<Uint8>, int) c_tuya_frame_build = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32, Pointer<Uint8>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, int, Pointer<Uint8>, Pointer<Uint8>, int)>('tuya_frame_build');

/// an encrypted frame for a command, into the caller's buffer
(int value, Uint8List out) tuya_frame_build(Pointer<TuyaDevice> dev, int cmd, String? payload, [int cap = 4096]) {
  final _payload = _cstr(payload);
  final _out_size = cap > 1 ? cap : 1;
  final _out = _alloc<Uint8>(_out_size);
  try {
    final r = c_tuya_frame_build(dev, cmd, _payload, _out, _out_size);
    return (r, Uint8List.fromList(_out.asTypedList(r > 0 ? r : 0)));
  } finally {
    _free(_payload);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_frame_decode = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_frame_decode');

/// decrypt a received frame and keep its data points
int tuya_frame_decode(Pointer<TuyaDevice> dev, Uint8List? in_) {
  final _in = _bytes(in_);
  try {
    final r = c_tuya_frame_decode(dev, _in.$1, _in.$2);
    return r;
  } finally {
    _free(_in.$1);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_send = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_send');

/// send bytes as they are
int tuya_send(Pointer<TuyaDevice> dev, Uint8List? buf) {
  final _buf = _bytes(buf);
  try {
    final r = c_tuya_send(dev, _buf.$1, _buf.$2);
    return r;
  } finally {
    _free(_buf.$1);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_recv = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_recv');

/// receive what bytes there are
(int value, Uint8List buf) tuya_recv(Pointer<TuyaDevice> dev, [int cap = 4096]) {
  final _buf_size = cap > 1 ? cap : 1;
  final _buf = _alloc<Uint8>(_buf_size);
  try {
    final r = c_tuya_recv(dev, _buf, _buf_size);
    return (r, Uint8List.fromList(_buf.asTypedList(r > 0 ? r : 0)));
  } finally {
    _free(_buf);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, int) c_tuya_recv_frame = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, int)>('tuya_recv_frame');

/// receive one whole frame
(int value, Uint8List buf) tuya_recv_frame(Pointer<TuyaDevice> dev, int minsize, [int cap = 4096]) {
  final _buf_size = cap > 1 ? cap : 1;
  final _buf = _alloc<Uint8>(_buf_size);
  try {
    final r = c_tuya_recv_frame(dev, _buf, _buf_size, minsize);
    return (r, Uint8List.fromList(_buf.asTypedList(r > 0 ? r : 0)));
  } finally {
    _free(_buf);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_readable = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_readable');

/// 1 when a receive would not wait
int tuya_readable(Pointer<TuyaDevice> dev) {
  final r = c_tuya_readable(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_writable = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_writable');

/// 1 when a send would not wait
int tuya_writable(Pointer<TuyaDevice> dev) {
  final r = c_tuya_writable(dev);
  return r;
}

final void Function(Pointer<TuyaDevice>, Pointer<NativeFunction<tuya_trace_fn_native>>, Pointer<Void>) c_tuya_set_trace = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>, Pointer<NativeFunction<tuya_trace_fn_native>>, Pointer<Void>), void Function(Pointer<TuyaDevice>, Pointer<NativeFunction<tuya_trace_fn_native>>, Pointer<Void>)>('tuya_set_trace');

/// a function told of every frame, for debugging
void tuya_set_trace(Pointer<TuyaDevice> dev, void Function(int tx, Uint8List buf)? cb) {
  final _key = dev.address;
  _callbacks.remove(_key)?.close();
  NativeCallable<tuya_trace_fn_native>? _cb;
  if (cb != null) {
    final _fn = cb;
    _cb = NativeCallable<tuya_trace_fn_native>.isolateLocal((Pointer<Void> ctx, int tx, Pointer<Uint8> buf, int len) {
      _fn(tx, Uint8List.fromList(buf.asTypedList(len)));
    });
    _callbacks[_key] = _cb;
  }
  c_tuya_set_trace(dev, _cb?.nativeFunction ?? nullptr, nullptr);
}

// ---- The handshake, step by step ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_connect_tcp = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_connect_tcp');

/// connect to a host and port without the handshake
int tuya_connect_tcp(Pointer<TuyaDevice> dev, String? host, int port) {
  final _host = _cstr(host);
  try {
    final r = c_tuya_connect_tcp(dev, _host, port);
    return r;
  } finally {
    _free(_host);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_session_begin = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_session_begin');

/// send the handshake's opening frame
int tuya_session_begin(Pointer<TuyaDevice> dev) {
  final r = c_tuya_session_begin(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_session_end = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_session_end');

/// check the device's answer and send the closing frame
int tuya_session_end(Pointer<TuyaDevice> dev, Uint8List? in_) {
  final _in = _bytes(in_);
  try {
    final r = c_tuya_session_end(dev, _in.$1, _in.$2);
    return r;
  } finally {
    _free(_in.$1);
  }
}

// ---- Configuration files ----

final int Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>) c_tuya_conf_load = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>), int Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>)>('tuya_conf_load');

/// read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
(int value, Pointer<TuyaConf> out) tuya_conf_load(String? path) {
  final _path = _cstr(path);
  final _out = _alloc<Pointer<TuyaConf>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_conf_load(_path, _out);
    return (r, _out.value);
  } finally {
    _free(_path);
    _free(_out);
  }
}

final int Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>) c_tuya_conf_load_tinytuya = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>), int Function(Pointer<Uint8>, Pointer<Pointer<TuyaConf>>)>('tuya_conf_load_tinytuya');

/// read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
(int value, Pointer<TuyaConf> out) tuya_conf_load_tinytuya(String? path) {
  final _path = _cstr(path);
  final _out = _alloc<Pointer<TuyaConf>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_conf_load_tinytuya(_path, _out);
    return (r, _out.value);
  } finally {
    _free(_path);
    _free(_out);
  }
}

final int Function(Pointer<TuyaConf>, Pointer<Pointer<Uint8>>) c_tuya_conf_error = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaConf>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaConf>, Pointer<Pointer<Uint8>>)>('tuya_conf_error');

/// why the file was not read: the code, and the words into *out
(int value, String? out) tuya_conf_error(Pointer<TuyaConf> conf) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_conf_error(conf, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_conf_get = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_conf_get');

/// the value of KEY in [TABLE], into *out
(int value, String? out) tuya_conf_get(Pointer<TuyaConf> conf, String? table, String? key) {
  final _table = _cstr(table);
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_conf_get(conf, _table, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_table);
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_conf_set = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_conf_set');

/// write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
int tuya_conf_set(String? path, String? table, String? key, String? value) {
  final _path = _cstr(path);
  final _table = _cstr(table);
  final _key = _cstr(key);
  final _value = _cstr(value);
  try {
    final r = c_tuya_conf_set(_path, _table, _key, _value);
    return r;
  } finally {
    _free(_path);
    _free(_table);
    _free(_key);
    _free(_value);
  }
}

final void Function(Pointer<TuyaConf>) c_tuya_conf_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaConf>), void Function(Pointer<TuyaConf>)>('tuya_conf_free');

/// free the handle
void tuya_conf_free(Pointer<TuyaConf> conf) {
  c_tuya_conf_free(conf);
}

// ---- Models and entities ----

final int Function() c_tuya_model_count = seatuyaLib.lookupFunction<Int32 Function(), int Function()>('tuya_model_count');

/// how many models there are
int tuya_model_count() {
  final r = c_tuya_model_count();
  return r;
}

final int Function(int, Pointer<Pointer<Uint8>>) c_tuya_model_at = seatuyaLib.lookupFunction<Int32 Function(Int32, Pointer<Pointer<Uint8>>), int Function(int, Pointer<Pointer<Uint8>>)>('tuya_model_at');

/// the stem of the Ith model (0 up, in the order of the stems), into *out
(int value, String? out) tuya_model_at(int i) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_model_at(i, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<Uint8>, int, Pointer<Pointer<Uint8>>) c_tuya_model_for_product = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Int32, Pointer<Pointer<Uint8>>), int Function(Pointer<Uint8>, int, Pointer<Pointer<Uint8>>)>('tuya_model_for_product');

/// the stem of the Ith model that lists the product id (run-time models first), into *out
(int value, String? out) tuya_model_for_product(String? product_id, int i) {
  final _product_id = _cstr(product_id);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_model_for_product(_product_id, i, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_product_id);
    _free(_out);
  }
}

final int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_model_info = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_model_info');

/// a fact about the model of STEM, into *out
(int value, String? out) tuya_model_info(String? stem, String? key) {
  final _stem = _cstr(stem);
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_model_info(_stem, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_stem);
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<Uint8>) c_tuya_model_load = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>), int Function(Pointer<Uint8>)>('tuya_model_load');

/// load the models of a .device file, or of every one in a directory, over those held: how many
int tuya_model_load(String? path) {
  final _path = _cstr(path);
  try {
    final r = c_tuya_model_load(_path);
    return r;
  } finally {
    _free(_path);
  }
}

final int Function(Pointer<Pointer<Uint8>>) c_tuya_model_error = seatuyaLib.lookupFunction<Int32 Function(Pointer<Pointer<Uint8>>), int Function(Pointer<Pointer<Uint8>>)>('tuya_model_error');

/// what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
(int value, String? out) tuya_model_error() {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_model_error(_out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_set_model = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_set_model');

/// set a device's model, by stem or product id
int tuya_set_model(Pointer<TuyaDevice> dev, String? stem_or_product) {
  final _stem_or_product = _cstr(stem_or_product);
  try {
    final r = c_tuya_set_model(dev, _stem_or_product);
    return r;
  } finally {
    _free(_stem_or_product);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_match_model = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_match_model');

/// the stem of the model a product id would get on this device, into *out
(int value, String? out) tuya_match_model(Pointer<TuyaDevice> dev, String? product_id) {
  final _product_id = _cstr(product_id);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_match_model(dev, _product_id, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_product_id);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_device_model = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_device_model');

/// the stem of a device's model, into *out
(int value, String? out) tuya_device_model(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_device_model(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>) c_tuya_entity_count = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_entity_count');

/// how many entities a device's model has
int tuya_entity_count(Pointer<TuyaDevice> dev) {
  final r = c_tuya_entity_count(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>, int, Pointer<Pointer<Uint8>>) c_tuya_entity_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, int, Pointer<Pointer<Uint8>>)>('tuya_entity_at');

/// the key of the Ith entity, into *out
(int value, String? out) tuya_entity_at(Pointer<TuyaDevice> dev, int i) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_entity_at(dev, i, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_entity_info = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_entity_info');

/// a fact about an entity, into *out
(int value, String? out) tuya_entity_info(Pointer<TuyaDevice> dev, String? ent, String? key) {
  final _ent = _cstr(ent);
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_entity_info(dev, _ent, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_ent);
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_prop_count = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_prop_count');

/// how many properties an entity has
int tuya_prop_count(Pointer<TuyaDevice> dev, String? ent) {
  final _ent = _cstr(ent);
  try {
    final r = c_tuya_prop_count(dev, _ent);
    return r;
  } finally {
    _free(_ent);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Pointer<Uint8>>) c_tuya_prop_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Pointer<Uint8>>)>('tuya_prop_at');

/// the name of the Ith property of an entity, into *out
(int value, String? out) tuya_prop_at(Pointer<TuyaDevice> dev, String? ent, int i) {
  final _ent = _cstr(ent);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_prop_at(dev, _ent, i, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_ent);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_prop_info = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_prop_info');

/// a fact about a property, into *out
(int value, String? out) tuya_prop_info(Pointer<TuyaDevice> dev, String? ent, String? prop, String? key) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_prop_info(dev, _ent, _prop, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_ent);
    _free(_prop);
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_get = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_get');

/// the value of a property, into *out
(int value, String? out) tuya_get(Pointer<TuyaDevice> dev, String? ent, String? prop) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_get(dev, _ent, _prop, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_ent);
    _free(_prop);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_set = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_set');

/// set a property to a value, by the rules of the model
int tuya_set(Pointer<TuyaDevice> dev, String? ent, String? prop, String? value) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  final _value = _cstr(value);
  try {
    final r = c_tuya_set(dev, _ent, _prop, _value);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
    _free(_value);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_set_preview = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_set_preview');

/// the ID=JSON lines tuya_set would write, into *out; writes nothing
(int value, String? out) tuya_set_preview(Pointer<TuyaDevice> dev, String? ent, String? prop, String? value) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  final _value = _cstr(value);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_set_preview(dev, _ent, _prop, _value, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_ent);
    _free(_prop);
    _free(_value);
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>) c_tuya_entity_error = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<Uint8>>)>('tuya_entity_error');

/// why the last entity call failed, into *out
(int value, String? out) tuya_entity_error(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_entity_error(dev, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_prop_has_value = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_prop_has_value');

/// TUYA_OK when a property has a value now
int tuya_prop_has_value(Pointer<TuyaDevice> dev, String? ent, String? prop) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_has_value(dev, _ent, _prop);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_prop_int = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_prop_int');

/// a property's value as an int (0 when it has none)
int tuya_prop_int(Pointer<TuyaDevice> dev, String? ent, String? prop) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_int(dev, _ent, _prop);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final double Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_prop_float = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), double Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_prop_float');

/// a property's value as a double (0 when it has none)
double tuya_prop_float(Pointer<TuyaDevice> dev, String? ent, String? prop) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_float(dev, _ent, _prop);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_prop_bool = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_prop_bool');

/// a property's value as 0 or 1 (0 when it has none)
int tuya_prop_bool(Pointer<TuyaDevice> dev, String? ent, String? prop) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_bool(dev, _ent, _prop);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, int) c_tuya_prop_set_int = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, int)>('tuya_prop_set_int');

/// set a property to an int, by the rules of the model
int tuya_prop_set_int(Pointer<TuyaDevice> dev, String? ent, String? prop, int value) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_set_int(dev, _ent, _prop, value);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, double) c_tuya_prop_set_float = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Double), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, double)>('tuya_prop_set_float');

/// set a property to a double, by the rules of the model
int tuya_prop_set_float(Pointer<TuyaDevice> dev, String? ent, String? prop, double value) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_set_float(dev, _ent, _prop, value);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, int) c_tuya_prop_set_bool = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, Pointer<Uint8>, int)>('tuya_prop_set_bool');

/// set a property to 0 or 1, by the rules of the model
int tuya_prop_set_bool(Pointer<TuyaDevice> dev, String? ent, String? prop, int value) {
  final _ent = _cstr(ent);
  final _prop = _cstr(prop);
  try {
    final r = c_tuya_prop_set_bool(dev, _ent, _prop, value);
    return r;
  } finally {
    _free(_ent);
    _free(_prop);
  }
}

// ---- Device classes ----

final int Function(Pointer<TuyaDevice>, Pointer<Pointer<TuyaObj>>) c_tuya_obj_open = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Pointer<TuyaObj>>), int Function(Pointer<TuyaDevice>, Pointer<Pointer<TuyaObj>>)>('tuya_obj_open');

/// an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
(int value, Pointer<TuyaObj> out) tuya_obj_open(Pointer<TuyaDevice> dev) {
  final _out = _alloc<Pointer<TuyaObj>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_obj_open(dev, _out);
    return (r, _out.value);
  } finally {
    _free(_out);
  }
}

final void Function(Pointer<TuyaObj>) c_tuya_obj_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaObj>), void Function(Pointer<TuyaObj>)>('tuya_obj_free');

/// free the handle
void tuya_obj_free(Pointer<TuyaObj> o) {
  c_tuya_obj_free(o);
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_obj_role_dp = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_obj_role_dp');

/// obj role dp (seatuya_class(3))
int tuya_obj_role_dp(Pointer<TuyaObj> o, String? role) {
  final _role = _cstr(role);
  try {
    final r = c_tuya_obj_role_dp(o, _role);
    return r;
  } finally {
    _free(_role);
  }
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_obj_has_role = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_obj_has_role');

/// obj has role (seatuya_class(3))
int tuya_obj_has_role(Pointer<TuyaObj> o, String? role) {
  final _role = _cstr(role);
  try {
    final r = c_tuya_obj_has_role(o, _role);
    return r;
  } finally {
    _free(_role);
  }
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_is = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_is');

/// is (seatuya_class(3))
int tuya_is(Pointer<TuyaObj> o, String? stem) {
  final _stem = _cstr(stem);
  try {
    final r = c_tuya_is(o, _stem);
    return r;
  } finally {
    _free(_stem);
  }
}

final double Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_obj_get_num = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaObj>, Pointer<Uint8>), double Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_obj_get_num');

/// obj get num (seatuya_class(3))
double tuya_obj_get_num(Pointer<TuyaObj> o, String? role) {
  final _role = _cstr(role);
  try {
    final r = c_tuya_obj_get_num(o, _role);
    return r;
  } finally {
    _free(_role);
  }
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_obj_get_bool = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_obj_get_bool');

/// obj get bool (seatuya_class(3))
int tuya_obj_get_bool(Pointer<TuyaObj> o, String? role) {
  final _role = _cstr(role);
  try {
    final r = c_tuya_obj_get_bool(o, _role);
    return r;
  } finally {
    _free(_role);
  }
}

final int Function(Pointer<TuyaObj>) c_tuya_switchable_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_switchable_on');

/// switchable on (seatuya_class(3))
int tuya_switchable_on(Pointer<TuyaObj> o) {
  final r = c_tuya_switchable_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_switchable_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_switchable_off');

/// switchable off (seatuya_class(3))
int tuya_switchable_off(Pointer<TuyaObj> o) {
  final r = c_tuya_switchable_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_switchable_toggle = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_switchable_toggle');

/// switchable toggle (seatuya_class(3))
int tuya_switchable_toggle(Pointer<TuyaObj> o) {
  final r = c_tuya_switchable_toggle(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_switchable_is_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_switchable_is_on');

/// switchable is on (seatuya_class(3))
int tuya_switchable_is_on(Pointer<TuyaObj> o) {
  final r = c_tuya_switchable_is_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_dimmable_set_percent = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_dimmable_set_percent');

/// dimmable set percent (seatuya_class(3))
int tuya_dimmable_set_percent(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_dimmable_set_percent(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_dimmable_get_percent = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_dimmable_get_percent');

/// dimmable get percent (seatuya_class(3))
int tuya_dimmable_get_percent(Pointer<TuyaObj> o) {
  final r = c_tuya_dimmable_get_percent(o);
  return r;
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_mode_set = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_mode_set');

/// mode set (seatuya_class(3))
int tuya_mode_set(Pointer<TuyaObj> o, String? role, String? mode) {
  final _role = _cstr(role);
  final _mode = _cstr(mode);
  try {
    final r = c_tuya_mode_set(o, _role, _mode);
    return r;
  } finally {
    _free(_role);
    _free(_mode);
  }
}

final int Function(Pointer<TuyaObj>, double) c_tuya_climate_set_temp = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Double), int Function(Pointer<TuyaObj>, double)>('tuya_climate_set_temp');

/// climate set temp (seatuya_class(3))
int tuya_climate_set_temp(Pointer<TuyaObj> o, double celsius) {
  final r = c_tuya_climate_set_temp(o, celsius);
  return r;
}

final double Function(Pointer<TuyaObj>) c_tuya_climate_get_temp = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaObj>), double Function(Pointer<TuyaObj>)>('tuya_climate_get_temp');

/// climate get temp (seatuya_class(3))
double tuya_climate_get_temp(Pointer<TuyaObj> o) {
  final r = c_tuya_climate_get_temp(o);
  return r;
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_climate_set_mode = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_climate_set_mode');

/// climate set mode (seatuya_class(3))
int tuya_climate_set_mode(Pointer<TuyaObj> o, String? mode) {
  final _mode = _cstr(mode);
  try {
    final r = c_tuya_climate_set_mode(o, _mode);
    return r;
  } finally {
    _free(_mode);
  }
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_climate_set_preset = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_climate_set_preset');

/// climate set preset (seatuya_class(3))
int tuya_climate_set_preset(Pointer<TuyaObj> o, String? preset) {
  final _preset = _cstr(preset);
  try {
    final r = c_tuya_climate_set_preset(o, _preset);
    return r;
  } finally {
    _free(_preset);
  }
}

final int Function(Pointer<TuyaObj>) c_tuya_bulb_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_bulb_on');

/// bulb on (seatuya_class(3))
int tuya_bulb_on(Pointer<TuyaObj> o) {
  final r = c_tuya_bulb_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_bulb_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_bulb_off');

/// bulb off (seatuya_class(3))
int tuya_bulb_off(Pointer<TuyaObj> o) {
  final r = c_tuya_bulb_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_bulb_set_brightness = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_bulb_set_brightness');

/// bulb set brightness (seatuya_class(3))
int tuya_bulb_set_brightness(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_bulb_set_brightness(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_bulb_set_color_temp = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_bulb_set_color_temp');

/// bulb set color temp (seatuya_class(3))
int tuya_bulb_set_color_temp(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_bulb_set_color_temp(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_outlet_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_outlet_on');

/// outlet on (seatuya_class(3))
int tuya_outlet_on(Pointer<TuyaObj> o) {
  final r = c_tuya_outlet_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_outlet_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_outlet_off');

/// outlet off (seatuya_class(3))
int tuya_outlet_off(Pointer<TuyaObj> o) {
  final r = c_tuya_outlet_off(o);
  return r;
}

final double Function(Pointer<TuyaObj>) c_tuya_outlet_power_w = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaObj>), double Function(Pointer<TuyaObj>)>('tuya_outlet_power_w');

/// outlet power w (seatuya_class(3))
double tuya_outlet_power_w(Pointer<TuyaObj> o) {
  final r = c_tuya_outlet_power_w(o);
  return r;
}

final double Function(Pointer<TuyaObj>) c_tuya_outlet_energy_kwh = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaObj>), double Function(Pointer<TuyaObj>)>('tuya_outlet_energy_kwh');

/// outlet energy kwh (seatuya_class(3))
double tuya_outlet_energy_kwh(Pointer<TuyaObj> o) {
  final r = c_tuya_outlet_energy_kwh(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_cover_open = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_cover_open');

/// cover open (seatuya_class(3))
int tuya_cover_open(Pointer<TuyaObj> o) {
  final r = c_tuya_cover_open(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_cover_close = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_cover_close');

/// cover close (seatuya_class(3))
int tuya_cover_close(Pointer<TuyaObj> o) {
  final r = c_tuya_cover_close(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_cover_stop = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_cover_stop');

/// cover stop (seatuya_class(3))
int tuya_cover_stop(Pointer<TuyaObj> o) {
  final r = c_tuya_cover_stop(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_cover_set_position = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_cover_set_position');

/// cover set position (seatuya_class(3))
int tuya_cover_set_position(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_cover_set_position(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_cover_get_position = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_cover_get_position');

/// cover get position (seatuya_class(3))
int tuya_cover_get_position(Pointer<TuyaObj> o) {
  final r = c_tuya_cover_get_position(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_fan_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_fan_on');

/// fan on (seatuya_class(3))
int tuya_fan_on(Pointer<TuyaObj> o) {
  final r = c_tuya_fan_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_fan_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_fan_off');

/// fan off (seatuya_class(3))
int tuya_fan_off(Pointer<TuyaObj> o) {
  final r = c_tuya_fan_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_fan_set_speed = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_fan_set_speed');

/// fan set speed (seatuya_class(3))
int tuya_fan_set_speed(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_fan_set_speed(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_fan_set_preset = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_fan_set_preset');

/// fan set preset (seatuya_class(3))
int tuya_fan_set_preset(Pointer<TuyaObj> o, String? preset) {
  final _preset = _cstr(preset);
  try {
    final r = c_tuya_fan_set_preset(o, _preset);
    return r;
  } finally {
    _free(_preset);
  }
}

final int Function(Pointer<TuyaObj>) c_tuya_humidifier_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_humidifier_on');

/// humidifier on (seatuya_class(3))
int tuya_humidifier_on(Pointer<TuyaObj> o) {
  final r = c_tuya_humidifier_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_humidifier_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_humidifier_off');

/// humidifier off (seatuya_class(3))
int tuya_humidifier_off(Pointer<TuyaObj> o) {
  final r = c_tuya_humidifier_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_humidifier_set_target = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_humidifier_set_target');

/// humidifier set target (seatuya_class(3))
int tuya_humidifier_set_target(Pointer<TuyaObj> o, int rh) {
  final r = c_tuya_humidifier_set_target(o, rh);
  return r;
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_humidifier_set_mode = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_humidifier_set_mode');

/// humidifier set mode (seatuya_class(3))
int tuya_humidifier_set_mode(Pointer<TuyaObj> o, String? mode) {
  final _mode = _cstr(mode);
  try {
    final r = c_tuya_humidifier_set_mode(o, _mode);
    return r;
  } finally {
    _free(_mode);
  }
}

final int Function(Pointer<TuyaObj>) c_tuya_vacuum_start = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_vacuum_start');

/// vacuum start (seatuya_class(3))
int tuya_vacuum_start(Pointer<TuyaObj> o) {
  final r = c_tuya_vacuum_start(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_vacuum_stop = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_vacuum_stop');

/// vacuum stop (seatuya_class(3))
int tuya_vacuum_stop(Pointer<TuyaObj> o) {
  final r = c_tuya_vacuum_stop(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_vacuum_return_to_base = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_vacuum_return_to_base');

/// vacuum return to base (seatuya_class(3))
int tuya_vacuum_return_to_base(Pointer<TuyaObj> o) {
  final r = c_tuya_vacuum_return_to_base(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_lock_unlock = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_lock_unlock');

/// lock unlock (seatuya_class(3))
int tuya_lock_unlock(Pointer<TuyaObj> o) {
  final r = c_tuya_lock_unlock(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_lock_is_locked = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_lock_is_locked');

/// lock is locked (seatuya_class(3))
int tuya_lock_is_locked(Pointer<TuyaObj> o) {
  final r = c_tuya_lock_is_locked(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_water_heater_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_water_heater_on');

/// water heater on (seatuya_class(3))
int tuya_water_heater_on(Pointer<TuyaObj> o) {
  final r = c_tuya_water_heater_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_water_heater_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_water_heater_off');

/// water heater off (seatuya_class(3))
int tuya_water_heater_off(Pointer<TuyaObj> o) {
  final r = c_tuya_water_heater_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>, double) c_tuya_water_heater_set_temp = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Double), int Function(Pointer<TuyaObj>, double)>('tuya_water_heater_set_temp');

/// water heater set temp (seatuya_class(3))
int tuya_water_heater_set_temp(Pointer<TuyaObj> o, double celsius) {
  final r = c_tuya_water_heater_set_temp(o, celsius);
  return r;
}

final double Function(Pointer<TuyaObj>) c_tuya_water_heater_get_temp = seatuyaLib.lookupFunction<Double Function(Pointer<TuyaObj>), double Function(Pointer<TuyaObj>)>('tuya_water_heater_get_temp');

/// water heater get temp (seatuya_class(3))
double tuya_water_heater_get_temp(Pointer<TuyaObj> o) {
  final r = c_tuya_water_heater_get_temp(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_valve_open = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_valve_open');

/// valve open (seatuya_class(3))
int tuya_valve_open(Pointer<TuyaObj> o) {
  final r = c_tuya_valve_open(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_valve_close = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_valve_close');

/// valve close (seatuya_class(3))
int tuya_valve_close(Pointer<TuyaObj> o) {
  final r = c_tuya_valve_close(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_siren_on = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_siren_on');

/// siren on (seatuya_class(3))
int tuya_siren_on(Pointer<TuyaObj> o) {
  final r = c_tuya_siren_on(o);
  return r;
}

final int Function(Pointer<TuyaObj>) c_tuya_siren_off = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>), int Function(Pointer<TuyaObj>)>('tuya_siren_off');

/// siren off (seatuya_class(3))
int tuya_siren_off(Pointer<TuyaObj> o) {
  final r = c_tuya_siren_off(o);
  return r;
}

final int Function(Pointer<TuyaObj>, int) c_tuya_siren_set_volume = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Int32), int Function(Pointer<TuyaObj>, int)>('tuya_siren_set_volume');

/// siren set volume (seatuya_class(3))
int tuya_siren_set_volume(Pointer<TuyaObj> o, int pct) {
  final r = c_tuya_siren_set_volume(o, pct);
  return r;
}

final int Function(Pointer<TuyaObj>, Pointer<Uint8>) c_tuya_siren_set_tone = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaObj>, Pointer<Uint8>), int Function(Pointer<TuyaObj>, Pointer<Uint8>)>('tuya_siren_set_tone');

/// siren set tone (seatuya_class(3))
int tuya_siren_set_tone(Pointer<TuyaObj> o, String? tone) {
  final _tone = _cstr(tone);
  try {
    final r = c_tuya_siren_set_tone(o, _tone);
    return r;
  } finally {
    _free(_tone);
  }
}

// ---- The Tuya cloud ----

final int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<TuyaCloud>>) c_tuya_cloud_new = seatuyaLib.lookupFunction<Int32 Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<TuyaCloud>>), int Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<TuyaCloud>>)>('tuya_cloud_new');

/// a client of the Tuya cloud's OpenAPI, a handle into *out
(int value, Pointer<TuyaCloud> out) tuya_cloud_new(String? region, String? key, String? secret) {
  final _region = _cstr(region);
  final _key = _cstr(key);
  final _secret = _cstr(secret);
  final _out = _alloc<Pointer<TuyaCloud>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_new(_region, _key, _secret, _out);
    return (r, _out.value);
  } finally {
    _free(_region);
    _free(_key);
    _free(_secret);
    _free(_out);
  }
}

final void Function(Pointer<TuyaCloud>) c_tuya_cloud_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaCloud>), void Function(Pointer<TuyaCloud>)>('tuya_cloud_free');

/// free the handle
void tuya_cloud_free(Pointer<TuyaCloud> c) {
  c_tuya_cloud_free(c);
}

final int Function(Pointer<TuyaCloud>) c_tuya_cloud_use_https = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>), int Function(Pointer<TuyaCloud>)>('tuya_cloud_use_https');

/// use the HTTPS transport of libseatuya_cloud
int tuya_cloud_use_https(Pointer<TuyaCloud> c) {
  final r = c_tuya_cloud_use_https(c);
  return r;
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_cloud_call = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_cloud_call');

/// a signed call of the OpenAPI, the result as JSON into *out
(int value, String? out) tuya_cloud_call(Pointer<TuyaCloud> c, String? method, String? path, String? body) {
  final _method = _cstr(method);
  final _path = _cstr(path);
  final _body = _cstr(body);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_call(c, _method, _path, _body, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_method);
    _free(_path);
    _free(_body);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_cloud_device_info = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_cloud_device_info');

/// a fact of a device (local_key, name, ...) into *out
(int value, String? out) tuya_cloud_device_info(Pointer<TuyaCloud> c, String? device_id, String? key) {
  final _device_id = _cstr(device_id);
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_device_info(c, _device_id, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_device_id);
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>) c_tuya_cloud_devices = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>)>('tuya_cloud_devices');

/// the devices of the account of a device: how many, or a negative code
int tuya_cloud_devices(Pointer<TuyaCloud> c, String? device_id) {
  final _device_id = _cstr(device_id);
  try {
    final r = c_tuya_cloud_devices(c, _device_id);
    return r;
  } finally {
    _free(_device_id);
  }
}

final int Function(Pointer<TuyaCloud>, int, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_cloud_device_at = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Int32, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, int, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_cloud_device_at');

/// a fact of the I-th device listed by tuya_cloud_devices into *out
(int value, String? out) tuya_cloud_device_at(Pointer<TuyaCloud> c, int i, String? key) {
  final _key = _cstr(key);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_device_at(c, i, _key, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_key);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_cloud_thing_model = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_cloud_thing_model');

/// a device's thing model, as JSON text into *out
(int value, String? out) tuya_cloud_thing_model(Pointer<TuyaCloud> c, String? device_id) {
  final _device_id = _cstr(device_id);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_thing_model(c, _device_id, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_device_id);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_thing2dev = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_thing2dev');

/// a thing model to the text of a .device file into *out
(int value, String? out) tuya_thing2dev(Pointer<TuyaCloud> c, String? model_json, String? product_id, String? product_name) {
  final _model_json = _cstr(model_json);
  final _product_id = _cstr(product_id);
  final _product_name = _cstr(product_name);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_thing2dev(c, _model_json, _product_id, _product_name, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_model_json);
    _free(_product_id);
    _free(_product_name);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>) c_tuya_cloud_error = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>)>('tuya_cloud_error');

/// why the last call failed: the code, and the words into *out
(int value, String? out) tuya_cloud_error(Pointer<TuyaCloud> c) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_cloud_error(c, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>) c_tuya_report_make = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>, Pointer<Pointer<Uint8>>)>('tuya_report_make');

/// make the report of a device product, the text of its .device into *out
(int value, String? out) tuya_report_make(Pointer<TuyaCloud> c, String? device_id) {
  final _device_id = _cstr(device_id);
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_report_make(c, _device_id, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_device_id);
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>) c_tuya_report_install = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>)>('tuya_report_install');

/// write the report made where tuya_model_load finds it, the path into *out
(int value, String? out) tuya_report_install(Pointer<TuyaCloud> c) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_report_install(c, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>) c_tuya_report_state = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>)>('tuya_report_state');

/// the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
int tuya_report_state(Pointer<TuyaCloud> c, String? product_id) {
  final _product_id = _cstr(product_id);
  try {
    final r = c_tuya_report_state(c, _product_id);
    return r;
  } finally {
    _free(_product_id);
  }
}

final int Function(Pointer<TuyaCloud>, int) c_tuya_report_answer = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Int32), int Function(Pointer<TuyaCloud>, int)>('tuya_report_answer');

/// record the user's answer (1 yes, 0 no) for the report last made
int tuya_report_answer(Pointer<TuyaCloud> c, int yes) {
  final r = c_tuya_report_answer(c, yes);
  return r;
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>) c_tuya_report_send = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>)>('tuya_report_send');

/// send the kept report of a product after a yes
int tuya_report_send(Pointer<TuyaCloud> c, String? product_id) {
  final _product_id = _cstr(product_id);
  try {
    final r = c_tuya_report_send(c, _product_id);
    return r;
  } finally {
    _free(_product_id);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Uint8>) c_tuya_report_set_url = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Uint8>), int Function(Pointer<TuyaCloud>, Pointer<Uint8>)>('tuya_report_set_url');

/// the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
int tuya_report_set_url(Pointer<TuyaCloud> c, String? url) {
  final _url = _cstr(url);
  try {
    final r = c_tuya_report_set_url(c, _url);
    return r;
  } finally {
    _free(_url);
  }
}

final int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>) c_tuya_report_url = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>), int Function(Pointer<TuyaCloud>, Pointer<Pointer<Uint8>>)>('tuya_report_url');

/// the address reports go to, into *out (empty when there is none)
(int value, String? out) tuya_report_url(Pointer<TuyaCloud> c) {
  final _out = _alloc<Pointer<Uint8>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_report_url(c, _out);
    return (r, _str(_out.value));
  } finally {
    _free(_out);
  }
}
