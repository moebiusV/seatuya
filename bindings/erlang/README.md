# Erlang binding for libseatuya

Erlang/OTP 24 or later (dirty schedulers, `enif_get_local_pid`), a C
compiler and libseatuya installed.  The Elixir binding
(`bindings/elixir`) runs on this one.

- `c_src/seatuya_nif.c`, `src/seatuya_nif.erl` and
  `include/seatuya.hrl`: the raw layer, generated from `api/seatuya.api`
  by `tools/genapi` (do not edit them; `make api` remakes them).  Every
  call of libseatuya is `seatuya_nif:NAME`, typed by a `-spec`, and
  every constant both a function, `seatuya_nif:tuya_err_timeout()`, and
  a macro, `?TUYA_ERR_TIMEOUT`.
- `src/seatuya.erl`: the idiomatic layer, by hand.

## How the NIF behaves

- A handle is a resource.  Its free call frees it, and any use after
  that raises `error:closed`; one its program forgot is freed by the
  garbage collector.
- Each handle has a mutex, held through every call on it, so processes
  may share a device; their calls take turns.
- Every call runs on a dirty I/O scheduler, because many of them wait on
  the network, and a NIF that blocks would stall the VM.
- A callback is a pid, sent `{tuya_trace_fn, Handle, Tx, Frame}` for
  every frame.
- Strings are binaries (`undefined` or `<<>>` passes NULL); out
  arguments come back after the result in a tuple; a buffer the call
  fills is given by its size and comes back as a binary.

## Building

With rebar3, which runs `c_src/nif.mk` first and puts the library in
`priv/`:

```sh
rebar3 compile
```

or by hand:

```sh
make -C c_src -f nif.mk
erlc -I include -o ebin src/*.erl
```

The NIF is `$SEATUYA_NIF` if that is set, else `priv/seatuya_nif.so`
of the application `seatuya`.

## Usage

```erlang
{ok, D} = seatuya:open(DeviceId, <<"192.168.1.50">>, LocalKey, #{version => <<"3.5">>}),
{ok, Dps} = seatuya:refresh(D),           % #{1 => true, 2 => 450, 3 => <<"hello">>}
ok = seatuya:set(D, 1, true),             % one data point
ok = seatuya:write(D, #{1 => true, 2 => 500}),   % several, in one frame
ok = seatuya:trace(D, self()),            % {seatuya_trace, D, sent | received, Frame}
ok = seatuya:close(D),
{ok, K} = seatuya:from_config(<<"sousvide">>).
```

A failed call returns `{error, Reason}`, `Reason` an atom for the
`TUYA_ERR_*` status (`timeout`, `connect`, `state` ...), and
`seatuya:format_error/1` says it in words.  A value is `true` or
`false`, an integer, a float, a binary, or `{json, Text}` for an object
or array.  The raw layer stays open: every `seatuya_nif` function takes
the same device.

`example.erl` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_erlang.erl`, run by `make check` when `erlc` is
installed: the NIF is compiled with `-Wall -Wextra -Werror` and the
modules with `-Werror +warn_missing_spec`.  The binding is driven against
`tests/fakedev` in protocols 3.3 and 3.5 (the scenario every binding's
test follows), from eight processes sharing one device, through the raw
layer's handshake, and with seatuya.conf.  Dialyzer finds nothing in
either module:

```sh
dialyzer --build_plt --apps erts kernel stdlib
dialyzer -I include --src src/seatuya.erl src/seatuya_nif.erl
```

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
