(* example.ml -- the OCaml binding, read-only: the device [sousvide] of
   seatuya.conf, its data points, and nothing written.

     ocamlopt -I /path/to/bindings/ocaml seatuya_ffi_stubs.c seatuya_ffi.ml \
         seatuya.mli seatuya.ml example.ml -o example -cclib -lseatuya

   Copyright (c) 2026 David Walther.  ISC licence: see COPYING. *)

let () =
  print_endline ("seatuya " ^ Seatuya.version ());
  match Seatuya.from_config "sousvide" with
  | exception Seatuya.Error (_, msg) ->
    prerr_endline ("example: " ^ msg);
    exit 1
  | d ->
    Seatuya.with_device d (fun d ->
        Printf.printf "device %s at %s, protocol %s\n" (Seatuya.device_id d) (Seatuya.host d)
          (Seatuya.protocol d);
        List.iter
          (fun (k, v) -> Printf.printf "dp %d = %s\n" k (Seatuya.string_of_value v))
          (Seatuya.refresh d))
