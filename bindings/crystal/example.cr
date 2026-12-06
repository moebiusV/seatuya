# example.cr -- the Crystal binding, read-only: the device [sousvide] of
# seatuya.conf, its data points, and nothing written.
#
#   crystal run example.cr
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
require "./src/seatuya"

puts "seatuya #{Seatuya.version}"
begin
  Seatuya::Device.from_config("sousvide") do |d|
    puts "device #{d.device_id} at #{d.host}, protocol #{d.protocol}"
    d.refresh.each { |dp, v| puts "dp #{dp} = #{v.inspect}" }
  end
rescue e : Seatuya::Error | Seatuya::ConfigError
  STDERR.puts "example: #{e.message}"
  exit 1
end
