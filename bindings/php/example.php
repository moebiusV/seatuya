#!/usr/bin/env php
<?php
/*
 * example.php -- the PHP binding, read-only: php example.php, with
 * TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION set.
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */

declare(strict_types=1);

require_once __DIR__ . '/Device.php';

use Seatuya\Device;
use Seatuya\SeatuyaException;

$deviceId = getenv('TUYA_DEVICE_ID') ?: '0123456789abcdef01234567';
$localKey = getenv('TUYA_LOCAL_KEY') ?: '0123456789abcdef';
$ip       = getenv('TUYA_IP') ?: '192.168.1.50';
$ver      = getenv('TUYA_VERSION') ?: '3.4';

echo 'seatuya version: ', SeatuyaFFI::tuya_version(), "\n";

try {
    $d = Device::open($deviceId, $ip, $localKey, $ver);
    foreach ($d->refresh() as $dp => $value) {
        echo "dp $dp: ", json_encode($value), "\n";
    }
    $d->close();
} catch (SeatuyaException $e) {
    fwrite(STDERR, 'ERROR: ' . $e->getMessage() . "\n");
    exit(1);
}
