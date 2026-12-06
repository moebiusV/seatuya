%% seatuya.erl -- the idiomatic layer of seatuya's Erlang binding, over the
%% generated raw layer seatuya_nif:
%%
%%   {ok, D} = seatuya:open(DeviceId, <<"192.168.1.50">>, LocalKey, #{version => <<"3.5">>}),
%%   {ok, #{1 := On}} = seatuya:refresh(D),      % #{1 => true, 2 => 450, ...}
%%   ok = seatuya:set(D, 1, true),                % one data point
%%   ok = seatuya:write(D, #{1 => true, 2 => 500}),   % several, in one frame
%%   ok = seatuya:close(D),
%%   {ok, K} = seatuya:from_config(<<"sousvide">>).   % from seatuya.conf
%%
%% A failed call returns {error, Reason}, Reason an atom for the
%% TUYA_ERR_* status (timeout, connect, state ...); format_error/1 says it
%% in words.  A value is true or false, an integer, a float, a binary, or
%% {json, Text} for an object or array.  A device is the raw handle
%% itself: close/1 frees it, and the garbage collector one that was
%% forgotten; processes may share it, one call at a time.  The trace is
%% a message to a process, {seatuya_trace, Device, sent | received,
%% Frame}.  The raw layer stays open: any seatuya_nif function takes a
%% device.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
-module(seatuya).

-include("seatuya.hrl").

-export([version/0, format_error/1, reason/1, code/1]).
-export([open/3, open/4, from_config/1, from_config/2, close/1]).
-export([device_id/1, host/1, protocol/1, session/1, is_connected/1, is_established/1,
         reconnect/1, disconnect/1]).
-export([refresh/1, dps/1, get/2, set/3, write/2, ping/1, status_json/1]).
-export([frame_build/2, frame_build/3, frame_decode/2, send_raw/2, recv_frame/1,
         recv_frame/2, trace/2]).
-export([config/0, config/1, config/2, config_get/3, config_close/1]).

-type device() :: reference().
-type config() :: reference().
-type value() :: boolean() | integer() | float() | binary() | {json, binary()}.
-type reason() :: inval | nomem | state | resolve | connect | timeout | io | protocol
                | crypto | session | device | nospace | again | {unknown, integer()}.
-export_type([device/0, config/0, value/0, reason/0]).

%% the library's version, <<"0.2.0">>
-spec version() -> binary().
version() -> seatuya_nif:tuya_version().

%% a TUYA_ERR_* status as its reason
-spec reason(integer()) -> reason().
reason(?TUYA_ERR_INVAL) -> inval;
reason(?TUYA_ERR_NOMEM) -> nomem;
reason(?TUYA_ERR_STATE) -> state;
reason(?TUYA_ERR_RESOLVE) -> resolve;
reason(?TUYA_ERR_CONNECT) -> connect;
reason(?TUYA_ERR_TIMEOUT) -> timeout;
reason(?TUYA_ERR_IO) -> io;
reason(?TUYA_ERR_PROTOCOL) -> protocol;
reason(?TUYA_ERR_CRYPTO) -> crypto;
reason(?TUYA_ERR_SESSION) -> session;
reason(?TUYA_ERR_DEVICE) -> device;
reason(?TUYA_ERR_NOSPACE) -> nospace;
reason(?TUYA_ERR_AGAIN) -> again;
reason(N) -> {unknown, N}.

%% a reason as its TUYA_ERR_* status
-spec code(reason()) -> integer().
code({unknown, N}) -> N;
code(R) ->
    hd([N || N <- lists:seq(-1, -13, -1), reason(N) =:= R] ++ [?TUYA_ERR_INVAL]).

%% a reason in words, "timed out"
-spec format_error(term()) -> string().
format_error({config, Text}) -> unicode:characters_to_list(Text);
format_error(R) -> unicode:characters_to_list(seatuya_nif:tuya_errstr(code(R))).

%% ok, or {error, Reason}, from a status
check(Rc) when Rc >= 0 -> ok;
check(Rc) -> {error, reason(Rc)}.

%% F() on an open device; {error, state} once it is closed
with(F) ->
    try F() catch error:closed -> {error, state} end.

%% a device, connected to HOST in the protocol given, with OPTS:
%% version (<<"3.3">>), port (0: the protocol's), timeout_ms, connect (true)
-spec open(binary(), binary(), binary()) -> {ok, device()} | {error, reason()}.
open(DeviceId, Host, LocalKey) -> open(DeviceId, Host, LocalKey, #{}).

-spec open(binary(), binary(), binary(), map()) -> {ok, device()} | {error, reason()}.
open(DeviceId, Host, LocalKey, Opts) ->
    case seatuya_nif:tuya_new(maps:get(version, Opts, <<"3.3">>)) of
        {Rc, _} when Rc < 0 -> {error, reason(Rc)};
        {_, D} ->
            Steps = [fun() -> seatuya_nif:tuya_set_credentials(D, DeviceId, LocalKey) end,
                     fun() -> case maps:find(timeout_ms, Opts) of
                                  {ok, Ms} -> seatuya_nif:tuya_set_timeout(D, Ms);
                                  error -> 0
                              end end,
                     fun() -> case maps:get(connect, Opts, true) of
                                  true -> seatuya_nif:tuya_connect(D, Host, maps:get(port, Opts, 0));
                                  false -> 0
                              end end],
            case lists:foldl(fun(S, ok) -> check(S()); (_, E) -> E end, ok, Steps) of
                ok -> {ok, D};
                E -> close(D), E
            end
    end.

%% the device [NAME] of seatuya.conf at PATH (undefined: the usual place)
-spec from_config(binary()) -> {ok, device()} | {error, term()}.
from_config(Name) -> from_config(Name, undefined).

-spec from_config(binary(), binary() | undefined) -> {ok, device()} | {error, term()}.
from_config(Name, Path) ->
    case config(Path) of
        {ok, C} ->
            [Id, Ip, Key, Ver] = [config_get(C, Name, K) || K <- [<<"device_id">>, <<"ip">>,
                                                                  <<"local_key">>, <<"version">>]],
            config_close(C),
            if Id =:= undefined; Ip =:= undefined; Key =:= undefined -> {error, inval};
               true -> open(Id, Ip, Key, #{version => case Ver of undefined -> <<"3.3">>; _ -> Ver end})
            end;
        E -> E
    end.

%% frees the device; it may be called more than once
-spec close(device()) -> ok.
close(D) -> seatuya_nif:tuya_free(D).

-spec device_id(device()) -> binary() | {error, state}.
device_id(D) -> with(fun() -> element(2, seatuya_nif:tuya_device_id(D)) end).
-spec host(device()) -> binary() | {error, state}.
host(D) -> with(fun() -> element(2, seatuya_nif:tuya_host(D)) end).
%% the protocol's name, <<"3.5">>
-spec protocol(device()) -> binary() | {error, state}.
protocol(D) -> with(fun() -> element(2, seatuya_nif:tuya_protocol_name(seatuya_nif:tuya_protocol(D))) end).
%% the session's state, a TUYA_SESSION_* value
-spec session(device()) -> integer() | {error, state}.
session(D) -> with(fun() -> seatuya_nif:tuya_session(D) end).
-spec is_connected(device()) -> boolean() | {error, state}.
is_connected(D) -> with(fun() -> seatuya_nif:tuya_fd(D) >= 0 end).
-spec is_established(device()) -> boolean().
is_established(D) -> session(D) =:= ?TUYA_SESSION_ESTABLISHED.
-spec reconnect(device()) -> ok | {error, reason()}.
reconnect(D) -> with(fun() -> check(seatuya_nif:tuya_reconnect(D)) end).
-spec disconnect(device()) -> ok | {error, state}.
disconnect(D) -> with(fun() -> seatuya_nif:tuya_disconnect(D) end).

%% the value at position I, or none
value_at(D, I) ->
    S = fun() -> element(2, seatuya_nif:tuya_dp_str_at(D, I)) end,
    case seatuya_nif:tuya_dp_type_at(D, I) of
        ?TUYA_VAL_BOOL -> seatuya_nif:tuya_dp_int_at(D, I) =/= 0;
        ?TUYA_VAL_INT -> seatuya_nif:tuya_dp_int_at(D, I);
        ?TUYA_VAL_NUMBER -> number(S());
        ?TUYA_VAL_STR -> S();
        ?TUYA_VAL_JSON -> {json, S()};
        _ -> none
    end.

number(B) ->
    try binary_to_float(B)
    catch error:badarg ->
        try float(binary_to_integer(B)) catch error:badarg -> {json, B} end
    end.

%% the data points the last exchange left, by number
-spec dps(device()) -> #{integer() => value()} | {error, state}.
dps(D) ->
    with(fun() ->
        maps:from_list([{seatuya_nif:tuya_dp_id_at(D, I), V}
                        || I <- lists:seq(0, seatuya_nif:tuya_dp_count(D) - 1),
                           (V = value_at(D, I)) =/= none])
    end).

%% asks the device for its data points
-spec refresh(device()) -> {ok, #{integer() => value()}} | {error, reason()}.
refresh(D) ->
    with(fun() ->
        case check(seatuya_nif:tuya_refresh(D)) of
            ok -> {ok, dps(D)};
            E -> E
        end
    end).

%% one data point's value: {ok, Value}, or error when the device has none
-spec get(device(), integer()) -> {ok, value()} | error.
get(D, Dp) ->
    with(fun() ->
        case seatuya_nif:tuya_dp_index(D, Dp) of
            I when I < 0 -> error;
            I -> case value_at(D, I) of none -> error; V -> {ok, V} end
        end
    end).

%% writes one data point
-spec set(device(), integer(), value()) -> ok | {error, reason()}.
set(D, Dp, V) -> write(D, #{Dp => V}).

%% writes data points in one frame, in the order of their numbers
-spec write(device(), #{integer() => value()}) -> ok | {error, reason()}.
write(D, Values) ->
    with(fun() ->
        case check(seatuya_nif:tuya_write_begin(D)) of
            ok ->
                case lists:foldl(fun({Dp, V}, ok) -> check(put(D, Dp, V)); (_, E) -> E end,
                                 ok, lists:sort(maps:to_list(Values))) of
                    ok -> check(seatuya_nif:tuya_write_commit(D));
                    E -> seatuya_nif:tuya_write_abort(D), E
                end;
            E -> E
        end
    end).

put(D, Dp, V) when is_boolean(V) -> seatuya_nif:tuya_write_bool(D, Dp, if V -> 1; true -> 0 end);
put(D, Dp, V) when is_integer(V) -> seatuya_nif:tuya_write_int(D, Dp, V);
put(D, Dp, V) when is_float(V) -> seatuya_nif:tuya_write_number(D, Dp, number_text(V));
put(D, Dp, V) when is_binary(V) -> seatuya_nif:tuya_write_str(D, Dp, V);
put(D, Dp, {json, V}) when is_binary(V) -> seatuya_nif:tuya_write_str(D, Dp, V);
put(_, _, _) -> ?TUYA_ERR_INVAL.

%% a float as a JSON number: the shortest text that reads back the same,
%% with a point whatever the locale (OTP 25 and later; older: 17 digits)
number_text(V) ->
    try float_to_binary(V, [short])
    catch error:badarg -> float_to_binary(V, [{scientific, 16}])
    end.

%% sends a heartbeat and waits for its answer
-spec ping(device()) -> ok | {error, reason()}.
ping(D) -> with(fun() -> check(seatuya_nif:tuya_ping(D)) end).

%% the last answer as the device sent it, or undefined
-spec status_json(device()) -> binary() | undefined | {error, state}.
status_json(D) -> with(fun() ->
                        case seatuya_nif:tuya_status_json(D) of
                            {?TUYA_OK, S} -> S;
                            _ -> undefined
                        end
                end).

%%% frames and bytes (the lower layers)

%% an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD
%% (undefined: the command's own)
-spec frame_build(device(), integer()) -> {ok, binary()} | {error, reason()}.
frame_build(D, Cmd) -> frame_build(D, Cmd, undefined).
-spec frame_build(device(), integer(), iodata() | undefined) -> {ok, binary()} | {error, reason()}.
frame_build(D, Cmd, Payload) ->
    with(fun() ->
        case seatuya_nif:tuya_frame_build(D, Cmd, Payload, ?TUYA_MAX_FRAME) of
            {N, F} when N >= 0 -> {ok, F};
            {N, _} -> {error, reason(N)}
        end
    end).

%% decrypts a received frame and keeps its data points
-spec frame_decode(device(), iodata()) -> ok | {error, reason()}.
frame_decode(D, Frame) -> with(fun() -> check(seatuya_nif:tuya_frame_decode(D, Frame)) end).

%% sends bytes as they are: {ok, HowMany}
-spec send_raw(device(), iodata()) -> {ok, non_neg_integer()} | {error, reason()}.
send_raw(D, Bytes) ->
    with(fun() ->
        case seatuya_nif:tuya_send(D, Bytes) of
            N when N >= 0 -> {ok, N};
            N -> {error, reason(N)}
        end
    end).

%% receives one whole frame, of MINSIZE bytes at least
-spec recv_frame(device()) -> {ok, binary()} | {error, reason()}.
recv_frame(D) -> recv_frame(D, 0).
-spec recv_frame(device(), non_neg_integer()) -> {ok, binary()} | {error, reason()}.
recv_frame(D, MinSize) ->
    with(fun() ->
        case seatuya_nif:tuya_recv_frame(D, ?TUYA_MAX_FRAME, MinSize) of
            {N, F} when N >= 0 -> {ok, F};
            {N, _} -> {error, reason(N)}
        end
    end).

%% {seatuya_trace, D, sent | received, Frame} to PID for every frame;
%% undefined stops it
-spec trace(device(), pid() | undefined) -> ok | {error, state}.
trace(D, undefined) -> with(fun() -> seatuya_nif:tuya_set_trace(D, undefined) end);
trace(D, Pid) when is_pid(Pid) ->
    with(fun() -> seatuya_nif:tuya_set_trace(D, spawn(fun() -> relay(Pid) end)) end).

%% the raw layer's messages, {tuya_trace_fn, D, Tx, Frame}, handed on in
%% this layer's words; the relay ends with the process it serves
relay(Pid) ->
    Ref = monitor(process, Pid),
    relay(Pid, Ref).

relay(Pid, Ref) ->
    receive
        {tuya_trace_fn, D, Tx, Frame} ->
            Pid ! {seatuya_trace, D, if Tx =/= 0 -> sent; true -> received end, Frame},
            relay(Pid, Ref);
        {'DOWN', Ref, process, Pid, _} -> ok
    end.

%%% seatuya.conf (seatuya.conf(5)), or a tinytuya.json

%% the file at PATH (undefined: the usual place); OPTS: tinytuya (false)
-spec config() -> {ok, config()} | {error, term()}.
config() -> config(undefined).
-spec config(iodata() | undefined) -> {ok, config()} | {error, term()}.
config(Path) -> config(Path, #{}).
-spec config(iodata() | undefined, map()) -> {ok, config()} | {error, term()}.
config(Path, Opts) ->
    {_, C} = case maps:get(tinytuya, Opts, false) of
                 true -> seatuya_nif:tuya_conf_load_tinytuya(Path);
                 false -> seatuya_nif:tuya_conf_load(Path)
             end,
    case C of
        undefined -> {error, nomem};
        _ ->
            case seatuya_nif:tuya_conf_error(C) of
                {Rc, E} when Rc =/= ?TUYA_OK; E =/= <<>> -> config_close(C), {error, {config, E}};
                _ -> {ok, C}
            end
    end.

%% KEY in [TABLE] (undefined: tinytuya.json's top level), or undefined
-spec config_get(config(), iodata() | undefined, iodata()) -> binary() | undefined.
config_get(C, Table, Key) ->
    try
        case seatuya_nif:tuya_conf_get(C, Table, Key) of
            {?TUYA_OK, V} -> V;
            _ -> undefined
        end
    catch error:closed -> undefined end.

%% frees it; it may be called more than once
-spec config_close(config()) -> ok.
config_close(C) -> seatuya_nif:tuya_conf_free(C).
