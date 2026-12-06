<?php
/**
 * Device.php -- the idiomatic layer of seatuya's PHP binding: Seatuya\Device,
 * Seatuya\Config and Seatuya\SeatuyaException, over the generated raw layer
 * SeatuyaFFI (SeatuyaFFI.php).
 *
 *   $d = Seatuya\Device::open($deviceId, '192.168.1.50', $localKey, '3.5');
 *   $dps = $d->refresh();                 // [1 => true, 2 => 450, 3 => 'hello']
 *   $d[1] = true;                         // one data point
 *   $d->write([1 => true, 2 => 500]);     // several, in one frame
 *   $d->close();                          // or let it go out of scope
 *   $k = Seatuya\Device::fromConfig('sousvide');   // from seatuya.conf
 *
 * A failed call throws a SeatuyaException whose code is the TUYA_ERR_*
 * status.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */

declare(strict_types=1);

namespace Seatuya;

require_once __DIR__ . '/SeatuyaFFI.php';

use SeatuyaFFI as F;

/** a failed call: getCode() is its status, a negative TUYA_ERR_* */
class SeatuyaException extends \RuntimeException
{
    public function __construct(int $code, ?string $what = null)
    {
        $msg = F::tuya_errstr($code) ?? 'error';
        parent::__construct($what === null ? $msg : "$what: $msg", $code);
    }

    /** RC when it is not negative; else it throws */
    public static function check(int $rc, ?string $what = null): int
    {
        if ($rc < 0) {
            throw new self($rc, $what);
        }
        return $rc;
    }
}

/**
 * a getter's [code, CData] as a string, or null when it holds nothing
 * @param array{0:int,1:mixed} $got
 */
function text(array $got): ?string
{
    [$rc, $out] = $got;
    if ($rc !== 0 || $out === null) {
        return null;
    }
    return \is_string($out) ? $out : \FFI::string($out);
}

/** a float as a JSON number: the shortest text that round-trips, a point in every locale; the non-finite are refused */
function numberText(float $v): string
{
    if (!is_finite($v)) {
        throw new SeatuyaException(F::TUYA_ERR_INVAL, 'number');
    }
    return json_encode($v, JSON_THROW_ON_ERROR);
}

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json */
final class Config
{
    private ?\FFI\CData $c;

    /** read PATH (null: the usual place) */
    public function __construct(?string $path = null, bool $tinytuya = false)
    {
        [$rc, $c] = $tinytuya ? F::tuya_conf_load_tinytuya($path) : F::tuya_conf_load($path);
        if ($c === null) {
            throw new \RuntimeException('seatuya: no memory for the configuration');
        }
        $this->c = $c;
        if ($rc !== 0) {
            // the code and the words: the words are the error here
            [, $words] = F::tuya_conf_error($c);
            $err = $words === null ? '' : (\is_string($words) ? $words : \FFI::string($words));
            if ($err !== '') {
                $this->close();
                throw new \RuntimeException($err);
            }
        }
    }

    public static function load(?string $path = null): self
    {
        return new self($path);
    }

    public static function loadTinytuya(?string $path = null): self
    {
        return new self($path, true);
    }

    /** KEY in [TABLE] (null: tinytuya.json's top level), or null */
    public function get(?string $table, string $key): ?string
    {
        return $this->c === null ? null : text(F::tuya_conf_get($this->c, $table, $key));
    }

    public function close(): void
    {
        if ($this->c !== null) {
            F::tuya_conf_free($this->c);
            $this->c = null;
        }
    }

    public function __destruct()
    {
        $this->close();
    }
}

/**
 * One device, connected.  Closed by close(), or when the last reference
 * goes.  Its data points can be read and written as an array: $d[1].
 */
final class Device implements \ArrayAccess
{
    private ?\FFI\CData $h;

    /** "3.5" (or a TUYA_PROTO_* value) as a TUYA_PROTO_* value */
    public static function parseProtocol(string|int $version): int
    {
        if (is_int($version)) {
            return $version;
        }
        [$rc, $p] = F::tuya_protocol_parse($version);
        SeatuyaException::check($rc, 'protocol ' . var_export($version, true));
        return $p;
    }

    /**
     * a device, connected to HOST (PORT 0: the default) in protocol VERSION,
     * unless CONNECT is false
     */
    public function __construct(
        string $deviceId,
        string $host,
        string $localKey,
        string|int $version = '3.3',
        int $port = 0,
        ?int $timeoutMs = null,
        bool $connect = true
    ) {
        [$rc, $h] = F::tuya_new(text(F::tuya_protocol_name(self::parseProtocol($version))));
        SeatuyaException::check($rc, 'tuya_new');
        $this->h = $h;
        try {
            SeatuyaException::check(F::tuya_set_credentials($h, $deviceId, $localKey), 'credentials');
            if ($timeoutMs !== null) {
                SeatuyaException::check(F::tuya_set_timeout($h, $timeoutMs), 'timeout');
            }
            if ($connect) {
                SeatuyaException::check(F::tuya_connect($h, $host, $port), "connect $host");
            }
        } catch (\Throwable $e) {
            $this->close();
            throw $e;
        }
    }

    /** the same as new Device(...) */
    public static function open(
        string $deviceId,
        string $host,
        string $localKey,
        string|int $version = '3.3',
        int $port = 0,
        ?int $timeoutMs = null,
        bool $connect = true
    ): self {
        return new self($deviceId, $host, $localKey, $version, $port, $timeoutMs, $connect);
    }

    /** the device [NAME] of seatuya.conf at PATH (null: the usual place) */
    public static function fromConfig(string $name, ?string $path = null): self
    {
        $c = new Config($path);
        $v = [];
        foreach (['device_id', 'ip', 'local_key', 'version'] as $k) {
            $v[$k] = $c->get($name, $k);
        }
        $c->close();
        $missing = array_keys(array_filter(
            ['device_id' => $v['device_id'], 'ip' => $v['ip'], 'local_key' => $v['local_key']],
            fn ($x) => $x === null
        ));
        if ($missing) {
            throw new \OutOfBoundsException("seatuya: [$name] lacks " . implode(', ', $missing));
        }
        return new self($v['device_id'], $v['ip'], $v['local_key'], $v['version'] ?? '3.3');
    }

    /** the raw handle, for SeatuyaFFI's calls: the layers stay open */
    public function handle(): \FFI\CData
    {
        if ($this->h === null) {
            throw new \LogicException('seatuya: the device is closed');
        }
        return $this->h;
    }

    /** free the device; it may be called more than once */
    public function close(): void
    {
        if ($this->h !== null) {
            $h = $this->h;
            $this->h = null;
            F::tuya_set_trace($h, null, null);
            F::tuya_free($h);
        }
    }

    public function __destruct()
    {
        $this->close();
    }

    // -- connection

    public function reconnect(): void
    {
        SeatuyaException::check(F::tuya_reconnect($this->handle()), 'reconnect');
    }

    public function disconnect(): void
    {
        F::tuya_disconnect($this->handle());
    }

    public function deviceId(): ?string
    {
        return text(F::tuya_device_id($this->handle()));
    }

    public function localKey(): ?string
    {
        return text(F::tuya_local_key($this->handle()));
    }

    public function host(): ?string
    {
        return text(F::tuya_host($this->handle()));
    }

    /** the protocol's name, "3.5" */
    public function protocol(): ?string
    {
        return text(F::tuya_protocol_name(F::tuya_protocol($this->handle())));
    }

    public function session(): int
    {
        return F::tuya_session($this->handle());
    }

    public function socket(): int
    {
        return F::tuya_socket($this->handle());
    }

    /** the socket, or -1 */
    public function fd(): int
    {
        return F::tuya_fd($this->handle());
    }

    public function isConnected(): bool
    {
        return $this->fd() >= 0;
    }

    public function isEstablished(): bool
    {
        return $this->session() === F::TUYA_SESSION_ESTABLISHED;
    }

    public function timeoutMs(): int
    {
        return F::tuya_timeout($this->handle());
    }

    public function setTimeoutMs(int $ms): void
    {
        SeatuyaException::check(F::tuya_set_timeout($this->handle(), $ms), 'timeout');
    }

    public function setRetry(int $limit, int $delayMs): void
    {
        SeatuyaException::check(F::tuya_set_retry($this->handle(), $limit, $delayMs), 'retry');
    }

    // -- data points

    /** ask the device for its data points: [dp => value] */
    public function refresh(): array
    {
        SeatuyaException::check(F::tuya_refresh($this->handle()), 'refresh');
        return $this->dps();
    }

    /** the data points the last exchange left: [dp => value] */
    public function dps(): array
    {
        $h = $this->handle();
        $m = [];
        $n = F::tuya_dp_count($h);
        for ($i = 0; $i < $n; $i++) {
            $m[F::tuya_dp_id_at($h, $i)] = $this->valueAt($i);
        }
        return $m;
    }

    /** one data point's value; DEFAULT when there is none */
    public function get(int $dp, mixed $default = null): mixed
    {
        $i = F::tuya_dp_index($this->handle(), $dp);
        return $i < 0 ? $default : $this->valueAt($i);
    }

    /** write one data point */
    public function set(int $dp, mixed $value): void
    {
        $this->write([$dp => $value]);
    }

    /** write [dp => value] in one frame, in the array's order: bool, int, float, string */
    public function write(array $values): void
    {
        $h = $this->handle();
        SeatuyaException::check(F::tuya_write_begin($h), 'write');
        try {
            foreach ($values as $dp => $v) {
                $rc = match (true) {
                    is_bool($v) => F::tuya_write_bool($h, $dp, $v ? 1 : 0),
                    is_int($v) => F::tuya_write_int($h, $dp, $v),
                    is_float($v) => F::tuya_write_number($h, $dp, numberText($v)),
                    default => F::tuya_write_str($h, $dp, (string) $v),
                };
                SeatuyaException::check($rc, "dp $dp");
            }
        } catch (\Throwable $e) {
            F::tuya_write_abort($h);
            throw $e;
        }
        SeatuyaException::check(F::tuya_write_commit($h), 'write');
    }

    public function offsetExists(mixed $dp): bool
    {
        return F::tuya_dp_index($this->handle(), (int) $dp) >= 0;
    }

    public function offsetGet(mixed $dp): mixed
    {
        $i = F::tuya_dp_index($this->handle(), (int) $dp);
        if ($i < 0) {
            throw new \OutOfBoundsException("seatuya: no data point $dp");
        }
        return $this->valueAt($i);
    }

    public function offsetSet(mixed $dp, mixed $value): void
    {
        $this->set((int) $dp, $value);
    }

    public function offsetUnset(mixed $dp): void
    {
        throw new \LogicException('seatuya: a data point cannot be removed');
    }

    /** send a heartbeat and wait for its answer */
    public function ping(): void
    {
        SeatuyaException::check(F::tuya_ping($this->handle()), 'ping');
    }

    /** the last answer as the device sent it, or null */
    public function statusJson(): ?string
    {
        return text(F::tuya_status_json($this->handle()));
    }

    // -- frames and bytes (the lower layers)

    /** an encrypted frame for CMD, with PAYLOAD (null: the command's own) */
    public function frameBuild(int $cmd, ?string $payload = null): string
    {
        [$rc, $frame] = F::tuya_frame_build($this->handle(), $cmd, $payload, F::TUYA_MAX_FRAME);
        SeatuyaException::check($rc, 'frameBuild');
        return $frame;
    }

    /** decrypt a received frame and keep its data points */
    public function frameDecode(string $frame): void
    {
        SeatuyaException::check(F::tuya_frame_decode($this->handle(), $frame), 'frameDecode');
    }

    /** send bytes as they are; how many were sent */
    public function sendRaw(string $data): int
    {
        return SeatuyaException::check(F::tuya_send($this->handle(), $data), 'sendRaw');
    }

    /** receive one whole frame */
    public function recvFrame(int $minsize = 0): string
    {
        [$rc, $frame] = F::tuya_recv_frame($this->handle(), F::TUYA_MAX_FRAME, $minsize);
        SeatuyaException::check($rc, 'recvFrame');
        return $frame;
    }

    /** FN(bool $sent, string $frame) for every frame sent (true) or received; null stops it */
    public function trace(?callable $fn): void
    {
        $cb = $fn === null ? null : static function ($ctx, int $tx, string $frame) use ($fn): void {
            $fn($tx !== 0, $frame);
        };
        F::tuya_set_trace($this->handle(), $cb, null);
    }

    private function valueAt(int $i): mixed
    {
        $h = $this->handle();
        switch (F::tuya_dp_type_at($h, $i)) {
            case F::TUYA_VAL_BOOL:
                return F::tuya_dp_int_at($h, $i) !== 0;
            case F::TUYA_VAL_INT:
                return F::tuya_dp_int_at($h, $i);
            case F::TUYA_VAL_NUMBER:
                $s = (string) text(F::tuya_dp_str_at($h, $i));
                return preg_match('/\A-?\d+\z/', $s) ? (int) $s : (float) $s;
            case F::TUYA_VAL_JSON:
                return json_decode((string) text(F::tuya_dp_str_at($h, $i)), true);
            case F::TUYA_VAL_STR:
                return text(F::tuya_dp_str_at($h, $i));
        }
        return null;
    }
}
