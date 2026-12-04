# Seatuya.pm -- the Perl binding of libseatuya, through FFI::Platypus.
#
# The idiomatic layer, over the generated raw layer SeatuyaFFI.pm:
#
#   use Seatuya;
#   my $d = Seatuya::Device->open($device_id, '192.168.1.50', $local_key, '3.5');
#   my $dps = $d->refresh;                 # { 1 => true, 2 => 450, 3 => 'hello' }
#   $d->set(1 => Seatuya::true);           # one data point
#   $d->write({ 1 => Seatuya::true, 2 => 500 });   # several, in one frame
#   $d->close;                             # or let it go out of scope
#   my $k = Seatuya::Device->from_config('sousvide');   # from seatuya.conf
#
# A failed call dies with a Seatuya::Error, whose code is the TUYA_ERR_*
# status.  v1's functions, its constants and its Seatuya::tuya_* C
# functions keep their names and work as they did; their C calls are
# deprecated, and seatuya(3) says what replaces each.  The strings they
# return are now freed.
#
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

package Seatuya;

use strict;
use warnings;
use JSON::PP ();
use SeatuyaFFI;

our $VERSION = '0.2.0';

# booleans, as JSON::PP has them: data points read as true or false
sub true ()  { JSON::PP::true }
sub false () { JSON::PP::false }

# ---- v1 ----

# v1's Seatuya::tuya_* C functions, with the C arguments; a string the
# caller frees is copied and freed, as v1's leaked
for my $name (qw(
    tuya_version tuya_create tuya_alloc tuya_destroy tuya_set_credentials
    tuya_get_device_id tuya_get_local_key tuya_get_ip tuya_connect
    tuya_disconnect tuya_is_connected tuya_reconnect tuya_set_retry_limit
    tuya_set_retry_delay tuya_get_retry_limit tuya_get_retry_delay
    tuya_negotiate_session tuya_negotiate_session_start
    tuya_negotiate_session_finalize tuya_get_protocol tuya_get_session_state
    tuya_get_socket_state tuya_get_last_error tuya_set_async_mode
    tuya_is_socket_readable tuya_is_socket_writable tuya_set_session_ready
    tuya_build_message tuya_decode_message tuya_generate_payload tuya_send
    tuya_receive tuya_set_value_bool tuya_set_value_int tuya_set_value_string
    tuya_set_value_float tuya_turn_on tuya_turn_off tuya_status tuya_heartbeat
    tuya_set_device22 tuya_is_device22)) {
    my $c = \&{"SeatuyaFFI::c_$name"};
    no strict 'refs';
    *{"Seatuya::$name"} = $SeatuyaFFI::CALLER{$name}
        ? sub { SeatuyaFFI::_take($c->(@_)) }
        : $c;
}

# the strings v1's functions return are freed already: nothing to do
sub tuya_free_string { return }

use constant {
    CMD_CONTROL  => 7,  CMD_DP_QUERY => 10, CMD_HEART_BEAT => 9,
    CMD_CONTROL_NEW => 13, CMD_DP_QUERY_NEW => 16, CMD_STATUS => 8,
    CMD_UDP => 0, CMD_HEART_BEAT_STOP => 37,
    PROTO_V31 => 0, PROTO_V33 => 1, PROTO_V34 => 2, PROTO_V35 => 3,
    DEFAULT_PORT => 6668, BUFSIZE => 1024,
    DEFAULT_RETRY_LIMIT => 5, DEFAULT_RETRY_DELAY_MS => 100,
};

sub version { SeatuyaFFI::tuya_version() }
sub create { my ($id, $addr, $key, $ver) = @_; return SeatuyaFFI::tuya_create($id, $addr, $key, $ver) }
sub alloc { return SeatuyaFFI::tuya_alloc($_[0]) }
sub destroy { SeatuyaFFI::tuya_destroy($_[0]) }
sub set_credentials { SeatuyaFFI::tuya_set_credentials(@_) }
sub get_device_id { SeatuyaFFI::tuya_get_device_id($_[0]) }
sub get_local_key { SeatuyaFFI::tuya_get_local_key($_[0]) }
sub get_ip { SeatuyaFFI::tuya_get_ip($_[0]) }
sub connect { SeatuyaFFI::tuya_connect(@_) }
sub disconnect { SeatuyaFFI::tuya_disconnect($_[0]) }
sub is_connected { SeatuyaFFI::tuya_is_connected($_[0]) }
sub reconnect { SeatuyaFFI::tuya_reconnect($_[0]) }
sub negotiate_session { SeatuyaFFI::tuya_negotiate_session(@_) }
sub set_async_mode { SeatuyaFFI::tuya_set_async_mode(@_) }

sub set_value {
    my ($dev, $dp, $value) = @_;
    if (!defined $value) { return SeatuyaFFI::tuya_set_value_bool($dev, $dp, 0) }
    if (!ref $value) {
        return SeatuyaFFI::tuya_set_value_int($dev, $dp, $value)  if $value =~ /^-?\d+$/;
        return SeatuyaFFI::tuya_set_value_float($dev, $dp, $value) if $value =~ /^-?\d+\.?\d*$/;
        return SeatuyaFFI::tuya_set_value_string($dev, $dp, $value);
    }
    return SeatuyaFFI::tuya_set_value_bool($dev, $dp, $value ? 1 : 0);
}

sub turn_on   { SeatuyaFFI::tuya_turn_on($_[0], $_[1] // 1) }
sub turn_off  { SeatuyaFFI::tuya_turn_off($_[0], $_[1] // 1) }
sub status    { SeatuyaFFI::tuya_status($_[0]) }
sub heartbeat { SeatuyaFFI::tuya_heartbeat($_[0]) }
sub set_device22 { SeatuyaFFI::tuya_set_device22(@_) }
sub is_device22  { SeatuyaFFI::tuya_is_device22($_[0]) }

sub build_message {
    my ($dev, $cmd, $payload, $key) = @_;
    my ($n, $frame) = SeatuyaFFI::tuya_build_message($dev, $cmd, $payload, $key);
    return $n > 0 ? $frame : undef;
}

sub decode_message {
    my ($dev, $buf, $key) = @_;
    return SeatuyaFFI::tuya_decode_message($dev, $buf, $key);
}

sub send_frame { SeatuyaFFI::tuya_send($_[0], $_[1]) }

sub receive_frame {
    my ($dev, $maxsize, $minsize) = @_;
    my ($n, $frame) = SeatuyaFFI::tuya_receive($dev, $maxsize // 1024, $minsize // 0);
    return $n > 0 ? $frame : undef;
}

# ---- 0.2.0 ----

package Seatuya::Error;

use strict;
use warnings;
use overload '""' => sub { $_[0]->message }, fallback => 1;

# a failed call: code is its status, a negative TUYA_ERR_*
sub new {
    my ($class, $code, $what) = @_;
    return bless { code => $code, what => $what }, $class;
}

sub code { $_[0]{code} }

sub message {
    my ($self) = @_;
    my $msg = SeatuyaFFI::tuya_errstr($self->{code}) // "error $self->{code}";
    return defined $self->{what} ? "$self->{what}: $msg" : $msg;
}

# RC when it is not negative; else it dies
sub check {
    my ($rc, $what) = @_;
    die Seatuya::Error->new($rc, $what) if $rc < 0;
    return $rc;
}

package Seatuya::Config;

use strict;
use warnings;

# seatuya.conf (seatuya.conf(5)) at PATH (undef: the usual place), or a
# tinytuya.json; dies with the reason when it cannot
sub load {
    my ($class, $path, %opt) = @_;
    my $c = $opt{tinytuya} ? SeatuyaFFI::tuya_conf_load_tinytuya($path) : SeatuyaFFI::tuya_conf_load($path);
    die "seatuya: no memory for the configuration\n" unless defined $c;
    my $self = bless { c => $c }, $class;
    if (defined(my $err = SeatuyaFFI::tuya_conf_error($c))) {
        $self->close;
        die "$err\n";
    }
    return $self;
}

# KEY in [TABLE] (undef: tinytuya.json's top level), or undef
sub get {
    my ($self, $table, $key) = @_;
    return undef unless $self->{c};
    return SeatuyaFFI::tuya_conf_get($self->{c}, $table, $key);
}

sub close {
    my ($self) = @_;
    SeatuyaFFI::tuya_conf_free(delete $self->{c}) if $self->{c};
    return;
}

sub DESTROY { $_[0]->close }

package Seatuya::Device;

use strict;
use warnings;
use Scalar::Util qw(blessed looks_like_number);

my $check = \&Seatuya::Error::check;

# "3.5" (or a TUYA_PROTO_* value) as a TUYA_PROTO_* value
sub parse_protocol {
    my ($class, $version) = @_;
    return $version if $version =~ /^\d+$/;
    my ($rc, $p) = SeatuyaFFI::tuya_protocol_parse($version);
    $check->($rc, qq(protocol "$version"));
    return $p;
}

# a device, connected to HOST (port => 0: the default) in protocol VERSION,
# unless connect => 0; timeout_ms => MS
sub open {
    my ($class, $device_id, $host, $local_key, $version, %opt) = @_;
    my ($rc, $h) = SeatuyaFFI::tuya_new($class->parse_protocol($version // '3.3'));
    $check->($rc, 'tuya_new');
    my $self = bless { h => $h }, $class;
    eval {
        $check->(SeatuyaFFI::tuya_set_credentials($h, $device_id, $local_key), 'credentials');
        $check->(SeatuyaFFI::tuya_set_timeout($h, $opt{timeout_ms}), 'timeout') if defined $opt{timeout_ms};
        $check->(SeatuyaFFI::tuya_connect_port($h, $host, $opt{port} // 0), "connect $host")
            if $opt{connect} // 1;
        1;
    } or do {
        my $e = $@;
        $self->close;
        die $e;
    };
    return $self;
}

# the device [NAME] of seatuya.conf at PATH (undef: the usual place)
sub from_config {
    my ($class, $name, $path, %opt) = @_;
    my $c = Seatuya::Config->load($path);
    my %v = map { $_ => $c->get($name, $_) } qw(device_id ip local_key version);
    $c->close;
    my @missing = grep { !defined $v{$_} } qw(device_id ip local_key);
    die "seatuya: [$name] lacks @missing\n" if @missing;
    return $class->open($v{device_id}, $v{ip}, $v{local_key}, $v{version} // '3.3', %opt);
}

# the raw handle, for SeatuyaFFI's calls: the layers stay open
sub handle {
    my ($self) = @_;
    die "seatuya: the device is closed\n" unless defined $self->{h};
    return $self->{h};
}

# free the device; it may be called more than once
sub close {
    my ($self) = @_;
    my $h = delete $self->{h};
    return unless defined $h;
    SeatuyaFFI::tuya_set_trace($h, undef);
    SeatuyaFFI::tuya_free($h);
    return;
}

sub DESTROY { $_[0]->close }

# connection
sub reconnect { $check->(SeatuyaFFI::tuya_reconnect_rc($_[0]->handle), 'reconnect'); return }
sub disconnect { SeatuyaFFI::tuya_disconnect($_[0]->handle); return }
sub device_id { SeatuyaFFI::tuya_device_id($_[0]->handle) }
sub local_key { SeatuyaFFI::tuya_local_key($_[0]->handle) }
sub host { SeatuyaFFI::tuya_host($_[0]->handle) }
# the protocol's name, "3.5"
sub protocol { SeatuyaFFI::tuya_protocol_name(SeatuyaFFI::tuya_protocol($_[0]->handle)) }
sub session { SeatuyaFFI::tuya_session($_[0]->handle) }
sub socket { SeatuyaFFI::tuya_socket($_[0]->handle) }
# the socket, or -1
sub fd { SeatuyaFFI::tuya_fd($_[0]->handle) }
sub is_connected { $_[0]->fd >= 0 }
sub is_established { $_[0]->session == SeatuyaFFI::TUYA_SESSION_ESTABLISHED }
sub timeout_ms { SeatuyaFFI::tuya_timeout($_[0]->handle) }
sub set_timeout_ms { $check->(SeatuyaFFI::tuya_set_timeout($_[0]->handle, $_[1]), 'timeout'); return }
sub set_retry { $check->(SeatuyaFFI::tuya_set_retry($_[0]->handle, $_[1], $_[2]), 'retry'); return }

# data points: true and false are JSON::PP's; JSON comes decoded
sub _value_at {
    my ($h, $i) = @_;
    my $t = SeatuyaFFI::tuya_dp_type_at($h, $i);
    return SeatuyaFFI::tuya_dp_int_at($h, $i) ? Seatuya::true : Seatuya::false
        if $t == SeatuyaFFI::TUYA_VAL_BOOL;
    return SeatuyaFFI::tuya_dp_int_at($h, $i) if $t == SeatuyaFFI::TUYA_VAL_INT;
    return 0 + SeatuyaFFI::tuya_dp_str_at($h, $i) if $t == SeatuyaFFI::TUYA_VAL_NUMBER;
    return JSON::PP->new->allow_nonref->decode(SeatuyaFFI::tuya_dp_str_at($h, $i))
        if $t == SeatuyaFFI::TUYA_VAL_JSON;
    return SeatuyaFFI::tuya_dp_str_at($h, $i) if $t == SeatuyaFFI::TUYA_VAL_STR;
    return undef;
}

# ask the device for its data points: { dp => value }
sub refresh {
    my ($self) = @_;
    $check->(SeatuyaFFI::tuya_refresh($self->handle), 'refresh');
    return $self->dps;
}

# the data points the last exchange left: { dp => value }
sub dps {
    my ($self) = @_;
    my $h = $self->handle;
    return { map { (SeatuyaFFI::tuya_dp_id_at($h, $_) => _value_at($h, $_)) }
             0 .. SeatuyaFFI::tuya_dp_count($h) - 1 };
}

# one data point's value, or undef
sub get {
    my ($self, $dp) = @_;
    my $h = $self->handle;
    my $i = SeatuyaFFI::tuya_dp_index($h, $dp);
    return $i < 0 ? undef : _value_at($h, $i);
}

# write one data point
sub set {
    my ($self, $dp, $value) = @_;
    return $self->write({ $dp => $value });
}

# write { dp => value } in one frame, in the order of their numbers: a
# boolean (Seatuya::true, a JSON::PP boolean, \1 or \0), an integer, a
# number, or a string
sub write {
    my ($self, $values) = @_;
    my $h = $self->handle;
    $check->(SeatuyaFFI::tuya_write_begin($h), 'write');
    eval {
        for my $dp (sort { $a <=> $b } keys %$values) {
            my $v = $values->{$dp};
            my $rc;
            if (ref $v && (JSON::PP::is_bool($v) || ref $v eq 'SCALAR')) {
                $rc = SeatuyaFFI::tuya_write_bool($h, $dp, (ref $v eq 'SCALAR' ? $$v : $v) ? 1 : 0);
            } elsif (defined $v && !ref $v && $v =~ /^-?\d+$/) {
                $rc = SeatuyaFFI::tuya_write_int($h, $dp, $v);
            } elsif (defined $v && !ref $v && looks_like_number($v)) {
                $rc = SeatuyaFFI::tuya_write_double($h, $dp, $v);
            } else {
                $rc = SeatuyaFFI::tuya_write_str($h, $dp, ref $v ? JSON::PP->new->canonical->encode($v) : $v // '');
            }
            $check->($rc, "dp $dp");
        }
        1;
    } or do {
        my $e = $@;
        SeatuyaFFI::tuya_write_abort($h);
        die $e;
    };
    $check->(SeatuyaFFI::tuya_write_commit($h), 'write');
    return;
}

# send a heartbeat and wait for its answer
sub ping { $check->(SeatuyaFFI::tuya_ping($_[0]->handle), 'ping'); return }

# the last answer as the device sent it, or undef
sub status_json { SeatuyaFFI::tuya_status_json($_[0]->handle) }

# frames and bytes (the lower layers)

# an encrypted frame for CMD, with PAYLOAD (undef: the command's own)
sub frame_build {
    my ($self, $cmd, $payload) = @_;
    my ($rc, $frame) = SeatuyaFFI::tuya_frame_build($self->handle, $cmd, $payload, SeatuyaFFI::TUYA_MAX_FRAME);
    $check->($rc, 'frame_build');
    return $frame;
}

# decrypt a received frame and keep its data points
sub frame_decode {
    $check->(SeatuyaFFI::tuya_frame_decode($_[0]->handle, $_[1]), 'frame_decode');
    return;
}

# send bytes as they are; how many were sent
sub send_raw { $check->(SeatuyaFFI::tuya_send_raw($_[0]->handle, $_[1]), 'send_raw') }

# receive one whole frame
sub recv_frame {
    my ($self, $minsize) = @_;
    my ($rc, $frame) = SeatuyaFFI::tuya_recv_frame($self->handle, SeatuyaFFI::TUYA_MAX_FRAME, $minsize // 0);
    $check->($rc, 'recv_frame');
    return $frame;
}

# FN->($sent, $frame) for every frame sent (true) or received; undef stops it
sub trace {
    my ($self, $fn) = @_;
    SeatuyaFFI::tuya_set_trace($self->handle,
        defined $fn ? sub { my (undef, $tx, $frame) = @_; $fn->($tx != 0, $frame) } : undef);
    return;
}

1;

__END__

=head1 NAME

Seatuya - local control of Tuya devices, through libseatuya

=head1 SYNOPSIS

  use Seatuya;
  my $d = Seatuya::Device->open($device_id, '192.168.1.50', $local_key, '3.5');
  my $dps = $d->refresh;
  $d->write({ 1 => Seatuya::true, 2 => 500 });
  $d->close;

=head1 DESCRIPTION

Seatuya::Device is one device: C<open>, C<from_config>, C<refresh>,
C<dps>, C<get>, C<set>, C<write> (one frame, in the order of the data
points' numbers), C<ping>, C<status_json>, C<frame_build>,
C<frame_decode>, C<send_raw>, C<recv_frame>, C<trace>, C<close> (or when
it goes out of scope), and C<handle> for the raw layer, SeatuyaFFI.
Seatuya::Config reads seatuya.conf(5).  A failed call dies with a
Seatuya::Error, whose C<code> is the TUYA_ERR_* status.

v1's functions (C<create>, C<status>, C<turn_on>, C<set_value>,
C<destroy> and the rest), its constants and its C<Seatuya::tuya_*> C
functions keep their names; their C calls are deprecated, and
seatuya(3) says what replaces each.

=head1 SEE ALSO

seatuya(3), seatuya.conf(5), L<FFI::Platypus>

=head1 LICENCE

Copyright (c) 2026 David Walther.  ISC licence.

=cut
