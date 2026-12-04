#!/usr/bin/env ruby
# example.rb -- the Ruby binding, read-only: connect, read the data points,
# close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION, or
# TUYA_CONF_NAME for a device in seatuya.conf.
require_relative 'seatuya'

puts "seatuya #{Seatuya.version}"
d = if ENV['TUYA_CONF_NAME']
      Seatuya::Device.from_config(ENV['TUYA_CONF_NAME'])
    else
      Seatuya::Device.new(ENV['TUYA_DEVICE_ID'] || '0123456789abcdef01234567',
                          ENV['TUYA_IP'] || '192.168.1.50',
                          ENV['TUYA_LOCAL_KEY'] || '0123456789abcdef',
                          ENV['TUYA_VERSION'] || '3.4')
    end
begin
  puts "protocol #{d.protocol}, established #{d.established?}"
  d.refresh.sort.each { |dp, value| puts "  dp #{dp}: #{value.inspect}" }
ensure
  d.close
end
