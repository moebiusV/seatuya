// lib.rs -- the Rust binding of libseatuya: the safe layer.
//
// Over seatuya::sys (src/sys.rs), every C call with its exact C types,
// which tools/genapi makes from api/seatuya.api.  A Device owns its
// handle and frees it when dropped.  Copyright (c) 2026 David Walther.
// ISC licence: see COPYING.
//
//   use seatuya::{Device, Protocol, Value};
//   let d = Device::open(device_id, "192.168.1.50", local_key, Protocol::V35)?;
//   let dps = d.refresh()?;                          // BTreeMap<u16, Value>
//   d.set(1, true)?;                                 // one data point
//   d.write(&[(1, Value::from(true)), (2, Value::from(500))])?;  // one frame
//
// A failed call gives a StatusError, whose code() is the TUYA_ERR_*
// status; it converts into Error, so ? works in either.

pub mod sys;

use std::collections::BTreeMap;
use std::ffi::{CStr, CString, NulError};
use std::fmt;
use std::os::raw::{c_char, c_int, c_uchar, c_void};
use std::ptr;

// sys::Err is not brought in: it would hide Result's Err
pub use sys::{Command, Protocol, SessionState, SocketState, ValueType};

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

/// A call failed: code() is its status, a negative TUYA_ERR_*.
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
unsafe fn to_str(ptr: *const c_char) -> Option<String> {
    if ptr.is_null() { return None; }
    Some(CStr::from_ptr(ptr).to_string_lossy().into_owned())
}

// a string getter that hands its text out in *out: Some when the code is OK
unsafe fn got(f: impl FnOnce(*mut *const c_char) -> c_int) -> Option<String> {
    let mut p: *const c_char = ptr::null();
    if f(&mut p) != sys::TUYA_OK { return None; }
    to_str(p)
}

// ── Constants ──
pub const MAX_FRAME: usize = sys::TUYA_MAX_FRAME as usize;

impl Protocol {
    /// "3.1", "3.3", "3.4" or "3.5"
    pub fn parse(s: &str) -> Status<Protocol> {
        let c = CString::new(s)?;
        let mut p: sys::tuya_protocol = 0;
        check(unsafe { sys::tuya_protocol_parse(c.as_ptr(), &mut p) }, &format!("protocol {:?}", s))?;
        Ok(Protocol::from_i32(p).unwrap_or(Protocol::V35))
    }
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
        let mut c: *mut sys::tuya_conf_t = ptr::null_mut();
        unsafe { if tinytuya { sys::tuya_conf_load_tinytuya(p, &mut c) } else { sys::tuya_conf_load(p, &mut c) } };
        if c.is_null() {
            return Err(Error::Lib("seatuya: no memory for the configuration".into()));
        }
        let conf = Config { c };
        let mut e: *const c_char = ptr::null();
        if unsafe { sys::tuya_conf_error(conf.c, &mut e) } != sys::TUYA_OK {
            return Err(Error::Lib(unsafe { to_str(e) }.unwrap_or_default()));
        }
        Ok(conf)
    }

    /// KEY in [TABLE] (None: tinytuya.json's top level)
    pub fn get(&self, table: Option<&str>, key: &str) -> Option<String> {
        let t = table.map(CString::new).transpose().ok()?;
        let k = CString::new(key).ok()?;
        unsafe { got(|o| sys::tuya_conf_get(self.c, t.as_ref().map_or(ptr::null(), |s| s.as_ptr()), k.as_ptr(), o)) }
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
    let frame = std::slice::from_raw_parts(buf, len as usize);
    // a panic must not unwind into C: it ends the trace call, nothing more
    let _ = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(tx != 0, frame)));
}

impl Device {
    fn wrap(handle: *mut sys::tuya_device_t) -> Device { Device { handle, trace: None } }

    /// A handle, not connected.
    pub fn new(p: Protocol) -> Status<Device> {
        let mut h = ptr::null_mut();
        let name = unsafe { got(|o| sys::tuya_protocol_name(p as c_int, o)) }.unwrap_or_default();
        let name = CString::new(name)?;
        check(unsafe { sys::tuya_new(&mut h, name.as_ptr()) }, "tuya_new")?;
        Ok(Device::wrap(h))
    }

    /// A handle with its credentials, connected (and negotiated).
    pub fn open(device_id: &str, host: &str, local_key: &str, p: Protocol) -> Status<Device> {
        let d = Device::new(p)?;
        d.credentials(device_id, local_key)?;
        d.connect(host, 0)?;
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

    pub fn connect(&self, host: &str, port: i32) -> Status<()> {
        let h = CString::new(host)?;
        check(unsafe { sys::tuya_connect(self.handle, h.as_ptr(), port) }, &format!("connect {}", host))?;
        Ok(())
    }

    pub fn disconnect(&self) { unsafe { sys::tuya_disconnect(self.handle) } }

    pub fn reconnect(&self) -> Status<()> {
        check(unsafe { sys::tuya_reconnect(self.handle) }, "reconnect")?;
        Ok(())
    }

    pub fn host(&self) -> Option<String> { unsafe { got(|o| sys::tuya_host(self.handle, o)) } }
    pub fn device_id(&self) -> Option<String> { unsafe { got(|o| sys::tuya_device_id(self.handle, o)) } }
    pub fn local_key(&self) -> Option<String> { unsafe { got(|o| sys::tuya_local_key(self.handle, o)) } }
    pub fn protocol(&self) -> Protocol {
        Protocol::from_i32(unsafe { sys::tuya_protocol(self.handle) }).unwrap_or(Protocol::V35)
    }
    pub fn session(&self) -> SessionState {
        SessionState::from_i32(unsafe { sys::tuya_session(self.handle) }).unwrap_or(SessionState::Invalid)
    }
    pub fn socket(&self) -> SocketState {
        SocketState::from_i32(unsafe { sys::tuya_socket(self.handle) }).unwrap_or(SocketState::Disconnected)
    }
    pub fn is_connected(&self) -> bool { self.fd() >= 0 }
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
        let text = || unsafe { got(|o| sys::tuya_dp_str_at(h, i, o)) }.unwrap_or_default();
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
                Value::Number(x) if !x.is_finite() => sys::TUYA_ERR_INVAL,
                Value::Number(x) => match CString::new(format!("{:?}", x)) {
                    Ok(c) => unsafe { sys::tuya_write_number(h, *dp, c.as_ptr()) },
                    Err(_) => sys::TUYA_ERR_INVAL,
                },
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
    pub fn status_json(&self) -> Option<String> { unsafe { got(|o| sys::tuya_status_json(self.handle, o)) } }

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
        Ok(check(unsafe { sys::tuya_send(self.handle, data.as_ptr(), data.len() as c_int) }, "send_raw")? as usize)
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
    ///
    /// # Safety
    /// The pointer belongs to this Device and is freed when it is dropped;
    /// it must not be used after that, on two threads at once, or to free
    /// or reconfigure what the Device keeps (its trace, its strings).
    pub unsafe fn raw_handle(&self) -> *mut sys::tuya_device_t { self.handle }

    /// The library's version, "0.2.0".
    pub fn version() -> String {
        unsafe { to_str(sys::tuya_version()) }.unwrap_or_default()
    }
}

impl Drop for Device {
    fn drop(&mut self) {
        if !self.handle.is_null() {
            unsafe { sys::tuya_free(self.handle); }
        }
    }
}
