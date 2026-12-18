# lib.cr -- the raw layer of seatuya's Crystal binding: the lib LibSeatuya.
# Made by tools/genapi from api/seatuya.api (make api): do not edit.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
# Every call of libseatuya (seatuya(3)) as a fun, with the C types as
# Crystal spells them: a string is UInt8* (String#to_unsafe, or
# String.new), a handle a pointer to an opaque struct, an enum an Int32
# with its members as constants of Seatuya::Raw.  Nothing is converted
# or freed for you: the idiomatic layer is the module Seatuya.

module Seatuya
  # the constants and enum members of seatuya.h
  module Raw
    TUYA_OK = 0
    TUYA_ERR_INVAL = -1
    TUYA_ERR_NOMEM = -2
    TUYA_ERR_STATE = -3
    TUYA_ERR_RESOLVE = -4
    TUYA_ERR_CONNECT = -5
    TUYA_ERR_TIMEOUT = -6
    TUYA_ERR_IO = -7
    TUYA_ERR_PROTOCOL = -8
    TUYA_ERR_CRYPTO = -9
    TUYA_ERR_SESSION = -10
    TUYA_ERR_DEVICE = -11
    TUYA_ERR_NOSPACE = -12
    TUYA_ERR_AGAIN = -13
    TUYA_ERR_ABSENT = -14
    TUYA_CMD_UDP = 0
    TUYA_CMD_AP_CONFIG = 1
    TUYA_CMD_ACTIVE = 2
    TUYA_CMD_BIND = 3
    TUYA_CMD_RENAME_GW = 4
    TUYA_CMD_RENAME_DEVICE = 5
    TUYA_CMD_UNBIND = 6
    TUYA_CMD_CONTROL = 7
    TUYA_CMD_STATUS = 8
    TUYA_CMD_HEART_BEAT = 9
    TUYA_CMD_DP_QUERY = 10
    TUYA_CMD_QUERY_WIFI = 11
    TUYA_CMD_TOKEN_BIND = 12
    TUYA_CMD_CONTROL_NEW = 13
    TUYA_CMD_ENABLE_WIFI = 14
    TUYA_CMD_DP_QUERY_NEW = 16
    TUYA_CMD_SCENE_EXECUTE = 17
    TUYA_CMD_UPDATEDPS = 18
    TUYA_CMD_UDP_NEW = 19
    TUYA_CMD_AP_CONFIG_NEW = 20
    TUYA_CMD_GET_LOCAL_TIME = 28
    TUYA_CMD_WEATHER_OPEN = 32
    TUYA_CMD_WEATHER_DATA = 33
    TUYA_CMD_STATE_UPLOAD_SYN = 34
    TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
    TUYA_CMD_HEART_BEAT_STOP = 37
    TUYA_CMD_STREAM_TRANS = 38
    TUYA_CMD_GET_WIFI_STATUS = 43
    TUYA_CMD_WIFI_CONNECT_TEST = 44
    TUYA_CMD_GET_MAC = 45
    TUYA_CMD_GET_IR_STATUS = 46
    TUYA_CMD_IR_TX_RX_TEST = 47
    TUYA_CMD_LAN_GW_ACTIVE = 240
    TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
    TUYA_CMD_LAN_DELETE_SUB_DEV = 242
    TUYA_CMD_LAN_REPORT_SUB_DEV = 243
    TUYA_CMD_LAN_SCENE = 244
    TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
    TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
    TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
    TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
    TUYA_CMD_LAN_REMOVE_GW = 249
    TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
    TUYA_CMD_LAN_GW_UPDATE = 251
    TUYA_CMD_LAN_SET_GW_CHANNEL = 252
    TUYA_PROTO_V31 = 0
    TUYA_PROTO_V33 = 1
    TUYA_PROTO_V34 = 2
    TUYA_PROTO_V35 = 3
    TUYA_SESSION_INVALID = 0
    TUYA_SESSION_STARTING = 1
    TUYA_SESSION_FINALIZING = 2
    TUYA_SESSION_ESTABLISHED = 3
    TUYA_SOCK_NO_SUCH_HOST = 0
    TUYA_SOCK_NO_SOCK_AVAIL = 1
    TUYA_SOCK_FAILED = 2
    TUYA_SOCK_DISCONNECTED = 3
    TUYA_SOCK_CONNECTING = 4
    TUYA_SOCK_CONNECTED = 5
    TUYA_SOCK_READY = 6
    TUYA_SOCK_RECEIVING = 7
    TUYA_DEFAULT_PORT = 6668
    TUYA_DEFAULT_RETRY_LIMIT = 5
    TUYA_DEFAULT_RETRY_DELAY_MS = 100
    TUYA_DEFAULT_TIMEOUT_MS = 1000
    TUYA_VAL_NONE = 0
    TUYA_VAL_BOOL = 1
    TUYA_VAL_INT = 2
    TUYA_VAL_STR = 3
    TUYA_VAL_JSON = 4
    TUYA_VAL_NUMBER = 5
    TUYA_MAX_FRAME = 4096
    TUYA_REPORT_UNASKED = 0
    TUYA_REPORT_DECLINED = 1
    TUYA_REPORT_ACCEPTED = 2
    TUYA_REPORT_SENT = 3
  end
end

@[Link("seatuya")]
lib LibSeatuya

  # ---- Version ----

  # the library's version, "0.2.0"
  fun tuya_version() : UInt8*

  # the ABI generation, raised only when a symbol changes meaning or goes
  fun tuya_abi_version() : Int32

  # ---- Status codes ----

  # the words for a status code
  fun tuya_errstr(err : Int32) : UInt8*

  # ---- Rules ----

  # ---- Tuya command types ----

  # ---- Protocol versions ----

  # ---- Session state ----

  # ---- Socket state ----

  # ---- Opaque device handle ----

  # an opaque handle
  type DeviceT = Void

  # ---- Constants ----

  # ---- Protocol names ----

  # a protocol version from its name, "3.1" to "3.5"
  fun tuya_protocol_parse(s : UInt8*, out_ : Int32*) : Int32

  # the name of a protocol version, "3.3", into *out
  fun tuya_protocol_name(p : Int32, out_ : UInt8**) : Int32

  # ---- Handles ----

  # a new handle, not connected, into *out
  fun tuya_new(out_ : DeviceT**, version : UInt8*) : Int32

  # a new handle into *out, its credentials set, connected and negotiated
  fun tuya_open(out_ : DeviceT**, device_id : UInt8*, host : UInt8*, local_key : UInt8*, version : UInt8*) : Int32

  # disconnect and free a handle
  fun tuya_free(dev : DeviceT*)

  # change the protocol of a handle that is not connected
  fun tuya_set_protocol(dev : DeviceT*, version : UInt8*) : Int32

  # set a handle's protocol and device22 from what is known of the product
  fun tuya_overlay_apply(dev : DeviceT*, product_id : UInt8*, config_stem : UInt8*) : Int32

  # set the device id and local key
  fun tuya_set_credentials(dev : DeviceT*, device_id : UInt8*, local_key : UInt8*) : Int32

  # the device id, into *out
  fun tuya_device_id(dev : DeviceT*, out_ : UInt8**) : Int32

  # the local key, into *out
  fun tuya_local_key(dev : DeviceT*, out_ : UInt8**) : Int32

  # the host it connects to, into *out
  fun tuya_host(dev : DeviceT*, out_ : UInt8**) : Int32

  # the protocol version
  fun tuya_protocol(dev : DeviceT*) : Int32

  # the state of the session
  fun tuya_session(dev : DeviceT*) : Int32

  # the state of the socket
  fun tuya_socket(dev : DeviceT*) : Int32

  # the status code of the handle's last failing call, TUYA_OK when it succeeded
  fun tuya_errno(dev : DeviceT*) : Int32

  # ---- Connection ----

  # connect to a host and port and negotiate the session
  fun tuya_connect(dev : DeviceT*, host : UInt8*, port : Int32) : Int32

  # carry on a non-blocking connect
  fun tuya_connect_resume(dev : DeviceT*) : Int32

  # close the connection
  fun tuya_disconnect(dev : DeviceT*)

  # reconnect to the same host, with a status code
  fun tuya_reconnect(dev : DeviceT*) : Int32

  # the socket, for an event loop; -1 when not connected
  fun tuya_fd(dev : DeviceT*) : Int64

  # ---- Timing and retry ----

  # the deadline of a round trip, in milliseconds
  fun tuya_set_timeout(dev : DeviceT*, ms : Int32) : Int32

  # how often, and how far apart, a failed exchange is retried
  fun tuya_set_retry(dev : DeviceT*, limit : Int32, delay_ms : Int32) : Int32

  # the deadline of a round trip, in milliseconds
  fun tuya_timeout(dev : DeviceT*) : Int32

  # how often a failed exchange is retried
  fun tuya_retry_limit(dev : DeviceT*) : Int32

  # the milliseconds between retries
  fun tuya_retry_delay(dev : DeviceT*) : Int32

  # non-blocking mode on (1) or off (0)
  fun tuya_set_nonblocking(dev : DeviceT*, enable : Int32) : Int32

  # ---- device22 ----

  # the data points a device22 status query asks for
  fun tuya_set_poll_dps(dev : DeviceT*, dps : UInt16*, n : Int32) : Int32

  # poll the data points named (device22 mode), or stop with NULL
  fun tuya_set_device22(dev : DeviceT*, null_dps_json : UInt8*)

  # whether device22 mode is on
  fun tuya_is_device22(dev : DeviceT*) : Bool

  # ---- Data points ----

  # ask the device for its data points and keep them on the handle
  fun tuya_refresh(dev : DeviceT*) : Int32

  # a heartbeat: whether the device answers
  fun tuya_ping(dev : DeviceT*) : Int32

  # how many data points the handle holds
  fun tuya_dp_count(dev : DeviceT*) : Int32

  # the position of data point dp, or -1
  fun tuya_dp_index(dev : DeviceT*, dp : UInt16) : Int32

  # the id of the data point at position i
  fun tuya_dp_id_at(dev : DeviceT*, i : Int32) : UInt16

  # the kind of the value at position i, enum tuya_value_type
  fun tuya_dp_type_at(dev : DeviceT*, i : Int32) : Int32

  # the value at position i, a bool or int
  fun tuya_dp_int_at(dev : DeviceT*, i : Int32) : Int32

  # the value at position i as text, into *out
  fun tuya_dp_str_at(dev : DeviceT*, i : Int32, out_ : UInt8**) : Int32

  # the data points as the device sent them, JSON, into *out
  fun tuya_status_json(dev : DeviceT*, out_ : UInt8**) : Int32

  # ---- Writing data points ----

  # open a batch of writes
  fun tuya_write_begin(dev : DeviceT*) : Int32

  # add a bool (0 or 1) to the batch
  fun tuya_write_bool(dev : DeviceT*, dp : UInt16, value : Int32) : Int32

  # add an integer to the batch
  fun tuya_write_int(dev : DeviceT*, dp : UInt16, value : Int32) : Int32

  # add a string to the batch
  fun tuya_write_str(dev : DeviceT*, dp : UInt16, value : UInt8*) : Int32

  # add a number, given as text, to the batch
  fun tuya_write_number(dev : DeviceT*, dp : UInt16, text : UInt8*) : Int32

  # send the batch in one frame and keep the answer
  fun tuya_write_commit(dev : DeviceT*) : Int32

  # drop the batch
  fun tuya_write_abort(dev : DeviceT*)

  # write one bool (0 or 1)
  fun tuya_set_bool(dev : DeviceT*, dp : UInt16, value : Int32) : Int32

  # write one integer
  fun tuya_set_int(dev : DeviceT*, dp : UInt16, value : Int32) : Int32

  # write one string
  fun tuya_set_str(dev : DeviceT*, dp : UInt16, value : UInt8*) : Int32

  # write one number, given as text
  fun tuya_set_number(dev : DeviceT*, dp : UInt16, text : UInt8*) : Int32

  # ---- Raw frames ----

  # an encrypted frame for a command, into the caller's buffer
  fun tuya_frame_build(dev : DeviceT*, cmd : Int32, payload : UInt8*, out_ : UInt8*, cap : Int32) : Int32

  # decrypt a received frame and keep its data points
  fun tuya_frame_decode(dev : DeviceT*, in_ : UInt8*, len : Int32) : Int32

  # send bytes as they are
  fun tuya_send(dev : DeviceT*, buf : UInt8*, len : Int32) : Int32

  # receive what bytes there are
  fun tuya_recv(dev : DeviceT*, buf : UInt8*, cap : Int32) : Int32

  # receive one whole frame
  fun tuya_recv_frame(dev : DeviceT*, buf : UInt8*, cap : Int32, minsize : Int32) : Int32

  # 1 when a receive would not wait
  fun tuya_readable(dev : DeviceT*) : Int32

  # 1 when a send would not wait
  fun tuya_writable(dev : DeviceT*) : Int32

  # told of each frame sent or received
  alias TraceFn = (Void*, Int32, UInt8*, Int32) -> Void

  # a function told of every frame, for debugging
  fun tuya_set_trace(dev : DeviceT*, cb : TraceFn, ctx : Void*)

  # ---- The handshake, step by step ----

  # connect to a host and port without the handshake
  fun tuya_connect_tcp(dev : DeviceT*, host : UInt8*, port : Int32) : Int32

  # send the handshake's opening frame
  fun tuya_session_begin(dev : DeviceT*) : Int32

  # check the device's answer and send the closing frame
  fun tuya_session_end(dev : DeviceT*, in_ : UInt8*, len : Int32) : Int32

  # ---- Configuration files ----

  # an opaque handle
  type ConfT = Void

  # read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
  fun tuya_conf_load(path : UInt8*, out_ : ConfT**) : Int32

  # read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
  fun tuya_conf_load_tinytuya(path : UInt8*, out_ : ConfT**) : Int32

  # why the file was not read: the code, and the words into *out
  fun tuya_conf_error(conf : ConfT*, out_ : UInt8**) : Int32

  # the value of KEY in [TABLE], into *out
  fun tuya_conf_get(conf : ConfT*, table : UInt8*, key : UInt8*, out_ : UInt8**) : Int32

  # write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
  fun tuya_conf_set(path : UInt8*, table : UInt8*, key : UInt8*, value : UInt8*) : Int32

  # free the handle
  fun tuya_conf_free(conf : ConfT*)

  # ---- Models and entities ----

  # how many models there are
  fun tuya_model_count() : Int32

  # the stem of the Ith model (0 up, in the order of the stems), into *out
  fun tuya_model_at(i : Int32, out_ : UInt8**) : Int32

  # the stem of the Ith model that lists the product id (run-time models first), into *out
  fun tuya_model_for_product(product_id : UInt8*, i : Int32, out_ : UInt8**) : Int32

  # a fact about the model of STEM, into *out
  fun tuya_model_info(stem : UInt8*, key : UInt8*, out_ : UInt8**) : Int32

  # load the models of a .device file, or of every one in a directory, over those held: how many
  fun tuya_model_load(path : UInt8*) : Int32

  # what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
  fun tuya_model_error(out_ : UInt8**) : Int32

  # set a device's model, by stem or product id
  fun tuya_set_model(dev : DeviceT*, stem_or_product : UInt8*) : Int32

  # the stem of the model a product id would get on this device, into *out
  fun tuya_match_model(dev : DeviceT*, product_id : UInt8*, out_ : UInt8**) : Int32

  # the stem of a device's model, into *out
  fun tuya_device_model(dev : DeviceT*, out_ : UInt8**) : Int32

  # how many entities a device's model has
  fun tuya_entity_count(dev : DeviceT*) : Int32

  # the key of the Ith entity, into *out
  fun tuya_entity_at(dev : DeviceT*, i : Int32, out_ : UInt8**) : Int32

  # a fact about an entity, into *out
  fun tuya_entity_info(dev : DeviceT*, ent : UInt8*, key : UInt8*, out_ : UInt8**) : Int32

  # how many properties an entity has
  fun tuya_prop_count(dev : DeviceT*, ent : UInt8*) : Int32

  # the name of the Ith property of an entity, into *out
  fun tuya_prop_at(dev : DeviceT*, ent : UInt8*, i : Int32, out_ : UInt8**) : Int32

  # a fact about a property, into *out
  fun tuya_prop_info(dev : DeviceT*, ent : UInt8*, prop : UInt8*, key : UInt8*, out_ : UInt8**) : Int32

  # the value of a property, into *out
  fun tuya_get(dev : DeviceT*, ent : UInt8*, prop : UInt8*, out_ : UInt8**) : Int32

  # set a property to a value, by the rules of the model
  fun tuya_set(dev : DeviceT*, ent : UInt8*, prop : UInt8*, value : UInt8*) : Int32

  # the ID=JSON lines tuya_set would write, into *out; writes nothing
  fun tuya_set_preview(dev : DeviceT*, ent : UInt8*, prop : UInt8*, value : UInt8*, out_ : UInt8**) : Int32

  # why the last entity call failed, into *out
  fun tuya_entity_error(dev : DeviceT*, out_ : UInt8**) : Int32

  # TUYA_OK when a property has a value now
  fun tuya_prop_has_value(dev : DeviceT*, ent : UInt8*, prop : UInt8*) : Int32

  # a property's value as an int (0 when it has none)
  fun tuya_prop_int(dev : DeviceT*, ent : UInt8*, prop : UInt8*) : Int32

  # a property's value as a double (0 when it has none)
  fun tuya_prop_float(dev : DeviceT*, ent : UInt8*, prop : UInt8*) : Float64

  # a property's value as 0 or 1 (0 when it has none)
  fun tuya_prop_bool(dev : DeviceT*, ent : UInt8*, prop : UInt8*) : Int32

  # set a property to an int, by the rules of the model
  fun tuya_prop_set_int(dev : DeviceT*, ent : UInt8*, prop : UInt8*, value : Int32) : Int32

  # set a property to a double, by the rules of the model
  fun tuya_prop_set_float(dev : DeviceT*, ent : UInt8*, prop : UInt8*, value : Float64) : Int32

  # set a property to 0 or 1, by the rules of the model
  fun tuya_prop_set_bool(dev : DeviceT*, ent : UInt8*, prop : UInt8*, value : Int32) : Int32

  # ---- Device classes ----

  # an opaque handle
  type ObjT = Void

  # an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
  fun tuya_obj_open(dev : DeviceT*, out_ : ObjT**) : Int32

  # free the handle
  fun tuya_obj_free(o : ObjT*)

  # obj role dp (seatuya_class(3))
  fun tuya_obj_role_dp(o : ObjT*, role : UInt8*) : Int32

  # obj has role (seatuya_class(3))
  fun tuya_obj_has_role(o : ObjT*, role : UInt8*) : Int32

  # is (seatuya_class(3))
  fun tuya_is(o : ObjT*, stem : UInt8*) : Int32

  # obj get num (seatuya_class(3))
  fun tuya_obj_get_num(o : ObjT*, role : UInt8*) : Float64

  # obj get bool (seatuya_class(3))
  fun tuya_obj_get_bool(o : ObjT*, role : UInt8*) : Int32

  # switchable on (seatuya_class(3))
  fun tuya_switchable_on(o : ObjT*) : Int32

  # switchable off (seatuya_class(3))
  fun tuya_switchable_off(o : ObjT*) : Int32

  # switchable toggle (seatuya_class(3))
  fun tuya_switchable_toggle(o : ObjT*) : Int32

  # switchable is on (seatuya_class(3))
  fun tuya_switchable_is_on(o : ObjT*) : Int32

  # dimmable set percent (seatuya_class(3))
  fun tuya_dimmable_set_percent(o : ObjT*, pct : Int32) : Int32

  # dimmable get percent (seatuya_class(3))
  fun tuya_dimmable_get_percent(o : ObjT*) : Int32

  # mode set (seatuya_class(3))
  fun tuya_mode_set(o : ObjT*, role : UInt8*, mode : UInt8*) : Int32

  # climate set temp (seatuya_class(3))
  fun tuya_climate_set_temp(o : ObjT*, celsius : Float64) : Int32

  # climate get temp (seatuya_class(3))
  fun tuya_climate_get_temp(o : ObjT*) : Float64

  # climate set mode (seatuya_class(3))
  fun tuya_climate_set_mode(o : ObjT*, mode : UInt8*) : Int32

  # climate set preset (seatuya_class(3))
  fun tuya_climate_set_preset(o : ObjT*, preset : UInt8*) : Int32

  # bulb on (seatuya_class(3))
  fun tuya_bulb_on(o : ObjT*) : Int32

  # bulb off (seatuya_class(3))
  fun tuya_bulb_off(o : ObjT*) : Int32

  # bulb set brightness (seatuya_class(3))
  fun tuya_bulb_set_brightness(o : ObjT*, pct : Int32) : Int32

  # bulb set color temp (seatuya_class(3))
  fun tuya_bulb_set_color_temp(o : ObjT*, pct : Int32) : Int32

  # outlet on (seatuya_class(3))
  fun tuya_outlet_on(o : ObjT*) : Int32

  # outlet off (seatuya_class(3))
  fun tuya_outlet_off(o : ObjT*) : Int32

  # outlet power w (seatuya_class(3))
  fun tuya_outlet_power_w(o : ObjT*) : Float64

  # outlet energy kwh (seatuya_class(3))
  fun tuya_outlet_energy_kwh(o : ObjT*) : Float64

  # cover open (seatuya_class(3))
  fun tuya_cover_open(o : ObjT*) : Int32

  # cover close (seatuya_class(3))
  fun tuya_cover_close(o : ObjT*) : Int32

  # cover stop (seatuya_class(3))
  fun tuya_cover_stop(o : ObjT*) : Int32

  # cover set position (seatuya_class(3))
  fun tuya_cover_set_position(o : ObjT*, pct : Int32) : Int32

  # cover get position (seatuya_class(3))
  fun tuya_cover_get_position(o : ObjT*) : Int32

  # fan on (seatuya_class(3))
  fun tuya_fan_on(o : ObjT*) : Int32

  # fan off (seatuya_class(3))
  fun tuya_fan_off(o : ObjT*) : Int32

  # fan set speed (seatuya_class(3))
  fun tuya_fan_set_speed(o : ObjT*, pct : Int32) : Int32

  # fan set preset (seatuya_class(3))
  fun tuya_fan_set_preset(o : ObjT*, preset : UInt8*) : Int32

  # humidifier on (seatuya_class(3))
  fun tuya_humidifier_on(o : ObjT*) : Int32

  # humidifier off (seatuya_class(3))
  fun tuya_humidifier_off(o : ObjT*) : Int32

  # humidifier set target (seatuya_class(3))
  fun tuya_humidifier_set_target(o : ObjT*, rh : Int32) : Int32

  # humidifier set mode (seatuya_class(3))
  fun tuya_humidifier_set_mode(o : ObjT*, mode : UInt8*) : Int32

  # vacuum start (seatuya_class(3))
  fun tuya_vacuum_start(o : ObjT*) : Int32

  # vacuum stop (seatuya_class(3))
  fun tuya_vacuum_stop(o : ObjT*) : Int32

  # vacuum return to base (seatuya_class(3))
  fun tuya_vacuum_return_to_base(o : ObjT*) : Int32

  # lock unlock (seatuya_class(3))
  fun tuya_lock_unlock(o : ObjT*) : Int32

  # lock is locked (seatuya_class(3))
  fun tuya_lock_is_locked(o : ObjT*) : Int32

  # water heater on (seatuya_class(3))
  fun tuya_water_heater_on(o : ObjT*) : Int32

  # water heater off (seatuya_class(3))
  fun tuya_water_heater_off(o : ObjT*) : Int32

  # water heater set temp (seatuya_class(3))
  fun tuya_water_heater_set_temp(o : ObjT*, celsius : Float64) : Int32

  # water heater get temp (seatuya_class(3))
  fun tuya_water_heater_get_temp(o : ObjT*) : Float64

  # valve open (seatuya_class(3))
  fun tuya_valve_open(o : ObjT*) : Int32

  # valve close (seatuya_class(3))
  fun tuya_valve_close(o : ObjT*) : Int32

  # siren on (seatuya_class(3))
  fun tuya_siren_on(o : ObjT*) : Int32

  # siren off (seatuya_class(3))
  fun tuya_siren_off(o : ObjT*) : Int32

  # siren set volume (seatuya_class(3))
  fun tuya_siren_set_volume(o : ObjT*, pct : Int32) : Int32

  # siren set tone (seatuya_class(3))
  fun tuya_siren_set_tone(o : ObjT*, tone : UInt8*) : Int32

  # ---- The Tuya cloud ----

  # an opaque handle
  type CloudT = Void

  # a client of the Tuya cloud's OpenAPI, a handle into *out
  fun tuya_cloud_new(region : UInt8*, key : UInt8*, secret : UInt8*, out_ : CloudT**) : Int32

  # free the handle
  fun tuya_cloud_free(c : CloudT*)

  # use the HTTPS transport of libseatuya_cloud
  fun tuya_cloud_use_https(c : CloudT*) : Int32

  # a signed call of the OpenAPI, the result as JSON into *out
  fun tuya_cloud_call(c : CloudT*, method : UInt8*, path : UInt8*, body : UInt8*, out_ : UInt8**) : Int32

  # a fact of a device (local_key, name, ...) into *out
  fun tuya_cloud_device_info(c : CloudT*, device_id : UInt8*, key : UInt8*, out_ : UInt8**) : Int32

  # the devices of the account of a device: how many, or a negative code
  fun tuya_cloud_devices(c : CloudT*, device_id : UInt8*) : Int32

  # a fact of the I-th device listed by tuya_cloud_devices into *out
  fun tuya_cloud_device_at(c : CloudT*, i : Int32, key : UInt8*, out_ : UInt8**) : Int32

  # a device's thing model, as JSON text into *out
  fun tuya_cloud_thing_model(c : CloudT*, device_id : UInt8*, out_ : UInt8**) : Int32

  # a thing model to the text of a .device file into *out
  fun tuya_thing2dev(c : CloudT*, model_json : UInt8*, product_id : UInt8*, product_name : UInt8*, out_ : UInt8**) : Int32

  # why the last call failed: the code, and the words into *out
  fun tuya_cloud_error(c : CloudT*, out_ : UInt8**) : Int32

  # make the report of a device product, the text of its .device into *out
  fun tuya_report_make(c : CloudT*, device_id : UInt8*, out_ : UInt8**) : Int32

  # write the report made where tuya_model_load finds it, the path into *out
  fun tuya_report_install(c : CloudT*, out_ : UInt8**) : Int32

  # the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
  fun tuya_report_state(c : CloudT*, product_id : UInt8*) : Int32

  # record the user's answer (1 yes, 0 no) for the report last made
  fun tuya_report_answer(c : CloudT*, yes : Int32) : Int32

  # send the kept report of a product after a yes
  fun tuya_report_send(c : CloudT*, product_id : UInt8*) : Int32

  # the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
  fun tuya_report_set_url(c : CloudT*, url : UInt8*) : Int32

  # the address reports go to, into *out (empty when there is none)
  fun tuya_report_url(c : CloudT*, out_ : UInt8**) : Int32
end
