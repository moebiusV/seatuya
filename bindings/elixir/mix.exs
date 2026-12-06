# mix.exs -- the Elixir binding of libseatuya, over the Erlang binding
# (../erlang, built by rebar3).
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
defmodule Seatuya.MixProject do
  use Mix.Project

  def project do
    [
      app: :seatuya_ex,
      version: "0.2.0",
      elixir: "~> 1.14",
      description: "Local control of Tuya devices: libseatuya through a NIF",
      package: [licenses: ["ISC"]],
      deps: [{:seatuya, path: "../erlang", manager: :rebar3}]
    ]
  end

  def application, do: [extra_applications: []]
end
