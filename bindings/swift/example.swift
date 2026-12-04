// example.swift -- the Swift binding, read-only, with TUYA_DEVICE_ID,
// TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION set.  Build it with the package's
// sources (README.md).  Copyright (c) 2026 David Walther.  ISC licence:
// see COPYING.
import Foundation

let env = ProcessInfo.processInfo.environment
let deviceId = env["TUYA_DEVICE_ID"] ?? "0123456789abcdef01234567"
let localKey = env["TUYA_LOCAL_KEY"] ?? "0123456789abcdef"
let ip       = env["TUYA_IP"] ?? "192.168.1.50"
let ver      = env["TUYA_VERSION"] ?? "3.4"

print("seatuya version:", Seatuya.version())
do {
    let d = try Device(deviceId: deviceId, host: ip, localKey: localKey, version: ver)
    for (dp, value) in try d.refresh().sorted(by: { $0.key < $1.key }) {
        print("dp \(dp):", value)
    }
    d.close()
} catch {
    fputs("ERROR: \(error)\n", stderr)
    exit(1)
}
