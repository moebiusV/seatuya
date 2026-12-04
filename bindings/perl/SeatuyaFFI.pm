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
$ffi->lib($ENV{SEATUYA_LIB} || $ffi->find_lib(lib => 'seatuya') || 'libseatuya.so.0');

# the closures set, kept while they are
our %CALLBACKS;

# the calls whose string the caller frees
our %CALLER = map { $_ => 1 } qw(
    tuya_decode_message
    tuya_generate_payload
    tuya_set_value_bool
    tuya_set_value_int
    tuya_set_value_string
    tuya_set_value_float
    tuya_turn_on
    tuya_turn_off
    tuya_status
    tuya_heartbeat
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

use constant TUYA_RECOMMENDED_BUFSIZE => 1024;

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

# a string the caller frees: copied, then freed
sub _take {
    my ($p) = @_;
    return undef unless defined $p;
    my $s = $ffi->cast('opaque' => 'string', $p);
    c_tuya_free_string($p);
    return $s;
}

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

# ---- Tuya command types ----

# ---- Protocol versions ----

# ---- Session state ----

# ---- Socket state ----

# ---- Opaque device handle ----

# ---- Lifecycle ----

$ffi->attach([tuya_create => 'c_tuya_create'] => ['string', 'string', 'string', 'string'] => 'opaque');

# a handle for a device, connected and its session negotiated
# Deprecated: use tuya_open.
sub tuya_create {
    my ($device_id, $address, $local_key, $version) = @_;
    my $r = c_tuya_create($device_id, $address, $local_key, $version);
    return ($r);
}

$ffi->attach([tuya_alloc => 'c_tuya_alloc'] => ['string'] => 'opaque');

# a handle for a device that speaks VERSION, not connected
# Deprecated: use tuya_new.
sub tuya_alloc {
    my ($version) = @_;
    my $r = c_tuya_alloc($version);
    return ($r);
}

$ffi->attach([tuya_destroy => 'c_tuya_destroy'] => ['opaque'] => 'void');

# disconnect and free the handle
# Deprecated: use tuya_free.
sub tuya_destroy {
    my ($dev) = @_;
    c_tuya_destroy($dev);
    return;
}

# ---- Credentials ----

$ffi->attach([tuya_set_credentials => 'c_tuya_set_credentials'] => ['opaque', 'string', 'string'] => 'sint32');

# set the device id and local key
sub tuya_set_credentials {
    my ($dev, $device_id, $local_key) = @_;
    my $r = c_tuya_set_credentials($dev, $device_id, $local_key);
    return ($r);
}

$ffi->attach([tuya_get_device_id => 'c_tuya_get_device_id'] => ['opaque'] => 'string');

# the device id set
# Deprecated: use tuya_device_id.
sub tuya_get_device_id {
    my ($dev) = @_;
    my $r = c_tuya_get_device_id($dev);
    return ($r);
}

$ffi->attach([tuya_get_local_key => 'c_tuya_get_local_key'] => ['opaque'] => 'string');

# the local key set
# Deprecated: use tuya_local_key.
sub tuya_get_local_key {
    my ($dev) = @_;
    my $r = c_tuya_get_local_key($dev);
    return ($r);
}

$ffi->attach([tuya_get_ip => 'c_tuya_get_ip'] => ['opaque'] => 'string');

# the address connected to
# Deprecated: use tuya_host.
sub tuya_get_ip {
    my ($dev) = @_;
    my $r = c_tuya_get_ip($dev);
    return ($r);
}

# ---- Connection ----

$ffi->attach([tuya_connect => 'c_tuya_connect'] => ['opaque', 'string'] => 'bool');

# connect to the device at HOSTNAME, port 6668
# Deprecated: use tuya_connect_port.
sub tuya_connect {
    my ($dev, $hostname) = @_;
    my $r = c_tuya_connect($dev, $hostname);
    return ($r);
}

$ffi->attach([tuya_disconnect => 'c_tuya_disconnect'] => ['opaque'] => 'void');

# close the connection
sub tuya_disconnect {
    my ($dev) = @_;
    c_tuya_disconnect($dev);
    return;
}

$ffi->attach([tuya_is_connected => 'c_tuya_is_connected'] => ['opaque'] => 'bool');

# whether it is connected
# Deprecated: use tuya_fd, -1 when not connected.
sub tuya_is_connected {
    my ($dev) = @_;
    my $r = c_tuya_is_connected($dev);
    return ($r);
}

$ffi->attach([tuya_reconnect => 'c_tuya_reconnect'] => ['opaque'] => 'bool');

# connect again, and negotiate the session again in 3.4 and 3.5
# Deprecated: use tuya_reconnect_rc.
sub tuya_reconnect {
    my ($dev) = @_;
    my $r = c_tuya_reconnect($dev);
    return ($r);
}

$ffi->attach([tuya_set_retry_limit => 'c_tuya_set_retry_limit'] => ['opaque', 'sint32'] => 'void');

# how many times a round trip retries
# Deprecated: use tuya_set_retry.
sub tuya_set_retry_limit {
    my ($dev, $limit) = @_;
    c_tuya_set_retry_limit($dev, $limit);
    return;
}

$ffi->attach([tuya_set_retry_delay => 'c_tuya_set_retry_delay'] => ['opaque', 'sint32'] => 'void');

# the milliseconds between retries
# Deprecated: use tuya_set_retry.
sub tuya_set_retry_delay {
    my ($dev, $delay_ms) = @_;
    c_tuya_set_retry_delay($dev, $delay_ms);
    return;
}

$ffi->attach([tuya_get_retry_limit => 'c_tuya_get_retry_limit'] => ['opaque'] => 'sint32');

# how many times a round trip retries
# Deprecated: use tuya_retry_limit.
sub tuya_get_retry_limit {
    my ($dev) = @_;
    my $r = c_tuya_get_retry_limit($dev);
    return ($r);
}

$ffi->attach([tuya_get_retry_delay => 'c_tuya_get_retry_delay'] => ['opaque'] => 'sint32');

# the milliseconds between retries
# Deprecated: use tuya_retry_delay.
sub tuya_get_retry_delay {
    my ($dev) = @_;
    my $r = c_tuya_get_retry_delay($dev);
    return ($r);
}

# ---- Session negotiation (required for protocol 3.4+) ----

$ffi->attach([tuya_negotiate_session => 'c_tuya_negotiate_session'] => ['opaque', 'string'] => 'bool');

# negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)
# Deprecated: tuya_connect_port negotiates.
sub tuya_negotiate_session {
    my ($dev, $local_key) = @_;
    my $r = c_tuya_negotiate_session($dev, $local_key);
    return ($r);
}

$ffi->attach([tuya_negotiate_session_start => 'c_tuya_negotiate_session_start'] => ['opaque', 'string'] => 'bool');

# send the first message of the negotiation
# Deprecated: tuya_connect_port negotiates.
sub tuya_negotiate_session_start {
    my ($dev, $local_key) = @_;
    my $r = c_tuya_negotiate_session_start($dev, $local_key);
    return ($r);
}

$ffi->attach([tuya_negotiate_session_finalize => 'c_tuya_negotiate_session_finalize'] => ['opaque', 'opaque', 'sint32', 'string'] => 'bool');

# finish the negotiation with the device's answer
# Deprecated: tuya_connect_port negotiates.
sub tuya_negotiate_session_finalize {
    my ($dev, $buf, $local_key) = @_;
    my $_buf_s = "" . ($buf // "");
    my ($_buf_p, $_buf_len) = scalar_to_buffer($_buf_s);
    my $r = c_tuya_negotiate_session_finalize($dev, $_buf_p, $_buf_len, $local_key);
    return ($r);
}

# ---- State queries ----

$ffi->attach([tuya_get_protocol => 'c_tuya_get_protocol'] => ['opaque'] => 'sint32');

# the protocol version
# Deprecated: use tuya_protocol.
sub tuya_get_protocol {
    my ($dev) = @_;
    my $r = c_tuya_get_protocol($dev);
    return ($r);
}

$ffi->attach([tuya_get_session_state => 'c_tuya_get_session_state'] => ['opaque'] => 'sint32');

# the state of the session
# Deprecated: use tuya_session.
sub tuya_get_session_state {
    my ($dev) = @_;
    my $r = c_tuya_get_session_state($dev);
    return ($r);
}

$ffi->attach([tuya_get_socket_state => 'c_tuya_get_socket_state'] => ['opaque'] => 'sint32');

# the state of the connection
# Deprecated: use tuya_socket.
sub tuya_get_socket_state {
    my ($dev) = @_;
    my $r = c_tuya_get_socket_state($dev);
    return ($r);
}

$ffi->attach([tuya_get_last_error => 'c_tuya_get_last_error'] => ['opaque'] => 'sint32');

# the last error of the connection, an errno value
# Deprecated: use tuya_errno.
sub tuya_get_last_error {
    my ($dev) = @_;
    my $r = c_tuya_get_last_error($dev);
    return ($r);
}

$ffi->attach([tuya_errno => 'c_tuya_errno'] => ['opaque'] => 'sint32');

# the status code of the handle's last failing call, TUYA_OK when it succeeded
sub tuya_errno {
    my ($dev) = @_;
    my $r = c_tuya_errno($dev);
    return ($r);
}

# ---- Async mode ----

$ffi->attach([tuya_set_async_mode => 'c_tuya_set_async_mode'] => ['opaque', 'bool'] => 'void');

# make receives return at once when nothing is waiting
# Deprecated: use tuya_set_nonblocking.
sub tuya_set_async_mode {
    my ($dev, $async) = @_;
    c_tuya_set_async_mode($dev, $async);
    return;
}

$ffi->attach([tuya_is_socket_readable => 'c_tuya_is_socket_readable'] => ['opaque'] => 'bool');

# whether something is waiting to be read
# Deprecated: use tuya_readable.
sub tuya_is_socket_readable {
    my ($dev) = @_;
    my $r = c_tuya_is_socket_readable($dev);
    return ($r);
}

$ffi->attach([tuya_is_socket_writable => 'c_tuya_is_socket_writable'] => ['opaque'] => 'bool');

# whether the connection can be written
# Deprecated: use tuya_writable.
sub tuya_is_socket_writable {
    my ($dev) = @_;
    my $r = c_tuya_is_socket_writable($dev);
    return ($r);
}

$ffi->attach([tuya_set_session_ready => 'c_tuya_set_session_ready'] => ['opaque'] => 'bool');

# mark the session ready (async use, 3.4 and 3.5)
# Deprecated: tuya_connect_port makes the session ready.
sub tuya_set_session_ready {
    my ($dev) = @_;
    my $r = c_tuya_set_session_ready($dev);
    return ($r);
}

# ---- Message building and decoding ----

$ffi->attach([tuya_build_message => 'c_tuya_build_message'] => ['opaque', 'opaque', 'sint32', 'string', 'string'] => 'sint32');

# a frame for CMD carrying PAYLOAD, into BUF
# Deprecated: use tuya_frame_build.
sub tuya_build_message {
    my ($dev, $cmd, $payload, $key) = @_;
    my $_buf = "\0" x 1024;
    my ($_buf_p) = scalar_to_buffer($_buf);
    my $r = c_tuya_build_message($dev, $_buf_p, $cmd, $payload, $key);
    return ($r, $r > 0 ? substr($_buf, 0, $r) : '');
}

$ffi->attach([tuya_decode_message => 'c_tuya_decode_message'] => ['opaque', 'opaque', 'sint32', 'string'] => 'opaque');

# the payload of the frames in BUF
# Deprecated: use tuya_frame_decode.
sub tuya_decode_message {
    my ($dev, $buf, $key) = @_;
    my $_buf_s = "" . ($buf // "");
    my ($_buf_p, $_buf_len) = scalar_to_buffer($_buf_s);
    my $r = c_tuya_decode_message($dev, $_buf_p, $_buf_len, $key);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_generate_payload => 'c_tuya_generate_payload'] => ['opaque', 'sint32', 'string', 'string'] => 'opaque');

# the JSON payload of CMD for a device
# Deprecated: use tuya_frame_build with a NULL payload.
sub tuya_generate_payload {
    my ($dev, $cmd, $device_id, $datapoints) = @_;
    my $r = c_tuya_generate_payload($dev, $cmd, $device_id, $datapoints);
    $r = _take($r);
    return ($r);
}

# ---- Raw send/receive ----

$ffi->attach([tuya_send => 'c_tuya_send'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# send bytes as they are
# Deprecated: use tuya_send_raw.
sub tuya_send {
    my ($dev, $buf) = @_;
    my $_buf_s = "" . ($buf // "");
    my ($_buf_p, $_buf_len) = scalar_to_buffer($_buf_s);
    my $r = c_tuya_send($dev, $_buf_p, $_buf_len);
    return ($r);
}

$ffi->attach([tuya_receive => 'c_tuya_receive'] => ['opaque', 'opaque', 'sint32', 'sint32'] => 'sint32');

# receive bytes as they come
# Deprecated: use tuya_recv_frame.
sub tuya_receive {
    my ($dev, $maxsize, $minsize) = @_;
    $maxsize //= 4096;
    my $_buf_size = $maxsize > 1 ? $maxsize : 1;
    my $_buf = "\0" x $_buf_size;
    my ($_buf_p) = scalar_to_buffer($_buf);
    my $r = c_tuya_receive($dev, $_buf_p, $_buf_size, $minsize);
    return ($r, $r > 0 ? substr($_buf, 0, $r) : '');
}

# ---- High-level round-trip operations ----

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

$ffi->attach([tuya_set_value_bool => 'c_tuya_set_value_bool'] => ['opaque', 'sint32', 'bool'] => 'opaque');

# set data point DP to a boolean
# Deprecated: use tuya_set_bool.
sub tuya_set_value_bool {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_value_bool($dev, $dp, $value);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_set_value_int => 'c_tuya_set_value_int'] => ['opaque', 'sint32', 'sint32'] => 'opaque');

# set data point DP to an integer
# Deprecated: use tuya_set_int.
sub tuya_set_value_int {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_value_int($dev, $dp, $value);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_set_value_string => 'c_tuya_set_value_string'] => ['opaque', 'sint32', 'string'] => 'opaque');

# set data point DP to a string
# Deprecated: use tuya_set_str.
sub tuya_set_value_string {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_value_string($dev, $dp, $value);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_set_value_float => 'c_tuya_set_value_float'] => ['opaque', 'sint32', 'double'] => 'opaque');

# set data point DP to a number
# Deprecated: use tuya_set_double.
sub tuya_set_value_float {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_value_float($dev, $dp, $value);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_turn_on => 'c_tuya_turn_on'] => ['opaque', 'sint32'] => 'opaque');

# set the switch data point to true
# Deprecated: use tuya_set_bool.
sub tuya_turn_on {
    my ($dev, $switch_dp) = @_;
    my $r = c_tuya_turn_on($dev, $switch_dp);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_turn_off => 'c_tuya_turn_off'] => ['opaque', 'sint32'] => 'opaque');

# set the switch data point to false
# Deprecated: use tuya_set_bool.
sub tuya_turn_off {
    my ($dev, $switch_dp) = @_;
    my $r = c_tuya_turn_off($dev, $switch_dp);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_status => 'c_tuya_status'] => ['opaque'] => 'opaque');

# the device's data points
# Deprecated: use tuya_refresh and the tuya_dp_* accessors.
sub tuya_status {
    my ($dev) = @_;
    my $r = c_tuya_status($dev);
    $r = _take($r);
    return ($r);
}

$ffi->attach([tuya_heartbeat => 'c_tuya_heartbeat'] => ['opaque'] => 'opaque');

# send a heartbeat
# Deprecated: use tuya_ping.
sub tuya_heartbeat {
    my ($dev) = @_;
    my $r = c_tuya_heartbeat($dev);
    $r = _take($r);
    return ($r);
}

# ---- Memory management ----

$ffi->attach([tuya_free_string => 'c_tuya_free_string'] => ['opaque'] => 'void');

# free a string the library returned to the caller
# Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's.
sub tuya_free_string {
    my ($str) = @_;
    c_tuya_free_string($str);
    return;
}

# ---- Configuration files ----

$ffi->attach([tuya_conf_load => 'c_tuya_conf_load'] => ['string'] => 'opaque');

# read seatuya.conf at PATH
sub tuya_conf_load {
    my ($path) = @_;
    my $r = c_tuya_conf_load($path);
    return ($r);
}

$ffi->attach([tuya_conf_load_tinytuya => 'c_tuya_conf_load_tinytuya'] => ['string'] => 'opaque');

# read tinytuya.json at PATH
sub tuya_conf_load_tinytuya {
    my ($path) = @_;
    my $r = c_tuya_conf_load_tinytuya($path);
    return ($r);
}

$ffi->attach([tuya_conf_error => 'c_tuya_conf_error'] => ['opaque'] => 'string');

# why the file was not read, or NULL
sub tuya_conf_error {
    my ($conf) = @_;
    my $r = c_tuya_conf_error($conf);
    return ($r);
}

$ffi->attach([tuya_conf_get => 'c_tuya_conf_get'] => ['opaque', 'string', 'string'] => 'string');

# the value of KEY in [TABLE]
sub tuya_conf_get {
    my ($conf, $table, $key) = @_;
    my $r = c_tuya_conf_get($conf, $table, $key);
    return ($r);
}

$ffi->attach([tuya_conf_free => 'c_tuya_conf_free'] => ['opaque'] => 'void');

# free the handle
sub tuya_conf_free {
    my ($conf) = @_;
    c_tuya_conf_free($conf);
    return;
}

# ---- Constants ----

# ---- The 0.2.0 interface: rules ----

# ---- Protocol names ----

$ffi->attach([tuya_protocol_parse => 'c_tuya_protocol_parse'] => ['string', 'sint32*'] => 'sint32');

# a protocol version from its name, "3.1" to "3.5"
sub tuya_protocol_parse {
    my ($s) = @_;
    my $_out;
    my $r = c_tuya_protocol_parse($s, \$_out);
    return ($r, $_out);
}

$ffi->attach([tuya_protocol_name => 'c_tuya_protocol_name'] => ['sint32'] => 'string');

# the name of a protocol version, "3.3"
sub tuya_protocol_name {
    my ($p) = @_;
    my $r = c_tuya_protocol_name($p);
    return ($r);
}

# ---- Handles ----

$ffi->attach([tuya_new => 'c_tuya_new'] => ['opaque*', 'sint32'] => 'sint32');

# a new handle, not connected, into *out
sub tuya_new {
    my ($proto) = @_;
    my $_out;
    my $r = c_tuya_new(\$_out, $proto);
    return ($r, $_out);
}

$ffi->attach([tuya_open => 'c_tuya_open'] => ['opaque*', 'string', 'string', 'string', 'sint32'] => 'sint32');

# a new handle into *out, its credentials set, connected and negotiated
sub tuya_open {
    my ($device_id, $host, $local_key, $proto) = @_;
    my $_out;
    my $r = c_tuya_open(\$_out, $device_id, $host, $local_key, $proto);
    return ($r, $_out);
}

$ffi->attach([tuya_free => 'c_tuya_free'] => ['opaque'] => 'void');

# disconnect and free a handle
sub tuya_free {
    my ($dev) = @_;
    c_tuya_free($dev);
    return;
}

$ffi->attach([tuya_set_protocol => 'c_tuya_set_protocol'] => ['opaque', 'sint32'] => 'sint32');

# change the protocol of a handle that is not connected
sub tuya_set_protocol {
    my ($dev, $proto) = @_;
    my $r = c_tuya_set_protocol($dev, $proto);
    return ($r);
}

$ffi->attach([tuya_device_id => 'c_tuya_device_id'] => ['opaque'] => 'string');

# the device id
sub tuya_device_id {
    my ($dev) = @_;
    my $r = c_tuya_device_id($dev);
    return ($r);
}

$ffi->attach([tuya_local_key => 'c_tuya_local_key'] => ['opaque'] => 'string');

# the local key
sub tuya_local_key {
    my ($dev) = @_;
    my $r = c_tuya_local_key($dev);
    return ($r);
}

$ffi->attach([tuya_host => 'c_tuya_host'] => ['opaque'] => 'string');

# the host it connects to
sub tuya_host {
    my ($dev) = @_;
    my $r = c_tuya_host($dev);
    return ($r);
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

# ---- Connection ----

$ffi->attach([tuya_connect_port => 'c_tuya_connect_port'] => ['opaque', 'string', 'sint32'] => 'sint32');

# connect to a host and port and negotiate the session
sub tuya_connect_port {
    my ($dev, $host, $port) = @_;
    my $r = c_tuya_connect_port($dev, $host, $port);
    return ($r);
}

$ffi->attach([tuya_connect_resume => 'c_tuya_connect_resume'] => ['opaque'] => 'sint32');

# carry on a non-blocking connect
sub tuya_connect_resume {
    my ($dev) = @_;
    my $r = c_tuya_connect_resume($dev);
    return ($r);
}

$ffi->attach([tuya_reconnect_rc => 'c_tuya_reconnect_rc'] => ['opaque'] => 'sint32');

# reconnect to the same host, with a status code
sub tuya_reconnect_rc {
    my ($dev) = @_;
    my $r = c_tuya_reconnect_rc($dev);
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

# ---- Poll set (device22) ----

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

$ffi->attach([tuya_dp_str_at => 'c_tuya_dp_str_at'] => ['opaque', 'sint32'] => 'string');

# the value at position i as text
sub tuya_dp_str_at {
    my ($dev, $i) = @_;
    my $r = c_tuya_dp_str_at($dev, $i);
    return ($r);
}

$ffi->attach([tuya_status_json => 'c_tuya_status_json'] => ['opaque'] => 'string');

# the data points as the device sent them, JSON
sub tuya_status_json {
    my ($dev) = @_;
    my $r = c_tuya_status_json($dev);
    return ($r);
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

$ffi->attach([tuya_write_double => 'c_tuya_write_double'] => ['opaque', 'uint16', 'double'] => 'sint32');

# add a number with a fraction to the batch
sub tuya_write_double {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_write_double($dev, $dp, $value);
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

$ffi->attach([tuya_set_double => 'c_tuya_set_double'] => ['opaque', 'uint16', 'double'] => 'sint32');

# write one number with a fraction
sub tuya_set_double {
    my ($dev, $dp, $value) = @_;
    my $r = c_tuya_set_double($dev, $dp, $value);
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

$ffi->attach([tuya_send_raw => 'c_tuya_send_raw'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# send bytes as they are
sub tuya_send_raw {
    my ($dev, $buf) = @_;
    my $_buf_s = "" . ($buf // "");
    my ($_buf_p, $_buf_len) = scalar_to_buffer($_buf_s);
    my $r = c_tuya_send_raw($dev, $_buf_p, $_buf_len);
    return ($r);
}

$ffi->attach([tuya_recv_raw => 'c_tuya_recv_raw'] => ['opaque', 'opaque', 'sint32'] => 'sint32');

# receive what bytes there are
sub tuya_recv_raw {
    my ($dev, $cap) = @_;
    $cap //= 4096;
    my $_buf_size = $cap > 1 ? $cap : 1;
    my $_buf = "\0" x $_buf_size;
    my ($_buf_p) = scalar_to_buffer($_buf);
    my $r = c_tuya_recv_raw($dev, $_buf_p, $_buf_size);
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

1;
