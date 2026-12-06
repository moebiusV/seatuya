# example.exs -- the Elixir binding, read-only: the device [sousvide] of
# seatuya.conf, its data points, and nothing written.
#
#   mix run example.exs
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
IO.puts("seatuya #{Seatuya.version()}")

with {:ok, d} <- Seatuya.from_config("sousvide"),
     {:ok, dps} <- Seatuya.refresh(d) do
  IO.puts("device #{Seatuya.device_id(d)} at #{Seatuya.host(d)}, protocol #{Seatuya.protocol(d)}")
  for {dp, v} <- Enum.sort(dps), do: IO.puts("dp #{dp} = #{inspect(v)}")
  Seatuya.close(d)
else
  {:error, r} ->
    IO.puts(:stderr, "example: #{Seatuya.format_error(r)}")
    System.halt(1)
end
