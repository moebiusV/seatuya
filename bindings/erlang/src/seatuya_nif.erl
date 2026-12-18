%% seatuya_nif.erl -- the raw layer of seatuya's Erlang binding (and so
%% of its Elixir binding): the module of the NIF library seatuya_nif.
%% Made by tools/genapi from api/seatuya.api (make api): do not edit.
%% Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
%%
%% Every call of libseatuya (seatuya(3)) as a function of the same name,
%% and every constant and enum member as a function in lower case,
%% tuya_err_timeout() (seatuya.hrl has them as macros).  Strings are
%% binaries (undefined or <<>> passes NULL; undefined for a NULL result
%% where the call may return one); out arguments come back after the
%% result in a tuple; bytes and a filled buffer are binaries, the buffer
%% given by its size.  A handle is a resource, freed by its free call (or,
%% forgotten, by the garbage collector); a freed one raises error:closed.
%% A callback is a pid, or undefined.  The NIF library is $SEATUYA_NIF,
%% or priv/seatuya_nif.so of the application seatuya.
-module(seatuya_nif).
-on_load(init/0).

-export([tuya_version/0,
         tuya_abi_version/0,
         tuya_errstr/1,
         tuya_protocol_parse/1,
         tuya_protocol_name/1,
         tuya_new/1,
         tuya_open/4,
         tuya_free/1,
         tuya_set_protocol/2,
         tuya_overlay_apply/3,
         tuya_set_credentials/3,
         tuya_device_id/1,
         tuya_local_key/1,
         tuya_host/1,
         tuya_protocol/1,
         tuya_session/1,
         tuya_socket/1,
         tuya_errno/1,
         tuya_connect/3,
         tuya_connect_resume/1,
         tuya_disconnect/1,
         tuya_reconnect/1,
         tuya_fd/1,
         tuya_set_timeout/2,
         tuya_set_retry/3,
         tuya_timeout/1,
         tuya_retry_limit/1,
         tuya_retry_delay/1,
         tuya_set_nonblocking/2,
         tuya_set_poll_dps/2,
         tuya_set_device22/2,
         tuya_is_device22/1,
         tuya_refresh/1,
         tuya_ping/1,
         tuya_dp_count/1,
         tuya_dp_index/2,
         tuya_dp_id_at/2,
         tuya_dp_type_at/2,
         tuya_dp_int_at/2,
         tuya_dp_str_at/2,
         tuya_status_json/1,
         tuya_write_begin/1,
         tuya_write_bool/3,
         tuya_write_int/3,
         tuya_write_str/3,
         tuya_write_number/3,
         tuya_write_commit/1,
         tuya_write_abort/1,
         tuya_set_bool/3,
         tuya_set_int/3,
         tuya_set_str/3,
         tuya_set_number/3,
         tuya_frame_build/4,
         tuya_frame_decode/2,
         tuya_send/2,
         tuya_recv/2,
         tuya_recv_frame/3,
         tuya_readable/1,
         tuya_writable/1,
         tuya_set_trace/2,
         tuya_connect_tcp/3,
         tuya_session_begin/1,
         tuya_session_end/2,
         tuya_conf_load/1,
         tuya_conf_load_tinytuya/1,
         tuya_conf_error/1,
         tuya_conf_get/3,
         tuya_conf_set/4,
         tuya_conf_free/1,
         tuya_model_count/0,
         tuya_model_at/1,
         tuya_model_for_product/2,
         tuya_model_info/2,
         tuya_model_load/1,
         tuya_model_error/0,
         tuya_set_model/2,
         tuya_match_model/2,
         tuya_device_model/1,
         tuya_entity_count/1,
         tuya_entity_at/2,
         tuya_entity_info/3,
         tuya_prop_count/2,
         tuya_prop_at/3,
         tuya_prop_info/4,
         tuya_get/3,
         tuya_set/4,
         tuya_set_preview/4,
         tuya_entity_error/1,
         tuya_prop_has_value/3,
         tuya_prop_int/3,
         tuya_prop_float/3,
         tuya_prop_bool/3,
         tuya_prop_set_int/4,
         tuya_prop_set_float/4,
         tuya_prop_set_bool/4,
         tuya_obj_open/1,
         tuya_obj_free/1,
         tuya_obj_role_dp/2,
         tuya_obj_has_role/2,
         tuya_is/2,
         tuya_obj_get_num/2,
         tuya_obj_get_bool/2,
         tuya_switchable_on/1,
         tuya_switchable_off/1,
         tuya_switchable_toggle/1,
         tuya_switchable_is_on/1,
         tuya_dimmable_set_percent/2,
         tuya_dimmable_get_percent/1,
         tuya_mode_set/3,
         tuya_climate_set_temp/2,
         tuya_climate_get_temp/1,
         tuya_climate_set_mode/2,
         tuya_climate_set_preset/2,
         tuya_bulb_on/1,
         tuya_bulb_off/1,
         tuya_bulb_set_brightness/2,
         tuya_bulb_set_color_temp/2,
         tuya_outlet_on/1,
         tuya_outlet_off/1,
         tuya_outlet_power_w/1,
         tuya_outlet_energy_kwh/1,
         tuya_cover_open/1,
         tuya_cover_close/1,
         tuya_cover_stop/1,
         tuya_cover_set_position/2,
         tuya_cover_get_position/1,
         tuya_fan_on/1,
         tuya_fan_off/1,
         tuya_fan_set_speed/2,
         tuya_fan_set_preset/2,
         tuya_humidifier_on/1,
         tuya_humidifier_off/1,
         tuya_humidifier_set_target/2,
         tuya_humidifier_set_mode/2,
         tuya_vacuum_start/1,
         tuya_vacuum_stop/1,
         tuya_vacuum_return_to_base/1,
         tuya_lock_unlock/1,
         tuya_lock_is_locked/1,
         tuya_water_heater_on/1,
         tuya_water_heater_off/1,
         tuya_water_heater_set_temp/2,
         tuya_water_heater_get_temp/1,
         tuya_valve_open/1,
         tuya_valve_close/1,
         tuya_siren_on/1,
         tuya_siren_off/1,
         tuya_siren_set_volume/2,
         tuya_siren_set_tone/2,
         tuya_cloud_new/3,
         tuya_cloud_free/1,
         tuya_cloud_use_https/1,
         tuya_cloud_call/4,
         tuya_cloud_device_info/3,
         tuya_cloud_devices/2,
         tuya_cloud_device_at/3,
         tuya_cloud_thing_model/2,
         tuya_thing2dev/4,
         tuya_cloud_error/1,
         tuya_report_make/2,
         tuya_report_install/1,
         tuya_report_state/2,
         tuya_report_answer/2,
         tuya_report_send/2,
         tuya_report_set_url/2,
         tuya_report_url/1]).
-export([init/0,
         tuya_ok/0,
         tuya_err_inval/0,
         tuya_err_nomem/0,
         tuya_err_state/0,
         tuya_err_resolve/0,
         tuya_err_connect/0,
         tuya_err_timeout/0,
         tuya_err_io/0,
         tuya_err_protocol/0,
         tuya_err_crypto/0,
         tuya_err_session/0,
         tuya_err_device/0,
         tuya_err_nospace/0,
         tuya_err_again/0,
         tuya_err_absent/0,
         tuya_cmd_udp/0,
         tuya_cmd_ap_config/0,
         tuya_cmd_active/0,
         tuya_cmd_bind/0,
         tuya_cmd_rename_gw/0,
         tuya_cmd_rename_device/0,
         tuya_cmd_unbind/0,
         tuya_cmd_control/0,
         tuya_cmd_status/0,
         tuya_cmd_heart_beat/0,
         tuya_cmd_dp_query/0,
         tuya_cmd_query_wifi/0,
         tuya_cmd_token_bind/0,
         tuya_cmd_control_new/0,
         tuya_cmd_enable_wifi/0,
         tuya_cmd_dp_query_new/0,
         tuya_cmd_scene_execute/0,
         tuya_cmd_updatedps/0,
         tuya_cmd_udp_new/0,
         tuya_cmd_ap_config_new/0,
         tuya_cmd_get_local_time/0,
         tuya_cmd_weather_open/0,
         tuya_cmd_weather_data/0,
         tuya_cmd_state_upload_syn/0,
         tuya_cmd_state_upload_syn_recv/0,
         tuya_cmd_heart_beat_stop/0,
         tuya_cmd_stream_trans/0,
         tuya_cmd_get_wifi_status/0,
         tuya_cmd_wifi_connect_test/0,
         tuya_cmd_get_mac/0,
         tuya_cmd_get_ir_status/0,
         tuya_cmd_ir_tx_rx_test/0,
         tuya_cmd_lan_gw_active/0,
         tuya_cmd_lan_sub_dev_request/0,
         tuya_cmd_lan_delete_sub_dev/0,
         tuya_cmd_lan_report_sub_dev/0,
         tuya_cmd_lan_scene/0,
         tuya_cmd_lan_publish_cloud_config/0,
         tuya_cmd_lan_publish_app_config/0,
         tuya_cmd_lan_export_app_config/0,
         tuya_cmd_lan_publish_scene_panel/0,
         tuya_cmd_lan_remove_gw/0,
         tuya_cmd_lan_check_gw_update/0,
         tuya_cmd_lan_gw_update/0,
         tuya_cmd_lan_set_gw_channel/0,
         tuya_proto_v31/0,
         tuya_proto_v33/0,
         tuya_proto_v34/0,
         tuya_proto_v35/0,
         tuya_session_invalid/0,
         tuya_session_starting/0,
         tuya_session_finalizing/0,
         tuya_session_established/0,
         tuya_sock_no_such_host/0,
         tuya_sock_no_sock_avail/0,
         tuya_sock_failed/0,
         tuya_sock_disconnected/0,
         tuya_sock_connecting/0,
         tuya_sock_connected/0,
         tuya_sock_ready/0,
         tuya_sock_receiving/0,
         tuya_default_port/0,
         tuya_default_retry_limit/0,
         tuya_default_retry_delay_ms/0,
         tuya_default_timeout_ms/0,
         tuya_val_none/0,
         tuya_val_bool/0,
         tuya_val_int/0,
         tuya_val_str/0,
         tuya_val_json/0,
         tuya_val_number/0,
         tuya_max_frame/0,
         tuya_report_unasked/0,
         tuya_report_declined/0,
         tuya_report_accepted/0,
         tuya_report_sent/0]).

%% loads the NIF library: $SEATUYA_NIF, or the application's priv/
-spec init() -> ok | {error, {atom(), string()}}.
init() ->
    Lib = case os:getenv("SEATUYA_NIF") of
              Path when is_list(Path), Path =/= "" -> filename:rootname(Path);
              _ -> filename:join(priv_dir(), "seatuya_nif")
          end,
    erlang:load_nif(Lib, 0).

-spec priv_dir() -> file:filename().
priv_dir() ->
    case code:priv_dir(seatuya) of
        {error, _} -> filename:join(filename:dirname(filename:dirname(code:which(?MODULE))), "priv");
        Dir -> Dir
    end.

%%% ---- Version ----

%% the library's version, "0.2.0"
-spec tuya_version() -> binary().
tuya_version() ->
    erlang:nif_error(not_loaded).

%% the ABI generation, raised only when a symbol changes meaning or goes
-spec tuya_abi_version() -> integer().
tuya_abi_version() ->
    erlang:nif_error(not_loaded).

%%% ---- Status codes ----

%% the words for a status code
-spec tuya_errstr(integer()) -> binary().
tuya_errstr(_Err) ->
    erlang:nif_error(not_loaded).

%%% ---- Rules ----

%%% ---- Tuya command types ----

%%% ---- Protocol versions ----

%%% ---- Session state ----

%%% ---- Socket state ----

%%% ---- Opaque device handle ----

%%% ---- Constants ----

%%% ---- Protocol names ----

%% a protocol version from its name, "3.1" to "3.5"
-spec tuya_protocol_parse(iodata() | undefined) -> {integer(), integer()}.
tuya_protocol_parse(_S) ->
    erlang:nif_error(not_loaded).

%% the name of a protocol version, "3.3", into *out
-spec tuya_protocol_name(integer()) -> {integer(), binary()}.
tuya_protocol_name(_P) ->
    erlang:nif_error(not_loaded).

%%% ---- Handles ----

%% a new handle, not connected, into *out
-spec tuya_new(iodata() | undefined) -> {integer(), reference() | undefined}.
tuya_new(_Version) ->
    erlang:nif_error(not_loaded).

%% a new handle into *out, its credentials set, connected and negotiated
-spec tuya_open(iodata() | undefined, iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), reference() | undefined}.
tuya_open(_DeviceId, _Host, _LocalKey, _Version) ->
    erlang:nif_error(not_loaded).

%% disconnect and free a handle
-spec tuya_free(reference()) -> ok.
tuya_free(_Dev) ->
    erlang:nif_error(not_loaded).

%% change the protocol of a handle that is not connected
-spec tuya_set_protocol(reference(), iodata() | undefined) -> integer().
tuya_set_protocol(_Dev, _Version) ->
    erlang:nif_error(not_loaded).

%% set a handle's protocol and device22 from what is known of the product
-spec tuya_overlay_apply(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_overlay_apply(_Dev, _ProductId, _ConfigStem) ->
    erlang:nif_error(not_loaded).

%% set the device id and local key
-spec tuya_set_credentials(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_set_credentials(_Dev, _DeviceId, _LocalKey) ->
    erlang:nif_error(not_loaded).

%% the device id, into *out
-spec tuya_device_id(reference()) -> {integer(), binary()}.
tuya_device_id(_Dev) ->
    erlang:nif_error(not_loaded).

%% the local key, into *out
-spec tuya_local_key(reference()) -> {integer(), binary()}.
tuya_local_key(_Dev) ->
    erlang:nif_error(not_loaded).

%% the host it connects to, into *out
-spec tuya_host(reference()) -> {integer(), binary()}.
tuya_host(_Dev) ->
    erlang:nif_error(not_loaded).

%% the protocol version
-spec tuya_protocol(reference()) -> integer().
tuya_protocol(_Dev) ->
    erlang:nif_error(not_loaded).

%% the state of the session
-spec tuya_session(reference()) -> integer().
tuya_session(_Dev) ->
    erlang:nif_error(not_loaded).

%% the state of the socket
-spec tuya_socket(reference()) -> integer().
tuya_socket(_Dev) ->
    erlang:nif_error(not_loaded).

%% the status code of the handle's last failing call, TUYA_OK when it succeeded
-spec tuya_errno(reference()) -> integer().
tuya_errno(_Dev) ->
    erlang:nif_error(not_loaded).

%%% ---- Connection ----

%% connect to a host and port and negotiate the session
-spec tuya_connect(reference(), iodata() | undefined, integer()) -> integer().
tuya_connect(_Dev, _Host, _Port) ->
    erlang:nif_error(not_loaded).

%% carry on a non-blocking connect
-spec tuya_connect_resume(reference()) -> integer().
tuya_connect_resume(_Dev) ->
    erlang:nif_error(not_loaded).

%% close the connection
-spec tuya_disconnect(reference()) -> ok.
tuya_disconnect(_Dev) ->
    erlang:nif_error(not_loaded).

%% reconnect to the same host, with a status code
-spec tuya_reconnect(reference()) -> integer().
tuya_reconnect(_Dev) ->
    erlang:nif_error(not_loaded).

%% the socket, for an event loop; -1 when not connected
-spec tuya_fd(reference()) -> integer().
tuya_fd(_Dev) ->
    erlang:nif_error(not_loaded).

%%% ---- Timing and retry ----

%% the deadline of a round trip, in milliseconds
-spec tuya_set_timeout(reference(), integer()) -> integer().
tuya_set_timeout(_Dev, _Ms) ->
    erlang:nif_error(not_loaded).

%% how often, and how far apart, a failed exchange is retried
-spec tuya_set_retry(reference(), integer(), integer()) -> integer().
tuya_set_retry(_Dev, _Limit, _DelayMs) ->
    erlang:nif_error(not_loaded).

%% the deadline of a round trip, in milliseconds
-spec tuya_timeout(reference()) -> integer().
tuya_timeout(_Dev) ->
    erlang:nif_error(not_loaded).

%% how often a failed exchange is retried
-spec tuya_retry_limit(reference()) -> integer().
tuya_retry_limit(_Dev) ->
    erlang:nif_error(not_loaded).

%% the milliseconds between retries
-spec tuya_retry_delay(reference()) -> integer().
tuya_retry_delay(_Dev) ->
    erlang:nif_error(not_loaded).

%% non-blocking mode on (1) or off (0)
-spec tuya_set_nonblocking(reference(), integer()) -> integer().
tuya_set_nonblocking(_Dev, _Enable) ->
    erlang:nif_error(not_loaded).

%%% ---- device22 ----

%% the data points a device22 status query asks for
-spec tuya_set_poll_dps(reference(), [0..65535]) -> integer().
tuya_set_poll_dps(_Dev, _Dps) ->
    erlang:nif_error(not_loaded).

%% poll the data points named (device22 mode), or stop with NULL
-spec tuya_set_device22(reference(), iodata() | undefined) -> ok.
tuya_set_device22(_Dev, _NullDpsJson) ->
    erlang:nif_error(not_loaded).

%% whether device22 mode is on
-spec tuya_is_device22(reference()) -> boolean().
tuya_is_device22(_Dev) ->
    erlang:nif_error(not_loaded).

%%% ---- Data points ----

%% ask the device for its data points and keep them on the handle
-spec tuya_refresh(reference()) -> integer().
tuya_refresh(_Dev) ->
    erlang:nif_error(not_loaded).

%% a heartbeat: whether the device answers
-spec tuya_ping(reference()) -> integer().
tuya_ping(_Dev) ->
    erlang:nif_error(not_loaded).

%% how many data points the handle holds
-spec tuya_dp_count(reference()) -> integer().
tuya_dp_count(_Dev) ->
    erlang:nif_error(not_loaded).

%% the position of data point dp, or -1
-spec tuya_dp_index(reference(), 0..65535) -> integer().
tuya_dp_index(_Dev, _Dp) ->
    erlang:nif_error(not_loaded).

%% the id of the data point at position i
-spec tuya_dp_id_at(reference(), integer()) -> integer().
tuya_dp_id_at(_Dev, _I) ->
    erlang:nif_error(not_loaded).

%% the kind of the value at position i, enum tuya_value_type
-spec tuya_dp_type_at(reference(), integer()) -> integer().
tuya_dp_type_at(_Dev, _I) ->
    erlang:nif_error(not_loaded).

%% the value at position i, a bool or int
-spec tuya_dp_int_at(reference(), integer()) -> integer().
tuya_dp_int_at(_Dev, _I) ->
    erlang:nif_error(not_loaded).

%% the value at position i as text, into *out
-spec tuya_dp_str_at(reference(), integer()) -> {integer(), binary()}.
tuya_dp_str_at(_Dev, _I) ->
    erlang:nif_error(not_loaded).

%% the data points as the device sent them, JSON, into *out
-spec tuya_status_json(reference()) -> {integer(), binary()}.
tuya_status_json(_Dev) ->
    erlang:nif_error(not_loaded).

%%% ---- Writing data points ----

%% open a batch of writes
-spec tuya_write_begin(reference()) -> integer().
tuya_write_begin(_Dev) ->
    erlang:nif_error(not_loaded).

%% add a bool (0 or 1) to the batch
-spec tuya_write_bool(reference(), 0..65535, integer()) -> integer().
tuya_write_bool(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% add an integer to the batch
-spec tuya_write_int(reference(), 0..65535, integer()) -> integer().
tuya_write_int(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% add a string to the batch
-spec tuya_write_str(reference(), 0..65535, iodata() | undefined) -> integer().
tuya_write_str(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% add a number, given as text, to the batch
-spec tuya_write_number(reference(), 0..65535, iodata() | undefined) -> integer().
tuya_write_number(_Dev, _Dp, _Text) ->
    erlang:nif_error(not_loaded).

%% send the batch in one frame and keep the answer
-spec tuya_write_commit(reference()) -> integer().
tuya_write_commit(_Dev) ->
    erlang:nif_error(not_loaded).

%% drop the batch
-spec tuya_write_abort(reference()) -> ok.
tuya_write_abort(_Dev) ->
    erlang:nif_error(not_loaded).

%% write one bool (0 or 1)
-spec tuya_set_bool(reference(), 0..65535, integer()) -> integer().
tuya_set_bool(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% write one integer
-spec tuya_set_int(reference(), 0..65535, integer()) -> integer().
tuya_set_int(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% write one string
-spec tuya_set_str(reference(), 0..65535, iodata() | undefined) -> integer().
tuya_set_str(_Dev, _Dp, _Value) ->
    erlang:nif_error(not_loaded).

%% write one number, given as text
-spec tuya_set_number(reference(), 0..65535, iodata() | undefined) -> integer().
tuya_set_number(_Dev, _Dp, _Text) ->
    erlang:nif_error(not_loaded).

%%% ---- Raw frames ----

%% an encrypted frame for a command, into the caller's buffer
-spec tuya_frame_build(reference(), integer(), iodata() | undefined, non_neg_integer()) -> {integer(), binary()}.
tuya_frame_build(_Dev, _Cmd, _Payload, _Cap) ->
    erlang:nif_error(not_loaded).

%% decrypt a received frame and keep its data points
-spec tuya_frame_decode(reference(), iodata()) -> integer().
tuya_frame_decode(_Dev, _In) ->
    erlang:nif_error(not_loaded).

%% send bytes as they are
-spec tuya_send(reference(), iodata()) -> integer().
tuya_send(_Dev, _Buf) ->
    erlang:nif_error(not_loaded).

%% receive what bytes there are
-spec tuya_recv(reference(), non_neg_integer()) -> {integer(), binary()}.
tuya_recv(_Dev, _Cap) ->
    erlang:nif_error(not_loaded).

%% receive one whole frame
-spec tuya_recv_frame(reference(), non_neg_integer(), integer()) -> {integer(), binary()}.
tuya_recv_frame(_Dev, _Cap, _Minsize) ->
    erlang:nif_error(not_loaded).

%% 1 when a receive would not wait
-spec tuya_readable(reference()) -> integer().
tuya_readable(_Dev) ->
    erlang:nif_error(not_loaded).

%% 1 when a send would not wait
-spec tuya_writable(reference()) -> integer().
tuya_writable(_Dev) ->
    erlang:nif_error(not_loaded).

%% a function told of every frame, for debugging
-spec tuya_set_trace(reference(), pid() | undefined) -> ok.
tuya_set_trace(_Dev, _Cb) ->
    erlang:nif_error(not_loaded).

%%% ---- The handshake, step by step ----

%% connect to a host and port without the handshake
-spec tuya_connect_tcp(reference(), iodata() | undefined, integer()) -> integer().
tuya_connect_tcp(_Dev, _Host, _Port) ->
    erlang:nif_error(not_loaded).

%% send the handshake's opening frame
-spec tuya_session_begin(reference()) -> integer().
tuya_session_begin(_Dev) ->
    erlang:nif_error(not_loaded).

%% check the device's answer and send the closing frame
-spec tuya_session_end(reference(), iodata()) -> integer().
tuya_session_end(_Dev, _In) ->
    erlang:nif_error(not_loaded).

%%% ---- Configuration files ----

%% read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
-spec tuya_conf_load(iodata() | undefined) -> {integer(), reference() | undefined}.
tuya_conf_load(_Path) ->
    erlang:nif_error(not_loaded).

%% read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
-spec tuya_conf_load_tinytuya(iodata() | undefined) -> {integer(), reference() | undefined}.
tuya_conf_load_tinytuya(_Path) ->
    erlang:nif_error(not_loaded).

%% why the file was not read: the code, and the words into *out
-spec tuya_conf_error(reference()) -> {integer(), binary()}.
tuya_conf_error(_Conf) ->
    erlang:nif_error(not_loaded).

%% the value of KEY in [TABLE], into *out
-spec tuya_conf_get(reference(), iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_conf_get(_Conf, _Table, _Key) ->
    erlang:nif_error(not_loaded).

%% write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
-spec tuya_conf_set(iodata() | undefined, iodata() | undefined, iodata() | undefined, iodata() | undefined) -> integer().
tuya_conf_set(_Path, _Table, _Key, _Value) ->
    erlang:nif_error(not_loaded).

%% free the handle
-spec tuya_conf_free(reference()) -> ok.
tuya_conf_free(_Conf) ->
    erlang:nif_error(not_loaded).

%%% ---- Models and entities ----

%% how many models there are
-spec tuya_model_count() -> integer().
tuya_model_count() ->
    erlang:nif_error(not_loaded).

%% the stem of the Ith model (0 up, in the order of the stems), into *out
-spec tuya_model_at(integer()) -> {integer(), binary()}.
tuya_model_at(_I) ->
    erlang:nif_error(not_loaded).

%% the stem of the Ith model that lists the product id (run-time models first), into *out
-spec tuya_model_for_product(iodata() | undefined, integer()) -> {integer(), binary()}.
tuya_model_for_product(_ProductId, _I) ->
    erlang:nif_error(not_loaded).

%% a fact about the model of STEM, into *out
-spec tuya_model_info(iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_model_info(_Stem, _Key) ->
    erlang:nif_error(not_loaded).

%% load the models of a .device file, or of every one in a directory, over those held: how many
-spec tuya_model_load(iodata() | undefined) -> integer().
tuya_model_load(_Path) ->
    erlang:nif_error(not_loaded).

%% what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
-spec tuya_model_error() -> {integer(), binary()}.
tuya_model_error() ->
    erlang:nif_error(not_loaded).

%% set a device's model, by stem or product id
-spec tuya_set_model(reference(), iodata() | undefined) -> integer().
tuya_set_model(_Dev, _StemOrProduct) ->
    erlang:nif_error(not_loaded).

%% the stem of the model a product id would get on this device, into *out
-spec tuya_match_model(reference(), iodata() | undefined) -> {integer(), binary()}.
tuya_match_model(_Dev, _ProductId) ->
    erlang:nif_error(not_loaded).

%% the stem of a device's model, into *out
-spec tuya_device_model(reference()) -> {integer(), binary()}.
tuya_device_model(_Dev) ->
    erlang:nif_error(not_loaded).

%% how many entities a device's model has
-spec tuya_entity_count(reference()) -> integer().
tuya_entity_count(_Dev) ->
    erlang:nif_error(not_loaded).

%% the key of the Ith entity, into *out
-spec tuya_entity_at(reference(), integer()) -> {integer(), binary()}.
tuya_entity_at(_Dev, _I) ->
    erlang:nif_error(not_loaded).

%% a fact about an entity, into *out
-spec tuya_entity_info(reference(), iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_entity_info(_Dev, _Ent, _Key) ->
    erlang:nif_error(not_loaded).

%% how many properties an entity has
-spec tuya_prop_count(reference(), iodata() | undefined) -> integer().
tuya_prop_count(_Dev, _Ent) ->
    erlang:nif_error(not_loaded).

%% the name of the Ith property of an entity, into *out
-spec tuya_prop_at(reference(), iodata() | undefined, integer()) -> {integer(), binary()}.
tuya_prop_at(_Dev, _Ent, _I) ->
    erlang:nif_error(not_loaded).

%% a fact about a property, into *out
-spec tuya_prop_info(reference(), iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_prop_info(_Dev, _Ent, _Prop, _Key) ->
    erlang:nif_error(not_loaded).

%% the value of a property, into *out
-spec tuya_get(reference(), iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_get(_Dev, _Ent, _Prop) ->
    erlang:nif_error(not_loaded).

%% set a property to a value, by the rules of the model
-spec tuya_set(reference(), iodata() | undefined, iodata() | undefined, iodata() | undefined) -> integer().
tuya_set(_Dev, _Ent, _Prop, _Value) ->
    erlang:nif_error(not_loaded).

%% the ID=JSON lines tuya_set would write, into *out; writes nothing
-spec tuya_set_preview(reference(), iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_set_preview(_Dev, _Ent, _Prop, _Value) ->
    erlang:nif_error(not_loaded).

%% why the last entity call failed, into *out
-spec tuya_entity_error(reference()) -> {integer(), binary()}.
tuya_entity_error(_Dev) ->
    erlang:nif_error(not_loaded).

%% TUYA_OK when a property has a value now
-spec tuya_prop_has_value(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_prop_has_value(_Dev, _Ent, _Prop) ->
    erlang:nif_error(not_loaded).

%% a property's value as an int (0 when it has none)
-spec tuya_prop_int(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_prop_int(_Dev, _Ent, _Prop) ->
    erlang:nif_error(not_loaded).

%% a property's value as a double (0 when it has none)
-spec tuya_prop_float(reference(), iodata() | undefined, iodata() | undefined) -> float().
tuya_prop_float(_Dev, _Ent, _Prop) ->
    erlang:nif_error(not_loaded).

%% a property's value as 0 or 1 (0 when it has none)
-spec tuya_prop_bool(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_prop_bool(_Dev, _Ent, _Prop) ->
    erlang:nif_error(not_loaded).

%% set a property to an int, by the rules of the model
-spec tuya_prop_set_int(reference(), iodata() | undefined, iodata() | undefined, integer()) -> integer().
tuya_prop_set_int(_Dev, _Ent, _Prop, _Value) ->
    erlang:nif_error(not_loaded).

%% set a property to a double, by the rules of the model
-spec tuya_prop_set_float(reference(), iodata() | undefined, iodata() | undefined, number()) -> integer().
tuya_prop_set_float(_Dev, _Ent, _Prop, _Value) ->
    erlang:nif_error(not_loaded).

%% set a property to 0 or 1, by the rules of the model
-spec tuya_prop_set_bool(reference(), iodata() | undefined, iodata() | undefined, integer()) -> integer().
tuya_prop_set_bool(_Dev, _Ent, _Prop, _Value) ->
    erlang:nif_error(not_loaded).

%%% ---- Device classes ----

%% an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
-spec tuya_obj_open(reference()) -> {integer(), reference() | undefined}.
tuya_obj_open(_Dev) ->
    erlang:nif_error(not_loaded).

%% free the handle
-spec tuya_obj_free(reference()) -> ok.
tuya_obj_free(_O) ->
    erlang:nif_error(not_loaded).

%% obj role dp (seatuya_class(3))
-spec tuya_obj_role_dp(reference(), iodata() | undefined) -> integer().
tuya_obj_role_dp(_O, _Role) ->
    erlang:nif_error(not_loaded).

%% obj has role (seatuya_class(3))
-spec tuya_obj_has_role(reference(), iodata() | undefined) -> integer().
tuya_obj_has_role(_O, _Role) ->
    erlang:nif_error(not_loaded).

%% is (seatuya_class(3))
-spec tuya_is(reference(), iodata() | undefined) -> integer().
tuya_is(_O, _Stem) ->
    erlang:nif_error(not_loaded).

%% obj get num (seatuya_class(3))
-spec tuya_obj_get_num(reference(), iodata() | undefined) -> float().
tuya_obj_get_num(_O, _Role) ->
    erlang:nif_error(not_loaded).

%% obj get bool (seatuya_class(3))
-spec tuya_obj_get_bool(reference(), iodata() | undefined) -> integer().
tuya_obj_get_bool(_O, _Role) ->
    erlang:nif_error(not_loaded).

%% switchable on (seatuya_class(3))
-spec tuya_switchable_on(reference()) -> integer().
tuya_switchable_on(_O) ->
    erlang:nif_error(not_loaded).

%% switchable off (seatuya_class(3))
-spec tuya_switchable_off(reference()) -> integer().
tuya_switchable_off(_O) ->
    erlang:nif_error(not_loaded).

%% switchable toggle (seatuya_class(3))
-spec tuya_switchable_toggle(reference()) -> integer().
tuya_switchable_toggle(_O) ->
    erlang:nif_error(not_loaded).

%% switchable is on (seatuya_class(3))
-spec tuya_switchable_is_on(reference()) -> integer().
tuya_switchable_is_on(_O) ->
    erlang:nif_error(not_loaded).

%% dimmable set percent (seatuya_class(3))
-spec tuya_dimmable_set_percent(reference(), integer()) -> integer().
tuya_dimmable_set_percent(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% dimmable get percent (seatuya_class(3))
-spec tuya_dimmable_get_percent(reference()) -> integer().
tuya_dimmable_get_percent(_O) ->
    erlang:nif_error(not_loaded).

%% mode set (seatuya_class(3))
-spec tuya_mode_set(reference(), iodata() | undefined, iodata() | undefined) -> integer().
tuya_mode_set(_O, _Role, _Mode) ->
    erlang:nif_error(not_loaded).

%% climate set temp (seatuya_class(3))
-spec tuya_climate_set_temp(reference(), number()) -> integer().
tuya_climate_set_temp(_O, _Celsius) ->
    erlang:nif_error(not_loaded).

%% climate get temp (seatuya_class(3))
-spec tuya_climate_get_temp(reference()) -> float().
tuya_climate_get_temp(_O) ->
    erlang:nif_error(not_loaded).

%% climate set mode (seatuya_class(3))
-spec tuya_climate_set_mode(reference(), iodata() | undefined) -> integer().
tuya_climate_set_mode(_O, _Mode) ->
    erlang:nif_error(not_loaded).

%% climate set preset (seatuya_class(3))
-spec tuya_climate_set_preset(reference(), iodata() | undefined) -> integer().
tuya_climate_set_preset(_O, _Preset) ->
    erlang:nif_error(not_loaded).

%% bulb on (seatuya_class(3))
-spec tuya_bulb_on(reference()) -> integer().
tuya_bulb_on(_O) ->
    erlang:nif_error(not_loaded).

%% bulb off (seatuya_class(3))
-spec tuya_bulb_off(reference()) -> integer().
tuya_bulb_off(_O) ->
    erlang:nif_error(not_loaded).

%% bulb set brightness (seatuya_class(3))
-spec tuya_bulb_set_brightness(reference(), integer()) -> integer().
tuya_bulb_set_brightness(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% bulb set color temp (seatuya_class(3))
-spec tuya_bulb_set_color_temp(reference(), integer()) -> integer().
tuya_bulb_set_color_temp(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% outlet on (seatuya_class(3))
-spec tuya_outlet_on(reference()) -> integer().
tuya_outlet_on(_O) ->
    erlang:nif_error(not_loaded).

%% outlet off (seatuya_class(3))
-spec tuya_outlet_off(reference()) -> integer().
tuya_outlet_off(_O) ->
    erlang:nif_error(not_loaded).

%% outlet power w (seatuya_class(3))
-spec tuya_outlet_power_w(reference()) -> float().
tuya_outlet_power_w(_O) ->
    erlang:nif_error(not_loaded).

%% outlet energy kwh (seatuya_class(3))
-spec tuya_outlet_energy_kwh(reference()) -> float().
tuya_outlet_energy_kwh(_O) ->
    erlang:nif_error(not_loaded).

%% cover open (seatuya_class(3))
-spec tuya_cover_open(reference()) -> integer().
tuya_cover_open(_O) ->
    erlang:nif_error(not_loaded).

%% cover close (seatuya_class(3))
-spec tuya_cover_close(reference()) -> integer().
tuya_cover_close(_O) ->
    erlang:nif_error(not_loaded).

%% cover stop (seatuya_class(3))
-spec tuya_cover_stop(reference()) -> integer().
tuya_cover_stop(_O) ->
    erlang:nif_error(not_loaded).

%% cover set position (seatuya_class(3))
-spec tuya_cover_set_position(reference(), integer()) -> integer().
tuya_cover_set_position(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% cover get position (seatuya_class(3))
-spec tuya_cover_get_position(reference()) -> integer().
tuya_cover_get_position(_O) ->
    erlang:nif_error(not_loaded).

%% fan on (seatuya_class(3))
-spec tuya_fan_on(reference()) -> integer().
tuya_fan_on(_O) ->
    erlang:nif_error(not_loaded).

%% fan off (seatuya_class(3))
-spec tuya_fan_off(reference()) -> integer().
tuya_fan_off(_O) ->
    erlang:nif_error(not_loaded).

%% fan set speed (seatuya_class(3))
-spec tuya_fan_set_speed(reference(), integer()) -> integer().
tuya_fan_set_speed(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% fan set preset (seatuya_class(3))
-spec tuya_fan_set_preset(reference(), iodata() | undefined) -> integer().
tuya_fan_set_preset(_O, _Preset) ->
    erlang:nif_error(not_loaded).

%% humidifier on (seatuya_class(3))
-spec tuya_humidifier_on(reference()) -> integer().
tuya_humidifier_on(_O) ->
    erlang:nif_error(not_loaded).

%% humidifier off (seatuya_class(3))
-spec tuya_humidifier_off(reference()) -> integer().
tuya_humidifier_off(_O) ->
    erlang:nif_error(not_loaded).

%% humidifier set target (seatuya_class(3))
-spec tuya_humidifier_set_target(reference(), integer()) -> integer().
tuya_humidifier_set_target(_O, _Rh) ->
    erlang:nif_error(not_loaded).

%% humidifier set mode (seatuya_class(3))
-spec tuya_humidifier_set_mode(reference(), iodata() | undefined) -> integer().
tuya_humidifier_set_mode(_O, _Mode) ->
    erlang:nif_error(not_loaded).

%% vacuum start (seatuya_class(3))
-spec tuya_vacuum_start(reference()) -> integer().
tuya_vacuum_start(_O) ->
    erlang:nif_error(not_loaded).

%% vacuum stop (seatuya_class(3))
-spec tuya_vacuum_stop(reference()) -> integer().
tuya_vacuum_stop(_O) ->
    erlang:nif_error(not_loaded).

%% vacuum return to base (seatuya_class(3))
-spec tuya_vacuum_return_to_base(reference()) -> integer().
tuya_vacuum_return_to_base(_O) ->
    erlang:nif_error(not_loaded).

%% lock unlock (seatuya_class(3))
-spec tuya_lock_unlock(reference()) -> integer().
tuya_lock_unlock(_O) ->
    erlang:nif_error(not_loaded).

%% lock is locked (seatuya_class(3))
-spec tuya_lock_is_locked(reference()) -> integer().
tuya_lock_is_locked(_O) ->
    erlang:nif_error(not_loaded).

%% water heater on (seatuya_class(3))
-spec tuya_water_heater_on(reference()) -> integer().
tuya_water_heater_on(_O) ->
    erlang:nif_error(not_loaded).

%% water heater off (seatuya_class(3))
-spec tuya_water_heater_off(reference()) -> integer().
tuya_water_heater_off(_O) ->
    erlang:nif_error(not_loaded).

%% water heater set temp (seatuya_class(3))
-spec tuya_water_heater_set_temp(reference(), number()) -> integer().
tuya_water_heater_set_temp(_O, _Celsius) ->
    erlang:nif_error(not_loaded).

%% water heater get temp (seatuya_class(3))
-spec tuya_water_heater_get_temp(reference()) -> float().
tuya_water_heater_get_temp(_O) ->
    erlang:nif_error(not_loaded).

%% valve open (seatuya_class(3))
-spec tuya_valve_open(reference()) -> integer().
tuya_valve_open(_O) ->
    erlang:nif_error(not_loaded).

%% valve close (seatuya_class(3))
-spec tuya_valve_close(reference()) -> integer().
tuya_valve_close(_O) ->
    erlang:nif_error(not_loaded).

%% siren on (seatuya_class(3))
-spec tuya_siren_on(reference()) -> integer().
tuya_siren_on(_O) ->
    erlang:nif_error(not_loaded).

%% siren off (seatuya_class(3))
-spec tuya_siren_off(reference()) -> integer().
tuya_siren_off(_O) ->
    erlang:nif_error(not_loaded).

%% siren set volume (seatuya_class(3))
-spec tuya_siren_set_volume(reference(), integer()) -> integer().
tuya_siren_set_volume(_O, _Pct) ->
    erlang:nif_error(not_loaded).

%% siren set tone (seatuya_class(3))
-spec tuya_siren_set_tone(reference(), iodata() | undefined) -> integer().
tuya_siren_set_tone(_O, _Tone) ->
    erlang:nif_error(not_loaded).

%%% ---- The Tuya cloud ----

%% a client of the Tuya cloud's OpenAPI, a handle into *out
-spec tuya_cloud_new(iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), reference() | undefined}.
tuya_cloud_new(_Region, _Key, _Secret) ->
    erlang:nif_error(not_loaded).

%% free the handle
-spec tuya_cloud_free(reference()) -> ok.
tuya_cloud_free(_C) ->
    erlang:nif_error(not_loaded).

%% use the HTTPS transport of libseatuya_cloud
-spec tuya_cloud_use_https(reference()) -> integer().
tuya_cloud_use_https(_C) ->
    erlang:nif_error(not_loaded).

%% a signed call of the OpenAPI, the result as JSON into *out
-spec tuya_cloud_call(reference(), iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_cloud_call(_C, _Method, _Path, _Body) ->
    erlang:nif_error(not_loaded).

%% a fact of a device (local_key, name, ...) into *out
-spec tuya_cloud_device_info(reference(), iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_cloud_device_info(_C, _DeviceId, _Key) ->
    erlang:nif_error(not_loaded).

%% the devices of the account of a device: how many, or a negative code
-spec tuya_cloud_devices(reference(), iodata() | undefined) -> integer().
tuya_cloud_devices(_C, _DeviceId) ->
    erlang:nif_error(not_loaded).

%% a fact of the I-th device listed by tuya_cloud_devices into *out
-spec tuya_cloud_device_at(reference(), integer(), iodata() | undefined) -> {integer(), binary()}.
tuya_cloud_device_at(_C, _I, _Key) ->
    erlang:nif_error(not_loaded).

%% a device's thing model, as JSON text into *out
-spec tuya_cloud_thing_model(reference(), iodata() | undefined) -> {integer(), binary()}.
tuya_cloud_thing_model(_C, _DeviceId) ->
    erlang:nif_error(not_loaded).

%% a thing model to the text of a .device file into *out
-spec tuya_thing2dev(reference(), iodata() | undefined, iodata() | undefined, iodata() | undefined) -> {integer(), binary()}.
tuya_thing2dev(_C, _ModelJson, _ProductId, _ProductName) ->
    erlang:nif_error(not_loaded).

%% why the last call failed: the code, and the words into *out
-spec tuya_cloud_error(reference()) -> {integer(), binary()}.
tuya_cloud_error(_C) ->
    erlang:nif_error(not_loaded).

%% make the report of a device product, the text of its .device into *out
-spec tuya_report_make(reference(), iodata() | undefined) -> {integer(), binary()}.
tuya_report_make(_C, _DeviceId) ->
    erlang:nif_error(not_loaded).

%% write the report made where tuya_model_load finds it, the path into *out
-spec tuya_report_install(reference()) -> {integer(), binary()}.
tuya_report_install(_C) ->
    erlang:nif_error(not_loaded).

%% the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
-spec tuya_report_state(reference(), iodata() | undefined) -> integer().
tuya_report_state(_C, _ProductId) ->
    erlang:nif_error(not_loaded).

%% record the user's answer (1 yes, 0 no) for the report last made
-spec tuya_report_answer(reference(), integer()) -> integer().
tuya_report_answer(_C, _Yes) ->
    erlang:nif_error(not_loaded).

%% send the kept report of a product after a yes
-spec tuya_report_send(reference(), iodata() | undefined) -> integer().
tuya_report_send(_C, _ProductId) ->
    erlang:nif_error(not_loaded).

%% the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
-spec tuya_report_set_url(reference(), iodata() | undefined) -> integer().
tuya_report_set_url(_C, _Url) ->
    erlang:nif_error(not_loaded).

%% the address reports go to, into *out (empty when there is none)
-spec tuya_report_url(reference()) -> {integer(), binary()}.
tuya_report_url(_C) ->
    erlang:nif_error(not_loaded).

%%% ---- the constants ----

-spec tuya_ok() -> integer().
tuya_ok() -> 0.
-spec tuya_err_inval() -> integer().
tuya_err_inval() -> -1.
-spec tuya_err_nomem() -> integer().
tuya_err_nomem() -> -2.
-spec tuya_err_state() -> integer().
tuya_err_state() -> -3.
-spec tuya_err_resolve() -> integer().
tuya_err_resolve() -> -4.
-spec tuya_err_connect() -> integer().
tuya_err_connect() -> -5.
-spec tuya_err_timeout() -> integer().
tuya_err_timeout() -> -6.
-spec tuya_err_io() -> integer().
tuya_err_io() -> -7.
-spec tuya_err_protocol() -> integer().
tuya_err_protocol() -> -8.
-spec tuya_err_crypto() -> integer().
tuya_err_crypto() -> -9.
-spec tuya_err_session() -> integer().
tuya_err_session() -> -10.
-spec tuya_err_device() -> integer().
tuya_err_device() -> -11.
-spec tuya_err_nospace() -> integer().
tuya_err_nospace() -> -12.
-spec tuya_err_again() -> integer().
tuya_err_again() -> -13.
-spec tuya_err_absent() -> integer().
tuya_err_absent() -> -14.
-spec tuya_cmd_udp() -> integer().
tuya_cmd_udp() -> 0.
-spec tuya_cmd_ap_config() -> integer().
tuya_cmd_ap_config() -> 1.
-spec tuya_cmd_active() -> integer().
tuya_cmd_active() -> 2.
-spec tuya_cmd_bind() -> integer().
tuya_cmd_bind() -> 3.
-spec tuya_cmd_rename_gw() -> integer().
tuya_cmd_rename_gw() -> 4.
-spec tuya_cmd_rename_device() -> integer().
tuya_cmd_rename_device() -> 5.
-spec tuya_cmd_unbind() -> integer().
tuya_cmd_unbind() -> 6.
-spec tuya_cmd_control() -> integer().
tuya_cmd_control() -> 7.
-spec tuya_cmd_status() -> integer().
tuya_cmd_status() -> 8.
-spec tuya_cmd_heart_beat() -> integer().
tuya_cmd_heart_beat() -> 9.
-spec tuya_cmd_dp_query() -> integer().
tuya_cmd_dp_query() -> 10.
-spec tuya_cmd_query_wifi() -> integer().
tuya_cmd_query_wifi() -> 11.
-spec tuya_cmd_token_bind() -> integer().
tuya_cmd_token_bind() -> 12.
-spec tuya_cmd_control_new() -> integer().
tuya_cmd_control_new() -> 13.
-spec tuya_cmd_enable_wifi() -> integer().
tuya_cmd_enable_wifi() -> 14.
-spec tuya_cmd_dp_query_new() -> integer().
tuya_cmd_dp_query_new() -> 16.
-spec tuya_cmd_scene_execute() -> integer().
tuya_cmd_scene_execute() -> 17.
-spec tuya_cmd_updatedps() -> integer().
tuya_cmd_updatedps() -> 18.
-spec tuya_cmd_udp_new() -> integer().
tuya_cmd_udp_new() -> 19.
-spec tuya_cmd_ap_config_new() -> integer().
tuya_cmd_ap_config_new() -> 20.
-spec tuya_cmd_get_local_time() -> integer().
tuya_cmd_get_local_time() -> 28.
-spec tuya_cmd_weather_open() -> integer().
tuya_cmd_weather_open() -> 32.
-spec tuya_cmd_weather_data() -> integer().
tuya_cmd_weather_data() -> 33.
-spec tuya_cmd_state_upload_syn() -> integer().
tuya_cmd_state_upload_syn() -> 34.
-spec tuya_cmd_state_upload_syn_recv() -> integer().
tuya_cmd_state_upload_syn_recv() -> 35.
-spec tuya_cmd_heart_beat_stop() -> integer().
tuya_cmd_heart_beat_stop() -> 37.
-spec tuya_cmd_stream_trans() -> integer().
tuya_cmd_stream_trans() -> 38.
-spec tuya_cmd_get_wifi_status() -> integer().
tuya_cmd_get_wifi_status() -> 43.
-spec tuya_cmd_wifi_connect_test() -> integer().
tuya_cmd_wifi_connect_test() -> 44.
-spec tuya_cmd_get_mac() -> integer().
tuya_cmd_get_mac() -> 45.
-spec tuya_cmd_get_ir_status() -> integer().
tuya_cmd_get_ir_status() -> 46.
-spec tuya_cmd_ir_tx_rx_test() -> integer().
tuya_cmd_ir_tx_rx_test() -> 47.
-spec tuya_cmd_lan_gw_active() -> integer().
tuya_cmd_lan_gw_active() -> 240.
-spec tuya_cmd_lan_sub_dev_request() -> integer().
tuya_cmd_lan_sub_dev_request() -> 241.
-spec tuya_cmd_lan_delete_sub_dev() -> integer().
tuya_cmd_lan_delete_sub_dev() -> 242.
-spec tuya_cmd_lan_report_sub_dev() -> integer().
tuya_cmd_lan_report_sub_dev() -> 243.
-spec tuya_cmd_lan_scene() -> integer().
tuya_cmd_lan_scene() -> 244.
-spec tuya_cmd_lan_publish_cloud_config() -> integer().
tuya_cmd_lan_publish_cloud_config() -> 245.
-spec tuya_cmd_lan_publish_app_config() -> integer().
tuya_cmd_lan_publish_app_config() -> 246.
-spec tuya_cmd_lan_export_app_config() -> integer().
tuya_cmd_lan_export_app_config() -> 247.
-spec tuya_cmd_lan_publish_scene_panel() -> integer().
tuya_cmd_lan_publish_scene_panel() -> 248.
-spec tuya_cmd_lan_remove_gw() -> integer().
tuya_cmd_lan_remove_gw() -> 249.
-spec tuya_cmd_lan_check_gw_update() -> integer().
tuya_cmd_lan_check_gw_update() -> 250.
-spec tuya_cmd_lan_gw_update() -> integer().
tuya_cmd_lan_gw_update() -> 251.
-spec tuya_cmd_lan_set_gw_channel() -> integer().
tuya_cmd_lan_set_gw_channel() -> 252.
-spec tuya_proto_v31() -> integer().
tuya_proto_v31() -> 0.
-spec tuya_proto_v33() -> integer().
tuya_proto_v33() -> 1.
-spec tuya_proto_v34() -> integer().
tuya_proto_v34() -> 2.
-spec tuya_proto_v35() -> integer().
tuya_proto_v35() -> 3.
-spec tuya_session_invalid() -> integer().
tuya_session_invalid() -> 0.
-spec tuya_session_starting() -> integer().
tuya_session_starting() -> 1.
-spec tuya_session_finalizing() -> integer().
tuya_session_finalizing() -> 2.
-spec tuya_session_established() -> integer().
tuya_session_established() -> 3.
-spec tuya_sock_no_such_host() -> integer().
tuya_sock_no_such_host() -> 0.
-spec tuya_sock_no_sock_avail() -> integer().
tuya_sock_no_sock_avail() -> 1.
-spec tuya_sock_failed() -> integer().
tuya_sock_failed() -> 2.
-spec tuya_sock_disconnected() -> integer().
tuya_sock_disconnected() -> 3.
-spec tuya_sock_connecting() -> integer().
tuya_sock_connecting() -> 4.
-spec tuya_sock_connected() -> integer().
tuya_sock_connected() -> 5.
-spec tuya_sock_ready() -> integer().
tuya_sock_ready() -> 6.
-spec tuya_sock_receiving() -> integer().
tuya_sock_receiving() -> 7.
-spec tuya_default_port() -> integer().
tuya_default_port() -> 6668.
-spec tuya_default_retry_limit() -> integer().
tuya_default_retry_limit() -> 5.
-spec tuya_default_retry_delay_ms() -> integer().
tuya_default_retry_delay_ms() -> 100.
-spec tuya_default_timeout_ms() -> integer().
tuya_default_timeout_ms() -> 1000.
-spec tuya_val_none() -> integer().
tuya_val_none() -> 0.
-spec tuya_val_bool() -> integer().
tuya_val_bool() -> 1.
-spec tuya_val_int() -> integer().
tuya_val_int() -> 2.
-spec tuya_val_str() -> integer().
tuya_val_str() -> 3.
-spec tuya_val_json() -> integer().
tuya_val_json() -> 4.
-spec tuya_val_number() -> integer().
tuya_val_number() -> 5.
-spec tuya_max_frame() -> integer().
tuya_max_frame() -> 4096.
-spec tuya_report_unasked() -> integer().
tuya_report_unasked() -> 0.
-spec tuya_report_declined() -> integer().
tuya_report_declined() -> 1.
-spec tuya_report_accepted() -> integer().
tuya_report_accepted() -> 2.
-spec tuya_report_sent() -> integer().
tuya_report_sent() -> 3.
