// checked.rs -- the checked layer of seatuya's Rust binding: seatuya::checked.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Every call of the description as a safe function: strings are &str and
// are copied to C strings (a NUL byte is TUYA_ERR_INVAL), buffers and
// arrays are slices whose lengths are the call's, outputs are returned,
// a status below zero is an Err, a string the library hands out is
// copied before the next call can change it, and a handle is freed when
// it is dropped.  No unsafe is left to the caller.  lib.rs is the
// ergonomic layer over this one; seatuya::sys is the raw layer.
#![allow(dead_code)]

use std::ffi::{CStr, CString};
use std::fmt;
use std::os::raw::{c_char, c_int, c_uchar, c_void};
use std::ptr::{self, NonNull};

use crate::sys;
pub use crate::sys::{Command, Protocol, SessionState, SocketState, ValueType};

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
        let msg = errstr(self.code);
        if self.what.is_empty() { write!(f, "{}", msg) } else { write!(f, "{}: {}", self.what, msg) }
    }
}

impl std::error::Error for StatusError {}

pub type Status<T> = std::result::Result<T, StatusError>;

/// What a call that makes a handle gives: the handle, or why not and the
/// handle it left, if any (a configuration that could not be read holds why).
pub type Opened<H> = std::result::Result<H, (StatusError, Option<H>)>;

fn check(rc: c_int, what: &str) -> Status<c_int> {
    if rc < 0 { Err(StatusError::new(rc, what)) } else { Ok(rc) }
}

// a &str as a C string: a NUL byte inside it is TUYA_ERR_INVAL
fn cstr(s: &str) -> Status<CString> {
    CString::new(s).map_err(|_| StatusError::new(sys::TUYA_ERR_INVAL, "nul byte in string"))
}

// a length for C: it must fit an int
fn clen(n: usize) -> Status<c_int> {
    c_int::try_from(n).map_err(|_| StatusError::new(sys::TUYA_ERR_INVAL, "too long"))
}

// a string the library returned, copied; NULL is ""
fn copy(p: *const c_char) -> String {
    if p.is_null() { return String::new(); }
    unsafe { CStr::from_ptr(p) }.to_string_lossy().into_owned()
}

/// told of each frame sent or received
pub type TraceFn = Box<dyn FnMut(i32, &[u8])>;

unsafe extern "C" fn tramp_trace_fn(ctx: *mut c_void, tx: c_int, buf: *const c_uchar, len: c_int) {
    if ctx.is_null() { return; }
    let f = &mut *(ctx as *mut TraceFn);
    let buf = if buf.is_null() || len < 0 { &[][..] } else { std::slice::from_raw_parts(buf, len as usize) };
    // a panic must not unwind into C: it ends this call, nothing more
    let _ = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| f(tx, buf)));
}

/// tuya_device_t: owns the C handle and frees it when dropped.  One thread at a
/// time: it is neither Send nor Sync.
pub struct DeviceHandle {
    p: NonNull<sys::tuya_device_t>,
    keep_set_trace: Option<Box<TraceFn>>,
}

impl DeviceHandle {
    fn from_raw(p: NonNull<sys::tuya_device_t>) -> Self {
        DeviceHandle {
            p,
            keep_set_trace: None,
        }
    }

    /// The raw pointer, for seatuya::sys's calls.  It belongs to this handle:
    /// using it after the handle is dropped, on two threads, or to free what
    /// the handle keeps is the caller's to answer for.
    pub fn as_ptr(&self) -> *mut sys::tuya_device_t { self.p.as_ptr() }

    /// a new handle, not connected, into *out
    pub fn new(version: &str) -> Opened<Self> {
        let mut o_out: *mut sys::tuya_device_t = ptr::null_mut();
        let c_version = cstr(version).map_err(|e| (e, None))?;
        let rc = unsafe { sys::tuya_new(&mut o_out, c_version.as_ptr()) };
        let h = NonNull::new(o_out).map(|p| DeviceHandle::from_raw(p));
        match (check(rc, "new"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "new"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// a new handle into *out, its credentials set, connected and negotiated
    pub fn open(device_id: &str, host: &str, local_key: &str, version: &str) -> Opened<Self> {
        let mut o_out: *mut sys::tuya_device_t = ptr::null_mut();
        let c_device_id = cstr(device_id).map_err(|e| (e, None))?;
        let c_host = cstr(host).map_err(|e| (e, None))?;
        let c_local_key = cstr(local_key).map_err(|e| (e, None))?;
        let c_version = cstr(version).map_err(|e| (e, None))?;
        let rc = unsafe { sys::tuya_open(&mut o_out, c_device_id.as_ptr(), c_host.as_ptr(), c_local_key.as_ptr(), c_version.as_ptr()) };
        let h = NonNull::new(o_out).map(|p| DeviceHandle::from_raw(p));
        match (check(rc, "open"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "open"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// change the protocol of a handle that is not connected
    pub fn set_protocol(&self, version: &str) -> Status<()> {
        let c_version = cstr(version)?;
        let _ = check(unsafe { sys::tuya_set_protocol(self.p.as_ptr(), c_version.as_ptr()) }, "set_protocol")?;
        Ok(())
    }

    /// set a handle's protocol and device22 from what is known of the product
    pub fn overlay_apply(&self, product_id: Option<&str>, config_stem: Option<&str>) -> Status<()> {
        let c_product_id = product_id.map(cstr).transpose()?;
        let c_config_stem = config_stem.map(cstr).transpose()?;
        let _ = check(unsafe { sys::tuya_overlay_apply(self.p.as_ptr(), c_product_id.as_ref().map_or(ptr::null(), |c| c.as_ptr()), c_config_stem.as_ref().map_or(ptr::null(), |c| c.as_ptr())) }, "overlay_apply")?;
        Ok(())
    }

    /// set the device id and local key
    pub fn set_credentials(&self, device_id: &str, local_key: &str) -> Status<()> {
        let c_device_id = cstr(device_id)?;
        let c_local_key = cstr(local_key)?;
        let _ = check(unsafe { sys::tuya_set_credentials(self.p.as_ptr(), c_device_id.as_ptr(), c_local_key.as_ptr()) }, "set_credentials")?;
        Ok(())
    }

    /// the device id, into *out
    pub fn id(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_device_id(self.p.as_ptr(), &mut o_out) }, "id")?;
        Ok(copy(o_out))
    }

    /// the local key, into *out
    pub fn local_key(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_local_key(self.p.as_ptr(), &mut o_out) }, "local_key")?;
        Ok(copy(o_out))
    }

    /// the host it connects to, into *out
    pub fn host(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_host(self.p.as_ptr(), &mut o_out) }, "host")?;
        Ok(copy(o_out))
    }

    /// the protocol version
    pub fn protocol(&self) -> Option<Protocol> {
        Protocol::from_i32(unsafe { sys::tuya_protocol(self.p.as_ptr()) })
    }

    /// the state of the session
    pub fn session(&self) -> Option<SessionState> {
        SessionState::from_i32(unsafe { sys::tuya_session(self.p.as_ptr()) })
    }

    /// the state of the socket
    pub fn socket(&self) -> Option<SocketState> {
        SocketState::from_i32(unsafe { sys::tuya_socket(self.p.as_ptr()) })
    }

    /// the status code of the handle's last failing call, TUYA_OK when it succeeded
    pub fn errno(&self) -> i32 {
        unsafe { sys::tuya_errno(self.p.as_ptr()) }
    }

    /// connect to a host and port and negotiate the session
    pub fn connect(&self, host: &str, port: i32) -> Status<()> {
        let c_host = cstr(host)?;
        let _ = check(unsafe { sys::tuya_connect(self.p.as_ptr(), c_host.as_ptr(), port) }, "connect")?;
        Ok(())
    }

    /// carry on a non-blocking connect
    pub fn connect_resume(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_connect_resume(self.p.as_ptr()) }, "connect_resume")?;
        Ok(())
    }

    /// close the connection
    pub fn disconnect(&self) -> () {
        unsafe { sys::tuya_disconnect(self.p.as_ptr()) }
    }

    /// reconnect to the same host, with a status code
    pub fn reconnect(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_reconnect(self.p.as_ptr()) }, "reconnect")?;
        Ok(())
    }

    /// the socket, for an event loop; -1 when not connected
    pub fn fd(&self) -> isize {
        unsafe { sys::tuya_fd(self.p.as_ptr()) }
    }

    /// the deadline of a round trip, in milliseconds
    pub fn set_timeout(&self, ms: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_set_timeout(self.p.as_ptr(), ms) }, "set_timeout")?;
        Ok(())
    }

    /// how often, and how far apart, a failed exchange is retried
    pub fn set_retry(&self, limit: i32, delay_ms: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_set_retry(self.p.as_ptr(), limit, delay_ms) }, "set_retry")?;
        Ok(())
    }

    /// the deadline of a round trip, in milliseconds
    pub fn timeout(&self) -> i32 {
        unsafe { sys::tuya_timeout(self.p.as_ptr()) }
    }

    /// how often a failed exchange is retried
    pub fn retry_limit(&self) -> i32 {
        unsafe { sys::tuya_retry_limit(self.p.as_ptr()) }
    }

    /// the milliseconds between retries
    pub fn retry_delay(&self) -> i32 {
        unsafe { sys::tuya_retry_delay(self.p.as_ptr()) }
    }

    /// non-blocking mode on (1) or off (0)
    pub fn set_nonblocking(&self, enable: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_set_nonblocking(self.p.as_ptr(), enable) }, "set_nonblocking")?;
        Ok(())
    }

    /// the data points a device22 status query asks for
    pub fn set_poll_dps(&self, dps: &[u16]) -> Status<()> {
        let n_dps = clen(dps.len())?;
        let _ = check(unsafe { sys::tuya_set_poll_dps(self.p.as_ptr(), dps.as_ptr(), n_dps) }, "set_poll_dps")?;
        Ok(())
    }

    /// poll the data points named (device22 mode), or stop with NULL
    pub fn set_device22(&self, null_dps_json: Option<&str>) -> Status<()> {
        let c_null_dps_json = null_dps_json.map(cstr).transpose()?;
        unsafe { sys::tuya_set_device22(self.p.as_ptr(), c_null_dps_json.as_ref().map_or(ptr::null(), |c| c.as_ptr())) };
        Ok(())
    }

    /// whether device22 mode is on
    pub fn is_device22(&self) -> bool {
        unsafe { sys::tuya_is_device22(self.p.as_ptr()) }
    }

    /// ask the device for its data points and keep them on the handle
    pub fn refresh(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_refresh(self.p.as_ptr()) }, "refresh")?;
        Ok(())
    }

    /// a heartbeat: whether the device answers
    pub fn ping(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_ping(self.p.as_ptr()) }, "ping")?;
        Ok(())
    }

    /// how many data points the handle holds
    pub fn dp_count(&self) -> i32 {
        unsafe { sys::tuya_dp_count(self.p.as_ptr()) }
    }

    /// the position of data point dp, or -1
    pub fn dp_index(&self, dp: u16) -> i32 {
        unsafe { sys::tuya_dp_index(self.p.as_ptr(), dp) }
    }

    /// the id of the data point at position i
    pub fn dp_id_at(&self, i: i32) -> u16 {
        unsafe { sys::tuya_dp_id_at(self.p.as_ptr(), i) }
    }

    /// the kind of the value at position i, enum tuya_value_type
    pub fn dp_type_at(&self, i: i32) -> i32 {
        unsafe { sys::tuya_dp_type_at(self.p.as_ptr(), i) }
    }

    /// the value at position i, a bool or int
    pub fn dp_int_at(&self, i: i32) -> i32 {
        unsafe { sys::tuya_dp_int_at(self.p.as_ptr(), i) }
    }

    /// the value at position i as text, into *out
    pub fn dp_str_at(&self, i: i32) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_dp_str_at(self.p.as_ptr(), i, &mut o_out) }, "dp_str_at")?;
        Ok(copy(o_out))
    }

    /// the data points as the device sent them, JSON, into *out
    pub fn status_json(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_status_json(self.p.as_ptr(), &mut o_out) }, "status_json")?;
        Ok(copy(o_out))
    }

    /// open a batch of writes
    pub fn write_begin(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_write_begin(self.p.as_ptr()) }, "write_begin")?;
        Ok(())
    }

    /// add a bool (0 or 1) to the batch
    pub fn write_bool(&self, dp: u16, value: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_write_bool(self.p.as_ptr(), dp, value) }, "write_bool")?;
        Ok(())
    }

    /// add an integer to the batch
    pub fn write_int(&self, dp: u16, value: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_write_int(self.p.as_ptr(), dp, value) }, "write_int")?;
        Ok(())
    }

    /// add a string to the batch
    pub fn write_str(&self, dp: u16, value: &str) -> Status<()> {
        let c_value = cstr(value)?;
        let _ = check(unsafe { sys::tuya_write_str(self.p.as_ptr(), dp, c_value.as_ptr()) }, "write_str")?;
        Ok(())
    }

    /// add a number, given as text, to the batch
    pub fn write_number(&self, dp: u16, text: &str) -> Status<()> {
        let c_text = cstr(text)?;
        let _ = check(unsafe { sys::tuya_write_number(self.p.as_ptr(), dp, c_text.as_ptr()) }, "write_number")?;
        Ok(())
    }

    /// send the batch in one frame and keep the answer
    pub fn write_commit(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_write_commit(self.p.as_ptr()) }, "write_commit")?;
        Ok(())
    }

    /// drop the batch
    pub fn write_abort(&self) -> () {
        unsafe { sys::tuya_write_abort(self.p.as_ptr()) }
    }

    /// write one bool (0 or 1)
    pub fn set_bool(&self, dp: u16, value: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_set_bool(self.p.as_ptr(), dp, value) }, "set_bool")?;
        Ok(())
    }

    /// write one integer
    pub fn set_int(&self, dp: u16, value: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_set_int(self.p.as_ptr(), dp, value) }, "set_int")?;
        Ok(())
    }

    /// write one string
    pub fn set_str(&self, dp: u16, value: &str) -> Status<()> {
        let c_value = cstr(value)?;
        let _ = check(unsafe { sys::tuya_set_str(self.p.as_ptr(), dp, c_value.as_ptr()) }, "set_str")?;
        Ok(())
    }

    /// write one number, given as text
    pub fn set_number(&self, dp: u16, text: &str) -> Status<()> {
        let c_text = cstr(text)?;
        let _ = check(unsafe { sys::tuya_set_number(self.p.as_ptr(), dp, c_text.as_ptr()) }, "set_number")?;
        Ok(())
    }

    /// an encrypted frame for a command, into the caller's buffer
    pub fn frame_build(&self, cmd: Command, payload: Option<&str>, out: &mut [u8]) -> Status<usize> {
        let c_payload = payload.map(cstr).transpose()?;
        let n_out = clen(out.len())?;
        let n = check(unsafe { sys::tuya_frame_build(self.p.as_ptr(), cmd as c_int, c_payload.as_ref().map_or(ptr::null(), |c| c.as_ptr()), out.as_mut_ptr(), n_out) }, "frame_build")?;
        Ok(n as usize)
    }

    /// decrypt a received frame and keep its data points
    pub fn frame_decode(&self, r#in: &[u8]) -> Status<()> {
        let n_in = clen(r#in.len())?;
        let _ = check(unsafe { sys::tuya_frame_decode(self.p.as_ptr(), r#in.as_ptr(), n_in) }, "frame_decode")?;
        Ok(())
    }

    /// send bytes as they are
    pub fn send(&self, buf: &[u8]) -> Status<usize> {
        let n_buf = clen(buf.len())?;
        let n = check(unsafe { sys::tuya_send(self.p.as_ptr(), buf.as_ptr(), n_buf) }, "send")?;
        Ok(n as usize)
    }

    /// receive what bytes there are
    pub fn recv(&self, buf: &mut [u8]) -> Status<usize> {
        let n_buf = clen(buf.len())?;
        let n = check(unsafe { sys::tuya_recv(self.p.as_ptr(), buf.as_mut_ptr(), n_buf) }, "recv")?;
        Ok(n as usize)
    }

    /// receive one whole frame
    pub fn recv_frame(&self, buf: &mut [u8], minsize: i32) -> Status<usize> {
        let n_buf = clen(buf.len())?;
        let n = check(unsafe { sys::tuya_recv_frame(self.p.as_ptr(), buf.as_mut_ptr(), n_buf, minsize) }, "recv_frame")?;
        Ok(n as usize)
    }

    /// 1 when a receive would not wait
    pub fn readable(&self) -> i32 {
        unsafe { sys::tuya_readable(self.p.as_ptr()) }
    }

    /// 1 when a send would not wait
    pub fn writable(&self) -> i32 {
        unsafe { sys::tuya_writable(self.p.as_ptr()) }
    }

    /// a function told of every frame, for debugging
    pub fn set_trace(&mut self, f: Option<TraceFn>) -> () {
        match f {
            Some(f) => {
                let mut b: Box<TraceFn> = Box::new(f);
                let ctx = &mut *b as *mut TraceFn as *mut c_void;
                unsafe { sys::tuya_set_trace(self.p.as_ptr(), Some(tramp_trace_fn), ctx) };
                self.keep_set_trace = Some(b);
            }
            None => {
                let ctx: *mut c_void = ptr::null_mut();
                unsafe { sys::tuya_set_trace(self.p.as_ptr(), None, ctx) };
                self.keep_set_trace = None;
            }
        }
    }

    /// connect to a host and port without the handshake
    pub fn connect_tcp(&self, host: &str, port: i32) -> Status<()> {
        let c_host = cstr(host)?;
        let _ = check(unsafe { sys::tuya_connect_tcp(self.p.as_ptr(), c_host.as_ptr(), port) }, "connect_tcp")?;
        Ok(())
    }

    /// send the handshake's opening frame
    pub fn session_begin(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_session_begin(self.p.as_ptr()) }, "session_begin")?;
        Ok(())
    }

    /// check the device's answer and send the closing frame
    pub fn session_end(&self, r#in: &[u8]) -> Status<()> {
        let n_in = clen(r#in.len())?;
        let _ = check(unsafe { sys::tuya_session_end(self.p.as_ptr(), r#in.as_ptr(), n_in) }, "session_end")?;
        Ok(())
    }

    /// set a device's model, by stem or product id
    pub fn set_model(&self, stem_or_product: &str) -> Status<()> {
        let c_stem_or_product = cstr(stem_or_product)?;
        let _ = check(unsafe { sys::tuya_set_model(self.p.as_ptr(), c_stem_or_product.as_ptr()) }, "set_model")?;
        Ok(())
    }

    /// the stem of the model a product id would get on this device, into *out
    pub fn match_model(&self, product_id: &str) -> Status<String> {
        let c_product_id = cstr(product_id)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_match_model(self.p.as_ptr(), c_product_id.as_ptr(), &mut o_out) }, "match_model")?;
        Ok(copy(o_out))
    }

    /// the stem of a device's model, into *out
    pub fn model(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_device_model(self.p.as_ptr(), &mut o_out) }, "model")?;
        Ok(copy(o_out))
    }

    /// how many entities a device's model has
    pub fn entity_count(&self) -> Status<usize> {
        let n = check(unsafe { sys::tuya_entity_count(self.p.as_ptr()) }, "entity_count")?;
        Ok(n as usize)
    }

    /// the key of the Ith entity, into *out
    pub fn entity_at(&self, i: i32) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_entity_at(self.p.as_ptr(), i, &mut o_out) }, "entity_at")?;
        Ok(copy(o_out))
    }

    /// a fact about an entity, into *out
    pub fn entity_info(&self, ent: &str, key: &str) -> Status<String> {
        let c_ent = cstr(ent)?;
        let c_key = cstr(key)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_entity_info(self.p.as_ptr(), c_ent.as_ptr(), c_key.as_ptr(), &mut o_out) }, "entity_info")?;
        Ok(copy(o_out))
    }

    /// how many properties an entity has
    pub fn prop_count(&self, ent: &str) -> Status<usize> {
        let c_ent = cstr(ent)?;
        let n = check(unsafe { sys::tuya_prop_count(self.p.as_ptr(), c_ent.as_ptr()) }, "prop_count")?;
        Ok(n as usize)
    }

    /// the name of the Ith property of an entity, into *out
    pub fn prop_at(&self, ent: &str, i: i32) -> Status<String> {
        let c_ent = cstr(ent)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_prop_at(self.p.as_ptr(), c_ent.as_ptr(), i, &mut o_out) }, "prop_at")?;
        Ok(copy(o_out))
    }

    /// a fact about a property, into *out
    pub fn prop_info(&self, ent: &str, prop: &str, key: &str) -> Status<String> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let c_key = cstr(key)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_prop_info(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), c_key.as_ptr(), &mut o_out) }, "prop_info")?;
        Ok(copy(o_out))
    }

    /// the value of a property, into *out
    pub fn get(&self, ent: &str, prop: &str) -> Status<String> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_get(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), &mut o_out) }, "get")?;
        Ok(copy(o_out))
    }

    /// set a property to a value, by the rules of the model
    pub fn set(&self, ent: &str, prop: &str, value: &str) -> Status<()> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let c_value = cstr(value)?;
        let _ = check(unsafe { sys::tuya_set(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), c_value.as_ptr()) }, "set")?;
        Ok(())
    }

    /// the ID=JSON lines tuya_set would write, into *out; writes nothing
    pub fn set_preview(&self, ent: &str, prop: &str, value: &str) -> Status<String> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let c_value = cstr(value)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_set_preview(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), c_value.as_ptr(), &mut o_out) }, "set_preview")?;
        Ok(copy(o_out))
    }

    /// why the last entity call failed, into *out
    pub fn entity_error(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_entity_error(self.p.as_ptr(), &mut o_out) }, "entity_error")?;
        Ok(copy(o_out))
    }

    /// TUYA_OK when a property has a value now
    pub fn prop_has_value(&self, ent: &str, prop: &str) -> Status<()> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let _ = check(unsafe { sys::tuya_prop_has_value(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr()) }, "prop_has_value")?;
        Ok(())
    }

    /// a property's value as an int (0 when it has none)
    pub fn prop_int(&self, ent: &str, prop: &str) -> Status<i32> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        Ok(unsafe { sys::tuya_prop_int(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr()) })
    }

    /// a property's value as a double (0 when it has none)
    pub fn prop_float(&self, ent: &str, prop: &str) -> Status<f64> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        Ok(unsafe { sys::tuya_prop_float(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr()) })
    }

    /// a property's value as 0 or 1 (0 when it has none)
    pub fn prop_bool(&self, ent: &str, prop: &str) -> Status<i32> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        Ok(unsafe { sys::tuya_prop_bool(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr()) })
    }

    /// set a property to an int, by the rules of the model
    pub fn prop_set_int(&self, ent: &str, prop: &str, value: i32) -> Status<()> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let _ = check(unsafe { sys::tuya_prop_set_int(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), value) }, "prop_set_int")?;
        Ok(())
    }

    /// set a property to a double, by the rules of the model
    pub fn prop_set_float(&self, ent: &str, prop: &str, value: f64) -> Status<()> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let _ = check(unsafe { sys::tuya_prop_set_float(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), value) }, "prop_set_float")?;
        Ok(())
    }

    /// set a property to 0 or 1, by the rules of the model
    pub fn prop_set_bool(&self, ent: &str, prop: &str, value: i32) -> Status<()> {
        let c_ent = cstr(ent)?;
        let c_prop = cstr(prop)?;
        let _ = check(unsafe { sys::tuya_prop_set_bool(self.p.as_ptr(), c_ent.as_ptr(), c_prop.as_ptr(), value) }, "prop_set_bool")?;
        Ok(())
    }
}

impl Drop for DeviceHandle {
    fn drop(&mut self) { unsafe { sys::tuya_free(self.p.as_ptr()) } }
}

/// tuya_conf_t: owns the C handle and frees it when dropped.  One thread at a
/// time: it is neither Send nor Sync.
pub struct ConfHandle {
    p: NonNull<sys::tuya_conf_t>,
}

impl ConfHandle {
    fn from_raw(p: NonNull<sys::tuya_conf_t>) -> Self {
        ConfHandle {
            p,
        }
    }

    /// The raw pointer, for seatuya::sys's calls.  It belongs to this handle:
    /// using it after the handle is dropped, on two threads, or to free what
    /// the handle keeps is the caller's to answer for.
    pub fn as_ptr(&self) -> *mut sys::tuya_conf_t { self.p.as_ptr() }

    /// read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
    pub fn load(path: Option<&str>) -> Opened<Self> {
        let c_path = path.map(cstr).transpose().map_err(|e| (e, None))?;
        let mut o_out: *mut sys::tuya_conf_t = ptr::null_mut();
        let rc = unsafe { sys::tuya_conf_load(c_path.as_ref().map_or(ptr::null(), |c| c.as_ptr()), &mut o_out) };
        let h = NonNull::new(o_out).map(|p| ConfHandle::from_raw(p));
        match (check(rc, "load"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "load"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
    pub fn load_tinytuya(path: Option<&str>) -> Opened<Self> {
        let c_path = path.map(cstr).transpose().map_err(|e| (e, None))?;
        let mut o_out: *mut sys::tuya_conf_t = ptr::null_mut();
        let rc = unsafe { sys::tuya_conf_load_tinytuya(c_path.as_ref().map_or(ptr::null(), |c| c.as_ptr()), &mut o_out) };
        let h = NonNull::new(o_out).map(|p| ConfHandle::from_raw(p));
        match (check(rc, "load_tinytuya"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "load_tinytuya"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// why the file was not read: the code, and the words into *out
    pub fn error(&self) -> (i32, String) {
        let mut o_out: *const c_char = ptr::null();
        let v = unsafe { sys::tuya_conf_error(self.p.as_ptr(), &mut o_out) };
        (v, copy(o_out))
    }

    /// the value of KEY in [TABLE], into *out
    pub fn get(&self, table: Option<&str>, key: &str) -> Status<String> {
        let c_table = table.map(cstr).transpose()?;
        let c_key = cstr(key)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_conf_get(self.p.as_ptr(), c_table.as_ref().map_or(ptr::null(), |c| c.as_ptr()), c_key.as_ptr(), &mut o_out) }, "get")?;
        Ok(copy(o_out))
    }
}

impl Drop for ConfHandle {
    fn drop(&mut self) { unsafe { sys::tuya_conf_free(self.p.as_ptr()) } }
}

/// tuya_obj_t: owns the C handle and frees it when dropped.  One thread at a
/// time: it is neither Send nor Sync.
pub struct ObjHandle {
    p: NonNull<sys::tuya_obj_t>,
}

impl ObjHandle {
    fn from_raw(p: NonNull<sys::tuya_obj_t>) -> Self {
        ObjHandle {
            p,
        }
    }

    /// The raw pointer, for seatuya::sys's calls.  It belongs to this handle:
    /// using it after the handle is dropped, on two threads, or to free what
    /// the handle keeps is the caller's to answer for.
    pub fn as_ptr(&self) -> *mut sys::tuya_obj_t { self.p.as_ptr() }

    /// an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
    pub fn open(dev: &DeviceHandle) -> Opened<Self> {
        let mut o_out: *mut sys::tuya_obj_t = ptr::null_mut();
        let rc = unsafe { sys::tuya_obj_open(dev.p.as_ptr(), &mut o_out) };
        let h = NonNull::new(o_out).map(|p| ObjHandle::from_raw(p));
        match (check(rc, "open"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "open"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// obj role dp (seatuya_class(3))
    pub fn role_dp(&self, role: &str) -> Status<i32> {
        let c_role = cstr(role)?;
        Ok(unsafe { sys::tuya_obj_role_dp(self.p.as_ptr(), c_role.as_ptr()) })
    }

    /// obj has role (seatuya_class(3))
    pub fn has_role(&self, role: &str) -> Status<i32> {
        let c_role = cstr(role)?;
        Ok(unsafe { sys::tuya_obj_has_role(self.p.as_ptr(), c_role.as_ptr()) })
    }

    /// is (seatuya_class(3))
    pub fn is(&self, stem: &str) -> Status<i32> {
        let c_stem = cstr(stem)?;
        Ok(unsafe { sys::tuya_is(self.p.as_ptr(), c_stem.as_ptr()) })
    }

    /// obj get num (seatuya_class(3))
    pub fn get_num(&self, role: &str) -> Status<f64> {
        let c_role = cstr(role)?;
        Ok(unsafe { sys::tuya_obj_get_num(self.p.as_ptr(), c_role.as_ptr()) })
    }

    /// obj get bool (seatuya_class(3))
    pub fn get_bool(&self, role: &str) -> Status<i32> {
        let c_role = cstr(role)?;
        Ok(unsafe { sys::tuya_obj_get_bool(self.p.as_ptr(), c_role.as_ptr()) })
    }

    /// switchable on (seatuya_class(3))
    pub fn switchable_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_switchable_on(self.p.as_ptr()) }, "switchable_on")?;
        Ok(())
    }

    /// switchable off (seatuya_class(3))
    pub fn switchable_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_switchable_off(self.p.as_ptr()) }, "switchable_off")?;
        Ok(())
    }

    /// switchable toggle (seatuya_class(3))
    pub fn switchable_toggle(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_switchable_toggle(self.p.as_ptr()) }, "switchable_toggle")?;
        Ok(())
    }

    /// switchable is on (seatuya_class(3))
    pub fn switchable_is_on(&self) -> i32 {
        unsafe { sys::tuya_switchable_is_on(self.p.as_ptr()) }
    }

    /// dimmable set percent (seatuya_class(3))
    pub fn dimmable_set_percent(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_dimmable_set_percent(self.p.as_ptr(), pct) }, "dimmable_set_percent")?;
        Ok(())
    }

    /// dimmable get percent (seatuya_class(3))
    pub fn dimmable_get_percent(&self) -> i32 {
        unsafe { sys::tuya_dimmable_get_percent(self.p.as_ptr()) }
    }

    /// mode set (seatuya_class(3))
    pub fn mode_set(&self, role: &str, mode: &str) -> Status<()> {
        let c_role = cstr(role)?;
        let c_mode = cstr(mode)?;
        let _ = check(unsafe { sys::tuya_mode_set(self.p.as_ptr(), c_role.as_ptr(), c_mode.as_ptr()) }, "mode_set")?;
        Ok(())
    }

    /// climate set temp (seatuya_class(3))
    pub fn climate_set_temp(&self, celsius: f64) -> Status<()> {
        let _ = check(unsafe { sys::tuya_climate_set_temp(self.p.as_ptr(), celsius) }, "climate_set_temp")?;
        Ok(())
    }

    /// climate get temp (seatuya_class(3))
    pub fn climate_get_temp(&self) -> f64 {
        unsafe { sys::tuya_climate_get_temp(self.p.as_ptr()) }
    }

    /// climate set mode (seatuya_class(3))
    pub fn climate_set_mode(&self, mode: &str) -> Status<()> {
        let c_mode = cstr(mode)?;
        let _ = check(unsafe { sys::tuya_climate_set_mode(self.p.as_ptr(), c_mode.as_ptr()) }, "climate_set_mode")?;
        Ok(())
    }

    /// climate set preset (seatuya_class(3))
    pub fn climate_set_preset(&self, preset: &str) -> Status<()> {
        let c_preset = cstr(preset)?;
        let _ = check(unsafe { sys::tuya_climate_set_preset(self.p.as_ptr(), c_preset.as_ptr()) }, "climate_set_preset")?;
        Ok(())
    }

    /// bulb on (seatuya_class(3))
    pub fn bulb_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_bulb_on(self.p.as_ptr()) }, "bulb_on")?;
        Ok(())
    }

    /// bulb off (seatuya_class(3))
    pub fn bulb_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_bulb_off(self.p.as_ptr()) }, "bulb_off")?;
        Ok(())
    }

    /// bulb set brightness (seatuya_class(3))
    pub fn bulb_set_brightness(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_bulb_set_brightness(self.p.as_ptr(), pct) }, "bulb_set_brightness")?;
        Ok(())
    }

    /// bulb set color temp (seatuya_class(3))
    pub fn bulb_set_color_temp(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_bulb_set_color_temp(self.p.as_ptr(), pct) }, "bulb_set_color_temp")?;
        Ok(())
    }

    /// outlet on (seatuya_class(3))
    pub fn outlet_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_outlet_on(self.p.as_ptr()) }, "outlet_on")?;
        Ok(())
    }

    /// outlet off (seatuya_class(3))
    pub fn outlet_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_outlet_off(self.p.as_ptr()) }, "outlet_off")?;
        Ok(())
    }

    /// outlet power w (seatuya_class(3))
    pub fn outlet_power_w(&self) -> f64 {
        unsafe { sys::tuya_outlet_power_w(self.p.as_ptr()) }
    }

    /// outlet energy kwh (seatuya_class(3))
    pub fn outlet_energy_kwh(&self) -> f64 {
        unsafe { sys::tuya_outlet_energy_kwh(self.p.as_ptr()) }
    }

    /// cover open (seatuya_class(3))
    pub fn cover_open(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_cover_open(self.p.as_ptr()) }, "cover_open")?;
        Ok(())
    }

    /// cover close (seatuya_class(3))
    pub fn cover_close(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_cover_close(self.p.as_ptr()) }, "cover_close")?;
        Ok(())
    }

    /// cover stop (seatuya_class(3))
    pub fn cover_stop(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_cover_stop(self.p.as_ptr()) }, "cover_stop")?;
        Ok(())
    }

    /// cover set position (seatuya_class(3))
    pub fn cover_set_position(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_cover_set_position(self.p.as_ptr(), pct) }, "cover_set_position")?;
        Ok(())
    }

    /// cover get position (seatuya_class(3))
    pub fn cover_get_position(&self) -> i32 {
        unsafe { sys::tuya_cover_get_position(self.p.as_ptr()) }
    }

    /// fan on (seatuya_class(3))
    pub fn fan_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_fan_on(self.p.as_ptr()) }, "fan_on")?;
        Ok(())
    }

    /// fan off (seatuya_class(3))
    pub fn fan_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_fan_off(self.p.as_ptr()) }, "fan_off")?;
        Ok(())
    }

    /// fan set speed (seatuya_class(3))
    pub fn fan_set_speed(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_fan_set_speed(self.p.as_ptr(), pct) }, "fan_set_speed")?;
        Ok(())
    }

    /// fan set preset (seatuya_class(3))
    pub fn fan_set_preset(&self, preset: &str) -> Status<()> {
        let c_preset = cstr(preset)?;
        let _ = check(unsafe { sys::tuya_fan_set_preset(self.p.as_ptr(), c_preset.as_ptr()) }, "fan_set_preset")?;
        Ok(())
    }

    /// humidifier on (seatuya_class(3))
    pub fn humidifier_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_humidifier_on(self.p.as_ptr()) }, "humidifier_on")?;
        Ok(())
    }

    /// humidifier off (seatuya_class(3))
    pub fn humidifier_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_humidifier_off(self.p.as_ptr()) }, "humidifier_off")?;
        Ok(())
    }

    /// humidifier set target (seatuya_class(3))
    pub fn humidifier_set_target(&self, rh: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_humidifier_set_target(self.p.as_ptr(), rh) }, "humidifier_set_target")?;
        Ok(())
    }

    /// humidifier set mode (seatuya_class(3))
    pub fn humidifier_set_mode(&self, mode: &str) -> Status<()> {
        let c_mode = cstr(mode)?;
        let _ = check(unsafe { sys::tuya_humidifier_set_mode(self.p.as_ptr(), c_mode.as_ptr()) }, "humidifier_set_mode")?;
        Ok(())
    }

    /// vacuum start (seatuya_class(3))
    pub fn vacuum_start(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_vacuum_start(self.p.as_ptr()) }, "vacuum_start")?;
        Ok(())
    }

    /// vacuum stop (seatuya_class(3))
    pub fn vacuum_stop(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_vacuum_stop(self.p.as_ptr()) }, "vacuum_stop")?;
        Ok(())
    }

    /// vacuum return to base (seatuya_class(3))
    pub fn vacuum_return_to_base(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_vacuum_return_to_base(self.p.as_ptr()) }, "vacuum_return_to_base")?;
        Ok(())
    }

    /// lock unlock (seatuya_class(3))
    pub fn lock_unlock(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_lock_unlock(self.p.as_ptr()) }, "lock_unlock")?;
        Ok(())
    }

    /// lock is locked (seatuya_class(3))
    pub fn lock_is_locked(&self) -> i32 {
        unsafe { sys::tuya_lock_is_locked(self.p.as_ptr()) }
    }

    /// water heater on (seatuya_class(3))
    pub fn water_heater_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_water_heater_on(self.p.as_ptr()) }, "water_heater_on")?;
        Ok(())
    }

    /// water heater off (seatuya_class(3))
    pub fn water_heater_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_water_heater_off(self.p.as_ptr()) }, "water_heater_off")?;
        Ok(())
    }

    /// water heater set temp (seatuya_class(3))
    pub fn water_heater_set_temp(&self, celsius: f64) -> Status<()> {
        let _ = check(unsafe { sys::tuya_water_heater_set_temp(self.p.as_ptr(), celsius) }, "water_heater_set_temp")?;
        Ok(())
    }

    /// water heater get temp (seatuya_class(3))
    pub fn water_heater_get_temp(&self) -> f64 {
        unsafe { sys::tuya_water_heater_get_temp(self.p.as_ptr()) }
    }

    /// valve open (seatuya_class(3))
    pub fn valve_open(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_valve_open(self.p.as_ptr()) }, "valve_open")?;
        Ok(())
    }

    /// valve close (seatuya_class(3))
    pub fn valve_close(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_valve_close(self.p.as_ptr()) }, "valve_close")?;
        Ok(())
    }

    /// siren on (seatuya_class(3))
    pub fn siren_on(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_siren_on(self.p.as_ptr()) }, "siren_on")?;
        Ok(())
    }

    /// siren off (seatuya_class(3))
    pub fn siren_off(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_siren_off(self.p.as_ptr()) }, "siren_off")?;
        Ok(())
    }

    /// siren set volume (seatuya_class(3))
    pub fn siren_set_volume(&self, pct: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_siren_set_volume(self.p.as_ptr(), pct) }, "siren_set_volume")?;
        Ok(())
    }

    /// siren set tone (seatuya_class(3))
    pub fn siren_set_tone(&self, tone: &str) -> Status<()> {
        let c_tone = cstr(tone)?;
        let _ = check(unsafe { sys::tuya_siren_set_tone(self.p.as_ptr(), c_tone.as_ptr()) }, "siren_set_tone")?;
        Ok(())
    }
}

impl Drop for ObjHandle {
    fn drop(&mut self) { unsafe { sys::tuya_obj_free(self.p.as_ptr()) } }
}

/// tuya_cloud_t: owns the C handle and frees it when dropped.  One thread at a
/// time: it is neither Send nor Sync.
pub struct CloudHandle {
    p: NonNull<sys::tuya_cloud_t>,
}

impl CloudHandle {
    fn from_raw(p: NonNull<sys::tuya_cloud_t>) -> Self {
        CloudHandle {
            p,
        }
    }

    /// The raw pointer, for seatuya::sys's calls.  It belongs to this handle:
    /// using it after the handle is dropped, on two threads, or to free what
    /// the handle keeps is the caller's to answer for.
    pub fn as_ptr(&self) -> *mut sys::tuya_cloud_t { self.p.as_ptr() }

    /// a client of the Tuya cloud's OpenAPI, a handle into *out
    pub fn new(region: Option<&str>, key: Option<&str>, secret: Option<&str>) -> Opened<Self> {
        let c_region = region.map(cstr).transpose().map_err(|e| (e, None))?;
        let c_key = key.map(cstr).transpose().map_err(|e| (e, None))?;
        let c_secret = secret.map(cstr).transpose().map_err(|e| (e, None))?;
        let mut o_out: *mut sys::tuya_cloud_t = ptr::null_mut();
        let rc = unsafe { sys::tuya_cloud_new(c_region.as_ref().map_or(ptr::null(), |c| c.as_ptr()), c_key.as_ref().map_or(ptr::null(), |c| c.as_ptr()), c_secret.as_ref().map_or(ptr::null(), |c| c.as_ptr()), &mut o_out) };
        let h = NonNull::new(o_out).map(|p| CloudHandle::from_raw(p));
        match (check(rc, "new"), h) {
            (Ok(_), Some(h)) => Ok(h),
            (Ok(_), None) => Err((StatusError::new(sys::TUYA_ERR_NOMEM, "new"), None)),
            (Err(e), h) => Err((e, h)),
        }
    }

    /// use the HTTPS transport of libseatuya_cloud
    pub fn use_https(&self) -> Status<()> {
        let _ = check(unsafe { sys::tuya_cloud_use_https(self.p.as_ptr()) }, "use_https")?;
        Ok(())
    }

    /// a signed call of the OpenAPI, the result as JSON into *out
    pub fn call(&self, method: &str, path: &str, body: Option<&str>) -> Status<String> {
        let c_method = cstr(method)?;
        let c_path = cstr(path)?;
        let c_body = body.map(cstr).transpose()?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_cloud_call(self.p.as_ptr(), c_method.as_ptr(), c_path.as_ptr(), c_body.as_ref().map_or(ptr::null(), |c| c.as_ptr()), &mut o_out) }, "call")?;
        Ok(copy(o_out))
    }

    /// a fact of a device (local_key, name, ...) into *out
    pub fn device_info(&self, device_id: &str, key: &str) -> Status<String> {
        let c_device_id = cstr(device_id)?;
        let c_key = cstr(key)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_cloud_device_info(self.p.as_ptr(), c_device_id.as_ptr(), c_key.as_ptr(), &mut o_out) }, "device_info")?;
        Ok(copy(o_out))
    }

    /// the devices of the account of a device: how many, or a negative code
    pub fn devices(&self, device_id: &str) -> Status<usize> {
        let c_device_id = cstr(device_id)?;
        let n = check(unsafe { sys::tuya_cloud_devices(self.p.as_ptr(), c_device_id.as_ptr()) }, "devices")?;
        Ok(n as usize)
    }

    /// a fact of the I-th device listed by tuya_cloud_devices into *out
    pub fn device_at(&self, i: i32, key: &str) -> Status<String> {
        let c_key = cstr(key)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_cloud_device_at(self.p.as_ptr(), i, c_key.as_ptr(), &mut o_out) }, "device_at")?;
        Ok(copy(o_out))
    }

    /// a device's thing model, as JSON text into *out
    pub fn thing_model(&self, device_id: &str) -> Status<String> {
        let c_device_id = cstr(device_id)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_cloud_thing_model(self.p.as_ptr(), c_device_id.as_ptr(), &mut o_out) }, "thing_model")?;
        Ok(copy(o_out))
    }

    /// a thing model to the text of a .device file into *out
    pub fn thing2dev(&self, model_json: &str, product_id: &str, product_name: Option<&str>) -> Status<String> {
        let c_model_json = cstr(model_json)?;
        let c_product_id = cstr(product_id)?;
        let c_product_name = product_name.map(cstr).transpose()?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_thing2dev(self.p.as_ptr(), c_model_json.as_ptr(), c_product_id.as_ptr(), c_product_name.as_ref().map_or(ptr::null(), |c| c.as_ptr()), &mut o_out) }, "thing2dev")?;
        Ok(copy(o_out))
    }

    /// why the last call failed: the code, and the words into *out
    pub fn error(&self) -> (i32, String) {
        let mut o_out: *const c_char = ptr::null();
        let v = unsafe { sys::tuya_cloud_error(self.p.as_ptr(), &mut o_out) };
        (v, copy(o_out))
    }

    /// make the report of a device product, the text of its .device into *out
    pub fn report_make(&self, device_id: &str) -> Status<String> {
        let c_device_id = cstr(device_id)?;
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_report_make(self.p.as_ptr(), c_device_id.as_ptr(), &mut o_out) }, "report_make")?;
        Ok(copy(o_out))
    }

    /// write the report made where tuya_model_load finds it, the path into *out
    pub fn report_install(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_report_install(self.p.as_ptr(), &mut o_out) }, "report_install")?;
        Ok(copy(o_out))
    }

    /// the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
    pub fn report_state(&self, product_id: &str) -> Status<usize> {
        let c_product_id = cstr(product_id)?;
        let n = check(unsafe { sys::tuya_report_state(self.p.as_ptr(), c_product_id.as_ptr()) }, "report_state")?;
        Ok(n as usize)
    }

    /// record the user's answer (1 yes, 0 no) for the report last made
    pub fn report_answer(&self, yes: i32) -> Status<()> {
        let _ = check(unsafe { sys::tuya_report_answer(self.p.as_ptr(), yes) }, "report_answer")?;
        Ok(())
    }

    /// send the kept report of a product after a yes
    pub fn report_send(&self, product_id: &str) -> Status<()> {
        let c_product_id = cstr(product_id)?;
        let _ = check(unsafe { sys::tuya_report_send(self.p.as_ptr(), c_product_id.as_ptr()) }, "report_send")?;
        Ok(())
    }

    /// the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
    pub fn report_set_url(&self, url: Option<&str>) -> Status<()> {
        let c_url = url.map(cstr).transpose()?;
        let _ = check(unsafe { sys::tuya_report_set_url(self.p.as_ptr(), c_url.as_ref().map_or(ptr::null(), |c| c.as_ptr())) }, "report_set_url")?;
        Ok(())
    }

    /// the address reports go to, into *out (empty when there is none)
    pub fn report_url(&self) -> Status<String> {
        let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_report_url(self.p.as_ptr(), &mut o_out) }, "report_url")?;
        Ok(copy(o_out))
    }
}

impl Drop for CloudHandle {
    fn drop(&mut self) { unsafe { sys::tuya_cloud_free(self.p.as_ptr()) } }
}

// ---- the calls that need no handle ----

/// the library's version, "0.2.0"
pub fn version() -> String {
        copy(unsafe { sys::tuya_version() })
    }

/// the ABI generation, raised only when a symbol changes meaning or goes
pub fn abi_version() -> i32 {
        unsafe { sys::tuya_abi_version() }
    }

/// the words for a status code
pub fn errstr(err: i32) -> String {
        copy(unsafe { sys::tuya_errstr(err) })
    }

/// a protocol version from its name, "3.1" to "3.5"
pub fn protocol_parse(s: &str) -> Status<Protocol> {
    let c_s = cstr(s)?;
    let mut o_out: sys::tuya_protocol = 0;
        let _ = check(unsafe { sys::tuya_protocol_parse(c_s.as_ptr(), &mut o_out) }, "protocol_parse")?;
        Ok(Protocol::from_i32(o_out).ok_or_else(|| StatusError::new(sys::TUYA_ERR_INVAL, "protocol_parse"))?)
    }

/// the name of a protocol version, "3.3", into *out
pub fn protocol_name(p: Protocol) -> Status<String> {
    let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_protocol_name(p as c_int, &mut o_out) }, "protocol_name")?;
        Ok(copy(o_out))
    }

/// write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
pub fn conf_set(path: Option<&str>, table: &str, key: &str, value: &str) -> Status<()> {
    let c_path = path.map(cstr).transpose()?;
    let c_table = cstr(table)?;
    let c_key = cstr(key)?;
    let c_value = cstr(value)?;
        let _ = check(unsafe { sys::tuya_conf_set(c_path.as_ref().map_or(ptr::null(), |c| c.as_ptr()), c_table.as_ptr(), c_key.as_ptr(), c_value.as_ptr()) }, "conf_set")?;
        Ok(())
    }

/// how many models there are
pub fn model_count() -> i32 {
        unsafe { sys::tuya_model_count() }
    }

/// the stem of the Ith model (0 up, in the order of the stems), into *out
pub fn model_at(i: i32) -> Status<String> {
    let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_model_at(i, &mut o_out) }, "model_at")?;
        Ok(copy(o_out))
    }

/// the stem of the Ith model that lists the product id (run-time models first), into *out
pub fn model_for_product(product_id: &str, i: i32) -> Status<String> {
    let c_product_id = cstr(product_id)?;
    let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_model_for_product(c_product_id.as_ptr(), i, &mut o_out) }, "model_for_product")?;
        Ok(copy(o_out))
    }

/// a fact about the model of STEM, into *out
pub fn model_info(stem: &str, key: &str) -> Status<String> {
    let c_stem = cstr(stem)?;
    let c_key = cstr(key)?;
    let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_model_info(c_stem.as_ptr(), c_key.as_ptr(), &mut o_out) }, "model_info")?;
        Ok(copy(o_out))
    }

/// load the models of a .device file, or of every one in a directory, over those held: how many
pub fn model_load(path: &str) -> Status<usize> {
    let c_path = cstr(path)?;
        let n = check(unsafe { sys::tuya_model_load(c_path.as_ptr()) }, "model_load")?;
        Ok(n as usize)
    }

/// what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
pub fn model_error() -> Status<String> {
    let mut o_out: *const c_char = ptr::null();
        let _ = check(unsafe { sys::tuya_model_error(&mut o_out) }, "model_error")?;
        Ok(copy(o_out))
    }
