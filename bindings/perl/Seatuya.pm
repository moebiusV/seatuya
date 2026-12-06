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
# status.  The raw layer, every call under its C name and every
# constant, is SeatuyaFFI.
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

# the library's version, "0.2.0"
sub version { SeatuyaFFI::tuya_version() }

# a getter's (code, string) as the string, or undef when it holds nothing
sub _text {
    my ($rc, $out) = @_;
    return $rc == 0 ? $out : undef;
}

# a number as a JSON number: the shortest text that round-trips, a point
# in every locale; the non-finite are refused (undef)
sub _number_text {
    my ($v) = @_;
    $v = 0 + $v;
    return undef if $v != $v || $v == 9**9**9 || $v == -9**9**9;
    for my $digits (15, 16, 17) {
        my $s = sprintf('%.*g', $digits, $v);
        $s =~ tr/,/./;
        return $s if 0 + $s == $v || $digits == 17;
    }
}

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
    my ($rc, $c) = $opt{tinytuya} ? SeatuyaFFI::tuya_conf_load_tinytuya($path) : SeatuyaFFI::tuya_conf_load($path);
    die "seatuya: no memory for the configuration\n" unless defined $c;
    my $self = bless { c => $c }, $class;
    if ($rc != 0) {
        # the code and the words: the words are the error here
        my (undef, $err) = SeatuyaFFI::tuya_conf_error($c);
        if (defined $err && length $err) {
            $self->close;
            die "$err\n";
        }
    }
    return $self;
}

# KEY in [TABLE] (undef: tinytuya.json's top level), or undef
sub get {
    my ($self, $table, $key) = @_;
    return undef unless $self->{c};
    return Seatuya::_text(SeatuyaFFI::tuya_conf_get($self->{c}, $table, $key));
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
    my ($rc, $h) = SeatuyaFFI::tuya_new(Seatuya::_text(SeatuyaFFI::tuya_protocol_name($class->parse_protocol($version // '3.3'))));
    $check->($rc, 'tuya_new');
    my $self = bless { h => $h }, $class;
    eval {
        $check->(SeatuyaFFI::tuya_set_credentials($h, $device_id, $local_key), 'credentials');
        $check->(SeatuyaFFI::tuya_set_timeout($h, $opt{timeout_ms}), 'timeout') if defined $opt{timeout_ms};
        $check->(SeatuyaFFI::tuya_connect($h, $host, $opt{port} // 0), "connect $host")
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
sub reconnect { $check->(SeatuyaFFI::tuya_reconnect($_[0]->handle), 'reconnect'); return }
sub disconnect { SeatuyaFFI::tuya_disconnect($_[0]->handle); return }
sub device_id { Seatuya::_text(SeatuyaFFI::tuya_device_id($_[0]->handle)) }
sub local_key { Seatuya::_text(SeatuyaFFI::tuya_local_key($_[0]->handle)) }
sub host { Seatuya::_text(SeatuyaFFI::tuya_host($_[0]->handle)) }
# the protocol's name, "3.5"
sub protocol { Seatuya::_text(SeatuyaFFI::tuya_protocol_name(SeatuyaFFI::tuya_protocol($_[0]->handle))) }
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
    return 0 + Seatuya::_text(SeatuyaFFI::tuya_dp_str_at($h, $i)) if $t == SeatuyaFFI::TUYA_VAL_NUMBER;
    return JSON::PP->new->allow_nonref->decode(Seatuya::_text(SeatuyaFFI::tuya_dp_str_at($h, $i)))
        if $t == SeatuyaFFI::TUYA_VAL_JSON;
    return Seatuya::_text(SeatuyaFFI::tuya_dp_str_at($h, $i)) if $t == SeatuyaFFI::TUYA_VAL_STR;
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
                my $text = Seatuya::_number_text($v);
                $rc = defined $text ? SeatuyaFFI::tuya_write_number($h, $dp, $text) : SeatuyaFFI::TUYA_ERR_INVAL();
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
sub status_json { Seatuya::_text(SeatuyaFFI::tuya_status_json($_[0]->handle)) }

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
sub send_raw { $check->(SeatuyaFFI::tuya_send($_[0]->handle, $_[1]), 'send_raw') }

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
C<Seatuya::version> is the library's version.  The constants are
SeatuyaFFI's (C<SeatuyaFFI::TUYA_CMD_DP_QUERY>,
C<$SeatuyaFFI::Protocol{V35}>).

=head1 SEE ALSO

seatuya(3), seatuya.conf(5), L<FFI::Platypus>

=head1 LICENCE

Copyright (c) 2026 David Walther.  ISC licence.

=cut
