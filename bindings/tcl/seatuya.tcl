# seatuya.tcl -- the idiomatic layer of seatuya's Tcl binding, the
# package seatuya, over the generated raw layer seatuya_ffi:
#
#   package require seatuya
#   set d [seatuya::Device new $device_id 192.168.1.50 $local_key 3.5]
#   set dps [$d refresh]                  ;# dict: 1 true 2 450 3 hello
#   $d set 1 bool true                    ;# one data point
#   $d write {1 {bool true} 2 {int 500}}  ;# several, in one frame
#   $d destroy                            ;# frees it (or $d close)
#   set k [seatuya::from_config sousvide] ;# from seatuya.conf
#
# Tcl cannot tell 450 from "450", so a write says the kind of each value:
# bool, int, number, str or json.  A failed call is an error whose
# -errorcode is {SEATUYA code}, code the TUYA_ERR_* status.  The raw
# layer stays open: [$d handle] for any command of ::seatuya_ffi.
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package require Tcl 8.6
package require seatuya_ffi

namespace eval ::seatuya {
    namespace export Device Config from_config version parse_protocol check
}

# the status RC when it is not negative; else an error {SEATUYA rc}
proc ::seatuya::check {what rc} {
    if {$rc < 0} {
        return -code error -level 2 -errorcode [list SEATUYA $rc] \
            "$what: [::seatuya_ffi::tuya_errstr $rc]"
    }
    return $rc
}

# the library's version, 0.2.0
proc ::seatuya::version {} { ::seatuya_ffi::tuya_version }

# 3.5 as a TUYA_PROTO_* value
proc ::seatuya::parse_protocol {version} {
    lassign [::seatuya_ffi::tuya_protocol_parse $version] rc p
    check "protocol \"$version\"" $rc
    return $p
}

# one device: freed by close, or by destroy
#   seatuya::Device new device_id host local_key ?version? ?-port N?
#       ?-timeout_ms N? ?-connect bool?
oo::class create ::seatuya::Device {
    variable h tracing

    constructor {device_id host local_key {version 3.3} args} {
        namespace path [list ::seatuya_ffi ::seatuya]
        set h ""
        set tracing 0
        set o [dict merge {-port 0 -timeout_ms -1 -connect 1} $args]
        lassign [tuya_new $version] rc handle
        check "tuya_new \"$version\"" $rc
        set h $handle
        try {
            check credentials [tuya_set_credentials $h $device_id $local_key]
            if {[dict get $o -timeout_ms] >= 0} {
                check timeout [tuya_set_timeout $h [dict get $o -timeout_ms]]
            }
            if {[dict get $o -connect]} {
                check "connect $host" [tuya_connect $h $host [dict get $o -port]]
            }
        } on error {msg opts} {
            my close
            return -options $opts $msg
        }
    }

    destructor { my close }

    # frees the device; it may be called more than once
    method close {} {
        if {$h ne ""} {
            tuya_set_trace $h {}
            tuya_free $h
            set h ""
        }
    }

    # the raw handle, for ::seatuya_ffi's commands: the layers stay open
    method handle {} {
        if {$h eq ""} {
            return -code error -errorcode [list SEATUYA $::seatuya_ffi::TUYA_ERR_STATE] \
                "seatuya: the device is closed"
        }
        return $h
    }

    # connection
    method reconnect {} { check reconnect [tuya_reconnect [my handle]]; return }
    method disconnect {} { tuya_disconnect [my handle] }
    method device_id {} { lindex [tuya_device_id [my handle]] 1 }
    method host {} { lindex [tuya_host [my handle]] 1 }
    # the protocol's name, 3.5
    method protocol {} { lindex [tuya_protocol_name [tuya_protocol [my handle]]] 1 }
    # the session's state, a TUYA_SESSION_* value
    method session {} { tuya_session [my handle] }
    method is_connected {} { expr {[tuya_fd [my handle]] >= 0} }
    method is_established {} {
        expr {[my session] == $::seatuya_ffi::TUYA_SESSION_ESTABLISHED}
    }

    # the value at position I, and its kind
    method ValueAt {i} {
        set t [tuya_dp_type_at $h $i]
        switch -- $t \
            $::seatuya_ffi::TUYA_VAL_BOOL {
                list bool [expr {[tuya_dp_int_at $h $i] != 0 ? "true" : "false"}]
            } $::seatuya_ffi::TUYA_VAL_INT {
                list int [tuya_dp_int_at $h $i]
            } $::seatuya_ffi::TUYA_VAL_NUMBER {
                list number [lindex [tuya_dp_str_at $h $i] 1]
            } $::seatuya_ffi::TUYA_VAL_STR {
                list str [lindex [tuya_dp_str_at $h $i] 1]
            } $::seatuya_ffi::TUYA_VAL_JSON {
                list json [lindex [tuya_dp_str_at $h $i] 1]
            } default {
                list none {}
            }
    }

    # asks the device for its data points: a dict, dp to value
    method refresh {} {
        check refresh [tuya_refresh [my handle]]
        my dps
    }

    # the data points the last exchange left: a dict, dp to value, in the
    # order of their numbers
    method dps {} {
        set hd [my handle]
        set l {}
        for {set i 0} {$i < [tuya_dp_count $hd]} {incr i} {
            lassign [my ValueAt $i] kind v
            if {$kind ne "none"} { lappend l [list [tuya_dp_id_at $hd $i] $v] }
        }
        set d [dict create]
        foreach p [lsort -integer -index 0 $l] { dict set d {*}$p }
        return $d
    }

    # one data point's value, or DEFAULT when the device has none
    method get {dp {default ""}} {
        set i [tuya_dp_index [my handle] $dp]
        if {$i < 0} { return $default }
        lindex [my ValueAt $i] 1
    }

    # its kind: bool, int, number, str, json, or none
    method kind {dp} {
        set i [tuya_dp_index [my handle] $dp]
        if {$i < 0} { return none }
        lindex [my ValueAt $i] 0
    }

    # writes one data point: KIND is bool, int, number, str or json
    method set {dp kind value} { my write [dict create $dp [list $kind $value]] }

    # writes a dict, dp to {kind value}, in one frame, in the order of
    # the data points' numbers
    method write {values} {
        set hd [my handle]
        check write [tuya_write_begin $hd]
        try {
            foreach dp [lsort -integer [dict keys $values]] {
                lassign [dict get $values $dp] kind v
                switch -- $kind {
                    bool { set rc [tuya_write_bool $hd $dp [expr {$v ? 1 : 0}]] }
                    int { set rc [tuya_write_int $hd $dp $v] }
                    number { set rc [tuya_write_number $hd $dp [expr {double($v)}]] }
                    str - json { set rc [tuya_write_str $hd $dp $v] }
                    default {
                        set rc $::seatuya_ffi::TUYA_ERR_INVAL
                    }
                }
                check "dp $dp ($kind)" $rc
            }
        } on error {msg opts} {
            tuya_write_abort $hd
            return -options $opts $msg
        }
        check write [tuya_write_commit $hd]
        return
    }

    # sends a heartbeat and waits for its answer
    method ping {} { check ping [tuya_ping [my handle]]; return }

    # the last answer as the device sent it, or ""
    method status_json {} { lindex [tuya_status_json [my handle]] 1 }

    # frames and bytes (the lower layers): byte arrays

    # an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD ("":
    # the command's own)
    method frame_build {cmd {payload ""}} {
        lassign [tuya_frame_build [my handle] $cmd $payload $::seatuya_ffi::TUYA_MAX_FRAME] rc f
        check frame_build $rc
        return $f
    }

    # decrypts a received frame and keeps its data points
    method frame_decode {frame} { check frame_decode [tuya_frame_decode [my handle] $frame]; return }

    # sends bytes as they are; how many were sent
    method send_raw {bytes} { check send_raw [tuya_send [my handle] $bytes] }

    # receives one whole frame, of MINSIZE bytes at least
    method recv_frame {{minsize 0}} {
        lassign [tuya_recv_frame [my handle] $::seatuya_ffi::TUYA_MAX_FRAME $minsize] rc f
        check recv_frame $rc
        return $f
    }

    # CMD sent frame, for every frame sent (1) or received (0); {} stops it
    method trace {cmd} { tuya_set_trace [my handle] $cmd }
}

# seatuya.conf (seatuya.conf(5)), or a tinytuya.json
#   seatuya::Config new ?path? ?tinytuya?   ("": the usual place)
oo::class create ::seatuya::Config {
    variable c

    constructor {{path ""} {tinytuya 0}} {
        namespace path [list ::seatuya_ffi ::seatuya]
        lassign [expr {$tinytuya ? [tuya_conf_load_tinytuya $path] : [tuya_conf_load $path]}] rc c
        if {$c eq ""} {
            return -code error -errorcode [list SEATUYA $::seatuya_ffi::TUYA_ERR_NOMEM] \
                "seatuya: no memory for the configuration"
        }
        set err [lindex [tuya_conf_error $c] 1]
        if {$err ne ""} {
            my close
            return -code error -errorcode [list SEATUYA $::seatuya_ffi::TUYA_ERR_INVAL] $err
        }
    }

    destructor { my close }

    # KEY in [TABLE] ("": tinytuya.json's top level), or DEFAULT
    method get {table key {default ""}} {
        if {$c eq ""} { return $default }
        set v [lindex [tuya_conf_get $c $table $key] 1]
        expr {$v eq "" ? $default : $v}
    }

    # frees it; it may be called more than once
    method close {} {
        if {$c ne ""} {
            tuya_conf_free $c
            set c ""
        }
    }
}

# the device [NAME] of seatuya.conf at PATH ("": the usual place)
proc ::seatuya::from_config {name {path ""}} {
    set cfg [Config new $path]
    foreach k {device_id ip local_key version} { set v($k) [$cfg get $name $k] }
    $cfg destroy
    if {$v(device_id) eq "" || $v(ip) eq "" || $v(local_key) eq ""} {
        return -code error -errorcode [list SEATUYA $::seatuya_ffi::TUYA_ERR_INVAL] \
            "seatuya: \[$name\] lacks device_id, ip or local_key"
    }
    if {$v(version) eq ""} { set v(version) 3.3 }
    Device new $v(device_id) $v(ip) $v(local_key) $v(version)
}

package provide seatuya [::seatuya_ffi::tuya_version]
