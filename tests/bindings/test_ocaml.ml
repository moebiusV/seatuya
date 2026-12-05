(* test_ocaml.ml -- the OCaml binding (bindings/ocaml) against
   tests/fakedev: the scenario every binding's test follows.  Built by
   tests/bindings.sh with ocamlopt, every warning an error, and run with
   FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
   licence: see COPYING. *)

module F = Seatuya_ffi

let key = "0123456789abcdef"
let dev = "bfa1b2c3d4e5f60718293a"
let failed = ref 0

let check name got want =
  if got = want then print_endline ("PASS: " ^ name)
  else begin
    Printf.printf "FAIL: %s: got [%s], want [%s]\n" name got want;
    incr failed
  end

let tmp = Option.value (Sys.getenv_opt "TMPDIR_BIND") ~default:"."

(* a map as "1=false 2=-5 3=hello 4=2.5" *)
let show m =
  String.concat " " (List.map (fun (k, v) -> string_of_int k ^ "=" ^ Seatuya.string_of_value v) m)

(* a fakedev, started and ready *)
let fake v log =
  let r, w = Unix.pipe ~cloexec:true () in
  let exe = Sys.getenv "FAKEDEV" in
  let pid =
    Unix.create_process exe
      [| exe; "-v"; v; "-k"; key; "-i"; dev; "-l"; log; "-t"; "60";
         "-s"; {|{"1":false,"2":-5,"3":"hello","4":2.5}|} |]
      Unix.stdin w Unix.stderr
  in
  Unix.close w;
  let ic = Unix.in_channel_of_descr r in
  ignore (input_line ic); (* "ready" *)
  (pid, ic)

let stop (pid, ic) =
  Unix.kill pid Sys.sigterm;
  ignore (Unix.waitpid [] pid);
  close_in ic

(* where SUB first comes in S *)
let find s sub =
  let n = String.length s and m = String.length sub in
  let rec go i = if i + m > n then None else if String.sub s i m = sub then Some i else go (i + 1) in
  go 0

(* the CONTROL lines of a fakedev's log *)
let controls log =
  let ic = open_in log in
  let rec go acc =
    match input_line ic with
    | l -> (
      match find l " CONTROL " with
      | Some i -> go (String.trim (String.sub l (i + 1) (String.length l - i - 1)) :: acc)
      | None -> go acc)
    | exception End_of_file -> List.rev acc
  in
  let r = go [] in
  close_in ic;
  String.concat "|" r

(* opening DEV in VERSION: its error code, or 0 *)
let open_code v =
  match Seatuya.open_device ~timeout_ms:500 dev "127.0.0.1" key v with
  | d -> Seatuya.close d; 0
  | exception Seatuya.Error (code, _) -> code

let contains s sub = find s sub <> None

let () =
  check "version" (Seatuya.version ()) "0.2.0";
  check "enum" (string_of_int F.tuya_err_timeout ^ string_of_int F.tuya_proto_v35) "-63";
  check "errstr" (F.tuya_errstr F.tuya_err_timeout) "timed out";
  check "a bad version" (string_of_int (open_code "9.9")) (string_of_int F.tuya_err_inval);
  List.iter
    (fun v ->
      let log = Printf.sprintf "%s/fake-ocaml-%s.log" tmp v in
      check (v ^ " refused") (string_of_int (open_code v)) (string_of_int F.tuya_err_connect);
      let p = fake v log in
      let d = Seatuya.open_device dev "127.0.0.1" key v in
      Seatuya.with_device d (fun d ->
          check (v ^ " established") (string_of_bool (Seatuya.is_established d)) "true";
          check (v ^ " device_id") (Seatuya.device_id d) dev;
          check (v ^ " protocol") (Seatuya.protocol d) v;
          check (v ^ " refresh") (show (Seatuya.refresh d)) "1=false 2=-5 3=hello 4=2.5";
          check (v ^ " get 3") (show [ (3, Option.get (Seatuya.get d 3)) ]) "3=hello";
          check (v ^ " absent") (string_of_bool (Seatuya.get d 99 = None)) "true";
          Seatuya.set d 1 (Bool true);
          Seatuya.write d [ (3, Str "world"); (2, Int 450) ];
          check (v ^ " after the writes") (show (Seatuya.refresh d)) "1=true 2=450 3=world 4=2.5";
          let seen = ref [] in
          Seatuya.trace d
            (Some
               (fun sent f ->
                 seen := ((if sent then "out" else "in") ^ if String.length f > 20 then " frame" else "")
                         :: !seen));
          Seatuya.ping d;
          Seatuya.trace d None;
          check (v ^ " trace: the heartbeat out, its answer in") (String.concat "," (List.rev !seen))
            "out frame,in frame";
          let f = Seatuya.frame_build d F.tuya_cmd_dp_query in
          ignore (Seatuya.send_raw d f);
          Seatuya.frame_decode d (Seatuya.recv_frame ~minsize:30 d);
          check (v ^ " frames by hand") (show [ (3, Option.get (Seatuya.get d 3)) ]) "3=world";
          check (v ^ " status_json")
            (string_of_bool (contains (Option.value (Seatuya.status_json d) ~default:"") {|"world"|}))
            "true";
          (* the last two writes the device is to receive *)
          Seatuya.set d 1 (Bool false);
          Seatuya.set d 2 (Int 7));
      Seatuya.close d;
      check (v ^ " closed")
        (match Seatuya.is_connected d with
         | _ -> "open"
         | exception Seatuya.Error (code, _) -> string_of_int code)
        (string_of_int F.tuya_err_state);
      stop p;
      check (v ^ " the device received") (controls log)
        {|CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7|})
    [ "3.3"; "3.5" ];

  (* the handshake a step at a time, through the raw layer *)
  let p = fake "3.5" (tmp ^ "/fake-ocaml-hs.log") in
  let rc, h = F.tuya_new "3.5" in
  check "hs new" (string_of_int rc) "0";
  check "hs credentials" (string_of_int (F.tuya_set_credentials h dev key)) "0";
  check "hs connect_tcp" (string_of_int (F.tuya_connect_tcp h "127.0.0.1" 0)) "0";
  check "hs session_begin" (string_of_int (F.tuya_session_begin h)) "0";
  let n, fr = F.tuya_recv_frame h 4096 0 in
  check "hs answer" (string_of_bool (n > 0)) "true";
  check "hs session_end" (string_of_int (F.tuya_session_end h fr)) "0";
  check "hs established" (string_of_int (F.tuya_session h)) (string_of_int F.tuya_session_established);
  F.tuya_free h;
  F.tuya_free h;
  check "hs freed"
    (match F.tuya_session h with _ -> "called" | exception Failure _ -> "Failure")
    "Failure";
  stop p;

  (* seatuya.conf *)
  let conf = tmp ^ "/seatuya-ocaml.conf" in
  let oc = open_out conf in
  Printf.fprintf oc "[kitchen]\ndevice_id = %S\nlocal_key = %S\nip = \"127.0.0.1\"\nversion = \"3.3\"\n" dev
    key;
  close_out oc;
  let p = fake "3.3" (tmp ^ "/fake-ocaml-conf.log") in
  Seatuya.with_device (Seatuya.from_config ~path:conf "kitchen") (fun d ->
      check "conf: from_config" (show (List.filter (fun (k, _) -> k = 3) (Seatuya.refresh d))) "3=hello");
  stop p;
  let c = Seatuya.load_config ~path:conf () in
  check "conf: get" (Option.value (Seatuya.config_get c "kitchen" "version") ~default:"-") "3.3";
  check "conf: absent key" (string_of_bool (Seatuya.config_get c "kitchen" "nothing" = None)) "true";
  Seatuya.close_config c;
  Seatuya.close_config c;
  check "conf: closed" (string_of_bool (Seatuya.config_get c "kitchen" "version" = None)) "true";
  check "conf: absent file"
    (match Seatuya.load_config ~path:(tmp ^ "/absent.conf") () with
     | _ -> "loaded"
     | exception Seatuya.Error _ -> "raised")
    "raised";
  Gc.full_major ();
  Printf.printf "%d failed\n" !failed;
  exit (if !failed = 0 then 0 else 1)
