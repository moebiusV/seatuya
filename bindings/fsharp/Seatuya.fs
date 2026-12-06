/// Seatuya.fs -- the F# binding of libseatuya: the module Seatuya.FSharp.Tuya,
/// an idiomatic layer over the C# binding (bindings/csharp), whose raw layer
/// SeatuyaFFI tools/genapi makes from api/seatuya.api.
///
///   open Seatuya.FSharp
///   use d = Tuya.openDevice deviceId "192.168.1.50" localKey "3.5"
///   let dps = Tuya.refresh d                    // map [1, Bool true; 2, Int 450]
///   Tuya.set d 1 (Tuya.Bool true)               // one data point
///   Tuya.write d [ 1, Tuya.Bool true; 2, Tuya.Int 500 ]   // several, one frame
///   use k = Tuya.fromConfig "sousvide"          // from seatuya.conf
///
/// A device is the C# Seatuya.Device: `use` (or Tuya.close) frees it.  A
/// failed call raises Seatuya.SeatuyaException; the active pattern
/// SeatuyaError (code, message) matches it.  The lower layers stay open:
/// the frame functions, and Tuya.handle for any call of SeatuyaFFI.
///
/// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
module Seatuya.FSharp.Tuya

open System
open System.Globalization
open System.Runtime.InteropServices
open Seatuya

/// a data point's value, by kind
type Value =
    | Bool of bool
    | Int of int
    | Number of float
    | Str of string
    /// an object or array, as its text
    | Json of string

/// a value as text: true, 450, 2.5, hello
let text v =
    match v with
    | Bool b -> if b then "true" else "false"
    | Int i -> string i
    | Number n -> n.ToString("R", CultureInfo.InvariantCulture)
    | Str s
    | Json s -> s

/// how a device is opened, beside its address and key
type Options =
    { /// 0: the protocol's port
      Port: int
      /// -1: the library's default
      TimeoutMs: int
      /// false: made but not connected
      Connect: bool }

let defaultOptions = { Port = 0; TimeoutMs = -1; Connect = true }

/// the status RC when it is not negative; else SeatuyaException
let check what rc =
    if rc < 0 then raise (SeatuyaException(rc, what)) else rc

/// a SeatuyaException: its TUYA_ERR_* code and its message
let (|SeatuyaError|_|) (e: exn) =
    match e with
    | :? SeatuyaException as s -> Some(s.Code, s.Message)
    | _ -> None

let private str (s: string) = if isNull s then "" else s

/// the library's version, "0.2.0"
let version () = str (SeatuyaFFI.tuya_version ())

/// "3.5" as a TUYA_PROTO_* value
let parseProtocol version = Device.ParseProtocol version

/// a device, connected, in protocol VERSION
let openDevice deviceId host localKey version : Device =
    new Device(deviceId, host, localKey, version)

/// a device, with OPTIONS
let openWith options deviceId host localKey version : Device =
    new Device(deviceId, host, localKey, version, options.Port, options.TimeoutMs, options.Connect)

/// the device [NAME] of seatuya.conf in the usual place
let fromConfig name : Device = Device.FromConfig name

/// the device [NAME] of the seatuya.conf at PATH
let fromConfigAt name path : Device = Device.FromConfig(name, path)

/// frees the device; it may be called more than once
let close (d: Device) = d.Dispose()

/// the raw handle, for SeatuyaFFI's calls: the layers stay open
let handle (d: Device) = d.Handle

let reconnect (d: Device) = d.Reconnect()
let disconnect (d: Device) = d.Disconnect()
let deviceId (d: Device) = str d.DeviceId
let host (d: Device) = str d.Host
/// the protocol's name, "3.5"
let protocol (d: Device) = str d.Protocol
let isConnected (d: Device) = d.IsConnected
let isEstablished (d: Device) = d.IsEstablished

let private valueAt (h: nativeint) i =
    let t = SeatuyaFFI.tuya_dp_type_at (h, i)
    let s () =
        let rc, p = SeatuyaFFI.tuya_dp_str_at (h, i)
        if rc = SeatuyaFFI.TUYA_OK then str (Marshal.PtrToStringUTF8 p) else ""
    if t = SeatuyaFFI.TUYA_VAL_BOOL then
        Some(Bool(SeatuyaFFI.tuya_dp_int_at (h, i) <> 0))
    elif t = SeatuyaFFI.TUYA_VAL_INT then
        Some(Int(SeatuyaFFI.tuya_dp_int_at (h, i)))
    elif t = SeatuyaFFI.TUYA_VAL_NUMBER then
        match Double.TryParse(s (), NumberStyles.Float, CultureInfo.InvariantCulture) with
        | true, n -> Some(Number n)
        | _ -> Some(Json(s ()))
    elif t = SeatuyaFFI.TUYA_VAL_STR then
        Some(Str(s ()))
    elif t = SeatuyaFFI.TUYA_VAL_JSON then
        Some(Json(s ()))
    else
        None

/// the data points the last exchange left, by number
let dps (d: Device) : Map<int, Value> =
    let h = d.Handle
    [ for i in 0 .. SeatuyaFFI.tuya_dp_count h - 1 do
          match valueAt h i with
          | Some v -> yield SeatuyaFFI.tuya_dp_id_at (h, i), v
          | None -> () ]
    |> Map.ofList

/// asks the device for its data points
let refresh (d: Device) =
    check "refresh" (SeatuyaFFI.tuya_refresh d.Handle) |> ignore
    dps d

/// one data point's value, if the device has it
let tryGet (d: Device) dp =
    let h = d.Handle
    let i = SeatuyaFFI.tuya_dp_index (h, dp)
    if i < 0 then None else valueAt h i

/// writes data points in one frame, in the order of their numbers
let write (d: Device) (values: (int * Value) list) =
    let h = d.Handle
    check "write" (SeatuyaFFI.tuya_write_begin h) |> ignore
    try
        for dp, v in List.sortBy fst values do
            let rc =
                match v with
                | Bool b -> SeatuyaFFI.tuya_write_bool (h, dp, (if b then 1 else 0))
                | Int i -> SeatuyaFFI.tuya_write_int (h, dp, i)
                | Number n ->
                    // the shortest text that round-trips, a point in every locale
                    if Double.IsFinite n then
                        SeatuyaFFI.tuya_write_number (h, dp, n.ToString("R", CultureInfo.InvariantCulture))
                    else
                        SeatuyaFFI.TUYA_ERR_INVAL
                | Str s
                | Json s -> SeatuyaFFI.tuya_write_str (h, dp, s)
            check (sprintf "dp %d" dp) rc |> ignore
    with _ ->
        SeatuyaFFI.tuya_write_abort h
        reraise ()
    check "write" (SeatuyaFFI.tuya_write_commit h) |> ignore

/// writes one data point
let set (d: Device) dp v = write d [ dp, v ]

/// sends a heartbeat and waits for its answer
let ping (d: Device) = d.Ping()

/// the last answer as the device sent it
let statusJson (d: Device) = Option.ofObj d.StatusJson

/// an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD (None: the
/// command's own)
let frameBuild (d: Device) cmd (payload: string option) = d.FrameBuild(cmd, Option.toObj payload)

/// decrypts a received frame and keeps its data points
let frameDecode (d: Device) (frame: byte[]) = d.FrameDecode(ReadOnlySpan<byte>(frame))

/// sends bytes as they are; how many were sent
let sendRaw (d: Device) (bytes: byte[]) = d.SendRaw(ReadOnlySpan<byte>(bytes))

/// receives one whole frame, of MINSIZE bytes at least
let recvFrame (d: Device) minsize = d.RecvFrame minsize

/// FN sent frame, for every frame sent (true) or received; None stops it
let trace (d: Device) (fn: (bool -> byte[] -> unit) option) =
    match fn with
    | Some f -> d.Trace(Action<bool, byte[]>(fun sent frame -> f sent frame))
    | None -> d.Trace null

/// seatuya.conf (seatuya.conf(5)) at PATH (None: the usual place); `use`
/// frees it
let loadConfig (path: string option) = new Config(Option.toObj path)

/// a tinytuya.json at PATH (None: the usual place)
let loadTinytuya (path: string option) = new Config(Option.toObj path, true)

/// KEY in [TABLE] (None: tinytuya.json's top level)
let configGet (c: Config) (table: string option) key = Option.ofObj (c.Get(Option.toObj table, key))
