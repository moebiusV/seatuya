defmodule Seatuya do
  @moduledoc """
  Local control of Tuya devices: libseatuya, through the Erlang binding's
  NIF (`:seatuya_nif`, generated) and its idiomatic module (`:seatuya`).

      {:ok, d} = Seatuya.open(device_id, "192.168.1.50", local_key, version: "3.5")
      {:ok, dps} = Seatuya.refresh(d)          # %{1 => true, 2 => 450, 3 => "hello"}
      :ok = Seatuya.set(d, 1, true)             # one data point
      :ok = Seatuya.write(d, %{1 => true, 2 => 500})   # several, in one frame
      :ok = Seatuya.close(d)
      d = Seatuya.from_config!("sousvide")      # from seatuya.conf

  A failed call returns `{:error, reason}`, `reason` an atom for the
  `TUYA_ERR_*` status (`:timeout`, `:connect`, `:state` ...); each such
  function has a `!` form that raises `Seatuya.Error` instead.  A value is
  a boolean, an integer, a float, a string, or `{:json, text}` for an
  object or array.  A device is the NIF's handle: `close/1` frees it, the
  garbage collector one that was forgotten, and processes may share it,
  one call at a time.  The trace is a message,
  `{:seatuya_trace, device, :sent | :received, frame}`.  The lower layers
  stay open: every `:seatuya_nif` function takes the same device, and
  `:seatuya_nif.tuya_err_timeout()` and its like are the constants.
  """

  defmodule Error do
    @moduledoc "A failed call: `reason` is the `TUYA_ERR_*` status as an atom."
    defexception [:reason]

    @impl true
    def message(%{reason: r}), do: to_string(:seatuya.format_error(r))
  end

  @type device :: reference()
  @type value :: boolean() | integer() | float() | String.t() | {:json, String.t()}
  @type reason :: atom() | {atom(), term()}

  # nil for C's NULL going in, and undefined coming back as nil
  defp un(nil), do: :undefined
  defp un(x), do: x
  defp nil_of(:undefined), do: nil
  defp nil_of(x), do: x

  defp bang(:ok), do: :ok
  defp bang({:ok, x}), do: x
  defp bang({:error, r}), do: raise(Error, reason: r)

  @doc "The library's version, \"0.2.0\"."
  @spec version() :: String.t()
  def version, do: :seatuya.version()

  @doc "A reason in words: \"timed out\"."
  @spec format_error(reason()) :: String.t()
  def format_error(r), do: to_string(:seatuya.format_error(r))

  @doc """
  A device, connected to `host`.  Options: `:version` ("3.3"), `:port`
  (0, the protocol's), `:timeout_ms`, `:connect` (true).
  """
  @spec open(String.t(), String.t(), String.t(), keyword()) :: {:ok, device()} | {:error, reason()}
  def open(device_id, host, local_key, opts \\ []),
    do: :seatuya.open(device_id, host, local_key, Map.new(opts))

  @spec open!(String.t(), String.t(), String.t(), keyword()) :: device()
  def open!(device_id, host, local_key, opts \\ []),
    do: bang(open(device_id, host, local_key, opts))

  @doc "The device `[name]` of seatuya.conf; option `:path` (nil: the usual place)."
  @spec from_config(String.t(), keyword()) :: {:ok, device()} | {:error, term()}
  def from_config(name, opts \\ []), do: :seatuya.from_config(name, un(opts[:path]))

  @spec from_config!(String.t(), keyword()) :: device()
  def from_config!(name, opts \\ []), do: bang(from_config(name, opts))

  @doc "Frees the device; it may be called more than once."
  @spec close(device()) :: :ok
  def close(d), do: :seatuya.close(d)

  @spec device_id(device()) :: String.t() | {:error, :state}
  def device_id(d), do: :seatuya.device_id(d)
  @spec host(device()) :: String.t() | {:error, :state}
  def host(d), do: :seatuya.host(d)
  @doc "The protocol's name, \"3.5\"."
  @spec protocol(device()) :: String.t() | {:error, :state}
  def protocol(d), do: :seatuya.protocol(d)
  @doc "The session's state, a `TUYA_SESSION_*` value."
  @spec session(device()) :: integer() | {:error, :state}
  def session(d), do: :seatuya.session(d)
  @spec connected?(device()) :: boolean()
  def connected?(d), do: :seatuya.is_connected(d) == true
  @spec established?(device()) :: boolean()
  def established?(d), do: :seatuya.is_established(d)
  @spec reconnect(device()) :: :ok | {:error, reason()}
  def reconnect(d), do: :seatuya.reconnect(d)
  @spec disconnect(device()) :: :ok | {:error, :state}
  def disconnect(d), do: :seatuya.disconnect(d)

  @doc "The data points the last exchange left."
  @spec dps(device()) :: %{integer() => value()} | {:error, :state}
  def dps(d), do: :seatuya.dps(d)

  @doc "Asks the device for its data points."
  @spec refresh(device()) :: {:ok, %{integer() => value()}} | {:error, reason()}
  def refresh(d), do: :seatuya.refresh(d)
  @spec refresh!(device()) :: %{integer() => value()}
  def refresh!(d), do: bang(refresh(d))

  @doc "One data point's value, `{:ok, value}`, or `:error` when the device has none."
  @spec fetch(device(), integer()) :: {:ok, value()} | :error
  def fetch(d, dp), do: :seatuya.get(d, dp)

  @doc "One data point's value, or `default`."
  @spec get(device(), integer(), term()) :: value() | term()
  def get(d, dp, default \\ nil) do
    case fetch(d, dp) do
      {:ok, v} -> v
      _ -> default
    end
  end

  @doc "Writes one data point."
  @spec set(device(), integer(), value()) :: :ok | {:error, reason()}
  def set(d, dp, value), do: :seatuya.set(d, dp, value)
  @spec set!(device(), integer(), value()) :: :ok
  def set!(d, dp, value), do: bang(set(d, dp, value))

  @doc "Writes data points in one frame, in the order of their numbers."
  @spec write(device(), %{integer() => value()} | keyword()) :: :ok | {:error, reason()}
  def write(d, values), do: :seatuya.write(d, Map.new(values))
  @spec write!(device(), %{integer() => value()}) :: :ok
  def write!(d, values), do: bang(write(d, values))

  @doc "Sends a heartbeat and waits for its answer."
  @spec ping(device()) :: :ok | {:error, reason()}
  def ping(d), do: :seatuya.ping(d)
  @spec ping!(device()) :: :ok
  def ping!(d), do: bang(ping(d))

  @doc "The last answer as the device sent it, or nil."
  @spec status_json(device()) :: String.t() | nil | {:error, :state}
  def status_json(d), do: nil_of(:seatuya.status_json(d))

  @doc "An encrypted frame for `cmd` (a `TUYA_CMD_*` value), with `payload` (nil: the command's own)."
  @spec frame_build(device(), integer(), String.t() | nil) :: {:ok, binary()} | {:error, reason()}
  def frame_build(d, cmd, payload \\ nil), do: :seatuya.frame_build(d, cmd, un(payload))

  @doc "Decrypts a received frame and keeps its data points."
  @spec frame_decode(device(), binary()) :: :ok | {:error, reason()}
  def frame_decode(d, frame), do: :seatuya.frame_decode(d, frame)

  @doc "Sends bytes as they are: `{:ok, how_many}`."
  @spec send_raw(device(), binary()) :: {:ok, non_neg_integer()} | {:error, reason()}
  def send_raw(d, bytes), do: :seatuya.send_raw(d, bytes)

  @doc "Receives one whole frame, of `min_size` bytes at least."
  @spec recv_frame(device(), non_neg_integer()) :: {:ok, binary()} | {:error, reason()}
  def recv_frame(d, min_size \\ 0), do: :seatuya.recv_frame(d, min_size)

  @doc "`{:seatuya_trace, d, :sent | :received, frame}` to `pid` for every frame; nil stops it."
  @spec trace(device(), pid() | nil) :: :ok | {:error, :state}
  def trace(d, pid), do: :seatuya.trace(d, un(pid))
end
