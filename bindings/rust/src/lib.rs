// lib.rs -- the Rust binding of libseatuya: the safe layer.
//
// Over seatuya::sys (src/sys.rs), every C call with its exact C types,
// which tools/genapi makes from api/seatuya.api.  A Device owns its
// handle and frees it when dropped.  Copyright (c) 2026 David Walther.
// ISC licence: see COPYING.
//
// The 0.2.0 way:
//   use seatuya::{Device, Protocol, Value};
//   let d = Device::open(device_id, "192.168.1.50", local_key, Protocol::V35)?;
//   let dps = d.refresh()?;                          // BTreeMap<u16, Value>
//   d.set(1, true)?;                                 // one data point
//   d.write(&[(1, Value::from(true)), (2, Value::from(500))])?;  // one frame
//
// A failed 0.2.0 call gives a StatusError, whose code() is the TUYA_ERR_*
// status; it converts into Error, so ? works in either.  v1's methods
// (create, status, turn_on, set_value_int and the rest) work as before;
// they are deprecated with the C calls under them, and seatuya(3) says
// what replaces each.
#![allow(deprecated)]

pub mod sys;

use std::collections::BTreeMap;
use std::ffi::{CStr, CString, NulError};
use std::fmt;
use std::os::raw::{c_char, c_int, c_uchar, c_void};
use std::ptr;

// sys::Err is not brought in: it would hide Result's Err
pub use sys::ValueType;

// ── Error types ──
#[derive(Debug)]
pub enum Error {
    Nul(NulError),
    Lib(String),
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        match self {
            Error::Nul(e) => write!(f, "nul byte in string: {}", e),
            Error::Lib(s) => write!(f, "{}", s),
        }
    }
}

impl From<NulError> for Error {
    fn from(e: NulError) -> Self { Error::Nul(e) }
}

impl std::error::Error for Error {}

type Result<T> = std::result::Result<T, Error>;

/// A 0.2.0 call failed: code() is its status, a negative TUYA_ERR_*.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct StatusError {
    code: i32,
    what: String,
}

impl StatusError {
    pub fn new(code: i32, what: &str) -> Self { StatusError { code, what: what.into() } }
    pub fn code(&self) -> i32 { self.code }
    pub fn err(&self) -> Option<sys::Err> { sys::Err::from_i32(self.code) }
}

impl fmt::Display for StatusError {
    fn fmt(&self, f: &mut fmt::Formatter) -> fmt::Result {
        let msg = unsafe { to_str(sys::tuya_errstr(self.code)) }.unwrap_or_default();
        if self.what.is_empty() { write!(f, "{}", msg) } else { write!(f, "{}: {}", self.what, msg) }
    }
}

impl std::error::Error for StatusError {}

impl From<StatusError> for Error {
    fn from(e: StatusError) -> Self { Error::Lib(e.to_string()) }
}

impl From<NulError> for StatusError {
    fn from(_: NulError) -> Self { StatusError::new(sys::TUYA_ERR_INVAL, "nul byte in string") }
}

pub type Status<T> = std::result::Result<T, StatusError>;

fn check(rc: c_int, what: &str) -> Status<c_int> {
    if rc < 0 { Err(StatusError::new(rc, what)) } else { Ok(rc) }
}

// ── Helpers ──
unsafe fn consume_str(ptr: *mut c_char) -> Option<String> {
    if ptr.is_null() { return None; }
    let s = CStr::from_ptr(ptr).to_string_lossy().into_owned();
    sys::tuya_free_string(ptr);
    Some(s)
}

unsafe fn to_str(ptr: *const c_char) -> Option<String> {
    if ptr.is_null() { return None; }
    Some(CStr::from_ptr(ptr).to_string_lossy().into_owned())
}

// ── Constants ──
pub const DEFAULT_PORT: i32 = sys::TUYA_DEFAULT_PORT;
pub const BUFSIZE: usize = sys::TUYA_RECOMMENDED_BUFSIZE as usize;
pub const DEFAULT_RETRY_LIMIT: i32 = sys::TUYA_DEFAULT_RETRY_LIMIT;
pub const DEFAULT_RETRY_DELAY: i32 = sys::TUYA_DEFAULT_RETRY_DELAY_MS;
pub const MAX_FRAME: usize = sys::TUYA_MAX_FRAME as usize;

// v1's enums, with v1's names
#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Command { Udp = 0, ApConfig = 1, Active = 2, Bind = 3, RenameGw = 4,
    RenameDevice = 5, Unbind = 6, Control = 7, Status = 8, HeartBeat = 9,
    DpQuery = 10, QueryWifi = 11, TokenBind = 12, ControlNew = 13,
    EnableWifi = 14, DpQueryNew = 16, SceneExecute = 17, UpdateDps = 18,
    UdpNew = 19, ApConfigNew = 20, GetLocalTime = 28, WeatherOpen = 32,
    WeatherData = 33, StateUploadSyn = 34, StateUploadSynRecv = 35,
    HeartBeatStop = 37, StreamTrans = 38, GetWifiStatus = 43,
    WifiConnectTest = 44, GetMac = 45, GetIrStatus = 46, IrTxRxTest = 47,
    LanGwActive = 240, LanSubDevRequest = 241, LanDeleteSubDev = 242,
    LanReportSubDev = 243, LanScene = 244, LanPubCloudCfg = 245,
    LanPubAppCfg = 246, LanExportAppCfg = 247, LanPubScenePanel = 248,
    LanRemoveGw = 249, LanCheckGwUpdate = 250, LanGwUpdate = 251,
    LanSetGwChannel = 252 }

#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Protocol { V31 = 0, V33 = 1, V34 = 2, V35 = 3 }

#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SessionState { Invalid = 0, Starting = 1, Finalizing = 2, Established = 3 }

#[repr(i32)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SocketState { NoSuchHost = 0, NoSockAvail = 1, Failed = 2, Disconnected = 3,
    Connecting = 4, Connected = 5, Ready = 6, Receiving = 7 }

impl Protocol {
    /// "3.1", "3.3", "3.4" or "3.5"
    pub fn parse(s: &str) -> Status<Protocol> {
        let c = CString::new(s)?;
        let mut p: sys::tuya_protocol = 0;
        check(unsafe { sys::tuya_protocol_parse(c.as_ptr(), &mut p) }, &format!("protocol {:?}", s))?;
        Ok(match p { 0 => Protocol::V31, 1 => Protocol::V33, 2 => Protocol::V34, _ => Protocol::V35 })
    }
}

fn session_state(v: c_int) -> SessionState {
    match v { 1 => SessionState::Starting, 2 => SessionState::Finalizing,
              3 => SessionState::Established, _ => SessionState::Invalid }
}

fn socket_state(v: c_int) -> SocketState {
    match v { 0 => SocketState::NoSuchHost, 1 => SocketState::NoSockAvail, 2 => SocketState::Failed,
              4 => SocketState::Connecting, 5 => SocketState::Connected, 6 => SocketState::Ready,
              7 => SocketState::Receiving, _ => SocketState::Disconnected }
}

/// A data point's value.  Json is the JSON text of a list or object;
/// Number a number that is not a 32-bit integer.
#[derive(Debug, Clone, PartialEq)]
pub enum Value {
    None,
    Bool(bool),
    Int(i32),
    Number(f64),
    Str(String),
    Json(String),
}

impl From<bool> for Value { fn from(v: bool) -> Self { Value::Bool(v) } }
impl From<i32> for Value { fn from(v: i32) -> Self { Value::Int(v) } }
impl From<f64> for Value { fn from(v: f64) -> Self { Value::Number(v) } }
impl From<&str> for Value { fn from(v: &str) -> Self { Value::Str(v.into()) } }
impl From<String> for Value { fn from(v: String) -> Self { Value::Str(v) } }

/// seatuya.conf (seatuya.conf(5)), or a tinytuya.json
pub struct Config {
    c: *mut sys::tuya_conf_t,
}

impl Config {
    /// PATH, or seatuya.conf's usual place with None
    pub fn load(path: Option<&str>) -> Result<Config> { Self::open(path, false) }
    pub fn load_tinytuya(path: Option<&str>) -> Result<Config> { Self::open(path, true) }

    fn open(path: Option<&str>, tinytuya: bool) -> Result<Config> {
        let c_path = path.map(CString::new).transpose()?;
        let p = c_path.as_ref().map_or(ptr::null(), |s| s.as_ptr());
        let c = unsafe { if tinytuya { sys::tuya_conf_load_tinytuya(p) } else { sys::tuya_conf_load(p) } };
        if c.is_null() {
            return Err(Error::Lib("seatuya: no memory for the configuration".into()));
        }
        let conf = Config { c };
        if let Some(e) = unsafe { to_str(sys::tuya_conf_error(conf.c)) } {
            return Err(Error::Lib(e));
        }
        Ok(conf)
    }

    /// KEY in [TABLE] (None: tinytuya.json's top level)
    pub fn get(&self, table: Option<&str>, key: &str) -> Option<String> {
        let t = table.map(CString::new).transpose().ok()?;
        let k = CString::new(key).ok()?;
        unsafe { to_str(sys::tuya_conf_get(self.c, t.as_ref().map_or(ptr::null(), |s| s.as_ptr()), k.as_ptr())) }
    }
}

impl Drop for Config {
    fn drop(&mut self) { unsafe { sys::tuya_conf_free(self.c) } }
}

type TraceFn = Box<dyn FnMut(bool, &[u8])>;

// ── Device handle ──
pub struct Device {
    handle: *mut sys::tuya_device_t,
    trace: Option<Box<TraceFn>>,     // on the heap: its address survives a move
}

unsafe extern "C" fn trampoline(ctx: *mut c_void, tx: c_int, buf: *const c_uchar, len: c_int) {
    if ctx.is_null() || buf.is_null() || len < 0 { return; }
    let f = &mut *(ctx as *mut TraceFn);
    f(tx != 0, std::slice::from_raw_parts(buf, len as usize));
}

impl Device {
    fn wrap(handle: *mut sys::tuya_device_t) -> Device { Device { handle, trace: None } }

    // ---- 0.2.0 ----

    /// A handle, not connected.
    pub fn new(p: Protocol) -> Status<Device> {
        let mut h = ptr::null_mut();
        check(unsafe { sys::tuya_new(&mut h, p as c_int) }, "tuya_new")?;
        Ok(Device::wrap(h))
    }

    /// A handle with its credentials, connected (and negotiated).
    pub fn open(device_id: &str, host: &str, local_key: &str, p: Protocol) -> Status<Device> {
        let d = Device::new(p)?;
        d.credentials(device_id, local_key)?;
        d.connect_port(host, 0)?;
        Ok(d)
    }

    /// The device [NAME] of seatuya.conf (PATH, or the usual place).
    pub fn from_config(name: &str, path: Option<&str>) -> Result<Device> {
        let c = Config::load(path)?;
        let get = |k: &str| c.get(Some(name), k).ok_or_else(|| Error::Lib(format!("[{}] lacks {}", name, k)));
        let (id, ip, key) = (get("device_id")?, get("ip")?, get("local_key")?);
        let v = c.get(Some(name), "version").unwrap_or_else(|| "3.3".into());
        Ok(Device::open(&id, &ip, &key, Protocol::parse(&v)?)?)
    }

    pub fn credentials(&self, device_id: &str, local_key: &str) -> Status<()> {
        let (i, k) = (CString::new(device_id)?, CString::new(local_key)?);
        check(unsafe { sys::tuya_set_credentials(self.handle, i.as_ptr(), k.as_ptr()) }, "credentials")?;
        Ok(())
    }

    pub fn connect_port(&self, host: &str, port: i32) -> Status<()> {
        let h = CString::new(host)?;
        check(unsafe { sys::tuya_connect_port(self.handle, h.as_ptr(), port) }, &format!("connect {}", host))?;
        Ok(())
    }

    pub fn reconnect_rc(&self) -> Status<()> {
        check(unsafe { sys::tuya_reconnect_rc(self.handle) }, "reconnect")?;
        Ok(())
    }

    pub fn host(&self) -> Option<String> { unsafe { to_str(sys::tuya_host(self.handle)) } }
    pub fn session(&self) -> SessionState { session_state(unsafe { sys::tuya_session(self.handle) }) }
    pub fn socket(&self) -> SocketState { socket_state(unsafe { sys::tuya_socket(self.handle) }) }
    pub fn fd(&self) -> isize { unsafe { sys::tuya_fd(self.handle) } }
    pub fn errno(&self) -> i32 { unsafe { sys::tuya_errno(self.handle) } }
    pub fn timeout(&self) -> i32 { unsafe { sys::tuya_timeout(self.handle) } }

    pub fn set_timeout(&self, ms: i32) -> Status<()> {
        check(unsafe { sys::tuya_set_timeout(self.handle, ms) }, "timeout")?;
        Ok(())
    }

    pub fn set_retry(&self, limit: i32, delay_ms: i32) -> Status<()> {
        check(unsafe { sys::tuya_set_retry(self.handle, limit, delay_ms) }, "retry")?;
        Ok(())
    }

    /// Ask the device for its data points.
    pub fn refresh(&self) -> Status<BTreeMap<u16, Value>> {
        check(unsafe { sys::tuya_refresh(self.handle) }, "refresh")?;
        Ok(self.dps())
    }

    /// The data points the last exchange left.
    pub fn dps(&self) -> BTreeMap<u16, Value> {
        let n = unsafe { sys::tuya_dp_count(self.handle) };
        (0..n).map(|i| (unsafe { sys::tuya_dp_id_at(self.handle, i) }, self.at(i))).collect()
    }

    /// Data point DP, if the last exchange left it.
    pub fn dp(&self, dp: u16) -> Option<Value> {
        let i = unsafe { sys::tuya_dp_index(self.handle, dp) };
        if i < 0 { None } else { Some(self.at(i)) }
    }

    fn at(&self, i: c_int) -> Value {
        let h = self.handle;
        let text = || unsafe { to_str(sys::tuya_dp_str_at(h, i)) }.unwrap_or_default();
        match ValueType::from_i32(unsafe { sys::tuya_dp_type_at(h, i) }) {
            Some(ValueType::Bool) => Value::Bool(unsafe { sys::tuya_dp_int_at(h, i) } != 0),
            Some(ValueType::Int) => Value::Int(unsafe { sys::tuya_dp_int_at(h, i) }),
            Some(ValueType::Number) => Value::Number(text().parse().unwrap_or(f64::NAN)),
            Some(ValueType::Str) => Value::Str(text()),
            Some(ValueType::Json) => Value::Json(text()),
            _ => Value::None,
        }
    }

    /// One data point.
    pub fn set(&self, dp: u16, v: impl Into<Value>) -> Status<()> { self.write(&[(dp, v.into())]) }

    /// Several data points, in one frame.
    pub fn write(&self, values: &[(u16, Value)]) -> Status<()> {
        let h = self.handle;
        check(unsafe { sys::tuya_write_begin(h) }, "write")?;
        for (dp, v) in values {
            let rc = match v {
                Value::Bool(b) => unsafe { sys::tuya_write_bool(h, *dp, *b as c_int) },
                Value::Int(n) => unsafe { sys::tuya_write_int(h, *dp, *n) },
                Value::Number(x) => unsafe { sys::tuya_write_double(h, *dp, *x) },
                Value::Str(s) | Value::Json(s) => match CString::new(s.as_str()) {
                    Ok(c) => unsafe { sys::tuya_write_str(h, *dp, c.as_ptr()) },
                    Err(_) => sys::TUYA_ERR_INVAL,
                },
                Value::None => sys::TUYA_ERR_INVAL,
            };
            if let Err(e) = check(rc, &format!("dp {}", dp)) {
                unsafe { sys::tuya_write_abort(h) };
                return Err(e);
            }
        }
        check(unsafe { sys::tuya_write_commit(h) }, "write")?;
        Ok(())
    }

    pub fn ping(&self) -> Status<()> {
        check(unsafe { sys::tuya_ping(self.handle) }, "ping")?;
        Ok(())
    }

    /// The last answer as the device sent it.
    pub fn status_json(&self) -> Option<String> { unsafe { to_str(sys::tuya_status_json(self.handle)) } }

    // the lower layers
    pub fn frame_build(&self, cmd: Command, payload: Option<&str>) -> Status<Vec<u8>> {
        let p = payload.map(CString::new).transpose()?;
        let mut f = vec![0u8; MAX_FRAME];
        let n = check(unsafe { sys::tuya_frame_build(self.handle, cmd as c_int,
            p.as_ref().map_or(ptr::null(), |s| s.as_ptr()), f.as_mut_ptr(), f.len() as c_int) }, "frame_build")?;
        f.truncate(n as usize);
        Ok(f)
    }

    pub fn frame_decode(&self, frame: &[u8]) -> Status<()> {
        check(unsafe { sys::tuya_frame_decode(self.handle, frame.as_ptr(), frame.len() as c_int) }, "frame_decode")?;
        Ok(())
    }

    pub fn send_raw(&self, data: &[u8]) -> Status<usize> {
        Ok(check(unsafe { sys::tuya_send_raw(self.handle, data.as_ptr(), data.len() as c_int) }, "send_raw")? as usize)
    }

    pub fn recv_frame(&self, minsize: i32) -> Status<Vec<u8>> {
        let mut f = vec![0u8; MAX_FRAME];
        let n = check(unsafe { sys::tuya_recv_frame(self.handle, f.as_mut_ptr(), f.len() as c_int, minsize) }, "recv_frame")?;
        f.truncate(n as usize);
        Ok(f)
    }

    /// f(sent, frame) for every frame sent (true) or received; None stops it.
    pub fn trace(&mut self, f: Option<TraceFn>) {
        match f {
            Some(f) => {
                let mut b: Box<TraceFn> = Box::new(f);
                let ctx = &mut *b as *mut TraceFn as *mut c_void;
                unsafe { sys::tuya_set_trace(self.handle, Some(trampoline), ctx) };
                self.trace = Some(b);
            }
            None => {
                unsafe { sys::tuya_set_trace(self.handle, None, ptr::null_mut()) };
                self.trace = None;
            }
        }
    }

    /// The raw handle, for seatuya::sys's calls: the layers stay open.
    pub fn handle(&self) -> *mut sys::tuya_device_t { self.handle }

    // ---- v1, deprecated with the calls under them ----

    pub fn version() -> String {
        unsafe { CStr::from_ptr(sys::tuya_version()).to_string_lossy().into_owned() }
    }

    pub fn create(device_id: &str, address: &str, local_key: &str, version: &str) -> Result<Self> {
        let c_id = CString::new(device_id)?;
        let c_addr = CString::new(address)?;
        let c_key = CString::new(local_key)?;
        let c_ver = CString::new(version)?;
        let handle = unsafe {
            sys::tuya_create(c_id.as_ptr(), c_addr.as_ptr(), c_key.as_ptr(), c_ver.as_ptr())
        };
        if handle.is_null() {
            return Err(Error::Lib("tuya_create failed".into()));
        }
        Ok(Device::wrap(handle))
    }

    pub fn alloc(version: &str) -> Result<Self> {
        let c_ver = CString::new(version)?;
        let handle = unsafe { sys::tuya_alloc(c_ver.as_ptr()) };
        if handle.is_null() {
            return Err(Error::Lib("tuya_alloc failed".into()));
        }
        Ok(Device::wrap(handle))
    }

    pub fn set_credentials(&self, device_id: &str, local_key: &str) -> Result<()> {
        let c_id = CString::new(device_id)?;
        let c_key = CString::new(local_key)?;
        unsafe { sys::tuya_set_credentials(self.handle, c_id.as_ptr(), c_key.as_ptr()); }
        Ok(())
    }

    pub fn device_id(&self) -> Option<String> { unsafe { to_str(sys::tuya_get_device_id(self.handle)) } }
    pub fn local_key(&self) -> Option<String> { unsafe { to_str(sys::tuya_get_local_key(self.handle)) } }
    pub fn ip(&self) -> Option<String> { unsafe { to_str(sys::tuya_get_ip(self.handle)) } }

    pub fn connect(&self, hostname: &str) -> Result<bool> {
        let c_host = CString::new(hostname)?;
        Ok(unsafe { sys::tuya_connect(self.handle, c_host.as_ptr()) })
    }

    pub fn disconnect(&self) { unsafe { sys::tuya_disconnect(self.handle); } }
    pub fn is_connected(&self) -> bool { unsafe { sys::tuya_is_connected(self.handle) } }
    pub fn reconnect(&self) -> bool { unsafe { sys::tuya_reconnect(self.handle) } }

    pub fn set_retry_limit(&self, limit: i32) { unsafe { sys::tuya_set_retry_limit(self.handle, limit); } }
    pub fn set_retry_delay(&self, ms: i32) { unsafe { sys::tuya_set_retry_delay(self.handle, ms); } }
    pub fn retry_limit(&self) -> i32 { unsafe { sys::tuya_get_retry_limit(self.handle) } }
    pub fn retry_delay(&self) -> i32 { unsafe { sys::tuya_get_retry_delay(self.handle) } }

    pub fn negotiate_session(&self, key: &str) -> Result<bool> {
        let c_key = CString::new(key)?;
        Ok(unsafe { sys::tuya_negotiate_session(self.handle, c_key.as_ptr()) })
    }

    pub fn protocol(&self) -> Protocol {
        match unsafe { sys::tuya_get_protocol(self.handle) } {
            0 => Protocol::V31, 1 => Protocol::V33, 2 => Protocol::V34, _ => Protocol::V35,
        }
    }
    pub fn session_state(&self) -> SessionState { session_state(unsafe { sys::tuya_get_session_state(self.handle) }) }
    pub fn socket_state(&self) -> SocketState { socket_state(unsafe { sys::tuya_get_socket_state(self.handle) }) }
    pub fn last_error(&self) -> i32 { unsafe { sys::tuya_get_last_error(self.handle) } }
    pub fn set_async_mode(&self, flag: bool) { unsafe { sys::tuya_set_async_mode(self.handle, flag); } }

    // High-level round-trip
    pub fn set_value_bool(&self, dp: i32, value: bool) -> Option<String> {
        unsafe { consume_str(sys::tuya_set_value_bool(self.handle, dp, value)) }
    }

    pub fn set_value_int(&self, dp: i32, value: i32) -> Option<String> {
        unsafe { consume_str(sys::tuya_set_value_int(self.handle, dp, value)) }
    }

    pub fn set_value_string(&self, dp: i32, value: &str) -> Option<String> {
        let c_val = CString::new(value).ok()?;
        unsafe { consume_str(sys::tuya_set_value_string(self.handle, dp, c_val.as_ptr())) }
    }

    pub fn set_value_float(&self, dp: i32, value: f64) -> Option<String> {
        unsafe { consume_str(sys::tuya_set_value_float(self.handle, dp, value)) }
    }

    pub fn turn_on(&self, switch_dp: i32) -> Option<String> {
        unsafe { consume_str(sys::tuya_turn_on(self.handle, switch_dp)) }
    }

    pub fn turn_off(&self, switch_dp: i32) -> Option<String> {
        unsafe { consume_str(sys::tuya_turn_off(self.handle, switch_dp)) }
    }

    pub fn status(&self) -> Option<String> {
        unsafe { consume_str(sys::tuya_status(self.handle)) }
    }

    pub fn heartbeat(&self) -> Option<String> {
        unsafe { consume_str(sys::tuya_heartbeat(self.handle)) }
    }

    pub fn set_device22(&self, null_dps_json: &str) -> Result<()> {
        let c_json = CString::new(null_dps_json)?;
        unsafe { sys::tuya_set_device22(self.handle, c_json.as_ptr()); }
        Ok(())
    }

    pub fn is_device22(&self) -> bool {
        unsafe { sys::tuya_is_device22(self.handle) }
    }

    pub fn as_ptr(&self) -> *mut c_void { self.handle as *mut c_void }
}

impl Drop for Device {
    fn drop(&mut self) {
        if !self.handle.is_null() {
            unsafe { sys::tuya_free(self.handle); }
        }
    }
}
