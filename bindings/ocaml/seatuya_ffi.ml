(* seatuya_ffi.ml -- the raw layer of seatuya's OCaml binding: Seatuya_ffi.
   Made by tools/genapi from api/seatuya.api (make api): do not edit.
   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

   Every call of libseatuya (seatuya(3)) under its C name, through the C
   stubs of seatuya_ffi_stubs.c, and every constant and enum member as an
   int named in lower case (tuya_proto_v35).  An out argument is not
   passed but returned after the result, in a tuple; bytes are a string;
   a buffer the call fills is given by its size and returned as a
   string; an array is an int array.  A string argument "" is passed as
   NULL; a string result is copied (a string option when the call may
   return NULL).  A handle is freed by its free call or by the GC; any
   other call on a freed handle raises Failure.  A callback is a function
   option, kept while it is set.  The idiomatic layer is Seatuya. *)

(** tuya_device_t, a handle *)
type device

(** told of each frame sent or received *)
type trace_fn = int -> string -> unit

(** tuya_conf_t, a handle *)
type conf

(** tuya_obj_t, a handle *)
type obj

(** tuya_cloud_t, a handle *)
type cloud

(* enum tuya_err *)
let tuya_ok = 0
let tuya_err_inval = (-1)
let tuya_err_nomem = (-2)
let tuya_err_state = (-3)
let tuya_err_resolve = (-4)
let tuya_err_connect = (-5)
let tuya_err_timeout = (-6)
let tuya_err_io = (-7)
let tuya_err_protocol = (-8)
let tuya_err_crypto = (-9)
let tuya_err_session = (-10)
let tuya_err_device = (-11)
let tuya_err_nospace = (-12)
let tuya_err_again = (-13)
let tuya_err_absent = (-14)

(* enum tuya_command *)
let tuya_cmd_udp = 0
let tuya_cmd_ap_config = 1
let tuya_cmd_active = 2
let tuya_cmd_bind = 3
let tuya_cmd_rename_gw = 4
let tuya_cmd_rename_device = 5
let tuya_cmd_unbind = 6
let tuya_cmd_control = 7
let tuya_cmd_status = 8
let tuya_cmd_heart_beat = 9
let tuya_cmd_dp_query = 10
let tuya_cmd_query_wifi = 11
let tuya_cmd_token_bind = 12
let tuya_cmd_control_new = 13
let tuya_cmd_enable_wifi = 14
let tuya_cmd_dp_query_new = 16
let tuya_cmd_scene_execute = 17
let tuya_cmd_updatedps = 18
let tuya_cmd_udp_new = 19
let tuya_cmd_ap_config_new = 20
let tuya_cmd_get_local_time = 28
let tuya_cmd_weather_open = 32
let tuya_cmd_weather_data = 33
let tuya_cmd_state_upload_syn = 34
let tuya_cmd_state_upload_syn_recv = 35
let tuya_cmd_heart_beat_stop = 37
let tuya_cmd_stream_trans = 38
let tuya_cmd_get_wifi_status = 43
let tuya_cmd_wifi_connect_test = 44
let tuya_cmd_get_mac = 45
let tuya_cmd_get_ir_status = 46
let tuya_cmd_ir_tx_rx_test = 47
let tuya_cmd_lan_gw_active = 240
let tuya_cmd_lan_sub_dev_request = 241
let tuya_cmd_lan_delete_sub_dev = 242
let tuya_cmd_lan_report_sub_dev = 243
let tuya_cmd_lan_scene = 244
let tuya_cmd_lan_publish_cloud_config = 245
let tuya_cmd_lan_publish_app_config = 246
let tuya_cmd_lan_export_app_config = 247
let tuya_cmd_lan_publish_scene_panel = 248
let tuya_cmd_lan_remove_gw = 249
let tuya_cmd_lan_check_gw_update = 250
let tuya_cmd_lan_gw_update = 251
let tuya_cmd_lan_set_gw_channel = 252

(* enum tuya_protocol *)
let tuya_proto_v31 = 0
let tuya_proto_v33 = 1
let tuya_proto_v34 = 2
let tuya_proto_v35 = 3

(* enum tuya_session_state *)
let tuya_session_invalid = 0
let tuya_session_starting = 1
let tuya_session_finalizing = 2
let tuya_session_established = 3

(* enum tuya_socket_state *)
let tuya_sock_no_such_host = 0
let tuya_sock_no_sock_avail = 1
let tuya_sock_failed = 2
let tuya_sock_disconnected = 3
let tuya_sock_connecting = 4
let tuya_sock_connected = 5
let tuya_sock_ready = 6
let tuya_sock_receiving = 7

let tuya_default_port = 6668

let tuya_default_retry_limit = 5

let tuya_default_retry_delay_ms = 100

let tuya_default_timeout_ms = 1000

(* enum tuya_value_type *)
let tuya_val_none = 0
let tuya_val_bool = 1
let tuya_val_int = 2
let tuya_val_str = 3
let tuya_val_json = 4
let tuya_val_number = 5

let tuya_max_frame = 4096

(* enum tuya_report_state *)
let tuya_report_unasked = 0
let tuya_report_declined = 1
let tuya_report_accepted = 2
let tuya_report_sent = 3

(* ---- Version ---- *)

(** the library's version, "0.2.0" *)
external tuya_version : unit -> string
  = "seatuya_ffi_tuya_version"

(** the ABI generation, raised only when a symbol changes meaning or goes *)
external tuya_abi_version : unit -> int
  = "seatuya_ffi_tuya_abi_version"

(* ---- Status codes ---- *)

(** the words for a status code *)
external tuya_errstr : int -> string
  = "seatuya_ffi_tuya_errstr"

(* ---- Rules ---- *)

(* ---- Tuya command types ---- *)

(* ---- Protocol versions ---- *)

(* ---- Session state ---- *)

(* ---- Socket state ---- *)

(* ---- Opaque device handle ---- *)

(* ---- Constants ---- *)

(* ---- Protocol names ---- *)

(** a protocol version from its name, "3.1" to "3.5" *)
external tuya_protocol_parse : string -> int * int
  = "seatuya_ffi_tuya_protocol_parse"

(** the name of a protocol version, "3.3", into *out *)
external tuya_protocol_name : int -> int * string
  = "seatuya_ffi_tuya_protocol_name"

(* ---- Handles ---- *)

(** a new handle, not connected, into *out *)
external tuya_new : string -> int * device
  = "seatuya_ffi_tuya_new"

(** a new handle into *out, its credentials set, connected and negotiated *)
external tuya_open : string -> string -> string -> string -> int * device
  = "seatuya_ffi_tuya_open"

(** disconnect and free a handle *)
external tuya_free : device -> unit
  = "seatuya_ffi_tuya_free"

(** change the protocol of a handle that is not connected *)
external tuya_set_protocol : device -> string -> int
  = "seatuya_ffi_tuya_set_protocol"

(** set a handle's protocol and device22 from what is known of the product *)
external tuya_overlay_apply : device -> string -> string -> int
  = "seatuya_ffi_tuya_overlay_apply"

(** set the device id and local key *)
external tuya_set_credentials : device -> string -> string -> int
  = "seatuya_ffi_tuya_set_credentials"

(** the device id, into *out *)
external tuya_device_id : device -> int * string
  = "seatuya_ffi_tuya_device_id"

(** the local key, into *out *)
external tuya_local_key : device -> int * string
  = "seatuya_ffi_tuya_local_key"

(** the host it connects to, into *out *)
external tuya_host : device -> int * string
  = "seatuya_ffi_tuya_host"

(** the protocol version *)
external tuya_protocol : device -> int
  = "seatuya_ffi_tuya_protocol"

(** the state of the session *)
external tuya_session : device -> int
  = "seatuya_ffi_tuya_session"

(** the state of the socket *)
external tuya_socket : device -> int
  = "seatuya_ffi_tuya_socket"

(** the status code of the handle's last failing call, TUYA_OK when it succeeded *)
external tuya_errno : device -> int
  = "seatuya_ffi_tuya_errno"

(* ---- Connection ---- *)

(** connect to a host and port and negotiate the session *)
external tuya_connect : device -> string -> int -> int
  = "seatuya_ffi_tuya_connect"

(** carry on a non-blocking connect *)
external tuya_connect_resume : device -> int
  = "seatuya_ffi_tuya_connect_resume"

(** close the connection *)
external tuya_disconnect : device -> unit
  = "seatuya_ffi_tuya_disconnect"

(** reconnect to the same host, with a status code *)
external tuya_reconnect : device -> int
  = "seatuya_ffi_tuya_reconnect"

(** the socket, for an event loop; -1 when not connected *)
external tuya_fd : device -> int
  = "seatuya_ffi_tuya_fd"

(* ---- Timing and retry ---- *)

(** the deadline of a round trip, in milliseconds *)
external tuya_set_timeout : device -> int -> int
  = "seatuya_ffi_tuya_set_timeout"

(** how often, and how far apart, a failed exchange is retried *)
external tuya_set_retry : device -> int -> int -> int
  = "seatuya_ffi_tuya_set_retry"

(** the deadline of a round trip, in milliseconds *)
external tuya_timeout : device -> int
  = "seatuya_ffi_tuya_timeout"

(** how often a failed exchange is retried *)
external tuya_retry_limit : device -> int
  = "seatuya_ffi_tuya_retry_limit"

(** the milliseconds between retries *)
external tuya_retry_delay : device -> int
  = "seatuya_ffi_tuya_retry_delay"

(** non-blocking mode on (1) or off (0) *)
external tuya_set_nonblocking : device -> int -> int
  = "seatuya_ffi_tuya_set_nonblocking"

(* ---- device22 ---- *)

(** the data points a device22 status query asks for *)
external tuya_set_poll_dps : device -> int array -> int
  = "seatuya_ffi_tuya_set_poll_dps"

(** poll the data points named (device22 mode), or stop with NULL *)
external tuya_set_device22 : device -> string -> unit
  = "seatuya_ffi_tuya_set_device22"

(** whether device22 mode is on *)
external tuya_is_device22 : device -> bool
  = "seatuya_ffi_tuya_is_device22"

(* ---- Data points ---- *)

(** ask the device for its data points and keep them on the handle *)
external tuya_refresh : device -> int
  = "seatuya_ffi_tuya_refresh"

(** a heartbeat: whether the device answers *)
external tuya_ping : device -> int
  = "seatuya_ffi_tuya_ping"

(** how many data points the handle holds *)
external tuya_dp_count : device -> int
  = "seatuya_ffi_tuya_dp_count"

(** the position of data point dp, or -1 *)
external tuya_dp_index : device -> int -> int
  = "seatuya_ffi_tuya_dp_index"

(** the id of the data point at position i *)
external tuya_dp_id_at : device -> int -> int
  = "seatuya_ffi_tuya_dp_id_at"

(** the kind of the value at position i, enum tuya_value_type *)
external tuya_dp_type_at : device -> int -> int
  = "seatuya_ffi_tuya_dp_type_at"

(** the value at position i, a bool or int *)
external tuya_dp_int_at : device -> int -> int
  = "seatuya_ffi_tuya_dp_int_at"

(** the value at position i as text, into *out *)
external tuya_dp_str_at : device -> int -> int * string
  = "seatuya_ffi_tuya_dp_str_at"

(** the data points as the device sent them, JSON, into *out *)
external tuya_status_json : device -> int * string
  = "seatuya_ffi_tuya_status_json"

(* ---- Writing data points ---- *)

(** open a batch of writes *)
external tuya_write_begin : device -> int
  = "seatuya_ffi_tuya_write_begin"

(** add a bool (0 or 1) to the batch *)
external tuya_write_bool : device -> int -> int -> int
  = "seatuya_ffi_tuya_write_bool"

(** add an integer to the batch *)
external tuya_write_int : device -> int -> int -> int
  = "seatuya_ffi_tuya_write_int"

(** add a string to the batch *)
external tuya_write_str : device -> int -> string -> int
  = "seatuya_ffi_tuya_write_str"

(** add a number, given as text, to the batch *)
external tuya_write_number : device -> int -> string -> int
  = "seatuya_ffi_tuya_write_number"

(** send the batch in one frame and keep the answer *)
external tuya_write_commit : device -> int
  = "seatuya_ffi_tuya_write_commit"

(** drop the batch *)
external tuya_write_abort : device -> unit
  = "seatuya_ffi_tuya_write_abort"

(** write one bool (0 or 1) *)
external tuya_set_bool : device -> int -> int -> int
  = "seatuya_ffi_tuya_set_bool"

(** write one integer *)
external tuya_set_int : device -> int -> int -> int
  = "seatuya_ffi_tuya_set_int"

(** write one string *)
external tuya_set_str : device -> int -> string -> int
  = "seatuya_ffi_tuya_set_str"

(** write one number, given as text *)
external tuya_set_number : device -> int -> string -> int
  = "seatuya_ffi_tuya_set_number"

(* ---- Raw frames ---- *)

(** an encrypted frame for a command, into the caller's buffer *)
external tuya_frame_build : device -> int -> string -> int -> int * string
  = "seatuya_ffi_tuya_frame_build"

(** decrypt a received frame and keep its data points *)
external tuya_frame_decode : device -> string -> int
  = "seatuya_ffi_tuya_frame_decode"

(** send bytes as they are *)
external tuya_send : device -> string -> int
  = "seatuya_ffi_tuya_send"

(** receive what bytes there are *)
external tuya_recv : device -> int -> int * string
  = "seatuya_ffi_tuya_recv"

(** receive one whole frame *)
external tuya_recv_frame : device -> int -> int -> int * string
  = "seatuya_ffi_tuya_recv_frame"

(** 1 when a receive would not wait *)
external tuya_readable : device -> int
  = "seatuya_ffi_tuya_readable"

(** 1 when a send would not wait *)
external tuya_writable : device -> int
  = "seatuya_ffi_tuya_writable"

(** a function told of every frame, for debugging *)
external tuya_set_trace : device -> trace_fn option -> unit
  = "seatuya_ffi_tuya_set_trace"

(* ---- The handshake, step by step ---- *)

(** connect to a host and port without the handshake *)
external tuya_connect_tcp : device -> string -> int -> int
  = "seatuya_ffi_tuya_connect_tcp"

(** send the handshake's opening frame *)
external tuya_session_begin : device -> int
  = "seatuya_ffi_tuya_session_begin"

(** check the device's answer and send the closing frame *)
external tuya_session_end : device -> string -> int
  = "seatuya_ffi_tuya_session_end"

(* ---- Configuration files ---- *)

(** read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out *)
external tuya_conf_load : string -> int * conf
  = "seatuya_ffi_tuya_conf_load"

(** read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out *)
external tuya_conf_load_tinytuya : string -> int * conf
  = "seatuya_ffi_tuya_conf_load_tinytuya"

(** why the file was not read: the code, and the words into *out *)
external tuya_conf_error : conf -> int * string
  = "seatuya_ffi_tuya_conf_error"

(** the value of KEY in [TABLE], into *out *)
external tuya_conf_get : conf -> string -> string -> int * string
  = "seatuya_ffi_tuya_conf_get"

(** write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept *)
external tuya_conf_set : string -> string -> string -> string -> int
  = "seatuya_ffi_tuya_conf_set"

(** free the handle *)
external tuya_conf_free : conf -> unit
  = "seatuya_ffi_tuya_conf_free"

(* ---- Models and entities ---- *)

(** how many models there are *)
external tuya_model_count : unit -> int
  = "seatuya_ffi_tuya_model_count"

(** the stem of the Ith model (0 up, in the order of the stems), into *out *)
external tuya_model_at : int -> int * string
  = "seatuya_ffi_tuya_model_at"

(** the stem of the Ith model that lists the product id (run-time models first), into *out *)
external tuya_model_for_product : string -> int -> int * string
  = "seatuya_ffi_tuya_model_for_product"

(** a fact about the model of STEM, into *out *)
external tuya_model_info : string -> string -> int * string
  = "seatuya_ffi_tuya_model_info"

(** load the models of a .device file, or of every one in a directory, over those held: how many *)
external tuya_model_load : string -> int
  = "seatuya_ffi_tuya_model_load"

(** what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out *)
external tuya_model_error : unit -> int * string
  = "seatuya_ffi_tuya_model_error"

(** set a device's model, by stem or product id *)
external tuya_set_model : device -> string -> int
  = "seatuya_ffi_tuya_set_model"

(** the stem of the model a product id would get on this device, into *out *)
external tuya_match_model : device -> string -> int * string
  = "seatuya_ffi_tuya_match_model"

(** the stem of a device's model, into *out *)
external tuya_device_model : device -> int * string
  = "seatuya_ffi_tuya_device_model"

(** how many entities a device's model has *)
external tuya_entity_count : device -> int
  = "seatuya_ffi_tuya_entity_count"

(** the key of the Ith entity, into *out *)
external tuya_entity_at : device -> int -> int * string
  = "seatuya_ffi_tuya_entity_at"

(** a fact about an entity, into *out *)
external tuya_entity_info : device -> string -> string -> int * string
  = "seatuya_ffi_tuya_entity_info"

(** how many properties an entity has *)
external tuya_prop_count : device -> string -> int
  = "seatuya_ffi_tuya_prop_count"

(** the name of the Ith property of an entity, into *out *)
external tuya_prop_at : device -> string -> int -> int * string
  = "seatuya_ffi_tuya_prop_at"

(** a fact about a property, into *out *)
external tuya_prop_info : device -> string -> string -> string -> int * string
  = "seatuya_ffi_tuya_prop_info"

(** the value of a property, into *out *)
external tuya_get : device -> string -> string -> int * string
  = "seatuya_ffi_tuya_get"

(** set a property to a value, by the rules of the model *)
external tuya_set : device -> string -> string -> string -> int
  = "seatuya_ffi_tuya_set"

(** the ID=JSON lines tuya_set would write, into *out; writes nothing *)
external tuya_set_preview : device -> string -> string -> string -> int * string
  = "seatuya_ffi_tuya_set_preview"

(** why the last entity call failed, into *out *)
external tuya_entity_error : device -> int * string
  = "seatuya_ffi_tuya_entity_error"

(** TUYA_OK when a property has a value now *)
external tuya_prop_has_value : device -> string -> string -> int
  = "seatuya_ffi_tuya_prop_has_value"

(** a property's value as an int (0 when it has none) *)
external tuya_prop_int : device -> string -> string -> int
  = "seatuya_ffi_tuya_prop_int"

(** a property's value as a double (0 when it has none) *)
external tuya_prop_float : device -> string -> string -> float
  = "seatuya_ffi_tuya_prop_float"

(** a property's value as 0 or 1 (0 when it has none) *)
external tuya_prop_bool : device -> string -> string -> int
  = "seatuya_ffi_tuya_prop_bool"

(** set a property to an int, by the rules of the model *)
external tuya_prop_set_int : device -> string -> string -> int -> int
  = "seatuya_ffi_tuya_prop_set_int"

(** set a property to a double, by the rules of the model *)
external tuya_prop_set_float : device -> string -> string -> float -> int
  = "seatuya_ffi_tuya_prop_set_float"

(** set a property to 0 or 1, by the rules of the model *)
external tuya_prop_set_bool : device -> string -> string -> int -> int
  = "seatuya_ffi_tuya_prop_set_bool"

(* ---- Device classes ---- *)

(** an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) *)
external tuya_obj_open : device -> int * obj
  = "seatuya_ffi_tuya_obj_open"

(** free the handle *)
external tuya_obj_free : obj -> unit
  = "seatuya_ffi_tuya_obj_free"

(** obj role dp (seatuya_class(3)) *)
external tuya_obj_role_dp : obj -> string -> int
  = "seatuya_ffi_tuya_obj_role_dp"

(** obj has role (seatuya_class(3)) *)
external tuya_obj_has_role : obj -> string -> int
  = "seatuya_ffi_tuya_obj_has_role"

(** is (seatuya_class(3)) *)
external tuya_is : obj -> string -> int
  = "seatuya_ffi_tuya_is"

(** obj get num (seatuya_class(3)) *)
external tuya_obj_get_num : obj -> string -> float
  = "seatuya_ffi_tuya_obj_get_num"

(** obj get bool (seatuya_class(3)) *)
external tuya_obj_get_bool : obj -> string -> int
  = "seatuya_ffi_tuya_obj_get_bool"

(** switchable on (seatuya_class(3)) *)
external tuya_switchable_on : obj -> int
  = "seatuya_ffi_tuya_switchable_on"

(** switchable off (seatuya_class(3)) *)
external tuya_switchable_off : obj -> int
  = "seatuya_ffi_tuya_switchable_off"

(** switchable toggle (seatuya_class(3)) *)
external tuya_switchable_toggle : obj -> int
  = "seatuya_ffi_tuya_switchable_toggle"

(** switchable is on (seatuya_class(3)) *)
external tuya_switchable_is_on : obj -> int
  = "seatuya_ffi_tuya_switchable_is_on"

(** dimmable set percent (seatuya_class(3)) *)
external tuya_dimmable_set_percent : obj -> int -> int
  = "seatuya_ffi_tuya_dimmable_set_percent"

(** dimmable get percent (seatuya_class(3)) *)
external tuya_dimmable_get_percent : obj -> int
  = "seatuya_ffi_tuya_dimmable_get_percent"

(** mode set (seatuya_class(3)) *)
external tuya_mode_set : obj -> string -> string -> int
  = "seatuya_ffi_tuya_mode_set"

(** climate set temp (seatuya_class(3)) *)
external tuya_climate_set_temp : obj -> float -> int
  = "seatuya_ffi_tuya_climate_set_temp"

(** climate get temp (seatuya_class(3)) *)
external tuya_climate_get_temp : obj -> float
  = "seatuya_ffi_tuya_climate_get_temp"

(** climate set mode (seatuya_class(3)) *)
external tuya_climate_set_mode : obj -> string -> int
  = "seatuya_ffi_tuya_climate_set_mode"

(** climate set preset (seatuya_class(3)) *)
external tuya_climate_set_preset : obj -> string -> int
  = "seatuya_ffi_tuya_climate_set_preset"

(** bulb on (seatuya_class(3)) *)
external tuya_bulb_on : obj -> int
  = "seatuya_ffi_tuya_bulb_on"

(** bulb off (seatuya_class(3)) *)
external tuya_bulb_off : obj -> int
  = "seatuya_ffi_tuya_bulb_off"

(** bulb set brightness (seatuya_class(3)) *)
external tuya_bulb_set_brightness : obj -> int -> int
  = "seatuya_ffi_tuya_bulb_set_brightness"

(** bulb set color temp (seatuya_class(3)) *)
external tuya_bulb_set_color_temp : obj -> int -> int
  = "seatuya_ffi_tuya_bulb_set_color_temp"

(** outlet on (seatuya_class(3)) *)
external tuya_outlet_on : obj -> int
  = "seatuya_ffi_tuya_outlet_on"

(** outlet off (seatuya_class(3)) *)
external tuya_outlet_off : obj -> int
  = "seatuya_ffi_tuya_outlet_off"

(** outlet power w (seatuya_class(3)) *)
external tuya_outlet_power_w : obj -> float
  = "seatuya_ffi_tuya_outlet_power_w"

(** outlet energy kwh (seatuya_class(3)) *)
external tuya_outlet_energy_kwh : obj -> float
  = "seatuya_ffi_tuya_outlet_energy_kwh"

(** cover open (seatuya_class(3)) *)
external tuya_cover_open : obj -> int
  = "seatuya_ffi_tuya_cover_open"

(** cover close (seatuya_class(3)) *)
external tuya_cover_close : obj -> int
  = "seatuya_ffi_tuya_cover_close"

(** cover stop (seatuya_class(3)) *)
external tuya_cover_stop : obj -> int
  = "seatuya_ffi_tuya_cover_stop"

(** cover set position (seatuya_class(3)) *)
external tuya_cover_set_position : obj -> int -> int
  = "seatuya_ffi_tuya_cover_set_position"

(** cover get position (seatuya_class(3)) *)
external tuya_cover_get_position : obj -> int
  = "seatuya_ffi_tuya_cover_get_position"

(** fan on (seatuya_class(3)) *)
external tuya_fan_on : obj -> int
  = "seatuya_ffi_tuya_fan_on"

(** fan off (seatuya_class(3)) *)
external tuya_fan_off : obj -> int
  = "seatuya_ffi_tuya_fan_off"

(** fan set speed (seatuya_class(3)) *)
external tuya_fan_set_speed : obj -> int -> int
  = "seatuya_ffi_tuya_fan_set_speed"

(** fan set preset (seatuya_class(3)) *)
external tuya_fan_set_preset : obj -> string -> int
  = "seatuya_ffi_tuya_fan_set_preset"

(** humidifier on (seatuya_class(3)) *)
external tuya_humidifier_on : obj -> int
  = "seatuya_ffi_tuya_humidifier_on"

(** humidifier off (seatuya_class(3)) *)
external tuya_humidifier_off : obj -> int
  = "seatuya_ffi_tuya_humidifier_off"

(** humidifier set target (seatuya_class(3)) *)
external tuya_humidifier_set_target : obj -> int -> int
  = "seatuya_ffi_tuya_humidifier_set_target"

(** humidifier set mode (seatuya_class(3)) *)
external tuya_humidifier_set_mode : obj -> string -> int
  = "seatuya_ffi_tuya_humidifier_set_mode"

(** vacuum start (seatuya_class(3)) *)
external tuya_vacuum_start : obj -> int
  = "seatuya_ffi_tuya_vacuum_start"

(** vacuum stop (seatuya_class(3)) *)
external tuya_vacuum_stop : obj -> int
  = "seatuya_ffi_tuya_vacuum_stop"

(** vacuum return to base (seatuya_class(3)) *)
external tuya_vacuum_return_to_base : obj -> int
  = "seatuya_ffi_tuya_vacuum_return_to_base"

(** lock unlock (seatuya_class(3)) *)
external tuya_lock_unlock : obj -> int
  = "seatuya_ffi_tuya_lock_unlock"

(** lock is locked (seatuya_class(3)) *)
external tuya_lock_is_locked : obj -> int
  = "seatuya_ffi_tuya_lock_is_locked"

(** water heater on (seatuya_class(3)) *)
external tuya_water_heater_on : obj -> int
  = "seatuya_ffi_tuya_water_heater_on"

(** water heater off (seatuya_class(3)) *)
external tuya_water_heater_off : obj -> int
  = "seatuya_ffi_tuya_water_heater_off"

(** water heater set temp (seatuya_class(3)) *)
external tuya_water_heater_set_temp : obj -> float -> int
  = "seatuya_ffi_tuya_water_heater_set_temp"

(** water heater get temp (seatuya_class(3)) *)
external tuya_water_heater_get_temp : obj -> float
  = "seatuya_ffi_tuya_water_heater_get_temp"

(** valve open (seatuya_class(3)) *)
external tuya_valve_open : obj -> int
  = "seatuya_ffi_tuya_valve_open"

(** valve close (seatuya_class(3)) *)
external tuya_valve_close : obj -> int
  = "seatuya_ffi_tuya_valve_close"

(** siren on (seatuya_class(3)) *)
external tuya_siren_on : obj -> int
  = "seatuya_ffi_tuya_siren_on"

(** siren off (seatuya_class(3)) *)
external tuya_siren_off : obj -> int
  = "seatuya_ffi_tuya_siren_off"

(** siren set volume (seatuya_class(3)) *)
external tuya_siren_set_volume : obj -> int -> int
  = "seatuya_ffi_tuya_siren_set_volume"

(** siren set tone (seatuya_class(3)) *)
external tuya_siren_set_tone : obj -> string -> int
  = "seatuya_ffi_tuya_siren_set_tone"

(* ---- The Tuya cloud ---- *)

(** a client of the Tuya cloud's OpenAPI, a handle into *out *)
external tuya_cloud_new : string -> string -> string -> int * cloud
  = "seatuya_ffi_tuya_cloud_new"

(** free the handle *)
external tuya_cloud_free : cloud -> unit
  = "seatuya_ffi_tuya_cloud_free"

(** use the HTTPS transport of libseatuya_cloud *)
external tuya_cloud_use_https : cloud -> int
  = "seatuya_ffi_tuya_cloud_use_https"

(** a signed call of the OpenAPI, the result as JSON into *out *)
external tuya_cloud_call : cloud -> string -> string -> string -> int * string
  = "seatuya_ffi_tuya_cloud_call"

(** a fact of a device (local_key, name, ...) into *out *)
external tuya_cloud_device_info : cloud -> string -> string -> int * string
  = "seatuya_ffi_tuya_cloud_device_info"

(** the devices of the account of a device: how many, or a negative code *)
external tuya_cloud_devices : cloud -> string -> int
  = "seatuya_ffi_tuya_cloud_devices"

(** a fact of the I-th device listed by tuya_cloud_devices into *out *)
external tuya_cloud_device_at : cloud -> int -> string -> int * string
  = "seatuya_ffi_tuya_cloud_device_at"

(** a device's thing model, as JSON text into *out *)
external tuya_cloud_thing_model : cloud -> string -> int * string
  = "seatuya_ffi_tuya_cloud_thing_model"

(** a thing model to the text of a .device file into *out *)
external tuya_thing2dev : cloud -> string -> string -> string -> int * string
  = "seatuya_ffi_tuya_thing2dev"

(** why the last call failed: the code, and the words into *out *)
external tuya_cloud_error : cloud -> int * string
  = "seatuya_ffi_tuya_cloud_error"

(** make the report of a device product, the text of its .device into *out *)
external tuya_report_make : cloud -> string -> int * string
  = "seatuya_ffi_tuya_report_make"

(** write the report made where tuya_model_load finds it, the path into *out *)
external tuya_report_install : cloud -> int * string
  = "seatuya_ffi_tuya_report_install"

(** the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code *)
external tuya_report_state : cloud -> string -> int
  = "seatuya_ffi_tuya_report_state"

(** record the user's answer (1 yes, 0 no) for the report last made *)
external tuya_report_answer : cloud -> int -> int
  = "seatuya_ffi_tuya_report_answer"

(** send the kept report of a product after a yes *)
external tuya_report_send : cloud -> string -> int
  = "seatuya_ffi_tuya_report_send"

(** the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) *)
external tuya_report_set_url : cloud -> string -> int
  = "seatuya_ffi_tuya_report_set_url"

(** the address reports go to, into *out (empty when there is none) *)
external tuya_report_url : cloud -> int * string
  = "seatuya_ffi_tuya_report_url"
