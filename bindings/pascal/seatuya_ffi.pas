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
  TUYA_REPORT_UNASKED = 0;
  TUYA_REPORT_DECLINED = 1;
  TUYA_REPORT_ACCEPTED = 2;
  TUYA_REPORT_SENT = 3;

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

  { an opaque handle }
  tuya_obj_t = record end;
  Ptuya_obj_t = ^tuya_obj_t;
  PPtuya_obj_t = ^Ptuya_obj_t;

  { an opaque handle }
  tuya_cloud_t = record end;
  Ptuya_cloud_t = ^tuya_cloud_t;
  PPtuya_cloud_t = ^Ptuya_cloud_t;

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

{ write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept }
function tuya_conf_set(path: PChar; table: PChar; key: PChar; value: PChar): cint; cdecl; external name 'tuya_conf_set';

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

{ ---- Device classes ---- }

{ an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) }
function tuya_obj_open(dev: Ptuya_device_t; out_: PPtuya_obj_t): cint; cdecl; external name 'tuya_obj_open';

{ free the handle }
procedure tuya_obj_free(o: Ptuya_obj_t); cdecl; external name 'tuya_obj_free';

{ obj role dp (seatuya_class(3)) }
function tuya_obj_role_dp(o: Ptuya_obj_t; role: PChar): cint; cdecl; external name 'tuya_obj_role_dp';

{ obj has role (seatuya_class(3)) }
function tuya_obj_has_role(o: Ptuya_obj_t; role: PChar): cint; cdecl; external name 'tuya_obj_has_role';

{ is (seatuya_class(3)) }
function tuya_is(o: Ptuya_obj_t; stem: PChar): cint; cdecl; external name 'tuya_is';

{ obj get num (seatuya_class(3)) }
function tuya_obj_get_num(o: Ptuya_obj_t; role: PChar): Double; cdecl; external name 'tuya_obj_get_num';

{ obj get bool (seatuya_class(3)) }
function tuya_obj_get_bool(o: Ptuya_obj_t; role: PChar): cint; cdecl; external name 'tuya_obj_get_bool';

{ switchable on (seatuya_class(3)) }
function tuya_switchable_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_switchable_on';

{ switchable off (seatuya_class(3)) }
function tuya_switchable_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_switchable_off';

{ switchable toggle (seatuya_class(3)) }
function tuya_switchable_toggle(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_switchable_toggle';

{ switchable is on (seatuya_class(3)) }
function tuya_switchable_is_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_switchable_is_on';

{ dimmable set percent (seatuya_class(3)) }
function tuya_dimmable_set_percent(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_dimmable_set_percent';

{ dimmable get percent (seatuya_class(3)) }
function tuya_dimmable_get_percent(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_dimmable_get_percent';

{ mode set (seatuya_class(3)) }
function tuya_mode_set(o: Ptuya_obj_t; role: PChar; mode: PChar): cint; cdecl; external name 'tuya_mode_set';

{ climate set temp (seatuya_class(3)) }
function tuya_climate_set_temp(o: Ptuya_obj_t; celsius: Double): cint; cdecl; external name 'tuya_climate_set_temp';

{ climate get temp (seatuya_class(3)) }
function tuya_climate_get_temp(o: Ptuya_obj_t): Double; cdecl; external name 'tuya_climate_get_temp';

{ climate set mode (seatuya_class(3)) }
function tuya_climate_set_mode(o: Ptuya_obj_t; mode: PChar): cint; cdecl; external name 'tuya_climate_set_mode';

{ climate set preset (seatuya_class(3)) }
function tuya_climate_set_preset(o: Ptuya_obj_t; preset: PChar): cint; cdecl; external name 'tuya_climate_set_preset';

{ bulb on (seatuya_class(3)) }
function tuya_bulb_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_bulb_on';

{ bulb off (seatuya_class(3)) }
function tuya_bulb_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_bulb_off';

{ bulb set brightness (seatuya_class(3)) }
function tuya_bulb_set_brightness(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_bulb_set_brightness';

{ bulb set color temp (seatuya_class(3)) }
function tuya_bulb_set_color_temp(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_bulb_set_color_temp';

{ outlet on (seatuya_class(3)) }
function tuya_outlet_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_outlet_on';

{ outlet off (seatuya_class(3)) }
function tuya_outlet_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_outlet_off';

{ outlet power w (seatuya_class(3)) }
function tuya_outlet_power_w(o: Ptuya_obj_t): Double; cdecl; external name 'tuya_outlet_power_w';

{ outlet energy kwh (seatuya_class(3)) }
function tuya_outlet_energy_kwh(o: Ptuya_obj_t): Double; cdecl; external name 'tuya_outlet_energy_kwh';

{ cover open (seatuya_class(3)) }
function tuya_cover_open(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_cover_open';

{ cover close (seatuya_class(3)) }
function tuya_cover_close(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_cover_close';

{ cover stop (seatuya_class(3)) }
function tuya_cover_stop(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_cover_stop';

{ cover set position (seatuya_class(3)) }
function tuya_cover_set_position(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_cover_set_position';

{ cover get position (seatuya_class(3)) }
function tuya_cover_get_position(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_cover_get_position';

{ fan on (seatuya_class(3)) }
function tuya_fan_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_fan_on';

{ fan off (seatuya_class(3)) }
function tuya_fan_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_fan_off';

{ fan set speed (seatuya_class(3)) }
function tuya_fan_set_speed(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_fan_set_speed';

{ fan set preset (seatuya_class(3)) }
function tuya_fan_set_preset(o: Ptuya_obj_t; preset: PChar): cint; cdecl; external name 'tuya_fan_set_preset';

{ humidifier on (seatuya_class(3)) }
function tuya_humidifier_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_humidifier_on';

{ humidifier off (seatuya_class(3)) }
function tuya_humidifier_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_humidifier_off';

{ humidifier set target (seatuya_class(3)) }
function tuya_humidifier_set_target(o: Ptuya_obj_t; rh: cint): cint; cdecl; external name 'tuya_humidifier_set_target';

{ humidifier set mode (seatuya_class(3)) }
function tuya_humidifier_set_mode(o: Ptuya_obj_t; mode: PChar): cint; cdecl; external name 'tuya_humidifier_set_mode';

{ vacuum start (seatuya_class(3)) }
function tuya_vacuum_start(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_vacuum_start';

{ vacuum stop (seatuya_class(3)) }
function tuya_vacuum_stop(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_vacuum_stop';

{ vacuum return to base (seatuya_class(3)) }
function tuya_vacuum_return_to_base(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_vacuum_return_to_base';

{ lock unlock (seatuya_class(3)) }
function tuya_lock_unlock(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_lock_unlock';

{ lock is locked (seatuya_class(3)) }
function tuya_lock_is_locked(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_lock_is_locked';

{ water heater on (seatuya_class(3)) }
function tuya_water_heater_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_water_heater_on';

{ water heater off (seatuya_class(3)) }
function tuya_water_heater_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_water_heater_off';

{ water heater set temp (seatuya_class(3)) }
function tuya_water_heater_set_temp(o: Ptuya_obj_t; celsius: Double): cint; cdecl; external name 'tuya_water_heater_set_temp';

{ water heater get temp (seatuya_class(3)) }
function tuya_water_heater_get_temp(o: Ptuya_obj_t): Double; cdecl; external name 'tuya_water_heater_get_temp';

{ valve open (seatuya_class(3)) }
function tuya_valve_open(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_valve_open';

{ valve close (seatuya_class(3)) }
function tuya_valve_close(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_valve_close';

{ siren on (seatuya_class(3)) }
function tuya_siren_on(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_siren_on';

{ siren off (seatuya_class(3)) }
function tuya_siren_off(o: Ptuya_obj_t): cint; cdecl; external name 'tuya_siren_off';

{ siren set volume (seatuya_class(3)) }
function tuya_siren_set_volume(o: Ptuya_obj_t; pct: cint): cint; cdecl; external name 'tuya_siren_set_volume';

{ siren set tone (seatuya_class(3)) }
function tuya_siren_set_tone(o: Ptuya_obj_t; tone: PChar): cint; cdecl; external name 'tuya_siren_set_tone';

{ ---- The Tuya cloud ---- }

{ a client of the Tuya cloud's OpenAPI, a handle into *out }
function tuya_cloud_new(region: PChar; key: PChar; secret: PChar; out_: PPtuya_cloud_t): cint; cdecl; external name 'tuya_cloud_new';

{ free the handle }
procedure tuya_cloud_free(c: Ptuya_cloud_t); cdecl; external name 'tuya_cloud_free';

{ use the HTTPS transport of libseatuya_cloud }
function tuya_cloud_use_https(c: Ptuya_cloud_t): cint; cdecl; external name 'tuya_cloud_use_https';

{ a signed call of the OpenAPI, the result as JSON into *out }
function tuya_cloud_call(c: Ptuya_cloud_t; method: PChar; path: PChar; body: PChar; out_: PPChar): cint; cdecl; external name 'tuya_cloud_call';

{ a fact of a device (local_key, name, ...) into *out }
function tuya_cloud_device_info(c: Ptuya_cloud_t; device_id: PChar; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_cloud_device_info';

{ the devices of the account of a device: how many, or a negative code }
function tuya_cloud_devices(c: Ptuya_cloud_t; device_id: PChar): cint; cdecl; external name 'tuya_cloud_devices';

{ a fact of the I-th device listed by tuya_cloud_devices into *out }
function tuya_cloud_device_at(c: Ptuya_cloud_t; i: cint; key: PChar; out_: PPChar): cint; cdecl; external name 'tuya_cloud_device_at';

{ a device's thing model, as JSON text into *out }
function tuya_cloud_thing_model(c: Ptuya_cloud_t; device_id: PChar; out_: PPChar): cint; cdecl; external name 'tuya_cloud_thing_model';

{ a thing model to the text of a .device file into *out }
function tuya_thing2dev(c: Ptuya_cloud_t; model_json: PChar; product_id: PChar; product_name: PChar; out_: PPChar): cint; cdecl; external name 'tuya_thing2dev';

{ why the last call failed: the code, and the words into *out }
function tuya_cloud_error(c: Ptuya_cloud_t; out_: PPChar): cint; cdecl; external name 'tuya_cloud_error';

{ make the report of a device product, the text of its .device into *out }
function tuya_report_make(c: Ptuya_cloud_t; device_id: PChar; out_: PPChar): cint; cdecl; external name 'tuya_report_make';

{ write the report made where tuya_model_load finds it, the path into *out }
function tuya_report_install(c: Ptuya_cloud_t; out_: PPChar): cint; cdecl; external name 'tuya_report_install';

{ the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code }
function tuya_report_state(c: Ptuya_cloud_t; product_id: PChar): cint; cdecl; external name 'tuya_report_state';

{ record the user's answer (1 yes, 0 no) for the report last made }
function tuya_report_answer(c: Ptuya_cloud_t; yes: cint): cint; cdecl; external name 'tuya_report_answer';

{ send the kept report of a product after a yes }
function tuya_report_send(c: Ptuya_cloud_t; product_id: PChar): cint; cdecl; external name 'tuya_report_send';

{ the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) }
function tuya_report_set_url(c: Ptuya_cloud_t; url: PChar): cint; cdecl; external name 'tuya_report_set_url';

{ the address reports go to, into *out (empty when there is none) }
function tuya_report_url(c: Ptuya_cloud_t; out_: PPChar): cint; cdecl; external name 'tuya_report_url';

implementation

end.
