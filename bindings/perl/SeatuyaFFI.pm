# SeatuyaFFI.pm -- the raw layer of seatuya's Perl binding: SeatuyaFFI.
# Made by tools/genapi from api/seatuya.api (make api): do not edit.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#
# Every call of libseatuya (seatuya(3)) through FFI::Platypus, under its
# C name; c_NAME is the bare C function.  The arguments are the C call's,
# except: an out argument is not passed but returned after the result,
# in a list; bytes are passed as one string (their length goes with
# them); a buffer the call fills is given by its size (default 4096) and
# returned as a string; an array is passed as one array reference; a
# callback is a code reference, and its ctx is NULL.  A string the caller
# must free is copied and freed here.  The library is SEATUYA_LIB, or
# libseatuya.  The idiomatic layer is Seatuya.pm.

package SeatuyaFFI;

use strict;
use warnings;
use FFI::Platypus 2.00;
use FFI::Platypus::Buffer qw(scalar_to_buffer buffer_to_scalar);

our $VERSION = '0.2.0';

my $ffi = FFI::Platypus->new(api => 2);
$ffi->lib($ENV{SEATUYA_LIB} || $ffi->find_lib(lib => 'seatuya') || 'libseatuya.so.2');

# the closures set, kept while they are
our %CALLBACKS;

# the calls whose string the caller frees
our %CALLER = map { $_ => 1 } qw(
);

# enum tuya_err
use constant {
    TUYA_OK => 0,
    TUYA_ERR_INVAL => -1,
    TUYA_ERR_NOMEM => -2,
    TUYA_ERR_STATE => -3,
    TUYA_ERR_RESOLVE => -4,
    TUYA_ERR_CONNECT => -5,
    TUYA_ERR_TIMEOUT => -6,
    TUYA_ERR_IO => -7,
    TUYA_ERR_PROTOCOL => -8,
    TUYA_ERR_CRYPTO => -9,
    TUYA_ERR_SESSION => -10,
    TUYA_ERR_DEVICE => -11,
    TUYA_ERR_NOSPACE => -12,
    TUYA_ERR_AGAIN => -13,
    TUYA_ERR_ABSENT => -14,
};
our %Err = (
    OK => 0,
    ERR_INVAL => -1,
    ERR_NOMEM => -2,
    ERR_STATE => -3,
    ERR_RESOLVE => -4,
    ERR_CONNECT => -5,
    ERR_TIMEOUT => -6,
    ERR_IO => -7,
    ERR_PROTOCOL => -8,
    ERR_CRYPTO => -9,
    ERR_SESSION => -10,
    ERR_DEVICE => -11,
    ERR_NOSPACE => -12,
    ERR_AGAIN => -13,
    ERR_ABSENT => -14,
);

# enum tuya_command
use constant {
    TUYA_CMD_UDP => 0,
    TUYA_CMD_AP_CONFIG => 1,
    TUYA_CMD_ACTIVE => 2,
    TUYA_CMD_BIND => 3,
    TUYA_CMD_RENAME_GW => 4,
    TUYA_CMD_RENAME_DEVICE => 5,
    TUYA_CMD_UNBIND => 6,
    TUYA_CMD_CONTROL => 7,
    TUYA_CMD_STATUS => 8,
    TUYA_CMD_HEART_BEAT => 9,
    TUYA_CMD_DP_QUERY => 10,
    TUYA_CMD_QUERY_WIFI => 11,
    TUYA_CMD_TOKEN_BIND => 12,
    TUYA_CMD_CONTROL_NEW => 13,
    TUYA_CMD_ENABLE_WIFI => 14,
    TUYA_CMD_DP_QUERY_NEW => 16,
    TUYA_CMD_SCENE_EXECUTE => 17,
    TUYA_CMD_UPDATEDPS => 18,
    TUYA_CMD_UDP_NEW => 19,
    TUYA_CMD_AP_CONFIG_NEW => 20,
    TUYA_CMD_GET_LOCAL_TIME => 28,
    TUYA_CMD_WEATHER_OPEN => 32,
    TUYA_CMD_WEATHER_DATA => 33,
    TUYA_CMD_STATE_UPLOAD_SYN => 34,
    TUYA_CMD_STATE_UPLOAD_SYN_RECV => 35,
    TUYA_CMD_HEART_BEAT_STOP => 37,
    TUYA_CMD_STREAM_TRANS => 38,
    TUYA_CMD_GET_WIFI_STATUS => 43,
    TUYA_CMD_WIFI_CONNECT_TEST => 44,
    TUYA_CMD_GET_MAC => 45,
    TUYA_CMD_GET_IR_STATUS => 46,
    TUYA_CMD_IR_TX_RX_TEST => 47,
    TUYA_CMD_LAN_GW_ACTIVE => 240,
    TUYA_CMD_LAN_SUB_DEV_REQUEST => 241,
    TUYA_CMD_LAN_DELETE_SUB_DEV => 242,
    TUYA_CMD_LAN_REPORT_SUB_DEV => 243,
    TUYA_CMD_LAN_SCENE => 244,
    TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG => 245,
    TUYA_CMD_LAN_PUBLISH_APP_CONFIG => 246,
    TUYA_CMD_LAN_EXPORT_APP_CONFIG => 247,
    TUYA_CMD_LAN_PUBLISH_SCENE_PANEL => 248,
    TUYA_CMD_LAN_REMOVE_GW => 249,
    TUYA_CMD_LAN_CHECK_GW_UPDATE => 250,
    TUYA_CMD_LAN_GW_UPDATE => 251,
    TUYA_CMD_LAN_SET_GW_CHANNEL => 252,
};
our %Command = (
    UDP => 0,
    AP_CONFIG => 1,
    ACTIVE => 2,
    BIND => 3,
    RENAME_GW => 4,
    RENAME_DEVICE => 5,
    UNBIND => 6,
    CONTROL => 7,
    STATUS => 8,
    HEART_BEAT => 9,
    DP_QUERY => 10,
    QUERY_WIFI => 11,
    TOKEN_BIND => 12,
    CONTROL_NEW => 13,
    ENABLE_WIFI => 14,
    DP_QUERY_NEW => 16,
    SCENE_EXECUTE => 17,
    UPDATEDPS => 18,
    UDP_NEW => 19,
    AP_CONFIG_NEW => 20,
    GET_LOCAL_TIME => 28,
    WEATHER_OPEN => 32,
    WEATHER_DATA => 33,
    STATE_UPLOAD_SYN => 34,
    STATE_UPLOAD_SYN_RECV => 35,
    HEART_BEAT_STOP => 37,
    STREAM_TRANS => 38,
    GET_WIFI_STATUS => 43,
    WIFI_CONNECT_TEST => 44,
    GET_MAC => 45,
    GET_IR_STATUS => 46,
    IR_TX_RX_TEST => 47,
    LAN_GW_ACTIVE => 240,
    LAN_SUB_DEV_REQUEST => 241,
    LAN_DELETE_SUB_DEV => 242,
    LAN_REPORT_SUB_DEV => 243,
    LAN_SCENE => 244,
    LAN_PUBLISH_CLOUD_CONFIG => 245,
    LAN_PUBLISH_APP_CONFIG => 246,
    LAN_EXPORT_APP_CONFIG => 247,
    LAN_PUBLISH_SCENE_PANEL => 248,
    LAN_REMOVE_GW => 249,
    LAN_CHECK_GW_UPDATE => 250,
    LAN_GW_UPDATE => 251,
    LAN_SET_GW_CHANNEL => 252,
);

# enum tuya_protocol
use constant {
    TUYA_PROTO_V31 => 0,
    TUYA_PROTO_V33 => 1,
    TUYA_PROTO_V34 => 2,
    TUYA_PROTO_V35 => 3,
};
our %Protocol = (
    V31 => 0,
    V33 => 1,
    V34 => 2,
    V35 => 3,
);

# enum tuya_session_state
use constant {
    TUYA_SESSION_INVALID => 0,
    TUYA_SESSION_STARTING => 1,
    TUYA_SESSION_FINALIZING => 2,
    TUYA_SESSION_ESTABLISHED => 3,
};
our %SessionState = (
    INVALID => 0,
    STARTING => 1,
    FINALIZING => 2,
    ESTABLISHED => 3,
);

# enum tuya_socket_state
use constant {
    TUYA_SOCK_NO_SUCH_HOST => 0,
    TUYA_SOCK_NO_SOCK_AVAIL => 1,
    TUYA_SOCK_FAILED => 2,
    TUYA_SOCK_DISCONNECTED => 3,
    TUYA_SOCK_CONNECTING => 4,
    TUYA_SOCK_CONNECTED => 5,
    TUYA_SOCK_READY => 6,
    TUYA_SOCK_RECEIVING => 7,
};
our %SocketState = (
    NO_SUCH_HOST => 0,
    NO_SOCK_AVAIL => 1,
    FAILED => 2,
    DISCONNECTED => 3,
    CONNECTING => 4,
    CONNECTED => 5,
    READY => 6,
    RECEIVING => 7,
);

use constant TUYA_DEFAULT_PORT => 6668;

use constant TUYA_DEFAULT_RETRY_LIMIT => 5;

use constant TUYA_DEFAULT_RETRY_DELAY_MS => 100;

use constant TUYA_DEFAULT_TIMEOUT_MS => 1000;

# enum tuya_value_type
use constant {
    TUYA_VAL_NONE => 0,
    TUYA_VAL_BOOL => 1,
    TUYA_VAL_INT => 2,
    TUYA_VAL_STR => 3,
    TUYA_VAL_JSON => 4,
    TUYA_VAL_NUMBER => 5,
};
our %ValueType = (
    NONE => 0,
    BOOL => 1,
    INT => 2,
    STR => 3,
    JSON => 4,
    NUMBER => 5,
);

use constant TUYA_MAX_FRAME => 4096;

# told of each frame sent or received
$ffi->type('(opaque,sint32,opaque,sint32)->void' => 'tuya_trace_fn');

# enum tuya_report_state
use constant {
    TUYA_REPORT_UNASKED => 0,
    TUYA_REPORT_DECLINED => 1,
    TUYA_REPORT_ACCEPTED => 2,
    TUYA_REPORT_SENT => 3,
};
our %ReportState = (
    UNASKED => 0,
    DECLINED => 1,
    ACCEPTED => 2,
    SENT => 3,
);

# ---- Version ----

$ffi->attach([tuya_version => 'c_tuya_version'] => [] => 'string');

# the library's version, "0.2.0"
sub tuya_version {
    my $r = c_tuya_version();
    return ($r);
}

$ffi->attach([tuya_abi_version => 'c_tuya_abi_version'] => [] => 'sint32');

# the ABI generation, raised only when a symbol changes meaning or goes
sub tuya_abi_version {
    my $r = c_tuya_abi_version();
    return ($r);
}

# ---- Status codes ----

$ffi->attach([tuya_errstr => 'c_tuya_errstr'] => ['sint32'] => 'string');

# the words for a status code
sub tuya_errstr {
    my ($err) = @_;
    my $r = c_tuya_errstr($err);
    return ($r);
}

# ---- Rules ----

# ---- Tuya command types ----

# ---- Protocol versions ----

# ---- Session state ----

# ---- Socket state ----

# ---- Opaque device handle ----

# ---- Constants ----

# ---- Protocol names ----

$ffi->attach([tuya_protocol_parse => 'c_tuya_protocol_parse'] => ['string', 'sint32*'] => 'sint32');

# a protocol version from its name, "3.1" to "3.5"
sub tuya_protocol_parse {
    my ($s) = @_;
    my $_out;
    my $r = c_tuya_protocol_parse($s, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_protocol_name => 'c_tuya_protocol_name'] => ['sint32', 'opaque*'] => 'sint32');

# the name of a protocol version, "3.3", into *out
sub tuya_protocol_name {
    my ($p) = @_;
    my $_out;
    my $r = c_tuya_protocol_name($p, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

# ---- Handles ----

$ffi->attach([tuya_new => 'c_tuya_new'] => ['opaque*', 'string'] => 'sint32');

# a new handle, not connected, into *out
sub tuya_new {
    my ($version) = @_;
    my $_out;
    my $r = c_tuya_new(\$_out, $version);
    return ($r, $_out);
}

$ffi->attach([tuya_open => 'c_tuya_open'] => ['opaque*', 'string', 'string', 'string', 'string'] => 'sint32');

# a new handle into *out, its credentials set, connected and negotiated
sub tuya_open {
    my ($device_id, $host, $local_key, $version) = @_;
    my $_out;
    my $r = c_tuya_open(\$_out, $device_id, $host, $local_key, $version);
    return ($r, $_out);
}

$ffi->attach([tuya_free => 'c_tuya_free'] => ['opaque'] => 'void');

# disconnect and free a handle
sub tuya_free {
    my ($dev) = @_;
    c_tuya_free($dev);
    return;
}

$ffi->attach([tuya_set_protocol => 'c_tuya_set_protocol'] => ['opaque', 'string'] => 'sint32');

# change the protocol of a handle that is not connected
sub tuya_set_protocol {
    my ($dev, $version) = @_;
    my $r = c_tuya_set_protocol($dev, $version);
    return ($r);
}

$ffi->attach([tuya_overlay_apply => 'c_tuya_overlay_apply'] => ['opaque', 'string', 'string'] => 'sint32');

# set a handle's protocol and device22 from what is known of the product
sub tuya_overlay_apply {
    my ($dev, $product_id, $config_stem) = @_;
    my $r = c_tuya_overlay_apply($dev, $product_id, $config_stem);
    return ($r);
}

$ffi->attach([tuya_set_credentials => 'c_tuya_set_credentials'] => ['opaque', 'string', 'string'] => 'sint32');

# set the device id and local key
sub tuya_set_credentials {
    my ($dev, $device_id, $local_key) = @_;
    my $r = c_tuya_set_credentials($dev, $device_id, $local_key);
    return ($r);
}

$ffi->attach([tuya_device_id => 'c_tuya_device_id'] => ['opaque', 'opaque*'] => 'sint32');

# the device id, into *out
sub tuya_device_id {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_device_id($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_local_key => 'c_tuya_local_key'] => ['opaque', 'opaque*'] => 'sint32');

# the local key, into *out
sub tuya_local_key {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_local_key($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_host => 'c_tuya_host'] => ['opaque', 'opaque*'] => 'sint32');

# the host it connects to, into *out
sub tuya_host {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_host($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_protocol => 'c_tuya_protocol'] => ['opaque'] => 'sint32');

# the protocol version
sub tuya_protocol {
    my ($dev) = @_;
    my $r = c_tuya_protocol($dev);
    return ($r);
}

$ffi->attach([tuya_session => 'c_tuya_session'] => ['opaque'] => 'sint32');

# the state of the session
sub tuya_session {
    my ($dev) = @_;
    my $r = c_tuya_session($dev);
    return ($r);
}

$ffi->attach([tuya_socket => 'c_tuya_socket'] => ['opaque'] => 'sint32');

# the state of the socket
sub tuya_socket {
    my ($dev) = @_;
    my $r = c_tuya_socket($dev);
    return ($r);
}

$ffi->attach([tuya_errno => 'c_tuya_errno'] => ['opaque'] => 'sint32');

# the status code of the handle's last failing call, TUYA_OK when it succeeded
sub tuya_errno {
    my ($dev) = @_;
    my $r = c_tuya_errno($dev);
    return ($r);
}

# ---- Connection ----

$ffi->attach([tuya_connect => 'c_tuya_connect'] => ['opaque', 'string', 'sint32'] => 'sint32');

# connect to a host and port and negotiate the session
sub tuya_connect {
    my ($dev, $host, $port) = @_;
    my $r = c_tuya_connect($dev, $host, $port);
    return ($r);
}

$ffi->attach([tuya_connect_resume => 'c_tuya_connect_resume'] => ['opaque'] => 'sint32');

# carry on a non-blocking connect
sub tuya_connect_resume {
    my ($dev) = @_;
    my $r = c_tuya_connect_resume($dev);
    return ($r);
}

$ffi->attach([tuya_disconnect => 'c_tuya_disconnect'] => ['opaque'] => 'void');

# close the connection
sub tuya_disconnect {
    my ($dev) = @_;
    c_tuya_disconnect($dev);
    return;
}

$ffi->attach([tuya_reconnect => 'c_tuya_reconnect'] => ['opaque'] => 'sint32');

# reconnect to the same host, with a status code
sub tuya_reconnect {
    my ($dev) = @_;
    my $r = c_tuya_reconnect($dev);
    return ($r);
}

$ffi->attach([tuya_fd => 'c_tuya_fd'] => ['opaque'] => 'intptr_t');

# the socket, for an event loop; -1 when not connected
sub tuya_fd {
    my ($dev) = @_;
    my $r = c_tuya_fd($dev);
    return ($r);
}

# ---- Timing and retry ----

$ffi->attach([tuya_set_timeout => 'c_tuya_set_timeout'] => ['opaque', 'sint32'] => 'sint32');

# the deadline of a round trip, in milliseconds
sub tuya_set_timeout {
    my ($dev, $ms) = @_;
    my $r = c_tuya_set_timeout($dev, $ms);
    return ($r);
}

$ffi->attach([tuya_set_retry => 'c_tuya_set_retry'] => ['opaque', 'sint32', 'sint32'] => 'sint32');

# how often, and how far apart, a failed exchange is retried
sub tuya_set_retry {
    my ($dev, $limit, $delay_ms) = @_;
    my $r = c_tuya_set_retry($dev, $limit, $delay_ms);
    return ($r);
}

$ffi->attach([tuya_timeout => 'c_tuya_timeout'] => ['opaque'] => 'sint32');

# the deadline of a round trip, in milliseconds
sub tuya_timeout {
    my ($dev) = @_;
    my $r = c_tuya_timeout($dev);
    return ($r);
}

$ffi->attach([tuya_retry_limit => 'c_tuya_retry_limit'] => ['opaque'] => 'sint32');

# how often a failed exchange is retried
sub tuya_retry_limit {
    my ($dev) = @_;
    my $r = c_tuya_retry_limit($dev);
    return ($r);
}

$ffi->attach([tuya_retry_delay => 'c_tuya_retry_delay'] => ['opaque'] => 'sint32');

# the milliseconds between retries
sub tuya_retry_delay {
    my ($dev) = @_;
    my $r = c_tuya_retry_delay($dev);
    return ($r);
}

$ffi->attach([tuya_set_nonblocking => 'c_tuya_set_nonblocking'] => ['opaque', 'sint32'] => 'sint32');

# non-blocking mode on (1) or off (0)
sub tuya_set_nonblocking {
    my ($dev, $enable) = @_;
    my $r = c_tuya_set_nonblocking($dev, $enable);
    return ($r);
}

# ---- device22 ----

$ffi->attach([tuya_set_poll_dps => 'c_tuya_set_poll_dps'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# the data points a device22 status query asks for
sub tuya_set_poll_dps {
    my ($dev, $dps) = @_;
    my @_dps_a = @{$dps // []};
    my $_dps_s = pack('S*', @_dps_a);
    my ($_dps_p) = scalar_to_buffer($_dps_s);
    my $r = c_tuya_set_poll_dps($dev, $_dps_p, scalar(@_dps_a));
    return ($r);
}

$ffi->attach([tuya_set_device22 => 'c_tuya_set_device22'] => ['opaque', 'string'] => 'void');

# poll the data points named (device22 mode), or stop with NULL
sub tuya_set_device22 {
    my ($dev, $null_dps_json) = @_;
    c_tuya_set_device22($dev, $null_dps_json);
    return;
}

$ffi->attach([tuya_is_device22 => 'c_tuya_is_device22'] => ['opaque'] => 'bool');

# whether device22 mode is on
sub tuya_is_device22 {
    my ($dev) = @_;
    my $r = c_tuya_is_device22($dev);
    return ($r);
}

# ---- Data points ----

$ffi->attach([tuya_refresh => 'c_tuya_refresh'] => ['opaque'] => 'sint32');

# ask the device for its data points and keep them on the handle
sub tuya_refresh {
    my ($dev) = @_;
    my $r = c_tuya_refresh($dev);
    return ($r);
}

$ffi->attach([tuya_ping => 'c_tuya_ping'] => ['opaque'] => 'sint32');

# a heartbeat: whether the device answers
sub tuya_ping {
    my ($dev) = @_;
    my $r = c_tuya_ping($dev);
    return ($r);
}

$ffi->attach([tuya_dp_count => 'c_tuya_dp_count'] => ['opaque'] => 'sint32');

# how many data points the handle holds
sub tuya_dp_count {
    my ($dev) = @_;
    my $r = c_tuya_dp_count($dev);
    return ($r);
}

$ffi->attach([tuya_dp_index => 'c_tuya_dp_index'] => ['opaque', 'uint16'] => 'sint32');

# the position of data point dp, or -1
sub tuya_dp_index {
    my ($dev, $dp) = @_;
    my $r = c_tuya_dp_index($dev, $dp);
    return ($r);
}

$ffi->attach([tuya_dp_id_at => 'c_tuya_dp_id_at'] => ['opaque', 'sint32'] => 'uint16');

# the id of the data point at position i
sub tuya_dp_id_at {
    my ($dev, $i) = @_;
    my $r = c_tuya_dp_id_at($dev, $i);
    return ($r);
}

$ffi->attach([tuya_dp_type_at => 'c_tuya_dp_type_at'] => ['opaque', 'sint32'] => 'sint32');

# the kind of the value at position i, enum tuya_value_type
sub tuya_dp_type_at {
    my ($dev, $i) = @_;
    my $r = c_tuya_dp_type_at($dev, $i);
    return ($r);
}

$ffi->attach([tuya_dp_int_at => 'c_tuya_dp_int_at'] => ['opaque', 'sint32'] => 'sint32');

# the value at position i, a bool or int
sub tuya_dp_int_at {
    my ($dev, $i) = @_;
    my $r = c_tuya_dp_int_at($dev, $i);
    return ($r);
}

$ffi->attach([tuya_dp_str_at => 'c_tuya_dp_str_at'] => ['opaque', 'sint32', 'opaque*'] => 'sint32');

# the value at position i as text, into *out
sub tuya_dp_str_at {
    my ($dev, $i) = @_;
    my $_out;
    my $r = c_tuya_dp_str_at($dev, $i, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_status_json => 'c_tuya_status_json'] => ['opaque', 'opaque*'] => 'sint32');

# the data points as the device sent them, JSON, into *out
sub tuya_status_json {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_status_json($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

# ---- Writing data points ----

$ffi->attach([tuya_write_begin => 'c_tuya_write_begin'] => ['opaque'] => 'sint32');

# open a batch of writes
sub tuya_write_begin {
    my ($dev) = @_;
    my $r = c_tuya_write_begin($dev);
    return ($r);
}

$ffi->attach([tuya_write_bool => 'c_tuya_write_bool'] => ['opaque', 'uint16', 'sint32'] => 'sint32');

# add a bool (0 or 1) to the batch
sub tuya_write_bool {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_write_bool($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_write_int => 'c_tuya_write_int'] => ['opaque', 'uint16', 'sint32'] => 'sint32');

# add an integer to the batch
sub tuya_write_int {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_write_int($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_write_str => 'c_tuya_write_str'] => ['opaque', 'uint16', 'string'] => 'sint32');

# add a string to the batch
sub tuya_write_str {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_write_str($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_write_number => 'c_tuya_write_number'] => ['opaque', 'uint16', 'string'] => 'sint32');

# add a number, given as text, to the batch
sub tuya_write_number {
    my ($dev, $dp, $text) = @_;
    my $r = c_tuya_write_number($dev, $dp, $text);
    return ($r);
}

$ffi->attach([tuya_write_commit => 'c_tuya_write_commit'] => ['opaque'] => 'sint32');

# send the batch in one frame and keep the answer
sub tuya_write_commit {
    my ($dev) = @_;
    my $r = c_tuya_write_commit($dev);
    return ($r);
}

$ffi->attach([tuya_write_abort => 'c_tuya_write_abort'] => ['opaque'] => 'void');

# drop the batch
sub tuya_write_abort {
    my ($dev) = @_;
    c_tuya_write_abort($dev);
    return;
}

$ffi->attach([tuya_set_bool => 'c_tuya_set_bool'] => ['opaque', 'uint16', 'sint32'] => 'sint32');

# write one bool (0 or 1)
sub tuya_set_bool {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_bool($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_set_int => 'c_tuya_set_int'] => ['opaque', 'uint16', 'sint32'] => 'sint32');

# write one integer
sub tuya_set_int {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_int($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_set_str => 'c_tuya_set_str'] => ['opaque', 'uint16', 'string'] => 'sint32');

# write one string
sub tuya_set_str {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_str($dev, $dp, $value);
    return ($r);
}

$ffi->attach([tuya_set_number => 'c_tuya_set_number'] => ['opaque', 'uint16', 'string'] => 'sint32');

# write one number, given as text
sub tuya_set_number {
    my ($dev, $dp, $text) = @_;
    my $r = c_tuya_set_number($dev, $dp, $text);
    return ($r);
}

# ---- Raw frames ----

$ffi->attach([tuya_frame_build => 'c_tuya_frame_build'] => ['opaque', 'sint32', 'string', 'opaque', 'sint32'] => 'sint32');

# an encrypted frame for a command, into the caller's buffer
sub tuya_frame_build {
    my ($dev, $cmd, $payload, $cap) = @_;
    $cap //= 4096;
    my $_out_size = $cap > 1 ? $cap : 1;
    my $_out = "\0" x $_out_size;
    my ($_out_p) = scalar_to_buffer($_out);
    my $r = c_tuya_frame_build($dev, $cmd, $payload, $_out_p, $_out_size);
    return ($r, $r > 0 ? substr($_out, 0, $r) : '');
}

$ffi->attach([tuya_frame_decode => 'c_tuya_frame_decode'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# decrypt a received frame and keep its data points
sub tuya_frame_decode {
    my ($dev, $in) = @_;
    my $_in_s = "" . ($in // "");
    my ($_in_p, $_in_len) = scalar_to_buffer($_in_s);
    my $r = c_tuya_frame_decode($dev, $_in_p, $_in_len);
    return ($r);
}

$ffi->attach([tuya_send => 'c_tuya_send'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# send bytes as they are
sub tuya_send {
    my ($dev, $buf) = @_;
    my $_buf_s = "" . ($buf // "");
    my ($_buf_p, $_buf_len) = scalar_to_buffer($_buf_s);
    my $r = c_tuya_send($dev, $_buf_p, $_buf_len);
    return ($r);
}

$ffi->attach([tuya_recv => 'c_tuya_recv'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# receive what bytes there are
sub tuya_recv {
    my ($dev, $cap) = @_;
    $cap //= 4096;
    my $_buf_size = $cap > 1 ? $cap : 1;
    my $_buf = "\0" x $_buf_size;
    my ($_buf_p) = scalar_to_buffer($_buf);
    my $r = c_tuya_recv($dev, $_buf_p, $_buf_size);
    return ($r, $r > 0 ? substr($_buf, 0, $r) : '');
}

$ffi->attach([tuya_recv_frame => 'c_tuya_recv_frame'] => ['opaque', 'opaque', 'sint32', 'sint32'] => 'sint32');

# receive one whole frame
sub tuya_recv_frame {
    my ($dev, $cap, $minsize) = @_;
    $cap //= 4096;
    my $_buf_size = $cap > 1 ? $cap : 1;
    my $_buf = "\0" x $_buf_size;
    my ($_buf_p) = scalar_to_buffer($_buf);
    my $r = c_tuya_recv_frame($dev, $_buf_p, $_buf_size, $minsize);
    return ($r, $r > 0 ? substr($_buf, 0, $r) : '');
}

$ffi->attach([tuya_readable => 'c_tuya_readable'] => ['opaque'] => 'sint32');

# 1 when a receive would not wait
sub tuya_readable {
    my ($dev) = @_;
    my $r = c_tuya_readable($dev);
    return ($r);
}

$ffi->attach([tuya_writable => 'c_tuya_writable'] => ['opaque'] => 'sint32');

# 1 when a send would not wait
sub tuya_writable {
    my ($dev) = @_;
    my $r = c_tuya_writable($dev);
    return ($r);
}

$ffi->attach([tuya_set_trace => 'c_tuya_set_trace'] => ['opaque', 'tuya_trace_fn', 'opaque'] => 'void');

# a function told of every frame, for debugging
sub tuya_set_trace {
    my ($dev, $cb) = @_;
    my $_cb = defined $cb ? $ffi->closure(sub {
        my ($ctx, $tx, $buf, $len) = @_;
        $cb->($ctx, $tx, buffer_to_scalar($buf, $len));
    }) : undef;
    c_tuya_set_trace($dev, $_cb, undef);
    my $_key = 'tuya_set_trace:' . ($dev // 0);
    if (defined $_cb) {
        $CALLBACKS{$_key} = $_cb;
    } else {
        delete $CALLBACKS{$_key};
    }
    return;
}

# ---- The handshake, step by step ----

$ffi->attach([tuya_connect_tcp => 'c_tuya_connect_tcp'] => ['opaque', 'string', 'sint32'] => 'sint32');

# connect to a host and port without the handshake
sub tuya_connect_tcp {
    my ($dev, $host, $port) = @_;
    my $r = c_tuya_connect_tcp($dev, $host, $port);
    return ($r);
}

$ffi->attach([tuya_session_begin => 'c_tuya_session_begin'] => ['opaque'] => 'sint32');

# send the handshake's opening frame
sub tuya_session_begin {
    my ($dev) = @_;
    my $r = c_tuya_session_begin($dev);
    return ($r);
}

$ffi->attach([tuya_session_end => 'c_tuya_session_end'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# check the device's answer and send the closing frame
sub tuya_session_end {
    my ($dev, $in) = @_;
    my $_in_s = "" . ($in // "");
    my ($_in_p, $_in_len) = scalar_to_buffer($_in_s);
    my $r = c_tuya_session_end($dev, $_in_p, $_in_len);
    return ($r);
}

# ---- Configuration files ----

$ffi->attach([tuya_conf_load => 'c_tuya_conf_load'] => ['string', 'opaque*'] => 'sint32');

# read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
sub tuya_conf_load {
    my ($path) = @_;
    my $_out;
    my $r = c_tuya_conf_load($path, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_conf_load_tinytuya => 'c_tuya_conf_load_tinytuya'] => ['string', 'opaque*'] => 'sint32');

# read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
sub tuya_conf_load_tinytuya {
    my ($path) = @_;
    my $_out;
    my $r = c_tuya_conf_load_tinytuya($path, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_conf_error => 'c_tuya_conf_error'] => ['opaque', 'opaque*'] => 'sint32');

# why the file was not read: the code, and the words into *out
sub tuya_conf_error {
    my ($conf) = @_;
    my $_out;
    my $r = c_tuya_conf_error($conf, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_conf_get => 'c_tuya_conf_get'] => ['opaque', 'string', 'string', 'opaque*'] => 'sint32');

# the value of KEY in [TABLE], into *out
sub tuya_conf_get {
    my ($conf, $table, $key) = @_;
    my $_out;
    my $r = c_tuya_conf_get($conf, $table, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_conf_set => 'c_tuya_conf_set'] => ['string', 'string', 'string', 'string'] => 'sint32');

# write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
sub tuya_conf_set {
    my ($path, $table, $key, $value) = @_;
    my $r = c_tuya_conf_set($path, $table, $key, $value);
    return ($r);
}

$ffi->attach([tuya_conf_free => 'c_tuya_conf_free'] => ['opaque'] => 'void');

# free the handle
sub tuya_conf_free {
    my ($conf) = @_;
    c_tuya_conf_free($conf);
    return;
}

# ---- Models and entities ----

$ffi->attach([tuya_model_count => 'c_tuya_model_count'] => [] => 'sint32');

# how many models there are
sub tuya_model_count {
    my $r = c_tuya_model_count();
    return ($r);
}

$ffi->attach([tuya_model_at => 'c_tuya_model_at'] => ['sint32', 'opaque*'] => 'sint32');

# the stem of the Ith model (0 up, in the order of the stems), into *out
sub tuya_model_at {
    my ($i) = @_;
    my $_out;
    my $r = c_tuya_model_at($i, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_model_for_product => 'c_tuya_model_for_product'] => ['string', 'sint32', 'opaque*'] => 'sint32');

# the stem of the Ith model that lists the product id (run-time models first), into *out
sub tuya_model_for_product {
    my ($product_id, $i) = @_;
    my $_out;
    my $r = c_tuya_model_for_product($product_id, $i, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_model_info => 'c_tuya_model_info'] => ['string', 'string', 'opaque*'] => 'sint32');

# a fact about the model of STEM, into *out
sub tuya_model_info {
    my ($stem, $key) = @_;
    my $_out;
    my $r = c_tuya_model_info($stem, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_model_load => 'c_tuya_model_load'] => ['string'] => 'sint32');

# load the models of a .device file, or of every one in a directory, over those held: how many
sub tuya_model_load {
    my ($path) = @_;
    my $r = c_tuya_model_load($path);
    return ($r);
}

$ffi->attach([tuya_model_error => 'c_tuya_model_error'] => ['opaque*'] => 'sint32');

# what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
sub tuya_model_error {
    my $_out;
    my $r = c_tuya_model_error(\$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_set_model => 'c_tuya_set_model'] => ['opaque', 'string'] => 'sint32');

# set a device's model, by stem or product id
sub tuya_set_model {
    my ($dev, $stem_or_product) = @_;
    my $r = c_tuya_set_model($dev, $stem_or_product);
    return ($r);
}

$ffi->attach([tuya_match_model => 'c_tuya_match_model'] => ['opaque', 'string', 'opaque*'] => 'sint32');

# the stem of the model a product id would get on this device, into *out
sub tuya_match_model {
    my ($dev, $product_id) = @_;
    my $_out;
    my $r = c_tuya_match_model($dev, $product_id, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_device_model => 'c_tuya_device_model'] => ['opaque', 'opaque*'] => 'sint32');

# the stem of a device's model, into *out
sub tuya_device_model {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_device_model($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_entity_count => 'c_tuya_entity_count'] => ['opaque'] => 'sint32');

# how many entities a device's model has
sub tuya_entity_count {
    my ($dev) = @_;
    my $r = c_tuya_entity_count($dev);
    return ($r);
}

$ffi->attach([tuya_entity_at => 'c_tuya_entity_at'] => ['opaque', 'sint32', 'opaque*'] => 'sint32');

# the key of the Ith entity, into *out
sub tuya_entity_at {
    my ($dev, $i) = @_;
    my $_out;
    my $r = c_tuya_entity_at($dev, $i, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_entity_info => 'c_tuya_entity_info'] => ['opaque', 'string', 'string', 'opaque*'] => 'sint32');

# a fact about an entity, into *out
sub tuya_entity_info {
    my ($dev, $ent, $key) = @_;
    my $_out;
    my $r = c_tuya_entity_info($dev, $ent, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_prop_count => 'c_tuya_prop_count'] => ['opaque', 'string'] => 'sint32');

# how many properties an entity has
sub tuya_prop_count {
    my ($dev, $ent) = @_;
    my $r = c_tuya_prop_count($dev, $ent);
    return ($r);
}

$ffi->attach([tuya_prop_at => 'c_tuya_prop_at'] => ['opaque', 'string', 'sint32', 'opaque*'] => 'sint32');

# the name of the Ith property of an entity, into *out
sub tuya_prop_at {
    my ($dev, $ent, $i) = @_;
    my $_out;
    my $r = c_tuya_prop_at($dev, $ent, $i, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_prop_info => 'c_tuya_prop_info'] => ['opaque', 'string', 'string', 'string', 'opaque*'] => 'sint32');

# a fact about a property, into *out
sub tuya_prop_info {
    my ($dev, $ent, $prop, $key) = @_;
    my $_out;
    my $r = c_tuya_prop_info($dev, $ent, $prop, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_get => 'c_tuya_get'] => ['opaque', 'string', 'string', 'opaque*'] => 'sint32');

# the value of a property, into *out
sub tuya_get {
    my ($dev, $ent, $prop) = @_;
    my $_out;
    my $r = c_tuya_get($dev, $ent, $prop, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_set => 'c_tuya_set'] => ['opaque', 'string', 'string', 'string'] => 'sint32');

# set a property to a value, by the rules of the model
sub tuya_set {
    my ($dev, $ent, $prop, $value) = @_;
    my $r = c_tuya_set($dev, $ent, $prop, $value);
    return ($r);
}

$ffi->attach([tuya_set_preview => 'c_tuya_set_preview'] => ['opaque', 'string', 'string', 'string', 'opaque*'] => 'sint32');

# the ID=JSON lines tuya_set would write, into *out; writes nothing
sub tuya_set_preview {
    my ($dev, $ent, $prop, $value) = @_;
    my $_out;
    my $r = c_tuya_set_preview($dev, $ent, $prop, $value, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_entity_error => 'c_tuya_entity_error'] => ['opaque', 'opaque*'] => 'sint32');

# why the last entity call failed, into *out
sub tuya_entity_error {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_entity_error($dev, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_prop_has_value => 'c_tuya_prop_has_value'] => ['opaque', 'string', 'string'] => 'sint32');

# TUYA_OK when a property has a value now
sub tuya_prop_has_value {
    my ($dev, $ent, $prop) = @_;
    my $r = c_tuya_prop_has_value($dev, $ent, $prop);
    return ($r);
}

$ffi->attach([tuya_prop_int => 'c_tuya_prop_int'] => ['opaque', 'string', 'string'] => 'sint32');

# a property's value as an int (0 when it has none)
sub tuya_prop_int {
    my ($dev, $ent, $prop) = @_;
    my $r = c_tuya_prop_int($dev, $ent, $prop);
    return ($r);
}

$ffi->attach([tuya_prop_float => 'c_tuya_prop_float'] => ['opaque', 'string', 'string'] => 'double');

# a property's value as a double (0 when it has none)
sub tuya_prop_float {
    my ($dev, $ent, $prop) = @_;
    my $r = c_tuya_prop_float($dev, $ent, $prop);
    return ($r);
}

$ffi->attach([tuya_prop_bool => 'c_tuya_prop_bool'] => ['opaque', 'string', 'string'] => 'sint32');

# a property's value as 0 or 1 (0 when it has none)
sub tuya_prop_bool {
    my ($dev, $ent, $prop) = @_;
    my $r = c_tuya_prop_bool($dev, $ent, $prop);
    return ($r);
}

$ffi->attach([tuya_prop_set_int => 'c_tuya_prop_set_int'] => ['opaque', 'string', 'string', 'sint32'] => 'sint32');

# set a property to an int, by the rules of the model
sub tuya_prop_set_int {
    my ($dev, $ent, $prop, $value) = @_;
    my $r = c_tuya_prop_set_int($dev, $ent, $prop, $value);
    return ($r);
}

$ffi->attach([tuya_prop_set_float => 'c_tuya_prop_set_float'] => ['opaque', 'string', 'string', 'double'] => 'sint32');

# set a property to a double, by the rules of the model
sub tuya_prop_set_float {
    my ($dev, $ent, $prop, $value) = @_;
    my $r = c_tuya_prop_set_float($dev, $ent, $prop, $value);
    return ($r);
}

$ffi->attach([tuya_prop_set_bool => 'c_tuya_prop_set_bool'] => ['opaque', 'string', 'string', 'sint32'] => 'sint32');

# set a property to 0 or 1, by the rules of the model
sub tuya_prop_set_bool {
    my ($dev, $ent, $prop, $value) = @_;
    my $r = c_tuya_prop_set_bool($dev, $ent, $prop, $value);
    return ($r);
}

# ---- Device classes ----

$ffi->attach([tuya_obj_open => 'c_tuya_obj_open'] => ['opaque', 'opaque*'] => 'sint32');

# an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
sub tuya_obj_open {
    my ($dev) = @_;
    my $_out;
    my $r = c_tuya_obj_open($dev, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_obj_free => 'c_tuya_obj_free'] => ['opaque'] => 'void');

# free the handle
sub tuya_obj_free {
    my ($o) = @_;
    c_tuya_obj_free($o);
    return;
}

$ffi->attach([tuya_obj_role_dp => 'c_tuya_obj_role_dp'] => ['opaque', 'string'] => 'sint32');

# obj role dp (seatuya_class(3))
sub tuya_obj_role_dp {
    my ($o, $role) = @_;
    my $r = c_tuya_obj_role_dp($o, $role);
    return ($r);
}

$ffi->attach([tuya_obj_has_role => 'c_tuya_obj_has_role'] => ['opaque', 'string'] => 'sint32');

# obj has role (seatuya_class(3))
sub tuya_obj_has_role {
    my ($o, $role) = @_;
    my $r = c_tuya_obj_has_role($o, $role);
    return ($r);
}

$ffi->attach([tuya_is => 'c_tuya_is'] => ['opaque', 'string'] => 'sint32');

# is (seatuya_class(3))
sub tuya_is {
    my ($o, $stem) = @_;
    my $r = c_tuya_is($o, $stem);
    return ($r);
}

$ffi->attach([tuya_obj_get_num => 'c_tuya_obj_get_num'] => ['opaque', 'string'] => 'double');

# obj get num (seatuya_class(3))
sub tuya_obj_get_num {
    my ($o, $role) = @_;
    my $r = c_tuya_obj_get_num($o, $role);
    return ($r);
}

$ffi->attach([tuya_obj_get_bool => 'c_tuya_obj_get_bool'] => ['opaque', 'string'] => 'sint32');

# obj get bool (seatuya_class(3))
sub tuya_obj_get_bool {
    my ($o, $role) = @_;
    my $r = c_tuya_obj_get_bool($o, $role);
    return ($r);
}

$ffi->attach([tuya_switchable_on => 'c_tuya_switchable_on'] => ['opaque'] => 'sint32');

# switchable on (seatuya_class(3))
sub tuya_switchable_on {
    my ($o) = @_;
    my $r = c_tuya_switchable_on($o);
    return ($r);
}

$ffi->attach([tuya_switchable_off => 'c_tuya_switchable_off'] => ['opaque'] => 'sint32');

# switchable off (seatuya_class(3))
sub tuya_switchable_off {
    my ($o) = @_;
    my $r = c_tuya_switchable_off($o);
    return ($r);
}

$ffi->attach([tuya_switchable_toggle => 'c_tuya_switchable_toggle'] => ['opaque'] => 'sint32');

# switchable toggle (seatuya_class(3))
sub tuya_switchable_toggle {
    my ($o) = @_;
    my $r = c_tuya_switchable_toggle($o);
    return ($r);
}

$ffi->attach([tuya_switchable_is_on => 'c_tuya_switchable_is_on'] => ['opaque'] => 'sint32');

# switchable is on (seatuya_class(3))
sub tuya_switchable_is_on {
    my ($o) = @_;
    my $r = c_tuya_switchable_is_on($o);
    return ($r);
}

$ffi->attach([tuya_dimmable_set_percent => 'c_tuya_dimmable_set_percent'] => ['opaque', 'sint32'] => 'sint32');

# dimmable set percent (seatuya_class(3))
sub tuya_dimmable_set_percent {
    my ($o, $pct) = @_;
    my $r = c_tuya_dimmable_set_percent($o, $pct);
    return ($r);
}

$ffi->attach([tuya_dimmable_get_percent => 'c_tuya_dimmable_get_percent'] => ['opaque'] => 'sint32');

# dimmable get percent (seatuya_class(3))
sub tuya_dimmable_get_percent {
    my ($o) = @_;
    my $r = c_tuya_dimmable_get_percent($o);
    return ($r);
}

$ffi->attach([tuya_mode_set => 'c_tuya_mode_set'] => ['opaque', 'string', 'string'] => 'sint32');

# mode set (seatuya_class(3))
sub tuya_mode_set {
    my ($o, $role, $mode) = @_;
    my $r = c_tuya_mode_set($o, $role, $mode);
    return ($r);
}

$ffi->attach([tuya_climate_set_temp => 'c_tuya_climate_set_temp'] => ['opaque', 'double'] => 'sint32');

# climate set temp (seatuya_class(3))
sub tuya_climate_set_temp {
    my ($o, $celsius) = @_;
    my $r = c_tuya_climate_set_temp($o, $celsius);
    return ($r);
}

$ffi->attach([tuya_climate_get_temp => 'c_tuya_climate_get_temp'] => ['opaque'] => 'double');

# climate get temp (seatuya_class(3))
sub tuya_climate_get_temp {
    my ($o) = @_;
    my $r = c_tuya_climate_get_temp($o);
    return ($r);
}

$ffi->attach([tuya_climate_set_mode => 'c_tuya_climate_set_mode'] => ['opaque', 'string'] => 'sint32');

# climate set mode (seatuya_class(3))
sub tuya_climate_set_mode {
    my ($o, $mode) = @_;
    my $r = c_tuya_climate_set_mode($o, $mode);
    return ($r);
}

$ffi->attach([tuya_climate_set_preset => 'c_tuya_climate_set_preset'] => ['opaque', 'string'] => 'sint32');

# climate set preset (seatuya_class(3))
sub tuya_climate_set_preset {
    my ($o, $preset) = @_;
    my $r = c_tuya_climate_set_preset($o, $preset);
    return ($r);
}

$ffi->attach([tuya_bulb_on => 'c_tuya_bulb_on'] => ['opaque'] => 'sint32');

# bulb on (seatuya_class(3))
sub tuya_bulb_on {
    my ($o) = @_;
    my $r = c_tuya_bulb_on($o);
    return ($r);
}

$ffi->attach([tuya_bulb_off => 'c_tuya_bulb_off'] => ['opaque'] => 'sint32');

# bulb off (seatuya_class(3))
sub tuya_bulb_off {
    my ($o) = @_;
    my $r = c_tuya_bulb_off($o);
    return ($r);
}

$ffi->attach([tuya_bulb_set_brightness => 'c_tuya_bulb_set_brightness'] => ['opaque', 'sint32'] => 'sint32');

# bulb set brightness (seatuya_class(3))
sub tuya_bulb_set_brightness {
    my ($o, $pct) = @_;
    my $r = c_tuya_bulb_set_brightness($o, $pct);
    return ($r);
}

$ffi->attach([tuya_bulb_set_color_temp => 'c_tuya_bulb_set_color_temp'] => ['opaque', 'sint32'] => 'sint32');

# bulb set color temp (seatuya_class(3))
sub tuya_bulb_set_color_temp {
    my ($o, $pct) = @_;
    my $r = c_tuya_bulb_set_color_temp($o, $pct);
    return ($r);
}

$ffi->attach([tuya_outlet_on => 'c_tuya_outlet_on'] => ['opaque'] => 'sint32');

# outlet on (seatuya_class(3))
sub tuya_outlet_on {
    my ($o) = @_;
    my $r = c_tuya_outlet_on($o);
    return ($r);
}

$ffi->attach([tuya_outlet_off => 'c_tuya_outlet_off'] => ['opaque'] => 'sint32');

# outlet off (seatuya_class(3))
sub tuya_outlet_off {
    my ($o) = @_;
    my $r = c_tuya_outlet_off($o);
    return ($r);
}

$ffi->attach([tuya_outlet_power_w => 'c_tuya_outlet_power_w'] => ['opaque'] => 'double');

# outlet power w (seatuya_class(3))
sub tuya_outlet_power_w {
    my ($o) = @_;
    my $r = c_tuya_outlet_power_w($o);
    return ($r);
}

$ffi->attach([tuya_outlet_energy_kwh => 'c_tuya_outlet_energy_kwh'] => ['opaque'] => 'double');

# outlet energy kwh (seatuya_class(3))
sub tuya_outlet_energy_kwh {
    my ($o) = @_;
    my $r = c_tuya_outlet_energy_kwh($o);
    return ($r);
}

$ffi->attach([tuya_cover_open => 'c_tuya_cover_open'] => ['opaque'] => 'sint32');

# cover open (seatuya_class(3))
sub tuya_cover_open {
    my ($o) = @_;
    my $r = c_tuya_cover_open($o);
    return ($r);
}

$ffi->attach([tuya_cover_close => 'c_tuya_cover_close'] => ['opaque'] => 'sint32');

# cover close (seatuya_class(3))
sub tuya_cover_close {
    my ($o) = @_;
    my $r = c_tuya_cover_close($o);
    return ($r);
}

$ffi->attach([tuya_cover_stop => 'c_tuya_cover_stop'] => ['opaque'] => 'sint32');

# cover stop (seatuya_class(3))
sub tuya_cover_stop {
    my ($o) = @_;
    my $r = c_tuya_cover_stop($o);
    return ($r);
}

$ffi->attach([tuya_cover_set_position => 'c_tuya_cover_set_position'] => ['opaque', 'sint32'] => 'sint32');

# cover set position (seatuya_class(3))
sub tuya_cover_set_position {
    my ($o, $pct) = @_;
    my $r = c_tuya_cover_set_position($o, $pct);
    return ($r);
}

$ffi->attach([tuya_cover_get_position => 'c_tuya_cover_get_position'] => ['opaque'] => 'sint32');

# cover get position (seatuya_class(3))
sub tuya_cover_get_position {
    my ($o) = @_;
    my $r = c_tuya_cover_get_position($o);
    return ($r);
}

$ffi->attach([tuya_fan_on => 'c_tuya_fan_on'] => ['opaque'] => 'sint32');

# fan on (seatuya_class(3))
sub tuya_fan_on {
    my ($o) = @_;
    my $r = c_tuya_fan_on($o);
    return ($r);
}

$ffi->attach([tuya_fan_off => 'c_tuya_fan_off'] => ['opaque'] => 'sint32');

# fan off (seatuya_class(3))
sub tuya_fan_off {
    my ($o) = @_;
    my $r = c_tuya_fan_off($o);
    return ($r);
}

$ffi->attach([tuya_fan_set_speed => 'c_tuya_fan_set_speed'] => ['opaque', 'sint32'] => 'sint32');

# fan set speed (seatuya_class(3))
sub tuya_fan_set_speed {
    my ($o, $pct) = @_;
    my $r = c_tuya_fan_set_speed($o, $pct);
    return ($r);
}

$ffi->attach([tuya_fan_set_preset => 'c_tuya_fan_set_preset'] => ['opaque', 'string'] => 'sint32');

# fan set preset (seatuya_class(3))
sub tuya_fan_set_preset {
    my ($o, $preset) = @_;
    my $r = c_tuya_fan_set_preset($o, $preset);
    return ($r);
}

$ffi->attach([tuya_humidifier_on => 'c_tuya_humidifier_on'] => ['opaque'] => 'sint32');

# humidifier on (seatuya_class(3))
sub tuya_humidifier_on {
    my ($o) = @_;
    my $r = c_tuya_humidifier_on($o);
    return ($r);
}

$ffi->attach([tuya_humidifier_off => 'c_tuya_humidifier_off'] => ['opaque'] => 'sint32');

# humidifier off (seatuya_class(3))
sub tuya_humidifier_off {
    my ($o) = @_;
    my $r = c_tuya_humidifier_off($o);
    return ($r);
}

$ffi->attach([tuya_humidifier_set_target => 'c_tuya_humidifier_set_target'] => ['opaque', 'sint32'] => 'sint32');

# humidifier set target (seatuya_class(3))
sub tuya_humidifier_set_target {
    my ($o, $rh) = @_;
    my $r = c_tuya_humidifier_set_target($o, $rh);
    return ($r);
}

$ffi->attach([tuya_humidifier_set_mode => 'c_tuya_humidifier_set_mode'] => ['opaque', 'string'] => 'sint32');

# humidifier set mode (seatuya_class(3))
sub tuya_humidifier_set_mode {
    my ($o, $mode) = @_;
    my $r = c_tuya_humidifier_set_mode($o, $mode);
    return ($r);
}

$ffi->attach([tuya_vacuum_start => 'c_tuya_vacuum_start'] => ['opaque'] => 'sint32');

# vacuum start (seatuya_class(3))
sub tuya_vacuum_start {
    my ($o) = @_;
    my $r = c_tuya_vacuum_start($o);
    return ($r);
}

$ffi->attach([tuya_vacuum_stop => 'c_tuya_vacuum_stop'] => ['opaque'] => 'sint32');

# vacuum stop (seatuya_class(3))
sub tuya_vacuum_stop {
    my ($o) = @_;
    my $r = c_tuya_vacuum_stop($o);
    return ($r);
}

$ffi->attach([tuya_vacuum_return_to_base => 'c_tuya_vacuum_return_to_base'] => ['opaque'] => 'sint32');

# vacuum return to base (seatuya_class(3))
sub tuya_vacuum_return_to_base {
    my ($o) = @_;
    my $r = c_tuya_vacuum_return_to_base($o);
    return ($r);
}

$ffi->attach([tuya_lock_unlock => 'c_tuya_lock_unlock'] => ['opaque'] => 'sint32');

# lock unlock (seatuya_class(3))
sub tuya_lock_unlock {
    my ($o) = @_;
    my $r = c_tuya_lock_unlock($o);
    return ($r);
}

$ffi->attach([tuya_lock_is_locked => 'c_tuya_lock_is_locked'] => ['opaque'] => 'sint32');

# lock is locked (seatuya_class(3))
sub tuya_lock_is_locked {
    my ($o) = @_;
    my $r = c_tuya_lock_is_locked($o);
    return ($r);
}

$ffi->attach([tuya_water_heater_on => 'c_tuya_water_heater_on'] => ['opaque'] => 'sint32');

# water heater on (seatuya_class(3))
sub tuya_water_heater_on {
    my ($o) = @_;
    my $r = c_tuya_water_heater_on($o);
    return ($r);
}

$ffi->attach([tuya_water_heater_off => 'c_tuya_water_heater_off'] => ['opaque'] => 'sint32');

# water heater off (seatuya_class(3))
sub tuya_water_heater_off {
    my ($o) = @_;
    my $r = c_tuya_water_heater_off($o);
    return ($r);
}

$ffi->attach([tuya_water_heater_set_temp => 'c_tuya_water_heater_set_temp'] => ['opaque', 'double'] => 'sint32');

# water heater set temp (seatuya_class(3))
sub tuya_water_heater_set_temp {
    my ($o, $celsius) = @_;
    my $r = c_tuya_water_heater_set_temp($o, $celsius);
    return ($r);
}

$ffi->attach([tuya_water_heater_get_temp => 'c_tuya_water_heater_get_temp'] => ['opaque'] => 'double');

# water heater get temp (seatuya_class(3))
sub tuya_water_heater_get_temp {
    my ($o) = @_;
    my $r = c_tuya_water_heater_get_temp($o);
    return ($r);
}

$ffi->attach([tuya_valve_open => 'c_tuya_valve_open'] => ['opaque'] => 'sint32');

# valve open (seatuya_class(3))
sub tuya_valve_open {
    my ($o) = @_;
    my $r = c_tuya_valve_open($o);
    return ($r);
}

$ffi->attach([tuya_valve_close => 'c_tuya_valve_close'] => ['opaque'] => 'sint32');

# valve close (seatuya_class(3))
sub tuya_valve_close {
    my ($o) = @_;
    my $r = c_tuya_valve_close($o);
    return ($r);
}

$ffi->attach([tuya_siren_on => 'c_tuya_siren_on'] => ['opaque'] => 'sint32');

# siren on (seatuya_class(3))
sub tuya_siren_on {
    my ($o) = @_;
    my $r = c_tuya_siren_on($o);
    return ($r);
}

$ffi->attach([tuya_siren_off => 'c_tuya_siren_off'] => ['opaque'] => 'sint32');

# siren off (seatuya_class(3))
sub tuya_siren_off {
    my ($o) = @_;
    my $r = c_tuya_siren_off($o);
    return ($r);
}

$ffi->attach([tuya_siren_set_volume => 'c_tuya_siren_set_volume'] => ['opaque', 'sint32'] => 'sint32');

# siren set volume (seatuya_class(3))
sub tuya_siren_set_volume {
    my ($o, $pct) = @_;
    my $r = c_tuya_siren_set_volume($o, $pct);
    return ($r);
}

$ffi->attach([tuya_siren_set_tone => 'c_tuya_siren_set_tone'] => ['opaque', 'string'] => 'sint32');

# siren set tone (seatuya_class(3))
sub tuya_siren_set_tone {
    my ($o, $tone) = @_;
    my $r = c_tuya_siren_set_tone($o, $tone);
    return ($r);
}

# ---- The Tuya cloud ----

$ffi->attach([tuya_cloud_new => 'c_tuya_cloud_new'] => ['string', 'string', 'string', 'opaque*'] => 'sint32');

# a client of the Tuya cloud's OpenAPI, a handle into *out
sub tuya_cloud_new {
    my ($region, $key, $secret) = @_;
    my $_out;
    my $r = c_tuya_cloud_new($region, $key, $secret, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_cloud_free => 'c_tuya_cloud_free'] => ['opaque'] => 'void');

# free the handle
sub tuya_cloud_free {
    my ($c) = @_;
    c_tuya_cloud_free($c);
    return;
}

$ffi->attach([tuya_cloud_use_https => 'c_tuya_cloud_use_https'] => ['opaque'] => 'sint32');

# use the HTTPS transport of libseatuya_cloud
sub tuya_cloud_use_https {
    my ($c) = @_;
    my $r = c_tuya_cloud_use_https($c);
    return ($r);
}

$ffi->attach([tuya_cloud_call => 'c_tuya_cloud_call'] => ['opaque', 'string', 'string', 'string', 'opaque*'] => 'sint32');

# a signed call of the OpenAPI, the result as JSON into *out
sub tuya_cloud_call {
    my ($c, $method, $path, $body) = @_;
    my $_out;
    my $r = c_tuya_cloud_call($c, $method, $path, $body, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_cloud_device_info => 'c_tuya_cloud_device_info'] => ['opaque', 'string', 'string', 'opaque*'] => 'sint32');

# a fact of a device (local_key, name, ...) into *out
sub tuya_cloud_device_info {
    my ($c, $device_id, $key) = @_;
    my $_out;
    my $r = c_tuya_cloud_device_info($c, $device_id, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_cloud_devices => 'c_tuya_cloud_devices'] => ['opaque', 'string'] => 'sint32');

# the devices of the account of a device: how many, or a negative code
sub tuya_cloud_devices {
    my ($c, $device_id) = @_;
    my $r = c_tuya_cloud_devices($c, $device_id);
    return ($r);
}

$ffi->attach([tuya_cloud_device_at => 'c_tuya_cloud_device_at'] => ['opaque', 'sint32', 'string', 'opaque*'] => 'sint32');

# a fact of the I-th device listed by tuya_cloud_devices into *out
sub tuya_cloud_device_at {
    my ($c, $i, $key) = @_;
    my $_out;
    my $r = c_tuya_cloud_device_at($c, $i, $key, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_cloud_thing_model => 'c_tuya_cloud_thing_model'] => ['opaque', 'string', 'opaque*'] => 'sint32');

# a device's thing model, as JSON text into *out
sub tuya_cloud_thing_model {
    my ($c, $device_id) = @_;
    my $_out;
    my $r = c_tuya_cloud_thing_model($c, $device_id, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_thing2dev => 'c_tuya_thing2dev'] => ['opaque', 'string', 'string', 'string', 'opaque*'] => 'sint32');

# a thing model to the text of a .device file into *out
sub tuya_thing2dev {
    my ($c, $model_json, $product_id, $product_name) = @_;
    my $_out;
    my $r = c_tuya_thing2dev($c, $model_json, $product_id, $product_name, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_cloud_error => 'c_tuya_cloud_error'] => ['opaque', 'opaque*'] => 'sint32');

# why the last call failed: the code, and the words into *out
sub tuya_cloud_error {
    my ($c) = @_;
    my $_out;
    my $r = c_tuya_cloud_error($c, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_report_make => 'c_tuya_report_make'] => ['opaque', 'string', 'opaque*'] => 'sint32');

# make the report of a device product, the text of its .device into *out
sub tuya_report_make {
    my ($c, $device_id) = @_;
    my $_out;
    my $r = c_tuya_report_make($c, $device_id, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_report_install => 'c_tuya_report_install'] => ['opaque', 'opaque*'] => 'sint32');

# write the report made where tuya_model_load finds it, the path into *out
sub tuya_report_install {
    my ($c) = @_;
    my $_out;
    my $r = c_tuya_report_install($c, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

$ffi->attach([tuya_report_state => 'c_tuya_report_state'] => ['opaque', 'string'] => 'sint32');

# the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
sub tuya_report_state {
    my ($c, $product_id) = @_;
    my $r = c_tuya_report_state($c, $product_id);
    return ($r);
}

$ffi->attach([tuya_report_answer => 'c_tuya_report_answer'] => ['opaque', 'sint32'] => 'sint32');

# record the user's answer (1 yes, 0 no) for the report last made
sub tuya_report_answer {
    my ($c, $yes) = @_;
    my $r = c_tuya_report_answer($c, $yes);
    return ($r);
}

$ffi->attach([tuya_report_send => 'c_tuya_report_send'] => ['opaque', 'string'] => 'sint32');

# send the kept report of a product after a yes
sub tuya_report_send {
    my ($c, $product_id) = @_;
    my $r = c_tuya_report_send($c, $product_id);
    return ($r);
}

$ffi->attach([tuya_report_set_url => 'c_tuya_report_set_url'] => ['opaque', 'string'] => 'sint32');

# the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
sub tuya_report_set_url {
    my ($c, $url) = @_;
    my $r = c_tuya_report_set_url($c, $url);
    return ($r);
}

$ffi->attach([tuya_report_url => 'c_tuya_report_url'] => ['opaque', 'opaque*'] => 'sint32');

# the address reports go to, into *out (empty when there is none)
sub tuya_report_url {
    my ($c) = @_;
    my $_out;
    my $r = c_tuya_report_url($c, \$_out);
    return ($r, (defined $_out ? $ffi->cast('opaque', 'string', $_out) : undef));
}

1;
