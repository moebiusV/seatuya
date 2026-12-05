/// test_fsharp.fs -- the F# binding (bindings/fsharp, over bindings/csharp)
/// against tests/fakedev: the scenario every binding's test follows.  Built
/// by tests/bindings.sh (warnings are errors) and run with SEATUYA_LIB,
/// FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
/// licence: see COPYING.
module TestFSharp

open System
open System.Diagnostics
open System.IO
open Seatuya
open Seatuya.FSharp
open Seatuya.FSharp.Tuya

let KEY = "0123456789abcdef"
let DEV = "bfa1b2c3d4e5f60718293a"
let TMP = Option.ofObj (Environment.GetEnvironmentVariable "TMPDIR_BIND") |> Option.defaultValue "."
let mutable failed = 0

let check name (got: 'a) (want: 'a) =
    if got = want then
        printfn "PASS: %s" name
    else
        printfn "FAIL: %s: got %A, want %A" name got want
        failed <- failed + 1

/// a map as "1=false 2=-5 3=hello 4=2.5"
let show (m: Map<int, Value>) =
    m |> Seq.map (fun (KeyValue(k, v)) -> sprintf "%d=%s" k (text v)) |> String.concat " "

let fake (v: string) (log: string) =
    let psi = ProcessStartInfo(Environment.GetEnvironmentVariable "FAKEDEV", RedirectStandardOutput = true)
    for a in [ "-v"; v; "-k"; KEY; "-i"; DEV; "-l"; log; "-t"; "60"
               "-s"; """{"1":false,"2":-5,"3":"hello","4":2.5}""" ] do
        psi.ArgumentList.Add a
    let p = Process.Start psi
    p.StandardOutput.ReadLine() |> ignore // "ready"
    p

let stop (p: Process) =
    p.Kill()
    p.WaitForExit()

let controls log =
    File.ReadAllLines log
    |> Array.filter (fun l -> l.Contains " CONTROL ")
    |> Array.map (fun l -> l.Substring(l.IndexOf ' ' + 1).Trim())
    |> String.concat "|"

/// opening DEV in VERSION: its error code, or 0
let openCode v =
    try
        use _ = openWith { defaultOptions with TimeoutMs = 500 } DEV "127.0.0.1" KEY v
        0
    with SeatuyaError(code, _) ->
        code

[<EntryPoint>]
let main _ =
    check "version" (version ()) "0.2.0"
    check "enum" (sprintf "%d%d" SeatuyaFFI.TUYA_ERR_TIMEOUT SeatuyaFFI.TUYA_PROTO_V35) "-63"
    check "errstr" (SeatuyaFFI.tuya_errstr SeatuyaFFI.TUYA_ERR_TIMEOUT) "timed out"
    check "a bad version" (openCode "9.9") SeatuyaFFI.TUYA_ERR_INVAL

    for v in [ "3.3"; "3.5" ] do
        let log = Path.Combine(TMP, sprintf "fake-fs-%s.log" v)
        check (v + " refused") (openCode v) SeatuyaFFI.TUYA_ERR_CONNECT
        let f = fake v log
        do
            use d = openDevice DEV "127.0.0.1" KEY v
            check (v + " established") (isEstablished d) true
            check (v + " device_id") (deviceId d) DEV
            check (v + " protocol") (protocol d) v
            check (v + " refresh") (show (refresh d)) "1=false 2=-5 3=hello 4=2.5"
            check (v + " get 3") (tryGet d 3) (Some(Str "hello"))
            check (v + " absent") (tryGet d 99) None
            set d 1 (Bool true)
            write d [ 3, Str "world"; 2, Int 450 ]
            check (v + " after the writes") (show (refresh d)) "1=true 2=450 3=world 4=2.5"
            let seen = ResizeArray<string>()
            trace d (Some(fun sent frame ->
                seen.Add((if sent then "out" else "in") + (if frame.Length > 20 then " frame" else ""))))
            ping d
            trace d None
            check (v + " trace: the heartbeat out, its answer in") (String.Join(",", seen)) "out frame,in frame"
            sendRaw d (frameBuild d SeatuyaFFI.TUYA_CMD_DP_QUERY None) |> ignore
            frameDecode d (recvFrame d 30)
            check (v + " frames by hand") (tryGet d 3) (Some(Str "world"))
            check (v + " status_json") ((statusJson d |> Option.defaultValue "").Contains "\"world\"") true
            // the last two writes the device is to receive
            set d 1 (Bool false)
            set d 2 (Int 7)
            close d
            check (v + " closed") (try handle d |> ignore; 0 with SeatuyaError(c, _) -> c) SeatuyaFFI.TUYA_ERR_STATE
        stop f
        check (v + " the device received") (controls log)
            "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"

    // the handshake a step at a time, through the raw layer
    do
        let f = fake "3.5" (Path.Combine(TMP, "fake-fs-hs.log"))
        let mutable h = 0n
        check "hs new" (SeatuyaFFI.tuya_new (&h, "3.5")) 0
        check "hs credentials" (SeatuyaFFI.tuya_set_credentials (h, DEV, KEY)) 0
        check "hs connect_tcp" (SeatuyaFFI.tuya_connect_tcp (h, "127.0.0.1", 0)) 0
        check "hs session_begin" (SeatuyaFFI.tuya_session_begin h) 0
        let buf = Array.zeroCreate<byte> 4096
        let n = SeatuyaFFI.tuya_recv_frame (h, Span<byte>(buf), 0)
        check "hs answer" (n > 0) true
        check "hs session_end" (SeatuyaFFI.tuya_session_end (h, ReadOnlySpan<byte>(buf, 0, max n 0))) 0
        check "hs established" (SeatuyaFFI.tuya_session h) SeatuyaFFI.TUYA_SESSION_ESTABLISHED
        SeatuyaFFI.tuya_free h
        stop f

    // seatuya.conf
    do
        let conf = Path.Combine(TMP, "seatuya-fs.conf")
        File.WriteAllText(conf, sprintf "[kitchen]\ndevice_id = \"%s\"\nlocal_key = \"%s\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n" DEV KEY)
        let f = fake "3.3" (Path.Combine(TMP, "fake-fs-conf.log"))
        do
            use d = fromConfigAt "kitchen" conf
            check "conf: from_config" (Map.tryFind 3 (refresh d)) (Some(Str "hello"))
        stop f
        do
            use c = loadConfig (Some conf)
            check "conf: get" (configGet c (Some "kitchen") "version") (Some "3.3")
            check "conf: absent key" (configGet c (Some "kitchen") "nothing") None
        check "conf: absent file"
            (try
                use _ = loadConfig (Some(Path.Combine(TMP, "absent.conf")))
                "loaded"
             with :? IOException -> "raised")
            "raised"

    printfn "%d failed" failed
    if failed = 0 then 0 else 1
