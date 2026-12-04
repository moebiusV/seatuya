// test_swift.swift -- the Swift binding (bindings/swift) against
// tests/fakedev: the scenario every binding's test follows.  Built by
// tests/bindings.sh as main.swift with the binding's sources, and run with
// FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.
import Foundation

let key = "0123456789abcdef"
let dev = "bfa1b2c3d4e5f60718293a"
let env = ProcessInfo.processInfo.environment
let tmp = env["TMPDIR_BIND"] ?? "."
var failed = 0

@MainActor func check<T: Equatable>(_ name: String, _ got: T, _ want: T) {
    if got == want {
        print("PASS: \(name)")
    } else {
        print("FAIL: \(name): got \(got), want \(want)")
        failed += 1
    }
}

func fake(_ version: String, _ log: String) -> Process {
    let p = Process()
    p.executableURL = URL(fileURLWithPath: env["FAKEDEV"]!)
    p.arguments = ["-v", version, "-k", key, "-i", dev, "-l", log, "-t", "60",
                   "-s", #"{"1":false,"2":-5,"3":"hello","4":2.5}"#]
    let out = Pipe()
    p.standardOutput = out
    try! p.run()
    var line = Data()
    while !line.contains(UInt8(ascii: "\n")) {          // "ready"
        let d = out.fileHandleForReading.availableData
        if d.isEmpty { break }
        line.append(d)
    }
    return p
}

func stop(_ p: Process) {
    p.terminate()
    p.waitUntilExit()
}

func controls(_ log: String) -> [String] {
    let text = (try? String(contentsOfFile: log, encoding: .utf8)) ?? ""
    return text.split(separator: "\n").filter { $0.contains(" CONTROL ") }.map { l in
        String(l[l.index(after: l.firstIndex(of: " ")!)...]).trimmingCharacters(in: .whitespaces)
    }
}

func code(_ fn: () throws -> Void) -> Int32 {
    do { try fn() } catch let e as SeatuyaError { return e.code } catch { return 1 }
    return 0
}

check("version", Seatuya.version(), "0.2.0")
check("enum", [SeatuyaFFI.Err.errTimeout.rawValue, SeatuyaFFI.ProtocolEnum.v35.rawValue, SeatuyaFFI.TUYA_PROTO_V35],
      [-6, 3, 3])
check("errstr", SeatuyaError(SeatuyaFFI.TUYA_ERR_TIMEOUT).err, .errTimeout)
check("a bad version", code { _ = try Device(deviceId: dev, host: "127.0.0.1", localKey: key, version: "9.9") },
      SeatuyaFFI.TUYA_ERR_INVAL)

for v in ["3.3", "3.5"] {
    let log = "\(tmp)/fake-swift-\(v).log"
    check("\(v) refused", code { _ = try Device(deviceId: dev, host: "127.0.0.1", localKey: key, version: v) },
          SeatuyaFFI.TUYA_ERR_CONNECT)

    let f = fake(v, log)
    let d = try! Device(deviceId: dev, host: "127.0.0.1", localKey: key, version: v)
    check("\(v) established", d.isEstablished, true)
    check("\(v) deviceId", d.deviceId, dev)
    check("\(v) protocol", d.protocolVersion, v)
    check("\(v) refresh", try! d.refresh(), [1: false, 2: -5, 3: "hello", 4: 2.5])
    check("\(v) [3]", d[3], "hello")
    check("\(v) absent", d[99], nil)
    try! d.set(1, true)
    try! d.write([3: "world", 2: 450])
    check("\(v) after the writes", try! d.refresh(), [1: true, 2: 450, 3: "world", 4: 2.5])
    var seen: [String] = []
    d.trace { sent, frame in seen.append("\(sent) \(frame.count > 20)") }
    try! d.ping()
    d.trace(nil)
    check("\(v) trace: the heartbeat out, its answer in", seen, ["true true", "false true"])
    let fr = try! d.frameBuild(SeatuyaFFI.TUYA_CMD_DP_QUERY)
    try! d.sendRaw(fr)
    try! d.frameDecode(try! d.recvFrame(minsize: 30))
    check("\(v) frames by hand", d[3], "world")
    check("\(v) statusJSON", d.statusJSON?.contains("\"world\"") ?? false, true)
    d.close()
    d.close()

    // v1's functions, on the same fake
    let old = Seatuya.create(dev, "127.0.0.1", key, v)!
    check("\(v) v1 isConnected", Seatuya.isConnected(old), true)
    check("\(v) v1 status", Seatuya.status(old)?.contains("\"world\"") ?? false, true)
    _ = Seatuya.turnOff(old, dp: 1)
    _ = Seatuya.setValue(old, dp: 2, value: 7)
    check("\(v) v1 getProtocol", Int(Seatuya.getProtocol(old)), v == "3.3" ? Protocol_.v33 : Protocol_.v35)
    Seatuya.destroy(old)
    stop(f)
    check("\(v) the device received", controls(log),
          ["CONTROL 1=true", #"CONTROL 2=450 3="world""#, "CONTROL 1=false", "CONTROL 2=7"])
}

// the handshake a step at a time, through the raw layer
do {
    let f = fake("3.5", "\(tmp)/fake-swift-hs.log")
    let (rc, hh) = SeatuyaFFI.tuya_new(SeatuyaFFI.TUYA_PROTO_V35)
    check("hs new", rc, 0)
    let h = hh!
    _ = SeatuyaFFI.tuya_set_credentials(h, dev, key)
    check("hs connect_tcp", SeatuyaFFI.tuya_connect_tcp(h, "127.0.0.1", 0), 0)
    check("hs session_begin", SeatuyaFFI.tuya_session_begin(h), 0)
    let (n, buf) = SeatuyaFFI.tuya_recv_frame(h, 4096, 0)
    check("hs answer", n > 0, true)
    check("hs session_end", SeatuyaFFI.tuya_session_end(h, buf), 0)
    check("hs established", SeatuyaFFI.tuya_session(h), SeatuyaFFI.TUYA_SESSION_ESTABLISHED)
    SeatuyaFFI.tuya_free(h)
    stop(f)
}

// seatuya.conf
do {
    let conf = "\(tmp)/seatuya-swift.conf"
    try! "[kitchen]\ndevice_id = \"\(dev)\"\nlocal_key = \"\(key)\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n"
        .write(toFile: conf, atomically: true, encoding: .utf8)
    let f = fake("3.3", "\(tmp)/fake-swift-conf.log")
    let d = try! Device.fromConfig("kitchen", path: conf)
    check("conf: fromConfig", try! d.refresh()[3], "hello")
    d.close()
    stop(f)
    let c = try! Config(path: conf)
    check("conf: get", c.get("kitchen", "version"), "3.3")
    check("conf: absent key", c.get("kitchen", "nothing"), nil)
    c.close()
    check("conf: absent file", (try? Config(path: "\(tmp)/absent.conf")) == nil, true)
}

print("\(failed) failed")
exit(failed > 0 ? 1 : 0)
