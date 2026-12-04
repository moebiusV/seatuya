// example.rs -- the Rust binding, read-only: connect, read the data
// points, close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and
// TUYA_VERSION, or TUYA_CONF_NAME for a device in seatuya.conf.
//
//   SEATUYA_LIB_DIR=/usr/local/lib cargo run --example example
use seatuya::{Device, Protocol};
use std::env;

fn main() -> Result<(), seatuya::Error> {
    println!("seatuya {}", Device::version());
    let d = match env::var("TUYA_CONF_NAME") {
        Ok(name) => Device::from_config(&name, None)?,
        Err(_) => {
            let get = |k: &str, dflt: &str| env::var(k).unwrap_or_else(|_| dflt.into());
            Device::open(&get("TUYA_DEVICE_ID", "0123456789abcdef01234567"),
                         &get("TUYA_IP", "192.168.1.50"),
                         &get("TUYA_LOCAL_KEY", "0123456789abcdef"),
                         Protocol::parse(&get("TUYA_VERSION", "3.4"))?)?
        }
    };
    println!("protocol {:?}, session {:?}", d.protocol(), d.session());
    for (dp, value) in d.refresh()? {
        println!("  dp {}: {:?}", dp, value);
    }
    Ok(())
}
