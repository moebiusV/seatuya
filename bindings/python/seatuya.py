"""seatuya.py -- the Python binding of libseatuya: the idiomatic layer.

Pure Python over the standard library's ctypes; no other dependency.  The
raw layer, every C call under its C name, is seatuya_ffi.py, which
tools/genapi makes from api/seatuya.api.  Copyright (c) 2026 David
Walther.  ISC licence: see COPYING.

The 0.2.0 way, a Device:

    import seatuya
    with seatuya.Device(device_id, "192.168.1.50", local_key, "3.5") as d:
        print(d.refresh())          # {1: True, 2: 450, ...}
        d[1] = True                 # one data point
        d.write({1: True, 2: 500})  # several, in one frame

or with the credentials from seatuya.conf (seatuya.conf(5)):

    d = seatuya.Device.from_config("sousvide")

A failed call raises seatuya.Error, whose .code is the TUYA_ERR_* code.

v1's functions (create, status, turn_on, set_value and the rest, taking
and returning a raw handle) still work as before; they are deprecated
with the C calls under them, and seatuya(3) says what replaces each.
"""

import json

import seatuya_ffi as _ffi
from seatuya_ffi import Command, Protocol, SessionState, SocketState, Err, ValueType

__all__ = [
    "Device", "Error", "Config", "version",
    "Command", "Protocol", "SessionState", "SocketState", "Err", "ValueType",
]

_lib = _ffi.lib     # as before: v1 programs may have reached for it

DEFAULT_PORT = _ffi.TUYA_DEFAULT_PORT
BUFSIZE = _ffi.TUYA_RECOMMENDED_BUFSIZE
DEFAULT_RETRY_LIMIT = _ffi.TUYA_DEFAULT_RETRY_LIMIT
DEFAULT_RETRY_DELAY_MS = _ffi.TUYA_DEFAULT_RETRY_DELAY_MS
MAX_FRAME = _ffi.TUYA_MAX_FRAME


class Error(Exception):
    """A call failed: .code is its status (a negative TUYA_ERR_*)."""

    def __init__(self, code, what=""):
        self.code = code
        msg = _ffi.tuya_errstr(code)
        super().__init__(f"{what}: {msg}" if what else msg)


def _check(rc, what):
    if rc < 0:
        raise Error(rc, what)
    return rc


def version():
    """The library's version, "0.2.0"."""
    return _ffi.tuya_version()


def _protocol(version):
    if isinstance(version, int):
        return version
    rc, p = _ffi.tuya_protocol_parse(version)
    if rc != _ffi.TUYA_OK:
        raise Error(rc, f"protocol {version!r}")
    return p


class Config:
    """seatuya.conf (seatuya.conf(5)), or with tinytuya=True a
    tinytuya.json: config.get(table, key) is a value or None."""

    def __init__(self, path=None, tinytuya=False):
        load = _ffi.tuya_conf_load_tinytuya if tinytuya else _ffi.tuya_conf_load
        self._c = load(path)
        if not self._c:
            raise MemoryError("seatuya: no memory for the configuration")
        err = _ffi.tuya_conf_error(self._c)
        if err:
            self.close()
            raise OSError(err)

    def get(self, table, key):
        return _ffi.tuya_conf_get(self._c, table, key)

    def close(self):
        c, self._c = getattr(self, "_c", None), None
        if c:
            _ffi.tuya_conf_free(c)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def __del__(self):
        self.close()


def _value(dev, i):
    """The i-th data point's value, as a Python value."""
    t = _ffi.tuya_dp_type_at(dev, i)
    if t == ValueType.BOOL:
        return bool(_ffi.tuya_dp_int_at(dev, i))
    if t == ValueType.INT:
        return _ffi.tuya_dp_int_at(dev, i)
    s = _ffi.tuya_dp_str_at(dev, i)
    if t == ValueType.JSON:
        return json.loads(s)
    if t == ValueType.NUMBER:
        return int(s) if s.lstrip("-").isdigit() else float(s)
    if t == ValueType.STR:
        return s
    return None


class Device:
    """One device, connected (0.2.0).  Closed by close(), by a with block,
    or when it is collected."""

    def __init__(self, device_id, host, local_key, version="3.3", port=0,
                 timeout_ms=None, connect=True):
        rc, h = _ffi.tuya_new(_protocol(version))
        _check(rc, "tuya_new")
        self._h = h
        try:
            _check(_ffi.tuya_set_credentials(h, device_id, local_key), "credentials")
            if timeout_ms is not None:
                _check(_ffi.tuya_set_timeout(h, timeout_ms), "timeout")
            if connect:
                _check(_ffi.tuya_connect_port(h, host, port), f"connect {host}")
        except BaseException:
            self.close()
            raise

    @classmethod
    def from_config(cls, name, path=None, **kw):
        """The device [NAME] of seatuya.conf (PATH, or the usual place)."""
        with Config(path) as c:
            got = {k: c.get(name, k) for k in ("device_id", "ip", "local_key", "version")}
        missing = [k for k, v in got.items() if v is None and k != "version"]
        if missing:
            raise KeyError(f"[{name}] lacks {', '.join(missing)}")
        return cls(got["device_id"], got["ip"], got["local_key"],
                   got["version"] or "3.3", **kw)

    @property
    def handle(self):
        """The raw handle, for seatuya_ffi's calls: the layers stay open."""
        return self._h

    def close(self):
        h, self._h = getattr(self, "_h", None), None
        if h:
            _ffi.tuya_free(h)
            _ffi._callbacks.pop(("tuya_set_trace", h), None)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def __del__(self):
        self.close()

    # -- connection
    def reconnect(self):
        _check(_ffi.tuya_reconnect_rc(self._h), "reconnect")

    def disconnect(self):
        _ffi.tuya_disconnect(self._h)

    device_id = property(lambda self: _ffi.tuya_device_id(self._h))
    local_key = property(lambda self: _ffi.tuya_local_key(self._h))
    host = property(lambda self: _ffi.tuya_host(self._h))
    protocol = property(lambda self: Protocol(_ffi.tuya_protocol(self._h)))
    session = property(lambda self: SessionState(_ffi.tuya_session(self._h)))
    socket = property(lambda self: SocketState(_ffi.tuya_socket(self._h)))
    fd = property(lambda self: _ffi.tuya_fd(self._h))
    connected = property(lambda self: _ffi.tuya_fd(self._h) >= 0)

    @property
    def timeout_ms(self):
        return _ffi.tuya_timeout(self._h)

    @timeout_ms.setter
    def timeout_ms(self, ms):
        _check(_ffi.tuya_set_timeout(self._h, ms), "timeout")

    def set_retry(self, limit, delay_ms):
        _check(_ffi.tuya_set_retry(self._h, limit, delay_ms), "retry")

    # -- data points
    def refresh(self):
        """Ask the device for its data points: {dp: value}."""
        _check(_ffi.tuya_refresh(self._h), "refresh")
        return self.dps

    @property
    def dps(self):
        """The data points the last exchange left, {dp: value}."""
        h = self._h
        return {_ffi.tuya_dp_id_at(h, i): _value(h, i)
                for i in range(_ffi.tuya_dp_count(h))}

    def __getitem__(self, dp):
        i = _ffi.tuya_dp_index(self._h, dp)
        if i < 0:
            raise KeyError(dp)
        return _value(self._h, i)

    def __setitem__(self, dp, value):
        self.write({dp: value})

    def write(self, values):
        """Write {dp: value} in one frame; bool, int, float or str."""
        h = self._h
        _check(_ffi.tuya_write_begin(h), "write")
        try:
            for dp, v in dict(values).items():
                if isinstance(v, bool):
                    rc = _ffi.tuya_write_bool(h, dp, int(v))
                elif isinstance(v, int):
                    rc = _ffi.tuya_write_int(h, dp, v)
                elif isinstance(v, float):
                    rc = _ffi.tuya_write_double(h, dp, v)
                else:
                    rc = _ffi.tuya_write_str(h, dp, str(v))
                _check(rc, f"dp {dp}")
        except BaseException:
            _ffi.tuya_write_abort(h)
            raise
        _check(_ffi.tuya_write_commit(h), "write")

    def ping(self):
        _check(_ffi.tuya_ping(self._h), "ping")

    @property
    def status_json(self):
        """The last answer as the device sent it, or None."""
        return _ffi.tuya_status_json(self._h)

    # -- frames and bytes (the lower layers)
    def frame_build(self, cmd, payload=None):
        rc, frame = _ffi.tuya_frame_build(self._h, cmd, payload, MAX_FRAME)
        _check(rc, "frame_build")
        return frame

    def frame_decode(self, frame):
        _check(_ffi.tuya_frame_decode(self._h, frame), "frame_decode")

    def send_raw(self, data):
        return _check(_ffi.tuya_send_raw(self._h, data), "send_raw")

    def recv_frame(self, minsize=0):
        rc, frame = _ffi.tuya_recv_frame(self._h, MAX_FRAME, minsize)
        _check(rc, "recv_frame")
        return frame

    def trace(self, fn):
        """Call fn(sent, frame) for every frame sent (True) or received;
        None stops it."""
        _ffi.tuya_set_trace(self._h,
                            None if fn is None else
                            (lambda ctx, tx, data: fn(bool(tx), data)), None)


# ---------------------------------------------------------------------
# v1's functions, deprecated with the calls under them; they behave as
# they did, and the strings the library gives are freed exactly once
# (seatuya_ffi does it).
# ---------------------------------------------------------------------

def create(device_id, address, local_key, ver):
    return _ffi.tuya_create(device_id, address, local_key, ver)


def alloc(ver):
    return _ffi.tuya_alloc(ver)


def destroy(dev): _ffi.tuya_destroy(dev)


def set_credentials(dev, device_id, local_key):
    _ffi.tuya_set_credentials(dev, device_id, local_key)


def get_device_id(dev): return _ffi.tuya_get_device_id(dev)
def get_local_key(dev): return _ffi.tuya_get_local_key(dev)
def get_ip(dev): return _ffi.tuya_get_ip(dev)
def connect(dev, hostname): return _ffi.tuya_connect(dev, hostname)
def disconnect(dev): _ffi.tuya_disconnect(dev)
def is_connected(dev): return _ffi.tuya_is_connected(dev)
def reconnect(dev): return _ffi.tuya_reconnect(dev)
def set_retry_limit(dev, limit): _ffi.tuya_set_retry_limit(dev, limit)
def set_retry_delay(dev, ms): _ffi.tuya_set_retry_delay(dev, ms)
def get_retry_limit(dev): return _ffi.tuya_get_retry_limit(dev)
def get_retry_delay(dev): return _ffi.tuya_get_retry_delay(dev)
def negotiate_session(dev, key): return _ffi.tuya_negotiate_session(dev, key)
def get_protocol(dev): return Protocol(_ffi.tuya_get_protocol(dev))
def get_session_state(dev): return SessionState(_ffi.tuya_get_session_state(dev))
def get_socket_state(dev): return SocketState(_ffi.tuya_get_socket_state(dev))
def get_last_error(dev): return _ffi.tuya_get_last_error(dev)
def set_async_mode(dev, flag): _ffi.tuya_set_async_mode(dev, flag)
def is_socket_readable(dev): return _ffi.tuya_is_socket_readable(dev)
def is_socket_writable(dev): return _ffi.tuya_is_socket_writable(dev)
def set_session_ready(dev): return _ffi.tuya_set_session_ready(dev)


def set_value(dev, dp, value):
    if isinstance(value, bool):
        return _ffi.tuya_set_value_bool(dev, dp, value)
    if isinstance(value, int):
        return _ffi.tuya_set_value_int(dev, dp, value)
    if isinstance(value, float):
        return _ffi.tuya_set_value_float(dev, dp, value)
    return _ffi.tuya_set_value_string(dev, dp, str(value))


def turn_on(dev, switch_dp=1): return _ffi.tuya_turn_on(dev, switch_dp)
def turn_off(dev, switch_dp=1): return _ffi.tuya_turn_off(dev, switch_dp)
def status(dev): return _ffi.tuya_status(dev)
def heartbeat(dev): return _ffi.tuya_heartbeat(dev)
def set_device22(dev, null_dps_json): _ffi.tuya_set_device22(dev, null_dps_json or None)
def is_device22(dev): return _ffi.tuya_is_device22(dev)


def build_message(dev, cmd, payload, key):
    n, frame = _ffi.tuya_build_message(dev, cmd, payload, key)
    return frame if n > 0 else None


def decode_message(dev, buf, key):
    return _ffi.tuya_decode_message(dev, buf, key)


def generate_payload(dev, cmd, device_id, datapoints=""):
    return _ffi.tuya_generate_payload(dev, cmd, device_id, datapoints)


def send_frame(dev, buf):
    return _ffi.tuya_send(dev, buf)


def receive_frame(dev, maxsize=BUFSIZE, minsize=0):
    n, frame = _ffi.tuya_receive(dev, maxsize, minsize)
    return frame if n > 0 else None
