# test_elixir.exs -- the Elixir binding (bindings/elixir) against
# tests/fakedev: the scenario every binding's test follows.  Run by
# tests/bindings.sh with the Erlang binding and this one compiled
# (warnings are errors), and SEATUYA_NIF, FAKEDEV and TMPDIR_BIND set.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
defmodule TestElixir do
  @key "0123456789abcdef"
  @dev "bfa1b2c3d4e5f60718293a"

  def check(name, got, want) do
    if got === want do
      IO.puts("PASS: #{name}")
    else
      IO.puts("FAIL: #{name}: got [#{inspect(got)}], want [#{inspect(want)}]")
      Process.put(:failed, Process.get(:failed) + 1)
    end
  end

  def tmp do
    case System.get_env("TMPDIR_BIND") do
      t when is_binary(t) and t != "" -> t
      _ -> "."
    end
  end

  defp text(true), do: "true"
  defp text(false), do: "false"
  defp text(v) when is_float(v), do: Float.to_string(v)
  defp text({:json, v}), do: v
  defp text(v), do: to_string(v)

  # data points as "1=false 2=-5 3=hello 4=2.5"
  def show({:ok, m}), do: show(m)
  def show(m), do: m |> Enum.sort() |> Enum.map_join(" ", fn {k, v} -> "#{k}=#{text(v)}" end)

  # a fakedev, started and ready
  def fake(v, log) do
    p =
      Port.open({:spawn_executable, System.fetch_env!("FAKEDEV")}, [
        {:args, ["-v", v, "-k", @key, "-i", @dev, "-l", log, "-t", "60",
                 "-s", ~s({"1":false,"2":-5,"3":"hello","4":2.5})]},
        {:line, 64}, :exit_status, :binary
      ])

    receive do
      {^p, {:data, {:eol, "ready"}}} -> p
    after
      10_000 -> raise "the fake never became ready"
    end
  end

  def stop(p) do
    {:os_pid, pid} = Port.info(p, :os_pid)
    System.cmd("kill", [to_string(pid)])

    receive do
      {^p, {:exit_status, _}} -> :ok
    after
      10_000 -> raise "the fake never stopped"
    end
  end

  def controls(log) do
    log
    |> File.read!()
    |> String.split("\n")
    |> Enum.flat_map(fn l ->
      case :binary.match(l, " CONTROL ") do
        {i, _} -> [l |> binary_part(i + 1, byte_size(l) - i - 1) |> String.trim()]
        :nomatch -> []
      end
    end)
    |> Enum.join("|")
  end

  # opening the device in V: its error, or :ok
  def open_reason(v) do
    case Seatuya.open(@dev, "127.0.0.1", @key, version: v, timeout_ms: 500) do
      {:ok, d} -> Seatuya.close(d)
      {:error, r} -> r
    end
  end

  # the trace messages that came, as "out frame,in frame"
  def seen(acc \\ []) do
    receive do
      {:seatuya_trace, _, dir, f} ->
        seen([(if dir == :sent, do: "out", else: "in") <> if(byte_size(f) > 20, do: " frame", else: "") | acc])
    after
      1000 -> acc |> Enum.reverse() |> Enum.join(",")
    end
  end

  def main do
    Process.put(:failed, 0)
    tmp = tmp()
    check("version", Seatuya.version(), "0.2.0")
    check("enum", "#{:seatuya_nif.tuya_err_timeout()}#{:seatuya_nif.tuya_proto_v35()}", "-63")
    check("errstr", Seatuya.format_error(:timeout), "timed out")
    check("a bad version", open_reason("9.9"), :inval)
    check("a bad version, raised",
          (try do
             Seatuya.open!(@dev, "127.0.0.1", @key, version: "9.9")
           rescue
             e in Seatuya.Error -> {e.reason, Exception.message(e)}
           end),
          {:inval, to_string(:seatuya_nif.tuya_errstr(:seatuya_nif.tuya_err_inval()))})

    for v <- ["3.3", "3.5"] do
      log = "#{tmp}/fake-elixir-#{v}.log"
      check("#{v} refused", open_reason(v), :connect)
      f = fake(v, log)
      d = Seatuya.open!(@dev, "127.0.0.1", @key, version: v)
      check("#{v} established", Seatuya.established?(d), true)
      check("#{v} device_id", Seatuya.device_id(d), @dev)
      check("#{v} protocol", Seatuya.protocol(d), v)
      check("#{v} refresh", show(Seatuya.refresh(d)), "1=false 2=-5 3=hello 4=2.5")
      check("#{v} get 3", Seatuya.get(d, 3), "hello")
      check("#{v} absent", Seatuya.fetch(d, 99), :error)
      Seatuya.set!(d, 1, true)
      check("#{v} write", Seatuya.write(d, %{3 => "world", 2 => 450}), :ok)
      check("#{v} after the writes", show(Seatuya.refresh!(d)), "1=true 2=450 3=world 4=2.5")
      :ok = Seatuya.trace(d, self())
      Seatuya.ping!(d)
      :ok = Seatuya.trace(d, nil)
      check("#{v} trace: the heartbeat out, its answer in", seen(), "out frame,in frame")
      {:ok, q} = Seatuya.frame_build(d, :seatuya_nif.tuya_cmd_dp_query())
      {:ok, _} = Seatuya.send_raw(d, q)
      {:ok, r} = Seatuya.recv_frame(d, 30)
      :ok = Seatuya.frame_decode(d, r)
      check("#{v} frames by hand", Seatuya.get(d, 3), "world")
      check("#{v} status_json", String.contains?(Seatuya.status_json(d), ~s("world")), true)
      # the last two writes the device is to receive
      Seatuya.set!(d, 1, false)
      Seatuya.set!(d, 2, 7)
      :ok = Seatuya.close(d)
      :ok = Seatuya.close(d)
      check("#{v} closed", Seatuya.ping(d), {:error, :state})
      stop(f)
      check("#{v} the device received", controls(log),
            ~s(CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7))
    end

    # one device, many tasks
    f = fake("3.5", "#{tmp}/fake-elixir-many.log")
    d = Seatuya.open!(@dev, "127.0.0.1", @key, version: "3.5")
    got = 1..8 |> Enum.map(fn _ -> Task.async(fn -> elem(Seatuya.refresh(d), 0) end) end) |> Task.await_many(30_000)
    check("many tasks, one device", got, List.duplicate(:ok, 8))
    Seatuya.close(d)
    stop(f)

    # the handshake a step at a time, through the raw layer
    f = fake("3.5", "#{tmp}/fake-elixir-hs.log")
    {rc, h} = :seatuya_nif.tuya_new("3.5")
    check("hs new", rc, 0)
    check("hs credentials", :seatuya_nif.tuya_set_credentials(h, @dev, @key), 0)
    check("hs connect_tcp", :seatuya_nif.tuya_connect_tcp(h, "127.0.0.1", 0), 0)
    check("hs session_begin", :seatuya_nif.tuya_session_begin(h), 0)
    {n, ans} = :seatuya_nif.tuya_recv_frame(h, 4096, 0)
    check("hs answer", n > 0, true)
    check("hs session_end", :seatuya_nif.tuya_session_end(h, ans), 0)
    check("hs established", :seatuya_nif.tuya_session(h), :seatuya_nif.tuya_session_established())
    :seatuya_nif.tuya_free(h)
    stop(f)

    # seatuya.conf
    conf = "#{tmp}/seatuya-elixir.conf"
    File.write!(conf, ~s([kitchen]\ndevice_id = "#{@dev}"\nlocal_key = "#{@key}"\nip = "127.0.0.1"\nversion = "3.3"\n))
    f = fake("3.3", "#{tmp}/fake-elixir-conf.log")
    d = Seatuya.from_config!("kitchen", path: conf)
    check("conf: from_config", Seatuya.refresh!(d)[3], "hello")
    Seatuya.close(d)
    stop(f)
    c = Seatuya.Config.load!(conf)
    check("conf: get", Seatuya.Config.get(c, "kitchen", "version"), "3.3")
    check("conf: absent key", Seatuya.Config.get(c, "kitchen", "nothing"), nil)
    Seatuya.Config.close(c)
    Seatuya.Config.close(c)
    check("conf: closed", Seatuya.Config.get(c, "kitchen", "version"), nil)
    check("conf: absent file", elem(Seatuya.Config.load("#{tmp}/absent.conf"), 0), :error)

    IO.puts("#{Process.get(:failed)} failed")
    System.halt(if Process.get(:failed) == 0, do: 0, else: 1)
  end
end

TestElixir.main()
