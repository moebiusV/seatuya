(* seatuya.ml -- the idiomatic layer of seatuya's OCaml binding (see
   seatuya.mli).  Copyright (c) 2026 David Walther.  ISC licence: see
   COPYING. *)

module F = Seatuya_ffi

exception Error of int * string

let () =
  Printexc.register_printer (function
    | Error (code, msg) -> Some (Printf.sprintf "Seatuya.Error (%d, %S)" code msg)
    | _ -> None)

let fail rc what = raise (Error (rc, what ^ ": " ^ F.tuya_errstr rc))
let check what rc = if rc < 0 then fail rc what else rc
let check_ what rc = ignore (check what rc)
let version () = F.tuya_version ()

let parse_protocol v =
  let rc, p = F.tuya_protocol_parse v in
  check_ (Printf.sprintf "protocol %S" v) rc;
  p

type value =
  | Bool of bool
  | Int of int
  | Number of float
  | Str of string
  | Json of string

let string_of_value = function
  | Bool b -> string_of_bool b
  | Int i -> string_of_int i
  | Number x when Float.is_integer x -> Printf.sprintf "%.0f" x
  | Number x -> Printf.sprintf "%.15g" x
  | Str s | Json s -> s

(* a float as a JSON number: the shortest "%.{15,16,17}g" that reads back
   the same, always with a point (OCaml's printf does not use the locale) *)
let number_text x =
  let rec go p =
    let t = Printf.sprintf "%.*g" p x in
    if p >= 17 || float_of_string t = x then t else go (p + 1)
  in
  go 15

(* devices *)

type device = { h : F.device; mutable closed : bool }

let close d =
  if not d.closed then begin
    d.closed <- true;
    F.tuya_set_trace d.h None;
    F.tuya_free d.h
  end

let with_device d f = Fun.protect ~finally:(fun () -> close d) (fun () -> f d)

let handle d =
  if d.closed then raise (Error (F.tuya_err_state, "seatuya: the device is closed"));
  d.h

let open_device ?(port = 0) ?timeout_ms ?(connect = true) device_id host local_key version =
  let rc, h = F.tuya_new version in
  check_ (Printf.sprintf "tuya_new %S" version) rc;
  let d = { h; closed = false } in
  (try
     check_ "credentials" (F.tuya_set_credentials h device_id local_key);
     Option.iter (fun ms -> check_ "timeout" (F.tuya_set_timeout h ms)) timeout_ms;
     if connect then check_ ("connect " ^ host) (F.tuya_connect h host port)
   with e ->
     close d;
     raise e);
  d

(* seatuya.conf *)

type config = { mutable c : F.conf option }

let load_config ?(tinytuya = false) ?(path = "") () =
  let rc, c = (if tinytuya then F.tuya_conf_load_tinytuya else F.tuya_conf_load) path in
  if rc = F.tuya_err_nomem then
    raise (Error (F.tuya_err_nomem, "no memory for the configuration"));
  match F.tuya_conf_error c with
  | ec, m when ec <> F.tuya_ok || m <> "" ->
    F.tuya_conf_free c;
    raise (Error (F.tuya_err_inval, m))
  | _ -> { c = Some c }

let config_get cfg table key =
  match cfg.c with None -> None
  | Some c ->
    (match F.tuya_conf_get c table key with
     | rc, v when rc = F.tuya_ok -> Some v
     | _ -> None)

let close_config cfg =
  Option.iter F.tuya_conf_free cfg.c;
  cfg.c <- None

let from_config ?path name =
  let cfg = load_config ?path () in
  let get k = config_get cfg name k in
  let id = get "device_id" and ip = get "ip" and key = get "local_key" and v = get "version" in
  close_config cfg;
  match (id, ip, key) with
  | Some id, Some ip, Some key -> open_device id ip key (Option.value v ~default:"3.3")
  | _ ->
    raise (Error (F.tuya_err_inval, "seatuya: [" ^ name ^ "] lacks device_id, ip or local_key"))

(* connection *)

let reconnect d = check_ "reconnect" (F.tuya_reconnect (handle d))
let disconnect d = F.tuya_disconnect (handle d)
let device_id d = snd (F.tuya_device_id (handle d))
let host d = snd (F.tuya_host (handle d))

let protocol d =
  snd (F.tuya_protocol_name (F.tuya_protocol (handle d)))

let session d = F.tuya_session (handle d)
let is_connected d = F.tuya_fd (handle d) >= 0
let is_established d = session d = F.tuya_session_established

(* data points *)

let value_at h i =
  let str () = snd (F.tuya_dp_str_at h i) in
  let t = F.tuya_dp_type_at h i in
  if t = F.tuya_val_bool then Some (Bool (F.tuya_dp_int_at h i <> 0))
  else if t = F.tuya_val_int then Some (Int (F.tuya_dp_int_at h i))
  else if t = F.tuya_val_number then
    let s = str () in
    Some (match float_of_string_opt s with Some x -> Number x | None -> Json s)
  else if t = F.tuya_val_str then Some (Str (str ()))
  else if t = F.tuya_val_json then Some (Json (str ()))
  else None

let dps d =
  let h = handle d in
  List.init (F.tuya_dp_count h) (fun i -> (F.tuya_dp_id_at h i, value_at h i))
  |> List.filter_map (fun (k, v) -> Option.map (fun v -> (k, v)) v)
  |> List.sort (fun (a, _) (b, _) -> compare a b)

let refresh d =
  check_ "refresh" (F.tuya_refresh (handle d));
  dps d

let get d dp =
  let h = handle d in
  let i = F.tuya_dp_index h dp in
  if i < 0 then None else value_at h i

let write d values =
  let h = handle d in
  check_ "write" (F.tuya_write_begin h);
  (try
     List.sort (fun (a, _) (b, _) -> compare a b) values
     |> List.iter (fun (dp, v) ->
            check_ (Printf.sprintf "dp %d" dp)
              (match v with
               | Bool b -> F.tuya_write_bool h dp (if b then 1 else 0)
               | Int i -> F.tuya_write_int h dp i
               | Number x when Float.is_finite x -> F.tuya_write_number h dp (number_text x)
               | Number _ -> F.tuya_err_inval
               | Str s | Json s -> F.tuya_write_str h dp s))
   with e ->
     F.tuya_write_abort h;
     raise e);
  check_ "write" (F.tuya_write_commit h)

let set d dp v = write d [ (dp, v) ]
let ping d = check_ "ping" (F.tuya_ping (handle d))
let status_json d =
  match F.tuya_status_json (handle d) with
  | rc, s when rc = F.tuya_ok -> Some s
  | _ -> None

(* frames and bytes *)

let frame_build ?(payload = "") d cmd =
  let rc, f = F.tuya_frame_build (handle d) cmd payload F.tuya_max_frame in
  check_ "frame_build" rc;
  f

let frame_decode d f = check_ "frame_decode" (F.tuya_frame_decode (handle d) f)
let send_raw d b = check "send_raw" (F.tuya_send (handle d) b)

let recv_frame ?(minsize = 0) d =
  let rc, f = F.tuya_recv_frame (handle d) F.tuya_max_frame minsize in
  check_ "recv_frame" rc;
  f

let trace d f =
  F.tuya_set_trace (handle d) (Option.map (fun f tx frame -> f (tx <> 0) frame) f)
