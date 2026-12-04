<?php
/*
 * test_php.php -- the PHP binding (bindings/php) against tests/fakedev: the
 * scenario every binding's test follows.  Run by tests/bindings.sh with
 * BINDINGS, FAKEDEV, TMPDIR_BIND and SEATUYA_LIB set.  Copyright (c) 2026
 * David Walther.  ISC licence: see COPYING.
 */

declare(strict_types=1);

require_once getenv('BINDINGS') . '/php/Seatuya.php';
require_once getenv('BINDINGS') . '/php/Device.php';

use Seatuya\Device;
use Seatuya\Config;
use Seatuya\SeatuyaException;
use SeatuyaFFI as F;

const KEY = '0123456789abcdef';
const DEV = 'bfa1b2c3d4e5f60718293a';

$tmp = getenv('TMPDIR_BIND') ?: '.';
$failed = 0;

function check(string $name, mixed $got, mixed $want): void
{
    global $failed;
    if ($got === $want) {
        echo "PASS: $name\n";
    } else {
        echo "FAIL: $name: got " . var_export($got, true) . ', want ' . var_export($want, true) . "\n";
        $failed++;
    }
}

/** a fakedev, started and ready: [process, its stdout] */
function fake(string $version, string $log): array
{
    $cmd = [getenv('FAKEDEV'), '-v', $version, '-k', KEY, '-i', DEV, '-l', $log, '-t', '60',
        '-s', '{"1":false,"2":-5,"3":"hello","4":2.5}'];
    $p = proc_open($cmd, [1 => ['pipe', 'w'], 2 => STDERR], $pipes);
    fgets($pipes[1]);           // "ready"
    return [$p, $pipes[1]];
}

function stop(array $f): void
{
    proc_terminate($f[0]);
    fclose($f[1]);
    proc_close($f[0]);
}

function controls(string $log): array
{
    $r = [];
    foreach (file($log, FILE_IGNORE_NEW_LINES) ?: [] as $l) {
        if (str_contains($l, ' CONTROL ')) {
            $r[] = trim(substr($l, strpos($l, ' ') + 1));
        }
    }
    return $r;
}

function code(callable $fn): int
{
    try {
        $fn();
    } catch (SeatuyaException $e) {
        return $e->getCode();
    }
    return 0;
}

check('version', F::tuya_version(), '0.2.0');
check('enum', [F\Err::ERR_TIMEOUT->value, F\Protocol::V35->value, F::TUYA_PROTO_V35], [-6, 3, 3]);
check('errstr', is_string(F::tuya_errstr(F::TUYA_ERR_TIMEOUT)), true);
check('a bad version', code(fn () => Device::open(DEV, '127.0.0.1', KEY, '9.9')), F::TUYA_ERR_INVAL);

$frees = 0;
foreach (['3.3', '3.5'] as $v) {
    $log = "$tmp/fake-php-$v.log";
    check("$v refused", code(fn () => Device::open(DEV, '127.0.0.1', KEY, $v)), F::TUYA_ERR_CONNECT);

    $f = fake($v, $log);
    $d = Device::open(DEV, '127.0.0.1', KEY, $v);
    check("$v established", $d->isEstablished(), true);
    check("$v deviceId", $d->deviceId(), DEV);
    check("$v protocol", $d->protocol(), $v);
    check("$v refresh", $d->refresh(), [1 => false, 2 => -5, 3 => 'hello', 4 => 2.5]);
    check("$v [3]", $d[3], 'hello');
    check("$v get absent", $d->get(99, 'none'), 'none');
    $d[1] = true;
    $d->write([2 => 450, 3 => 'world']);
    check("$v after the writes", $d->refresh(), [1 => true, 2 => 450, 3 => 'world', 4 => 2.5]);
    $seen = [];
    $d->trace(function (bool $sent, string $frame) use (&$seen) {
        $seen[] = [$sent, strlen($frame) > 20];
    });
    $d->ping();
    $d->trace(null);
    check("$v trace: the heartbeat out, its answer in", $seen, [[true, true], [false, true]]);
    $fr = $d->frameBuild(F::TUYA_CMD_DP_QUERY);
    $d->sendRaw($fr);
    $d->frameDecode($d->recvFrame(30));
    check("$v frames by hand", $d[3], 'world');
    check("$v statusJson", str_contains((string) $d->statusJson(), '"world"'), true);
    $d->close();
    $d->close();

    // v1's static class, on the same fake
    $old = Seatuya::create(DEV, '127.0.0.1', KEY, $v);
    check("$v v1 isConnected", Seatuya::isConnected($old), true);
    $st = Seatuya::status($old);
    check("$v v1 status is a string", is_string($st) && str_contains($st, '"world"'), true);
    Seatuya::turnOff($old, 1);
    Seatuya::setValue($old, 2, 7);
    check("$v v1 getProtocol", Seatuya::getProtocol($old), $v === '3.3' ? Seatuya::PROTO_V33 : Seatuya::PROTO_V35);
    Seatuya::destroy($old);
    stop($f);
    check("$v the device received", controls($log),
        ['CONTROL 1=true', 'CONTROL 2=450 3="world"', 'CONTROL 1=false', 'CONTROL 2=7']);
}

// the handshake a step at a time, through the raw layer
$f = fake('3.5', "$tmp/fake-php-hs.log");
[$rc, $h] = F::tuya_new(F::TUYA_PROTO_V35);
check('hs new', $rc, 0);
F::tuya_set_credentials($h, DEV, KEY);
check('hs connect_tcp', F::tuya_connect_tcp($h, '127.0.0.1', 0), 0);
check('hs session_begin', F::tuya_session_begin($h), 0);
[$n, $buf] = F::tuya_recv_frame($h, 4096, 0);
check('hs answer', $n > 0, true);
check('hs session_end', F::tuya_session_end($h, $buf), 0);
check('hs established', F::tuya_session($h), F::TUYA_SESSION_ESTABLISHED);
F::tuya_free($h);
stop($f);

// seatuya.conf
$conf = "$tmp/seatuya-php.conf";
file_put_contents($conf, "[kitchen]\ndevice_id = \"" . DEV . "\"\nlocal_key = \"" . KEY
    . "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n");
$f = fake('3.3', "$tmp/fake-php-conf.log");
$d = Device::fromConfig('kitchen', $conf);
check('conf: fromConfig', $d->refresh()[3], 'hello');
unset($d);              // the destructor closes it
stop($f);
$c = Config::load($conf);
check('conf: get', $c->get('kitchen', 'version'), '3.3');
check('conf: absent key', $c->get('kitchen', 'nothing'), null);
$c->close();
try {
    Config::load("$tmp/absent.conf");
    check('conf: absent file', 'loaded', 'an exception');
} catch (\RuntimeException $e) {
    check('conf: absent file', true, true);
}

echo "$failed failed\n";
exit($failed > 0 ? 1 : 0);
