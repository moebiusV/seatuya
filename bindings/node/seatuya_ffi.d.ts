// seatuya_ffi.d.ts -- TypeScript declarations of seatuya_ffi.js.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

/// <reference types="node" />

/** a handle the library gave (a device, a configuration): opaque */
export type Pointer = { readonly __seatuyaPointer: unique symbol };

/** koffi, the library and the bare C functions */
export const koffi: any;
export const lib: any;
export const c: Record<string, (...args: any[]) => any>;
export const CALLBACKS: Map<string, unknown>;

// enum tuya_err
export const TUYA_OK: 0;
export const TUYA_ERR_INVAL: -1;
export const TUYA_ERR_NOMEM: -2;
export const TUYA_ERR_STATE: -3;
export const TUYA_ERR_RESOLVE: -4;
export const TUYA_ERR_CONNECT: -5;
export const TUYA_ERR_TIMEOUT: -6;
export const TUYA_ERR_IO: -7;
export const TUYA_ERR_PROTOCOL: -8;
export const TUYA_ERR_CRYPTO: -9;
export const TUYA_ERR_SESSION: -10;
export const TUYA_ERR_DEVICE: -11;
export const TUYA_ERR_NOSPACE: -12;
export const TUYA_ERR_AGAIN: -13;
export const TUYA_ERR_ABSENT: -14;
export const Err: Readonly<{
  OK: 0;
  ERR_INVAL: -1;
  ERR_NOMEM: -2;
  ERR_STATE: -3;
  ERR_RESOLVE: -4;
  ERR_CONNECT: -5;
  ERR_TIMEOUT: -6;
  ERR_IO: -7;
  ERR_PROTOCOL: -8;
  ERR_CRYPTO: -9;
  ERR_SESSION: -10;
  ERR_DEVICE: -11;
  ERR_NOSPACE: -12;
  ERR_AGAIN: -13;
  ERR_ABSENT: -14;
}>;

// enum tuya_command
export const TUYA_CMD_UDP: 0;
export const TUYA_CMD_AP_CONFIG: 1;
export const TUYA_CMD_ACTIVE: 2;
export const TUYA_CMD_BIND: 3;
export const TUYA_CMD_RENAME_GW: 4;
export const TUYA_CMD_RENAME_DEVICE: 5;
export const TUYA_CMD_UNBIND: 6;
export const TUYA_CMD_CONTROL: 7;
export const TUYA_CMD_STATUS: 8;
export const TUYA_CMD_HEART_BEAT: 9;
export const TUYA_CMD_DP_QUERY: 10;
export const TUYA_CMD_QUERY_WIFI: 11;
export const TUYA_CMD_TOKEN_BIND: 12;
export const TUYA_CMD_CONTROL_NEW: 13;
export const TUYA_CMD_ENABLE_WIFI: 14;
export const TUYA_CMD_DP_QUERY_NEW: 16;
export const TUYA_CMD_SCENE_EXECUTE: 17;
export const TUYA_CMD_UPDATEDPS: 18;
export const TUYA_CMD_UDP_NEW: 19;
export const TUYA_CMD_AP_CONFIG_NEW: 20;
export const TUYA_CMD_GET_LOCAL_TIME: 28;
export const TUYA_CMD_WEATHER_OPEN: 32;
export const TUYA_CMD_WEATHER_DATA: 33;
export const TUYA_CMD_STATE_UPLOAD_SYN: 34;
export const TUYA_CMD_STATE_UPLOAD_SYN_RECV: 35;
export const TUYA_CMD_HEART_BEAT_STOP: 37;
export const TUYA_CMD_STREAM_TRANS: 38;
export const TUYA_CMD_GET_WIFI_STATUS: 43;
export const TUYA_CMD_WIFI_CONNECT_TEST: 44;
export const TUYA_CMD_GET_MAC: 45;
export const TUYA_CMD_GET_IR_STATUS: 46;
export const TUYA_CMD_IR_TX_RX_TEST: 47;
export const TUYA_CMD_LAN_GW_ACTIVE: 240;
export const TUYA_CMD_LAN_SUB_DEV_REQUEST: 241;
export const TUYA_CMD_LAN_DELETE_SUB_DEV: 242;
export const TUYA_CMD_LAN_REPORT_SUB_DEV: 243;
export const TUYA_CMD_LAN_SCENE: 244;
export const TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG: 245;
export const TUYA_CMD_LAN_PUBLISH_APP_CONFIG: 246;
export const TUYA_CMD_LAN_EXPORT_APP_CONFIG: 247;
export const TUYA_CMD_LAN_PUBLISH_SCENE_PANEL: 248;
export const TUYA_CMD_LAN_REMOVE_GW: 249;
export const TUYA_CMD_LAN_CHECK_GW_UPDATE: 250;
export const TUYA_CMD_LAN_GW_UPDATE: 251;
export const TUYA_CMD_LAN_SET_GW_CHANNEL: 252;
export const Command: Readonly<{
  UDP: 0;
  AP_CONFIG: 1;
  ACTIVE: 2;
  BIND: 3;
  RENAME_GW: 4;
  RENAME_DEVICE: 5;
  UNBIND: 6;
  CONTROL: 7;
  STATUS: 8;
  HEART_BEAT: 9;
  DP_QUERY: 10;
  QUERY_WIFI: 11;
  TOKEN_BIND: 12;
  CONTROL_NEW: 13;
  ENABLE_WIFI: 14;
  DP_QUERY_NEW: 16;
  SCENE_EXECUTE: 17;
  UPDATEDPS: 18;
  UDP_NEW: 19;
  AP_CONFIG_NEW: 20;
  GET_LOCAL_TIME: 28;
  WEATHER_OPEN: 32;
  WEATHER_DATA: 33;
  STATE_UPLOAD_SYN: 34;
  STATE_UPLOAD_SYN_RECV: 35;
  HEART_BEAT_STOP: 37;
  STREAM_TRANS: 38;
  GET_WIFI_STATUS: 43;
  WIFI_CONNECT_TEST: 44;
  GET_MAC: 45;
  GET_IR_STATUS: 46;
  IR_TX_RX_TEST: 47;
  LAN_GW_ACTIVE: 240;
  LAN_SUB_DEV_REQUEST: 241;
  LAN_DELETE_SUB_DEV: 242;
  LAN_REPORT_SUB_DEV: 243;
  LAN_SCENE: 244;
  LAN_PUBLISH_CLOUD_CONFIG: 245;
  LAN_PUBLISH_APP_CONFIG: 246;
  LAN_EXPORT_APP_CONFIG: 247;
  LAN_PUBLISH_SCENE_PANEL: 248;
  LAN_REMOVE_GW: 249;
  LAN_CHECK_GW_UPDATE: 250;
  LAN_GW_UPDATE: 251;
  LAN_SET_GW_CHANNEL: 252;
}>;

// enum tuya_protocol
export const TUYA_PROTO_V31: 0;
export const TUYA_PROTO_V33: 1;
export const TUYA_PROTO_V34: 2;
export const TUYA_PROTO_V35: 3;
export const Protocol: Readonly<{
  V31: 0;
  V33: 1;
  V34: 2;
  V35: 3;
}>;

// enum tuya_session_state
export const TUYA_SESSION_INVALID: 0;
export const TUYA_SESSION_STARTING: 1;
export const TUYA_SESSION_FINALIZING: 2;
export const TUYA_SESSION_ESTABLISHED: 3;
export const SessionState: Readonly<{
  INVALID: 0;
  STARTING: 1;
  FINALIZING: 2;
  ESTABLISHED: 3;
}>;

// enum tuya_socket_state
export const TUYA_SOCK_NO_SUCH_HOST: 0;
export const TUYA_SOCK_NO_SOCK_AVAIL: 1;
export const TUYA_SOCK_FAILED: 2;
export const TUYA_SOCK_DISCONNECTED: 3;
export const TUYA_SOCK_CONNECTING: 4;
export const TUYA_SOCK_CONNECTED: 5;
export const TUYA_SOCK_READY: 6;
export const TUYA_SOCK_RECEIVING: 7;
export const SocketState: Readonly<{
  NO_SUCH_HOST: 0;
  NO_SOCK_AVAIL: 1;
  FAILED: 2;
  DISCONNECTED: 3;
  CONNECTING: 4;
  CONNECTED: 5;
  READY: 6;
  RECEIVING: 7;
}>;

export const TUYA_DEFAULT_PORT: number;

export const TUYA_DEFAULT_RETRY_LIMIT: number;

export const TUYA_DEFAULT_RETRY_DELAY_MS: number;

export const TUYA_DEFAULT_TIMEOUT_MS: number;

// enum tuya_value_type
export const TUYA_VAL_NONE: 0;
export const TUYA_VAL_BOOL: 1;
export const TUYA_VAL_INT: 2;
export const TUYA_VAL_STR: 3;
export const TUYA_VAL_JSON: 4;
export const TUYA_VAL_NUMBER: 5;
export const ValueType: Readonly<{
  NONE: 0;
  BOOL: 1;
  INT: 2;
  STR: 3;
  JSON: 4;
  NUMBER: 5;
}>;

export const TUYA_MAX_FRAME: number;

/** told of each frame sent or received */
export type TraceFn = (ctx: unknown, tx: number, buf: Buffer) => void;

// enum tuya_report_state
export const TUYA_REPORT_UNASKED: 0;
export const TUYA_REPORT_DECLINED: 1;
export const TUYA_REPORT_ACCEPTED: 2;
export const TUYA_REPORT_SENT: 3;
export const ReportState: Readonly<{
  UNASKED: 0;
  DECLINED: 1;
  ACCEPTED: 2;
  SENT: 3;
}>;

// ---- Version ----

/** the library's version, "0.2.0" */
export function tuya_version(): string | null;

/** the ABI generation, raised only when a symbol changes meaning or goes */
export function tuya_abi_version(): number;

// ---- Status codes ----

/** the words for a status code */
export function tuya_errstr(err: number): string | null;

// ---- Rules ----

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Constants ----

// ---- Protocol names ----

/** a protocol version from its name, "3.1" to "3.5" */
export function tuya_protocol_parse(s: string | null): [number, number];

/** the name of a protocol version, "3.3", into *out */
export function tuya_protocol_name(p: number): [number, string | null];

// ---- Handles ----

/** a new handle, not connected, into *out */
export function tuya_new(version: string | null): [number, Pointer | null];

/** a new handle into *out, its credentials set, connected and negotiated */
export function tuya_open(device_id: string | null, host: string | null, local_key: string | null, version: string | null): [number, Pointer | null];

/** disconnect and free a handle */
export function tuya_free(dev: Pointer | null): void;

/** change the protocol of a handle that is not connected */
export function tuya_set_protocol(dev: Pointer | null, version: string | null): number;

/** set a handle's protocol and device22 from what is known of the product */
export function tuya_overlay_apply(dev: Pointer | null, product_id: string | null, config_stem: string | null): number;

/** set the device id and local key */
export function tuya_set_credentials(dev: Pointer | null, device_id: string | null, local_key: string | null): number;

/** the device id, into *out */
export function tuya_device_id(dev: Pointer | null): [number, string | null];

/** the local key, into *out */
export function tuya_local_key(dev: Pointer | null): [number, string | null];

/** the host it connects to, into *out */
export function tuya_host(dev: Pointer | null): [number, string | null];

/** the protocol version */
export function tuya_protocol(dev: Pointer | null): number;

/** the state of the session */
export function tuya_session(dev: Pointer | null): number;

/** the state of the socket */
export function tuya_socket(dev: Pointer | null): number;

/** the status code of the handle's last failing call, TUYA_OK when it succeeded */
export function tuya_errno(dev: Pointer | null): number;

// ---- Connection ----

/** connect to a host and port and negotiate the session */
export function tuya_connect(dev: Pointer | null, host: string | null, port: number): number;

/** carry on a non-blocking connect */
export function tuya_connect_resume(dev: Pointer | null): number;

/** close the connection */
export function tuya_disconnect(dev: Pointer | null): void;

/** reconnect to the same host, with a status code */
export function tuya_reconnect(dev: Pointer | null): number;

/** the socket, for an event loop; -1 when not connected */
export function tuya_fd(dev: Pointer | null): number;

// ---- Timing and retry ----

/** the deadline of a round trip, in milliseconds */
export function tuya_set_timeout(dev: Pointer | null, ms: number): number;

/** how often, and how far apart, a failed exchange is retried */
export function tuya_set_retry(dev: Pointer | null, limit: number, delay_ms: number): number;

/** the deadline of a round trip, in milliseconds */
export function tuya_timeout(dev: Pointer | null): number;

/** how often a failed exchange is retried */
export function tuya_retry_limit(dev: Pointer | null): number;

/** the milliseconds between retries */
export function tuya_retry_delay(dev: Pointer | null): number;

/** non-blocking mode on (1) or off (0) */
export function tuya_set_nonblocking(dev: Pointer | null, enable: number): number;

// ---- device22 ----

/** the data points a device22 status query asks for */
export function tuya_set_poll_dps(dev: Pointer | null, dps: number[]): number;

/** poll the data points named (device22 mode), or stop with NULL */
export function tuya_set_device22(dev: Pointer | null, null_dps_json: string | null): void;

/** whether device22 mode is on */
export function tuya_is_device22(dev: Pointer | null): boolean;

// ---- Data points ----

/** ask the device for its data points and keep them on the handle */
export function tuya_refresh(dev: Pointer | null): number;

/** a heartbeat: whether the device answers */
export function tuya_ping(dev: Pointer | null): number;

/** how many data points the handle holds */
export function tuya_dp_count(dev: Pointer | null): number;

/** the position of data point dp, or -1 */
export function tuya_dp_index(dev: Pointer | null, dp: number): number;

/** the id of the data point at position i */
export function tuya_dp_id_at(dev: Pointer | null, i: number): number;

/** the kind of the value at position i, enum tuya_value_type */
export function tuya_dp_type_at(dev: Pointer | null, i: number): number;

/** the value at position i, a bool or int */
export function tuya_dp_int_at(dev: Pointer | null, i: number): number;

/** the value at position i as text, into *out */
export function tuya_dp_str_at(dev: Pointer | null, i: number): [number, string | null];

/** the data points as the device sent them, JSON, into *out */
export function tuya_status_json(dev: Pointer | null): [number, string | null];

// ---- Writing data points ----

/** open a batch of writes */
export function tuya_write_begin(dev: Pointer | null): number;

/** add a bool (0 or 1) to the batch */
export function tuya_write_bool(dev: Pointer | null, dp: number, value: number): number;

/** add an integer to the batch */
export function tuya_write_int(dev: Pointer | null, dp: number, value: number): number;

/** add a string to the batch */
export function tuya_write_str(dev: Pointer | null, dp: number, value: string | null): number;

/** add a number, given as text, to the batch */
export function tuya_write_number(dev: Pointer | null, dp: number, text: string | null): number;

/** send the batch in one frame and keep the answer */
export function tuya_write_commit(dev: Pointer | null): number;

/** drop the batch */
export function tuya_write_abort(dev: Pointer | null): void;

/** write one bool (0 or 1) */
export function tuya_set_bool(dev: Pointer | null, dp: number, value: number): number;

/** write one integer */
export function tuya_set_int(dev: Pointer | null, dp: number, value: number): number;

/** write one string */
export function tuya_set_str(dev: Pointer | null, dp: number, value: string | null): number;

/** write one number, given as text */
export function tuya_set_number(dev: Pointer | null, dp: number, text: string | null): number;

// ---- Raw frames ----

/** an encrypted frame for a command, into the caller's buffer */
export function tuya_frame_build(dev: Pointer | null, cmd: number, payload: string | null, cap?: number): [number, Buffer];

/** decrypt a received frame and keep its data points */
export function tuya_frame_decode(dev: Pointer | null, in_: Buffer | Uint8Array | string): number;

/** send bytes as they are */
export function tuya_send(dev: Pointer | null, buf: Buffer | Uint8Array | string): number;

/** receive what bytes there are */
export function tuya_recv(dev: Pointer | null, cap?: number): [number, Buffer];

/** receive one whole frame */
export function tuya_recv_frame(dev: Pointer | null, cap: number, minsize: number): [number, Buffer];

/** 1 when a receive would not wait */
export function tuya_readable(dev: Pointer | null): number;

/** 1 when a send would not wait */
export function tuya_writable(dev: Pointer | null): number;

/** a function told of every frame, for debugging */
export function tuya_set_trace(dev: Pointer | null, cb: TraceFn | null, ctx: unknown): void;

// ---- The handshake, step by step ----

/** connect to a host and port without the handshake */
export function tuya_connect_tcp(dev: Pointer | null, host: string | null, port: number): number;

/** send the handshake's opening frame */
export function tuya_session_begin(dev: Pointer | null): number;

/** check the device's answer and send the closing frame */
export function tuya_session_end(dev: Pointer | null, in_: Buffer | Uint8Array | string): number;

// ---- Configuration files ----

/** read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
export function tuya_conf_load(path: string | null): [number, Pointer | null];

/** read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
export function tuya_conf_load_tinytuya(path: string | null): [number, Pointer | null];

/** why the file was not read: the code, and the words into *out */
export function tuya_conf_error(conf: Pointer | null): [number, string | null];

/** the value of KEY in [TABLE], into *out */
export function tuya_conf_get(conf: Pointer | null, table: string | null, key: string | null): [number, string | null];

/** write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
export function tuya_conf_set(path: string | null, table: string | null, key: string | null, value: string | null): number;

/** free the handle */
export function tuya_conf_free(conf: Pointer | null): void;

// ---- Models and entities ----

/** how many models there are */
export function tuya_model_count(): number;

/** the stem of the Ith model (0 up, in the order of the stems), into *out */
export function tuya_model_at(i: number): [number, string | null];

/** the stem of the Ith model that lists the product id (run-time models first), into *out */
export function tuya_model_for_product(product_id: string | null, i: number): [number, string | null];

/** a fact about the model of STEM, into *out */
export function tuya_model_info(stem: string | null, key: string | null): [number, string | null];

/** load the models of a .device file, or of every one in a directory, over those held: how many */
export function tuya_model_load(path: string | null): number;

/** what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
export function tuya_model_error(): [number, string | null];

/** set a device's model, by stem or product id */
export function tuya_set_model(dev: Pointer | null, stem_or_product: string | null): number;

/** the stem of the model a product id would get on this device, into *out */
export function tuya_match_model(dev: Pointer | null, product_id: string | null): [number, string | null];

/** the stem of a device's model, into *out */
export function tuya_device_model(dev: Pointer | null): [number, string | null];

/** how many entities a device's model has */
export function tuya_entity_count(dev: Pointer | null): number;

/** the key of the Ith entity, into *out */
export function tuya_entity_at(dev: Pointer | null, i: number): [number, string | null];

/** a fact about an entity, into *out */
export function tuya_entity_info(dev: Pointer | null, ent: string | null, key: string | null): [number, string | null];

/** how many properties an entity has */
export function tuya_prop_count(dev: Pointer | null, ent: string | null): number;

/** the name of the Ith property of an entity, into *out */
export function tuya_prop_at(dev: Pointer | null, ent: string | null, i: number): [number, string | null];

/** a fact about a property, into *out */
export function tuya_prop_info(dev: Pointer | null, ent: string | null, prop: string | null, key: string | null): [number, string | null];

/** the value of a property, into *out */
export function tuya_get(dev: Pointer | null, ent: string | null, prop: string | null): [number, string | null];

/** set a property to a value, by the rules of the model */
export function tuya_set(dev: Pointer | null, ent: string | null, prop: string | null, value: string | null): number;

/** the ID=JSON lines tuya_set would write, into *out; writes nothing */
export function tuya_set_preview(dev: Pointer | null, ent: string | null, prop: string | null, value: string | null): [number, string | null];

/** why the last entity call failed, into *out */
export function tuya_entity_error(dev: Pointer | null): [number, string | null];

/** TUYA_OK when a property has a value now */
export function tuya_prop_has_value(dev: Pointer | null, ent: string | null, prop: string | null): number;

/** a property's value as an int (0 when it has none) */
export function tuya_prop_int(dev: Pointer | null, ent: string | null, prop: string | null): number;

/** a property's value as a double (0 when it has none) */
export function tuya_prop_float(dev: Pointer | null, ent: string | null, prop: string | null): number;

/** a property's value as 0 or 1 (0 when it has none) */
export function tuya_prop_bool(dev: Pointer | null, ent: string | null, prop: string | null): number;

/** set a property to an int, by the rules of the model */
export function tuya_prop_set_int(dev: Pointer | null, ent: string | null, prop: string | null, value: number): number;

/** set a property to a double, by the rules of the model */
export function tuya_prop_set_float(dev: Pointer | null, ent: string | null, prop: string | null, value: number): number;

/** set a property to 0 or 1, by the rules of the model */
export function tuya_prop_set_bool(dev: Pointer | null, ent: string | null, prop: string | null, value: number): number;

// ---- Device classes ----

/** an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
export function tuya_obj_open(dev: Pointer | null): [number, Pointer | null];

/** free the handle */
export function tuya_obj_free(o: Pointer | null): void;

/** obj role dp (seatuya_class(3)) */
export function tuya_obj_role_dp(o: Pointer | null, role: string | null): number;

/** obj has role (seatuya_class(3)) */
export function tuya_obj_has_role(o: Pointer | null, role: string | null): number;

/** is (seatuya_class(3)) */
export function tuya_is(o: Pointer | null, stem: string | null): number;

/** obj get num (seatuya_class(3)) */
export function tuya_obj_get_num(o: Pointer | null, role: string | null): number;

/** obj get bool (seatuya_class(3)) */
export function tuya_obj_get_bool(o: Pointer | null, role: string | null): number;

/** switchable on (seatuya_class(3)) */
export function tuya_switchable_on(o: Pointer | null): number;

/** switchable off (seatuya_class(3)) */
export function tuya_switchable_off(o: Pointer | null): number;

/** switchable toggle (seatuya_class(3)) */
export function tuya_switchable_toggle(o: Pointer | null): number;

/** switchable is on (seatuya_class(3)) */
export function tuya_switchable_is_on(o: Pointer | null): number;

/** dimmable set percent (seatuya_class(3)) */
export function tuya_dimmable_set_percent(o: Pointer | null, pct: number): number;

/** dimmable get percent (seatuya_class(3)) */
export function tuya_dimmable_get_percent(o: Pointer | null): number;

/** mode set (seatuya_class(3)) */
export function tuya_mode_set(o: Pointer | null, role: string | null, mode: string | null): number;

/** climate set temp (seatuya_class(3)) */
export function tuya_climate_set_temp(o: Pointer | null, celsius: number): number;

/** climate get temp (seatuya_class(3)) */
export function tuya_climate_get_temp(o: Pointer | null): number;

/** climate set mode (seatuya_class(3)) */
export function tuya_climate_set_mode(o: Pointer | null, mode: string | null): number;

/** climate set preset (seatuya_class(3)) */
export function tuya_climate_set_preset(o: Pointer | null, preset: string | null): number;

/** bulb on (seatuya_class(3)) */
export function tuya_bulb_on(o: Pointer | null): number;

/** bulb off (seatuya_class(3)) */
export function tuya_bulb_off(o: Pointer | null): number;

/** bulb set brightness (seatuya_class(3)) */
export function tuya_bulb_set_brightness(o: Pointer | null, pct: number): number;

/** bulb set color temp (seatuya_class(3)) */
export function tuya_bulb_set_color_temp(o: Pointer | null, pct: number): number;

/** outlet on (seatuya_class(3)) */
export function tuya_outlet_on(o: Pointer | null): number;

/** outlet off (seatuya_class(3)) */
export function tuya_outlet_off(o: Pointer | null): number;

/** outlet power w (seatuya_class(3)) */
export function tuya_outlet_power_w(o: Pointer | null): number;

/** outlet energy kwh (seatuya_class(3)) */
export function tuya_outlet_energy_kwh(o: Pointer | null): number;

/** cover open (seatuya_class(3)) */
export function tuya_cover_open(o: Pointer | null): number;

/** cover close (seatuya_class(3)) */
export function tuya_cover_close(o: Pointer | null): number;

/** cover stop (seatuya_class(3)) */
export function tuya_cover_stop(o: Pointer | null): number;

/** cover set position (seatuya_class(3)) */
export function tuya_cover_set_position(o: Pointer | null, pct: number): number;

/** cover get position (seatuya_class(3)) */
export function tuya_cover_get_position(o: Pointer | null): number;

/** fan on (seatuya_class(3)) */
export function tuya_fan_on(o: Pointer | null): number;

/** fan off (seatuya_class(3)) */
export function tuya_fan_off(o: Pointer | null): number;

/** fan set speed (seatuya_class(3)) */
export function tuya_fan_set_speed(o: Pointer | null, pct: number): number;

/** fan set preset (seatuya_class(3)) */
export function tuya_fan_set_preset(o: Pointer | null, preset: string | null): number;

/** humidifier on (seatuya_class(3)) */
export function tuya_humidifier_on(o: Pointer | null): number;

/** humidifier off (seatuya_class(3)) */
export function tuya_humidifier_off(o: Pointer | null): number;

/** humidifier set target (seatuya_class(3)) */
export function tuya_humidifier_set_target(o: Pointer | null, rh: number): number;

/** humidifier set mode (seatuya_class(3)) */
export function tuya_humidifier_set_mode(o: Pointer | null, mode: string | null): number;

/** vacuum start (seatuya_class(3)) */
export function tuya_vacuum_start(o: Pointer | null): number;

/** vacuum stop (seatuya_class(3)) */
export function tuya_vacuum_stop(o: Pointer | null): number;

/** vacuum return to base (seatuya_class(3)) */
export function tuya_vacuum_return_to_base(o: Pointer | null): number;

/** lock unlock (seatuya_class(3)) */
export function tuya_lock_unlock(o: Pointer | null): number;

/** lock is locked (seatuya_class(3)) */
export function tuya_lock_is_locked(o: Pointer | null): number;

/** water heater on (seatuya_class(3)) */
export function tuya_water_heater_on(o: Pointer | null): number;

/** water heater off (seatuya_class(3)) */
export function tuya_water_heater_off(o: Pointer | null): number;

/** water heater set temp (seatuya_class(3)) */
export function tuya_water_heater_set_temp(o: Pointer | null, celsius: number): number;

/** water heater get temp (seatuya_class(3)) */
export function tuya_water_heater_get_temp(o: Pointer | null): number;

/** valve open (seatuya_class(3)) */
export function tuya_valve_open(o: Pointer | null): number;

/** valve close (seatuya_class(3)) */
export function tuya_valve_close(o: Pointer | null): number;

/** siren on (seatuya_class(3)) */
export function tuya_siren_on(o: Pointer | null): number;

/** siren off (seatuya_class(3)) */
export function tuya_siren_off(o: Pointer | null): number;

/** siren set volume (seatuya_class(3)) */
export function tuya_siren_set_volume(o: Pointer | null, pct: number): number;

/** siren set tone (seatuya_class(3)) */
export function tuya_siren_set_tone(o: Pointer | null, tone: string | null): number;

// ---- The Tuya cloud ----

/** a client of the Tuya cloud's OpenAPI, a handle into *out */
export function tuya_cloud_new(region: string | null, key: string | null, secret: string | null): [number, Pointer | null];

/** free the handle */
export function tuya_cloud_free(c: Pointer | null): void;

/** use the HTTPS transport of libseatuya_cloud */
export function tuya_cloud_use_https(c: Pointer | null): number;

/** a signed call of the OpenAPI, the result as JSON into *out */
export function tuya_cloud_call(c: Pointer | null, method: string | null, path: string | null, body: string | null): [number, string | null];

/** a fact of a device (local_key, name, ...) into *out */
export function tuya_cloud_device_info(c: Pointer | null, device_id: string | null, key: string | null): [number, string | null];

/** the devices of the account of a device: how many, or a negative code */
export function tuya_cloud_devices(c: Pointer | null, device_id: string | null): number;

/** a fact of the I-th device listed by tuya_cloud_devices into *out */
export function tuya_cloud_device_at(c: Pointer | null, i: number, key: string | null): [number, string | null];

/** a device's thing model, as JSON text into *out */
export function tuya_cloud_thing_model(c: Pointer | null, device_id: string | null): [number, string | null];

/** a thing model to the text of a .device file into *out */
export function tuya_thing2dev(c: Pointer | null, model_json: string | null, product_id: string | null, product_name: string | null): [number, string | null];

/** why the last call failed: the code, and the words into *out */
export function tuya_cloud_error(c: Pointer | null): [number, string | null];

/** make the report of a device product, the text of its .device into *out */
export function tuya_report_make(c: Pointer | null, device_id: string | null): [number, string | null];

/** write the report made where tuya_model_load finds it, the path into *out */
export function tuya_report_install(c: Pointer | null): [number, string | null];

/** the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
export function tuya_report_state(c: Pointer | null, product_id: string | null): number;

/** record the user's answer (1 yes, 0 no) for the report last made */
export function tuya_report_answer(c: Pointer | null, yes: number): number;

/** send the kept report of a product after a yes */
export function tuya_report_send(c: Pointer | null, product_id: string | null): number;

/** the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
export function tuya_report_set_url(c: Pointer | null, url: string | null): number;

/** the address reports go to, into *out (empty when there is none) */
export function tuya_report_url(c: Pointer | null): [number, string | null];
