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

    /// a string the caller frees: copied, then freed
    static func _take(_ p: UnsafeMutablePointer<CChar>?) -> String? {
        guard let p else { return nil }
        defer { CSeatuya.tuya_free_string(p) }
        return String(cString: p)
    }

    /// a string the library or the handle keeps: copied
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

    public static let TUYA_RECOMMENDED_BUFSIZE: Int32 = 1024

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

    // MARK: - Tuya command types

    // MARK: - Protocol versions

    // MARK: - Session state

    // MARK: - Socket state

    // MARK: - Opaque device handle

    // MARK: - Lifecycle

    /// a handle for a device, connected and its session negotiated
    @available(*, deprecated, message: "use tuya_open")
    public static func tuya_create(_ device_id: String?, _ address: String?, _ local_key: String?, _ version: String?) -> OpaquePointer? {
        let r = CSeatuya.tuya_create(device_id, address, local_key, version)
        return r
    }

    /// a handle for a device that speaks VERSION, not connected
    @available(*, deprecated, message: "use tuya_new")
    public static func tuya_alloc(_ version: String?) -> OpaquePointer? {
        let r = CSeatuya.tuya_alloc(version)
        return r
    }

    /// disconnect and free the handle
    @available(*, deprecated, message: "use tuya_free")
    public static func tuya_destroy(_ dev: OpaquePointer) {
        CSeatuya.tuya_destroy(dev)
    }

    // MARK: - Credentials

    /// set the device id and local key
    public static func tuya_set_credentials(_ dev: OpaquePointer, _ device_id: String?, _ local_key: String?) -> Int32 {
        let r = CSeatuya.tuya_set_credentials(dev, device_id, local_key)
        return r
    }

    /// the device id set
    @available(*, deprecated, message: "use tuya_device_id")
    public static func tuya_get_device_id(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_get_device_id(dev))
        return r
    }

    /// the local key set
    @available(*, deprecated, message: "use tuya_local_key")
    public static func tuya_get_local_key(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_get_local_key(dev))
        return r
    }

    /// the address connected to
    @available(*, deprecated, message: "use tuya_host")
    public static func tuya_get_ip(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_get_ip(dev))
        return r
    }

    // MARK: - Connection

    /// connect to the device at HOSTNAME, port 6668
    @available(*, deprecated, message: "use tuya_connect_port")
    public static func tuya_connect(_ dev: OpaquePointer, _ hostname: String?) -> Bool {
        let r = CSeatuya.tuya_connect(dev, hostname)
        return r
    }

    /// close the connection
    public static func tuya_disconnect(_ dev: OpaquePointer) {
        CSeatuya.tuya_disconnect(dev)
    }

    /// whether it is connected
    @available(*, deprecated, message: "use tuya_fd, -1 when not connected")
    public static func tuya_is_connected(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_is_connected(dev)
        return r
    }

    /// connect again, and negotiate the session again in 3.4 and 3.5
    @available(*, deprecated, message: "use tuya_reconnect_rc")
    public static func tuya_reconnect(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_reconnect(dev)
        return r
    }

    /// how many times a round trip retries
    @available(*, deprecated, message: "use tuya_set_retry")
    public static func tuya_set_retry_limit(_ dev: OpaquePointer, _ limit: Int32) {
        CSeatuya.tuya_set_retry_limit(dev, limit)
    }

    /// the milliseconds between retries
    @available(*, deprecated, message: "use tuya_set_retry")
    public static func tuya_set_retry_delay(_ dev: OpaquePointer, _ delay_ms: Int32) {
        CSeatuya.tuya_set_retry_delay(dev, delay_ms)
    }

    /// how many times a round trip retries
    @available(*, deprecated, message: "use tuya_retry_limit")
    public static func tuya_get_retry_limit(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_get_retry_limit(dev)
        return r
    }

    /// the milliseconds between retries
    @available(*, deprecated, message: "use tuya_retry_delay")
    public static func tuya_get_retry_delay(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_get_retry_delay(dev)
        return r
    }

    // MARK: - Session negotiation (required for protocol 3.4+)

    /// negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
    @available(*, deprecated, message: "tuya_connect_port negotiates")
    public static func tuya_negotiate_session(_ dev: OpaquePointer, _ local_key: String?) -> Bool {
        let r = CSeatuya.tuya_negotiate_session(dev, local_key)
        return r
    }

    /// send the first message of the negotiation
    @available(*, deprecated, message: "tuya_connect_port negotiates")
    public static func tuya_negotiate_session_start(_ dev: OpaquePointer, _ local_key: String?) -> Bool {
        let r = CSeatuya.tuya_negotiate_session_start(dev, local_key)
        return r
    }

    /// finish the negotiation with the device's answer
    @available(*, deprecated, message: "tuya_connect_port negotiates")
    public static func tuya_negotiate_session_finalize(_ dev: OpaquePointer, _ buf: [UInt8], _ local_key: String?) -> Bool {
        var _buf_m = buf
        let r = _buf_m.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_negotiate_session_finalize(dev, _buf_p.baseAddress, Int32(_buf_p.count), local_key)
        }
        return r
    }

    // MARK: - State queries

    /// the protocol version
    @available(*, deprecated, message: "use tuya_protocol")
    public static func tuya_get_protocol(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_get_protocol(dev).rawValue)
        return r
    }

    /// the state of the session
    @available(*, deprecated, message: "use tuya_session")
    public static func tuya_get_session_state(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_get_session_state(dev).rawValue)
        return r
    }

    /// the state of the connection
    @available(*, deprecated, message: "use tuya_socket")
    public static func tuya_get_socket_state(_ dev: OpaquePointer) -> Int32 {
        let r = Int32(truncatingIfNeeded: CSeatuya.tuya_get_socket_state(dev).rawValue)
        return r
    }

    /// the last error of the connection, an errno value
    @available(*, deprecated, message: "use tuya_errno")
    public static func tuya_get_last_error(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_get_last_error(dev)
        return r
    }

    /// the status code of the handle's last failing call, TUYA_OK when it succeeded
    public static func tuya_errno(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_errno(dev)
        return r
    }

    // MARK: - Async mode

    /// make receives return at once when nothing is waiting
    @available(*, deprecated, message: "use tuya_set_nonblocking")
    public static func tuya_set_async_mode(_ dev: OpaquePointer, _ async: Bool) {
        CSeatuya.tuya_set_async_mode(dev, async)
    }

    /// whether something is waiting to be read
    @available(*, deprecated, message: "use tuya_readable")
    public static func tuya_is_socket_readable(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_is_socket_readable(dev)
        return r
    }

    /// whether the connection can be written
    @available(*, deprecated, message: "use tuya_writable")
    public static func tuya_is_socket_writable(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_is_socket_writable(dev)
        return r
    }

    /// mark the session ready (async use, 3.4 and 3.5)
    @available(*, deprecated, message: "tuya_connect_port makes the session ready")
    public static func tuya_set_session_ready(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_set_session_ready(dev)
        return r
    }

    // MARK: - Message building and decoding

    /// a frame for CMD carrying PAYLOAD, into BUF
    @available(*, deprecated, message: "use tuya_frame_build")
    public static func tuya_build_message(_ dev: OpaquePointer, _ cmd: Int32, _ payload: String?, _ key: String?) -> (Int32, [UInt8]) {
        var _buf = [UInt8](repeating: 0, count: 1024)
        let r = _buf.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_build_message(dev, _buf_p.baseAddress, .init(rawValue: .init(truncatingIfNeeded: cmd)), payload, key)
        }
        return (r, r > 0 ? Array(_buf[0..<Int(r)]) : [])
    }

    /// the payload of the frames in BUF
    @available(*, deprecated, message: "use tuya_frame_decode")
    public static func tuya_decode_message(_ dev: OpaquePointer, _ buf: [UInt8], _ key: String?) -> String? {
        var _buf_m = buf
        let r = _buf_m.withUnsafeMutableBufferPointer { _buf_p in
            _take(CSeatuya.tuya_decode_message(dev, _buf_p.baseAddress, Int32(_buf_p.count), key))
        }
        return r
    }

    /// the JSON payload of CMD for a device
    @available(*, deprecated, message: "use tuya_frame_build with a NULL payload")
    public static func tuya_generate_payload(_ dev: OpaquePointer, _ cmd: Int32, _ device_id: String?, _ datapoints: String?) -> String? {
        let r = _take(CSeatuya.tuya_generate_payload(dev, .init(rawValue: .init(truncatingIfNeeded: cmd)), device_id, datapoints))
        return r
    }

    // MARK: - Raw send/receive

    /// send bytes as they are
    @available(*, deprecated, message: "use tuya_send_raw")
    public static func tuya_send(_ dev: OpaquePointer, _ buf: [UInt8]) -> Int32 {
        var _buf_m = buf
        let r = _buf_m.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_send(dev, _buf_p.baseAddress, Int32(_buf_p.count))
        }
        return r
    }

    /// receive bytes as they come
    @available(*, deprecated, message: "use tuya_recv_frame")
    public static func tuya_receive(_ dev: OpaquePointer, _ maxsize: Int32, _ minsize: Int32) -> (Int32, [UInt8]) {
        var _buf = [UInt8](repeating: 0, count: Int(max(maxsize, 1)))
        let _buf_size = Int32(_buf.count)
        let r = _buf.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_receive(dev, _buf_p.baseAddress, _buf_size, minsize)
        }
        return (r, r > 0 ? Array(_buf[0..<Int(r)]) : [])
    }

    // MARK: - High-level round-trip operations

    /// poll the data points named (device22 mode), or stop with NULL
    public static func tuya_set_device22(_ dev: OpaquePointer, _ null_dps_json: String?) {
        CSeatuya.tuya_set_device22(dev, null_dps_json)
    }

    /// whether device22 mode is on
    public static func tuya_is_device22(_ dev: OpaquePointer) -> Bool {
        let r = CSeatuya.tuya_is_device22(dev)
        return r
    }

    /// set data point DP to a boolean
    @available(*, deprecated, message: "use tuya_set_bool")
    public static func tuya_set_value_bool(_ dev: OpaquePointer, _ dp: Int32, _ value: Bool) -> String? {
        let r = _take(CSeatuya.tuya_set_value_bool(dev, dp, value))
        return r
    }

    /// set data point DP to an integer
    @available(*, deprecated, message: "use tuya_set_int")
    public static func tuya_set_value_int(_ dev: OpaquePointer, _ dp: Int32, _ value: Int32) -> String? {
        let r = _take(CSeatuya.tuya_set_value_int(dev, dp, value))
        return r
    }

    /// set data point DP to a string
    @available(*, deprecated, message: "use tuya_set_str")
    public static func tuya_set_value_string(_ dev: OpaquePointer, _ dp: Int32, _ value: String?) -> String? {
        let r = _take(CSeatuya.tuya_set_value_string(dev, dp, value))
        return r
    }

    /// set data point DP to a number
    @available(*, deprecated, message: "use tuya_set_double")
    public static func tuya_set_value_float(_ dev: OpaquePointer, _ dp: Int32, _ value: Double) -> String? {
        let r = _take(CSeatuya.tuya_set_value_float(dev, dp, value))
        return r
    }

    /// set the switch data point to true
    @available(*, deprecated, message: "use tuya_set_bool")
    public static func tuya_turn_on(_ dev: OpaquePointer, _ switch_dp: Int32) -> String? {
        let r = _take(CSeatuya.tuya_turn_on(dev, switch_dp))
        return r
    }

    /// set the switch data point to false
    @available(*, deprecated, message: "use tuya_set_bool")
    public static func tuya_turn_off(_ dev: OpaquePointer, _ switch_dp: Int32) -> String? {
        let r = _take(CSeatuya.tuya_turn_off(dev, switch_dp))
        return r
    }

    /// the device's data points
    @available(*, deprecated, message: "use tuya_refresh and the tuya_dp_* accessors")
    public static func tuya_status(_ dev: OpaquePointer) -> String? {
        let r = _take(CSeatuya.tuya_status(dev))
        return r
    }

    /// send a heartbeat
    @available(*, deprecated, message: "use tuya_ping")
    public static func tuya_heartbeat(_ dev: OpaquePointer) -> String? {
        let r = _take(CSeatuya.tuya_heartbeat(dev))
        return r
    }

    // MARK: - Memory management

    /// free a string the library returned to the caller
    @available(*, deprecated, message: "only for v1's strings; the 0.2.0 calls' strings are the handle's")
    public static func tuya_free_string(_ str: UnsafeMutablePointer<CChar>?) {
        CSeatuya.tuya_free_string(str)
    }

    // MARK: - Configuration files

    /// read seatuya.conf at PATH
    public static func tuya_conf_load(_ path: String?) -> OpaquePointer? {
        let r = CSeatuya.tuya_conf_load(path)
        return r
    }

    /// read tinytuya.json at PATH
    public static func tuya_conf_load_tinytuya(_ path: String?) -> OpaquePointer? {
        let r = CSeatuya.tuya_conf_load_tinytuya(path)
        return r
    }

    /// why the file was not read, or NULL
    public static func tuya_conf_error(_ conf: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_conf_error(conf))
        return r
    }

    /// the value of KEY in [TABLE]
    public static func tuya_conf_get(_ conf: OpaquePointer, _ table: String?, _ key: String?) -> String? {
        let r = _string(CSeatuya.tuya_conf_get(conf, table, key))
        return r
    }

    /// free the handle
    public static func tuya_conf_free(_ conf: OpaquePointer) {
        CSeatuya.tuya_conf_free(conf)
    }

    // MARK: - Constants

    // MARK: - The 0.2.0 interface: rules

    // MARK: - Protocol names

    /// a protocol version from its name, "3.1" to "3.5"
    public static func tuya_protocol_parse(_ s: String?) -> (Int32, Int32) {
        var _out: CSeatuya.tuya_protocol = .init(rawValue: 0)
        let r = CSeatuya.tuya_protocol_parse(s, &_out)
        return (r, Int32(truncatingIfNeeded: _out.rawValue))
    }

    /// the name of a protocol version, "3.3"
    public static func tuya_protocol_name(_ p: Int32) -> String? {
        let r = _string(CSeatuya.tuya_protocol_name(.init(rawValue: .init(truncatingIfNeeded: p))))
        return r
    }

    // MARK: - Handles

    /// a new handle, not connected, into *out
    public static func tuya_new(_ proto: Int32) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_new(&_out, .init(rawValue: .init(truncatingIfNeeded: proto)))
        return (r, _out)
    }

    /// a new handle into *out, its credentials set, connected and negotiated
    public static func tuya_open(_ device_id: String?, _ host: String?, _ local_key: String?, _ proto: Int32) -> (Int32, OpaquePointer?) {
        var _out: OpaquePointer? = nil
        let r = CSeatuya.tuya_open(&_out, device_id, host, local_key, .init(rawValue: .init(truncatingIfNeeded: proto)))
        return (r, _out)
    }

    /// disconnect and free a handle
    public static func tuya_free(_ dev: OpaquePointer) {
        CSeatuya.tuya_free(dev)
    }

    /// change the protocol of a handle that is not connected
    public static func tuya_set_protocol(_ dev: OpaquePointer, _ proto: Int32) -> Int32 {
        let r = CSeatuya.tuya_set_protocol(dev, .init(rawValue: .init(truncatingIfNeeded: proto)))
        return r
    }

    /// the device id
    public static func tuya_device_id(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_device_id(dev))
        return r
    }

    /// the local key
    public static func tuya_local_key(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_local_key(dev))
        return r
    }

    /// the host it connects to
    public static func tuya_host(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_host(dev))
        return r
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

    // MARK: - Connection

    /// connect to a host and port and negotiate the session
    public static func tuya_connect_port(_ dev: OpaquePointer, _ host: String?, _ port: Int32) -> Int32 {
        let r = CSeatuya.tuya_connect_port(dev, host, port)
        return r
    }

    /// carry on a non-blocking connect
    public static func tuya_connect_resume(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_connect_resume(dev)
        return r
    }

    /// reconnect to the same host, with a status code
    public static func tuya_reconnect_rc(_ dev: OpaquePointer) -> Int32 {
        let r = CSeatuya.tuya_reconnect_rc(dev)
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

    // MARK: - Poll set (device22)

    /// the data points a device22 status query asks for
    public static func tuya_set_poll_dps(_ dev: OpaquePointer, _ dps: [UInt16]) -> Int32 {
        let r = dps.withUnsafeBufferPointer { _dps_p in
            CSeatuya.tuya_set_poll_dps(dev, _dps_p.baseAddress, Int32(_dps_p.count))
        }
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

    /// the value at position i as text
    public static func tuya_dp_str_at(_ dev: OpaquePointer, _ i: Int32) -> String? {
        let r = _string(CSeatuya.tuya_dp_str_at(dev, i))
        return r
    }

    /// the data points as the device sent them, JSON
    public static func tuya_status_json(_ dev: OpaquePointer) -> String? {
        let r = _string(CSeatuya.tuya_status_json(dev))
        return r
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

    /// add a number with a fraction to the batch
    public static func tuya_write_double(_ dev: OpaquePointer, _ dp: UInt16, _ value: Double) -> Int32 {
        let r = CSeatuya.tuya_write_double(dev, dp, value)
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

    /// write one number with a fraction
    public static func tuya_set_double(_ dev: OpaquePointer, _ dp: UInt16, _ value: Double) -> Int32 {
        let r = CSeatuya.tuya_set_double(dev, dp, value)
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
    public static func tuya_send_raw(_ dev: OpaquePointer, _ buf: [UInt8]) -> Int32 {
        let r = buf.withUnsafeBufferPointer { _buf_p in
            CSeatuya.tuya_send_raw(dev, _buf_p.baseAddress, Int32(_buf_p.count))
        }
        return r
    }

    /// receive what bytes there are
    public static func tuya_recv_raw(_ dev: OpaquePointer, _ cap: Int32 = 4096) -> (Int32, [UInt8]) {
        var _buf = [UInt8](repeating: 0, count: Int(max(cap, 1)))
        let _buf_size = Int32(_buf.count)
        let r = _buf.withUnsafeMutableBufferPointer { _buf_p in
            CSeatuya.tuya_recv_raw(dev, _buf_p.baseAddress, _buf_size)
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
}
