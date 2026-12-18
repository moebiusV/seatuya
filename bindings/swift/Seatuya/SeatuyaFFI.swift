// SeatuyaFFI.swift -- the raw layer of seatuya's Swift binding: SeatuyaFFI.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Every call of libseatuya (seatuya(3)) as a static function of SeatuyaFFI,
// under its C name, over the C module CSeatuya (the header itself, through
// a module map).  The arguments are the C call's, except: an out argument
// is not passed but returned; bytes are passed as one [UInt8] (their length
// goes with them); a buffer the call fills is given by its size (default
// 4096) and returned as [UInt8]; an array is passed as one array; an enum
// is its Int32 value; a callback is a closure, and its ctx argument is the
// binding's.  A call with outputs returns (result, output, ...), or the
// output alone when it returns nothing.  A string the caller must free is
// copied and freed here.  The idiomatic layer is Device.swift.

import CSeatuya
import Foundation

public enum SeatuyaFFI {
    /// what C holds a pointer to (the closures set), kept alive while it does
    final class _Kept: @unchecked Sendable {
        let lock = NSLock()
        var held: [String: AnyObject] = [:]
    }

    static let _kept = _Kept()

    static func _keep(_ key: String, _ value: AnyObject?) {
        _kept.lock.lock()
        defer { _kept.lock.unlock() }
        _kept.held[key] = value
    }

    static func _string(_ p: UnsafePointer<CChar>?) -> String? {
        p.map { String(cString: $0) }
    }

    // enum tuya_err
    public static let TUYA_OK: Int32 = 0
    public static let TUYA_ERR_INVAL: Int32 = -1
    public static let TUYA_ERR_NOMEM: Int32 = -2
    public static let TUYA_ERR_STATE: Int32 = -3
    public static let TUYA_ERR_RESOLVE: Int32 = -4
    public static let TUYA_ERR_CONNECT: Int32 = -5
    public static let TUYA_ERR_TIMEOUT: Int32 = -6
    public static let TUYA_ERR_IO: Int32 = -7
    public static let TUYA_ERR_PROTOCOL: Int32 = -8
    public static let TUYA_ERR_CRYPTO: Int32 = -9
    public static let TUYA_ERR_SESSION: Int32 = -10
    public static let TUYA_ERR_DEVICE: Int32 = -11
    public static let TUYA_ERR_NOSPACE: Int32 = -12
    public static let TUYA_ERR_AGAIN: Int32 = -13
    public static let TUYA_ERR_ABSENT: Int32 = -14

    /// enum tuya_err
    public enum Err: Int32, Sendable {
        case ok = 0
        case errInval = -1
        case errNomem = -2
        case errState = -3
        case errResolve = -4
        case errConnect = -5
        case errTimeout = -6
        case errIo = -7
        case errProtocol = -8
        case errCrypto = -9
        case errSession = -10
        case errDevice = -11
        case errNospace = -12
        case errAgain = -13
        case errAbsent = -14
    }

    // enum tuya_command
    public static let TUYA_CMD_UDP: Int32 = 0
    public static let TUYA_CMD_AP_CONFIG: Int32 = 1
    public static let TUYA_CMD_ACTIVE: Int32 = 2
    public static let TUYA_CMD_BIND: Int32 = 3
    public static let TUYA_CMD_RENAME_GW: Int32 = 4
    public static let TUYA_CMD_RENAME_DEVICE: Int32 = 5
    public static let TUYA_CMD_UNBIND: Int32 = 6
    public static let TUYA_CMD_CONTROL: Int32 = 7
    public static let TUYA_CMD_STATUS: Int32 = 8
    public static let TUYA_CMD_HEART_BEAT: Int32 = 9
    public static let TUYA_CMD_DP_QUERY: Int32 = 10
    public static let TUYA_CMD_QUERY_WIFI: Int32 = 11
    public static let TUYA_CMD_TOKEN_BIND: Int32 = 12
    public static let TUYA_CMD_CONTROL_NEW: Int32 = 13
    public static let TUYA_CMD_ENABLE_WIFI: Int32 = 14
    public static let TUYA_CMD_DP_QUERY_NEW: Int32 = 16
    public static let TUYA_CMD_SCENE_EXECUTE: Int32 = 17
    public static let TUYA_CMD_UPDATEDPS: Int32 = 18
    public static let TUYA_CMD_UDP_NEW: Int32 = 19
    public static let TUYA_CMD_AP_CONFIG_NEW: Int32 = 20
    public static let TUYA_CMD_GET_LOCAL_TIME: Int32 = 28
    public static let TUYA_CMD_WEATHER_OPEN: Int32 = 32
    public static let TUYA_CMD_WEATHER_DATA: Int32 = 33
    public static let TUYA_CMD_STATE_UPLOAD_SYN: Int32 = 34
    public static let TUYA_CMD_STATE_UPLOAD_SYN_RECV: Int32 = 35
    public static let TUYA_CMD_HEART_BEAT_STOP: Int32 = 37
    public static let TUYA_CMD_STREAM_TRANS: Int32 = 38
    public static let TUYA_CMD_GET_WIFI_STATUS: Int32 = 43
    public static let TUYA_CMD_WIFI_CONNECT_TEST: Int32 = 44
    public static let TUYA_CMD_GET_MAC: Int32 = 45
    public static let TUYA_CMD_GET_IR_STATUS: Int32 = 46
    public static let TUYA_CMD_IR_TX_RX_TEST: Int32 = 47
    public static let TUYA_CMD_LAN_GW_ACTIVE: Int32 = 240
    public static let TUYA_CMD_LAN_SUB_DEV_REQUEST: Int32 = 241
    public static let TUYA_CMD_LAN_DELETE_SUB_DEV: Int32 = 242
    public static let TUYA_CMD_LAN_REPORT_SUB_DEV: Int32 = 243
    public static let TUYA_CMD_LAN_SCENE: Int32 = 244
    public static let TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG: Int32 = 245
    public static let TUYA_CMD_LAN_PUBLISH_APP_CONFIG: Int32 = 246
    public static let TUYA_CMD_LAN_EXPORT_APP_CONFIG: Int32 = 247
    public static let TUYA_CMD_LAN_PUBLISH_SCENE_PANEL: Int32 = 248
    public static let TUYA_CMD_LAN_REMOVE_GW: Int32 = 249
    public static let TUYA_CMD_LAN_CHECK_GW_UPDATE: Int32 = 250
    public static let TUYA_CMD_LAN_GW_UPDATE: Int32 = 251
    public static let TUYA_CMD_LAN_SET_GW_CHANNEL: Int32 = 252

    /// enum tuya_command
    public enum Command: Int32, Sendable {
        case udp = 0
        case apConfig = 1
        case active = 2
        case bind = 3
        case renameGw = 4
        case renameDevice = 5
        case unbind = 6
        case control = 7
        case status = 8
        case heartBeat = 9
        case dpQuery = 10
        case queryWifi = 11
        case tokenBind = 12
        case controlNew = 13
        case enableWifi = 14
        case dpQueryNew = 16
        case sceneExecute = 17
        case updatedps = 18
        case udpNew = 19
        case apConfigNew = 20
        case getLocalTime = 28
        case weatherOpen = 32
        case weatherData = 33
        case stateUploadSyn = 34
        case stateUploadSynRecv = 35
        case heartBeatStop = 37
        case streamTrans = 38
        case getWifiStatus = 43
        case wifiConnectTest = 44
        case getMac = 45
        case getIrStatus = 46
        case irTxRxTest = 47
        case lanGwActive = 240
        case lanSubDevRequest = 241
        case lanDeleteSubDev = 242
        case lanReportSubDev = 243
        case lanScene = 244
        case lanPublishCloudConfig = 245
        case lanPublishAppConfig = 246
        case lanExportAppConfig = 247
        case lanPublishScenePanel = 248
        case lanRemoveGw = 249
        case lanCheckGwUpdate = 250
        case lanGwUpdate = 251
        case lanSetGwChannel = 252
    }

    // enum tuya_protocol
    public static let TUYA_PROTO_V31: Int32 = 0
    public static let TUYA_PROTO_V33: Int32 = 1
    public static let TUYA_PROTO_V34: Int32 = 2
    public static let TUYA_PROTO_V35: Int32 = 3

    /// enum tuya_protocol
    public enum ProtocolEnum: Int32, Sendable {
        case v31 = 0
        case v33 = 1
        case v34 = 2
        case v35 = 3
    }

    // enum tuya_session_state
    public static let TUYA_SESSION_INVALID: Int32 = 0
    public static let TUYA_SESSION_STARTING: Int32 = 1
    public static let TUYA_SESSION_FINALIZING: Int32 = 2
    public static let TUYA_SESSION_ESTABLISHED: Int32 = 3

    /// enum tuya_session_state
    public enum SessionState: Int32, Sendable {
        case invalid = 0
        case starting = 1
        case finalizing = 2
        case established = 3
    }

    // enum tuya_socket_state
    public static let TUYA_SOCK_NO_SUCH_HOST: Int32 = 0
    public static let TUYA_SOCK_NO_SOCK_AVAIL: Int32 = 1
    public static let TUYA_SOCK_FAILED: Int32 = 2
    public static let TUYA_SOCK_DISCONNECTED: Int32 = 3
    public static let TUYA_SOCK_CONNECTING: Int32 = 4
    public static let TUYA_SOCK_CONNECTED: Int32 = 5
    public static let TUYA_SOCK_READY: Int32 = 6
    public static let TUYA_SOCK_RECEIVING: Int32 = 7

    /// enum tuya_socket_state
    public enum SocketState: Int32, Sendable {
        case noSuchHost = 0
        case noSockAvail = 1
        case failed = 2
        case disconnected = 3
        case connecting = 4
        case connected = 5
        case ready = 6
        case receiving = 7
    }

    public static let TUYA_DEFAULT_PORT: Int32 = 6668

    public static let TUYA_DEFAULT_RETRY_LIMIT: Int32 = 5

    public static let TUYA_DEFAULT_RETRY_DELAY_MS: Int32 = 100

    public static let TUYA_DEFAULT_TIMEOUT_MS: Int32 = 1000

    // enum tuya_value_type
    public static let TUYA_VAL_NONE: Int32 = 0
    public static let TUYA_VAL_BOOL: Int32 = 1
    public static let TUYA_VAL_INT: Int32 = 2
    public static let TUYA_VAL_STR: Int32 = 3
    public static let TUYA_VAL_JSON: Int32 = 4
    public static let TUYA_VAL_NUMBER: Int32 = 5

    /// enum tuya_value_type
    public enum ValueType: Int32, Sendable {
        case `none` = 0
        case bool = 1
        case int = 2
        case str = 3
        case json = 4
        case number = 5
    }

    public static let TUYA_MAX_FRAME: Int32 = 4096

    /// told of each frame sent or received: a closure (ctx is the binding's own)
    public typealias TraceFn = (Int32, [UInt8]) -> Void

    final class _TraceFnBox {
        let fn: TraceFn
        init(_ fn: @escaping TraceFn) { self.fn = fn }
    }

    /// the C function that calls the closure in its ctx
    static let _tuya_trace_fn_trampoline: tuya_trace_fn = { ctx, tx, buf, len in
        guard let ctx = ctx else { return }
        Unmanaged<_TraceFnBox>.fromOpaque(ctx).takeUnretainedValue().fn(tx, Array(UnsafeBufferPointer(start: buf, count: Int(len))))
    }

    // enum tuya_report_state
    public static let TUYA_REPORT_UNASKED: Int32 = 0
    public static let TUYA_REPORT_DECLINED: Int32 = 1
    public static let TUYA_REPORT_ACCEPTED: Int32 = 2
    public static let TUYA_REPORT_SENT: Int32 = 3

    /// enum tuya_report_state
    public enum ReportState: Int32, Sendable {
        case unasked = 0
        case declined = 1
        case accepted = 2
        case sent = 3
    }

    // MARK: - Version

    /// the library's version, "0.2.0"
    public static func tuya_version() -> String? {
        let r = _string(CSeatuya.tuya_version())
        return r
    }

    /// the ABI generation, raised only when a symbol changes meaning or goes
    public static func tuya_abi_version() -> Int32 {
        let r = CSeatuya.tuya_abi_version()
        return r
    }

    // MARK: - Status codes

    /// the words for a status code
    public static func tuya_errstr(_ err: Int32) -> String? {
        let r = _string(CSeatuya.tuya_errstr(err))
        return r
    }

    // MARK: - Rules

    // MARK: - Tuya command types

    // MARK: - Protocol versions

    // MARK: - Session state

    // MARK: - Socket state

    // MARK: - Opaque device handle

    // MARK: - Constants

    // MARK: - Protocol names

    /// a protocol version from its name, "3.1" to "3.5"
    public static func tuya_protocol_parse(_ s: String?) -> (Int32, Int32) {
        var _out: CSeatuya.tuya_protocol = .init(rawValue: 0)
        let r = CSeatuya.tuya_protocol_parse(s, &_out)
        return (r, Int32(truncatingIfNeeded: _out.rawValue))
    }

    /// the name of a protocol version, "3.3", into *out
    public static func tuya_protocol_name(_ p: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_protocol_name(.init(rawValue: .init(truncatingIfNeeded: p)), &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    // MARK: - Handles

    /// a new handle, not connected, into *out
    public static func tuya_new(_ version: String?) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_new(&_out, version)
        return (r, _out)
    }

    /// a new handle into *out, its credentials set, connected and negotiated
    public static func tuya_open(_ device_id: String?, _ host: String?, _ local_key: String?, _ version: String?) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_open(&_out, device_id, host, local_key, version)
        return (r, _out)
    }

    /// disconnect and free a handle
    public static func tuya_free(_ dev: OpaquePointer) {
        CSeatuya.tuya_free(dev)
    }

    /// change the protocol of a handle that is not connected
    public static func tuya_set_protocol(_ dev: OpaquePointer, _ version: String?) -> Int32 {
        let r = CSeatuya.tuya_set_protocol(dev, version)
        return r
    }

    /// set a handle's protocol and device22 from what is known of the product
    public static func tuya_overlay_apply(_ dev: OpaquePointer, _ product_id: String?, _ config_stem: String?) -> Int32 {
        let r = CSeatuya.tuya_overlay_apply(dev, product_id, config_stem)
        return r
    }

    /// set the device id and local key
    public static func tuya_set_credentials(_ dev: OpaquePointer, _ device_id: String?, _ local_key: String?) -> Int32 {
        let r = CSeatuya.tuya_set_credentials(dev, device_id, local_key)
        return r
    }

    /// the device id, into *out
    public static func tuya_device_id(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_device_id(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the local key, into *out
    public static func tuya_local_key(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_local_key(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the host it connects to, into *out
    public static func tuya_host(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_host(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the protocol version
    public static func tuya_protocol(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_protocol_of(dev).rawValue)
        return r
    }

    /// the state of the session
    public static func tuya_session(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_session(dev).rawValue)
        return r
    }

    /// the state of the socket
    public static func tuya_socket(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_socket(dev).rawValue)
        return r
    }

    /// the status code of the handle's last failing call, TUYA_OK when it succeeded
    public static func tuya_errno(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_errno(dev)
        return r
    }

    // MARK: - Connection

    /// connect to a host and port and negotiate the session
    public static func tuya_connect(_ dev: OpaquePointer, _ host: String?, _ port: Int32) -> Int32 {
        let r = CSeatuya.tuya_connect(dev, host, port)
        return r
    }

    /// carry on a non-blocking connect
    public static func tuya_connect_resume(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_connect_resume(dev)
        return r
    }

    /// close the connection
    public static func tuya_disconnect(_ dev: OpaquePointer) {
        CSeatuya.tuya_disconnect(dev)
    }

    /// reconnect to the same host, with a status code
    public static func tuya_reconnect(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_reconnect(dev)
        return r
    }

    /// the socket, for an event loop; -1 when not connected
    public static func tuya_fd(_ dev: OpaquePointer) -> Int {
        let r = CSeatuya.tuya_fd(dev)
        return r
    }

    // MARK: - Timing and retry

    /// the deadline of a round trip, in milliseconds
    public static func tuya_set_timeout(_ dev: OpaquePointer, _ ms: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_timeout(dev, ms)
        return r
    }

    /// how often, and how far apart, a failed exchange is retried
    public static func tuya_set_retry(_ dev: OpaquePointer, _ limit: Int32, _ delay_ms: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_retry(dev, limit, delay_ms)
        return r
    }

    /// the deadline of a round trip, in milliseconds
    public static func tuya_timeout(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_timeout(dev)
        return r
    }

    /// how often a failed exchange is retried
    public static func tuya_retry_limit(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_retry_limit(dev)
        return r
    }

    /// the milliseconds between retries
    public static func tuya_retry_delay(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_retry_delay(dev)
        return r
    }

    /// non-blocking mode on (1) or off (0)
    public static func tuya_set_nonblocking(_ dev: OpaquePointer, _ enable: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_nonblocking(dev, enable)
        return r
    }

    // MARK: - device22

    /// the data points a device22 status query asks for
    public static func tuya_set_poll_dps(_ dev: OpaquePointer, _ dps: [UInt16]) -> Int32 {
        let r = dps.withUnsafeBufferPointer { _dps_p in
            CSeatuya.tuya_set_poll_dps(dev, _dps_p.baseAddress, Int32(_dps_p.count))
        }
        return r
    }

    /// poll the data points named (device22 mode), or stop with NULL
    public static func tuya_set_device22(_ dev: OpaquePointer, _ null_dps_json: String?) {
        CSeatuya.tuya_set_device22(dev, null_dps_json)
    }

    /// whether device22 mode is on
    public static func tuya_is_device22(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_is_device22(dev)
        return r
    }

    // MARK: - Data points

    /// ask the device for its data points and keep them on the handle
    public static func tuya_refresh(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_refresh(dev)
        return r
    }

    /// a heartbeat: whether the device answers
    public static func tuya_ping(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_ping(dev)
        return r
    }

    /// how many data points the handle holds
    public static func tuya_dp_count(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_dp_count(dev)
        return r
    }

    /// the position of data point dp, or -1
    public static func tuya_dp_index(_ dev: OpaquePointer, _ dp: UInt16) -> Int32 {
        let r = CSeatuya.tuya_dp_index(dev, dp)
        return r
    }

    /// the id of the data point at position i
    public static func tuya_dp_id_at(_ dev: OpaquePointer, _ i: Int32) -> UInt16 {
        let r = CSeatuya.tuya_dp_id_at(dev, i)
        return r
    }

    /// the kind of the value at position i, enum tuya_value_type
    public static func tuya_dp_type_at(_ dev: OpaquePointer, _ i: Int32) -> Int32 {
        let r = CSeatuya.tuya_dp_type_at(dev, i)
        return r
    }

    /// the value at position i, a bool or int
    public static func tuya_dp_int_at(_ dev: OpaquePointer, _ i: Int32) -> Int32 {
        let r = CSeatuya.tuya_dp_int_at(dev, i)
        return r
    }

    /// the value at position i as text, into *out
    public static func tuya_dp_str_at(_ dev: OpaquePointer, _ i: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_dp_str_at(dev, i, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the data points as the device sent them, JSON, into *out
    public static func tuya_status_json(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_status_json(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    // MARK: - Writing data points

    /// open a batch of writes
    public static func tuya_write_begin(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_write_begin(dev)
        return r
    }

    /// add a bool (0 or 1) to the batch
    public static func tuya_write_bool(_ dev: OpaquePointer, _ dp: UInt16, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_write_bool(dev, dp, value)
        return r
    }

    /// add an integer to the batch
    public static func tuya_write_int(_ dev: OpaquePointer, _ dp: UInt16, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_write_int(dev, dp, value)
        return r
    }

    /// add a string to the batch
    public static func tuya_write_str(_ dev: OpaquePointer, _ dp: UInt16, _ value: String?) -> Int32 {
        let r = CSeatuya.tuya_write_str(dev, dp, value)
        return r
    }

    /// add a number, given as text, to the batch
    public static func tuya_write_number(_ dev: OpaquePointer, _ dp: UInt16, _ text: String?) -> Int32 {
        let r = CSeatuya.tuya_write_number(dev, dp, text)
        return r
    }

    /// send the batch in one frame and keep the answer
    public static func tuya_write_commit(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_write_commit(dev)
        return r
    }

    /// drop the batch
    public static func tuya_write_abort(_ dev: OpaquePointer) {
        CSeatuya.tuya_write_abort(dev)
    }

    /// write one bool (0 or 1)
    public static func tuya_set_bool(_ dev: OpaquePointer, _ dp: UInt16, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_bool(dev, dp, value)
        return r
    }

    /// write one integer
    public static func tuya_set_int(_ dev: OpaquePointer, _ dp: UInt16, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_int(dev, dp, value)
        return r
    }

    /// write one string
    public static func tuya_set_str(_ dev: OpaquePointer, _ dp: UInt16, _ value: String?) -> Int32 {
        let r = CSeatuya.tuya_set_str(dev, dp, value)
        return r
    }

    /// write one number, given as text
    public static func tuya_set_number(_ dev: OpaquePointer, _ dp: UInt16, _ text: String?) -> Int32 {
        let r = CSeatuya.tuya_set_number(dev, dp, text)
        return r
    }

    // MARK: - Raw frames

    /// an encrypted frame for a command, into the caller's buffer
    public static func tuya_frame_build(_ dev: OpaquePointer, _ cmd: Int32, _ payload: String?, _ cap: Int32 = 4096) -> (Int32, [UInt8]) {
        var _out = [UInt8](repeating: 0, count: Int(max(cap, 1)))
        let _out_size = Int32(_out.count)
        let r = _out.withUnsafeMutableBufferPointer { _out_p in
            CSeatuya.tuya_frame_build(dev, .init(rawValue: .init(truncatingIfNeeded: cmd)), payload, _out_p.baseAddress, _out_size)
        }
        return (r, r > 0 ? Array(_out[0..<Int(r)]) : [])
    }

    /// decrypt a received frame and keep its data points
    public static func tuya_frame_decode(_ dev: OpaquePointer, _ in_: [UInt8]) -> Int32 {
        let r = in_.withUnsafeBufferPointer { _in_p in
            CSeatuya.tuya_frame_decode(dev, _in_p.baseAddress, Int32(_in_p.count))
        }
        return r
    }

    /// send bytes as they are
    public static func tuya_send(_ dev: OpaquePointer, _ buf: [UInt8]) -> Int32 {
        let r = buf.withUnsafeBufferPointer { _buf_p in
            CSeatuya.tuya_send(dev, _buf_p.baseAddress, Int32(_buf_p.count))
        }
        return r
    }

    /// receive what bytes there are
    public static func tuya_recv(_ dev: OpaquePointer, _ cap: Int32 = 4096) -> (Int32, [UInt8]) {
        var _buf = [UInt8](repeating: 0, count: Int(max(cap, 1)))
        let _buf_size = Int32(_buf.count)
        let r = _buf.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_recv(dev, _buf_p.baseAddress, _buf_size)
        }
        return (r, r > 0 ? Array(_buf[0..<Int(r)]) : [])
    }

    /// receive one whole frame
    public static func tuya_recv_frame(_ dev: OpaquePointer, _ cap: Int32, _ minsize: Int32) -> (Int32, [UInt8]) {
        var _buf = [UInt8](repeating: 0, count: Int(max(cap, 1)))
        let _buf_size = Int32(_buf.count)
        let r = _buf.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_recv_frame(dev, _buf_p.baseAddress, _buf_size, minsize)
        }
        return (r, r > 0 ? Array(_buf[0..<Int(r)]) : [])
    }

    /// 1 when a receive would not wait
    public static func tuya_readable(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_readable(dev)
        return r
    }

    /// 1 when a send would not wait
    public static func tuya_writable(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_writable(dev)
        return r
    }

    /// a function told of every frame, for debugging
    public static func tuya_set_trace(_ dev: OpaquePointer, _ cb: TraceFn?) {
        let _box = cb.map { _TraceFnBox($0) }
        CSeatuya.tuya_set_trace(dev, _box == nil ? nil : _tuya_trace_fn_trampoline, _box.map { Unmanaged.passUnretained($0).toOpaque() })
        _keep("tuya_set_trace:\(Int(bitPattern: dev))", _box)
    }

    // MARK: - The handshake, step by step

    /// connect to a host and port without the handshake
    public static func tuya_connect_tcp(_ dev: OpaquePointer, _ host: String?, _ port: Int32) -> Int32 {
        let r = CSeatuya.tuya_connect_tcp(dev, host, port)
        return r
    }

    /// send the handshake's opening frame
    public static func tuya_session_begin(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_session_begin(dev)
        return r
    }

    /// check the device's answer and send the closing frame
    public static func tuya_session_end(_ dev: OpaquePointer, _ in_: [UInt8]) -> Int32 {
        let r = in_.withUnsafeBufferPointer { _in_p in
            CSeatuya.tuya_session_end(dev, _in_p.baseAddress, Int32(_in_p.count))
        }
        return r
    }

    // MARK: - Configuration files

    /// read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
    public static func tuya_conf_load(_ path: String?) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_conf_load(path, &_out)
        return (r, _out)
    }

    /// read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
    public static func tuya_conf_load_tinytuya(_ path: String?) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_conf_load_tinytuya(path, &_out)
        return (r, _out)
    }

    /// why the file was not read: the code, and the words into *out
    public static func tuya_conf_error(_ conf: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_conf_error(conf, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the value of KEY in [TABLE], into *out
    public static func tuya_conf_get(_ conf: OpaquePointer, _ table: String?, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_conf_get(conf, table, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
    public static func tuya_conf_set(_ path: String?, _ table: String?, _ key: String?, _ value: String?) -> Int32 {
        let r = CSeatuya.tuya_conf_set(path, table, key, value)
        return r
    }

    /// free the handle
    public static func tuya_conf_free(_ conf: OpaquePointer) {
        CSeatuya.tuya_conf_free(conf)
    }

    // MARK: - Models and entities

    /// how many models there are
    public static func tuya_model_count() -> Int32 {
        let r = CSeatuya.tuya_model_count()
        return r
    }

    /// the stem of the Ith model (0 up, in the order of the stems), into *out
    public static func tuya_model_at(_ i: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_model_at(i, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the stem of the Ith model that lists the product id (run-time models first), into *out
    public static func tuya_model_for_product(_ product_id: String?, _ i: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_model_for_product(product_id, i, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a fact about the model of STEM, into *out
    public static func tuya_model_info(_ stem: String?, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_model_info(stem, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// load the models of a .device file, or of every one in a directory, over those held: how many
    public static func tuya_model_load(_ path: String?) -> Int32 {
        let r = CSeatuya.tuya_model_load(path)
        return r
    }

    /// what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
    public static func tuya_model_error() -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_model_error(&_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// set a device's model, by stem or product id
    public static func tuya_set_model(_ dev: OpaquePointer, _ stem_or_product: String?) -> Int32 {
        let r = CSeatuya.tuya_set_model(dev, stem_or_product)
        return r
    }

    /// the stem of the model a product id would get on this device, into *out
    public static func tuya_match_model(_ dev: OpaquePointer, _ product_id: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_match_model(dev, product_id, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the stem of a device's model, into *out
    public static func tuya_device_model(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_device_model(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// how many entities a device's model has
    public static func tuya_entity_count(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_entity_count(dev)
        return r
    }

    /// the key of the Ith entity, into *out
    public static func tuya_entity_at(_ dev: OpaquePointer, _ i: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_entity_at(dev, i, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a fact about an entity, into *out
    public static func tuya_entity_info(_ dev: OpaquePointer, _ ent: String?, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_entity_info(dev, ent, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// how many properties an entity has
    public static func tuya_prop_count(_ dev: OpaquePointer, _ ent: String?) -> Int32 {
        let r = CSeatuya.tuya_prop_count(dev, ent)
        return r
    }

    /// the name of the Ith property of an entity, into *out
    public static func tuya_prop_at(_ dev: OpaquePointer, _ ent: String?, _ i: Int32) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_prop_at(dev, ent, i, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a fact about a property, into *out
    public static func tuya_prop_info(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_prop_info(dev, ent, prop, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the value of a property, into *out
    public static func tuya_get(_ dev: OpaquePointer, _ ent: String?, _ prop: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_get(dev, ent, prop, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// set a property to a value, by the rules of the model
    public static func tuya_set(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ value: String?) -> Int32 {
        let r = CSeatuya.tuya_set(dev, ent, prop, value)
        return r
    }

    /// the ID=JSON lines tuya_set would write, into *out; writes nothing
    public static func tuya_set_preview(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ value: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_set_preview(dev, ent, prop, value, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// why the last entity call failed, into *out
    public static func tuya_entity_error(_ dev: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_entity_error(dev, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// TUYA_OK when a property has a value now
    public static func tuya_prop_has_value(_ dev: OpaquePointer, _ ent: String?, _ prop: String?) -> Int32 {
        let r = CSeatuya.tuya_prop_has_value(dev, ent, prop)
        return r
    }

    /// a property's value as an int (0 when it has none)
    public static func tuya_prop_int(_ dev: OpaquePointer, _ ent: String?, _ prop: String?) -> Int32 {
        let r = CSeatuya.tuya_prop_int(dev, ent, prop)
        return r
    }

    /// a property's value as a double (0 when it has none)
    public static func tuya_prop_float(_ dev: OpaquePointer, _ ent: String?, _ prop: String?) -> Double {
        let r = CSeatuya.tuya_prop_float(dev, ent, prop)
        return r
    }

    /// a property's value as 0 or 1 (0 when it has none)
    public static func tuya_prop_bool(_ dev: OpaquePointer, _ ent: String?, _ prop: String?) -> Int32 {
        let r = CSeatuya.tuya_prop_bool(dev, ent, prop)
        return r
    }

    /// set a property to an int, by the rules of the model
    public static func tuya_prop_set_int(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_prop_set_int(dev, ent, prop, value)
        return r
    }

    /// set a property to a double, by the rules of the model
    public static func tuya_prop_set_float(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ value: Double) -> Int32 {
        let r = CSeatuya.tuya_prop_set_float(dev, ent, prop, value)
        return r
    }

    /// set a property to 0 or 1, by the rules of the model
    public static func tuya_prop_set_bool(_ dev: OpaquePointer, _ ent: String?, _ prop: String?, _ value: Int32) -> Int32 {
        let r = CSeatuya.tuya_prop_set_bool(dev, ent, prop, value)
        return r
    }

    // MARK: - Device classes

    /// an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
    public static func tuya_obj_open(_ dev: OpaquePointer) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_obj_open(dev, &_out)
        return (r, _out)
    }

    /// free the handle
    public static func tuya_obj_free(_ o: OpaquePointer) {
        CSeatuya.tuya_obj_free(o)
    }

    /// obj role dp (seatuya_class(3))
    public static func tuya_obj_role_dp(_ o: OpaquePointer, _ role: String?) -> Int32 {
        let r = CSeatuya.tuya_obj_role_dp(o, role)
        return r
    }

    /// obj has role (seatuya_class(3))
    public static func tuya_obj_has_role(_ o: OpaquePointer, _ role: String?) -> Int32 {
        let r = CSeatuya.tuya_obj_has_role(o, role)
        return r
    }

    /// is (seatuya_class(3))
    public static func tuya_is(_ o: OpaquePointer, _ stem: String?) -> Int32 {
        let r = CSeatuya.tuya_is(o, stem)
        return r
    }

    /// obj get num (seatuya_class(3))
    public static func tuya_obj_get_num(_ o: OpaquePointer, _ role: String?) -> Double {
        let r = CSeatuya.tuya_obj_get_num(o, role)
        return r
    }

    /// obj get bool (seatuya_class(3))
    public static func tuya_obj_get_bool(_ o: OpaquePointer, _ role: String?) -> Int32 {
        let r = CSeatuya.tuya_obj_get_bool(o, role)
        return r
    }

    /// switchable on (seatuya_class(3))
    public static func tuya_switchable_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_switchable_on(o)
        return r
    }

    /// switchable off (seatuya_class(3))
    public static func tuya_switchable_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_switchable_off(o)
        return r
    }

    /// switchable toggle (seatuya_class(3))
    public static func tuya_switchable_toggle(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_switchable_toggle(o)
        return r
    }

    /// switchable is on (seatuya_class(3))
    public static func tuya_switchable_is_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_switchable_is_on(o)
        return r
    }

    /// dimmable set percent (seatuya_class(3))
    public static func tuya_dimmable_set_percent(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_dimmable_set_percent(o, pct)
        return r
    }

    /// dimmable get percent (seatuya_class(3))
    public static func tuya_dimmable_get_percent(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_dimmable_get_percent(o)
        return r
    }

    /// mode set (seatuya_class(3))
    public static func tuya_mode_set(_ o: OpaquePointer, _ role: String?, _ mode: String?) -> Int32 {
        let r = CSeatuya.tuya_mode_set(o, role, mode)
        return r
    }

    /// climate set temp (seatuya_class(3))
    public static func tuya_climate_set_temp(_ o: OpaquePointer, _ celsius: Double) -> Int32 {
        let r = CSeatuya.tuya_climate_set_temp(o, celsius)
        return r
    }

    /// climate get temp (seatuya_class(3))
    public static func tuya_climate_get_temp(_ o: OpaquePointer) -> Double {
        let r = CSeatuya.tuya_climate_get_temp(o)
        return r
    }

    /// climate set mode (seatuya_class(3))
    public static func tuya_climate_set_mode(_ o: OpaquePointer, _ mode: String?) -> Int32 {
        let r = CSeatuya.tuya_climate_set_mode(o, mode)
        return r
    }

    /// climate set preset (seatuya_class(3))
    public static func tuya_climate_set_preset(_ o: OpaquePointer, _ preset: String?) -> Int32 {
        let r = CSeatuya.tuya_climate_set_preset(o, preset)
        return r
    }

    /// bulb on (seatuya_class(3))
    public static func tuya_bulb_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_bulb_on(o)
        return r
    }

    /// bulb off (seatuya_class(3))
    public static func tuya_bulb_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_bulb_off(o)
        return r
    }

    /// bulb set brightness (seatuya_class(3))
    public static func tuya_bulb_set_brightness(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_bulb_set_brightness(o, pct)
        return r
    }

    /// bulb set color temp (seatuya_class(3))
    public static func tuya_bulb_set_color_temp(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_bulb_set_color_temp(o, pct)
        return r
    }

    /// outlet on (seatuya_class(3))
    public static func tuya_outlet_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_outlet_on(o)
        return r
    }

    /// outlet off (seatuya_class(3))
    public static func tuya_outlet_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_outlet_off(o)
        return r
    }

    /// outlet power w (seatuya_class(3))
    public static func tuya_outlet_power_w(_ o: OpaquePointer) -> Double {
        let r = CSeatuya.tuya_outlet_power_w(o)
        return r
    }

    /// outlet energy kwh (seatuya_class(3))
    public static func tuya_outlet_energy_kwh(_ o: OpaquePointer) -> Double {
        let r = CSeatuya.tuya_outlet_energy_kwh(o)
        return r
    }

    /// cover open (seatuya_class(3))
    public static func tuya_cover_open(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_cover_open(o)
        return r
    }

    /// cover close (seatuya_class(3))
    public static func tuya_cover_close(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_cover_close(o)
        return r
    }

    /// cover stop (seatuya_class(3))
    public static func tuya_cover_stop(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_cover_stop(o)
        return r
    }

    /// cover set position (seatuya_class(3))
    public static func tuya_cover_set_position(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_cover_set_position(o, pct)
        return r
    }

    /// cover get position (seatuya_class(3))
    public static func tuya_cover_get_position(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_cover_get_position(o)
        return r
    }

    /// fan on (seatuya_class(3))
    public static func tuya_fan_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_fan_on(o)
        return r
    }

    /// fan off (seatuya_class(3))
    public static func tuya_fan_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_fan_off(o)
        return r
    }

    /// fan set speed (seatuya_class(3))
    public static func tuya_fan_set_speed(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_fan_set_speed(o, pct)
        return r
    }

    /// fan set preset (seatuya_class(3))
    public static func tuya_fan_set_preset(_ o: OpaquePointer, _ preset: String?) -> Int32 {
        let r = CSeatuya.tuya_fan_set_preset(o, preset)
        return r
    }

    /// humidifier on (seatuya_class(3))
    public static func tuya_humidifier_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_humidifier_on(o)
        return r
    }

    /// humidifier off (seatuya_class(3))
    public static func tuya_humidifier_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_humidifier_off(o)
        return r
    }

    /// humidifier set target (seatuya_class(3))
    public static func tuya_humidifier_set_target(_ o: OpaquePointer, _ rh: Int32) -> Int32 {
        let r = CSeatuya.tuya_humidifier_set_target(o, rh)
        return r
    }

    /// humidifier set mode (seatuya_class(3))
    public static func tuya_humidifier_set_mode(_ o: OpaquePointer, _ mode: String?) -> Int32 {
        let r = CSeatuya.tuya_humidifier_set_mode(o, mode)
        return r
    }

    /// vacuum start (seatuya_class(3))
    public static func tuya_vacuum_start(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_vacuum_start(o)
        return r
    }

    /// vacuum stop (seatuya_class(3))
    public static func tuya_vacuum_stop(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_vacuum_stop(o)
        return r
    }

    /// vacuum return to base (seatuya_class(3))
    public static func tuya_vacuum_return_to_base(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_vacuum_return_to_base(o)
        return r
    }

    /// lock unlock (seatuya_class(3))
    public static func tuya_lock_unlock(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_lock_unlock(o)
        return r
    }

    /// lock is locked (seatuya_class(3))
    public static func tuya_lock_is_locked(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_lock_is_locked(o)
        return r
    }

    /// water heater on (seatuya_class(3))
    public static func tuya_water_heater_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_water_heater_on(o)
        return r
    }

    /// water heater off (seatuya_class(3))
    public static func tuya_water_heater_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_water_heater_off(o)
        return r
    }

    /// water heater set temp (seatuya_class(3))
    public static func tuya_water_heater_set_temp(_ o: OpaquePointer, _ celsius: Double) -> Int32 {
        let r = CSeatuya.tuya_water_heater_set_temp(o, celsius)
        return r
    }

    /// water heater get temp (seatuya_class(3))
    public static func tuya_water_heater_get_temp(_ o: OpaquePointer) -> Double {
        let r = CSeatuya.tuya_water_heater_get_temp(o)
        return r
    }

    /// valve open (seatuya_class(3))
    public static func tuya_valve_open(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_valve_open(o)
        return r
    }

    /// valve close (seatuya_class(3))
    public static func tuya_valve_close(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_valve_close(o)
        return r
    }

    /// siren on (seatuya_class(3))
    public static func tuya_siren_on(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_siren_on(o)
        return r
    }

    /// siren off (seatuya_class(3))
    public static func tuya_siren_off(_ o: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_siren_off(o)
        return r
    }

    /// siren set volume (seatuya_class(3))
    public static func tuya_siren_set_volume(_ o: OpaquePointer, _ pct: Int32) -> Int32 {
        let r = CSeatuya.tuya_siren_set_volume(o, pct)
        return r
    }

    /// siren set tone (seatuya_class(3))
    public static func tuya_siren_set_tone(_ o: OpaquePointer, _ tone: String?) -> Int32 {
        let r = CSeatuya.tuya_siren_set_tone(o, tone)
        return r
    }

    // MARK: - The Tuya cloud

    /// a client of the Tuya cloud's OpenAPI, a handle into *out
    public static func tuya_cloud_new(_ region: String?, _ key: String?, _ secret: String?) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_cloud_new(region, key, secret, &_out)
        return (r, _out)
    }

    /// free the handle
    public static func tuya_cloud_free(_ c: OpaquePointer) {
        CSeatuya.tuya_cloud_free(c)
    }

    /// use the HTTPS transport of libseatuya_cloud
    public static func tuya_cloud_use_https(_ c: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_cloud_use_https(c)
        return r
    }

    /// a signed call of the OpenAPI, the result as JSON into *out
    public static func tuya_cloud_call(_ c: OpaquePointer, _ method: String?, _ path: String?, _ body: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_cloud_call(c, method, path, body, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a fact of a device (local_key, name, ...) into *out
    public static func tuya_cloud_device_info(_ c: OpaquePointer, _ device_id: String?, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_cloud_device_info(c, device_id, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the devices of the account of a device: how many, or a negative code
    public static func tuya_cloud_devices(_ c: OpaquePointer, _ device_id: String?) -> Int32 {
        let r = CSeatuya.tuya_cloud_devices(c, device_id)
        return r
    }

    /// a fact of the I-th device listed by tuya_cloud_devices into *out
    public static func tuya_cloud_device_at(_ c: OpaquePointer, _ i: Int32, _ key: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_cloud_device_at(c, i, key, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a device's thing model, as JSON text into *out
    public static func tuya_cloud_thing_model(_ c: OpaquePointer, _ device_id: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_cloud_thing_model(c, device_id, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// a thing model to the text of a .device file into *out
    public static func tuya_thing2dev(_ c: OpaquePointer, _ model_json: String?, _ product_id: String?, _ product_name: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_thing2dev(c, model_json, product_id, product_name, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// why the last call failed: the code, and the words into *out
    public static func tuya_cloud_error(_ c: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_cloud_error(c, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// make the report of a device product, the text of its .device into *out
    public static func tuya_report_make(_ c: OpaquePointer, _ device_id: String?) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_report_make(c, device_id, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// write the report made where tuya_model_load finds it, the path into *out
    public static func tuya_report_install(_ c: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_report_install(c, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }

    /// the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
    public static func tuya_report_state(_ c: OpaquePointer, _ product_id: String?) -> Int32 {
        let r = CSeatuya.tuya_report_state_of(c, product_id)
        return r
    }

    /// record the user's answer (1 yes, 0 no) for the report last made
    public static func tuya_report_answer(_ c: OpaquePointer, _ yes: Int32) -> Int32 {
        let r = CSeatuya.tuya_report_answer(c, yes)
        return r
    }

    /// send the kept report of a product after a yes
    public static func tuya_report_send(_ c: OpaquePointer, _ product_id: String?) -> Int32 {
        let r = CSeatuya.tuya_report_send(c, product_id)
        return r
    }

    /// the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
    public static func tuya_report_set_url(_ c: OpaquePointer, _ url: String?) -> Int32 {
        let r = CSeatuya.tuya_report_set_url(c, url)
        return r
    }

    /// the address reports go to, into *out (empty when there is none)
    public static func tuya_report_url(_ c: OpaquePointer) -> (Int32, String) {
        var _out: UnsafePointer<CChar>? = nil
        let r = CSeatuya.tuya_report_url(c, &_out)
        return (r, _out.map { String(cString: $0) } ?? "")
    }
}
