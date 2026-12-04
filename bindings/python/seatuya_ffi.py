# seatuya_ffi.py -- the raw layer of seatuya's Python binding.
# Made by tools/genapi from api/seatuya.api (make api): do not edit.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
"""Every call of libseatuya (seatuya(3)) through ctypes, under its C name.

The arguments are the C call's, except: an out argument is not passed
but returned; bytes are passed as one bytes object (their length goes
with them); a buffer the call fills is given by its size (default
4096) and returned as bytes; an array is passed as one sequence.
Strings may be str, bytes or None.  A call with outputs returns
(result, output, ...), or the output alone when it returns nothing.
A string the caller must free is copied and freed here.  The
idiomatic layer is seatuya.py.
"""

import ctypes
import ctypes.util
import os
from enum import IntEnum


def _load():
    name = os.environ.get("SEATUYA_LIB")
    if name:
        return ctypes.CDLL(name)
    names = ["libseatuya.so.0", "libseatuya.so", "libseatuya.0.dylib",
             "libseatuya.dylib", "libseatuya-0.dll", "seatuya.dll"]
    found = ctypes.util.find_library("seatuya")
    if found:
        names.insert(0, found)
    for n in names:
        try:
            return ctypes.CDLL(n)
        except OSError:
            pass
    raise OSError("libseatuya not found: install it, or set SEATUYA_LIB")


lib = _load()
_callbacks = {}


def _s(v):
    if v is None or isinstance(v, bytes):
        return v
    return str(v).encode("utf-8")


def _str(b):
    return None if b is None else b.decode("utf-8", "replace")


def _take(p):
    """A string the caller frees: copied, then freed."""
    if not p:
        return None
    s = ctypes.string_at(p).decode("utf-8", "replace")
    lib.tuya_free_string(p)
    return s


class Err(IntEnum):
    """enum tuya_err"""
    OK = 0
    ERR_INVAL = -1
    ERR_NOMEM = -2
    ERR_STATE = -3
    ERR_RESOLVE = -4
    ERR_CONNECT = -5
    ERR_TIMEOUT = -6
    ERR_IO = -7
    ERR_PROTOCOL = -8
    ERR_CRYPTO = -9
    ERR_SESSION = -10
    ERR_DEVICE = -11
    ERR_NOSPACE = -12
    ERR_AGAIN = -13


TUYA_OK = 0
TUYA_ERR_INVAL = -1
TUYA_ERR_NOMEM = -2
TUYA_ERR_STATE = -3
TUYA_ERR_RESOLVE = -4
TUYA_ERR_CONNECT = -5
TUYA_ERR_TIMEOUT = -6
TUYA_ERR_IO = -7
TUYA_ERR_PROTOCOL = -8
TUYA_ERR_CRYPTO = -9
TUYA_ERR_SESSION = -10
TUYA_ERR_DEVICE = -11
TUYA_ERR_NOSPACE = -12
TUYA_ERR_AGAIN = -13


class Command(IntEnum):
    """enum tuya_command"""
    UDP = 0
    AP_CONFIG = 1
    ACTIVE = 2
    BIND = 3
    RENAME_GW = 4
    RENAME_DEVICE = 5
    UNBIND = 6
    CONTROL = 7
    STATUS = 8
    HEART_BEAT = 9
    DP_QUERY = 10
    QUERY_WIFI = 11
    TOKEN_BIND = 12
    CONTROL_NEW = 13
    ENABLE_WIFI = 14
    DP_QUERY_NEW = 16
    SCENE_EXECUTE = 17
    UPDATEDPS = 18
    UDP_NEW = 19
    AP_CONFIG_NEW = 20
    GET_LOCAL_TIME = 28
    WEATHER_OPEN = 32
    WEATHER_DATA = 33
    STATE_UPLOAD_SYN = 34
    STATE_UPLOAD_SYN_RECV = 35
    HEART_BEAT_STOP = 37
    STREAM_TRANS = 38
    GET_WIFI_STATUS = 43
    WIFI_CONNECT_TEST = 44
    GET_MAC = 45
    GET_IR_STATUS = 46
    IR_TX_RX_TEST = 47
    LAN_GW_ACTIVE = 240
    LAN_SUB_DEV_REQUEST = 241
    LAN_DELETE_SUB_DEV = 242
    LAN_REPORT_SUB_DEV = 243
    LAN_SCENE = 244
    LAN_PUBLISH_CLOUD_CONFIG = 245
    LAN_PUBLISH_APP_CONFIG = 246
    LAN_EXPORT_APP_CONFIG = 247
    LAN_PUBLISH_SCENE_PANEL = 248
    LAN_REMOVE_GW = 249
    LAN_CHECK_GW_UPDATE = 250
    LAN_GW_UPDATE = 251
    LAN_SET_GW_CHANNEL = 252


TUYA_CMD_UDP = 0
TUYA_CMD_AP_CONFIG = 1
TUYA_CMD_ACTIVE = 2
TUYA_CMD_BIND = 3
TUYA_CMD_RENAME_GW = 4
TUYA_CMD_RENAME_DEVICE = 5
TUYA_CMD_UNBIND = 6
TUYA_CMD_CONTROL = 7
TUYA_CMD_STATUS = 8
TUYA_CMD_HEART_BEAT = 9
TUYA_CMD_DP_QUERY = 10
TUYA_CMD_QUERY_WIFI = 11
TUYA_CMD_TOKEN_BIND = 12
TUYA_CMD_CONTROL_NEW = 13
TUYA_CMD_ENABLE_WIFI = 14
TUYA_CMD_DP_QUERY_NEW = 16
TUYA_CMD_SCENE_EXECUTE = 17
TUYA_CMD_UPDATEDPS = 18
TUYA_CMD_UDP_NEW = 19
TUYA_CMD_AP_CONFIG_NEW = 20
TUYA_CMD_GET_LOCAL_TIME = 28
TUYA_CMD_WEATHER_OPEN = 32
TUYA_CMD_WEATHER_DATA = 33
TUYA_CMD_STATE_UPLOAD_SYN = 34
TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
TUYA_CMD_HEART_BEAT_STOP = 37
TUYA_CMD_STREAM_TRANS = 38
TUYA_CMD_GET_WIFI_STATUS = 43
TUYA_CMD_WIFI_CONNECT_TEST = 44
TUYA_CMD_GET_MAC = 45
TUYA_CMD_GET_IR_STATUS = 46
TUYA_CMD_IR_TX_RX_TEST = 47
TUYA_CMD_LAN_GW_ACTIVE = 240
TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
TUYA_CMD_LAN_DELETE_SUB_DEV = 242
TUYA_CMD_LAN_REPORT_SUB_DEV = 243
TUYA_CMD_LAN_SCENE = 244
TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
TUYA_CMD_LAN_REMOVE_GW = 249
TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
TUYA_CMD_LAN_GW_UPDATE = 251
TUYA_CMD_LAN_SET_GW_CHANNEL = 252


class Protocol(IntEnum):
    """enum tuya_protocol"""
    V31 = 0
    V33 = 1
    V34 = 2
    V35 = 3


TUYA_PROTO_V31 = 0
TUYA_PROTO_V33 = 1
TUYA_PROTO_V34 = 2
TUYA_PROTO_V35 = 3


class SessionState(IntEnum):
    """enum tuya_session_state"""
    INVALID = 0
    STARTING = 1
    FINALIZING = 2
    ESTABLISHED = 3


TUYA_SESSION_INVALID = 0
TUYA_SESSION_STARTING = 1
TUYA_SESSION_FINALIZING = 2
TUYA_SESSION_ESTABLISHED = 3


class SocketState(IntEnum):
    """enum tuya_socket_state"""
    NO_SUCH_HOST = 0
    NO_SOCK_AVAIL = 1
    FAILED = 2
    DISCONNECTED = 3
    CONNECTING = 4
    CONNECTED = 5
    READY = 6
    RECEIVING = 7


TUYA_SOCK_NO_SUCH_HOST = 0
TUYA_SOCK_NO_SOCK_AVAIL = 1
TUYA_SOCK_FAILED = 2
TUYA_SOCK_DISCONNECTED = 3
TUYA_SOCK_CONNECTING = 4
TUYA_SOCK_CONNECTED = 5
TUYA_SOCK_READY = 6
TUYA_SOCK_RECEIVING = 7

TUYA_DEFAULT_PORT = 6668

TUYA_RECOMMENDED_BUFSIZE = 1024

TUYA_DEFAULT_RETRY_LIMIT = 5

TUYA_DEFAULT_RETRY_DELAY_MS = 100

TUYA_DEFAULT_TIMEOUT_MS = 1000


class ValueType(IntEnum):
    """enum tuya_value_type"""
    NONE = 0
    BOOL = 1
    INT = 2
    STR = 3
    JSON = 4
    NUMBER = 5


TUYA_VAL_NONE = 0
TUYA_VAL_BOOL = 1
TUYA_VAL_INT = 2
TUYA_VAL_STR = 3
TUYA_VAL_JSON = 4
TUYA_VAL_NUMBER = 5

TUYA_MAX_FRAME = 4096


# told of each frame sent or received
tuya_trace_fn = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_int)


def _tuya_trace_fn(fn):
    """A Python callable FN as a tuya_trace_fn (None: NULL)."""
    if fn is None:
        return ctypes.cast(None, tuya_trace_fn)

    def call(ctx, tx, buf, len_):
        return fn(ctx, tx, ctypes.string_at(buf, len_))

    return tuya_trace_fn(call)


# ---- Version ----


lib.tuya_version.argtypes = []
lib.tuya_version.restype = ctypes.c_char_p


def tuya_version():
    """the library's version, "0.2.0"."""
    r = lib.tuya_version()
    r = _str(r)
    return r


lib.tuya_abi_version.argtypes = []
lib.tuya_abi_version.restype = ctypes.c_int


def tuya_abi_version():
    """the ABI generation, raised only when a symbol changes meaning or goes."""
    r = lib.tuya_abi_version()
    return r


# ---- Status codes ----


lib.tuya_errstr.argtypes = [ctypes.c_int]
lib.tuya_errstr.restype = ctypes.c_char_p


def tuya_errstr(err):
    """the words for a status code."""
    r = lib.tuya_errstr(err)
    r = _str(r)
    return r


# ---- Tuya command types ----


# ---- Protocol versions ----


# ---- Session state ----


# ---- Socket state ----


# ---- Opaque device handle ----


# ---- Lifecycle ----


lib.tuya_create.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_create.restype = ctypes.c_void_p


def tuya_create(device_id, address, local_key, version):
    """a handle for a device, connected and its session negotiated.

    Deprecated: use tuya_open."""
    r = lib.tuya_create(_s(device_id), _s(address), _s(local_key), _s(version))
    return r


lib.tuya_alloc.argtypes = [ctypes.c_char_p]
lib.tuya_alloc.restype = ctypes.c_void_p


def tuya_alloc(version):
    """a handle for a device that speaks VERSION, not connected.

    Deprecated: use tuya_new."""
    r = lib.tuya_alloc(_s(version))
    return r


lib.tuya_destroy.argtypes = [ctypes.c_void_p]
lib.tuya_destroy.restype = None


def tuya_destroy(dev):
    """disconnect and free the handle.

    Deprecated: use tuya_free."""
    r = lib.tuya_destroy(dev)


# ---- Credentials ----


lib.tuya_set_credentials.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_set_credentials.restype = ctypes.c_int


def tuya_set_credentials(dev, device_id, local_key):
    """set the device id and local key."""
    r = lib.tuya_set_credentials(dev, _s(device_id), _s(local_key))
    return r


lib.tuya_get_device_id.argtypes = [ctypes.c_void_p]
lib.tuya_get_device_id.restype = ctypes.c_char_p


def tuya_get_device_id(dev):
    """the device id set.

    Deprecated: use tuya_device_id."""
    r = lib.tuya_get_device_id(dev)
    r = _str(r)
    return r


lib.tuya_get_local_key.argtypes = [ctypes.c_void_p]
lib.tuya_get_local_key.restype = ctypes.c_char_p


def tuya_get_local_key(dev):
    """the local key set.

    Deprecated: use tuya_local_key."""
    r = lib.tuya_get_local_key(dev)
    r = _str(r)
    return r


lib.tuya_get_ip.argtypes = [ctypes.c_void_p]
lib.tuya_get_ip.restype = ctypes.c_char_p


def tuya_get_ip(dev):
    """the address connected to.

    Deprecated: use tuya_host."""
    r = lib.tuya_get_ip(dev)
    r = _str(r)
    return r


# ---- Connection ----


lib.tuya_connect.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_connect.restype = ctypes.c_bool


def tuya_connect(dev, hostname):
    """connect to the device at HOSTNAME, port 6668.

    Deprecated: use tuya_connect_port."""
    r = lib.tuya_connect(dev, _s(hostname))
    return r


lib.tuya_disconnect.argtypes = [ctypes.c_void_p]
lib.tuya_disconnect.restype = None


def tuya_disconnect(dev):
    """close the connection."""
    r = lib.tuya_disconnect(dev)


lib.tuya_is_connected.argtypes = [ctypes.c_void_p]
lib.tuya_is_connected.restype = ctypes.c_bool


def tuya_is_connected(dev):
    """whether it is connected.

    Deprecated: use tuya_fd, -1 when not connected."""
    r = lib.tuya_is_connected(dev)
    return r


lib.tuya_reconnect.argtypes = [ctypes.c_void_p]
lib.tuya_reconnect.restype = ctypes.c_bool


def tuya_reconnect(dev):
    """connect again, and negotiate the session again in 3.4 and 3.5.

    Deprecated: use tuya_reconnect_rc."""
    r = lib.tuya_reconnect(dev)
    return r


lib.tuya_set_retry_limit.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_set_retry_limit.restype = None


def tuya_set_retry_limit(dev, limit):
    """how many times a round trip retries.

    Deprecated: use tuya_set_retry."""
    r = lib.tuya_set_retry_limit(dev, limit)


lib.tuya_set_retry_delay.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_set_retry_delay.restype = None


def tuya_set_retry_delay(dev, delay_ms):
    """the milliseconds between retries.

    Deprecated: use tuya_set_retry."""
    r = lib.tuya_set_retry_delay(dev, delay_ms)


lib.tuya_get_retry_limit.argtypes = [ctypes.c_void_p]
lib.tuya_get_retry_limit.restype = ctypes.c_int


def tuya_get_retry_limit(dev):
    """how many times a round trip retries.

    Deprecated: use tuya_retry_limit."""
    r = lib.tuya_get_retry_limit(dev)
    return r


lib.tuya_get_retry_delay.argtypes = [ctypes.c_void_p]
lib.tuya_get_retry_delay.restype = ctypes.c_int


def tuya_get_retry_delay(dev):
    """the milliseconds between retries.

    Deprecated: use tuya_retry_delay."""
    r = lib.tuya_get_retry_delay(dev)
    return r


# ---- Session negotiation (required for protocol 3.4+) ----


lib.tuya_negotiate_session.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_negotiate_session.restype = ctypes.c_bool


def tuya_negotiate_session(dev, local_key):
    """negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3).

    Deprecated: tuya_connect_port negotiates."""
    r = lib.tuya_negotiate_session(dev, _s(local_key))
    return r


lib.tuya_negotiate_session_start.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_negotiate_session_start.restype = ctypes.c_bool


def tuya_negotiate_session_start(dev, local_key):
    """send the first message of the negotiation.

    Deprecated: tuya_connect_port negotiates."""
    r = lib.tuya_negotiate_session_start(dev, _s(local_key))
    return r


lib.tuya_negotiate_session_finalize.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
lib.tuya_negotiate_session_finalize.restype = ctypes.c_bool


def tuya_negotiate_session_finalize(dev, buf, local_key):
    """finish the negotiation with the device's answer.

    Deprecated: tuya_connect_port negotiates."""
    _buf = bytes(buf)
    r = lib.tuya_negotiate_session_finalize(dev, _buf, len(_buf), _s(local_key))
    return r


# ---- State queries ----


lib.tuya_get_protocol.argtypes = [ctypes.c_void_p]
lib.tuya_get_protocol.restype = ctypes.c_int


def tuya_get_protocol(dev):
    """the protocol version.

    Deprecated: use tuya_protocol."""
    r = lib.tuya_get_protocol(dev)
    return r


lib.tuya_get_session_state.argtypes = [ctypes.c_void_p]
lib.tuya_get_session_state.restype = ctypes.c_int


def tuya_get_session_state(dev):
    """the state of the session.

    Deprecated: use tuya_session."""
    r = lib.tuya_get_session_state(dev)
    return r


lib.tuya_get_socket_state.argtypes = [ctypes.c_void_p]
lib.tuya_get_socket_state.restype = ctypes.c_int


def tuya_get_socket_state(dev):
    """the state of the connection.

    Deprecated: use tuya_socket."""
    r = lib.tuya_get_socket_state(dev)
    return r


lib.tuya_get_last_error.argtypes = [ctypes.c_void_p]
lib.tuya_get_last_error.restype = ctypes.c_int


def tuya_get_last_error(dev):
    """the last error of the connection, an errno value.

    Deprecated: use tuya_errno."""
    r = lib.tuya_get_last_error(dev)
    return r


lib.tuya_errno.argtypes = [ctypes.c_void_p]
lib.tuya_errno.restype = ctypes.c_int


def tuya_errno(dev):
    """the status code of the handle's last failing call, TUYA_OK when it succeeded."""
    r = lib.tuya_errno(dev)
    return r


# ---- Async mode ----


lib.tuya_set_async_mode.argtypes = [ctypes.c_void_p, ctypes.c_bool]
lib.tuya_set_async_mode.restype = None


def tuya_set_async_mode(dev, async_):
    """make receives return at once when nothing is waiting.

    Deprecated: use tuya_set_nonblocking."""
    r = lib.tuya_set_async_mode(dev, async_)


lib.tuya_is_socket_readable.argtypes = [ctypes.c_void_p]
lib.tuya_is_socket_readable.restype = ctypes.c_bool


def tuya_is_socket_readable(dev):
    """whether something is waiting to be read.

    Deprecated: use tuya_readable."""
    r = lib.tuya_is_socket_readable(dev)
    return r


lib.tuya_is_socket_writable.argtypes = [ctypes.c_void_p]
lib.tuya_is_socket_writable.restype = ctypes.c_bool


def tuya_is_socket_writable(dev):
    """whether the connection can be written.

    Deprecated: use tuya_writable."""
    r = lib.tuya_is_socket_writable(dev)
    return r


lib.tuya_set_session_ready.argtypes = [ctypes.c_void_p]
lib.tuya_set_session_ready.restype = ctypes.c_bool


def tuya_set_session_ready(dev):
    """mark the session ready (async use, 3.4 and 3.5).

    Deprecated: tuya_connect_port makes the session ready."""
    r = lib.tuya_set_session_ready(dev)
    return r


# ---- Message building and decoding ----


lib.tuya_build_message.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_build_message.restype = ctypes.c_int


def tuya_build_message(dev, cmd, payload, key):
    """a frame for CMD carrying PAYLOAD, into BUF.

    Deprecated: use tuya_frame_build.

    Returns (result, buf as bytes)."""
    _buf = ctypes.create_string_buffer(1024)
    r = lib.tuya_build_message(dev, _buf, cmd, _s(payload), _s(key))
    return r, _buf.raw[:r] if r > 0 else b""


lib.tuya_decode_message.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
lib.tuya_decode_message.restype = ctypes.c_void_p


def tuya_decode_message(dev, buf, key):
    """the payload of the frames in BUF.

    Deprecated: use tuya_frame_decode."""
    _buf = bytes(buf)
    r = lib.tuya_decode_message(dev, _buf, len(_buf), _s(key))
    r = _take(r)
    return r


lib.tuya_generate_payload.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_generate_payload.restype = ctypes.c_void_p


def tuya_generate_payload(dev, cmd, device_id, datapoints):
    """the JSON payload of CMD for a device.

    Deprecated: use tuya_frame_build with a NULL payload."""
    r = lib.tuya_generate_payload(dev, cmd, _s(device_id), _s(datapoints))
    r = _take(r)
    return r


# ---- Raw send/receive ----


lib.tuya_send.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_send.restype = ctypes.c_int


def tuya_send(dev, buf):
    """send bytes as they are.

    Deprecated: use tuya_send_raw."""
    _buf = bytes(buf)
    r = lib.tuya_send(dev, _buf, len(_buf))
    return r


lib.tuya_receive.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_int]
lib.tuya_receive.restype = ctypes.c_int


def tuya_receive(dev, maxsize, minsize):
    """receive bytes as they come.

    Deprecated: use tuya_recv_frame.

    Returns (result, buf as bytes)."""
    _buf = ctypes.create_string_buffer(max(int(maxsize), 1))
    r = lib.tuya_receive(dev, _buf, len(_buf), minsize)
    return r, _buf.raw[:r] if r > 0 else b""


# ---- High-level round-trip operations ----


lib.tuya_set_device22.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_set_device22.restype = None


def tuya_set_device22(dev, null_dps_json):
    """poll the data points named (device22 mode), or stop with NULL."""
    r = lib.tuya_set_device22(dev, _s(null_dps_json))


lib.tuya_is_device22.argtypes = [ctypes.c_void_p]
lib.tuya_is_device22.restype = ctypes.c_bool


def tuya_is_device22(dev):
    """whether device22 mode is on."""
    r = lib.tuya_is_device22(dev)
    return r


lib.tuya_set_value_bool.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_bool]
lib.tuya_set_value_bool.restype = ctypes.c_void_p


def tuya_set_value_bool(dev, dp, value):
    """set data point DP to a boolean.

    Deprecated: use tuya_set_bool."""
    r = lib.tuya_set_value_bool(dev, dp, value)
    r = _take(r)
    return r


lib.tuya_set_value_int.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
lib.tuya_set_value_int.restype = ctypes.c_void_p


def tuya_set_value_int(dev, dp, value):
    """set data point DP to an integer.

    Deprecated: use tuya_set_int."""
    r = lib.tuya_set_value_int(dev, dp, value)
    r = _take(r)
    return r


lib.tuya_set_value_string.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_char_p]
lib.tuya_set_value_string.restype = ctypes.c_void_p


def tuya_set_value_string(dev, dp, value):
    """set data point DP to a string.

    Deprecated: use tuya_set_str."""
    r = lib.tuya_set_value_string(dev, dp, _s(value))
    r = _take(r)
    return r


lib.tuya_set_value_float.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_double]
lib.tuya_set_value_float.restype = ctypes.c_void_p


def tuya_set_value_float(dev, dp, value):
    """set data point DP to a number.

    Deprecated: use tuya_set_double."""
    r = lib.tuya_set_value_float(dev, dp, value)
    r = _take(r)
    return r


lib.tuya_turn_on.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_turn_on.restype = ctypes.c_void_p


def tuya_turn_on(dev, switch_dp):
    """set the switch data point to true.

    Deprecated: use tuya_set_bool."""
    r = lib.tuya_turn_on(dev, switch_dp)
    r = _take(r)
    return r


lib.tuya_turn_off.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_turn_off.restype = ctypes.c_void_p


def tuya_turn_off(dev, switch_dp):
    """set the switch data point to false.

    Deprecated: use tuya_set_bool."""
    r = lib.tuya_turn_off(dev, switch_dp)
    r = _take(r)
    return r


lib.tuya_status.argtypes = [ctypes.c_void_p]
lib.tuya_status.restype = ctypes.c_void_p


def tuya_status(dev):
    """the device's data points.

    Deprecated: use tuya_refresh and the tuya_dp_* accessors."""
    r = lib.tuya_status(dev)
    r = _take(r)
    return r


lib.tuya_heartbeat.argtypes = [ctypes.c_void_p]
lib.tuya_heartbeat.restype = ctypes.c_void_p


def tuya_heartbeat(dev):
    """send a heartbeat.

    Deprecated: use tuya_ping."""
    r = lib.tuya_heartbeat(dev)
    r = _take(r)
    return r


# ---- Memory management ----


lib.tuya_free_string.argtypes = [ctypes.c_void_p]
lib.tuya_free_string.restype = None


def tuya_free_string(str_):
    """free a string the library returned to the caller.

    Deprecated: only for v1's strings; the 0.2.0 calls' strings are the handle's."""
    r = lib.tuya_free_string(str_)


# ---- Configuration files ----


lib.tuya_conf_load.argtypes = [ctypes.c_char_p]
lib.tuya_conf_load.restype = ctypes.c_void_p


def tuya_conf_load(path):
    """read seatuya.conf at PATH."""
    r = lib.tuya_conf_load(_s(path))
    return r


lib.tuya_conf_load_tinytuya.argtypes = [ctypes.c_char_p]
lib.tuya_conf_load_tinytuya.restype = ctypes.c_void_p


def tuya_conf_load_tinytuya(path):
    """read tinytuya.json at PATH."""
    r = lib.tuya_conf_load_tinytuya(_s(path))
    return r


lib.tuya_conf_error.argtypes = [ctypes.c_void_p]
lib.tuya_conf_error.restype = ctypes.c_char_p


def tuya_conf_error(conf):
    """why the file was not read, or NULL."""
    r = lib.tuya_conf_error(conf)
    r = _str(r)
    return r


lib.tuya_conf_get.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_conf_get.restype = ctypes.c_char_p


def tuya_conf_get(conf, table, key):
    """the value of KEY in [TABLE]."""
    r = lib.tuya_conf_get(conf, _s(table), _s(key))
    r = _str(r)
    return r


lib.tuya_conf_free.argtypes = [ctypes.c_void_p]
lib.tuya_conf_free.restype = None


def tuya_conf_free(conf):
    """free the handle."""
    r = lib.tuya_conf_free(conf)


# ---- Constants ----


# ---- The 0.2.0 interface: rules ----


# ---- Protocol names ----


lib.tuya_protocol_parse.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
lib.tuya_protocol_parse.restype = ctypes.c_int


def tuya_protocol_parse(s):
    """a protocol version from its name, "3.1" to "3.5".

    Returns (result, out)."""
    _out = ctypes.c_int()
    r = lib.tuya_protocol_parse(_s(s), ctypes.byref(_out))
    return r, _out.value


lib.tuya_protocol_name.argtypes = [ctypes.c_int]
lib.tuya_protocol_name.restype = ctypes.c_char_p


def tuya_protocol_name(p):
    """the name of a protocol version, "3.3"."""
    r = lib.tuya_protocol_name(p)
    r = _str(r)
    return r


# ---- Handles ----


lib.tuya_new.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_int]
lib.tuya_new.restype = ctypes.c_int


def tuya_new(proto):
    """a new handle, not connected, into *out.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_new(ctypes.byref(_out), proto)
    return r, _out.value


lib.tuya_open.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_open.restype = ctypes.c_int


def tuya_open(device_id, host, local_key, proto):
    """a new handle into *out, its credentials set, connected and negotiated.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_open(ctypes.byref(_out), _s(device_id), _s(host), _s(local_key), proto)
    return r, _out.value


lib.tuya_free.argtypes = [ctypes.c_void_p]
lib.tuya_free.restype = None


def tuya_free(dev):
    """disconnect and free a handle."""
    r = lib.tuya_free(dev)


lib.tuya_set_protocol.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_set_protocol.restype = ctypes.c_int


def tuya_set_protocol(dev, proto):
    """change the protocol of a handle that is not connected."""
    r = lib.tuya_set_protocol(dev, proto)
    return r


lib.tuya_device_id.argtypes = [ctypes.c_void_p]
lib.tuya_device_id.restype = ctypes.c_char_p


def tuya_device_id(dev):
    """the device id."""
    r = lib.tuya_device_id(dev)
    r = _str(r)
    return r


lib.tuya_local_key.argtypes = [ctypes.c_void_p]
lib.tuya_local_key.restype = ctypes.c_char_p


def tuya_local_key(dev):
    """the local key."""
    r = lib.tuya_local_key(dev)
    r = _str(r)
    return r


lib.tuya_host.argtypes = [ctypes.c_void_p]
lib.tuya_host.restype = ctypes.c_char_p


def tuya_host(dev):
    """the host it connects to."""
    r = lib.tuya_host(dev)
    r = _str(r)
    return r


lib.tuya_protocol.argtypes = [ctypes.c_void_p]
lib.tuya_protocol.restype = ctypes.c_int


def tuya_protocol(dev):
    """the protocol version."""
    r = lib.tuya_protocol(dev)
    return r


lib.tuya_session.argtypes = [ctypes.c_void_p]
lib.tuya_session.restype = ctypes.c_int


def tuya_session(dev):
    """the state of the session."""
    r = lib.tuya_session(dev)
    return r


lib.tuya_socket.argtypes = [ctypes.c_void_p]
lib.tuya_socket.restype = ctypes.c_int


def tuya_socket(dev):
    """the state of the socket."""
    r = lib.tuya_socket(dev)
    return r


# ---- Connection ----


lib.tuya_connect_port.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_connect_port.restype = ctypes.c_int


def tuya_connect_port(dev, host, port):
    """connect to a host and port and negotiate the session."""
    r = lib.tuya_connect_port(dev, _s(host), port)
    return r


lib.tuya_connect_resume.argtypes = [ctypes.c_void_p]
lib.tuya_connect_resume.restype = ctypes.c_int


def tuya_connect_resume(dev):
    """carry on a non-blocking connect."""
    r = lib.tuya_connect_resume(dev)
    return r


lib.tuya_reconnect_rc.argtypes = [ctypes.c_void_p]
lib.tuya_reconnect_rc.restype = ctypes.c_int


def tuya_reconnect_rc(dev):
    """reconnect to the same host, with a status code."""
    r = lib.tuya_reconnect_rc(dev)
    return r


lib.tuya_fd.argtypes = [ctypes.c_void_p]
lib.tuya_fd.restype = ctypes.c_ssize_t


def tuya_fd(dev):
    """the socket, for an event loop; -1 when not connected."""
    r = lib.tuya_fd(dev)
    return r


# ---- Timing and retry ----


lib.tuya_set_timeout.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_set_timeout.restype = ctypes.c_int


def tuya_set_timeout(dev, ms):
    """the deadline of a round trip, in milliseconds."""
    r = lib.tuya_set_timeout(dev, ms)
    return r


lib.tuya_set_retry.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
lib.tuya_set_retry.restype = ctypes.c_int


def tuya_set_retry(dev, limit, delay_ms):
    """how often, and how far apart, a failed exchange is retried."""
    r = lib.tuya_set_retry(dev, limit, delay_ms)
    return r


lib.tuya_timeout.argtypes = [ctypes.c_void_p]
lib.tuya_timeout.restype = ctypes.c_int


def tuya_timeout(dev):
    """the deadline of a round trip, in milliseconds."""
    r = lib.tuya_timeout(dev)
    return r


lib.tuya_retry_limit.argtypes = [ctypes.c_void_p]
lib.tuya_retry_limit.restype = ctypes.c_int


def tuya_retry_limit(dev):
    """how often a failed exchange is retried."""
    r = lib.tuya_retry_limit(dev)
    return r


lib.tuya_retry_delay.argtypes = [ctypes.c_void_p]
lib.tuya_retry_delay.restype = ctypes.c_int


def tuya_retry_delay(dev):
    """the milliseconds between retries."""
    r = lib.tuya_retry_delay(dev)
    return r


lib.tuya_set_nonblocking.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_set_nonblocking.restype = ctypes.c_int


def tuya_set_nonblocking(dev, enable):
    """non-blocking mode on (1) or off (0)."""
    r = lib.tuya_set_nonblocking(dev, enable)
    return r


# ---- Poll set (device22) ----


lib.tuya_set_poll_dps.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint16), ctypes.c_int]
lib.tuya_set_poll_dps.restype = ctypes.c_int


def tuya_set_poll_dps(dev, dps):
    """the data points a device22 status query asks for."""
    _dps = list(dps or ())
    _dps_c = (ctypes.c_uint16 * max(len(_dps), 1))(*_dps)
    r = lib.tuya_set_poll_dps(dev, _dps_c, len(_dps))
    return r


# ---- Data points ----


lib.tuya_refresh.argtypes = [ctypes.c_void_p]
lib.tuya_refresh.restype = ctypes.c_int


def tuya_refresh(dev):
    """ask the device for its data points and keep them on the handle."""
    r = lib.tuya_refresh(dev)
    return r


lib.tuya_ping.argtypes = [ctypes.c_void_p]
lib.tuya_ping.restype = ctypes.c_int


def tuya_ping(dev):
    """a heartbeat: whether the device answers."""
    r = lib.tuya_ping(dev)
    return r


lib.tuya_dp_count.argtypes = [ctypes.c_void_p]
lib.tuya_dp_count.restype = ctypes.c_int


def tuya_dp_count(dev):
    """how many data points the handle holds."""
    r = lib.tuya_dp_count(dev)
    return r


lib.tuya_dp_index.argtypes = [ctypes.c_void_p, ctypes.c_uint16]
lib.tuya_dp_index.restype = ctypes.c_int


def tuya_dp_index(dev, dp):
    """the position of data point dp, or -1."""
    r = lib.tuya_dp_index(dev, dp)
    return r


lib.tuya_dp_id_at.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_dp_id_at.restype = ctypes.c_uint16


def tuya_dp_id_at(dev, i):
    """the id of the data point at position i."""
    r = lib.tuya_dp_id_at(dev, i)
    return r


lib.tuya_dp_type_at.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_dp_type_at.restype = ctypes.c_int


def tuya_dp_type_at(dev, i):
    """the kind of the value at position i, enum tuya_value_type."""
    r = lib.tuya_dp_type_at(dev, i)
    return r


lib.tuya_dp_int_at.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_dp_int_at.restype = ctypes.c_int32


def tuya_dp_int_at(dev, i):
    """the value at position i, a bool or int."""
    r = lib.tuya_dp_int_at(dev, i)
    return r


lib.tuya_dp_str_at.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_dp_str_at.restype = ctypes.c_char_p


def tuya_dp_str_at(dev, i):
    """the value at position i as text."""
    r = lib.tuya_dp_str_at(dev, i)
    r = _str(r)
    return r


lib.tuya_status_json.argtypes = [ctypes.c_void_p]
lib.tuya_status_json.restype = ctypes.c_char_p


def tuya_status_json(dev):
    """the data points as the device sent them, JSON."""
    r = lib.tuya_status_json(dev)
    r = _str(r)
    return r


# ---- Writing data points ----


lib.tuya_write_begin.argtypes = [ctypes.c_void_p]
lib.tuya_write_begin.restype = ctypes.c_int


def tuya_write_begin(dev):
    """open a batch of writes."""
    r = lib.tuya_write_begin(dev)
    return r


lib.tuya_write_bool.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_int]
lib.tuya_write_bool.restype = ctypes.c_int


def tuya_write_bool(dev, dp, value):
    """add a bool (0 or 1) to the batch."""
    r = lib.tuya_write_bool(dev, dp, value)
    return r


lib.tuya_write_int.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_int32]
lib.tuya_write_int.restype = ctypes.c_int


def tuya_write_int(dev, dp, value):
    """add an integer to the batch."""
    r = lib.tuya_write_int(dev, dp, value)
    return r


lib.tuya_write_str.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_char_p]
lib.tuya_write_str.restype = ctypes.c_int


def tuya_write_str(dev, dp, value):
    """add a string to the batch."""
    r = lib.tuya_write_str(dev, dp, _s(value))
    return r


lib.tuya_write_double.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_double]
lib.tuya_write_double.restype = ctypes.c_int


def tuya_write_double(dev, dp, value):
    """add a number with a fraction to the batch."""
    r = lib.tuya_write_double(dev, dp, value)
    return r


lib.tuya_write_commit.argtypes = [ctypes.c_void_p]
lib.tuya_write_commit.restype = ctypes.c_int


def tuya_write_commit(dev):
    """send the batch in one frame and keep the answer."""
    r = lib.tuya_write_commit(dev)
    return r


lib.tuya_write_abort.argtypes = [ctypes.c_void_p]
lib.tuya_write_abort.restype = None


def tuya_write_abort(dev):
    """drop the batch."""
    r = lib.tuya_write_abort(dev)


lib.tuya_set_bool.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_int]
lib.tuya_set_bool.restype = ctypes.c_int


def tuya_set_bool(dev, dp, value):
    """write one bool (0 or 1)."""
    r = lib.tuya_set_bool(dev, dp, value)
    return r


lib.tuya_set_int.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_int32]
lib.tuya_set_int.restype = ctypes.c_int


def tuya_set_int(dev, dp, value):
    """write one integer."""
    r = lib.tuya_set_int(dev, dp, value)
    return r


lib.tuya_set_str.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_char_p]
lib.tuya_set_str.restype = ctypes.c_int


def tuya_set_str(dev, dp, value):
    """write one string."""
    r = lib.tuya_set_str(dev, dp, _s(value))
    return r


lib.tuya_set_double.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_double]
lib.tuya_set_double.restype = ctypes.c_int


def tuya_set_double(dev, dp, value):
    """write one number with a fraction."""
    r = lib.tuya_set_double(dev, dp, value)
    return r


# ---- Raw frames ----


lib.tuya_frame_build.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_frame_build.restype = ctypes.c_int


def tuya_frame_build(dev, cmd, payload, cap=4096):
    """an encrypted frame for a command, into the caller's buffer.

    Returns (result, out as bytes)."""
    _out = ctypes.create_string_buffer(max(int(cap), 1))
    r = lib.tuya_frame_build(dev, cmd, _s(payload), _out, len(_out))
    return r, _out.raw[:r] if r > 0 else b""


lib.tuya_frame_decode.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_frame_decode.restype = ctypes.c_int


def tuya_frame_decode(dev, in_):
    """decrypt a received frame and keep its data points."""
    _in = bytes(in_)
    r = lib.tuya_frame_decode(dev, _in, len(_in))
    return r


lib.tuya_send_raw.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_send_raw.restype = ctypes.c_int


def tuya_send_raw(dev, buf):
    """send bytes as they are."""
    _buf = bytes(buf)
    r = lib.tuya_send_raw(dev, _buf, len(_buf))
    return r


lib.tuya_recv_raw.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_recv_raw.restype = ctypes.c_int


def tuya_recv_raw(dev, cap=4096):
    """receive what bytes there are.

    Returns (result, buf as bytes)."""
    _buf = ctypes.create_string_buffer(max(int(cap), 1))
    r = lib.tuya_recv_raw(dev, _buf, len(_buf))
    return r, _buf.raw[:r] if r > 0 else b""


lib.tuya_recv_frame.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_int]
lib.tuya_recv_frame.restype = ctypes.c_int


def tuya_recv_frame(dev, cap, minsize):
    """receive one whole frame.

    Returns (result, buf as bytes)."""
    _buf = ctypes.create_string_buffer(max(int(cap), 1))
    r = lib.tuya_recv_frame(dev, _buf, len(_buf), minsize)
    return r, _buf.raw[:r] if r > 0 else b""


lib.tuya_readable.argtypes = [ctypes.c_void_p]
lib.tuya_readable.restype = ctypes.c_int


def tuya_readable(dev):
    """1 when a receive would not wait."""
    r = lib.tuya_readable(dev)
    return r


lib.tuya_writable.argtypes = [ctypes.c_void_p]
lib.tuya_writable.restype = ctypes.c_int


def tuya_writable(dev):
    """1 when a send would not wait."""
    r = lib.tuya_writable(dev)
    return r


lib.tuya_set_trace.argtypes = [ctypes.c_void_p, tuya_trace_fn, ctypes.c_void_p]
lib.tuya_set_trace.restype = None


def tuya_set_trace(dev, cb, ctx):
    """a function told of every frame, for debugging."""
    _cb = _tuya_trace_fn(cb)
    r = lib.tuya_set_trace(dev, _cb, ctx)
    _callbacks[("tuya_set_trace", dev)] = _cb


# ---- The handshake, step by step ----


lib.tuya_connect_tcp.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_connect_tcp.restype = ctypes.c_int


def tuya_connect_tcp(dev, host, port):
    """connect to a host and port without the handshake."""
    r = lib.tuya_connect_tcp(dev, _s(host), port)
    return r


lib.tuya_session_begin.argtypes = [ctypes.c_void_p]
lib.tuya_session_begin.restype = ctypes.c_int


def tuya_session_begin(dev):
    """send the handshake's opening frame."""
    r = lib.tuya_session_begin(dev)
    return r


lib.tuya_session_end.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_session_end.restype = ctypes.c_int


def tuya_session_end(dev, in_):
    """check the device's answer and send the closing frame."""
    _in = bytes(in_)
    r = lib.tuya_session_end(dev, _in, len(_in))
    return r
