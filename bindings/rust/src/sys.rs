// sys.rs -- the raw layer of seatuya's Rust binding: seatuya::sys.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Every C call with its exact C types, as seatuya.h declares it; the
// safe layer is lib.rs.
#![allow(non_camel_case_types, non_upper_case_globals, dead_code)]

use std::os::raw::{c_char, c_int, c_uchar, c_void};

/// enum tuya_err
pub type tuya_err = c_int;
pub const TUYA_OK: tuya_err = 0;
pub const TUYA_ERR_INVAL: tuya_err = -1;
pub const TUYA_ERR_NOMEM: tuya_err = -2;
pub const TUYA_ERR_STATE: tuya_err = -3;
pub const TUYA_ERR_RESOLVE: tuya_err = -4;
pub const TUYA_ERR_CONNECT: tuya_err = -5;
pub const TUYA_ERR_TIMEOUT: tuya_err = -6;
pub const TUYA_ERR_IO: tuya_err = -7;
pub const TUYA_ERR_PROTOCOL: tuya_err = -8;
pub const TUYA_ERR_CRYPTO: tuya_err = -9;
pub const TUYA_ERR_SESSION: tuya_err = -10;
pub const TUYA_ERR_DEVICE: tuya_err = -11;
pub const TUYA_ERR_NOSPACE: tuya_err = -12;
pub const TUYA_ERR_AGAIN: tuya_err = -13;
pub const TUYA_ERR_ABSENT: tuya_err = -14;

/// enum tuya_err, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Err {
    Ok = 0,
    ErrInval = -1,
    ErrNomem = -2,
    ErrState = -3,
    ErrResolve = -4,
    ErrConnect = -5,
    ErrTimeout = -6,
    ErrIo = -7,
    ErrProtocol = -8,
    ErrCrypto = -9,
    ErrSession = -10,
    ErrDevice = -11,
    ErrNospace = -12,
    ErrAgain = -13,
    ErrAbsent = -14,
}

impl Err {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::Ok),
            -1 => Some(Self::ErrInval),
            -2 => Some(Self::ErrNomem),
            -3 => Some(Self::ErrState),
            -4 => Some(Self::ErrResolve),
            -5 => Some(Self::ErrConnect),
            -6 => Some(Self::ErrTimeout),
            -7 => Some(Self::ErrIo),
            -8 => Some(Self::ErrProtocol),
            -9 => Some(Self::ErrCrypto),
            -10 => Some(Self::ErrSession),
            -11 => Some(Self::ErrDevice),
            -12 => Some(Self::ErrNospace),
            -13 => Some(Self::ErrAgain),
            -14 => Some(Self::ErrAbsent),
            _ => None,
        }
    }
}

/// enum tuya_command
pub type tuya_command = c_int;
pub const TUYA_CMD_UDP: tuya_command = 0;
pub const TUYA_CMD_AP_CONFIG: tuya_command = 1;
pub const TUYA_CMD_ACTIVE: tuya_command = 2;
pub const TUYA_CMD_BIND: tuya_command = 3;
pub const TUYA_CMD_RENAME_GW: tuya_command = 4;
pub const TUYA_CMD_RENAME_DEVICE: tuya_command = 5;
pub const TUYA_CMD_UNBIND: tuya_command = 6;
pub const TUYA_CMD_CONTROL: tuya_command = 7;
pub const TUYA_CMD_STATUS: tuya_command = 8;
pub const TUYA_CMD_HEART_BEAT: tuya_command = 9;
pub const TUYA_CMD_DP_QUERY: tuya_command = 10;
pub const TUYA_CMD_QUERY_WIFI: tuya_command = 11;
pub const TUYA_CMD_TOKEN_BIND: tuya_command = 12;
pub const TUYA_CMD_CONTROL_NEW: tuya_command = 13;
pub const TUYA_CMD_ENABLE_WIFI: tuya_command = 14;
pub const TUYA_CMD_DP_QUERY_NEW: tuya_command = 16;
pub const TUYA_CMD_SCENE_EXECUTE: tuya_command = 17;
pub const TUYA_CMD_UPDATEDPS: tuya_command = 18;
pub const TUYA_CMD_UDP_NEW: tuya_command = 19;
pub const TUYA_CMD_AP_CONFIG_NEW: tuya_command = 20;
pub const TUYA_CMD_GET_LOCAL_TIME: tuya_command = 28;
pub const TUYA_CMD_WEATHER_OPEN: tuya_command = 32;
pub const TUYA_CMD_WEATHER_DATA: tuya_command = 33;
pub const TUYA_CMD_STATE_UPLOAD_SYN: tuya_command = 34;
pub const TUYA_CMD_STATE_UPLOAD_SYN_RECV: tuya_command = 35;
pub const TUYA_CMD_HEART_BEAT_STOP: tuya_command = 37;
pub const TUYA_CMD_STREAM_TRANS: tuya_command = 38;
pub const TUYA_CMD_GET_WIFI_STATUS: tuya_command = 43;
pub const TUYA_CMD_WIFI_CONNECT_TEST: tuya_command = 44;
pub const TUYA_CMD_GET_MAC: tuya_command = 45;
pub const TUYA_CMD_GET_IR_STATUS: tuya_command = 46;
pub const TUYA_CMD_IR_TX_RX_TEST: tuya_command = 47;
pub const TUYA_CMD_LAN_GW_ACTIVE: tuya_command = 240;
pub const TUYA_CMD_LAN_SUB_DEV_REQUEST: tuya_command = 241;
pub const TUYA_CMD_LAN_DELETE_SUB_DEV: tuya_command = 242;
pub const TUYA_CMD_LAN_REPORT_SUB_DEV: tuya_command = 243;
pub const TUYA_CMD_LAN_SCENE: tuya_command = 244;
pub const TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG: tuya_command = 245;
pub const TUYA_CMD_LAN_PUBLISH_APP_CONFIG: tuya_command = 246;
pub const TUYA_CMD_LAN_EXPORT_APP_CONFIG: tuya_command = 247;
pub const TUYA_CMD_LAN_PUBLISH_SCENE_PANEL: tuya_command = 248;
pub const TUYA_CMD_LAN_REMOVE_GW: tuya_command = 249;
pub const TUYA_CMD_LAN_CHECK_GW_UPDATE: tuya_command = 250;
pub const TUYA_CMD_LAN_GW_UPDATE: tuya_command = 251;
pub const TUYA_CMD_LAN_SET_GW_CHANNEL: tuya_command = 252;

/// enum tuya_command, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Command {
    Udp = 0,
    ApConfig = 1,
    Active = 2,
    Bind = 3,
    RenameGw = 4,
    RenameDevice = 5,
    Unbind = 6,
    Control = 7,
    Status = 8,
    HeartBeat = 9,
    DpQuery = 10,
    QueryWifi = 11,
    TokenBind = 12,
    ControlNew = 13,
    EnableWifi = 14,
    DpQueryNew = 16,
    SceneExecute = 17,
    Updatedps = 18,
    UdpNew = 19,
    ApConfigNew = 20,
    GetLocalTime = 28,
    WeatherOpen = 32,
    WeatherData = 33,
    StateUploadSyn = 34,
    StateUploadSynRecv = 35,
    HeartBeatStop = 37,
    StreamTrans = 38,
    GetWifiStatus = 43,
    WifiConnectTest = 44,
    GetMac = 45,
    GetIrStatus = 46,
    IrTxRxTest = 47,
    LanGwActive = 240,
    LanSubDevRequest = 241,
    LanDeleteSubDev = 242,
    LanReportSubDev = 243,
    LanScene = 244,
    LanPublishCloudConfig = 245,
    LanPublishAppConfig = 246,
    LanExportAppConfig = 247,
    LanPublishScenePanel = 248,
    LanRemoveGw = 249,
    LanCheckGwUpdate = 250,
    LanGwUpdate = 251,
    LanSetGwChannel = 252,
}

impl Command {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::Udp),
            1 => Some(Self::ApConfig),
            2 => Some(Self::Active),
            3 => Some(Self::Bind),
            4 => Some(Self::RenameGw),
            5 => Some(Self::RenameDevice),
            6 => Some(Self::Unbind),
            7 => Some(Self::Control),
            8 => Some(Self::Status),
            9 => Some(Self::HeartBeat),
            10 => Some(Self::DpQuery),
            11 => Some(Self::QueryWifi),
            12 => Some(Self::TokenBind),
            13 => Some(Self::ControlNew),
            14 => Some(Self::EnableWifi),
            16 => Some(Self::DpQueryNew),
            17 => Some(Self::SceneExecute),
            18 => Some(Self::Updatedps),
            19 => Some(Self::UdpNew),
            20 => Some(Self::ApConfigNew),
            28 => Some(Self::GetLocalTime),
            32 => Some(Self::WeatherOpen),
            33 => Some(Self::WeatherData),
            34 => Some(Self::StateUploadSyn),
            35 => Some(Self::StateUploadSynRecv),
            37 => Some(Self::HeartBeatStop),
            38 => Some(Self::StreamTrans),
            43 => Some(Self::GetWifiStatus),
            44 => Some(Self::WifiConnectTest),
            45 => Some(Self::GetMac),
            46 => Some(Self::GetIrStatus),
            47 => Some(Self::IrTxRxTest),
            240 => Some(Self::LanGwActive),
            241 => Some(Self::LanSubDevRequest),
            242 => Some(Self::LanDeleteSubDev),
            243 => Some(Self::LanReportSubDev),
            244 => Some(Self::LanScene),
            245 => Some(Self::LanPublishCloudConfig),
            246 => Some(Self::LanPublishAppConfig),
            247 => Some(Self::LanExportAppConfig),
            248 => Some(Self::LanPublishScenePanel),
            249 => Some(Self::LanRemoveGw),
            250 => Some(Self::LanCheckGwUpdate),
            251 => Some(Self::LanGwUpdate),
            252 => Some(Self::LanSetGwChannel),
            _ => None,
        }
    }
}

/// enum tuya_protocol
pub type tuya_protocol = c_int;
pub const TUYA_PROTO_V31: tuya_protocol = 0;
pub const TUYA_PROTO_V33: tuya_protocol = 1;
pub const TUYA_PROTO_V34: tuya_protocol = 2;
pub const TUYA_PROTO_V35: tuya_protocol = 3;

/// enum tuya_protocol, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Protocol {
    V31 = 0,
    V33 = 1,
    V34 = 2,
    V35 = 3,
}

impl Protocol {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::V31),
            1 => Some(Self::V33),
            2 => Some(Self::V34),
            3 => Some(Self::V35),
            _ => None,
        }
    }
}

/// enum tuya_session_state
pub type tuya_session_state = c_int;
pub const TUYA_SESSION_INVALID: tuya_session_state = 0;
pub const TUYA_SESSION_STARTING: tuya_session_state = 1;
pub const TUYA_SESSION_FINALIZING: tuya_session_state = 2;
pub const TUYA_SESSION_ESTABLISHED: tuya_session_state = 3;

/// enum tuya_session_state, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum SessionState {
    Invalid = 0,
    Starting = 1,
    Finalizing = 2,
    Established = 3,
}

impl SessionState {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::Invalid),
            1 => Some(Self::Starting),
            2 => Some(Self::Finalizing),
            3 => Some(Self::Established),
            _ => None,
        }
    }
}

/// enum tuya_socket_state
pub type tuya_socket_state = c_int;
pub const TUYA_SOCK_NO_SUCH_HOST: tuya_socket_state = 0;
pub const TUYA_SOCK_NO_SOCK_AVAIL: tuya_socket_state = 1;
pub const TUYA_SOCK_FAILED: tuya_socket_state = 2;
pub const TUYA_SOCK_DISCONNECTED: tuya_socket_state = 3;
pub const TUYA_SOCK_CONNECTING: tuya_socket_state = 4;
pub const TUYA_SOCK_CONNECTED: tuya_socket_state = 5;
pub const TUYA_SOCK_READY: tuya_socket_state = 6;
pub const TUYA_SOCK_RECEIVING: tuya_socket_state = 7;

/// enum tuya_socket_state, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum SocketState {
    NoSuchHost = 0,
    NoSockAvail = 1,
    Failed = 2,
    Disconnected = 3,
    Connecting = 4,
    Connected = 5,
    Ready = 6,
    Receiving = 7,
}

impl SocketState {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::NoSuchHost),
            1 => Some(Self::NoSockAvail),
            2 => Some(Self::Failed),
            3 => Some(Self::Disconnected),
            4 => Some(Self::Connecting),
            5 => Some(Self::Connected),
            6 => Some(Self::Ready),
            7 => Some(Self::Receiving),
            _ => None,
        }
    }
}

/// struct tuya_device, opaque
#[repr(C)]
pub struct tuya_device_t {
    _private: [u8; 0],
}

pub const TUYA_DEFAULT_PORT: c_int = 6668;

pub const TUYA_DEFAULT_RETRY_LIMIT: c_int = 5;

pub const TUYA_DEFAULT_RETRY_DELAY_MS: c_int = 100;

pub const TUYA_DEFAULT_TIMEOUT_MS: c_int = 1000;

/// enum tuya_value_type
pub type tuya_value_type = c_int;
pub const TUYA_VAL_NONE: tuya_value_type = 0;
pub const TUYA_VAL_BOOL: tuya_value_type = 1;
pub const TUYA_VAL_INT: tuya_value_type = 2;
pub const TUYA_VAL_STR: tuya_value_type = 3;
pub const TUYA_VAL_JSON: tuya_value_type = 4;
pub const TUYA_VAL_NUMBER: tuya_value_type = 5;

/// enum tuya_value_type, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum ValueType {
    None = 0,
    Bool = 1,
    Int = 2,
    Str = 3,
    Json = 4,
    Number = 5,
}

impl ValueType {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::None),
            1 => Some(Self::Bool),
            2 => Some(Self::Int),
            3 => Some(Self::Str),
            4 => Some(Self::Json),
            5 => Some(Self::Number),
            _ => None,
        }
    }
}

pub const TUYA_MAX_FRAME: c_int = 4096;

/// told of each frame sent or received
pub type tuya_trace_fn = Option<unsafe extern "C" fn(ctx: *mut c_void, tx: c_int, buf: *const c_uchar, len: c_int)>;

/// struct tuya_conf, opaque
#[repr(C)]
pub struct tuya_conf_t {
    _private: [u8; 0],
}

/// struct tuya_obj, opaque
#[repr(C)]
pub struct tuya_obj_t {
    _private: [u8; 0],
}

/// struct tuya_cloud, opaque
#[repr(C)]
pub struct tuya_cloud_t {
    _private: [u8; 0],
}

/// enum tuya_report_state
pub type tuya_report_state = c_int;
pub const TUYA_REPORT_UNASKED: tuya_report_state = 0;
pub const TUYA_REPORT_DECLINED: tuya_report_state = 1;
pub const TUYA_REPORT_ACCEPTED: tuya_report_state = 2;
pub const TUYA_REPORT_SENT: tuya_report_state = 3;

/// enum tuya_report_state, as a Rust enum
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum ReportState {
    Unasked = 0,
    Declined = 1,
    Accepted = 2,
    Sent = 3,
}

impl ReportState {
    /// the member whose value is V, if any
    pub fn from_i32(v: i32) -> Option<Self> {
        match v {
            0 => Some(Self::Unasked),
            1 => Some(Self::Declined),
            2 => Some(Self::Accepted),
            3 => Some(Self::Sent),
            _ => None,
        }
    }
}

#[link(name = "seatuya")]
extern "C" {

    // ---- Version ----

    /// the library's version, "0.2.0"
    pub fn tuya_version() -> *const c_char;

    /// the ABI generation, raised only when a symbol changes meaning or goes
    pub fn tuya_abi_version() -> c_int;

    // ---- Status codes ----

    /// the words for a status code
    pub fn tuya_errstr(err: c_int) -> *const c_char;

    // ---- Rules ----

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Constants ----

    // ---- Protocol names ----

    /// a protocol version from its name, "3.1" to "3.5"
    pub fn tuya_protocol_parse(s: *const c_char, out: *mut tuya_protocol) -> c_int;

    /// the name of a protocol version, "3.3", into *out
    pub fn tuya_protocol_name(p: tuya_protocol, out: *mut *const c_char) -> c_int;

    // ---- Handles ----

    /// a new handle, not connected, into *out
    pub fn tuya_new(out: *mut *mut tuya_device_t, version: *const c_char) -> c_int;

    /// a new handle into *out, its credentials set, connected and negotiated
    pub fn tuya_open(out: *mut *mut tuya_device_t, device_id: *const c_char, host: *const c_char, local_key: *const c_char, version: *const c_char) -> c_int;

    /// disconnect and free a handle
    pub fn tuya_free(dev: *mut tuya_device_t);

    /// change the protocol of a handle that is not connected
    pub fn tuya_set_protocol(dev: *mut tuya_device_t, version: *const c_char) -> c_int;

    /// set a handle's protocol and device22 from what is known of the product
    pub fn tuya_overlay_apply(dev: *mut tuya_device_t, product_id: *const c_char, config_stem: *const c_char) -> c_int;

    /// set the device id and local key
    pub fn tuya_set_credentials(dev: *mut tuya_device_t, device_id: *const c_char, local_key: *const c_char) -> c_int;

    /// the device id, into *out
    pub fn tuya_device_id(dev: *const tuya_device_t, out: *mut *const c_char) -> c_int;

    /// the local key, into *out
    pub fn tuya_local_key(dev: *const tuya_device_t, out: *mut *const c_char) -> c_int;

    /// the host it connects to, into *out
    pub fn tuya_host(dev: *const tuya_device_t, out: *mut *const c_char) -> c_int;

    /// the protocol version
    pub fn tuya_protocol(dev: *const tuya_device_t) -> tuya_protocol;

    /// the state of the session
    pub fn tuya_session(dev: *const tuya_device_t) -> tuya_session_state;

    /// the state of the socket
    pub fn tuya_socket(dev: *const tuya_device_t) -> tuya_socket_state;

    /// the status code of the handle's last failing call, TUYA_OK when it succeeded
    pub fn tuya_errno(dev: *const tuya_device_t) -> c_int;

    // ---- Connection ----

    /// connect to a host and port and negotiate the session
    pub fn tuya_connect(dev: *mut tuya_device_t, host: *const c_char, port: c_int) -> c_int;

    /// carry on a non-blocking connect
    pub fn tuya_connect_resume(dev: *mut tuya_device_t) -> c_int;

    /// close the connection
    pub fn tuya_disconnect(dev: *mut tuya_device_t);

    /// reconnect to the same host, with a status code
    pub fn tuya_reconnect(dev: *mut tuya_device_t) -> c_int;

    /// the socket, for an event loop; -1 when not connected
    pub fn tuya_fd(dev: *const tuya_device_t) -> isize;

    // ---- Timing and retry ----

    /// the deadline of a round trip, in milliseconds
    pub fn tuya_set_timeout(dev: *mut tuya_device_t, ms: c_int) -> c_int;

    /// how often, and how far apart, a failed exchange is retried
    pub fn tuya_set_retry(dev: *mut tuya_device_t, limit: c_int, delay_ms: c_int) -> c_int;

    /// the deadline of a round trip, in milliseconds
    pub fn tuya_timeout(dev: *const tuya_device_t) -> c_int;

    /// how often a failed exchange is retried
    pub fn tuya_retry_limit(dev: *const tuya_device_t) -> c_int;

    /// the milliseconds between retries
    pub fn tuya_retry_delay(dev: *const tuya_device_t) -> c_int;

    /// non-blocking mode on (1) or off (0)
    pub fn tuya_set_nonblocking(dev: *mut tuya_device_t, enable: c_int) -> c_int;

    // ---- device22 ----

    /// the data points a device22 status query asks for
    pub fn tuya_set_poll_dps(dev: *mut tuya_device_t, dps: *const u16, n: c_int) -> c_int;

    /// poll the data points named (device22 mode), or stop with NULL
    pub fn tuya_set_device22(dev: *mut tuya_device_t, null_dps_json: *const c_char);

    /// whether device22 mode is on
    pub fn tuya_is_device22(dev: *const tuya_device_t) -> bool;

    // ---- Data points ----

    /// ask the device for its data points and keep them on the handle
    pub fn tuya_refresh(dev: *mut tuya_device_t) -> c_int;

    /// a heartbeat: whether the device answers
    pub fn tuya_ping(dev: *mut tuya_device_t) -> c_int;

    /// how many data points the handle holds
    pub fn tuya_dp_count(dev: *const tuya_device_t) -> c_int;

    /// the position of data point dp, or -1
    pub fn tuya_dp_index(dev: *const tuya_device_t, dp: u16) -> c_int;

    /// the id of the data point at position i
    pub fn tuya_dp_id_at(dev: *const tuya_device_t, i: c_int) -> u16;

    /// the kind of the value at position i, enum tuya_value_type
    pub fn tuya_dp_type_at(dev: *const tuya_device_t, i: c_int) -> c_int;

    /// the value at position i, a bool or int
    pub fn tuya_dp_int_at(dev: *const tuya_device_t, i: c_int) -> i32;

    /// the value at position i as text, into *out
    pub fn tuya_dp_str_at(dev: *const tuya_device_t, i: c_int, out: *mut *const c_char) -> c_int;

    /// the data points as the device sent them, JSON, into *out
    pub fn tuya_status_json(dev: *const tuya_device_t, out: *mut *const c_char) -> c_int;

    // ---- Writing data points ----

    /// open a batch of writes
    pub fn tuya_write_begin(dev: *mut tuya_device_t) -> c_int;

    /// add a bool (0 or 1) to the batch
    pub fn tuya_write_bool(dev: *mut tuya_device_t, dp: u16, value: c_int) -> c_int;

    /// add an integer to the batch
    pub fn tuya_write_int(dev: *mut tuya_device_t, dp: u16, value: i32) -> c_int;

    /// add a string to the batch
    pub fn tuya_write_str(dev: *mut tuya_device_t, dp: u16, value: *const c_char) -> c_int;

    /// add a number, given as text, to the batch
    pub fn tuya_write_number(dev: *mut tuya_device_t, dp: u16, text: *const c_char) -> c_int;

    /// send the batch in one frame and keep the answer
    pub fn tuya_write_commit(dev: *mut tuya_device_t) -> c_int;

    /// drop the batch
    pub fn tuya_write_abort(dev: *mut tuya_device_t);

    /// write one bool (0 or 1)
    pub fn tuya_set_bool(dev: *mut tuya_device_t, dp: u16, value: c_int) -> c_int;

    /// write one integer
    pub fn tuya_set_int(dev: *mut tuya_device_t, dp: u16, value: i32) -> c_int;

    /// write one string
    pub fn tuya_set_str(dev: *mut tuya_device_t, dp: u16, value: *const c_char) -> c_int;

    /// write one number, given as text
    pub fn tuya_set_number(dev: *mut tuya_device_t, dp: u16, text: *const c_char) -> c_int;

    // ---- Raw frames ----

    /// an encrypted frame for a command, into the caller's buffer
    pub fn tuya_frame_build(dev: *mut tuya_device_t, cmd: tuya_command, payload: *const c_char, out: *mut c_uchar, cap: c_int) -> c_int;

    /// decrypt a received frame and keep its data points
    pub fn tuya_frame_decode(dev: *mut tuya_device_t, r#in: *const c_uchar, len: c_int) -> c_int;

    /// send bytes as they are
    pub fn tuya_send(dev: *mut tuya_device_t, buf: *const c_uchar, len: c_int) -> c_int;

    /// receive what bytes there are
    pub fn tuya_recv(dev: *mut tuya_device_t, buf: *mut c_uchar, cap: c_int) -> c_int;

    /// receive one whole frame
    pub fn tuya_recv_frame(dev: *mut tuya_device_t, buf: *mut c_uchar, cap: c_int, minsize: c_int) -> c_int;

    /// 1 when a receive would not wait
    pub fn tuya_readable(dev: *const tuya_device_t) -> c_int;

    /// 1 when a send would not wait
    pub fn tuya_writable(dev: *const tuya_device_t) -> c_int;

    /// a function told of every frame, for debugging
    pub fn tuya_set_trace(dev: *mut tuya_device_t, cb: tuya_trace_fn, ctx: *mut c_void);

    // ---- The handshake, step by step ----

    /// connect to a host and port without the handshake
    pub fn tuya_connect_tcp(dev: *mut tuya_device_t, host: *const c_char, port: c_int) -> c_int;

    /// send the handshake's opening frame
    pub fn tuya_session_begin(dev: *mut tuya_device_t) -> c_int;

    /// check the device's answer and send the closing frame
    pub fn tuya_session_end(dev: *mut tuya_device_t, r#in: *const c_uchar, len: c_int) -> c_int;

    // ---- Configuration files ----

    /// read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
    pub fn tuya_conf_load(path: *const c_char, out: *mut *mut tuya_conf_t) -> c_int;

    /// read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
    pub fn tuya_conf_load_tinytuya(path: *const c_char, out: *mut *mut tuya_conf_t) -> c_int;

    /// why the file was not read: the code, and the words into *out
    pub fn tuya_conf_error(conf: *const tuya_conf_t, out: *mut *const c_char) -> c_int;

    /// the value of KEY in [TABLE], into *out
    pub fn tuya_conf_get(conf: *const tuya_conf_t, table: *const c_char, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
    pub fn tuya_conf_set(path: *const c_char, table: *const c_char, key: *const c_char, value: *const c_char) -> c_int;

    /// free the handle
    pub fn tuya_conf_free(conf: *mut tuya_conf_t);

    // ---- Models and entities ----

    /// how many models there are
    pub fn tuya_model_count() -> c_int;

    /// the stem of the Ith model (0 up, in the order of the stems), into *out
    pub fn tuya_model_at(i: c_int, out: *mut *const c_char) -> c_int;

    /// the stem of the Ith model that lists the product id (run-time models first), into *out
    pub fn tuya_model_for_product(product_id: *const c_char, i: c_int, out: *mut *const c_char) -> c_int;

    /// a fact about the model of STEM, into *out
    pub fn tuya_model_info(stem: *const c_char, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// load the models of a .device file, or of every one in a directory, over those held: how many
    pub fn tuya_model_load(path: *const c_char) -> c_int;

    /// what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
    pub fn tuya_model_error(out: *mut *const c_char) -> c_int;

    /// set a device's model, by stem or product id
    pub fn tuya_set_model(dev: *mut tuya_device_t, stem_or_product: *const c_char) -> c_int;

    /// the stem of the model a product id would get on this device, into *out
    pub fn tuya_match_model(dev: *mut tuya_device_t, product_id: *const c_char, out: *mut *const c_char) -> c_int;

    /// the stem of a device's model, into *out
    pub fn tuya_device_model(dev: *mut tuya_device_t, out: *mut *const c_char) -> c_int;

    /// how many entities a device's model has
    pub fn tuya_entity_count(dev: *mut tuya_device_t) -> c_int;

    /// the key of the Ith entity, into *out
    pub fn tuya_entity_at(dev: *mut tuya_device_t, i: c_int, out: *mut *const c_char) -> c_int;

    /// a fact about an entity, into *out
    pub fn tuya_entity_info(dev: *mut tuya_device_t, ent: *const c_char, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// how many properties an entity has
    pub fn tuya_prop_count(dev: *mut tuya_device_t, ent: *const c_char) -> c_int;

    /// the name of the Ith property of an entity, into *out
    pub fn tuya_prop_at(dev: *mut tuya_device_t, ent: *const c_char, i: c_int, out: *mut *const c_char) -> c_int;

    /// a fact about a property, into *out
    pub fn tuya_prop_info(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// the value of a property, into *out
    pub fn tuya_get(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, out: *mut *const c_char) -> c_int;

    /// set a property to a value, by the rules of the model
    pub fn tuya_set(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, value: *const c_char) -> c_int;

    /// the ID=JSON lines tuya_set would write, into *out; writes nothing
    pub fn tuya_set_preview(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, value: *const c_char, out: *mut *const c_char) -> c_int;

    /// why the last entity call failed, into *out
    pub fn tuya_entity_error(dev: *mut tuya_device_t, out: *mut *const c_char) -> c_int;

    /// TUYA_OK when a property has a value now
    pub fn tuya_prop_has_value(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char) -> c_int;

    /// a property's value as an int (0 when it has none)
    pub fn tuya_prop_int(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char) -> i32;

    /// a property's value as a double (0 when it has none)
    pub fn tuya_prop_float(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char) -> f64;

    /// a property's value as 0 or 1 (0 when it has none)
    pub fn tuya_prop_bool(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char) -> c_int;

    /// set a property to an int, by the rules of the model
    pub fn tuya_prop_set_int(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, value: i32) -> c_int;

    /// set a property to a double, by the rules of the model
    pub fn tuya_prop_set_float(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, value: f64) -> c_int;

    /// set a property to 0 or 1, by the rules of the model
    pub fn tuya_prop_set_bool(dev: *mut tuya_device_t, ent: *const c_char, prop: *const c_char, value: c_int) -> c_int;

    // ---- Device classes ----

    /// an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
    pub fn tuya_obj_open(dev: *mut tuya_device_t, out: *mut *mut tuya_obj_t) -> c_int;

    /// free the handle
    pub fn tuya_obj_free(o: *mut tuya_obj_t);

    /// obj role dp (seatuya_class(3))
    pub fn tuya_obj_role_dp(o: *const tuya_obj_t, role: *const c_char) -> c_int;

    /// obj has role (seatuya_class(3))
    pub fn tuya_obj_has_role(o: *const tuya_obj_t, role: *const c_char) -> c_int;

    /// is (seatuya_class(3))
    pub fn tuya_is(o: *const tuya_obj_t, stem: *const c_char) -> c_int;

    /// obj get num (seatuya_class(3))
    pub fn tuya_obj_get_num(o: *mut tuya_obj_t, role: *const c_char) -> f64;

    /// obj get bool (seatuya_class(3))
    pub fn tuya_obj_get_bool(o: *mut tuya_obj_t, role: *const c_char) -> c_int;

    /// switchable on (seatuya_class(3))
    pub fn tuya_switchable_on(o: *mut tuya_obj_t) -> c_int;

    /// switchable off (seatuya_class(3))
    pub fn tuya_switchable_off(o: *mut tuya_obj_t) -> c_int;

    /// switchable toggle (seatuya_class(3))
    pub fn tuya_switchable_toggle(o: *mut tuya_obj_t) -> c_int;

    /// switchable is on (seatuya_class(3))
    pub fn tuya_switchable_is_on(o: *mut tuya_obj_t) -> c_int;

    /// dimmable set percent (seatuya_class(3))
    pub fn tuya_dimmable_set_percent(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// dimmable get percent (seatuya_class(3))
    pub fn tuya_dimmable_get_percent(o: *mut tuya_obj_t) -> c_int;

    /// mode set (seatuya_class(3))
    pub fn tuya_mode_set(o: *mut tuya_obj_t, role: *const c_char, mode: *const c_char) -> c_int;

    /// climate set temp (seatuya_class(3))
    pub fn tuya_climate_set_temp(o: *mut tuya_obj_t, celsius: f64) -> c_int;

    /// climate get temp (seatuya_class(3))
    pub fn tuya_climate_get_temp(o: *mut tuya_obj_t) -> f64;

    /// climate set mode (seatuya_class(3))
    pub fn tuya_climate_set_mode(o: *mut tuya_obj_t, mode: *const c_char) -> c_int;

    /// climate set preset (seatuya_class(3))
    pub fn tuya_climate_set_preset(o: *mut tuya_obj_t, preset: *const c_char) -> c_int;

    /// bulb on (seatuya_class(3))
    pub fn tuya_bulb_on(o: *mut tuya_obj_t) -> c_int;

    /// bulb off (seatuya_class(3))
    pub fn tuya_bulb_off(o: *mut tuya_obj_t) -> c_int;

    /// bulb set brightness (seatuya_class(3))
    pub fn tuya_bulb_set_brightness(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// bulb set color temp (seatuya_class(3))
    pub fn tuya_bulb_set_color_temp(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// outlet on (seatuya_class(3))
    pub fn tuya_outlet_on(o: *mut tuya_obj_t) -> c_int;

    /// outlet off (seatuya_class(3))
    pub fn tuya_outlet_off(o: *mut tuya_obj_t) -> c_int;

    /// outlet power w (seatuya_class(3))
    pub fn tuya_outlet_power_w(o: *mut tuya_obj_t) -> f64;

    /// outlet energy kwh (seatuya_class(3))
    pub fn tuya_outlet_energy_kwh(o: *mut tuya_obj_t) -> f64;

    /// cover open (seatuya_class(3))
    pub fn tuya_cover_open(o: *mut tuya_obj_t) -> c_int;

    /// cover close (seatuya_class(3))
    pub fn tuya_cover_close(o: *mut tuya_obj_t) -> c_int;

    /// cover stop (seatuya_class(3))
    pub fn tuya_cover_stop(o: *mut tuya_obj_t) -> c_int;

    /// cover set position (seatuya_class(3))
    pub fn tuya_cover_set_position(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// cover get position (seatuya_class(3))
    pub fn tuya_cover_get_position(o: *mut tuya_obj_t) -> c_int;

    /// fan on (seatuya_class(3))
    pub fn tuya_fan_on(o: *mut tuya_obj_t) -> c_int;

    /// fan off (seatuya_class(3))
    pub fn tuya_fan_off(o: *mut tuya_obj_t) -> c_int;

    /// fan set speed (seatuya_class(3))
    pub fn tuya_fan_set_speed(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// fan set preset (seatuya_class(3))
    pub fn tuya_fan_set_preset(o: *mut tuya_obj_t, preset: *const c_char) -> c_int;

    /// humidifier on (seatuya_class(3))
    pub fn tuya_humidifier_on(o: *mut tuya_obj_t) -> c_int;

    /// humidifier off (seatuya_class(3))
    pub fn tuya_humidifier_off(o: *mut tuya_obj_t) -> c_int;

    /// humidifier set target (seatuya_class(3))
    pub fn tuya_humidifier_set_target(o: *mut tuya_obj_t, rh: c_int) -> c_int;

    /// humidifier set mode (seatuya_class(3))
    pub fn tuya_humidifier_set_mode(o: *mut tuya_obj_t, mode: *const c_char) -> c_int;

    /// vacuum start (seatuya_class(3))
    pub fn tuya_vacuum_start(o: *mut tuya_obj_t) -> c_int;

    /// vacuum stop (seatuya_class(3))
    pub fn tuya_vacuum_stop(o: *mut tuya_obj_t) -> c_int;

    /// vacuum return to base (seatuya_class(3))
    pub fn tuya_vacuum_return_to_base(o: *mut tuya_obj_t) -> c_int;

    /// lock unlock (seatuya_class(3))
    pub fn tuya_lock_unlock(o: *mut tuya_obj_t) -> c_int;

    /// lock is locked (seatuya_class(3))
    pub fn tuya_lock_is_locked(o: *mut tuya_obj_t) -> c_int;

    /// water heater on (seatuya_class(3))
    pub fn tuya_water_heater_on(o: *mut tuya_obj_t) -> c_int;

    /// water heater off (seatuya_class(3))
    pub fn tuya_water_heater_off(o: *mut tuya_obj_t) -> c_int;

    /// water heater set temp (seatuya_class(3))
    pub fn tuya_water_heater_set_temp(o: *mut tuya_obj_t, celsius: f64) -> c_int;

    /// water heater get temp (seatuya_class(3))
    pub fn tuya_water_heater_get_temp(o: *mut tuya_obj_t) -> f64;

    /// valve open (seatuya_class(3))
    pub fn tuya_valve_open(o: *mut tuya_obj_t) -> c_int;

    /// valve close (seatuya_class(3))
    pub fn tuya_valve_close(o: *mut tuya_obj_t) -> c_int;

    /// siren on (seatuya_class(3))
    pub fn tuya_siren_on(o: *mut tuya_obj_t) -> c_int;

    /// siren off (seatuya_class(3))
    pub fn tuya_siren_off(o: *mut tuya_obj_t) -> c_int;

    /// siren set volume (seatuya_class(3))
    pub fn tuya_siren_set_volume(o: *mut tuya_obj_t, pct: c_int) -> c_int;

    /// siren set tone (seatuya_class(3))
    pub fn tuya_siren_set_tone(o: *mut tuya_obj_t, tone: *const c_char) -> c_int;

    // ---- The Tuya cloud ----

    /// a client of the Tuya cloud's OpenAPI, a handle into *out
    pub fn tuya_cloud_new(region: *const c_char, key: *const c_char, secret: *const c_char, out: *mut *mut tuya_cloud_t) -> c_int;

    /// free the handle
    pub fn tuya_cloud_free(c: *mut tuya_cloud_t);

    /// use the HTTPS transport of libseatuya_cloud
    pub fn tuya_cloud_use_https(c: *mut tuya_cloud_t) -> c_int;

    /// a signed call of the OpenAPI, the result as JSON into *out
    pub fn tuya_cloud_call(c: *mut tuya_cloud_t, method: *const c_char, path: *const c_char, body: *const c_char, out: *mut *const c_char) -> c_int;

    /// a fact of a device (local_key, name, ...) into *out
    pub fn tuya_cloud_device_info(c: *mut tuya_cloud_t, device_id: *const c_char, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// the devices of the account of a device: how many, or a negative code
    pub fn tuya_cloud_devices(c: *mut tuya_cloud_t, device_id: *const c_char) -> c_int;

    /// a fact of the I-th device listed by tuya_cloud_devices into *out
    pub fn tuya_cloud_device_at(c: *mut tuya_cloud_t, i: c_int, key: *const c_char, out: *mut *const c_char) -> c_int;

    /// a device's thing model, as JSON text into *out
    pub fn tuya_cloud_thing_model(c: *mut tuya_cloud_t, device_id: *const c_char, out: *mut *const c_char) -> c_int;

    /// a thing model to the text of a .device file into *out
    pub fn tuya_thing2dev(c: *mut tuya_cloud_t, model_json: *const c_char, product_id: *const c_char, product_name: *const c_char, out: *mut *const c_char) -> c_int;

    /// why the last call failed: the code, and the words into *out
    pub fn tuya_cloud_error(c: *mut tuya_cloud_t, out: *mut *const c_char) -> c_int;

    /// make the report of a device product, the text of its .device into *out
    pub fn tuya_report_make(c: *mut tuya_cloud_t, device_id: *const c_char, out: *mut *const c_char) -> c_int;

    /// write the report made where tuya_model_load finds it, the path into *out
    pub fn tuya_report_install(c: *mut tuya_cloud_t, out: *mut *const c_char) -> c_int;

    /// the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
    pub fn tuya_report_state(c: *mut tuya_cloud_t, product_id: *const c_char) -> c_int;

    /// record the user's answer (1 yes, 0 no) for the report last made
    pub fn tuya_report_answer(c: *mut tuya_cloud_t, yes: c_int) -> c_int;

    /// send the kept report of a product after a yes
    pub fn tuya_report_send(c: *mut tuya_cloud_t, product_id: *const c_char) -> c_int;

    /// the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
    pub fn tuya_report_set_url(c: *mut tuya_cloud_t, url: *const c_char) -> c_int;

    /// the address reports go to, into *out (empty when there is none)
    pub fn tuya_report_url(c: *mut tuya_cloud_t, out: *mut *const c_char) -> c_int;
}
