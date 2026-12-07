// test_rust.rs -- the Rust binding (bindings/rust) against tests/fakedev:
// the scenario every binding's test follows.  Built with rustc alone and
// run by tests/bindings.sh, with BINDINGS, FAKEDEV and TMPDIR_BIND set.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
use seatuya::{sys, Command, Device, Protocol, SessionState, Value};
use std::collections::BTreeMap;
use std::io::{BufRead, BufReader};
use std::process::{Child, Command as Proc, Stdio};
use std::sync::atomic::{AtomicUsize, Ordering};

const KEY: &str = "0123456789abcdef";
const DEV: &str = "bfa1b2c3d4e5f60718293a";

static FAILED: AtomicUsize = AtomicUsize::new(0);

fn check<T: PartialEq + std::fmt::Debug>(name: &str, got: T, want: T) {
    if got == want {
        println!("PASS: {}", name);
    } else {
        println!("FAIL: {}: got {:?}, want {:?}", name, got, want);
        FAILED.fetch_add(1, Ordering::SeqCst);
    }
}

fn fake(version: &str, log: &str) -> Child {
    let mut c = Proc::new(std::env::var("FAKEDEV").unwrap())
        .args(["-v", version, "-k", KEY, "-i", DEV, "-l", log, "-t", "60",
               "-s", r#"{"1":false,"2":-5,"3":"hello","4":2.5}"#])
        .stdout(Stdio::piped())
        .spawn()
        .expect("fakedev");
    let mut line = String::new();
    BufReader::new(c.stdout.take().unwrap()).read_line(&mut line).unwrap();
    c
}

fn stop(mut c: Child) {
    let _ = c.kill();
    let _ = c.wait();
}

fn controls(log: &str) -> Vec<String> {
    std::fs::read_to_string(log)
        .unwrap_or_default()
        .lines()
        .filter(|l| l.contains(" CONTROL "))
        .map(|l| l.splitn(2, ' ').nth(1).unwrap().to_string())
        .collect()
}

fn main() {
    let tmp = std::env::var("TMPDIR_BIND").unwrap_or_else(|_| ".".into());
    check("version", Device::version(), "0.2.0".to_string());
    check("enum", sys::Err::from_i32(-6), Some(sys::Err::ErrTimeout));
    check("a bad version", Protocol::parse("9.9").map_err(|e| e.code()), Err(sys::TUYA_ERR_INVAL));

    // the checked layer refuses what C would take blindly
    {
        use seatuya::checked::{self, ConfHandle, DeviceHandle};
        check("checked: a NUL in a string", checked::protocol_parse("3\0.3").map_err(|e| e.code()), Err(sys::TUYA_ERR_INVAL));
        let h = DeviceHandle::new("3.3").map_err(|(e, _)| e.code()).expect("a handle");
        check("checked: a frame before credentials", h.frame_build(Command::DpQuery, None, &mut [0u8; 64]).map_err(|e| e.code()), Err(sys::TUYA_ERR_STATE));
        h.set_credentials(DEV, KEY).expect("credentials");
        let mut small = [0u8; 4];
        check("checked: a buffer too small", h.frame_build(Command::DpQuery, None, &mut small).map_err(|e| e.code()), Err(sys::TUYA_ERR_NOSPACE));
        check("checked: a NUL in a payload", h.frame_build(Command::DpQuery, Some("a\0b"), &mut small).map_err(|e| e.code()), Err(sys::TUYA_ERR_INVAL));
        check("checked: not connected", h.refresh().map_err(|e| e.code()), Err(sys::TUYA_ERR_STATE));
        check("checked: an enum out", checked::protocol_parse("3.5").ok(), Some(Protocol::V35));
        match ConfHandle::load(Some("/nonexistent/seatuya.conf")) {
            Err((e, Some(c))) => {
                check("checked: a failed load", e.code(), sys::TUYA_ERR_IO);
                let (code, why) = c.error();
                check("checked: and the handle says why", code == sys::TUYA_ERR_IO && !why.is_empty(), true);
            }
            _ => check("checked: a failed load", false, true),
        }
    }

    for (v, p) in [("3.3", Protocol::V33), ("3.5", Protocol::V35)] {
        let log = format!("{}/fake-rust-{}.log", tmp, v);
        check(&format!("{} refused", v),
              Device::open(DEV, "127.0.0.1", KEY, p).err().map(|e| e.code()),
              Some(sys::TUYA_ERR_CONNECT));

        let f = fake(v, &log);
        {
            let mut d = Device::open(DEV, "127.0.0.1", KEY, p).expect("open");
            check(&format!("{} session", v), d.session(), SessionState::Established);
            check(&format!("{} host", v), d.host(), Some("127.0.0.1".into()));
            let want: BTreeMap<u16, Value> = [(1, Value::Bool(false)), (2, Value::Int(-5)),
                (3, Value::Str("hello".into())), (4, Value::Number(2.5))].into_iter().collect();
            check(&format!("{} refresh", v), d.refresh().unwrap(), want);
            check(&format!("{} dp 3", v), d.dp(3), Some(Value::Str("hello".into())));
            d.set(1, true).unwrap();
            d.write(&[(2, Value::from(450)), (3, Value::from("world"))]).unwrap();
            let want: BTreeMap<u16, Value> = [(1, Value::Bool(true)), (2, Value::Int(450)),
                (3, Value::Str("world".into())), (4, Value::Number(2.5))].into_iter().collect();
            check(&format!("{} after the writes", v), d.refresh().unwrap(), want);

            let seen = std::rc::Rc::new(std::cell::RefCell::new(Vec::new()));
            let s2 = seen.clone();
            d.trace(Some(Box::new(move |sent, frame: &[u8]| s2.borrow_mut().push((sent, frame.len() > 20)))));
            let d = { let moved = d; moved };        // the trace survives a move
            d.ping().unwrap();
            check(&format!("{} trace: the heartbeat out, its answer in", v),
                  seen.borrow().clone(), vec![(true, true), (false, true)]);
            let mut d = d;
            // a panic in the trace must not unwind into C: the call goes on
            d.trace(Some(Box::new(|_, _| panic!("a trace that panics"))));
            check(&format!("{} a panicking trace does not stop the call", v), d.ping().is_ok(), true);
            d.trace(None);
            let fr = d.frame_build(Command::DpQuery, None).unwrap();
            d.send_raw(&fr).unwrap();
            d.frame_decode(&d.recv_frame(30).unwrap()).unwrap();
            check(&format!("{} frames by hand", v), d.dp(3), Some(Value::Str("world".into())));
            check(&format!("{} is_connected", v), d.is_connected(), true);
            check(&format!("{} protocol", v), d.protocol(), p);
            check(&format!("{} device_id", v), d.device_id(), Some(DEV.into()));
            check(&format!("{} status_json", v), d.status_json().map(|s| s.contains("\"world\"")), Some(true));
            d.set(1, false).unwrap();
            d.set(2, 7).unwrap();
        }
        stop(f);
        check(&format!("{} the device received", v), controls(&log),
              vec!["CONTROL 1=true".to_string(), "CONTROL 2=450 3=\"world\"".into(),
                   "CONTROL 1=false".into(), "CONTROL 2=7".into()]);
    }

    // the handshake a step at a time, through sys under handle()
    {
        let f = fake("3.5", &format!("{}/fake-rust-hs.log", tmp));
        let d = Device::new(Protocol::V35).unwrap();
        d.credentials(DEV, KEY).unwrap();
        let host = std::ffi::CString::new("127.0.0.1").unwrap();
        check("hs connect_tcp", unsafe { sys::tuya_connect_tcp(d.raw_handle(), host.as_ptr(), 0) }, 0);
        check("hs session_begin", unsafe { sys::tuya_session_begin(d.raw_handle()) }, 0);
        let fr = d.recv_frame(0).unwrap();
        check("hs session_end", unsafe { sys::tuya_session_end(d.raw_handle(), fr.as_ptr(), fr.len() as i32) }, 0);
        check("hs established", d.session(), SessionState::Established);
        stop(f);
    }

    // seatuya.conf
    {
        let conf = format!("{}/seatuya-rust.conf", tmp);
        std::fs::write(&conf, format!("[kitchen]\ndevice_id = \"{}\"\nlocal_key = \"{}\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n", DEV, KEY)).unwrap();
        let f = fake("3.3", &format!("{}/fake-rust-conf.log", tmp));
        {
            let d = Device::from_config("kitchen", Some(&conf)).expect("from_config");
            check("conf: from_config", d.refresh().unwrap().get(&3).cloned(), Some(Value::Str("hello".into())));
        }
        stop(f);
        check("conf: absent", seatuya::Config::load(Some(&format!("{}/absent.conf", tmp))).is_err(), true);
    }

    let n = FAILED.load(Ordering::SeqCst);
    println!("{} failed", n);
    std::process::exit(if n == 0 { 0 } else { 1 });
}
