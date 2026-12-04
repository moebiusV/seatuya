#!/usr/bin/env perl
# test_perl.pl -- the Perl binding (bindings/perl) against tests/fakedev:
# the scenario every binding's test follows.  Run by tests/bindings.sh with
# PERL5LIB set to bindings/perl, and FAKEDEV, TMPDIR_BIND and SEATUYA_LIB
# set.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

use strict;
use warnings;
use JSON::PP ();
use Seatuya;

my $KEY = '0123456789abcdef';
my $DEV = 'bfa1b2c3d4e5f60718293a';
my $tmp = $ENV{TMPDIR_BIND} // '.';
my $failed = 0;

my $json = JSON::PP->new->canonical->allow_nonref->allow_blessed->convert_blessed;
sub show { my ($v) = @_; return defined $v ? $json->encode($v) : 'undef' }

sub check {
    my ($name, $got, $want) = @_;
    if (show($got) eq show($want)) {
        print "PASS: $name\n";
    } else {
        print "FAIL: $name: got ", show($got), ", want ", show($want), "\n";
        $failed++;
    }
}

# a fakedev, started and ready
sub fake {
    my ($version, $log) = @_;
    my $pid = open(my $out, '-|', $ENV{FAKEDEV}, '-v', $version, '-k', $KEY, '-i', $DEV,
        '-l', $log, '-t', '60', '-s', '{"1":false,"2":-5,"3":"hello","4":2.5}') or die "fakedev: $!";
    my $ready = <$out>;
    return [$pid, $out];
}

sub stop {
    my ($f) = @_;
    kill 'TERM', $f->[0];
    close $f->[1];
}

sub controls {
    my ($log) = @_;
    open(my $in, '<', $log) or return [];
    my @r;
    while (my $l = <$in>) {
        next unless $l =~ / CONTROL /;
        chomp $l;
        $l =~ s/^\S+\s+//;
        $l =~ s/\s+$//;
        push @r, $l;
    }
    return \@r;
}

sub code {
    my ($fn) = @_;
    return 0 if eval { $fn->(); 1 };
    return ref $@ && $@->isa('Seatuya::Error') ? $@->code : "$@";
}

check('version', Seatuya::version(), '0.2.0');
check('enum', [SeatuyaFFI::TUYA_ERR_TIMEOUT, $SeatuyaFFI::Protocol{V35}, Seatuya::PROTO_V35], [-6, 3, 3]);
check('errstr', "" . Seatuya::Error->new(-6), SeatuyaFFI::tuya_errstr(-6));
check('a bad version', code(sub { Seatuya::Device->open($DEV, '127.0.0.1', $KEY, '9.9') }),
    SeatuyaFFI::TUYA_ERR_INVAL);

for my $v ('3.3', '3.5') {
    my $log = "$tmp/fake-perl-$v.log";
    check("$v refused", code(sub { Seatuya::Device->open($DEV, '127.0.0.1', $KEY, $v) }),
        SeatuyaFFI::TUYA_ERR_CONNECT);

    my $f = fake($v, $log);
    my $d = Seatuya::Device->open($DEV, '127.0.0.1', $KEY, $v);
    check("$v established", $d->is_established ? 1 : 0, 1);
    check("$v device_id", $d->device_id, $DEV);
    check("$v protocol", $d->protocol, $v);
    check("$v refresh", $d->refresh, { 1 => Seatuya::false, 2 => -5, 3 => 'hello', 4 => 2.5 });
    check("$v get(3)", $d->get(3), 'hello');
    check("$v absent", $d->get(99), undef);
    $d->set(1 => Seatuya::true);
    $d->write({ 3 => 'world', 2 => 450 });
    check("$v after the writes", $d->refresh, { 1 => Seatuya::true, 2 => 450, 3 => 'world', 4 => 2.5 });
    my @seen;
    $d->trace(sub { my ($sent, $frame) = @_; push @seen, ($sent ? 'out' : 'in') . (length($frame) > 20 ? ' frame' : '') });
    $d->ping;
    $d->trace(undef);
    check("$v trace: the heartbeat out, its answer in", \@seen, ['out frame', 'in frame']);
    my $fr = $d->frame_build(SeatuyaFFI::TUYA_CMD_DP_QUERY);
    $d->send_raw($fr);
    $d->frame_decode($d->recv_frame(30));
    check("$v frames by hand", $d->get(3), 'world');
    check("$v status_json", (($d->status_json // '') =~ /"world"/) ? 1 : 0, 1);
    $d->close;
    $d->close;

    # v1's functions, and its C functions, on the same fake
    my $old = Seatuya::create($DEV, '127.0.0.1', $KEY, $v);
    check("$v v1 is_connected", Seatuya::is_connected($old) ? 1 : 0, 1);
    check("$v v1 status", ((Seatuya::status($old) // '') =~ /"world"/) ? 1 : 0, 1);
    Seatuya::turn_off($old, 1);
    Seatuya::set_value($old, 2, 7);
    check("$v v1 Seatuya::tuya_get_protocol", Seatuya::tuya_get_protocol($old),
        $v eq '3.3' ? Seatuya::PROTO_V33 : Seatuya::PROTO_V35);
    check("$v v1 Seatuya::tuya_status is a string", ((Seatuya::tuya_status($old) // '') =~ /"7"|: ?7/) ? 1 : 0, 1);
    Seatuya::destroy($old);
    stop($f);
    check("$v the device received", controls($log),
        ['CONTROL 1=true', 'CONTROL 2=450 3="world"', 'CONTROL 1=false', 'CONTROL 2=7']);
}

# the handshake a step at a time, through the raw layer
{
    my $f = fake('3.5', "$tmp/fake-perl-hs.log");
    my ($rc, $h) = SeatuyaFFI::tuya_new(SeatuyaFFI::TUYA_PROTO_V35);
    check('hs new', $rc, 0);
    SeatuyaFFI::tuya_set_credentials($h, $DEV, $KEY);
    check('hs connect_tcp', SeatuyaFFI::tuya_connect_tcp($h, '127.0.0.1', 0), 0);
    check('hs session_begin', SeatuyaFFI::tuya_session_begin($h), 0);
    my ($n, $buf) = SeatuyaFFI::tuya_recv_frame($h, 4096, 0);
    check('hs answer', $n > 0 ? 1 : 0, 1);
    check('hs session_end', SeatuyaFFI::tuya_session_end($h, $buf), 0);
    check('hs established', SeatuyaFFI::tuya_session($h), SeatuyaFFI::TUYA_SESSION_ESTABLISHED);
    SeatuyaFFI::tuya_free($h);
    stop($f);
}

# seatuya.conf
{
    my $conf = "$tmp/seatuya-perl.conf";
    open(my $o, '>', $conf) or die "$conf: $!";
    print $o qq([kitchen]\ndevice_id = "$DEV"\nlocal_key = "$KEY"\nip = "127.0.0.1"\nversion = "3.3"\n);
    close $o;
    my $f = fake('3.3', "$tmp/fake-perl-conf.log");
    {
        my $d = Seatuya::Device->from_config('kitchen', $conf);
        check('conf: from_config', $d->refresh->{3}, 'hello');
    }                                   # out of scope: DESTROY frees it
    stop($f);
    my $c = Seatuya::Config->load($conf);
    check('conf: get', $c->get('kitchen', 'version'), '3.3');
    check('conf: absent key', $c->get('kitchen', 'nothing'), undef);
    $c->close;
    check('conf: absent file', eval { Seatuya::Config->load("$tmp/absent.conf"); 1 } ? 1 : 0, 0);
}

print "$failed failed\n";
exit($failed > 0 ? 1 : 0);
