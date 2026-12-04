#!/usr/bin/env perl
# example.pl -- the Perl binding, read-only: perl example.pl, with
# TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION set.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
use strict;
use warnings;
use FindBin;
use lib $FindBin::Bin;
use Seatuya;

my $device_id = $ENV{TUYA_DEVICE_ID} // '0123456789abcdef01234567';
my $local_key = $ENV{TUYA_LOCAL_KEY} // '0123456789abcdef';
my $ip        = $ENV{TUYA_IP} // '192.168.1.50';
my $ver       = $ENV{TUYA_VERSION} // '3.4';

print "seatuya version: ", Seatuya::version(), "\n";

my $ok = eval {
    my $d = Seatuya::Device->open($device_id, $ip, $local_key, $ver);
    my $dps = $d->refresh;
    print "dp $_: $dps->{$_}\n" for sort { $a <=> $b } keys %$dps;
    $d->close;
    1;
};
die "ERROR: $@" unless $ok;
