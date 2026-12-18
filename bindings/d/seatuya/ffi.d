/**
 * ffi.d -- the raw layer of seatuya's D binding: the module seatuya.ffi.
 * Made by tools/genapi from api/seatuya.api (make api): do not edit.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 *
 * Every call of libseatuya (seatuya(3)), extern(C), with the C types as D
 * spells them: a string is const(char)* (toStringz), a handle a pointer
 * to an opaque struct, an enum an int with its members as constants.
 * Nothing is converted or freed for you: the idiomatic layer is the
 * module seatuya.  Link with -lseatuya.
 */
module seatuya.ffi;

/// told of each frame sent or received
alias tuya_trace_fn = extern (C) void function(void* ctx, int tx, const(ubyte)* buf, int len);

extern (C) nothrow @nogc:

// ---- Version ----

/// the library's version, "0.2.0"
const(char)* tuya_version();

/// the ABI generation, raised only when a symbol changes meaning or goes
int tuya_abi_version();

// ---- Status codes ----

// enum tuya_err
enum int TUYA_OK = 0;
enum int TUYA_ERR_INVAL = -1;
enum int TUYA_ERR_NOMEM = -2;
enum int TUYA_ERR_STATE = -3;
enum int TUYA_ERR_RESOLVE = -4;
enum int TUYA_ERR_CONNECT = -5;
enum int TUYA_ERR_TIMEOUT = -6;
enum int TUYA_ERR_IO = -7;
enum int TUYA_ERR_PROTOCOL = -8;
enum int TUYA_ERR_CRYPTO = -9;
enum int TUYA_ERR_SESSION = -10;
enum int TUYA_ERR_DEVICE = -11;
enum int TUYA_ERR_NOSPACE = -12;
enum int TUYA_ERR_AGAIN = -13;
enum int TUYA_ERR_ABSENT = -14;

/// the words for a status code
const(char)* tuya_errstr(int err);

// ---- Rules ----

// ---- Tuya command types ----

// enum tuya_command
enum int TUYA_CMD_UDP = 0;
enum int TUYA_CMD_AP_CONFIG = 1;
enum int TUYA_CMD_ACTIVE = 2;
enum int TUYA_CMD_BIND = 3;
enum int TUYA_CMD_RENAME_GW = 4;
enum int TUYA_CMD_RENAME_DEVICE = 5;
enum int TUYA_CMD_UNBIND = 6;
enum int TUYA_CMD_CONTROL = 7;
enum int TUYA_CMD_STATUS = 8;
enum int TUYA_CMD_HEART_BEAT = 9;
enum int TUYA_CMD_DP_QUERY = 10;
enum int TUYA_CMD_QUERY_WIFI = 11;
enum int TUYA_CMD_TOKEN_BIND = 12;
enum int TUYA_CMD_CONTROL_NEW = 13;
enum int TUYA_CMD_ENABLE_WIFI = 14;
enum int TUYA_CMD_DP_QUERY_NEW = 16;
enum int TUYA_CMD_SCENE_EXECUTE = 17;
enum int TUYA_CMD_UPDATEDPS = 18;
enum int TUYA_CMD_UDP_NEW = 19;
enum int TUYA_CMD_AP_CONFIG_NEW = 20;
enum int TUYA_CMD_GET_LOCAL_TIME = 28;
enum int TUYA_CMD_WEATHER_OPEN = 32;
enum int TUYA_CMD_WEATHER_DATA = 33;
enum int TUYA_CMD_STATE_UPLOAD_SYN = 34;
enum int TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
enum int TUYA_CMD_HEART_BEAT_STOP = 37;
enum int TUYA_CMD_STREAM_TRANS = 38;
enum int TUYA_CMD_GET_WIFI_STATUS = 43;
enum int TUYA_CMD_WIFI_CONNECT_TEST = 44;
enum int TUYA_CMD_GET_MAC = 45;
enum int TUYA_CMD_GET_IR_STATUS = 46;
enum int TUYA_CMD_IR_TX_RX_TEST = 47;
enum int TUYA_CMD_LAN_GW_ACTIVE = 240;
enum int TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
enum int TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
enum int TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
enum int TUYA_CMD_LAN_SCENE = 244;
enum int TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
enum int TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
enum int TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
enum int TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
enum int TUYA_CMD_LAN_REMOVE_GW = 249;
enum int TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
enum int TUYA_CMD_LAN_GW_UPDATE = 251;
enum int TUYA_CMD_LAN_SET_GW_CHANNEL = 252;

// ---- Protocol versions ----

// enum tuya_protocol
enum int TUYA_PROTO_V31 = 0;
enum int TUYA_PROTO_V33 = 1;
enum int TUYA_PROTO_V34 = 2;
enum int TUYA_PROTO_V35 = 3;

// ---- Session state ----

// enum tuya_session_state
enum int TUYA_SESSION_INVALID = 0;
enum int TUYA_SESSION_STARTING = 1;
enum int TUYA_SESSION_FINALIZING = 2;
enum int TUYA_SESSION_ESTABLISHED = 3;

// ---- Socket state ----

// enum tuya_socket_state
enum int TUYA_SOCK_NO_SUCH_HOST = 0;
enum int TUYA_SOCK_NO_SOCK_AVAIL = 1;
enum int TUYA_SOCK_FAILED = 2;
enum int TUYA_SOCK_DISCONNECTED = 3;
enum int TUYA_SOCK_CONNECTING = 4;
enum int TUYA_SOCK_CONNECTED = 5;
enum int TUYA_SOCK_READY = 6;
enum int TUYA_SOCK_RECEIVING = 7;

// ---- Opaque device handle ----

/// an opaque handle
struct tuya_device_t;

// ---- Constants ----

enum int TUYA_DEFAULT_PORT = 6668;

enum int TUYA_DEFAULT_RETRY_LIMIT = 5;

enum int TUYA_DEFAULT_RETRY_DELAY_MS = 100;

// ---- Protocol names ----

/// a protocol version from its name, "3.1" to "3.5"
int tuya_protocol_parse(const(char)* s, int* out_);

/// the name of a protocol version, "3.3", into *out
int tuya_protocol_name(int p, const(char)** out_);

// ---- Handles ----

/// a new handle, not connected, into *out
int tuya_new(tuya_device_t** out_, const(char)* version_);

/// a new handle into *out, its credentials set, connected and negotiated
int tuya_open(tuya_device_t** out_, const(char)* device_id, const(char)* host, const(char)* local_key, const(char)* version_);

/// disconnect and free a handle
void tuya_free(tuya_device_t* dev);

/// change the protocol of a handle that is not connected
int tuya_set_protocol(tuya_device_t* dev, const(char)* version_);

/// set a handle's protocol and device22 from what is known of the product
int tuya_overlay_apply(tuya_device_t* dev, const(char)* product_id, const(char)* config_stem);

/// set the device id and local key
int tuya_set_credentials(tuya_device_t* dev, const(char)* device_id, const(char)* local_key);

/// the device id, into *out
int tuya_device_id(const(tuya_device_t)* dev, const(char)** out_);

/// the local key, into *out
int tuya_local_key(const(tuya_device_t)* dev, const(char)** out_);

/// the host it connects to, into *out
int tuya_host(const(tuya_device_t)* dev, const(char)** out_);

/// the protocol version
int tuya_protocol(const(tuya_device_t)* dev);

/// the state of the session
int tuya_session(const(tuya_device_t)* dev);

/// the state of the socket
int tuya_socket(const(tuya_device_t)* dev);

/// the status code of the handle's last failing call, TUYA_OK when it succeeded
int tuya_errno(const(tuya_device_t)* dev);

// ---- Connection ----

/// connect to a host and port and negotiate the session
int tuya_connect(tuya_device_t* dev, const(char)* host, int port);

/// carry on a non-blocking connect
int tuya_connect_resume(tuya_device_t* dev);

/// close the connection
void tuya_disconnect(tuya_device_t* dev);

/// reconnect to the same host, with a status code
int tuya_reconnect(tuya_device_t* dev);

/// the socket, for an event loop; -1 when not connected
ptrdiff_t tuya_fd(const(tuya_device_t)* dev);

// ---- Timing and retry ----

enum int TUYA_DEFAULT_TIMEOUT_MS = 1000;

/// the deadline of a round trip, in milliseconds
int tuya_set_timeout(tuya_device_t* dev, int ms);

/// how often, and how far apart, a failed exchange is retried
int tuya_set_retry(tuya_device_t* dev, int limit, int delay_ms);

/// the deadline of a round trip, in milliseconds
int tuya_timeout(const(tuya_device_t)* dev);

/// how often a failed exchange is retried
int tuya_retry_limit(const(tuya_device_t)* dev);

/// the milliseconds between retries
int tuya_retry_delay(const(tuya_device_t)* dev);

/// non-blocking mode on (1) or off (0)
int tuya_set_nonblocking(tuya_device_t* dev, int enable);

// ---- device22 ----

/// the data points a device22 status query asks for
int tuya_set_poll_dps(tuya_device_t* dev, const(ushort)* dps, int n);

/// poll the data points named (device22 mode), or stop with NULL
void tuya_set_device22(tuya_device_t* dev, const(char)* null_dps_json);

/// whether device22 mode is on
bool tuya_is_device22(const(tuya_device_t)* dev);

// ---- Data points ----

// enum tuya_value_type
enum int TUYA_VAL_NONE = 0;
enum int TUYA_VAL_BOOL = 1;
enum int TUYA_VAL_INT = 2;
enum int TUYA_VAL_STR = 3;
enum int TUYA_VAL_JSON = 4;
enum int TUYA_VAL_NUMBER = 5;

/// ask the device for its data points and keep them on the handle
int tuya_refresh(tuya_device_t* dev);

/// a heartbeat: whether the device answers
int tuya_ping(tuya_device_t* dev);

/// how many data points the handle holds
int tuya_dp_count(const(tuya_device_t)* dev);

/// the position of data point dp, or -1
int tuya_dp_index(const(tuya_device_t)* dev, ushort dp);

/// the id of the data point at position i
ushort tuya_dp_id_at(const(tuya_device_t)* dev, int i);

/// the kind of the value at position i, enum tuya_value_type
int tuya_dp_type_at(const(tuya_device_t)* dev, int i);

/// the value at position i, a bool or int
int tuya_dp_int_at(const(tuya_device_t)* dev, int i);

/// the value at position i as text, into *out
int tuya_dp_str_at(const(tuya_device_t)* dev, int i, const(char)** out_);

/// the data points as the device sent them, JSON, into *out
int tuya_status_json(const(tuya_device_t)* dev, const(char)** out_);

// ---- Writing data points ----

/// open a batch of writes
int tuya_write_begin(tuya_device_t* dev);

/// add a bool (0 or 1) to the batch
int tuya_write_bool(tuya_device_t* dev, ushort dp, int value);

/// add an integer to the batch
int tuya_write_int(tuya_device_t* dev, ushort dp, int value);

/// add a string to the batch
int tuya_write_str(tuya_device_t* dev, ushort dp, const(char)* value);

/// add a number, given as text, to the batch
int tuya_write_number(tuya_device_t* dev, ushort dp, const(char)* text);

/// send the batch in one frame and keep the answer
int tuya_write_commit(tuya_device_t* dev);

/// drop the batch
void tuya_write_abort(tuya_device_t* dev);

/// write one bool (0 or 1)
int tuya_set_bool(tuya_device_t* dev, ushort dp, int value);

/// write one integer
int tuya_set_int(tuya_device_t* dev, ushort dp, int value);

/// write one string
int tuya_set_str(tuya_device_t* dev, ushort dp, const(char)* value);

/// write one number, given as text
int tuya_set_number(tuya_device_t* dev, ushort dp, const(char)* text);

// ---- Raw frames ----

enum int TUYA_MAX_FRAME = 4096;

/// an encrypted frame for a command, into the caller's buffer
int tuya_frame_build(tuya_device_t* dev, int cmd, const(char)* payload, ubyte* out_, int cap);

/// decrypt a received frame and keep its data points
int tuya_frame_decode(tuya_device_t* dev, const(ubyte)* in_, int len);

/// send bytes as they are
int tuya_send(tuya_device_t* dev, const(ubyte)* buf, int len);

/// receive what bytes there are
int tuya_recv(tuya_device_t* dev, ubyte* buf, int cap);

/// receive one whole frame
int tuya_recv_frame(tuya_device_t* dev, ubyte* buf, int cap, int minsize);

/// 1 when a receive would not wait
int tuya_readable(const(tuya_device_t)* dev);

/// 1 when a send would not wait
int tuya_writable(const(tuya_device_t)* dev);

/// a function told of every frame, for debugging
void tuya_set_trace(tuya_device_t* dev, tuya_trace_fn cb, void* ctx);

// ---- The handshake, step by step ----

/// connect to a host and port without the handshake
int tuya_connect_tcp(tuya_device_t* dev, const(char)* host, int port);

/// send the handshake's opening frame
int tuya_session_begin(tuya_device_t* dev);

/// check the device's answer and send the closing frame
int tuya_session_end(tuya_device_t* dev, const(ubyte)* in_, int len);

// ---- Configuration files ----

/// an opaque handle
struct tuya_conf_t;

/// read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
int tuya_conf_load(const(char)* path, tuya_conf_t** out_);

/// read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
int tuya_conf_load_tinytuya(const(char)* path, tuya_conf_t** out_);

/// why the file was not read: the code, and the words into *out
int tuya_conf_error(const(tuya_conf_t)* conf, const(char)** out_);

/// the value of KEY in [TABLE], into *out
int tuya_conf_get(const(tuya_conf_t)* conf, const(char)* table, const(char)* key, const(char)** out_);

/// write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
int tuya_conf_set(const(char)* path, const(char)* table, const(char)* key, const(char)* value);

/// free the handle
void tuya_conf_free(tuya_conf_t* conf);

// ---- Models and entities ----

/// how many models there are
int tuya_model_count();

/// the stem of the Ith model (0 up, in the order of the stems), into *out
int tuya_model_at(int i, const(char)** out_);

/// the stem of the Ith model that lists the product id (run-time models first), into *out
int tuya_model_for_product(const(char)* product_id, int i, const(char)** out_);

/// a fact about the model of STEM, into *out
int tuya_model_info(const(char)* stem, const(char)* key, const(char)** out_);

/// load the models of a .device file, or of every one in a directory, over those held: how many
int tuya_model_load(const(char)* path);

/// what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
int tuya_model_error(const(char)** out_);

/// set a device's model, by stem or product id
int tuya_set_model(tuya_device_t* dev, const(char)* stem_or_product);

/// the stem of the model a product id would get on this device, into *out
int tuya_match_model(tuya_device_t* dev, const(char)* product_id, const(char)** out_);

/// the stem of a device's model, into *out
int tuya_device_model(tuya_device_t* dev, const(char)** out_);

/// how many entities a device's model has
int tuya_entity_count(tuya_device_t* dev);

/// the key of the Ith entity, into *out
int tuya_entity_at(tuya_device_t* dev, int i, const(char)** out_);

/// a fact about an entity, into *out
int tuya_entity_info(tuya_device_t* dev, const(char)* ent, const(char)* key, const(char)** out_);

/// how many properties an entity has
int tuya_prop_count(tuya_device_t* dev, const(char)* ent);

/// the name of the Ith property of an entity, into *out
int tuya_prop_at(tuya_device_t* dev, const(char)* ent, int i, const(char)** out_);

/// a fact about a property, into *out
int tuya_prop_info(tuya_device_t* dev, const(char)* ent, const(char)* prop, const(char)* key, const(char)** out_);

/// the value of a property, into *out
int tuya_get(tuya_device_t* dev, const(char)* ent, const(char)* prop, const(char)** out_);

/// set a property to a value, by the rules of the model
int tuya_set(tuya_device_t* dev, const(char)* ent, const(char)* prop, const(char)* value);

/// the ID=JSON lines tuya_set would write, into *out; writes nothing
int tuya_set_preview(tuya_device_t* dev, const(char)* ent, const(char)* prop, const(char)* value, const(char)** out_);

/// why the last entity call failed, into *out
int tuya_entity_error(tuya_device_t* dev, const(char)** out_);

/// TUYA_OK when a property has a value now
int tuya_prop_has_value(tuya_device_t* dev, const(char)* ent, const(char)* prop);

/// a property's value as an int (0 when it has none)
int tuya_prop_int(tuya_device_t* dev, const(char)* ent, const(char)* prop);

/// a property's value as a double (0 when it has none)
double tuya_prop_float(tuya_device_t* dev, const(char)* ent, const(char)* prop);

/// a property's value as 0 or 1 (0 when it has none)
int tuya_prop_bool(tuya_device_t* dev, const(char)* ent, const(char)* prop);

/// set a property to an int, by the rules of the model
int tuya_prop_set_int(tuya_device_t* dev, const(char)* ent, const(char)* prop, int value);

/// set a property to a double, by the rules of the model
int tuya_prop_set_float(tuya_device_t* dev, const(char)* ent, const(char)* prop, double value);

/// set a property to 0 or 1, by the rules of the model
int tuya_prop_set_bool(tuya_device_t* dev, const(char)* ent, const(char)* prop, int value);

// ---- Device classes ----

/// an opaque handle
struct tuya_obj_t;

/// an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
int tuya_obj_open(tuya_device_t* dev, tuya_obj_t** out_);

/// free the handle
void tuya_obj_free(tuya_obj_t* o);

/// obj role dp (seatuya_class(3))
int tuya_obj_role_dp(const(tuya_obj_t)* o, const(char)* role);

/// obj has role (seatuya_class(3))
int tuya_obj_has_role(const(tuya_obj_t)* o, const(char)* role);

/// is (seatuya_class(3))
int tuya_is(const(tuya_obj_t)* o, const(char)* stem);

/// obj get num (seatuya_class(3))
double tuya_obj_get_num(tuya_obj_t* o, const(char)* role);

/// obj get bool (seatuya_class(3))
int tuya_obj_get_bool(tuya_obj_t* o, const(char)* role);

/// switchable on (seatuya_class(3))
int tuya_switchable_on(tuya_obj_t* o);

/// switchable off (seatuya_class(3))
int tuya_switchable_off(tuya_obj_t* o);

/// switchable toggle (seatuya_class(3))
int tuya_switchable_toggle(tuya_obj_t* o);

/// switchable is on (seatuya_class(3))
int tuya_switchable_is_on(tuya_obj_t* o);

/// dimmable set percent (seatuya_class(3))
int tuya_dimmable_set_percent(tuya_obj_t* o, int pct);

/// dimmable get percent (seatuya_class(3))
int tuya_dimmable_get_percent(tuya_obj_t* o);

/// mode set (seatuya_class(3))
int tuya_mode_set(tuya_obj_t* o, const(char)* role, const(char)* mode);

/// climate set temp (seatuya_class(3))
int tuya_climate_set_temp(tuya_obj_t* o, double celsius);

/// climate get temp (seatuya_class(3))
double tuya_climate_get_temp(tuya_obj_t* o);

/// climate set mode (seatuya_class(3))
int tuya_climate_set_mode(tuya_obj_t* o, const(char)* mode);

/// climate set preset (seatuya_class(3))
int tuya_climate_set_preset(tuya_obj_t* o, const(char)* preset);

/// bulb on (seatuya_class(3))
int tuya_bulb_on(tuya_obj_t* o);

/// bulb off (seatuya_class(3))
int tuya_bulb_off(tuya_obj_t* o);

/// bulb set brightness (seatuya_class(3))
int tuya_bulb_set_brightness(tuya_obj_t* o, int pct);

/// bulb set color temp (seatuya_class(3))
int tuya_bulb_set_color_temp(tuya_obj_t* o, int pct);

/// outlet on (seatuya_class(3))
int tuya_outlet_on(tuya_obj_t* o);

/// outlet off (seatuya_class(3))
int tuya_outlet_off(tuya_obj_t* o);

/// outlet power w (seatuya_class(3))
double tuya_outlet_power_w(tuya_obj_t* o);

/// outlet energy kwh (seatuya_class(3))
double tuya_outlet_energy_kwh(tuya_obj_t* o);

/// cover open (seatuya_class(3))
int tuya_cover_open(tuya_obj_t* o);

/// cover close (seatuya_class(3))
int tuya_cover_close(tuya_obj_t* o);

/// cover stop (seatuya_class(3))
int tuya_cover_stop(tuya_obj_t* o);

/// cover set position (seatuya_class(3))
int tuya_cover_set_position(tuya_obj_t* o, int pct);

/// cover get position (seatuya_class(3))
int tuya_cover_get_position(tuya_obj_t* o);

/// fan on (seatuya_class(3))
int tuya_fan_on(tuya_obj_t* o);

/// fan off (seatuya_class(3))
int tuya_fan_off(tuya_obj_t* o);

/// fan set speed (seatuya_class(3))
int tuya_fan_set_speed(tuya_obj_t* o, int pct);

/// fan set preset (seatuya_class(3))
int tuya_fan_set_preset(tuya_obj_t* o, const(char)* preset);

/// humidifier on (seatuya_class(3))
int tuya_humidifier_on(tuya_obj_t* o);

/// humidifier off (seatuya_class(3))
int tuya_humidifier_off(tuya_obj_t* o);

/// humidifier set target (seatuya_class(3))
int tuya_humidifier_set_target(tuya_obj_t* o, int rh);

/// humidifier set mode (seatuya_class(3))
int tuya_humidifier_set_mode(tuya_obj_t* o, const(char)* mode);

/// vacuum start (seatuya_class(3))
int tuya_vacuum_start(tuya_obj_t* o);

/// vacuum stop (seatuya_class(3))
int tuya_vacuum_stop(tuya_obj_t* o);

/// vacuum return to base (seatuya_class(3))
int tuya_vacuum_return_to_base(tuya_obj_t* o);

/// lock unlock (seatuya_class(3))
int tuya_lock_unlock(tuya_obj_t* o);

/// lock is locked (seatuya_class(3))
int tuya_lock_is_locked(tuya_obj_t* o);

/// water heater on (seatuya_class(3))
int tuya_water_heater_on(tuya_obj_t* o);

/// water heater off (seatuya_class(3))
int tuya_water_heater_off(tuya_obj_t* o);

/// water heater set temp (seatuya_class(3))
int tuya_water_heater_set_temp(tuya_obj_t* o, double celsius);

/// water heater get temp (seatuya_class(3))
double tuya_water_heater_get_temp(tuya_obj_t* o);

/// valve open (seatuya_class(3))
int tuya_valve_open(tuya_obj_t* o);

/// valve close (seatuya_class(3))
int tuya_valve_close(tuya_obj_t* o);

/// siren on (seatuya_class(3))
int tuya_siren_on(tuya_obj_t* o);

/// siren off (seatuya_class(3))
int tuya_siren_off(tuya_obj_t* o);

/// siren set volume (seatuya_class(3))
int tuya_siren_set_volume(tuya_obj_t* o, int pct);

/// siren set tone (seatuya_class(3))
int tuya_siren_set_tone(tuya_obj_t* o, const(char)* tone);

// ---- The Tuya cloud ----

/// an opaque handle
struct tuya_cloud_t;

/// a client of the Tuya cloud's OpenAPI, a handle into *out
int tuya_cloud_new(const(char)* region, const(char)* key, const(char)* secret, tuya_cloud_t** out_);

/// free the handle
void tuya_cloud_free(tuya_cloud_t* c);

/// use the HTTPS transport of libseatuya_cloud
int tuya_cloud_use_https(tuya_cloud_t* c);

/// a signed call of the OpenAPI, the result as JSON into *out
int tuya_cloud_call(tuya_cloud_t* c, const(char)* method, const(char)* path, const(char)* body_, const(char)** out_);

/// a fact of a device (local_key, name, ...) into *out
int tuya_cloud_device_info(tuya_cloud_t* c, const(char)* device_id, const(char)* key, const(char)** out_);

/// the devices of the account of a device: how many, or a negative code
int tuya_cloud_devices(tuya_cloud_t* c, const(char)* device_id);

/// a fact of the I-th device listed by tuya_cloud_devices into *out
int tuya_cloud_device_at(tuya_cloud_t* c, int i, const(char)* key, const(char)** out_);

/// a device's thing model, as JSON text into *out
int tuya_cloud_thing_model(tuya_cloud_t* c, const(char)* device_id, const(char)** out_);

/// a thing model to the text of a .device file into *out
int tuya_thing2dev(tuya_cloud_t* c, const(char)* model_json, const(char)* product_id, const(char)* product_name, const(char)** out_);

/// why the last call failed: the code, and the words into *out
int tuya_cloud_error(tuya_cloud_t* c, const(char)** out_);

// enum tuya_report_state
enum int TUYA_REPORT_UNASKED = 0;
enum int TUYA_REPORT_DECLINED = 1;
enum int TUYA_REPORT_ACCEPTED = 2;
enum int TUYA_REPORT_SENT = 3;

/// make the report of a device product, the text of its .device into *out
int tuya_report_make(tuya_cloud_t* c, const(char)* device_id, const(char)** out_);

/// write the report made where tuya_model_load finds it, the path into *out
int tuya_report_install(tuya_cloud_t* c, const(char)** out_);

/// the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
int tuya_report_state(tuya_cloud_t* c, const(char)* product_id);

/// record the user's answer (1 yes, 0 no) for the report last made
int tuya_report_answer(tuya_cloud_t* c, int yes);

/// send the kept report of a product after a yes
int tuya_report_send(tuya_cloud_t* c, const(char)* product_id);

/// the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
int tuya_report_set_url(tuya_cloud_t* c, const(char)* url);

/// the address reports go to, into *out (empty when there is none)
int tuya_report_url(tuya_cloud_t* c, const(char)** out_);
