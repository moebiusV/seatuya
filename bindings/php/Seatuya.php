<?php
/**
 * Seatuya.php -- v1's PHP binding of libseatuya, kept: the static class
 * Seatuya, its names and its constants, now over the generated raw layer
 * SeatuyaFFI (SeatuyaFFI.php).  New code uses Seatuya\Device (Device.php).
 * The strings v1's calls return are now freed (a char * result was handed
 * back as a pointer before, and the copy, not the library's string, was
 * given to tuya_free_string).
 *
 * Usage (v1):
 *   require_once 'Seatuya.php';
 *   $dev = Seatuya::create($deviceId, '192.168.1.50', $localKey, '3.4');
 *   echo Seatuya::turnOn($dev, 1), "\n";
 *   Seatuya::destroy($dev);
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */

declare(strict_types=1);

require_once __DIR__ . '/SeatuyaFFI.php';

final class Seatuya
{
    // ── Constants ──
    public const CMD_CONTROL = 7;
    public const CMD_DP_QUERY = 10;
    public const CMD_HEART_BEAT = 9;
    public const CMD_STATUS = 8;
    public const CMD_CONTROL_NEW = 13;
    public const CMD_DP_QUERY_NEW = 16;
    public const PROTO_V31 = 0;
    public const PROTO_V33 = 1;
    public const PROTO_V34 = 2;
    public const PROTO_V35 = 3;
    public const DEFAULT_PORT = 6668;
    public const BUFSIZE = 1024;
    public const DEFAULT_RETRY_LIMIT = 5;
    public const DEFAULT_RETRY_DELAY_MS = 100;

    // ── Lifecycle ──
    public static function version(): string { return SeatuyaFFI::tuya_version(); }

    public static function create(string $deviceId, string $address,
                                   string $localKey, string $version): ?FFI\CData
    {
        return SeatuyaFFI::tuya_create($deviceId, $address, $localKey, $version);
    }

    public static function alloc(string $version): ?FFI\CData
    {
        return SeatuyaFFI::tuya_alloc($version);
    }

    public static function destroy(?FFI\CData $dev): void
    {
        if ($dev !== null) SeatuyaFFI::tuya_destroy($dev);
    }

    // ── Credentials ──
    public static function setCredentials(FFI\CData $dev, string $id, string $key): void
    { SeatuyaFFI::tuya_set_credentials($dev, $id, $key); }
    public static function getDeviceId(FFI\CData $dev): string { return SeatuyaFFI::tuya_get_device_id($dev); }
    public static function getLocalKey(FFI\CData $dev): string { return SeatuyaFFI::tuya_get_local_key($dev); }
    public static function getIp(FFI\CData $dev): string { return SeatuyaFFI::tuya_get_ip($dev); }

    // ── Connection ──
    public static function connect(FFI\CData $dev, string $host): bool { return SeatuyaFFI::tuya_connect($dev, $host); }
    public static function disconnect(FFI\CData $dev): void { SeatuyaFFI::tuya_disconnect($dev); }
    public static function isConnected(FFI\CData $dev): bool { return SeatuyaFFI::tuya_is_connected($dev); }
    public static function reconnect(FFI\CData $dev): bool { return SeatuyaFFI::tuya_reconnect($dev); }

    // ── Retry ──
    public static function setRetryLimit(FFI\CData $dev, int $limit): void { SeatuyaFFI::tuya_set_retry_limit($dev, $limit); }
    public static function setRetryDelay(FFI\CData $dev, int $ms): void { SeatuyaFFI::tuya_set_retry_delay($dev, $ms); }
    public static function getRetryLimit(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_retry_limit($dev); }
    public static function getRetryDelay(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_retry_delay($dev); }

    // ── Session ──
    public static function negotiateSession(FFI\CData $dev, string $key): bool { return SeatuyaFFI::tuya_negotiate_session($dev, $key); }

    // ── State ──
    public static function getProtocol(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_protocol($dev); }
    public static function getSessionState(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_session_state($dev); }
    public static function getSocketState(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_socket_state($dev); }
    public static function getLastError(FFI\CData $dev): int { return SeatuyaFFI::tuya_get_last_error($dev); }

    // ── Async ──
    public static function setAsyncMode(FFI\CData $dev, bool $flag): void { SeatuyaFFI::tuya_set_async_mode($dev, $flag); }

    // ── High-level round-trip ──
    public static function setValue(FFI\CData $dev, int $dp, mixed $value): ?string
    {
        return match (true) {
            is_bool($value)   => SeatuyaFFI::tuya_set_value_bool($dev, $dp, $value),
            is_int($value)    => SeatuyaFFI::tuya_set_value_int($dev, $dp, $value),
            is_float($value)  => SeatuyaFFI::tuya_set_value_float($dev, $dp, $value),
            default           => SeatuyaFFI::tuya_set_value_string($dev, $dp, (string)$value),
        };
    }

    public static function turnOn(FFI\CData $dev, int $dp = 1): ?string
    { return SeatuyaFFI::tuya_turn_on($dev, $dp); }

    public static function turnOff(FFI\CData $dev, int $dp = 1): ?string
    { return SeatuyaFFI::tuya_turn_off($dev, $dp); }

    public static function status(FFI\CData $dev): ?string
    { return SeatuyaFFI::tuya_status($dev); }

    public static function heartbeat(FFI\CData $dev): ?string
    { return SeatuyaFFI::tuya_heartbeat($dev); }

    // ── Device22 ──
    public static function setDevice22(FFI\CData $dev, string $json): void
    { SeatuyaFFI::tuya_set_device22($dev, $json); }

    public static function isDevice22(FFI\CData $dev): bool
    { return SeatuyaFFI::tuya_is_device22($dev); }
}
