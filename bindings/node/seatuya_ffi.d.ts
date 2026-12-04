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

export const TUYA_RECOMMENDED_BUFSIZE: number;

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

// ---- Version ----

/** the library's version, "0.2.0" */
export function tuya_version(): string | null;

/** the ABI generation, raised only when a symbol changes meaning or goes */
export function tuya_abi_version(): number;

// ---- Status codes ----

/** the words for a status code */
export function tuya_errstr(err: number): string | null;

// ---- Tuya command types ----

// ---- Protocol versions ----

// ---- Session state ----

// ---- Socket state ----

// ---- Opaque device handle ----

// ---- Lifecycle ----

/** a handle for a device, connected and its session negotiated
 * @deprecated use tuya_open. */
export function tuya_create(device_id: string | null, address: string | null, local_key: string | null, version: string | null): Pointer | null;

/** a handle for a device that speaks VERSION, not connected
 * @deprecated use tuya_new. */
export function tuya_alloc(version: string | null): Pointer | null;

/** disconnect and free the handle
 * @deprecated use tuya_free. */
export function tuya_destroy(dev: Pointer | null): void;

// ---- Credentials ----

/** set the device id and local key */
export function tuya_set_credentials(dev: Pointer | null, device_id: string | null, local_key: string | null): number;

/** the device id set
 * @deprecated use tuya_device_id. */
export function tuya_get_device_id(dev: Pointer | null): string | null;

/** the local key set
 * @deprecated use tuya_local_key. */
export function tuya_get_local_key(dev: Pointer | null): string | null;

/** the address connected to
 * @deprecated use tuya_host. */
export function tuya_get_ip(dev: Pointer | null): string | null;

// ---- Connection ----

/** connect to the device at HOSTNAME, port 6668
 * @deprecated use tuya_connect_port. */
export function tuya_connect(dev: Pointer | null, hostname: string | null): boolean;

/** close the connection */
export function tuya_disconnect(dev: Pointer | null): void;

/** whether it is connected
 * @deprecated use tuya_fd, -1 when not connected. */
export function tuya_is_connected(dev: Pointer | null): boolean;

/** connect again, and negotiate the session again in 3.4 and 3.5
 * @deprecated use tuya_reconnect_rc. */
export function tuya_reconnect(dev: Pointer | null): boolean;

/** how many times a round trip retries
 * @deprecated use tuya_set_retry. */
export function tuya_set_retry_limit(dev: Pointer | null, limit: number): void;

/** the milliseconds between retries
 * @deprecated use tuya_set_retry. */
export function tuya_set_retry_delay(dev: Pointer | null, delay_ms: number): void;

/** how many times a round trip retries
 * @deprecated use tuya_retry_limit. */
export function tuya_get_retry_limit(dev: Pointer | null): number;

/** the milliseconds between retries
 * @deprecated use tuya_retry_delay. */
export function tuya_get_retry_delay(dev: Pointer | null): number;

// ---- Session negotiation (required for protocol 3.4+) ----

/** negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
 * @deprecated tuya_connect_port negotiates. */
export function tuya_negotiate_session(dev: Pointer | null, local_key: string | null): boolean;

/** send the first message of the negotiation
 * @deprecated tuya_connect_port negotiates. */
export function tuya_negotiate_session_start(dev: Pointer | null, local_key: string | null): boolean;

/** finish the negotiation with the device's answer
 * @deprecated tuya_connect_port negotiates. */
export function tuya_negotiate_session_finalize(dev: Pointer | null, buf: Buffer | Uint8Array | string, local_key: string | null): boolean;

// ---- State queries ----

/** the protocol version
 * @deprecated use tuya_protocol. */
export function tuya_get_protocol(dev: Pointer | null): number;

/** the state of the session
 * @deprecated use tuya_session. */
export function tuya_get_session_state(dev: Pointer | null): number;

/** the state of the connection
 * @deprecated use tuya_socket. */
export function tuya_get_socket_state(dev: Pointer | null): number;

/** the last error of the connection, an errno value
 * @deprecated use tuya_errno. */
export function tuya_get_last_error(dev: Pointer | null): number;

/** the status code of the handle's last failing call, TUYA_OK when it succeeded */
export function tuya_errno(dev: Pointer | null): number;

// ---- Async mode ----

/** make receives return at once when nothing is waiting
 * @deprecated use tuya_set_nonblocking. */
export function tuya_set_async_mode(dev: Pointer | null, async: boolean): void;

/** whether something is waiting to be read
 * @deprecated use tuya_readable. */
export function tuya_is_socket_readable(dev: Pointer | null): boolean;

/** whether the connection can be written
 * @deprecated use tuya_writable. */
export function tuya_is_socket_writable(dev: Pointer | null): boolean;

/** mark the session ready (async use, 3.4 and 3.5)
 * @deprecated tuya_connect_port makes the session ready. */
export function tuya_set_session_ready(dev: Pointer | null): boolean;

// ---- Message building and decoding ----

/** a frame for CMD carrying PAYLOAD, into BUF
 * @deprecated use tuya_frame_build. */
export function tuya_build_message(dev: Pointer | null, cmd: number, payload: string | null, key: string | null): [number, Buffer];

/** the payload of the frames in BUF
 * @deprecated use tuya_frame_decode. */
export function tuya_decode_message(dev: Pointer | null, buf: Buffer | Uint8Array | string, key: string | null): string | null;

/** the JSON payload of CMD for a device
 * @deprecated use tuya_frame_build with a NULL payload. */
export function tuya_generate_payload(dev: Pointer | null, cmd: number, device_id: string | null, datapoints: string | null): string | null;

// ---- Raw send/receive ----

/** send bytes as they are
 * @deprecated use tuya_send_raw. */
export function tuya_send(dev: Pointer | null, buf: Buffer | Uint8Array | string): number;

/** receive bytes as they come
 * @deprecated use tuya_recv_frame. */
export function tuya_receive(dev: Pointer | null, maxsize: number, minsize: number): [number, Buffer];

// ---- High-level round-trip operations ----

/** poll the data points named (device22 mode), or stop with NULL */
export function tuya_set_device22(dev: Pointer | null, null_dps_json: string | null): void;

/** whether device22 mode is on */
export function tuya_is_device22(dev: Pointer | null): boolean;

/** set data point DP to a boolean
 * @deprecated use tuya_set_bool. */
export function tuya_set_value_bool(dev: Pointer | null, dp: number, value: boolean): string | null;

/** set data point DP to an integer
 * @deprecated use tuya_set_int. */
export function tuya_set_value_int(dev: Pointer | null, dp: number, value: number): string | null;

/** set data point DP to a string
 * @deprecated use tuya_set_str. */
export function tuya_set_value_string(dev: Pointer | null, dp: number, value: string | null): string | null;

/** set data point DP to a number
 * @deprecated use tuya_set_double. */
export function tuya_set_value_float(dev: Pointer | null, dp: number, value: number): string | null;

/** set the switch data point to true
 * @deprecated use tuya_set_bool. */
export function tuya_turn_on(dev: Pointer | null, switch_dp: number): string | null;

/** set the switch data point to false
 * @deprecated use tuya_set_bool. */
export function tuya_turn_off(dev: Pointer | null, switch_dp: number): string | null;

/** the device's data points
 * @deprecated use tuya_refresh and the tuya_dp_* accessors. */
export function tuya_status(dev: Pointer | null): string | null;

/** send a heartbeat
 * @deprecated use tuya_ping. */
export function tuya_heartbeat(dev: Pointer | null): string | null;

// ---- Memory management ----

/** free a string the library returned to the caller (strings are freed by this layer already) */
export function tuya_free_string(str: unknown): void;

// ---- Configuration files ----

/** read seatuya.conf at PATH */
export function tuya_conf_load(path: string | null): Pointer | null;

/** read tinytuya.json at PATH */
export function tuya_conf_load_tinytuya(path: string | null): Pointer | null;

/** why the file was not read, or NULL */
export function tuya_conf_error(conf: Pointer | null): string | null;

/** the value of KEY in [TABLE] */
export function tuya_conf_get(conf: Pointer | null, table: string | null, key: string | null): string | null;

/** free the handle */
export function tuya_conf_free(conf: Pointer | null): void;

// ---- Constants ----

// ---- The 0.2.0 interface: rules ----

// ---- Protocol names ----

/** a protocol version from its name, "3.1" to "3.5" */
export function tuya_protocol_parse(s: string | null): [number, number];

/** the name of a protocol version, "3.3" */
export function tuya_protocol_name(p: number): string | null;

// ---- Handles ----

/** a new handle, not connected, into *out */
export function tuya_new(proto: number): [number, Pointer | null];

/** a new handle into *out, its credentials set, connected and negotiated */
export function tuya_open(device_id: string | null, host: string | null, local_key: string | null, proto: number): [number, Pointer | null];

/** disconnect and free a handle */
export function tuya_free(dev: Pointer | null): void;

/** change the protocol of a handle that is not connected */
export function tuya_set_protocol(dev: Pointer | null, proto: number): number;

/** the device id */
export function tuya_device_id(dev: Pointer | null): string | null;

/** the local key */
export function tuya_local_key(dev: Pointer | null): string | null;

/** the host it connects to */
export function tuya_host(dev: Pointer | null): string | null;

/** the protocol version */
export function tuya_protocol(dev: Pointer | null): number;

/** the state of the session */
export function tuya_session(dev: Pointer | null): number;

/** the state of the socket */
export function tuya_socket(dev: Pointer | null): number;

// ---- Connection ----

/** connect to a host and port and negotiate the session */
export function tuya_connect_port(dev: Pointer | null, host: string | null, port: number): number;

/** carry on a non-blocking connect */
export function tuya_connect_resume(dev: Pointer | null): number;

/** reconnect to the same host, with a status code */
export function tuya_reconnect_rc(dev: Pointer | null): number;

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

// ---- Poll set (device22) ----

/** the data points a device22 status query asks for */
export function tuya_set_poll_dps(dev: Pointer | null, dps: number[]): number;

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

/** the value at position i as text */
export function tuya_dp_str_at(dev: Pointer | null, i: number): string | null;

/** the data points as the device sent them, JSON */
export function tuya_status_json(dev: Pointer | null): string | null;

// ---- Writing data points ----

/** open a batch of writes */
export function tuya_write_begin(dev: Pointer | null): number;

/** add a bool (0 or 1) to the batch */
export function tuya_write_bool(dev: Pointer | null, dp: number, value: number): number;

/** add an integer to the batch */
export function tuya_write_int(dev: Pointer | null, dp: number, value: number): number;

/** add a string to the batch */
export function tuya_write_str(dev: Pointer | null, dp: number, value: string | null): number;

/** add a number with a fraction to the batch */
export function tuya_write_double(dev: Pointer | null, dp: number, value: number): number;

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

/** write one number with a fraction */
export function tuya_set_double(dev: Pointer | null, dp: number, value: number): number;

// ---- Raw frames ----

/** an encrypted frame for a command, into the caller's buffer */
export function tuya_frame_build(dev: Pointer | null, cmd: number, payload: string | null, cap?: number): [number, Buffer];

/** decrypt a received frame and keep its data points */
export function tuya_frame_decode(dev: Pointer | null, in_: Buffer | Uint8Array | string): number;

/** send bytes as they are */
export function tuya_send_raw(dev: Pointer | null, buf: Buffer | Uint8Array | string): number;

/** receive what bytes there are */
export function tuya_recv_raw(dev: Pointer | null, cap?: number): [number, Buffer];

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
