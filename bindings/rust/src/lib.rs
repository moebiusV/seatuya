// lib.rs -- the Rust binding of libseatuya: the ergonomic layer.
//
// Over seatuya::checked (src/checked.rs), a safe function for every C call
// which tools/genapi makes from api/seatuya.api, itself over seatuya::sys
// (src/sys.rs), every C call with its exact C types.  This file holds no
// unsafe code but raw_handle: it is the types a Rust program wants (Value,
// BTreeMap, closures) over calls that are already checked.  A Device owns its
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

pub mod checked;
pub mod sys;

use std::collections::BTreeMap;
use std::ffi::NulError;
use std::fmt;

use checked::{ConfHandle, DeviceHandle, Opened};

// sys::Err is not brought in: it would hide Result's Err
pub use checked::{Status, StatusError};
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

impl From<StatusError> for Error {
    fn from(e: StatusError) -> Self { Error::Lib(e.to_string()) }
}

impl From<NulError> for StatusError {
    fn from(_: NulError) -> Self { StatusError::new(sys::TUYA_ERR_INVAL, "nul byte in string") }
}

// a handle made, or why not (the handle a failed call left is dropped)
fn made<H>(r: Opened<H>) -> Status<H> { r.map_err(|(e, _)| e) }

// ── Constants ──
pub const MAX_FRAME: usize = sys::TUYA_MAX_FRAME as usize;

impl Protocol {
    /// "3.1", "3.3", "3.4" or "3.5"
    pub fn parse(s: &str) -> Status<Protocol> { checked::protocol_parse(s) }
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
    h: ConfHandle,
}

impl Config {
    /// PATH, or seatuya.conf's usual place with None
    pub fn load(path: Option<&str>) -> Result<Config> { Self::made(ConfHandle::load(path)) }
    pub fn load_tinytuya(path: Option<&str>) -> Result<Config> { Self::made(ConfHandle::load_tinytuya(path)) }

    // a load that could not read the file still leaves a handle, and it holds why
    fn made(r: Opened<ConfHandle>) -> Result<Config> {
        match r {
            Ok(h) => Ok(Config { h }),
            Err((e, Some(h))) => {
                let (_, why) = h.error();
                Err(Error::Lib(if why.is_empty() { e.to_string() } else { why }))
            }
            Err((e, None)) => Err(e.into()),
        }
    }

    /// KEY in [TABLE] (None: tinytuya.json's top level)
    pub fn get(&self, table: Option<&str>, key: &str) -> Option<String> { self.h.get(table, key).ok() }
}

type TraceFn = Box<dyn FnMut(bool, &[u8])>;

// ── Device handle ──
pub struct Device {
    h: DeviceHandle,
}

impl Device {
    /// A handle, not connected.
    pub fn new(p: Protocol) -> Status<Device> {
        let name = checked::protocol_name(p)?;
        Ok(Device { h: made(DeviceHandle::new(&name))? })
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
        self.h.set_credentials(device_id, local_key)
    }

    pub fn connect(&self, host: &str, port: i32) -> Status<()> { self.h.connect(host, port) }

    pub fn disconnect(&self) { self.h.disconnect() }

    pub fn reconnect(&self) -> Status<()> { self.h.reconnect() }

    pub fn host(&self) -> Option<String> { self.h.host().ok() }
    pub fn device_id(&self) -> Option<String> { self.h.id().ok() }
    pub fn local_key(&self) -> Option<String> { self.h.local_key().ok() }
    pub fn protocol(&self) -> Protocol { self.h.protocol().unwrap_or(Protocol::V35) }
    pub fn session(&self) -> SessionState { self.h.session().unwrap_or(SessionState::Invalid) }
    pub fn socket(&self) -> SocketState { self.h.socket().unwrap_or(SocketState::Disconnected) }
    pub fn is_connected(&self) -> bool { self.fd() >= 0 }
    pub fn fd(&self) -> isize { self.h.fd() }
    pub fn errno(&self) -> i32 { self.h.errno() }
    pub fn timeout(&self) -> i32 { self.h.timeout() }

    pub fn set_timeout(&self, ms: i32) -> Status<()> { self.h.set_timeout(ms) }

    pub fn set_retry(&self, limit: i32, delay_ms: i32) -> Status<()> { self.h.set_retry(limit, delay_ms) }

    /// Ask the device for its data points.
    pub fn refresh(&self) -> Status<BTreeMap<u16, Value>> {
        self.h.refresh()?;
        Ok(self.dps())
    }

    /// The data points the last exchange left.
    pub fn dps(&self) -> BTreeMap<u16, Value> {
        (0..self.h.dp_count()).map(|i| (self.h.dp_id_at(i), self.at(i))).collect()
    }

    /// Data point DP, if the last exchange left it.
    pub fn dp(&self, dp: u16) -> Option<Value> {
        let i = self.h.dp_index(dp);
        if i < 0 { None } else { Some(self.at(i)) }
    }

    fn at(&self, i: i32) -> Value {
        let text = || self.h.dp_str_at(i).unwrap_or_default();
        match ValueType::from_i32(self.h.dp_type_at(i)) {
            Some(ValueType::Bool) => Value::Bool(self.h.dp_int_at(i) != 0),
            Some(ValueType::Int) => Value::Int(self.h.dp_int_at(i)),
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
        self.h.write_begin()?;
        for (dp, v) in values {
            let done = match v {
                Value::Bool(b) => self.h.write_bool(*dp, *b as i32),
                Value::Int(n) => self.h.write_int(*dp, *n),
                Value::Number(x) if !x.is_finite() => Err(StatusError::new(sys::TUYA_ERR_INVAL, "not a finite number")),
                Value::Number(x) => self.h.write_number(*dp, &format!("{:?}", x)),
                Value::Str(s) | Value::Json(s) => self.h.write_str(*dp, s),
                Value::None => Err(StatusError::new(sys::TUYA_ERR_INVAL, "no value")),
            };
            if let Err(e) = done {
                self.h.write_abort();
                return Err(e);
            }
        }
        self.h.write_commit()
    }

    pub fn ping(&self) -> Status<()> { self.h.ping() }

    /// The last answer as the device sent it.
    pub fn status_json(&self) -> Option<String> { self.h.status_json().ok() }

    // the lower layers
    pub fn frame_build(&self, cmd: Command, payload: Option<&str>) -> Status<Vec<u8>> {
        let mut f = vec![0u8; MAX_FRAME];
        let n = self.h.frame_build(cmd, payload, &mut f)?;
        f.truncate(n);
        Ok(f)
    }

    pub fn frame_decode(&self, frame: &[u8]) -> Status<()> { self.h.frame_decode(frame) }

    pub fn send_raw(&self, data: &[u8]) -> Status<usize> { self.h.send(data) }

    pub fn recv_frame(&self, minsize: i32) -> Status<Vec<u8>> {
        let mut f = vec![0u8; MAX_FRAME];
        let n = self.h.recv_frame(&mut f, minsize)?;
        f.truncate(n);
        Ok(f)
    }

    /// f(sent, frame) for every frame sent (true) or received; None stops it.
    pub fn trace(&mut self, f: Option<TraceFn>) {
        self.h.set_trace(f.map(|mut f| -> checked::TraceFn { Box::new(move |tx, frame| f(tx != 0, frame)) }));
    }

    /// The raw handle, for seatuya::sys's calls: the layers stay open.
    ///
    /// # Safety
    /// The pointer belongs to this Device and is freed when it is dropped;
    /// it must not be used after that, on two threads at once, or to free
    /// or reconfigure what the Device keeps (its trace, its strings).
    pub unsafe fn raw_handle(&self) -> *mut sys::tuya_device_t { self.h.as_ptr() }

    /// The library's version, "0.2.0".
    pub fn version() -> String { checked::version() }
}
