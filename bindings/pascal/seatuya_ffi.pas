{ seatuya_ffi.pas -- the raw layer of seatuya's Free Pascal binding: the
  unit seatuya_ffi.
  Made by tools/genapi from api/seatuya.api (make api): do not edit.
  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

  Every call of libseatuya (seatuya(3)), cdecl and external, with the C
  types as Pascal spells them: a string is PChar, a handle a pointer to
  an opaque record, an enum a cint with its members as constants.
  Nothing is converted or freed for you: the idiomatic layer is the unit
  seatuya.  Link with -lseatuya. }
unit seatuya_ffi;

{$mode objfpc}{$H+}
{$linklib seatuya}

interface

uses ctypes;

const
  TUYA_OK = 0;
  TUYA_ERR_INVAL = -1;
  TUYA_ERR_NOMEM = -2;
  TUYA_ERR_STATE = -3;
  TUYA_ERR_RESOLVE = -4;
  TUYA_ERR_CONNECT = -5;
  TUYA_ERR_TIMEOUT = -6;
  TUYA_ERR_IO = -7;
  TUYA_ERR_PROTOCOL = -8;
  TUYA_ERR_CRYPTO = -9;
  TUYA_ERR_SESSION = -10;
  TUYA_ERR_DEVICE = -11;
  TUYA_ERR_NOSPACE = -12;
  TUYA_ERR_AGAIN = -13;
  TUYA_ERR_ABSENT = -14;
  TUYA_CMD_UDP = 0;
  TUYA_CMD_AP_CONFIG = 1;
  TUYA_CMD_ACTIVE = 2;
  TUYA_CMD_BIND = 3;
  TUYA_CMD_RENAME_GW = 4;
  TUYA_CMD_RENAME_DEVICE = 5;
  TUYA_CMD_UNBIND = 6;
  TUYA_CMD_CONTROL = 7;
  TUYA_CMD_STATUS = 8;
  TUYA_CMD_HEART_BEAT = 9;
  TUYA_CMD_DP_QUERY = 10;
  TUYA_CMD_QUERY_WIFI = 11;
  TUYA_CMD_TOKEN_BIND = 12;
  TUYA_CMD_CONTROL_NEW = 13;
  TUYA_CMD_ENABLE_WIFI = 14;
  TUYA_CMD_DP_QUERY_NEW = 16;
  TUYA_CMD_SCENE_EXECUTE = 17;
  TUYA_CMD_UPDATEDPS = 18;
  TUYA_CMD_UDP_NEW = 19;
  TUYA_CMD_AP_CONFIG_NEW = 20;
  TUYA_CMD_GET_LOCAL_TIME = 28;
  TUYA_CMD_WEATHER_OPEN = 32;
  TUYA_CMD_WEATHER_DATA = 33;
  TUYA_CMD_STATE_UPLOAD_SYN = 34;
  TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
  TUYA_CMD_HEART_BEAT_STOP = 37;
  TUYA_CMD_STREAM_TRANS = 38;
  TUYA_CMD_GET_WIFI_STATUS = 43;
  TUYA_CMD_WIFI_CONNECT_TEST = 44;
  TUYA_CMD_GET_MAC = 45;
  TUYA_CMD_GET_IR_STATUS = 46;
  TUYA_CMD_IR_TX_RX_TEST = 47;
  TUYA_CMD_LAN_GW_ACTIVE = 240;
  TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
  TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
  TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
  TUYA_CMD_LAN_SCENE = 244;
  TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
  TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
  TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
  TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
  TUYA_CMD_LAN_REMOVE_GW = 249;
  TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
  TUYA_CMD_LAN_GW_UPDATE = 251;
  TUYA_CMD_LAN_SET_GW_CHANNEL = 252;
  TUYA_PROTO_V31 = 0;
  TUYA_PROTO_V33 = 1;
  TUYA_PROTO_V34 = 2;
  TUYA_PROTO_V35 = 3;
  TUYA_SESSION_INVALID = 0;
  TUYA_SESSION_STARTING = 1;
  TUYA_SESSION_FINALIZING = 2;
  TUYA_SESSION_ESTABLISHED = 3;
  TUYA_SOCK_NO_SUCH_HOST = 0;
  TUYA_SOCK_NO_SOCK_AVAIL = 1;
  TUYA_SOCK_FAILED = 2;
  TUYA_SOCK_DISCONNECTED = 3;
  TUYA_SOCK_CONNECTING = 4;
  TUYA_SOCK_CONNECTED = 5;
  TUYA_SOCK_READY = 6;
  TUYA_SOCK_RECEIVING = 7;
  TUYA_DEFAULT_PORT = 6668;
  TUYA_DEFAULT_RETRY_LIMIT = 5;
  TUYA_DEFAULT_RETRY_DELAY_MS = 100;
  TUYA_DEFAULT_TIMEOUT_MS = 1000;
  TUYA_VAL_NONE = 0;
  TUYA_VAL_BOOL = 1;
  TUYA_VAL_INT = 2;
  TUYA_VAL_STR = 3;
  TUYA_VAL_JSON = 4;
  TUYA_VAL_NUMBER = 5;
  TUYA_MAX_FRAME = 4096;

type
  { an opaque handle }
  tuya_device_t = record end;
  Ptuya_device_t = ^tuya_device_t;
  PPtuya_device_t = ^Ptuya_device_t;

  { told of each frame sent or received }
  tuya_trace_fn = procedure(ctx: Pointer; tx: cint; buf: PByte; len: cint); cdecl;

  { an opaque handle }
  tuya_conf_t = record end;
  Ptuya_conf_t = ^tuya_conf_t;
  PPtuya_conf_t = ^Ptuya_conf_t;

{ ---- Version ---- }

{ the library's version, "0.2.0" }
function tuya_version: PChar; cdecl; external name 'tuya_version';

{ the ABI generation, raised only when a symbol changes meaning or goes }
function tuya_abi_version: cint; cdecl; external name 'tuya_abi_version';

{ ---- Status codes ---- }

{ the words for a status code }
function tuya_errstr(err: cint): PChar; cdecl; external name 'tuya_errstr';

{ ---- Rules ---- }

{ ---- Tuya command types ---- }

{ ---- Protocol versions ---- }

{ ---- Session state ---- }

{ ---- Socket state ---- }

{ ---- Opaque device handle ---- }

{ ---- Constants ---- }

{ ---- Protocol names ---- }

{ a protocol version from its name, "3.1" to "3.5" }
function tuya_protocol_parse(s: PChar; out_: Pcint): cint; cdecl; external name 'tuya_protocol_parse';

{ the name of a protocol version, "3.3", into *out }
function tuya_protocol_name(p: cint; out_: PPChar): cint; cdecl; external name 'tuya_protocol_name';

{ ---- Handles ---- }

{ a new handle, not connected, into *out }
function tuya_new(out_: PPtuya_device_t; version: PChar): cint; cdecl; external name 'tuya_new';

{ a new handle into *out, its credentials set, connected and negotiated }
function tuya_open(out_: PPtuya_device_t; device_id: PChar; host: PChar; local_key: PChar; version: PChar): cint; cdecl; external name 'tuya_open';

{ disconnect and free a handle }
procedure tuya_free(dev: Ptuya_device_t); cdecl; external name 'tuya_free';

{ change the protocol of a handle that is not connected }
function tuya_set_protocol(dev: Ptuya_device_t; version: PChar): cint; cdecl; external name 'tuya_set_protocol';

{ set a handle's protocol and device22 from what is known of the product }
function tuya_overlay_apply(dev: Ptuya_device_t; product_id: PChar; config_stem: PChar): cint; cdecl; external name 'tuya_overlay_apply';

{ set the device id and local key }
function tuya_set_credentials(dev: Ptuya_device_t; device_id: PChar; local_key: PChar): cint; cdecl; external name 'tuya_set_credentials';

{ the device id, into *out }
function tuya_device_id(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_device_id';

{ the local key, into *out }
function tuya_local_key(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_local_key';

{ the host it connects to, into *out }
function tuya_host(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_host';

{ the protocol version }
function tuya_protocol(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_protocol';

{ the state of the session }
function tuya_session(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_session';

{ the state of the socket }
function tuya_socket(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_socket';

{ the status code of the handle's last failing call, TUYA_OK when it succeeded }
function tuya_errno(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_errno';

{ ---- Connection ---- }

{ connect to a host and port and negotiate the session }
function tuya_connect(dev: Ptuya_device_t; host: PChar; port: cint): cint; cdecl; external name 'tuya_connect';

{ carry on a non-blocking connect }
function tuya_connect_resume(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_connect_resume';

{ close the connection }
procedure tuya_disconnect(dev: Ptuya_device_t); cdecl; external name 'tuya_disconnect';

{ reconnect to the same host, with a status code }
function tuya_reconnect(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_reconnect';

{ the socket, for an event loop; -1 when not connected }
function tuya_fd(dev: Ptuya_device_t): PtrInt; cdecl; external name 'tuya_fd';

{ ---- Timing and retry ---- }

{ the deadline of a round trip, in milliseconds }
function tuya_set_timeout(dev: Ptuya_device_t; ms: cint): cint; cdecl; external name 'tuya_set_timeout';

{ how often, and how far apart, a failed exchange is retried }
function tuya_set_retry(dev: Ptuya_device_t; limit: cint; delay_ms: cint): cint; cdecl; external name 'tuya_set_retry';

{ the deadline of a round trip, in milliseconds }
function tuya_timeout(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_timeout';

{ how often a failed exchange is retried }
function tuya_retry_limit(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_retry_limit';

{ the milliseconds between retries }
function tuya_retry_delay(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_retry_delay';

{ non-blocking mode on (1) or off (0) }
function tuya_set_nonblocking(dev: Ptuya_device_t; enable: cint): cint; cdecl; external name 'tuya_set_nonblocking';

{ ---- device22 ---- }

{ the data points a device22 status query asks for }
function tuya_set_poll_dps(dev: Ptuya_device_t; dps: PWord; n: cint): cint; cdecl; external name 'tuya_set_poll_dps';

{ poll the data points named (device22 mode), or stop with NULL }
procedure tuya_set_device22(dev: Ptuya_device_t; null_dps_json: PChar); cdecl; external name 'tuya_set_device22';

{ whether device22 mode is on }
function tuya_is_device22(dev: Ptuya_device_t): Boolean; cdecl; external name 'tuya_is_device22';

{ ---- Data points ---- }

{ ask the device for its data points and keep them on the handle }
function tuya_refresh(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_refresh';

{ a heartbeat: whether the device answers }
function tuya_ping(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_ping';

{ how many data points the handle holds }
function tuya_dp_count(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_dp_count';

{ the position of data point dp, or -1 }
function tuya_dp_index(dev: Ptuya_device_t; dp: UInt16): cint; cdecl; external name 'tuya_dp_index';

{ the id of the data point at position i }
function tuya_dp_id_at(dev: Ptuya_device_t; i: cint): UInt16; cdecl; external name 'tuya_dp_id_at';

{ the kind of the value at position i, enum tuya_value_type }
function tuya_dp_type_at(dev: Ptuya_device_t; i: cint): cint; cdecl; external name 'tuya_dp_type_at';

{ the value at position i, a bool or int }
function tuya_dp_int_at(dev: Ptuya_device_t; i: cint): cint; cdecl; external name 'tuya_dp_int_at';

{ the value at position i as text, into *out }
function tuya_dp_str_at(dev: Ptuya_device_t; i: cint; out_: PPChar): cint; cdecl; external name 'tuya_dp_str_at';

{ the data points as the device sent them, JSON, into *out }
function tuya_status_json(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_status_json';

{ ---- Writing data points ---- }

{ open a batch of writes }
function tuya_write_begin(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_write_begin';

{ add a bool (0 or 1) to the batch }
function tuya_write_bool(dev: Ptuya_device_t; dp: UInt16; value: cint): cint; cdecl; external name 'tuya_write_bool';

{ add an integer to the batch }
function tuya_write_int(dev: Ptuya_device_t; dp: UInt16; value: cint): cint; cdecl; external name 'tuya_write_int';

{ add a string to the batch }
function tuya_write_str(dev: Ptuya_device_t; dp: UInt16; value: PChar): cint; cdecl; external name 'tuya_write_str';

{ add a number, given as text, to the batch }
function tuya_write_number(dev: Ptuya_device_t; dp: UInt16; text: PChar): cint; cdecl; external name 'tuya_write_number';

{ send the batch in one frame and keep the answer }
function tuya_write_commit(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_write_commit';

{ drop the batch }
procedure tuya_write_abort(dev: Ptuya_device_t); cdecl; external name 'tuya_write_abort';

{ write one bool (0 or 1) }
function tuya_set_bool(dev: Ptuya_device_t; dp: UInt16; value: cint): cint; cdecl; external name 'tuya_set_bool';

{ write one integer }
function tuya_set_int(dev: Ptuya_device_t; dp: UInt16; value: cint): cint; cdecl; external name 'tuya_set_int';

{ write one string }
function tuya_set_str(dev: Ptuya_device_t; dp: UInt16; value: PChar): cint; cdecl; external name 'tuya_set_str';

{ write one number, given as text }
function tuya_set_number(dev: Ptuya_device_t; dp: UInt16; text: PChar): cint; cdecl; external name 'tuya_set_number';

{ ---- Raw frames ---- }

{ an encrypted frame for a command, into the caller's buffer }
function tuya_frame_build(dev: Ptuya_device_t; cmd: cint; payload: PChar; out_: PByte; cap: cint): cint; cdecl; external name 'tuya_frame_build';

{ decrypt a received frame and keep its data points }
function tuya_frame_decode(dev: Ptuya_device_t; in_: PByte; len: cint): cint; cdecl; external name 'tuya_frame_decode';

{ send bytes as they are }
function tuya_send(dev: Ptuya_device_t; buf: PByte; len: cint): cint; cdecl; external name 'tuya_send';

{ receive what bytes there are }
function tuya_recv(dev: Ptuya_device_t; buf: PByte; cap: cint): cint; cdecl; external name 'tuya_recv';

{ receive one whole frame }
function tuya_recv_frame(dev: Ptuya_device_t; buf: PByte; cap: cint; minsize: cint): cint; cdecl; external name 'tuya_recv_frame';

{ 1 when a receive would not wait }
function tuya_readable(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_readable';

{ 1 when a send would not wait }
function tuya_writable(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_writable';

{ a function told of every frame, for debugging }
procedure tuya_set_trace(dev: Ptuya_device_t; cb: tuya_trace_fn; ctx: Pointer); cdecl; external name 'tuya_set_trace';

{ ---- The handshake, step by step ---- }

{ connect to a host and port without the handshake }
function tuya_connect_tcp(dev: Ptuya_device_t; host: PChar; port: cint): cint; cdecl; external name 'tuya_connect_tcp';

{ send the handshake's opening frame }
function tuya_session_begin(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_session_begin';

{ check the device's answer and send the closing frame }
function tuya_session_end(dev: Ptuya_device_t; in_: PByte; len: cint): cint; cdecl; external name 'tuya_session_end';

{ ---- Configuration files ---- }

{ read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out }
function tuya_conf_load(path: PChar; out_: PPtuya_conf_t): cint; cdecl; external name 'tuya_conf_load';

{ read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out }
function tuya_conf_load_tinytuya(path: PChar; out_: PPtuya_conf_t): cint; cdecl; external name 'tuya_conf_load_tinytuya';

{ why the file was not read: the code, and the words into *out }
function tuya_conf_error(conf: Ptuya_conf_t; out_: PPChar): cint; cdecl; external name 'tuya_conf_error';

{ the value of KEY in [TABLE], into *out }
function tuya_conf_get(conf: Ptuya_conf_t; table: PChar; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_conf_get';

{ free the handle }
procedure tuya_conf_free(conf: Ptuya_conf_t); cdecl; external name 'tuya_conf_free';

{ ---- Models and entities ---- }

{ how many models there are }
function tuya_model_count: cint; cdecl; external name 'tuya_model_count';

{ the stem of the Ith model (0 up, in the order of the stems), into *out }
function tuya_model_at(i: cint; out_: PPChar): cint; cdecl; external name 'tuya_model_at';

{ the stem of the Ith model that lists the product id (run-time models first), into *out }
function tuya_model_for_product(product_id: PChar; i: cint; out_: PPChar): cint; cdecl; external name 'tuya_model_for_product';

{ a fact about the model of STEM, into *out }
function tuya_model_info(stem: PChar; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_model_info';

{ load the models of a .device file, or of every one in a directory, over those held: how many }
function tuya_model_load(path: PChar): cint; cdecl; external name 'tuya_model_load';

{ what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out }
function tuya_model_error(out_: PPChar): cint; cdecl; external name 'tuya_model_error';

{ set a device's model, by stem or product id }
function tuya_set_model(dev: Ptuya_device_t; stem_or_product: PChar): cint; cdecl; external name 'tuya_set_model';

{ the stem of the model a product id would get on this device, into *out }
function tuya_match_model(dev: Ptuya_device_t; product_id: PChar; out_: PPChar): cint; cdecl; external name 'tuya_match_model';

{ the stem of a device's model, into *out }
function tuya_device_model(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_device_model';

{ how many entities a device's model has }
function tuya_entity_count(dev: Ptuya_device_t): cint; cdecl; external name 'tuya_entity_count';

{ the key of the Ith entity, into *out }
function tuya_entity_at(dev: Ptuya_device_t; i: cint; out_: PPChar): cint; cdecl; external name 'tuya_entity_at';

{ a fact about an entity, into *out }
function tuya_entity_info(dev: Ptuya_device_t; ent: PChar; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_entity_info';

{ how many properties an entity has }
function tuya_prop_count(dev: Ptuya_device_t; ent: PChar): cint; cdecl; external name 'tuya_prop_count';

{ the name of the Ith property of an entity, into *out }
function tuya_prop_at(dev: Ptuya_device_t; ent: PChar; i: cint; out_: PPChar): cint; cdecl; external name 'tuya_prop_at';

{ a fact about a property, into *out }
function tuya_prop_info(dev: Ptuya_device_t; ent: PChar; prop: PChar; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_prop_info';

{ the value of a property, into *out }
function tuya_get(dev: Ptuya_device_t; ent: PChar; prop: PChar; out_: PPChar): cint; cdecl; external name 'tuya_get';

{ set a property to a value, by the rules of the model }
function tuya_set(dev: Ptuya_device_t; ent: PChar; prop: PChar; value: PChar): cint; cdecl; external name 'tuya_set';

{ the ID=JSON lines tuya_set would write, into *out; writes nothing }
function tuya_set_preview(dev: Ptuya_device_t; ent: PChar; prop: PChar; value: PChar; out_: PPChar): cint; cdecl; external name 'tuya_set_preview';

{ why the last entity call failed, into *out }
function tuya_entity_error(dev: Ptuya_device_t; out_: PPChar): cint; cdecl; external name 'tuya_entity_error';

{ TUYA_OK when a property has a value now }
function tuya_prop_has_value(dev: Ptuya_device_t; ent: PChar; prop: PChar): cint; cdecl; external name 'tuya_prop_has_value';

{ a property's value as an int (0 when it has none) }
function tuya_prop_int(dev: Ptuya_device_t; ent: PChar; prop: PChar): cint; cdecl; external name 'tuya_prop_int';

{ a property's value as a double (0 when it has none) }
function tuya_prop_float(dev: Ptuya_device_t; ent: PChar; prop: PChar): Double; cdecl; external name 'tuya_prop_float';

{ a property's value as 0 or 1 (0 when it has none) }
function tuya_prop_bool(dev: Ptuya_device_t; ent: PChar; prop: PChar): cint; cdecl; external name 'tuya_prop_bool';

{ set a property to an int, by the rules of the model }
function tuya_prop_set_int(dev: Ptuya_device_t; ent: PChar; prop: PChar; value: cint): cint; cdecl; external name 'tuya_prop_set_int';

{ set a property to a double, by the rules of the model }
function tuya_prop_set_float(dev: Ptuya_device_t; ent: PChar; prop: PChar; value: Double): cint; cdecl; external name 'tuya_prop_set_float';

{ set a property to 0 or 1, by the rules of the model }
function tuya_prop_set_bool(dev: Ptuya_device_t; ent: PChar; prop: PChar; value: cint): cint; cdecl; external name 'tuya_prop_set_bool';

implementation

end.
