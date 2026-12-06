defmodule Seatuya.Config do
  @moduledoc """
  seatuya.conf (seatuya.conf(5)), or a tinytuya.json:

      {:ok, c} = Seatuya.Config.load()          # the usual place
      Seatuya.Config.get(c, "sousvide", "ip")
      Seatuya.Config.close(c)
  """

  @type t :: reference()

  @doc "The file at `path` (nil: the usual place); option `:tinytuya` (false)."
  @spec load(String.t() | nil, keyword()) :: {:ok, t()} | {:error, term()}
  def load(path \\ nil, opts \\ []),
    do: :seatuya.config(if(path, do: path, else: :undefined), Map.new(opts))

  @spec load!(String.t() | nil, keyword()) :: t()
  def load!(path \\ nil, opts \\ []) do
    case load(path, opts) do
      {:ok, c} -> c
      {:error, r} -> raise Seatuya.Error, reason: r
    end
  end

  @doc "`key` in `[table]` (nil: tinytuya.json's top level), or nil."
  @spec get(t(), String.t() | nil, String.t()) :: String.t() | nil
  def get(c, table, key) do
    case :seatuya.config_get(c, if(table, do: table, else: :undefined), key) do
      :undefined -> nil
      v -> v
    end
  end

  @doc "Frees it; it may be called more than once."
  @spec close(t()) :: :ok
  def close(c), do: :seatuya.config_close(c)
end
