# Elixir binding for libseatuya

Elixir 1.14 or later, over the Erlang binding (`bindings/erlang`): Elixir
runs on the same VM, so the raw layer is that binding's generated NIF
and module, `:seatuya_nif`, used as it is.  `lib/seatuya.ex` and
`lib/seatuya/config.ex` are the idiomatic layer, by hand, over the
Erlang binding's own idiomatic module `:seatuya`: Elixir's `nil` where
C has NULL, keyword options, `!` functions that raise `Seatuya.Error`.

## Building

`mix.exs` takes the Erlang binding as a path dependency, built by
rebar3 (which also builds the NIF):

```sh
mix compile
```

or by hand, after the Erlang binding's own build:

```sh
elixirc -pa ../erlang/ebin -o ebin lib/seatuya.ex lib/seatuya/config.ex
```

The NIF is `$SEATUYA_NIF` if that is set, else `priv/seatuya_nif.so` of
the application `seatuya`.

## Usage

```elixir
{:ok, d} = Seatuya.open(device_id, "192.168.1.50", local_key, version: "3.5")
{:ok, dps} = Seatuya.refresh(d)          # %{1 => true, 2 => 450, 3 => "hello"}
:ok = Seatuya.set(d, 1, true)             # one data point
:ok = Seatuya.write(d, %{1 => true, 2 => 500})   # several, in one frame
:ok = Seatuya.trace(d, self())            # {:seatuya_trace, d, :sent | :received, frame}
:ok = Seatuya.close(d)

d = Seatuya.from_config!("sousvide")      # from seatuya.conf
Seatuya.get(d, 102)                       # one value, or nil
```

A failed call returns `{:error, reason}`, `reason` an atom for the
`TUYA_ERR_*` status (`:timeout`, `:connect`, `:state` ...), which
`Seatuya.format_error/1` says in words; `open!`, `refresh!`, `set!` and
the other `!` functions raise `Seatuya.Error` instead.  A value is a
boolean, an integer, a float, a string, or `{:json, text}` for an object
or array.  A device is the NIF's handle: `close/1` frees it, the garbage
collector one that was forgotten, and processes may share it, one call
at a time.  `Seatuya.Config` reads seatuya.conf, or a tinytuya.json with
`tinytuya: true`.  The constants are the raw layer's functions,
`:seatuya_nif.tuya_cmd_dp_query()`.

`example.exs` is a read-only session: it opens the device `[sousvide]`
of seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_elixir.exs`, run by `make check` when `elixirc` is
installed: the Erlang binding is built as for its own test, these
modules are compiled with `--warnings-as-errors`, and the binding is
driven against `tests/fakedev` in protocols 3.3 and 3.5 (the scenario
every binding's test follows), from eight tasks sharing one device,
through the raw layer's handshake, and with seatuya.conf.

Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
