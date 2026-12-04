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

/// struct tuya_conf, opaque
#[repr(C)]
pub struct tuya_conf_t {
    _private: [u8; 0],
}

pub const TUYA_DEFAULT_PORT: c_int = 6668;

pub const TUYA_RECOMMENDED_BUFSIZE: c_int = 1024;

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

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Lifecycle ----

    /// a handle for a device, connected and its session negotiated
    #[deprecated(note = "use tuya_open")]
    pub fn tuya_create(device_id: *const c_char, address: *const c_char, local_key: *const c_char, version: *const c_char) -> *mut tuya_device_t;

    /// a handle for a device that speaks VERSION, not connected
    #[deprecated(note = "use tuya_new")]
    pub fn tuya_alloc(version: *const c_char) -> *mut tuya_device_t;

    /// disconnect and free the handle
    #[deprecated(note = "use tuya_free")]
    pub fn tuya_destroy(dev: *mut tuya_device_t);

    // ---- Credentials ----

    /// set the device id and local key
    pub fn tuya_set_credentials(dev: *mut tuya_device_t, device_id: *const c_char, local_key: *const c_char) -> c_int;

    /// the device id set
    #[deprecated(note = "use tuya_device_id")]
    pub fn tuya_get_device_id(dev: *mut tuya_device_t) -> *const c_char;

    /// the local key set
    #[deprecated(note = "use tuya_local_key")]
    pub fn tuya_get_local_key(dev: *mut tuya_device_t) -> *const c_char;

    /// the address connected to
    #[deprecated(note = "use tuya_host")]
    pub fn tuya_get_ip(dev: *mut tuya_device_t) -> *const c_char;

    // ---- Connection ----

    /// connect to the device at HOSTNAME, port 6668
    #[deprecated(note = "use tuya_connect_port")]
    pub fn tuya_connect(dev: *mut tuya_device_t, hostname: *const c_char) -> bool;

    /// close the connection
    pub fn tuya_disconnect(dev: *mut tuya_device_t);

    /// whether it is connected
    #[deprecated(note = "use tuya_fd, -1 when not connected")]
    pub fn tuya_is_connected(dev: *mut tuya_device_t) -> bool;

    /// connect again, and negotiate the session again in 3.4 and 3.5
    #[deprecated(note = "use tuya_reconnect_rc")]
    pub fn tuya_reconnect(dev: *mut tuya_device_t) -> bool;

    /// how many times a round trip retries
    #[deprecated(note = "use tuya_set_retry")]
    pub fn tuya_set_retry_limit(dev: *mut tuya_device_t, limit: c_int);

    /// the milliseconds between retries
    #[deprecated(note = "use tuya_set_retry")]
    pub fn tuya_set_retry_delay(dev: *mut tuya_device_t, delay_ms: c_int);

    /// how many times a round trip retries
    #[deprecated(note = "use tuya_retry_limit")]
    pub fn tuya_get_retry_limit(dev: *mut tuya_device_t) -> c_int;

    /// the milliseconds between retries
    #[deprecated(note = "use tuya_retry_delay")]
    pub fn tuya_get_retry_delay(dev: *mut tuya_device_t) -> c_int;

    // ---- Session negotiation (required for protocol 3.4+) ----

    /// negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
    #[deprecated(note = "tuya_connect_port negotiates")]
    pub fn tuya_negotiate_session(dev: *mut tuya_device_t, local_key: *const c_char) -> bool;

    /// send the first message of the negotiation
    #[deprecated(note = "tuya_connect_port negotiates")]
    pub fn tuya_negotiate_session_start(dev: *mut tuya_device_t, local_key: *const c_char) -> bool;

    /// finish the negotiation with the device's answer
    #[deprecated(note = "tuya_connect_port negotiates")]
    pub fn tuya_negotiate_session_finalize(dev: *mut tuya_device_t, buf: *mut c_uchar, size: c_int, local_key: *const c_char) -> bool;

    // ---- State queries ----

    /// the protocol version
    #[deprecated(note = "use tuya_protocol")]
    pub fn tuya_get_protocol(dev: *mut tuya_device_t) -> tuya_protocol;

    /// the state of the session
    #[deprecated(note = "use tuya_session")]
    pub fn tuya_get_session_state(dev: *mut tuya_device_t) -> tuya_session_state;

    /// the state of the connection
    #[deprecated(note = "use tuya_socket")]
    pub fn tuya_get_socket_state(dev: *mut tuya_device_t) -> tuya_socket_state;

    /// the last error of the connection, an errno value
    #[deprecated(note = "use tuya_errno")]
    pub fn tuya_get_last_error(dev: *mut tuya_device_t) -> c_int;

    /// the status code of the handle's last failing call, TUYA_OK when it succeeded
    pub fn tuya_errno(dev: *const tuya_device_t) -> c_int;

    // ---- Async mode ----

    /// make receives return at once when nothing is waiting
    #[deprecated(note = "use tuya_set_nonblocking")]
    pub fn tuya_set_async_mode(dev: *mut tuya_device_t, r#async: bool);

    /// whether something is waiting to be read
    #[deprecated(note = "use tuya_readable")]
    pub fn tuya_is_socket_readable(dev: *mut tuya_device_t) -> bool;

    /// whether the connection can be written
    #[deprecated(note = "use tuya_writable")]
    pub fn tuya_is_socket_writable(dev: *mut tuya_device_t) -> bool;

    /// mark the session ready (async use, 3.4 and 3.5)
    #[deprecated(note = "tuya_connect_port makes the session ready")]
    pub fn tuya_set_session_ready(dev: *mut tuya_device_t) -> bool;

    // ---- Message building and decoding ----

    /// a frame for CMD carrying PAYLOAD, into BUF
    #[deprecated(note = "use tuya_frame_build")]
    pub fn tuya_build_message(dev: *mut tuya_device_t, buf: *mut c_uchar, cmd: tuya_command, payload: *const c_char, key: *const c_char) -> c_int;

    /// the payload of the frames in BUF
    #[deprecated(note = "use tuya_frame_decode")]
    pub fn tuya_decode_message(dev: *mut tuya_device_t, buf: *mut c_uchar, size: c_int, key: *const c_char) -> *mut c_char;

    /// the JSON payload of CMD for a device
    #[deprecated(note = "use tuya_frame_build with a NULL payload")]
    pub fn tuya_generate_payload(dev: *mut tuya_device_t, cmd: tuya_command, device_id: *const c_char, datapoints: *const c_char) -> *mut c_char;

    // ---- Raw send/receive ----

    /// send bytes as they are
    #[deprecated(note = "use tuya_send_raw")]
    pub fn tuya_send(dev: *mut tuya_device_t, buf: *mut c_uchar, size: c_int) -> c_int;

    /// receive bytes as they come
    #[deprecated(note = "use tuya_recv_frame")]
    pub fn tuya_receive(dev: *mut tuya_device_t, buf: *mut c_uchar, maxsize: c_int, minsize: c_int) -> c_int;

    // ---- High-level round-trip operations ----

    /// poll the data points named (device22 mode), or stop with NULL
    pub fn tuya_set_device22(dev: *mut tuya_device_t, null_dps_json: *const c_char);

    /// whether device22 mode is on
    pub fn tuya_is_device22(dev: *const tuya_device_t) -> bool;

    /// set data point DP to a boolean
    #[deprecated(note = "use tuya_set_bool")]
    pub fn tuya_set_value_bool(dev: *mut tuya_device_t, dp: c_int, value: bool) -> *mut c_char;

    /// set data point DP to an integer
    #[deprecated(note = "use tuya_set_int")]
    pub fn tuya_set_value_int(dev: *mut tuya_device_t, dp: c_int, value: c_int) -> *mut c_char;

    /// set data point DP to a string
    #[deprecated(note = "use tuya_set_str")]
    pub fn tuya_set_value_string(dev: *mut tuya_device_t, dp: c_int, value: *const c_char) -> *mut c_char;

    /// set data point DP to a number
    #[deprecated(note = "use tuya_set_double")]
    pub fn tuya_set_value_float(dev: *mut tuya_device_t, dp: c_int, value: f64) -> *mut c_char;

    /// set the switch data point to true
    #[deprecated(note = "use tuya_set_bool")]
    pub fn tuya_turn_on(dev: *mut tuya_device_t, switch_dp: c_int) -> *mut c_char;

    /// set the switch data point to false
    #[deprecated(note = "use tuya_set_bool")]
    pub fn tuya_turn_off(dev: *mut tuya_device_t, switch_dp: c_int) -> *mut c_char;

    /// the device's data points
    #[deprecated(note = "use tuya_refresh and the tuya_dp_* accessors")]
    pub fn tuya_status(dev: *mut tuya_device_t) -> *mut c_char;

    /// send a heartbeat
    #[deprecated(note = "use tuya_ping")]
    pub fn tuya_heartbeat(dev: *mut tuya_device_t) -> *mut c_char;

    // ---- Memory management ----

    /// free a string the library returned to the caller
    #[deprecated(note = "only for v1's strings; the 0.2.0 calls' strings are the handle's")]
    pub fn tuya_free_string(str: *mut c_char);

    // ---- Configuration files ----

    /// read seatuya.conf at PATH
    pub fn tuya_conf_load(path: *const c_char) -> *mut tuya_conf_t;

    /// read tinytuya.json at PATH
    pub fn tuya_conf_load_tinytuya(path: *const c_char) -> *mut tuya_conf_t;

    /// why the file was not read, or NULL
    pub fn tuya_conf_error(conf: *const tuya_conf_t) -> *const c_char;

    /// the value of KEY in [TABLE]
    pub fn tuya_conf_get(conf: *const tuya_conf_t, table: *const c_char, key: *const c_char) -> *const c_char;

    /// free the handle
    pub fn tuya_conf_free(conf: *mut tuya_conf_t);

    // ---- Constants ----

    // ---- The 0.2.0 interface: rules ----

    // ---- Protocol names ----

    /// a protocol version from its name, "3.1" to "3.5"
    pub fn tuya_protocol_parse(s: *const c_char, out: *mut tuya_protocol) -> c_int;

    /// the name of a protocol version, "3.3"
    pub fn tuya_protocol_name(p: tuya_protocol) -> *const c_char;

    // ---- Handles ----

    /// a new handle, not connected, into *out
    pub fn tuya_new(out: *mut *mut tuya_device_t, proto: tuya_protocol) -> c_int;

    /// a new handle into *out, its credentials set, connected and negotiated
    pub fn tuya_open(out: *mut *mut tuya_device_t, device_id: *const c_char, host: *const c_char, local_key: *const c_char, proto: tuya_protocol) -> c_int;

    /// disconnect and free a handle
    pub fn tuya_free(dev: *mut tuya_device_t);

    /// change the protocol of a handle that is not connected
    pub fn tuya_set_protocol(dev: *mut tuya_device_t, proto: tuya_protocol) -> c_int;

    /// the device id
    pub fn tuya_device_id(dev: *const tuya_device_t) -> *const c_char;

    /// the local key
    pub fn tuya_local_key(dev: *const tuya_device_t) -> *const c_char;

    /// the host it connects to
    pub fn tuya_host(dev: *const tuya_device_t) -> *const c_char;

    /// the protocol version
    pub fn tuya_protocol(dev: *const tuya_device_t) -> tuya_protocol;

    /// the state of the session
    pub fn tuya_session(dev: *const tuya_device_t) -> tuya_session_state;

    /// the state of the socket
    pub fn tuya_socket(dev: *const tuya_device_t) -> tuya_socket_state;

    // ---- Connection ----

    /// connect to a host and port and negotiate the session
    pub fn tuya_connect_port(dev: *mut tuya_device_t, host: *const c_char, port: c_int) -> c_int;

    /// carry on a non-blocking connect
    pub fn tuya_connect_resume(dev: *mut tuya_device_t) -> c_int;

    /// reconnect to the same host, with a status code
    pub fn tuya_reconnect_rc(dev: *mut tuya_device_t) -> c_int;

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

    // ---- Poll set (device22) ----

    /// the data points a device22 status query asks for
    pub fn tuya_set_poll_dps(dev: *mut tuya_device_t, dps: *const u16, n: c_int) -> c_int;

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

    /// the value at position i as text
    pub fn tuya_dp_str_at(dev: *const tuya_device_t, i: c_int) -> *const c_char;

    /// the data points as the device sent them, JSON
    pub fn tuya_status_json(dev: *const tuya_device_t) -> *const c_char;

    // ---- Writing data points ----

    /// open a batch of writes
    pub fn tuya_write_begin(dev: *mut tuya_device_t) -> c_int;

    /// add a bool (0 or 1) to the batch
    pub fn tuya_write_bool(dev: *mut tuya_device_t, dp: u16, value: c_int) -> c_int;

    /// add an integer to the batch
    pub fn tuya_write_int(dev: *mut tuya_device_t, dp: u16, value: i32) -> c_int;

    /// add a string to the batch
    pub fn tuya_write_str(dev: *mut tuya_device_t, dp: u16, value: *const c_char) -> c_int;

    /// add a number with a fraction to the batch
    pub fn tuya_write_double(dev: *mut tuya_device_t, dp: u16, value: f64) -> c_int;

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

    /// write one number with a fraction
    pub fn tuya_set_double(dev: *mut tuya_device_t, dp: u16, value: f64) -> c_int;

    // ---- Raw frames ----

    /// an encrypted frame for a command, into the caller's buffer
    pub fn tuya_frame_build(dev: *mut tuya_device_t, cmd: tuya_command, payload: *const c_char, out: *mut c_uchar, cap: c_int) -> c_int;

    /// decrypt a received frame and keep its data points
    pub fn tuya_frame_decode(dev: *mut tuya_device_t, r#in: *const c_uchar, len: c_int) -> c_int;

    /// send bytes as they are
    pub fn tuya_send_raw(dev: *mut tuya_device_t, buf: *const c_uchar, len: c_int) -> c_int;

    /// receive what bytes there are
    pub fn tuya_recv_raw(dev: *mut tuya_device_t, buf: *mut c_uchar, cap: c_int) -> c_int;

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
}
