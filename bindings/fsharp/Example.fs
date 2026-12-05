/// Example.fs -- the F# binding, read-only: the device [sousvide] of
/// seatuya.conf, its data points, and nothing written.  dotnet run.
/// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
module Seatuya.FSharp.Example

open Seatuya.FSharp

[<EntryPoint>]
let main _ =
    printfn "seatuya %s" (Tuya.version ())
    try
        use d = Tuya.fromConfig "sousvide"
        printfn "device %s at %s, protocol %s" (Tuya.deviceId d) (Tuya.host d) (Tuya.protocol d)
        for KeyValue(dp, v) in Tuya.refresh d do
            printfn "dp %d = %s" dp (Tuya.text v)
        0
    with
    | Tuya.SeatuyaError(_, msg) ->
        eprintfn "example: %s" msg
        1
    | :? System.Collections.Generic.KeyNotFoundException as e ->
        eprintfn "example: %s" e.Message
        1
