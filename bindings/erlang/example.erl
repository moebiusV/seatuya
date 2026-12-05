%% example.erl -- the Erlang binding, read-only: the device [sousvide] of
%% seatuya.conf, its data points, and nothing written.
%%
%%   erlc -I include -o ebin src/*.erl example.erl
%%   SEATUYA_NIF=priv/seatuya_nif.so erl -noshell -pa ebin -s example main
%%
%% Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
-module(example).
-export([main/0]).

main() ->
    io:format("seatuya ~s~n", [seatuya:version()]),
    case seatuya:from_config(<<"sousvide">>) of
        {ok, D} ->
            io:format("device ~s at ~s, protocol ~s~n",
                      [seatuya:device_id(D), seatuya:host(D), seatuya:protocol(D)]),
            case seatuya:refresh(D) of
                {ok, Dps} ->
                    [io:format("dp ~b = ~p~n", [K, V]) || {K, V} <- lists:sort(maps:to_list(Dps))],
                    seatuya:close(D),
                    halt(0);
                {error, R} ->
                    io:format(standard_error, "example: ~s~n", [seatuya:format_error(R)]),
                    halt(1)
            end;
        {error, R} ->
            io:format(standard_error, "example: ~s~n", [seatuya:format_error(R)]),
            halt(1)
    end.
