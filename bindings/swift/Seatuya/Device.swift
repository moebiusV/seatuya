// Device.swift -- the idiomatic layer of seatuya's Swift binding: Device,
// Config, SeatuyaError and DPValue, over the generated raw layer SeatuyaFFI.
//
//   let d = try Device(deviceId: id, host: "192.168.1.50", localKey: key, version: "3.5")
//   let dps = try d.refresh()                  // [1: .bool(true), 2: .int(450), 3: .string("hello")]
//   try d.set(1, true)                         // one data point
//   try d.write([1: true, 2: 500])             // several, in one frame
//   d.close()                                  // or let it go
//   let k = try Device.fromConfig("sousvide")  // from seatuya.conf
//
// A failed call throws a SeatuyaError, whose code is the TUYA_ERR_* status.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

import Foundation

/// a failed call: code is its status, a negative TUYA_ERR_*
public struct SeatuyaError: Error, CustomStringConvertible, Sendable {
    public let code: Int32
    public let what: String?

    public init(_ code: Int32, _ what: String? = nil) {
        self.code = code
        self.what = what
    }

    public var description: String {
        let msg = SeatuyaFFI.tuya_errstr(code) ?? "error \(code)"
        return what.map { "\($0): \(msg)" } ?? msg
    }

    /// the TUYA_ERR_* as an enum, when it is one
    public var err: SeatuyaFFI.Err? { SeatuyaFFI.Err(rawValue: code) }

    /// RC when it is not negative; else it throws
    @discardableResult
    static func check(_ rc: Int32, _ what: String? = nil) throws -> Int32 {
        if rc < 0 { throw SeatuyaError(rc, what) }
        return rc
    }
}

/// a data point's value
public enum DPValue: Equatable, Sendable, ExpressibleByBooleanLiteral, ExpressibleByIntegerLiteral,
    ExpressibleByFloatLiteral, ExpressibleByStringLiteral {
    case bool(Bool)
    case int(Int)
    case double(Double)
    case string(String)
    /// a JSON value, as the device sent it
    case json(String)

    public init(booleanLiteral v: Bool) { self = .bool(v) }
    public init(integerLiteral v: Int) { self = .int(v) }
    public init(floatLiteral v: Double) { self = .double(v) }
    public init(stringLiteral v: String) { self = .string(v) }
}

// the text a getter hands out through its out slot ("" when none)
private func words(_ r: (Int32, String)) -> String { r.1 }

// the same, nil unless the code is OK
private func got(_ r: (Int32, String)) -> String? {
    r.0 == SeatuyaFFI.TUYA_OK ? r.1 : nil
}

/// seatuya.conf (seatuya.conf(5)), or a tinytuya.json
public final class Config {
    private var c: OpaquePointer?

    /// read PATH (nil: the usual place)
    public init(path: String? = nil, tinytuya: Bool = false) throws {
        guard let c = (tinytuya ? SeatuyaFFI.tuya_conf_load_tinytuya(path) : SeatuyaFFI.tuya_conf_load(path)).1 else {
            throw SeatuyaError(SeatuyaFFI.TUYA_ERR_NOMEM, "configuration")
        }
        self.c = c
        let why = SeatuyaFFI.tuya_conf_error(c)
        if why.0 != SeatuyaFFI.TUYA_OK {
            let err = words(why)
            close()
            throw ConfigError(message: err)
        }
    }

    public struct ConfigError: Error, CustomStringConvertible, Sendable {
        public let message: String
        public var description: String { message }
    }

    /// KEY in [TABLE] (nil: tinytuya.json's top level), or nil
    public func get(_ table: String?, _ key: String) -> String? {
        c.flatMap { got(SeatuyaFFI.tuya_conf_get($0, table, key)) }
    }

    public func close() {
        if let c { SeatuyaFFI.tuya_conf_free(c) }
        c = nil
    }

    deinit { close() }
}

/// one device, connected; closed by close(), or when it goes
public final class Device {
    private var h: OpaquePointer?

    /// "3.5" as a TUYA_PROTO_* value
    public static func parseProtocol(_ version: String) throws -> Int32 {
        let (rc, p) = SeatuyaFFI.tuya_protocol_parse(version)
        try SeatuyaError.check(rc, "protocol \"\(version)\"")
        return p
    }

    /// a device, connected to HOST (port 0: the default) in protocol
    /// VERSION, unless connect is false
    public init(deviceId: String, host: String, localKey: String, version: String = "3.3",
                port: Int32 = 0, timeoutMs: Int32? = nil, connect: Bool = true) throws {
        let (rc, h) = SeatuyaFFI.tuya_new(got(SeatuyaFFI.tuya_protocol_name(try Device.parseProtocol(version))))
        try SeatuyaError.check(rc, "tuya_new")
        guard let h else { throw SeatuyaError(SeatuyaFFI.TUYA_ERR_NOMEM, "tuya_new") }
        self.h = h
        do {
            try SeatuyaError.check(SeatuyaFFI.tuya_set_credentials(h, deviceId, localKey), "credentials")
            if let timeoutMs {
                try SeatuyaError.check(SeatuyaFFI.tuya_set_timeout(h, timeoutMs), "timeout")
            }
            if connect {
                try SeatuyaError.check(SeatuyaFFI.tuya_connect(h, host, port), "connect \(host)")
            }
        } catch {
            close()
            throw error
        }
    }

    /// the device [NAME] of seatuya.conf at PATH (nil: the usual place)
    public static func fromConfig(_ name: String, path: String? = nil) throws -> Device {
        let c = try Config(path: path)
        defer { c.close() }
        guard let id = c.get(name, "device_id"), let ip = c.get(name, "ip"),
              let key = c.get(name, "local_key") else {
            throw Config.ConfigError(message: "seatuya: [\(name)] lacks device_id, ip or local_key")
        }
        return try Device(deviceId: id, host: ip, localKey: key, version: c.get(name, "version") ?? "3.3")
    }

    deinit { close() }

    /// free the device; it may be called more than once
    public func close() {
        guard let h else { return }
        self.h = nil
        SeatuyaFFI.tuya_set_trace(h, nil)
        SeatuyaFFI.tuya_free(h)
    }

    /// the raw handle, for SeatuyaFFI's calls: the layers stay open
    public var handle: OpaquePointer {
        guard let h else { preconditionFailure("seatuya: the device is closed") }
        return h
    }

    // MARK: - connection

    public func reconnect() throws { try SeatuyaError.check(SeatuyaFFI.tuya_reconnect(handle), "reconnect") }
    public func disconnect() { SeatuyaFFI.tuya_disconnect(handle) }
    public var deviceId: String? { got(SeatuyaFFI.tuya_device_id(handle)) }
    public var localKey: String? { got(SeatuyaFFI.tuya_local_key(handle)) }
    public var host: String? { got(SeatuyaFFI.tuya_host(handle)) }
    /// the protocol's name, "3.5"
    public var protocolVersion: String? { got(SeatuyaFFI.tuya_protocol_name(SeatuyaFFI.tuya_protocol(handle))) }
    public var session: SeatuyaFFI.SessionState? { .init(rawValue: SeatuyaFFI.tuya_session(handle)) }
    public var socket: SeatuyaFFI.SocketState? { .init(rawValue: SeatuyaFFI.tuya_socket(handle)) }
    /// the socket, or -1
    public var fd: Int { SeatuyaFFI.tuya_fd(handle) }
    public var isConnected: Bool { fd >= 0 }
    public var isEstablished: Bool { session == .established }

    public var timeoutMs: Int32 {
        get { SeatuyaFFI.tuya_timeout(handle) }
    }

    public func setTimeout(ms: Int32) throws {
        try SeatuyaError.check(SeatuyaFFI.tuya_set_timeout(handle, ms), "timeout")
    }

    public func setRetry(limit: Int32, delayMs: Int32) throws {
        try SeatuyaError.check(SeatuyaFFI.tuya_set_retry(handle, limit, delayMs), "retry")
    }

    // MARK: - data points

    /// ask the device for its data points
    @discardableResult
    public func refresh() throws -> [Int: DPValue] {
        try SeatuyaError.check(SeatuyaFFI.tuya_refresh(handle), "refresh")
        return dps
    }

    /// the data points the last exchange left
    public var dps: [Int: DPValue] {
        var m: [Int: DPValue] = [:]
        for i in 0..<SeatuyaFFI.tuya_dp_count(handle) {
            if let v = value(at: i) { m[Int(SeatuyaFFI.tuya_dp_id_at(handle, i))] = v }
        }
        return m
    }

    /// one data point's value, or nil
    public subscript(dp: Int) -> DPValue? {
        let i = SeatuyaFFI.tuya_dp_index(handle, UInt16(truncatingIfNeeded: dp))
        return i < 0 ? nil : value(at: i)
    }

    /// write one data point
    public func set(_ dp: Int, _ value: DPValue) throws {
        try write([(dp, value)])
    }

    /// write the data points in one frame, in the order of their numbers
    public func write(_ values: [Int: DPValue]) throws {
        try write(values.sorted { $0.key < $1.key }.map { ($0.key, $0.value) })
    }

    /// write the data points in one frame, in this order
    public func write(_ values: [(Int, DPValue)]) throws {
        let h = handle
        try SeatuyaError.check(SeatuyaFFI.tuya_write_begin(h), "write")
        do {
            for (dp, v) in values {
                let id = UInt16(truncatingIfNeeded: dp)
                let rc: Int32
                switch v {
                case .bool(let b): rc = SeatuyaFFI.tuya_write_bool(h, id, b ? 1 : 0)
                case .int(let n): rc = SeatuyaFFI.tuya_write_int(h, id, Int32(truncatingIfNeeded: n))
                case .double(let d):
                    // the shortest text that reads back the same, a point in every locale
                    rc = d.isFinite ? SeatuyaFFI.tuya_write_number(h, id, "\(d)") : SeatuyaFFI.TUYA_ERR_INVAL
                case .string(let s), .json(let s): rc = SeatuyaFFI.tuya_write_str(h, id, s)
                }
                try SeatuyaError.check(rc, "dp \(dp)")
            }
        } catch {
            SeatuyaFFI.tuya_write_abort(h)
            throw error
        }
        try SeatuyaError.check(SeatuyaFFI.tuya_write_commit(h), "write")
    }

    /// send a heartbeat and wait for its answer
    public func ping() throws { try SeatuyaError.check(SeatuyaFFI.tuya_ping(handle), "ping") }

    /// the last answer as the device sent it, or nil
    public var statusJSON: String? { got(SeatuyaFFI.tuya_status_json(handle)) }

    // MARK: - frames and bytes (the lower layers)

    /// an encrypted frame for CMD, with PAYLOAD (nil: the command's own)
    public func frameBuild(_ cmd: Int32, payload: String? = nil) throws -> [UInt8] {
        let (rc, frame) = SeatuyaFFI.tuya_frame_build(handle, cmd, payload, SeatuyaFFI.TUYA_MAX_FRAME)
        try SeatuyaError.check(rc, "frameBuild")
        return frame
    }

    /// decrypt a received frame and keep its data points
    public func frameDecode(_ frame: [UInt8]) throws {
        try SeatuyaError.check(SeatuyaFFI.tuya_frame_decode(handle, frame), "frameDecode")
    }

    /// send bytes as they are; how many were sent
    @discardableResult
    public func sendRaw(_ data: [UInt8]) throws -> Int {
        Int(try SeatuyaError.check(SeatuyaFFI.tuya_send(handle, data), "sendRaw"))
    }

    /// receive one whole frame
    public func recvFrame(minsize: Int32 = 0) throws -> [UInt8] {
        let (rc, frame) = SeatuyaFFI.tuya_recv_frame(handle, SeatuyaFFI.TUYA_MAX_FRAME, minsize)
        try SeatuyaError.check(rc, "recvFrame")
        return frame
    }

    /// fn(sent, frame) for every frame sent (true) or received; nil stops it
    public func trace(_ fn: ((Bool, [UInt8]) -> Void)?) {
        SeatuyaFFI.tuya_set_trace(handle, fn.map { f in { tx, frame in f(tx != 0, frame) } })
    }

    private func value(at i: Int32) -> DPValue? {
        let h = handle
        switch SeatuyaFFI.ValueType(rawValue: SeatuyaFFI.tuya_dp_type_at(h, i)) {
        case .bool: return .bool(SeatuyaFFI.tuya_dp_int_at(h, i) != 0)
        case .int: return .int(Int(SeatuyaFFI.tuya_dp_int_at(h, i)))
        case .number:
            let s = got(SeatuyaFFI.tuya_dp_str_at(h, i)) ?? ""
            if let n = Int(s) { return .int(n) }
            return Double(s).map { .double($0) } ?? .string(s)
        case .json: return .json(got(SeatuyaFFI.tuya_dp_str_at(h, i)) ?? "null")
        case .str: return .string(got(SeatuyaFFI.tuya_dp_str_at(h, i)) ?? "")
        default: return nil
        }
    }
}
