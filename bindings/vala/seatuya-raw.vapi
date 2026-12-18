/* seatuya-raw.vapi -- the raw layer of seatuya's Vala binding: Seatuya.Raw.
   Made by tools/genapi from api/seatuya.api (make api): do not edit.
   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

   Every call of libseatuya (seatuya(3)), under its C name without the
   tuya_ prefix, with the C types as Vala spells them: a string is
   string?, a handle a pointer to an opaque struct, an enum an int with
   its members as constants.  Nothing is converted or freed for you:
   the idiomatic layer is Seatuya, in seatuya.vala.  Link with
   -lseatuya. */

[CCode (cheader_filename = "seatuya/seatuya.h")]
namespace Seatuya.Raw {
	[CCode (cname = "TUYA_OK")]
	public const int TUYA_OK;
	[CCode (cname = "TUYA_ERR_INVAL")]
	public const int TUYA_ERR_INVAL;
	[CCode (cname = "TUYA_ERR_NOMEM")]
	public const int TUYA_ERR_NOMEM;
	[CCode (cname = "TUYA_ERR_STATE")]
	public const int TUYA_ERR_STATE;
	[CCode (cname = "TUYA_ERR_RESOLVE")]
	public const int TUYA_ERR_RESOLVE;
	[CCode (cname = "TUYA_ERR_CONNECT")]
	public const int TUYA_ERR_CONNECT;
	[CCode (cname = "TUYA_ERR_TIMEOUT")]
	public const int TUYA_ERR_TIMEOUT;
	[CCode (cname = "TUYA_ERR_IO")]
	public const int TUYA_ERR_IO;
	[CCode (cname = "TUYA_ERR_PROTOCOL")]
	public const int TUYA_ERR_PROTOCOL;
	[CCode (cname = "TUYA_ERR_CRYPTO")]
	public const int TUYA_ERR_CRYPTO;
	[CCode (cname = "TUYA_ERR_SESSION")]
	public const int TUYA_ERR_SESSION;
	[CCode (cname = "TUYA_ERR_DEVICE")]
	public const int TUYA_ERR_DEVICE;
	[CCode (cname = "TUYA_ERR_NOSPACE")]
	public const int TUYA_ERR_NOSPACE;
	[CCode (cname = "TUYA_ERR_AGAIN")]
	public const int TUYA_ERR_AGAIN;
	[CCode (cname = "TUYA_ERR_ABSENT")]
	public const int TUYA_ERR_ABSENT;
	[CCode (cname = "TUYA_CMD_UDP")]
	public const int TUYA_CMD_UDP;
	[CCode (cname = "TUYA_CMD_AP_CONFIG")]
	public const int TUYA_CMD_AP_CONFIG;
	[CCode (cname = "TUYA_CMD_ACTIVE")]
	public const int TUYA_CMD_ACTIVE;
	[CCode (cname = "TUYA_CMD_BIND")]
	public const int TUYA_CMD_BIND;
	[CCode (cname = "TUYA_CMD_RENAME_GW")]
	public const int TUYA_CMD_RENAME_GW;
	[CCode (cname = "TUYA_CMD_RENAME_DEVICE")]
	public const int TUYA_CMD_RENAME_DEVICE;
	[CCode (cname = "TUYA_CMD_UNBIND")]
	public const int TUYA_CMD_UNBIND;
	[CCode (cname = "TUYA_CMD_CONTROL")]
	public const int TUYA_CMD_CONTROL;
	[CCode (cname = "TUYA_CMD_STATUS")]
	public const int TUYA_CMD_STATUS;
	[CCode (cname = "TUYA_CMD_HEART_BEAT")]
	public const int TUYA_CMD_HEART_BEAT;
	[CCode (cname = "TUYA_CMD_DP_QUERY")]
	public const int TUYA_CMD_DP_QUERY;
	[CCode (cname = "TUYA_CMD_QUERY_WIFI")]
	public const int TUYA_CMD_QUERY_WIFI;
	[CCode (cname = "TUYA_CMD_TOKEN_BIND")]
	public const int TUYA_CMD_TOKEN_BIND;
	[CCode (cname = "TUYA_CMD_CONTROL_NEW")]
	public const int TUYA_CMD_CONTROL_NEW;
	[CCode (cname = "TUYA_CMD_ENABLE_WIFI")]
	public const int TUYA_CMD_ENABLE_WIFI;
	[CCode (cname = "TUYA_CMD_DP_QUERY_NEW")]
	public const int TUYA_CMD_DP_QUERY_NEW;
	[CCode (cname = "TUYA_CMD_SCENE_EXECUTE")]
	public const int TUYA_CMD_SCENE_EXECUTE;
	[CCode (cname = "TUYA_CMD_UPDATEDPS")]
	public const int TUYA_CMD_UPDATEDPS;
	[CCode (cname = "TUYA_CMD_UDP_NEW")]
	public const int TUYA_CMD_UDP_NEW;
	[CCode (cname = "TUYA_CMD_AP_CONFIG_NEW")]
	public const int TUYA_CMD_AP_CONFIG_NEW;
	[CCode (cname = "TUYA_CMD_GET_LOCAL_TIME")]
	public const int TUYA_CMD_GET_LOCAL_TIME;
	[CCode (cname = "TUYA_CMD_WEATHER_OPEN")]
	public const int TUYA_CMD_WEATHER_OPEN;
	[CCode (cname = "TUYA_CMD_WEATHER_DATA")]
	public const int TUYA_CMD_WEATHER_DATA;
	[CCode (cname = "TUYA_CMD_STATE_UPLOAD_SYN")]
	public const int TUYA_CMD_STATE_UPLOAD_SYN;
	[CCode (cname = "TUYA_CMD_STATE_UPLOAD_SYN_RECV")]
	public const int TUYA_CMD_STATE_UPLOAD_SYN_RECV;
	[CCode (cname = "TUYA_CMD_HEART_BEAT_STOP")]
	public const int TUYA_CMD_HEART_BEAT_STOP;
	[CCode (cname = "TUYA_CMD_STREAM_TRANS")]
	public const int TUYA_CMD_STREAM_TRANS;
	[CCode (cname = "TUYA_CMD_GET_WIFI_STATUS")]
	public const int TUYA_CMD_GET_WIFI_STATUS;
	[CCode (cname = "TUYA_CMD_WIFI_CONNECT_TEST")]
	public const int TUYA_CMD_WIFI_CONNECT_TEST;
	[CCode (cname = "TUYA_CMD_GET_MAC")]
	public const int TUYA_CMD_GET_MAC;
	[CCode (cname = "TUYA_CMD_GET_IR_STATUS")]
	public const int TUYA_CMD_GET_IR_STATUS;
	[CCode (cname = "TUYA_CMD_IR_TX_RX_TEST")]
	public const int TUYA_CMD_IR_TX_RX_TEST;
	[CCode (cname = "TUYA_CMD_LAN_GW_ACTIVE")]
	public const int TUYA_CMD_LAN_GW_ACTIVE;
	[CCode (cname = "TUYA_CMD_LAN_SUB_DEV_REQUEST")]
	public const int TUYA_CMD_LAN_SUB_DEV_REQUEST;
	[CCode (cname = "TUYA_CMD_LAN_DELETE_SUB_DEV")]
	public const int TUYA_CMD_LAN_DELETE_SUB_DEV;
	[CCode (cname = "TUYA_CMD_LAN_REPORT_SUB_DEV")]
	public const int TUYA_CMD_LAN_REPORT_SUB_DEV;
	[CCode (cname = "TUYA_CMD_LAN_SCENE")]
	public const int TUYA_CMD_LAN_SCENE;
	[CCode (cname = "TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG")]
	public const int TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG;
	[CCode (cname = "TUYA_CMD_LAN_PUBLISH_APP_CONFIG")]
	public const int TUYA_CMD_LAN_PUBLISH_APP_CONFIG;
	[CCode (cname = "TUYA_CMD_LAN_EXPORT_APP_CONFIG")]
	public const int TUYA_CMD_LAN_EXPORT_APP_CONFIG;
	[CCode (cname = "TUYA_CMD_LAN_PUBLISH_SCENE_PANEL")]
	public const int TUYA_CMD_LAN_PUBLISH_SCENE_PANEL;
	[CCode (cname = "TUYA_CMD_LAN_REMOVE_GW")]
	public const int TUYA_CMD_LAN_REMOVE_GW;
	[CCode (cname = "TUYA_CMD_LAN_CHECK_GW_UPDATE")]
	public const int TUYA_CMD_LAN_CHECK_GW_UPDATE;
	[CCode (cname = "TUYA_CMD_LAN_GW_UPDATE")]
	public const int TUYA_CMD_LAN_GW_UPDATE;
	[CCode (cname = "TUYA_CMD_LAN_SET_GW_CHANNEL")]
	public const int TUYA_CMD_LAN_SET_GW_CHANNEL;
	[CCode (cname = "TUYA_PROTO_V31")]
	public const int TUYA_PROTO_V31;
	[CCode (cname = "TUYA_PROTO_V33")]
	public const int TUYA_PROTO_V33;
	[CCode (cname = "TUYA_PROTO_V34")]
	public const int TUYA_PROTO_V34;
	[CCode (cname = "TUYA_PROTO_V35")]
	public const int TUYA_PROTO_V35;
	[CCode (cname = "TUYA_SESSION_INVALID")]
	public const int TUYA_SESSION_INVALID;
	[CCode (cname = "TUYA_SESSION_STARTING")]
	public const int TUYA_SESSION_STARTING;
	[CCode (cname = "TUYA_SESSION_FINALIZING")]
	public const int TUYA_SESSION_FINALIZING;
	[CCode (cname = "TUYA_SESSION_ESTABLISHED")]
	public const int TUYA_SESSION_ESTABLISHED;
	[CCode (cname = "TUYA_SOCK_NO_SUCH_HOST")]
	public const int TUYA_SOCK_NO_SUCH_HOST;
	[CCode (cname = "TUYA_SOCK_NO_SOCK_AVAIL")]
	public const int TUYA_SOCK_NO_SOCK_AVAIL;
	[CCode (cname = "TUYA_SOCK_FAILED")]
	public const int TUYA_SOCK_FAILED;
	[CCode (cname = "TUYA_SOCK_DISCONNECTED")]
	public const int TUYA_SOCK_DISCONNECTED;
	[CCode (cname = "TUYA_SOCK_CONNECTING")]
	public const int TUYA_SOCK_CONNECTING;
	[CCode (cname = "TUYA_SOCK_CONNECTED")]
	public const int TUYA_SOCK_CONNECTED;
	[CCode (cname = "TUYA_SOCK_READY")]
	public const int TUYA_SOCK_READY;
	[CCode (cname = "TUYA_SOCK_RECEIVING")]
	public const int TUYA_SOCK_RECEIVING;
	[CCode (cname = "TUYA_DEFAULT_PORT")]
	public const int TUYA_DEFAULT_PORT;
	[CCode (cname = "TUYA_DEFAULT_RETRY_LIMIT")]
	public const int TUYA_DEFAULT_RETRY_LIMIT;
	[CCode (cname = "TUYA_DEFAULT_RETRY_DELAY_MS")]
	public const int TUYA_DEFAULT_RETRY_DELAY_MS;
	[CCode (cname = "TUYA_DEFAULT_TIMEOUT_MS")]
	public const int TUYA_DEFAULT_TIMEOUT_MS;
	[CCode (cname = "TUYA_VAL_NONE")]
	public const int TUYA_VAL_NONE;
	[CCode (cname = "TUYA_VAL_BOOL")]
	public const int TUYA_VAL_BOOL;
	[CCode (cname = "TUYA_VAL_INT")]
	public const int TUYA_VAL_INT;
	[CCode (cname = "TUYA_VAL_STR")]
	public const int TUYA_VAL_STR;
	[CCode (cname = "TUYA_VAL_JSON")]
	public const int TUYA_VAL_JSON;
	[CCode (cname = "TUYA_VAL_NUMBER")]
	public const int TUYA_VAL_NUMBER;
	[CCode (cname = "TUYA_MAX_FRAME")]
	public const int TUYA_MAX_FRAME;
	[CCode (cname = "TUYA_REPORT_UNASKED")]
	public const int TUYA_REPORT_UNASKED;
	[CCode (cname = "TUYA_REPORT_DECLINED")]
	public const int TUYA_REPORT_DECLINED;
	[CCode (cname = "TUYA_REPORT_ACCEPTED")]
	public const int TUYA_REPORT_ACCEPTED;
	[CCode (cname = "TUYA_REPORT_SENT")]
	public const int TUYA_REPORT_SENT;

	/* ---- Version ---- */

	/* the library's version, "0.2.0" */
	[CCode (cname = "tuya_version")]
	public unowned string? version();

	/* the ABI generation, raised only when a symbol changes meaning or goes */
	[CCode (cname = "tuya_abi_version")]
	public int abi_version();

	/* ---- Status codes ---- */

	/* the words for a status code */
	[CCode (cname = "tuya_errstr")]
	public unowned string? errstr(int err);

	/* ---- Rules ---- */

	/* ---- Tuya command types ---- */

	/* ---- Protocol versions ---- */

	/* ---- Session state ---- */

	/* ---- Socket state ---- */

	/* ---- Opaque device handle ---- */

	/* an opaque handle */
	[CCode (cname = "tuya_device_t", has_type_id = false)]
	public struct DeviceT {
	}

	/* ---- Constants ---- */

	/* ---- Protocol names ---- */

	/* a protocol version from its name, "3.1" to "3.5" */
	[CCode (cname = "tuya_protocol_parse")]
	public int protocol_parse(string? s, int* @out);

	/* the name of a protocol version, "3.3", into *out */
	[CCode (cname = "tuya_protocol_name")]
	public int protocol_name(int p, char** @out);

	/* ---- Handles ---- */

	/* a new handle, not connected, into *out */
	[CCode (cname = "tuya_new")]
	public int @new(DeviceT** @out, string? version);

	/* a new handle into *out, its credentials set, connected and negotiated */
	[CCode (cname = "tuya_open")]
	public int open(DeviceT** @out, string? device_id, string? host, string? local_key, string? version);

	/* disconnect and free a handle */
	[CCode (cname = "tuya_free")]
	public void free(DeviceT* dev);

	/* change the protocol of a handle that is not connected */
	[CCode (cname = "tuya_set_protocol")]
	public int set_protocol(DeviceT* dev, string? version);

	/* set a handle's protocol and device22 from what is known of the product */
	[CCode (cname = "tuya_overlay_apply")]
	public int overlay_apply(DeviceT* dev, string? product_id, string? config_stem);

	/* set the device id and local key */
	[CCode (cname = "tuya_set_credentials")]
	public int set_credentials(DeviceT* dev, string? device_id, string? local_key);

	/* the device id, into *out */
	[CCode (cname = "tuya_device_id")]
	public int device_id(DeviceT* dev, char** @out);

	/* the local key, into *out */
	[CCode (cname = "tuya_local_key")]
	public int local_key(DeviceT* dev, char** @out);

	/* the host it connects to, into *out */
	[CCode (cname = "tuya_host")]
	public int host(DeviceT* dev, char** @out);

	/* the protocol version */
	[CCode (cname = "tuya_protocol")]
	public int protocol(DeviceT* dev);

	/* the state of the session */
	[CCode (cname = "tuya_session")]
	public int session(DeviceT* dev);

	/* the state of the socket */
	[CCode (cname = "tuya_socket")]
	public int socket(DeviceT* dev);

	/* the status code of the handle's last failing call, TUYA_OK when it succeeded */
	[CCode (cname = "tuya_errno")]
	public int errno(DeviceT* dev);

	/* ---- Connection ---- */

	/* connect to a host and port and negotiate the session */
	[CCode (cname = "tuya_connect")]
	public int connect(DeviceT* dev, string? host, int port);

	/* carry on a non-blocking connect */
	[CCode (cname = "tuya_connect_resume")]
	public int connect_resume(DeviceT* dev);

	/* close the connection */
	[CCode (cname = "tuya_disconnect")]
	public void disconnect(DeviceT* dev);

	/* reconnect to the same host, with a status code */
	[CCode (cname = "tuya_reconnect")]
	public int reconnect(DeviceT* dev);

	/* the socket, for an event loop; -1 when not connected */
	[CCode (cname = "tuya_fd")]
	public ssize_t fd(DeviceT* dev);

	/* ---- Timing and retry ---- */

	/* the deadline of a round trip, in milliseconds */
	[CCode (cname = "tuya_set_timeout")]
	public int set_timeout(DeviceT* dev, int ms);

	/* how often, and how far apart, a failed exchange is retried */
	[CCode (cname = "tuya_set_retry")]
	public int set_retry(DeviceT* dev, int limit, int delay_ms);

	/* the deadline of a round trip, in milliseconds */
	[CCode (cname = "tuya_timeout")]
	public int timeout(DeviceT* dev);

	/* how often a failed exchange is retried */
	[CCode (cname = "tuya_retry_limit")]
	public int retry_limit(DeviceT* dev);

	/* the milliseconds between retries */
	[CCode (cname = "tuya_retry_delay")]
	public int retry_delay(DeviceT* dev);

	/* non-blocking mode on (1) or off (0) */
	[CCode (cname = "tuya_set_nonblocking")]
	public int set_nonblocking(DeviceT* dev, int enable);

	/* ---- device22 ---- */

	/* the data points a device22 status query asks for */
	[CCode (cname = "tuya_set_poll_dps")]
	public int set_poll_dps(DeviceT* dev, uint16* dps, int n);

	/* poll the data points named (device22 mode), or stop with NULL */
	[CCode (cname = "tuya_set_device22")]
	public void set_device22(DeviceT* dev, string? null_dps_json);

	/* whether device22 mode is on */
	[CCode (cname = "tuya_is_device22")]
	public bool is_device22(DeviceT* dev);

	/* ---- Data points ---- */

	/* ask the device for its data points and keep them on the handle */
	[CCode (cname = "tuya_refresh")]
	public int refresh(DeviceT* dev);

	/* a heartbeat: whether the device answers */
	[CCode (cname = "tuya_ping")]
	public int ping(DeviceT* dev);

	/* how many data points the handle holds */
	[CCode (cname = "tuya_dp_count")]
	public int dp_count(DeviceT* dev);

	/* the position of data point dp, or -1 */
	[CCode (cname = "tuya_dp_index")]
	public int dp_index(DeviceT* dev, uint16 dp);

	/* the id of the data point at position i */
	[CCode (cname = "tuya_dp_id_at")]
	public uint16 dp_id_at(DeviceT* dev, int i);

	/* the kind of the value at position i, enum tuya_value_type */
	[CCode (cname = "tuya_dp_type_at")]
	public int dp_type_at(DeviceT* dev, int i);

	/* the value at position i, a bool or int */
	[CCode (cname = "tuya_dp_int_at")]
	public int dp_int_at(DeviceT* dev, int i);

	/* the value at position i as text, into *out */
	[CCode (cname = "tuya_dp_str_at")]
	public int dp_str_at(DeviceT* dev, int i, char** @out);

	/* the data points as the device sent them, JSON, into *out */
	[CCode (cname = "tuya_status_json")]
	public int status_json(DeviceT* dev, char** @out);

	/* ---- Writing data points ---- */

	/* open a batch of writes */
	[CCode (cname = "tuya_write_begin")]
	public int write_begin(DeviceT* dev);

	/* add a bool (0 or 1) to the batch */
	[CCode (cname = "tuya_write_bool")]
	public int write_bool(DeviceT* dev, uint16 dp, int @value);

	/* add an integer to the batch */
	[CCode (cname = "tuya_write_int")]
	public int write_int(DeviceT* dev, uint16 dp, int @value);

	/* add a string to the batch */
	[CCode (cname = "tuya_write_str")]
	public int write_str(DeviceT* dev, uint16 dp, string? @value);

	/* add a number, given as text, to the batch */
	[CCode (cname = "tuya_write_number")]
	public int write_number(DeviceT* dev, uint16 dp, string? text);

	/* send the batch in one frame and keep the answer */
	[CCode (cname = "tuya_write_commit")]
	public int write_commit(DeviceT* dev);

	/* drop the batch */
	[CCode (cname = "tuya_write_abort")]
	public void write_abort(DeviceT* dev);

	/* write one bool (0 or 1) */
	[CCode (cname = "tuya_set_bool")]
	public int set_bool(DeviceT* dev, uint16 dp, int @value);

	/* write one integer */
	[CCode (cname = "tuya_set_int")]
	public int set_int(DeviceT* dev, uint16 dp, int @value);

	/* write one string */
	[CCode (cname = "tuya_set_str")]
	public int set_str(DeviceT* dev, uint16 dp, string? @value);

	/* write one number, given as text */
	[CCode (cname = "tuya_set_number")]
	public int set_number(DeviceT* dev, uint16 dp, string? text);

	/* ---- Raw frames ---- */

	/* an encrypted frame for a command, into the caller's buffer */
	[CCode (cname = "tuya_frame_build")]
	public int frame_build(DeviceT* dev, int cmd, string? payload, uint8* @out, int cap);

	/* decrypt a received frame and keep its data points */
	[CCode (cname = "tuya_frame_decode")]
	public int frame_decode(DeviceT* dev, uint8* @in, int len);

	/* send bytes as they are */
	[CCode (cname = "tuya_send")]
	public int send(DeviceT* dev, uint8* buf, int len);

	/* receive what bytes there are */
	[CCode (cname = "tuya_recv")]
	public int recv(DeviceT* dev, uint8* buf, int cap);

	/* receive one whole frame */
	[CCode (cname = "tuya_recv_frame")]
	public int recv_frame(DeviceT* dev, uint8* buf, int cap, int minsize);

	/* 1 when a receive would not wait */
	[CCode (cname = "tuya_readable")]
	public int readable(DeviceT* dev);

	/* 1 when a send would not wait */
	[CCode (cname = "tuya_writable")]
	public int writable(DeviceT* dev);

	/* told of each frame sent or received */
	[CCode (cname = "tuya_trace_fn", has_target = false)]
	public delegate void TraceFn(void* ctx, int tx, uint8* buf, int len);

	/* a function told of every frame, for debugging */
	[CCode (cname = "tuya_set_trace")]
	public void set_trace(DeviceT* dev, TraceFn? cb, void* ctx);

	/* ---- The handshake, step by step ---- */

	/* connect to a host and port without the handshake */
	[CCode (cname = "tuya_connect_tcp")]
	public int connect_tcp(DeviceT* dev, string? host, int port);

	/* send the handshake's opening frame */
	[CCode (cname = "tuya_session_begin")]
	public int session_begin(DeviceT* dev);

	/* check the device's answer and send the closing frame */
	[CCode (cname = "tuya_session_end")]
	public int session_end(DeviceT* dev, uint8* @in, int len);

	/* ---- Configuration files ---- */

	/* an opaque handle */
	[CCode (cname = "tuya_conf_t", has_type_id = false)]
	public struct ConfT {
	}

	/* read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out */
	[CCode (cname = "tuya_conf_load")]
	public int conf_load(string? path, ConfT** @out);

	/* read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out */
	[CCode (cname = "tuya_conf_load_tinytuya")]
	public int conf_load_tinytuya(string? path, ConfT** @out);

	/* why the file was not read: the code, and the words into *out */
	[CCode (cname = "tuya_conf_error")]
	public int conf_error(ConfT* conf, char** @out);

	/* the value of KEY in [TABLE], into *out */
	[CCode (cname = "tuya_conf_get")]
	public int conf_get(ConfT* conf, string? table, string? key, char** @out);

	/* write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept */
	[CCode (cname = "tuya_conf_set")]
	public int conf_set(string? path, string? table, string? key, string? @value);

	/* free the handle */
	[CCode (cname = "tuya_conf_free")]
	public void conf_free(ConfT* conf);

	/* ---- Models and entities ---- */

	/* how many models there are */
	[CCode (cname = "tuya_model_count")]
	public int model_count();

	/* the stem of the Ith model (0 up, in the order of the stems), into *out */
	[CCode (cname = "tuya_model_at")]
	public int model_at(int i, char** @out);

	/* the stem of the Ith model that lists the product id (run-time models first), into *out */
	[CCode (cname = "tuya_model_for_product")]
	public int model_for_product(string? product_id, int i, char** @out);

	/* a fact about the model of STEM, into *out */
	[CCode (cname = "tuya_model_info")]
	public int model_info(string? stem, string? key, char** @out);

	/* load the models of a .device file, or of every one in a directory, over those held: how many */
	[CCode (cname = "tuya_model_load")]
	public int model_load(string? path);

	/* what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out */
	[CCode (cname = "tuya_model_error")]
	public int model_error(char** @out);

	/* set a device's model, by stem or product id */
	[CCode (cname = "tuya_set_model")]
	public int set_model(DeviceT* dev, string? stem_or_product);

	/* the stem of the model a product id would get on this device, into *out */
	[CCode (cname = "tuya_match_model")]
	public int match_model(DeviceT* dev, string? product_id, char** @out);

	/* the stem of a device's model, into *out */
	[CCode (cname = "tuya_device_model")]
	public int device_model(DeviceT* dev, char** @out);

	/* how many entities a device's model has */
	[CCode (cname = "tuya_entity_count")]
	public int entity_count(DeviceT* dev);

	/* the key of the Ith entity, into *out */
	[CCode (cname = "tuya_entity_at")]
	public int entity_at(DeviceT* dev, int i, char** @out);

	/* a fact about an entity, into *out */
	[CCode (cname = "tuya_entity_info")]
	public int entity_info(DeviceT* dev, string? ent, string? key, char** @out);

	/* how many properties an entity has */
	[CCode (cname = "tuya_prop_count")]
	public int prop_count(DeviceT* dev, string? ent);

	/* the name of the Ith property of an entity, into *out */
	[CCode (cname = "tuya_prop_at")]
	public int prop_at(DeviceT* dev, string? ent, int i, char** @out);

	/* a fact about a property, into *out */
	[CCode (cname = "tuya_prop_info")]
	public int prop_info(DeviceT* dev, string? ent, string? prop, string? key, char** @out);

	/* the value of a property, into *out */
	[CCode (cname = "tuya_get")]
	public int @get(DeviceT* dev, string? ent, string? prop, char** @out);

	/* set a property to a value, by the rules of the model */
	[CCode (cname = "tuya_set")]
	public int @set(DeviceT* dev, string? ent, string? prop, string? @value);

	/* the ID=JSON lines tuya_set would write, into *out; writes nothing */
	[CCode (cname = "tuya_set_preview")]
	public int set_preview(DeviceT* dev, string? ent, string? prop, string? @value, char** @out);

	/* why the last entity call failed, into *out */
	[CCode (cname = "tuya_entity_error")]
	public int entity_error(DeviceT* dev, char** @out);

	/* TUYA_OK when a property has a value now */
	[CCode (cname = "tuya_prop_has_value")]
	public int prop_has_value(DeviceT* dev, string? ent, string? prop);

	/* a property's value as an int (0 when it has none) */
	[CCode (cname = "tuya_prop_int")]
	public int prop_int(DeviceT* dev, string? ent, string? prop);

	/* a property's value as a double (0 when it has none) */
	[CCode (cname = "tuya_prop_float")]
	public double prop_float(DeviceT* dev, string? ent, string? prop);

	/* a property's value as 0 or 1 (0 when it has none) */
	[CCode (cname = "tuya_prop_bool")]
	public int prop_bool(DeviceT* dev, string? ent, string? prop);

	/* set a property to an int, by the rules of the model */
	[CCode (cname = "tuya_prop_set_int")]
	public int prop_set_int(DeviceT* dev, string? ent, string? prop, int @value);

	/* set a property to a double, by the rules of the model */
	[CCode (cname = "tuya_prop_set_float")]
	public int prop_set_float(DeviceT* dev, string? ent, string? prop, double @value);

	/* set a property to 0 or 1, by the rules of the model */
	[CCode (cname = "tuya_prop_set_bool")]
	public int prop_set_bool(DeviceT* dev, string? ent, string? prop, int @value);

	/* ---- Device classes ---- */

	/* an opaque handle */
	[CCode (cname = "tuya_obj_t", has_type_id = false)]
	public struct ObjT {
	}

	/* an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none) */
	[CCode (cname = "tuya_obj_open")]
	public int obj_open(DeviceT* dev, ObjT** @out);

	/* free the handle */
	[CCode (cname = "tuya_obj_free")]
	public void obj_free(ObjT* o);

	/* obj role dp (seatuya_class(3)) */
	[CCode (cname = "tuya_obj_role_dp")]
	public int obj_role_dp(ObjT* o, string? role);

	/* obj has role (seatuya_class(3)) */
	[CCode (cname = "tuya_obj_has_role")]
	public int obj_has_role(ObjT* o, string? role);

	/* is (seatuya_class(3)) */
	[CCode (cname = "tuya_is")]
	public int @is(ObjT* o, string? stem);

	/* obj get num (seatuya_class(3)) */
	[CCode (cname = "tuya_obj_get_num")]
	public double obj_get_num(ObjT* o, string? role);

	/* obj get bool (seatuya_class(3)) */
	[CCode (cname = "tuya_obj_get_bool")]
	public int obj_get_bool(ObjT* o, string? role);

	/* switchable on (seatuya_class(3)) */
	[CCode (cname = "tuya_switchable_on")]
	public int switchable_on(ObjT* o);

	/* switchable off (seatuya_class(3)) */
	[CCode (cname = "tuya_switchable_off")]
	public int switchable_off(ObjT* o);

	/* switchable toggle (seatuya_class(3)) */
	[CCode (cname = "tuya_switchable_toggle")]
	public int switchable_toggle(ObjT* o);

	/* switchable is on (seatuya_class(3)) */
	[CCode (cname = "tuya_switchable_is_on")]
	public int switchable_is_on(ObjT* o);

	/* dimmable set percent (seatuya_class(3)) */
	[CCode (cname = "tuya_dimmable_set_percent")]
	public int dimmable_set_percent(ObjT* o, int pct);

	/* dimmable get percent (seatuya_class(3)) */
	[CCode (cname = "tuya_dimmable_get_percent")]
	public int dimmable_get_percent(ObjT* o);

	/* mode set (seatuya_class(3)) */
	[CCode (cname = "tuya_mode_set")]
	public int mode_set(ObjT* o, string? role, string? mode);

	/* climate set temp (seatuya_class(3)) */
	[CCode (cname = "tuya_climate_set_temp")]
	public int climate_set_temp(ObjT* o, double celsius);

	/* climate get temp (seatuya_class(3)) */
	[CCode (cname = "tuya_climate_get_temp")]
	public double climate_get_temp(ObjT* o);

	/* climate set mode (seatuya_class(3)) */
	[CCode (cname = "tuya_climate_set_mode")]
	public int climate_set_mode(ObjT* o, string? mode);

	/* climate set preset (seatuya_class(3)) */
	[CCode (cname = "tuya_climate_set_preset")]
	public int climate_set_preset(ObjT* o, string? preset);

	/* bulb on (seatuya_class(3)) */
	[CCode (cname = "tuya_bulb_on")]
	public int bulb_on(ObjT* o);

	/* bulb off (seatuya_class(3)) */
	[CCode (cname = "tuya_bulb_off")]
	public int bulb_off(ObjT* o);

	/* bulb set brightness (seatuya_class(3)) */
	[CCode (cname = "tuya_bulb_set_brightness")]
	public int bulb_set_brightness(ObjT* o, int pct);

	/* bulb set color temp (seatuya_class(3)) */
	[CCode (cname = "tuya_bulb_set_color_temp")]
	public int bulb_set_color_temp(ObjT* o, int pct);

	/* outlet on (seatuya_class(3)) */
	[CCode (cname = "tuya_outlet_on")]
	public int outlet_on(ObjT* o);

	/* outlet off (seatuya_class(3)) */
	[CCode (cname = "tuya_outlet_off")]
	public int outlet_off(ObjT* o);

	/* outlet power w (seatuya_class(3)) */
	[CCode (cname = "tuya_outlet_power_w")]
	public double outlet_power_w(ObjT* o);

	/* outlet energy kwh (seatuya_class(3)) */
	[CCode (cname = "tuya_outlet_energy_kwh")]
	public double outlet_energy_kwh(ObjT* o);

	/* cover open (seatuya_class(3)) */
	[CCode (cname = "tuya_cover_open")]
	public int cover_open(ObjT* o);

	/* cover close (seatuya_class(3)) */
	[CCode (cname = "tuya_cover_close")]
	public int cover_close(ObjT* o);

	/* cover stop (seatuya_class(3)) */
	[CCode (cname = "tuya_cover_stop")]
	public int cover_stop(ObjT* o);

	/* cover set position (seatuya_class(3)) */
	[CCode (cname = "tuya_cover_set_position")]
	public int cover_set_position(ObjT* o, int pct);

	/* cover get position (seatuya_class(3)) */
	[CCode (cname = "tuya_cover_get_position")]
	public int cover_get_position(ObjT* o);

	/* fan on (seatuya_class(3)) */
	[CCode (cname = "tuya_fan_on")]
	public int fan_on(ObjT* o);

	/* fan off (seatuya_class(3)) */
	[CCode (cname = "tuya_fan_off")]
	public int fan_off(ObjT* o);

	/* fan set speed (seatuya_class(3)) */
	[CCode (cname = "tuya_fan_set_speed")]
	public int fan_set_speed(ObjT* o, int pct);

	/* fan set preset (seatuya_class(3)) */
	[CCode (cname = "tuya_fan_set_preset")]
	public int fan_set_preset(ObjT* o, string? preset);

	/* humidifier on (seatuya_class(3)) */
	[CCode (cname = "tuya_humidifier_on")]
	public int humidifier_on(ObjT* o);

	/* humidifier off (seatuya_class(3)) */
	[CCode (cname = "tuya_humidifier_off")]
	public int humidifier_off(ObjT* o);

	/* humidifier set target (seatuya_class(3)) */
	[CCode (cname = "tuya_humidifier_set_target")]
	public int humidifier_set_target(ObjT* o, int rh);

	/* humidifier set mode (seatuya_class(3)) */
	[CCode (cname = "tuya_humidifier_set_mode")]
	public int humidifier_set_mode(ObjT* o, string? mode);

	/* vacuum start (seatuya_class(3)) */
	[CCode (cname = "tuya_vacuum_start")]
	public int vacuum_start(ObjT* o);

	/* vacuum stop (seatuya_class(3)) */
	[CCode (cname = "tuya_vacuum_stop")]
	public int vacuum_stop(ObjT* o);

	/* vacuum return to base (seatuya_class(3)) */
	[CCode (cname = "tuya_vacuum_return_to_base")]
	public int vacuum_return_to_base(ObjT* o);

	/* lock unlock (seatuya_class(3)) */
	[CCode (cname = "tuya_lock_unlock")]
	public int lock_unlock(ObjT* o);

	/* lock is locked (seatuya_class(3)) */
	[CCode (cname = "tuya_lock_is_locked")]
	public int lock_is_locked(ObjT* o);

	/* water heater on (seatuya_class(3)) */
	[CCode (cname = "tuya_water_heater_on")]
	public int water_heater_on(ObjT* o);

	/* water heater off (seatuya_class(3)) */
	[CCode (cname = "tuya_water_heater_off")]
	public int water_heater_off(ObjT* o);

	/* water heater set temp (seatuya_class(3)) */
	[CCode (cname = "tuya_water_heater_set_temp")]
	public int water_heater_set_temp(ObjT* o, double celsius);

	/* water heater get temp (seatuya_class(3)) */
	[CCode (cname = "tuya_water_heater_get_temp")]
	public double water_heater_get_temp(ObjT* o);

	/* valve open (seatuya_class(3)) */
	[CCode (cname = "tuya_valve_open")]
	public int valve_open(ObjT* o);

	/* valve close (seatuya_class(3)) */
	[CCode (cname = "tuya_valve_close")]
	public int valve_close(ObjT* o);

	/* siren on (seatuya_class(3)) */
	[CCode (cname = "tuya_siren_on")]
	public int siren_on(ObjT* o);

	/* siren off (seatuya_class(3)) */
	[CCode (cname = "tuya_siren_off")]
	public int siren_off(ObjT* o);

	/* siren set volume (seatuya_class(3)) */
	[CCode (cname = "tuya_siren_set_volume")]
	public int siren_set_volume(ObjT* o, int pct);

	/* siren set tone (seatuya_class(3)) */
	[CCode (cname = "tuya_siren_set_tone")]
	public int siren_set_tone(ObjT* o, string? tone);

	/* ---- The Tuya cloud ---- */

	/* an opaque handle */
	[CCode (cname = "tuya_cloud_t", has_type_id = false)]
	public struct CloudT {
	}

	/* a client of the Tuya cloud's OpenAPI, a handle into *out */
	[CCode (cname = "tuya_cloud_new")]
	public int cloud_new(string? region, string? key, string? secret, CloudT** @out);

	/* free the handle */
	[CCode (cname = "tuya_cloud_free")]
	public void cloud_free(CloudT* c);

	/* use the HTTPS transport of libseatuya_cloud */
	[CCode (cname = "tuya_cloud_use_https")]
	public int cloud_use_https(CloudT* c);

	/* a signed call of the OpenAPI, the result as JSON into *out */
	[CCode (cname = "tuya_cloud_call")]
	public int cloud_call(CloudT* c, string? method, string? path, string? body, char** @out);

	/* a fact of a device (local_key, name, ...) into *out */
	[CCode (cname = "tuya_cloud_device_info")]
	public int cloud_device_info(CloudT* c, string? device_id, string? key, char** @out);

	/* the devices of the account of a device: how many, or a negative code */
	[CCode (cname = "tuya_cloud_devices")]
	public int cloud_devices(CloudT* c, string? device_id);

	/* a fact of the I-th device listed by tuya_cloud_devices into *out */
	[CCode (cname = "tuya_cloud_device_at")]
	public int cloud_device_at(CloudT* c, int i, string? key, char** @out);

	/* a device's thing model, as JSON text into *out */
	[CCode (cname = "tuya_cloud_thing_model")]
	public int cloud_thing_model(CloudT* c, string? device_id, char** @out);

	/* a thing model to the text of a .device file into *out */
	[CCode (cname = "tuya_thing2dev")]
	public int thing2dev(CloudT* c, string? model_json, string? product_id, string? product_name, char** @out);

	/* why the last call failed: the code, and the words into *out */
	[CCode (cname = "tuya_cloud_error")]
	public int cloud_error(CloudT* c, char** @out);

	/* make the report of a device product, the text of its .device into *out */
	[CCode (cname = "tuya_report_make")]
	public int report_make(CloudT* c, string? device_id, char** @out);

	/* write the report made where tuya_model_load finds it, the path into *out */
	[CCode (cname = "tuya_report_install")]
	public int report_install(CloudT* c, char** @out);

	/* the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code */
	[CCode (cname = "tuya_report_state")]
	public int report_state(CloudT* c, string? product_id);

	/* record the user's answer (1 yes, 0 no) for the report last made */
	[CCode (cname = "tuya_report_answer")]
	public int report_answer(CloudT* c, int yes);

	/* send the kept report of a product after a yes */
	[CCode (cname = "tuya_report_send")]
	public int report_send(CloudT* c, string? product_id);

	/* the address reports go to, https://HOST/PATH (NULL or empty: the built-in one) */
	[CCode (cname = "tuya_report_set_url")]
	public int report_set_url(CloudT* c, string? url);

	/* the address reports go to, into *out (empty when there is none) */
	[CCode (cname = "tuya_report_url")]
	public int report_url(CloudT* c, char** @out);
}
