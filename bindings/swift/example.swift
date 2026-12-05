// example.swift -- the Swift binding, read-only: open the device
// [sousvide] of seatuya.conf (or the one named by TUYA_CONF_NAME), read its
// data points, close.  Build it with the package's sources (README.md).
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
import Foundation

let name = ProcessInfo.processInfo.environment["TUYA_CONF_NAME"] ?? "sousvide"

print("seatuya version:", SeatuyaFFI.tuya_version() ?? "")
do {
    let d = try Device.fromConfig(name)
    print("protocol", d.protocolVersion ?? "?")
    for (dp, value) in try d.refresh().sorted(by: { $0.key < $1.key }) {
        print("  dp \(dp):", value)
    }
    d.close()
} catch {
    FileHandle.standardError.write(Data("ERROR: \(error)\n".utf8))
    exit(1)
}
