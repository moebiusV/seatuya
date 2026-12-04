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
                : 'libseatuya.so.0'));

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

// a string the caller frees: copied, then freed
String? _take(Pointer<Uint8> p) {
  if (p == nullptr) return null;
  final s = _str(p);
  c_tuya_free_string(p);
  return s;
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

/// tuya_conf_t, a handle
final class TuyaConf extends Opaque {}

const int TUYA_DEFAULT_PORT = 6668;

const int TUYA_RECOMMENDED_BUFSIZE = 1024;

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

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Lifecycle ----

final Pointer<TuyaDevice> Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_create = seatuyaLib.lookupFunction<Pointer<TuyaDevice> Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>), Pointer<TuyaDevice> Function(Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_create');

/// a handle for a device, connected and its session negotiated
@Deprecated('use tuya_open')
Pointer<TuyaDevice> tuya_create(String? device_id, String? address, String? local_key, String? version) {
  final _device_id = _cstr(device_id);
  final _address = _cstr(address);
  final _local_key = _cstr(local_key);
  final _version = _cstr(version);
  try {
    final r = c_tuya_create(_device_id, _address, _local_key, _version);
    return r;
  } finally {
    _free(_device_id);
    _free(_address);
    _free(_local_key);
    _free(_version);
  }
}

final Pointer<TuyaDevice> Function(Pointer<Uint8>) c_tuya_alloc = seatuyaLib.lookupFunction<Pointer<TuyaDevice> Function(Pointer<Uint8>), Pointer<TuyaDevice> Function(Pointer<Uint8>)>('tuya_alloc');

/// a handle for a device that speaks VERSION, not connected
@Deprecated('use tuya_new')
Pointer<TuyaDevice> tuya_alloc(String? version) {
  final _version = _cstr(version);
  try {
    final r = c_tuya_alloc(_version);
    return r;
  } finally {
    _free(_version);
  }
}

final void Function(Pointer<TuyaDevice>) c_tuya_destroy = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_destroy');

/// disconnect and free the handle
@Deprecated('use tuya_free')
void tuya_destroy(Pointer<TuyaDevice> dev) {
  c_tuya_destroy(dev);
}

// ---- Credentials ----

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

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_get_device_id = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_get_device_id');

/// the device id set
@Deprecated('use tuya_device_id')
String? tuya_get_device_id(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_device_id(dev);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_get_local_key = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_get_local_key');

/// the local key set
@Deprecated('use tuya_local_key')
String? tuya_get_local_key(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_local_key(dev);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_get_ip = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_get_ip');

/// the address connected to
@Deprecated('use tuya_host')
String? tuya_get_ip(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_ip(dev);
  return _str(r);
}

// ---- Connection ----

final bool Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_connect = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>, Pointer<Uint8>), bool Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_connect');

/// connect to the device at HOSTNAME, port 6668
@Deprecated('use tuya_connect_port')
bool tuya_connect(Pointer<TuyaDevice> dev, String? hostname) {
  final _hostname = _cstr(hostname);
  try {
    final r = c_tuya_connect(dev, _hostname);
    return r;
  } finally {
    _free(_hostname);
  }
}

final void Function(Pointer<TuyaDevice>) c_tuya_disconnect = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_disconnect');

/// close the connection
void tuya_disconnect(Pointer<TuyaDevice> dev) {
  c_tuya_disconnect(dev);
}

final bool Function(Pointer<TuyaDevice>) c_tuya_is_connected = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_is_connected');

/// whether it is connected
@Deprecated('use tuya_fd, -1 when not connected')
bool tuya_is_connected(Pointer<TuyaDevice> dev) {
  final r = c_tuya_is_connected(dev);
  return r;
}

final bool Function(Pointer<TuyaDevice>) c_tuya_reconnect = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_reconnect');

/// connect again, and negotiate the session again in 3.4 and 3.5
@Deprecated('use tuya_reconnect_rc')
bool tuya_reconnect(Pointer<TuyaDevice> dev) {
  final r = c_tuya_reconnect(dev);
  return r;
}

final void Function(Pointer<TuyaDevice>, int) c_tuya_set_retry_limit = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>, Int32), void Function(Pointer<TuyaDevice>, int)>('tuya_set_retry_limit');

/// how many times a round trip retries
@Deprecated('use tuya_set_retry')
void tuya_set_retry_limit(Pointer<TuyaDevice> dev, int limit) {
  c_tuya_set_retry_limit(dev, limit);
}

final void Function(Pointer<TuyaDevice>, int) c_tuya_set_retry_delay = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>, Int32), void Function(Pointer<TuyaDevice>, int)>('tuya_set_retry_delay');

/// the milliseconds between retries
@Deprecated('use tuya_set_retry')
void tuya_set_retry_delay(Pointer<TuyaDevice> dev, int delay_ms) {
  c_tuya_set_retry_delay(dev, delay_ms);
}

final int Function(Pointer<TuyaDevice>) c_tuya_get_retry_limit = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_retry_limit');

/// how many times a round trip retries
@Deprecated('use tuya_retry_limit')
int tuya_get_retry_limit(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_retry_limit(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_get_retry_delay = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_retry_delay');

/// the milliseconds between retries
@Deprecated('use tuya_retry_delay')
int tuya_get_retry_delay(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_retry_delay(dev);
  return r;
}

// ---- Session negotiation (required for protocol 3.4+) ----

final bool Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_negotiate_session = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>, Pointer<Uint8>), bool Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_negotiate_session');

/// negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
@Deprecated('tuya_connect_port negotiates')
bool tuya_negotiate_session(Pointer<TuyaDevice> dev, String? local_key) {
  final _local_key = _cstr(local_key);
  try {
    final r = c_tuya_negotiate_session(dev, _local_key);
    return r;
  } finally {
    _free(_local_key);
  }
}

final bool Function(Pointer<TuyaDevice>, Pointer<Uint8>) c_tuya_negotiate_session_start = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>, Pointer<Uint8>), bool Function(Pointer<TuyaDevice>, Pointer<Uint8>)>('tuya_negotiate_session_start');

/// send the first message of the negotiation
@Deprecated('tuya_connect_port negotiates')
bool tuya_negotiate_session_start(Pointer<TuyaDevice> dev, String? local_key) {
  final _local_key = _cstr(local_key);
  try {
    final r = c_tuya_negotiate_session_start(dev, _local_key);
    return r;
  } finally {
    _free(_local_key);
  }
}

final bool Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>) c_tuya_negotiate_session_finalize = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Pointer<Uint8>), bool Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>)>('tuya_negotiate_session_finalize');

/// finish the negotiation with the device's answer
@Deprecated('tuya_connect_port negotiates')
bool tuya_negotiate_session_finalize(Pointer<TuyaDevice> dev, Uint8List? buf, String? local_key) {
  final _buf = _bytes(buf);
  final _local_key = _cstr(local_key);
  try {
    final r = c_tuya_negotiate_session_finalize(dev, _buf.$1, _buf.$2, _local_key);
    return r;
  } finally {
    _free(_buf.$1);
    _free(_local_key);
  }
}

// ---- State queries ----

final int Function(Pointer<TuyaDevice>) c_tuya_get_protocol = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_protocol');

/// the protocol version
@Deprecated('use tuya_protocol')
int tuya_get_protocol(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_protocol(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_get_session_state = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_session_state');

/// the state of the session
@Deprecated('use tuya_session')
int tuya_get_session_state(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_session_state(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_get_socket_state = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_socket_state');

/// the state of the connection
@Deprecated('use tuya_socket')
int tuya_get_socket_state(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_socket_state(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_get_last_error = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_get_last_error');

/// the last error of the connection, an errno value
@Deprecated('use tuya_errno')
int tuya_get_last_error(Pointer<TuyaDevice> dev) {
  final r = c_tuya_get_last_error(dev);
  return r;
}

final int Function(Pointer<TuyaDevice>) c_tuya_errno = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_errno');

/// the status code of the handle's last failing call, TUYA_OK when it succeeded
int tuya_errno(Pointer<TuyaDevice> dev) {
  final r = c_tuya_errno(dev);
  return r;
}

// ---- Async mode ----

final void Function(Pointer<TuyaDevice>, bool) c_tuya_set_async_mode = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>, Bool), void Function(Pointer<TuyaDevice>, bool)>('tuya_set_async_mode');

/// make receives return at once when nothing is waiting
@Deprecated('use tuya_set_nonblocking')
void tuya_set_async_mode(Pointer<TuyaDevice> dev, bool async) {
  c_tuya_set_async_mode(dev, async);
}

final bool Function(Pointer<TuyaDevice>) c_tuya_is_socket_readable = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_is_socket_readable');

/// whether something is waiting to be read
@Deprecated('use tuya_readable')
bool tuya_is_socket_readable(Pointer<TuyaDevice> dev) {
  final r = c_tuya_is_socket_readable(dev);
  return r;
}

final bool Function(Pointer<TuyaDevice>) c_tuya_is_socket_writable = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_is_socket_writable');

/// whether the connection can be written
@Deprecated('use tuya_writable')
bool tuya_is_socket_writable(Pointer<TuyaDevice> dev) {
  final r = c_tuya_is_socket_writable(dev);
  return r;
}

final bool Function(Pointer<TuyaDevice>) c_tuya_set_session_ready = seatuyaLib.lookupFunction<Bool Function(Pointer<TuyaDevice>), bool Function(Pointer<TuyaDevice>)>('tuya_set_session_ready');

/// mark the session ready (async use, 3.4 and 3.5)
@Deprecated('tuya_connect_port makes the session ready')
bool tuya_set_session_ready(Pointer<TuyaDevice> dev) {
  final r = c_tuya_set_session_ready(dev);
  return r;
}

// ---- Message building and decoding ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>, Pointer<Uint8>) c_tuya_build_message = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Pointer<Uint8>, Pointer<Uint8>), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>, Pointer<Uint8>)>('tuya_build_message');

/// a frame for CMD carrying PAYLOAD, into BUF
@Deprecated('use tuya_frame_build')
(int value, Uint8List buf) tuya_build_message(Pointer<TuyaDevice> dev, int cmd, String? payload, String? key) {
  final _buf = _alloc<Uint8>(1024);
  final _payload = _cstr(payload);
  final _key = _cstr(key);
  try {
    final r = c_tuya_build_message(dev, _buf, cmd, _payload, _key);
    return (r, Uint8List.fromList(_buf.asTypedList(r > 0 ? r : 0)));
  } finally {
    _free(_buf);
    _free(_payload);
    _free(_key);
  }
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>) c_tuya_decode_message = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Pointer<Uint8>), Pointer<Uint8> Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, Pointer<Uint8>)>('tuya_decode_message');

/// the payload of the frames in BUF
@Deprecated('use tuya_frame_decode')
String? tuya_decode_message(Pointer<TuyaDevice> dev, Uint8List? buf, String? key) {
  final _buf = _bytes(buf);
  final _key = _cstr(key);
  try {
    final r = c_tuya_decode_message(dev, _buf.$1, _buf.$2, _key);
    return _take(r);
  } finally {
    _free(_buf.$1);
    _free(_key);
  }
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int, Pointer<Uint8>, Pointer<Uint8>) c_tuya_generate_payload = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32, Pointer<Uint8>, Pointer<Uint8>), Pointer<Uint8> Function(Pointer<TuyaDevice>, int, Pointer<Uint8>, Pointer<Uint8>)>('tuya_generate_payload');

/// the JSON payload of CMD for a device
@Deprecated('use tuya_frame_build with a NULL payload')
String? tuya_generate_payload(Pointer<TuyaDevice> dev, int cmd, String? device_id, String? datapoints) {
  final _device_id = _cstr(device_id);
  final _datapoints = _cstr(datapoints);
  try {
    final r = c_tuya_generate_payload(dev, cmd, _device_id, _datapoints);
    return _take(r);
  } finally {
    _free(_device_id);
    _free(_datapoints);
  }
}

// ---- Raw send/receive ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_send = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_send');

/// send bytes as they are
@Deprecated('use tuya_send_raw')
int tuya_send(Pointer<TuyaDevice> dev, Uint8List? buf) {
  final _buf = _bytes(buf);
  try {
    final r = c_tuya_send(dev, _buf.$1, _buf.$2);
    return r;
  } finally {
    _free(_buf.$1);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, int) c_tuya_receive = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int, int)>('tuya_receive');

/// receive bytes as they come
@Deprecated('use tuya_recv_frame')
(int value, Uint8List buf) tuya_receive(Pointer<TuyaDevice> dev, int minsize, [int maxsize = 4096]) {
  final _buf_size = maxsize > 1 ? maxsize : 1;
  final _buf = _alloc<Uint8>(_buf_size);
  try {
    final r = c_tuya_receive(dev, _buf, _buf_size, minsize);
    return (r, Uint8List.fromList(_buf.asTypedList(r > 0 ? r : 0)));
  } finally {
    _free(_buf);
  }
}

// ---- High-level round-trip operations ----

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

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int, bool) c_tuya_set_value_bool = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32, Bool), Pointer<Uint8> Function(Pointer<TuyaDevice>, int, bool)>('tuya_set_value_bool');

/// set data point DP to a boolean
@Deprecated('use tuya_set_bool')
String? tuya_set_value_bool(Pointer<TuyaDevice> dev, int dp, bool value) {
  final r = c_tuya_set_value_bool(dev, dp, value);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int, int) c_tuya_set_value_int = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32, Int32), Pointer<Uint8> Function(Pointer<TuyaDevice>, int, int)>('tuya_set_value_int');

/// set data point DP to an integer
@Deprecated('use tuya_set_int')
String? tuya_set_value_int(Pointer<TuyaDevice> dev, int dp, int value) {
  final r = c_tuya_set_value_int(dev, dp, value);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int, Pointer<Uint8>) c_tuya_set_value_string = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32, Pointer<Uint8>), Pointer<Uint8> Function(Pointer<TuyaDevice>, int, Pointer<Uint8>)>('tuya_set_value_string');

/// set data point DP to a string
@Deprecated('use tuya_set_str')
String? tuya_set_value_string(Pointer<TuyaDevice> dev, int dp, String? value) {
  final _value = _cstr(value);
  try {
    final r = c_tuya_set_value_string(dev, dp, _value);
    return _take(r);
  } finally {
    _free(_value);
  }
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int, double) c_tuya_set_value_float = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32, Double), Pointer<Uint8> Function(Pointer<TuyaDevice>, int, double)>('tuya_set_value_float');

/// set data point DP to a number
@Deprecated('use tuya_set_double')
String? tuya_set_value_float(Pointer<TuyaDevice> dev, int dp, double value) {
  final r = c_tuya_set_value_float(dev, dp, value);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int) c_tuya_turn_on = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32), Pointer<Uint8> Function(Pointer<TuyaDevice>, int)>('tuya_turn_on');

/// set the switch data point to true
@Deprecated('use tuya_set_bool')
String? tuya_turn_on(Pointer<TuyaDevice> dev, int switch_dp) {
  final r = c_tuya_turn_on(dev, switch_dp);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int) c_tuya_turn_off = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32), Pointer<Uint8> Function(Pointer<TuyaDevice>, int)>('tuya_turn_off');

/// set the switch data point to false
@Deprecated('use tuya_set_bool')
String? tuya_turn_off(Pointer<TuyaDevice> dev, int switch_dp) {
  final r = c_tuya_turn_off(dev, switch_dp);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_status = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_status');

/// the device's data points
@Deprecated('use tuya_refresh and the tuya_dp_* accessors')
String? tuya_status(Pointer<TuyaDevice> dev) {
  final r = c_tuya_status(dev);
  return _take(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_heartbeat = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_heartbeat');

/// send a heartbeat
@Deprecated('use tuya_ping')
String? tuya_heartbeat(Pointer<TuyaDevice> dev) {
  final r = c_tuya_heartbeat(dev);
  return _take(r);
}

// ---- Memory management ----

final void Function(Pointer<Uint8>) c_tuya_free_string = seatuyaLib.lookupFunction<Void Function(Pointer<Uint8>), void Function(Pointer<Uint8>)>('tuya_free_string');

/// free a string the library returned to the caller
@Deprecated('only for v1\'s strings; the 0.2.0 calls\' strings are the handle\'s')
void tuya_free_string(Pointer<Uint8> str) {
  c_tuya_free_string(str);
}

// ---- Configuration files ----

final Pointer<TuyaConf> Function(Pointer<Uint8>) c_tuya_conf_load = seatuyaLib.lookupFunction<Pointer<TuyaConf> Function(Pointer<Uint8>), Pointer<TuyaConf> Function(Pointer<Uint8>)>('tuya_conf_load');

/// read seatuya.conf at PATH
Pointer<TuyaConf> tuya_conf_load(String? path) {
  final _path = _cstr(path);
  try {
    final r = c_tuya_conf_load(_path);
    return r;
  } finally {
    _free(_path);
  }
}

final Pointer<TuyaConf> Function(Pointer<Uint8>) c_tuya_conf_load_tinytuya = seatuyaLib.lookupFunction<Pointer<TuyaConf> Function(Pointer<Uint8>), Pointer<TuyaConf> Function(Pointer<Uint8>)>('tuya_conf_load_tinytuya');

/// read tinytuya.json at PATH
Pointer<TuyaConf> tuya_conf_load_tinytuya(String? path) {
  final _path = _cstr(path);
  try {
    final r = c_tuya_conf_load_tinytuya(_path);
    return r;
  } finally {
    _free(_path);
  }
}

final Pointer<Uint8> Function(Pointer<TuyaConf>) c_tuya_conf_error = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaConf>), Pointer<Uint8> Function(Pointer<TuyaConf>)>('tuya_conf_error');

/// why the file was not read, or NULL
String? tuya_conf_error(Pointer<TuyaConf> conf) {
  final r = c_tuya_conf_error(conf);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>) c_tuya_conf_get = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>), Pointer<Uint8> Function(Pointer<TuyaConf>, Pointer<Uint8>, Pointer<Uint8>)>('tuya_conf_get');

/// the value of KEY in [TABLE]
String? tuya_conf_get(Pointer<TuyaConf> conf, String? table, String? key) {
  final _table = _cstr(table);
  final _key = _cstr(key);
  try {
    final r = c_tuya_conf_get(conf, _table, _key);
    return _str(r);
  } finally {
    _free(_table);
    _free(_key);
  }
}

final void Function(Pointer<TuyaConf>) c_tuya_conf_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaConf>), void Function(Pointer<TuyaConf>)>('tuya_conf_free');

/// free the handle
void tuya_conf_free(Pointer<TuyaConf> conf) {
  c_tuya_conf_free(conf);
}

// ---- Constants ----

// ---- The 0.2.0 interface: rules ----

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

final Pointer<Uint8> Function(int) c_tuya_protocol_name = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Int32), Pointer<Uint8> Function(int)>('tuya_protocol_name');

/// the name of a protocol version, "3.3"
String? tuya_protocol_name(int p) {
  final r = c_tuya_protocol_name(p);
  return _str(r);
}

// ---- Handles ----

final int Function(Pointer<Pointer<TuyaDevice>>, int) c_tuya_new = seatuyaLib.lookupFunction<Int32 Function(Pointer<Pointer<TuyaDevice>>, Int32), int Function(Pointer<Pointer<TuyaDevice>>, int)>('tuya_new');

/// a new handle, not connected, into *out
(int value, Pointer<TuyaDevice> out) tuya_new(int proto) {
  final _out = _alloc<Pointer<TuyaDevice>>(sizeOf<Pointer<Void>>());
  try {
    final r = c_tuya_new(_out, proto);
    return (r, _out.value);
  } finally {
    _free(_out);
  }
}

final int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, int) c_tuya_open = seatuyaLib.lookupFunction<Int32 Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, Int32), int Function(Pointer<Pointer<TuyaDevice>>, Pointer<Uint8>, Pointer<Uint8>, Pointer<Uint8>, int)>('tuya_open');

/// a new handle into *out, its credentials set, connected and negotiated
(int value, Pointer<TuyaDevice> out) tuya_open(String? device_id, String? host, String? local_key, int proto) {
  final _out = _alloc<Pointer<TuyaDevice>>(sizeOf<Pointer<Void>>());
  final _device_id = _cstr(device_id);
  final _host = _cstr(host);
  final _local_key = _cstr(local_key);
  try {
    final r = c_tuya_open(_out, _device_id, _host, _local_key, proto);
    return (r, _out.value);
  } finally {
    _free(_out);
    _free(_device_id);
    _free(_host);
    _free(_local_key);
  }
}

final void Function(Pointer<TuyaDevice>) c_tuya_free = seatuyaLib.lookupFunction<Void Function(Pointer<TuyaDevice>), void Function(Pointer<TuyaDevice>)>('tuya_free');

/// disconnect and free a handle
void tuya_free(Pointer<TuyaDevice> dev) {
  c_tuya_free(dev);
}

final int Function(Pointer<TuyaDevice>, int) c_tuya_set_protocol = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Int32), int Function(Pointer<TuyaDevice>, int)>('tuya_set_protocol');

/// change the protocol of a handle that is not connected
int tuya_set_protocol(Pointer<TuyaDevice> dev, int proto) {
  final r = c_tuya_set_protocol(dev, proto);
  return r;
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_device_id = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_device_id');

/// the device id
String? tuya_device_id(Pointer<TuyaDevice> dev) {
  final r = c_tuya_device_id(dev);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_local_key = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_local_key');

/// the local key
String? tuya_local_key(Pointer<TuyaDevice> dev) {
  final r = c_tuya_local_key(dev);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_host = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_host');

/// the host it connects to
String? tuya_host(Pointer<TuyaDevice> dev) {
  final r = c_tuya_host(dev);
  return _str(r);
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

// ---- Connection ----

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_connect_port = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_connect_port');

/// connect to a host and port and negotiate the session
int tuya_connect_port(Pointer<TuyaDevice> dev, String? host, int port) {
  final _host = _cstr(host);
  try {
    final r = c_tuya_connect_port(dev, _host, port);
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

final int Function(Pointer<TuyaDevice>) c_tuya_reconnect_rc = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>), int Function(Pointer<TuyaDevice>)>('tuya_reconnect_rc');

/// reconnect to the same host, with a status code
int tuya_reconnect_rc(Pointer<TuyaDevice> dev) {
  final r = c_tuya_reconnect_rc(dev);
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

// ---- Poll set (device22) ----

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

final Pointer<Uint8> Function(Pointer<TuyaDevice>, int) c_tuya_dp_str_at = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>, Int32), Pointer<Uint8> Function(Pointer<TuyaDevice>, int)>('tuya_dp_str_at');

/// the value at position i as text
String? tuya_dp_str_at(Pointer<TuyaDevice> dev, int i) {
  final r = c_tuya_dp_str_at(dev, i);
  return _str(r);
}

final Pointer<Uint8> Function(Pointer<TuyaDevice>) c_tuya_status_json = seatuyaLib.lookupFunction<Pointer<Uint8> Function(Pointer<TuyaDevice>), Pointer<Uint8> Function(Pointer<TuyaDevice>)>('tuya_status_json');

/// the data points as the device sent them, JSON
String? tuya_status_json(Pointer<TuyaDevice> dev) {
  final r = c_tuya_status_json(dev);
  return _str(r);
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

final int Function(Pointer<TuyaDevice>, int, double) c_tuya_write_double = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Double), int Function(Pointer<TuyaDevice>, int, double)>('tuya_write_double');

/// add a number with a fraction to the batch
int tuya_write_double(Pointer<TuyaDevice> dev, int dp, double value) {
  final r = c_tuya_write_double(dev, dp, value);
  return r;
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

final int Function(Pointer<TuyaDevice>, int, double) c_tuya_set_double = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Uint16, Double), int Function(Pointer<TuyaDevice>, int, double)>('tuya_set_double');

/// write one number with a fraction
int tuya_set_double(Pointer<TuyaDevice> dev, int dp, double value) {
  final r = c_tuya_set_double(dev, dp, value);
  return r;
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

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_send_raw = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_send_raw');

/// send bytes as they are
int tuya_send_raw(Pointer<TuyaDevice> dev, Uint8List? buf) {
  final _buf = _bytes(buf);
  try {
    final r = c_tuya_send_raw(dev, _buf.$1, _buf.$2);
    return r;
  } finally {
    _free(_buf.$1);
  }
}

final int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int) c_tuya_recv_raw = seatuyaLib.lookupFunction<Int32 Function(Pointer<TuyaDevice>, Pointer<Uint8>, Int32), int Function(Pointer<TuyaDevice>, Pointer<Uint8>, int)>('tuya_recv_raw');

/// receive what bytes there are
(int value, Uint8List buf) tuya_recv_raw(Pointer<TuyaDevice> dev, [int cap = 4096]) {
  final _buf_size = cap > 1 ? cap : 1;
  final _buf = _alloc<Uint8>(_buf_size);
  try {
    final r = c_tuya_recv_raw(dev, _buf, _buf_size);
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
