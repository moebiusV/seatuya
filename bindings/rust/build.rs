// build.rs -- where to find libseatuya when it is not in the linker's
// usual places: SEATUYA_LIB_DIR, the directory that holds it.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
fn main() {
    println!("cargo:rerun-if-env-changed=SEATUYA_LIB_DIR");
    if let Ok(dir) = std::env::var("SEATUYA_LIB_DIR") {
        println!("cargo:rustc-link-search=native={}", dir);
    }
}
