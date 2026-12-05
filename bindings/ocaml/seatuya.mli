(* seatuya.mli -- the idiomatic layer of seatuya's OCaml binding, over the
   generated raw layer Seatuya_ffi:

     let d = Seatuya.open_device device_id "192.168.1.50" local_key "3.5" in
     let dps = Seatuya.refresh d in          (* [(1, Bool true); (2, Int 450) ...] *)
     Seatuya.set d 1 (Bool true);            (* one data point *)
     Seatuya.write d [ (1, Bool true); (2, Int 500) ];   (* several, in one frame *)
     Seatuya.close d;                        (* or with_device, or let the GC free it *)
     let k = Seatuya.from_config "sousvide" in   (* from seatuya.conf *)

   A failed call raises Error (code, message), code the TUYA_ERR_* status.
   The lower layers stay open: frame_build, send_raw, recv_frame,
   frame_decode and trace on the same device, and handle for any call of
   Seatuya_ffi.

   Copyright (c) 2026 David Walther.  ISC licence: see COPYING. *)

(** a failed call: its TUYA_ERR_* status, and "what: why" *)
exception Error of int * string

(** the library's version, "0.2.0" *)
val version : unit -> string

(** "3.5" as a TUYA_PROTO_* value *)
val parse_protocol : string -> int

(** a data point's value; an object or array comes as its JSON text *)
type value =
  | Bool of bool
  | Int of int
  | Number of float
  | Str of string
  | Json of string

(** the value as text: true, 450, 2.5, hello, or a JSON value's text *)
val string_of_value : value -> string

(** {1 Devices} *)

(** one device: freed by close, by with_device, or by the GC *)
type device

(** a device, connected to HOST (port 0: the default) in protocol VERSION
    ("3.5"), unless connect is false; timeout_ms: the default *)
val open_device :
  ?port:int -> ?timeout_ms:int -> ?connect:bool -> string -> string -> string -> string -> device

(** the device [NAME] of seatuya.conf at PATH (the usual place) *)
val from_config : ?path:string -> string -> device

(** frees the device; it may be called more than once *)
val close : device -> unit

(** F applied to the device, which is closed after, whatever happens *)
val with_device : device -> (device -> 'a) -> 'a

(** the raw handle, for Seatuya_ffi's calls: the layers stay open *)
val handle : device -> Seatuya_ffi.device

val reconnect : device -> unit
val disconnect : device -> unit
val device_id : device -> string
val host : device -> string

(** the protocol's name, "3.5" *)
val protocol : device -> string

(** the session's state, a TUYA_SESSION_* value *)
val session : device -> int

val is_connected : device -> bool
val is_established : device -> bool

(** {1 Data points}, in the order of their numbers *)

(** asks the device for its data points *)
val refresh : device -> (int * value) list

(** the data points the last exchange left *)
val dps : device -> (int * value) list

(** one data point's value *)
val get : device -> int -> value option

(** writes one data point *)
val set : device -> int -> value -> unit

(** writes the values in one frame, in the order of their numbers *)
val write : device -> (int * value) list -> unit

(** sends a heartbeat and waits for its answer *)
val ping : device -> unit

(** the last answer as the device sent it *)
val status_json : device -> string option

(** {1 Frames and bytes} (the lower layers) *)

(** an encrypted frame for the command (a tuya_cmd_* value), with
    payload ("": the command's own) *)
val frame_build : ?payload:string -> device -> int -> string

(** decrypts a received frame and keeps its data points *)
val frame_decode : device -> string -> unit

(** sends bytes as they are; how many were sent *)
val send_raw : device -> string -> int

(** receives one whole frame, of minsize bytes at least *)
val recv_frame : ?minsize:int -> device -> string

(** [f sent frame] for every frame sent (true) or received; None stops it.
    An exception in f goes no further. *)
val trace : device -> (bool -> string -> unit) option -> unit

(** {1 seatuya.conf} *)

(** seatuya.conf (seatuya.conf(5)), or a tinytuya.json *)
type config

(** the file at PATH (the usual place); Error says why it cannot be read *)
val load_config : ?tinytuya:bool -> ?path:string -> unit -> config

(** KEY in [TABLE] ("": tinytuya.json's top level) *)
val config_get : config -> string -> string -> string option

(** frees it; it may be called more than once *)
val close_config : config -> unit
