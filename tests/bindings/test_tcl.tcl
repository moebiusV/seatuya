# test_tcl.tcl -- the Tcl binding (bindings/tcl) against tests/fakedev: the
# scenario every binding's test follows.  Run by tests/bindings.sh with
# tclsh, the packages on auto_path, and FAKEDEV and TMPDIR_BIND set.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package require seatuya

set key 0123456789abcdef
set dev bfa1b2c3d4e5f60718293a
set tmp [expr {[info exists env(TMPDIR_BIND)] ? $env(TMPDIR_BIND) : "."}]
set failed 0

proc check {name got want} {
    if {$got eq $want} {
        puts "PASS: $name"
    } else {
        puts "FAIL: $name: got \[$got\], want \[$want\]"
        incr ::failed
    }
}

# a dict as "1=false 2=-5 3=hello 4=2.5"
proc show {d} {
    set l {}
    dict for {k v} $d { lappend l $k=$v }
    join $l " "
}

# a fakedev, started and ready: its channel
proc fake {v log} {
    set f [open |[list $::env(FAKEDEV) -v $v -k $::key -i $::dev -l $log -t 60 \
                      -s {{"1":false,"2":-5,"3":"hello","4":2.5}}] r]
    gets $f   ;# ready
    return $f
}

proc stop {f} {
    exec kill [pid $f]
    catch {close $f}
}

# the CONTROL lines of a fakedev's log
proc controls {log} {
    set fh [open $log]
    set l {}
    foreach line [split [read $fh] \n] {
        set i [string first " CONTROL " $line]
        if {$i >= 0} { lappend l [string trim [string range $line [expr {$i + 1}] end]] }
    }
    close $fh
    join $l |
}

# opening DEV in VERSION: its error code, or 0
proc open_code {v} {
    try {
        [seatuya::Device new $::dev 127.0.0.1 $::key $v -timeout_ms 500] destroy
        return 0
    } trap {SEATUYA} {msg opts} {
        return [lindex [dict get $opts -errorcode] 1]
    }
}

proc saw {sent frame} {
    lappend ::seen [expr {$sent ? "out" : "in"}][expr {[string length $frame] > 20 ? " frame" : ""}]
}

check version [seatuya::version] 0.2.0
check enum $::seatuya_ffi::TUYA_ERR_TIMEOUT$::seatuya_ffi::TUYA_PROTO_V35 -63
check errstr [::seatuya_ffi::tuya_errstr $::seatuya_ffi::TUYA_ERR_TIMEOUT] "timed out"
check "a bad version" [open_code 9.9] $::seatuya_ffi::TUYA_ERR_INVAL

foreach v {3.3 3.5} {
    set log $tmp/fake-tcl-$v.log
    check "$v refused" [open_code $v] $::seatuya_ffi::TUYA_ERR_CONNECT
    set f [fake $v $log]
    set d [seatuya::Device new $dev 127.0.0.1 $key $v]
    check "$v established" [$d is_established] 1
    check "$v device_id" [$d device_id] $dev
    check "$v protocol" [$d protocol] $v
    check "$v refresh" [show [$d refresh]] "1=false 2=-5 3=hello 4=2.5"
    check "$v get 3" [$d get 3] hello
    check "$v kind 3" [$d kind 3] str
    check "$v absent" [$d get 99 absent] absent
    $d set 1 bool true
    $d write {3 {str world} 2 {int 450}}
    check "$v after the writes" [show [$d refresh]] "1=true 2=450 3=world 4=2.5"
    set seen {}
    $d trace saw
    $d ping
    $d trace {}
    check "$v trace: the heartbeat out, its answer in" [join $seen ,] "out frame,in frame"
    $d send_raw [$d frame_build $::seatuya_ffi::TUYA_CMD_DP_QUERY]
    $d frame_decode [$d recv_frame 30]
    check "$v frames by hand" [$d get 3] world
    check "$v status_json" [string match {*"world"*} [$d status_json]] 1
    # the last two writes the device is to receive
    $d set 1 bool false
    $d set 2 int 7
    $d close
    $d close
    check "$v closed" [catch {$d session} msg opts] 1
    $d destroy
    stop $f
    check "$v the device received" [controls $log] \
        {CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7}
}

# the handshake a step at a time, through the raw layer
set f [fake 3.5 $tmp/fake-tcl-hs.log]
lassign [::seatuya_ffi::tuya_new 3.5] rc h
check "hs new" $rc 0
check "hs credentials" [::seatuya_ffi::tuya_set_credentials $h $dev $key] 0
check "hs connect_tcp" [::seatuya_ffi::tuya_connect_tcp $h 127.0.0.1 0] 0
check "hs session_begin" [::seatuya_ffi::tuya_session_begin $h] 0
lassign [::seatuya_ffi::tuya_recv_frame $h 4096 0] n fr
check "hs answer" [expr {$n > 0}] 1
check "hs session_end" [::seatuya_ffi::tuya_session_end $h $fr] 0
check "hs established" [::seatuya_ffi::tuya_session $h] $::seatuya_ffi::TUYA_SESSION_ESTABLISHED
::seatuya_ffi::tuya_free $h
::seatuya_ffi::tuya_free $h
check "hs freed" [catch {::seatuya_ffi::tuya_session $h}] 1
stop $f

# seatuya.conf
set conf $tmp/seatuya-tcl.conf
set fh [open $conf w]
puts $fh "\[kitchen\]\ndevice_id = \"$dev\"\nlocal_key = \"$key\"\nip = \"127.0.0.1\"\nversion = \"3.3\""
close $fh
set f [fake 3.3 $tmp/fake-tcl-conf.log]
set d [seatuya::from_config kitchen $conf]
check "conf: from_config" [dict get [$d refresh] 3] hello
$d destroy
stop $f
set c [seatuya::Config new $conf]
check "conf: get" [$c get kitchen version] 3.3
check "conf: absent key" [$c get kitchen nothing absent] absent
$c close
$c close
check "conf: closed" [$c get kitchen version absent] absent
$c destroy
check "conf: absent file" [catch {seatuya::Config new $tmp/absent.conf}] 1

puts "$failed failed"
exit [expr {$failed > 0}]
