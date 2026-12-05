%% test_erlang.erl -- the Erlang binding (bindings/erlang) against
%% tests/fakedev: the scenario every binding's test follows.  Compiled
%% with the binding by tests/bindings.sh (warnings are errors) and run
%% with SEATUYA_NIF, FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026
%% David Walther.  ISC licence: see COPYING.
-module(test_erlang).
-export([main/0]).

-include("seatuya.hrl").

-define(KEY, <<"0123456789abcdef">>).
-define(DEV, <<"bfa1b2c3d4e5f60718293a">>).

check(Name, Got, Want) ->
    case Got =:= Want of
        true -> io:format("PASS: ~s~n", [Name]);
        false ->
            io:format("FAIL: ~s: got [~p], want [~p]~n", [Name, Got, Want]),
            put(failed, get(failed) + 1)
    end.

tmp() ->
    case os:getenv("TMPDIR_BIND") of
        T when is_list(T), T =/= "" -> T;
        _ -> "."
    end.

text(true) -> "true";
text(false) -> "false";
text(V) when is_integer(V) -> integer_to_list(V);
text(V) when is_float(V) -> float_to_list(V, [short]);
text(V) when is_binary(V) -> binary_to_list(V);
text({json, V}) -> binary_to_list(V).

%% data points as "1=false 2=-5 3=hello 4=2.5"
show({ok, M}) -> show(M);
show(M) -> lists:join(" ", [integer_to_list(K) ++ "=" ++ text(V) || {K, V} <- lists:sort(maps:to_list(M))]).

str(L) -> lists:flatten(L).

%% a fakedev, started and ready
fake(V, Log) ->
    P = open_port({spawn_executable, os:getenv("FAKEDEV")},
                  [{args, ["-v", V, "-k", ?KEY, "-i", ?DEV, "-l", Log, "-t", "60",
                           "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}"]},
                   {line, 64}, exit_status, binary]),
    receive {P, {data, {eol, <<"ready">>}}} -> P
    after 10000 -> error(fake_not_ready)
    end.

stop(P) ->
    {os_pid, Pid} = erlang:port_info(P, os_pid),
    os:cmd("kill " ++ integer_to_list(Pid)),
    receive {P, {exit_status, _}} -> ok after 10000 -> error(fake_not_stopped) end.

controls(Log) ->
    {ok, B} = file:read_file(Log),
    string:join([string:trim(lists:nthtail(I, L))
                 || L <- string:split(binary_to_list(B), "\n", all),
                    (I = string:str(L, " CONTROL ")) > 0], "|").

%% opening DEV in V: its error, or ok
open_reason(V) ->
    case seatuya:open(?DEV, <<"127.0.0.1">>, ?KEY, #{version => V, timeout_ms => 500}) of
        {ok, D} -> seatuya:close(D), ok;
        {error, R} -> R
    end.

%% the trace messages that came, as "out frame,in frame"
seen(Acc) ->
    receive
        {seatuya_trace, _, Dir, F} ->
            seen([atom_to_list(Dir) ++ if byte_size(F) > 20 -> " frame"; true -> "" end | Acc])
    after 1000 -> string:join([case X of "sent" ++ R -> "out" ++ R; "received" ++ R -> "in" ++ R end
                               || X <- lists:reverse(Acc)], ",")
    end.

main() ->
    put(failed, 0),
    Tmp = tmp(),
    check("version", seatuya:version(), <<"0.2.0">>),
    check("enum", integer_to_list(?TUYA_ERR_TIMEOUT) ++ integer_to_list(?TUYA_PROTO_V35), "-63"),
    check("errstr", seatuya_nif:tuya_errstr(seatuya_nif:tuya_err_timeout()), <<"timed out">>),
    check("format_error", seatuya:format_error(timeout), "timed out"),
    check("a bad version", open_reason(<<"9.9">>), inval),

    lists:foreach(fun(V) ->
        Log = Tmp ++ "/fake-erlang-" ++ V ++ ".log",
        Vb = list_to_binary(V),
        check(V ++ " refused", open_reason(Vb), connect),
        F = fake(V, Log),
        {ok, D} = seatuya:open(?DEV, <<"127.0.0.1">>, ?KEY, #{version => Vb}),
        check(V ++ " established", seatuya:is_established(D), true),
        check(V ++ " device_id", seatuya:device_id(D), ?DEV),
        check(V ++ " protocol", seatuya:protocol(D), Vb),
        check(V ++ " refresh", str(show(seatuya:refresh(D))), "1=false 2=-5 3=hello 4=2.5"),
        check(V ++ " get 3", seatuya:get(D, 3), {ok, <<"hello">>}),
        check(V ++ " absent", seatuya:get(D, 99), error),
        ok = seatuya:set(D, 1, true),
        check(V ++ " write", seatuya:write(D, #{3 => <<"world">>, 2 => 450}), ok),
        check(V ++ " after the writes", str(show(seatuya:refresh(D))), "1=true 2=450 3=world 4=2.5"),
        ok = seatuya:trace(D, self()),
        ok = seatuya:ping(D),
        ok = seatuya:trace(D, undefined),
        check(V ++ " trace: the heartbeat out, its answer in", seen([]), "out frame,in frame"),
        {ok, Q} = seatuya:frame_build(D, ?TUYA_CMD_DP_QUERY),
        {ok, _} = seatuya:send_raw(D, Q),
        {ok, R} = seatuya:recv_frame(D, 30),
        ok = seatuya:frame_decode(D, R),
        check(V ++ " frames by hand", seatuya:get(D, 3), {ok, <<"world">>}),
        check(V ++ " status_json", binary:match(seatuya:status_json(D), <<"\"world\"">>) =/= nomatch, true),
        %% the last two writes the device is to receive
        ok = seatuya:set(D, 1, false),
        ok = seatuya:set(D, 2, 7),
        ok = seatuya:close(D),
        ok = seatuya:close(D),
        check(V ++ " closed", seatuya:ping(D), {error, state}),
        check(V ++ " closed, raw", try seatuya_nif:tuya_ping(D) catch error:closed -> closed end, closed),
        stop(F),
        check(V ++ " the device received", controls(Log),
              "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7")
    end, ["3.3", "3.5"]),

    %% one device, many processes: the handle's mutex keeps their calls apart
    F2 = fake("3.5", Tmp ++ "/fake-erlang-many.log"),
    {ok, D2} = seatuya:open(?DEV, <<"127.0.0.1">>, ?KEY, #{version => <<"3.5">>}),
    Me = self(),
    [spawn(fun() -> Me ! {done, seatuya:refresh(D2)} end) || _ <- lists:seq(1, 8)],
    Got = [receive {done, X} -> element(1, X) after 30000 -> timeout end || _ <- lists:seq(1, 8)],
    check("many processes, one device", Got, lists:duplicate(8, ok)),
    seatuya:close(D2),
    stop(F2),

    %% the handshake a step at a time, through the raw layer
    F3 = fake("3.5", Tmp ++ "/fake-erlang-hs.log"),
    {Rc, H} = seatuya_nif:tuya_new(<<"3.5">>),
    check("hs new", Rc, 0),
    check("hs credentials", seatuya_nif:tuya_set_credentials(H, ?DEV, ?KEY), 0),
    check("hs connect_tcp", seatuya_nif:tuya_connect_tcp(H, <<"127.0.0.1">>, 0), 0),
    check("hs session_begin", seatuya_nif:tuya_session_begin(H), 0),
    {N, Ans} = seatuya_nif:tuya_recv_frame(H, 4096, 0),
    check("hs answer", N > 0, true),
    check("hs session_end", seatuya_nif:tuya_session_end(H, Ans), 0),
    check("hs established", seatuya_nif:tuya_session(H), ?TUYA_SESSION_ESTABLISHED),
    check("hs free", seatuya_nif:tuya_free(H), ok),
    stop(F3),

    %% a handle forgotten is freed by the garbage collector
    spawn(fun() -> {0, _} = seatuya_nif:tuya_new(<<"3.3">>) end),

    %% seatuya.conf
    Conf = Tmp ++ "/seatuya-erlang.conf",
    ok = file:write_file(Conf, ["[kitchen]\ndevice_id = \"", ?DEV, "\"\nlocal_key = \"", ?KEY,
                                "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n"]),
    F4 = fake("3.3", Tmp ++ "/fake-erlang-conf.log"),
    {ok, D4} = seatuya:from_config(<<"kitchen">>, list_to_binary(Conf)),
    {ok, M4} = seatuya:refresh(D4),
    check("conf: from_config", maps:get(3, M4), <<"hello">>),
    seatuya:close(D4),
    stop(F4),
    {ok, C} = seatuya:config(list_to_binary(Conf)),
    check("conf: get", seatuya:config_get(C, <<"kitchen">>, <<"version">>), <<"3.3">>),
    check("conf: absent key", seatuya:config_get(C, <<"kitchen">>, <<"nothing">>), undefined),
    seatuya:config_close(C),
    seatuya:config_close(C),
    check("conf: closed", seatuya:config_get(C, <<"kitchen">>, <<"version">>), undefined),
    check("conf: absent file",
          element(1, seatuya:config(list_to_binary(Tmp ++ "/absent.conf"))), error),

    io:format("~b failed~n", [get(failed)]),
    halt(case get(failed) of 0 -> 0; _ -> 1 end).
