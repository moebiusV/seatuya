// Seatuya.swift -- v1's Swift binding of libseatuya, kept: the namespace
// Seatuya, its functions, Command, Protocol_, DEFAULT_PORT and BUFSIZE, now
// over the generated raw layer SeatuyaFFI (and so over the C module
// CSeatuya, not dlopen).  New code uses Device (Device.swift).  Each
// function is deprecated with the C call under it; seatuya(3) says what
// replaces each.  setValue now sends an Int as a number (v1 sent it as a
// string, since it matched only Int32).
//
// Usage (v1):
//   let dev = Seatuya.create(deviceId, "192.168.1.50", localKey, "3.4")!
//   print(Seatuya.turnOn(dev, dp: 1) ?? "failed")
//   Seatuya.destroy(dev)
//
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

import Foundation

// Constants
public enum Command { public static let control = 7, dpQuery = 10, heartBeat = 9, status = 8, controlNew = 13, dpQueryNew = 16 }
public enum Protocol_ { public static let v31 = 0, v33 = 1, v34 = 2, v35 = 3 }
public let DEFAULT_PORT = 6668, BUFSIZE = 1024

// Convenience API
public enum Seatuya {
    public static func version() -> String { SeatuyaFFI.tuya_version() ?? "" }

    @available(*, deprecated, message: "use Device")
    public static func create(_ deviceId: String, _ address: String, _ localKey: String, _ ver: String) -> OpaquePointer? {
        SeatuyaFFI.tuya_create(deviceId, address, localKey, ver)
    }

    @available(*, deprecated, message: "use Device.close")
    public static func destroy(_ dev: OpaquePointer) { SeatuyaFFI.tuya_destroy(dev) }
    @available(*, deprecated, message: "use Device")
    public static func connect(_ dev: OpaquePointer, _ host: String) -> Bool { SeatuyaFFI.tuya_connect(dev, host) }
    public static func disconnect(_ dev: OpaquePointer) { SeatuyaFFI.tuya_disconnect(dev) }
    @available(*, deprecated, message: "use Device.isConnected")
    public static func isConnected(_ dev: OpaquePointer) -> Bool { SeatuyaFFI.tuya_is_connected(dev) }
    @available(*, deprecated, message: "use Device.reconnect")
    public static func reconnect(_ dev: OpaquePointer) -> Bool { SeatuyaFFI.tuya_reconnect(dev) }
    public static func setCredentials(_ dev: OpaquePointer, _ id: String, _ key: String) {
        _ = SeatuyaFFI.tuya_set_credentials(dev, id, key)
    }
    @available(*, deprecated, message: "use Device.deviceId")
    public static func getDeviceId(_ dev: OpaquePointer) -> String? { SeatuyaFFI.tuya_get_device_id(dev) }
    @available(*, deprecated, message: "use Device.localKey")
    public static func getLocalKey(_ dev: OpaquePointer) -> String? { SeatuyaFFI.tuya_get_local_key(dev) }
    @available(*, deprecated, message: "use Device.host")
    public static func getIp(_ dev: OpaquePointer) -> String? { SeatuyaFFI.tuya_get_ip(dev) }
    @available(*, deprecated, message: "use Device.protocolVersion")
    public static func getProtocol(_ dev: OpaquePointer) -> Int32 { SeatuyaFFI.tuya_get_protocol(dev) }
    @available(*, deprecated, message: "use the errors Device throws")
    public static func getLastError(_ dev: OpaquePointer) -> Int32 { SeatuyaFFI.tuya_get_last_error(dev) }
    public static func setDevice22(_ dev: OpaquePointer, _ json: String?) { SeatuyaFFI.tuya_set_device22(dev, json) }

    @available(*, deprecated, message: "use Device.set or Device.write")
    public static func setValue(_ dev: OpaquePointer, dp: Int32, value: Any) -> String? {
        switch value {
        case let b as Bool:   return SeatuyaFFI.tuya_set_value_bool(dev, dp, b)
        case let i as Int32:  return SeatuyaFFI.tuya_set_value_int(dev, dp, i)
        case let i as Int:    return SeatuyaFFI.tuya_set_value_int(dev, dp, Int32(truncatingIfNeeded: i))
        case let d as Double: return SeatuyaFFI.tuya_set_value_float(dev, dp, d)
        default:              return SeatuyaFFI.tuya_set_value_string(dev, dp, String(describing: value))
        }
    }

    @available(*, deprecated, message: "use Device.set")
    public static func turnOn(_ dev: OpaquePointer, dp: Int32 = 1) -> String? { SeatuyaFFI.tuya_turn_on(dev, dp) }
    @available(*, deprecated, message: "use Device.set")
    public static func turnOff(_ dev: OpaquePointer, dp: Int32 = 1) -> String? { SeatuyaFFI.tuya_turn_off(dev, dp) }
    @available(*, deprecated, message: "use Device.refresh")
    public static func status(_ dev: OpaquePointer) -> String? { SeatuyaFFI.tuya_status(dev) }
    @available(*, deprecated, message: "use Device.ping")
    public static func heartbeat(_ dev: OpaquePointer) -> String? { SeatuyaFFI.tuya_heartbeat(dev) }
}
