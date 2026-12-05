# example.tcl -- the Tcl binding, read-only: the device [sousvide] of
# seatuya.conf, its data points, and nothing written.
#
#   TCLLIBPATH=/path/to/the/package tclsh example.tcl
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package require seatuya

puts "seatuya [seatuya::version]"
if {[catch {seatuya::from_config sousvide} d]} {
    puts stderr "example: $d"
    exit 1
}
puts "device [$d device_id] at [$d host], protocol [$d protocol]"
try {
    dict for {dp v} [$d refresh] { puts "dp $dp = $v" }
} finally {
    $d destroy
}
