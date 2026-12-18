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
    names = ["libseatuya.so.2", "libseatuya.so", "libseatuya.2.dylib",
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
    ERR_ABSENT = -14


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
TUYA_ERR_ABSENT = -14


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


class ReportState(IntEnum):
    """enum tuya_report_state"""
    UNASKED = 0
    DECLINED = 1
    ACCEPTED = 2
    SENT = 3


TUYA_REPORT_UNASKED = 0
TUYA_REPORT_DECLINED = 1
TUYA_REPORT_ACCEPTED = 2
TUYA_REPORT_SENT = 3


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


# ---- Rules ----


# ---- Tuya command types ----


# ---- Protocol versions ----


# ---- Session state ----


# ---- Socket state ----


# ---- Opaque device handle ----


# ---- Constants ----


# ---- Protocol names ----


lib.tuya_protocol_parse.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_int)]
lib.tuya_protocol_parse.restype = ctypes.c_int


def tuya_protocol_parse(s):
    """a protocol version from its name, "3.1" to "3.5".

    Returns (result, out)."""
    _out = ctypes.c_int()
    r = lib.tuya_protocol_parse(_s(s), ctypes.byref(_out))
    return r, _out.value


lib.tuya_protocol_name.argtypes = [ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_protocol_name.restype = ctypes.c_int


def tuya_protocol_name(p):
    """the name of a protocol version, "3.3", into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_protocol_name(p, ctypes.byref(_out))
    return r, _out.value


# ---- Handles ----


lib.tuya_new.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_char_p]
lib.tuya_new.restype = ctypes.c_int


def tuya_new(version):
    """a new handle, not connected, into *out.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_new(ctypes.byref(_out), _s(version))
    return r, _out.value


lib.tuya_open.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_open.restype = ctypes.c_int


def tuya_open(device_id, host, local_key, version):
    """a new handle into *out, its credentials set, connected and negotiated.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_open(ctypes.byref(_out), _s(device_id), _s(host), _s(local_key), _s(version))
    return r, _out.value


lib.tuya_free.argtypes = [ctypes.c_void_p]
lib.tuya_free.restype = None


def tuya_free(dev):
    """disconnect and free a handle."""
    r = lib.tuya_free(dev)


lib.tuya_set_protocol.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_set_protocol.restype = ctypes.c_int


def tuya_set_protocol(dev, version):
    """change the protocol of a handle that is not connected."""
    r = lib.tuya_set_protocol(dev, _s(version))
    return r


lib.tuya_overlay_apply.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_overlay_apply.restype = ctypes.c_int


def tuya_overlay_apply(dev, product_id, config_stem):
    """set a handle's protocol and device22 from what is known of the product."""
    r = lib.tuya_overlay_apply(dev, _s(product_id), _s(config_stem))
    return r


lib.tuya_set_credentials.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_set_credentials.restype = ctypes.c_int


def tuya_set_credentials(dev, device_id, local_key):
    """set the device id and local key."""
    r = lib.tuya_set_credentials(dev, _s(device_id), _s(local_key))
    return r


lib.tuya_device_id.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_device_id.restype = ctypes.c_int


def tuya_device_id(dev):
    """the device id, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_device_id(dev, ctypes.byref(_out))
    return r, _out.value


lib.tuya_local_key.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_local_key.restype = ctypes.c_int


def tuya_local_key(dev):
    """the local key, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_local_key(dev, ctypes.byref(_out))
    return r, _out.value


lib.tuya_host.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_host.restype = ctypes.c_int


def tuya_host(dev):
    """the host it connects to, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_host(dev, ctypes.byref(_out))
    return r, _out.value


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


lib.tuya_errno.argtypes = [ctypes.c_void_p]
lib.tuya_errno.restype = ctypes.c_int


def tuya_errno(dev):
    """the status code of the handle's last failing call, TUYA_OK when it succeeded."""
    r = lib.tuya_errno(dev)
    return r


# ---- Connection ----


lib.tuya_connect.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_connect.restype = ctypes.c_int


def tuya_connect(dev, host, port):
    """connect to a host and port and negotiate the session."""
    r = lib.tuya_connect(dev, _s(host), port)
    return r


lib.tuya_connect_resume.argtypes = [ctypes.c_void_p]
lib.tuya_connect_resume.restype = ctypes.c_int


def tuya_connect_resume(dev):
    """carry on a non-blocking connect."""
    r = lib.tuya_connect_resume(dev)
    return r


lib.tuya_disconnect.argtypes = [ctypes.c_void_p]
lib.tuya_disconnect.restype = None


def tuya_disconnect(dev):
    """close the connection."""
    r = lib.tuya_disconnect(dev)


lib.tuya_reconnect.argtypes = [ctypes.c_void_p]
lib.tuya_reconnect.restype = ctypes.c_int


def tuya_reconnect(dev):
    """reconnect to the same host, with a status code."""
    r = lib.tuya_reconnect(dev)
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


# ---- device22 ----


lib.tuya_set_poll_dps.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint16), ctypes.c_int]
lib.tuya_set_poll_dps.restype = ctypes.c_int


def tuya_set_poll_dps(dev, dps):
    """the data points a device22 status query asks for."""
    _dps = list(dps or ())
    _dps_c = (ctypes.c_uint16 * max(len(_dps), 1))(*_dps)
    r = lib.tuya_set_poll_dps(dev, _dps_c, len(_dps))
    return r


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


lib.tuya_dp_str_at.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_dp_str_at.restype = ctypes.c_int


def tuya_dp_str_at(dev, i):
    """the value at position i as text, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_dp_str_at(dev, i, ctypes.byref(_out))
    return r, _out.value


lib.tuya_status_json.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_status_json.restype = ctypes.c_int


def tuya_status_json(dev):
    """the data points as the device sent them, JSON, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_status_json(dev, ctypes.byref(_out))
    return r, _out.value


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


lib.tuya_write_number.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_char_p]
lib.tuya_write_number.restype = ctypes.c_int


def tuya_write_number(dev, dp, text):
    """add a number, given as text, to the batch."""
    r = lib.tuya_write_number(dev, dp, _s(text))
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


lib.tuya_set_number.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_char_p]
lib.tuya_set_number.restype = ctypes.c_int


def tuya_set_number(dev, dp, text):
    """write one number, given as text."""
    r = lib.tuya_set_number(dev, dp, _s(text))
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


lib.tuya_send.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_send.restype = ctypes.c_int


def tuya_send(dev, buf):
    """send bytes as they are."""
    _buf = bytes(buf)
    r = lib.tuya_send(dev, _buf, len(_buf))
    return r


lib.tuya_recv.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_recv.restype = ctypes.c_int


def tuya_recv(dev, cap=4096):
    """receive what bytes there are.

    Returns (result, buf as bytes)."""
    _buf = ctypes.create_string_buffer(max(int(cap), 1))
    r = lib.tuya_recv(dev, _buf, len(_buf))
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


# ---- Configuration files ----


lib.tuya_conf_load.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
lib.tuya_conf_load.restype = ctypes.c_int


def tuya_conf_load(path):
    """read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_conf_load(_s(path), ctypes.byref(_out))
    return r, _out.value


lib.tuya_conf_load_tinytuya.argtypes = [ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
lib.tuya_conf_load_tinytuya.restype = ctypes.c_int


def tuya_conf_load_tinytuya(path):
    """read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_conf_load_tinytuya(_s(path), ctypes.byref(_out))
    return r, _out.value


lib.tuya_conf_error.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_conf_error.restype = ctypes.c_int


def tuya_conf_error(conf):
    """why the file was not read: the code, and the words into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_conf_error(conf, ctypes.byref(_out))
    return r, _out.value


lib.tuya_conf_get.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_conf_get.restype = ctypes.c_int


def tuya_conf_get(conf, table, key):
    """the value of KEY in [TABLE], into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_conf_get(conf, _s(table), _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_conf_set.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_conf_set.restype = ctypes.c_int


def tuya_conf_set(path, table, key, value):
    """write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept."""
    r = lib.tuya_conf_set(_s(path), _s(table), _s(key), _s(value))
    return r


lib.tuya_conf_free.argtypes = [ctypes.c_void_p]
lib.tuya_conf_free.restype = None


def tuya_conf_free(conf):
    """free the handle."""
    r = lib.tuya_conf_free(conf)


# ---- Models and entities ----


lib.tuya_model_count.argtypes = []
lib.tuya_model_count.restype = ctypes.c_int


def tuya_model_count():
    """how many models there are."""
    r = lib.tuya_model_count()
    return r


lib.tuya_model_at.argtypes = [ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_model_at.restype = ctypes.c_int


def tuya_model_at(i):
    """the stem of the Ith model (0 up, in the order of the stems), into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_model_at(i, ctypes.byref(_out))
    return r, _out.value


lib.tuya_model_for_product.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_model_for_product.restype = ctypes.c_int


def tuya_model_for_product(product_id, i):
    """the stem of the Ith model that lists the product id (run-time models first), into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_model_for_product(_s(product_id), i, ctypes.byref(_out))
    return r, _out.value


lib.tuya_model_info.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_model_info.restype = ctypes.c_int


def tuya_model_info(stem, key):
    """a fact about the model of STEM, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_model_info(_s(stem), _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_model_load.argtypes = [ctypes.c_char_p]
lib.tuya_model_load.restype = ctypes.c_int


def tuya_model_load(path):
    """load the models of a .device file, or of every one in a directory, over those held: how many."""
    r = lib.tuya_model_load(_s(path))
    return r


lib.tuya_model_error.argtypes = [ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_model_error.restype = ctypes.c_int


def tuya_model_error():
    """what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_model_error(ctypes.byref(_out))
    return r, _out.value


lib.tuya_set_model.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_set_model.restype = ctypes.c_int


def tuya_set_model(dev, stem_or_product):
    """set a device's model, by stem or product id."""
    r = lib.tuya_set_model(dev, _s(stem_or_product))
    return r


lib.tuya_match_model.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_match_model.restype = ctypes.c_int


def tuya_match_model(dev, product_id):
    """the stem of the model a product id would get on this device, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_match_model(dev, _s(product_id), ctypes.byref(_out))
    return r, _out.value


lib.tuya_device_model.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_device_model.restype = ctypes.c_int


def tuya_device_model(dev):
    """the stem of a device's model, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_device_model(dev, ctypes.byref(_out))
    return r, _out.value


lib.tuya_entity_count.argtypes = [ctypes.c_void_p]
lib.tuya_entity_count.restype = ctypes.c_int


def tuya_entity_count(dev):
    """how many entities a device's model has."""
    r = lib.tuya_entity_count(dev)
    return r


lib.tuya_entity_at.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_entity_at.restype = ctypes.c_int


def tuya_entity_at(dev, i):
    """the key of the Ith entity, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_entity_at(dev, i, ctypes.byref(_out))
    return r, _out.value


lib.tuya_entity_info.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_entity_info.restype = ctypes.c_int


def tuya_entity_info(dev, ent, key):
    """a fact about an entity, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_entity_info(dev, _s(ent), _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_prop_count.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_prop_count.restype = ctypes.c_int


def tuya_prop_count(dev, ent):
    """how many properties an entity has."""
    r = lib.tuya_prop_count(dev, _s(ent))
    return r


lib.tuya_prop_at.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_prop_at.restype = ctypes.c_int


def tuya_prop_at(dev, ent, i):
    """the name of the Ith property of an entity, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_prop_at(dev, _s(ent), i, ctypes.byref(_out))
    return r, _out.value


lib.tuya_prop_info.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_prop_info.restype = ctypes.c_int


def tuya_prop_info(dev, ent, prop, key):
    """a fact about a property, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_prop_info(dev, _s(ent), _s(prop), _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_get.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_get.restype = ctypes.c_int


def tuya_get(dev, ent, prop):
    """the value of a property, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_get(dev, _s(ent), _s(prop), ctypes.byref(_out))
    return r, _out.value


lib.tuya_set.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_set.restype = ctypes.c_int


def tuya_set(dev, ent, prop, value):
    """set a property to a value, by the rules of the model."""
    r = lib.tuya_set(dev, _s(ent), _s(prop), _s(value))
    return r


lib.tuya_set_preview.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_set_preview.restype = ctypes.c_int


def tuya_set_preview(dev, ent, prop, value):
    """the ID=JSON lines tuya_set would write, into *out; writes nothing.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_set_preview(dev, _s(ent), _s(prop), _s(value), ctypes.byref(_out))
    return r, _out.value


lib.tuya_entity_error.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_entity_error.restype = ctypes.c_int


def tuya_entity_error(dev):
    """why the last entity call failed, into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_entity_error(dev, ctypes.byref(_out))
    return r, _out.value


lib.tuya_prop_has_value.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_prop_has_value.restype = ctypes.c_int


def tuya_prop_has_value(dev, ent, prop):
    """TUYA_OK when a property has a value now."""
    r = lib.tuya_prop_has_value(dev, _s(ent), _s(prop))
    return r


lib.tuya_prop_int.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_prop_int.restype = ctypes.c_int32


def tuya_prop_int(dev, ent, prop):
    """a property's value as an int (0 when it has none)."""
    r = lib.tuya_prop_int(dev, _s(ent), _s(prop))
    return r


lib.tuya_prop_float.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_prop_float.restype = ctypes.c_double


def tuya_prop_float(dev, ent, prop):
    """a property's value as a double (0 when it has none)."""
    r = lib.tuya_prop_float(dev, _s(ent), _s(prop))
    return r


lib.tuya_prop_bool.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_prop_bool.restype = ctypes.c_int


def tuya_prop_bool(dev, ent, prop):
    """a property's value as 0 or 1 (0 when it has none)."""
    r = lib.tuya_prop_bool(dev, _s(ent), _s(prop))
    return r


lib.tuya_prop_set_int.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int32]
lib.tuya_prop_set_int.restype = ctypes.c_int


def tuya_prop_set_int(dev, ent, prop, value):
    """set a property to an int, by the rules of the model."""
    r = lib.tuya_prop_set_int(dev, _s(ent), _s(prop), value)
    return r


lib.tuya_prop_set_float.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_double]
lib.tuya_prop_set_float.restype = ctypes.c_int


def tuya_prop_set_float(dev, ent, prop, value):
    """set a property to a double, by the rules of the model."""
    r = lib.tuya_prop_set_float(dev, _s(ent), _s(prop), value)
    return r


lib.tuya_prop_set_bool.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_int]
lib.tuya_prop_set_bool.restype = ctypes.c_int


def tuya_prop_set_bool(dev, ent, prop, value):
    """set a property to 0 or 1, by the rules of the model."""
    r = lib.tuya_prop_set_bool(dev, _s(ent), _s(prop), value)
    return r


# ---- Device classes ----


lib.tuya_obj_open.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
lib.tuya_obj_open.restype = ctypes.c_int


def tuya_obj_open(dev):
    """an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none).

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_obj_open(dev, ctypes.byref(_out))
    return r, _out.value


lib.tuya_obj_free.argtypes = [ctypes.c_void_p]
lib.tuya_obj_free.restype = None


def tuya_obj_free(o):
    """free the handle."""
    r = lib.tuya_obj_free(o)


lib.tuya_obj_role_dp.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_obj_role_dp.restype = ctypes.c_int


def tuya_obj_role_dp(o, role):
    """obj role dp (seatuya_class(3))."""
    r = lib.tuya_obj_role_dp(o, _s(role))
    return r


lib.tuya_obj_has_role.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_obj_has_role.restype = ctypes.c_int


def tuya_obj_has_role(o, role):
    """obj has role (seatuya_class(3))."""
    r = lib.tuya_obj_has_role(o, _s(role))
    return r


lib.tuya_is.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_is.restype = ctypes.c_int


def tuya_is(o, stem):
    """is (seatuya_class(3))."""
    r = lib.tuya_is(o, _s(stem))
    return r


lib.tuya_obj_get_num.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_obj_get_num.restype = ctypes.c_double


def tuya_obj_get_num(o, role):
    """obj get num (seatuya_class(3))."""
    r = lib.tuya_obj_get_num(o, _s(role))
    return r


lib.tuya_obj_get_bool.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_obj_get_bool.restype = ctypes.c_int


def tuya_obj_get_bool(o, role):
    """obj get bool (seatuya_class(3))."""
    r = lib.tuya_obj_get_bool(o, _s(role))
    return r


lib.tuya_switchable_on.argtypes = [ctypes.c_void_p]
lib.tuya_switchable_on.restype = ctypes.c_int


def tuya_switchable_on(o):
    """switchable on (seatuya_class(3))."""
    r = lib.tuya_switchable_on(o)
    return r


lib.tuya_switchable_off.argtypes = [ctypes.c_void_p]
lib.tuya_switchable_off.restype = ctypes.c_int


def tuya_switchable_off(o):
    """switchable off (seatuya_class(3))."""
    r = lib.tuya_switchable_off(o)
    return r


lib.tuya_switchable_toggle.argtypes = [ctypes.c_void_p]
lib.tuya_switchable_toggle.restype = ctypes.c_int


def tuya_switchable_toggle(o):
    """switchable toggle (seatuya_class(3))."""
    r = lib.tuya_switchable_toggle(o)
    return r


lib.tuya_switchable_is_on.argtypes = [ctypes.c_void_p]
lib.tuya_switchable_is_on.restype = ctypes.c_int


def tuya_switchable_is_on(o):
    """switchable is on (seatuya_class(3))."""
    r = lib.tuya_switchable_is_on(o)
    return r


lib.tuya_dimmable_set_percent.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_dimmable_set_percent.restype = ctypes.c_int


def tuya_dimmable_set_percent(o, pct):
    """dimmable set percent (seatuya_class(3))."""
    r = lib.tuya_dimmable_set_percent(o, pct)
    return r


lib.tuya_dimmable_get_percent.argtypes = [ctypes.c_void_p]
lib.tuya_dimmable_get_percent.restype = ctypes.c_int


def tuya_dimmable_get_percent(o):
    """dimmable get percent (seatuya_class(3))."""
    r = lib.tuya_dimmable_get_percent(o)
    return r


lib.tuya_mode_set.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
lib.tuya_mode_set.restype = ctypes.c_int


def tuya_mode_set(o, role, mode):
    """mode set (seatuya_class(3))."""
    r = lib.tuya_mode_set(o, _s(role), _s(mode))
    return r


lib.tuya_climate_set_temp.argtypes = [ctypes.c_void_p, ctypes.c_double]
lib.tuya_climate_set_temp.restype = ctypes.c_int


def tuya_climate_set_temp(o, celsius):
    """climate set temp (seatuya_class(3))."""
    r = lib.tuya_climate_set_temp(o, celsius)
    return r


lib.tuya_climate_get_temp.argtypes = [ctypes.c_void_p]
lib.tuya_climate_get_temp.restype = ctypes.c_double


def tuya_climate_get_temp(o):
    """climate get temp (seatuya_class(3))."""
    r = lib.tuya_climate_get_temp(o)
    return r


lib.tuya_climate_set_mode.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_climate_set_mode.restype = ctypes.c_int


def tuya_climate_set_mode(o, mode):
    """climate set mode (seatuya_class(3))."""
    r = lib.tuya_climate_set_mode(o, _s(mode))
    return r


lib.tuya_climate_set_preset.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_climate_set_preset.restype = ctypes.c_int


def tuya_climate_set_preset(o, preset):
    """climate set preset (seatuya_class(3))."""
    r = lib.tuya_climate_set_preset(o, _s(preset))
    return r


lib.tuya_bulb_on.argtypes = [ctypes.c_void_p]
lib.tuya_bulb_on.restype = ctypes.c_int


def tuya_bulb_on(o):
    """bulb on (seatuya_class(3))."""
    r = lib.tuya_bulb_on(o)
    return r


lib.tuya_bulb_off.argtypes = [ctypes.c_void_p]
lib.tuya_bulb_off.restype = ctypes.c_int


def tuya_bulb_off(o):
    """bulb off (seatuya_class(3))."""
    r = lib.tuya_bulb_off(o)
    return r


lib.tuya_bulb_set_brightness.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_bulb_set_brightness.restype = ctypes.c_int


def tuya_bulb_set_brightness(o, pct):
    """bulb set brightness (seatuya_class(3))."""
    r = lib.tuya_bulb_set_brightness(o, pct)
    return r


lib.tuya_bulb_set_color_temp.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_bulb_set_color_temp.restype = ctypes.c_int


def tuya_bulb_set_color_temp(o, pct):
    """bulb set color temp (seatuya_class(3))."""
    r = lib.tuya_bulb_set_color_temp(o, pct)
    return r


lib.tuya_outlet_on.argtypes = [ctypes.c_void_p]
lib.tuya_outlet_on.restype = ctypes.c_int


def tuya_outlet_on(o):
    """outlet on (seatuya_class(3))."""
    r = lib.tuya_outlet_on(o)
    return r


lib.tuya_outlet_off.argtypes = [ctypes.c_void_p]
lib.tuya_outlet_off.restype = ctypes.c_int


def tuya_outlet_off(o):
    """outlet off (seatuya_class(3))."""
    r = lib.tuya_outlet_off(o)
    return r


lib.tuya_outlet_power_w.argtypes = [ctypes.c_void_p]
lib.tuya_outlet_power_w.restype = ctypes.c_double


def tuya_outlet_power_w(o):
    """outlet power w (seatuya_class(3))."""
    r = lib.tuya_outlet_power_w(o)
    return r


lib.tuya_outlet_energy_kwh.argtypes = [ctypes.c_void_p]
lib.tuya_outlet_energy_kwh.restype = ctypes.c_double


def tuya_outlet_energy_kwh(o):
    """outlet energy kwh (seatuya_class(3))."""
    r = lib.tuya_outlet_energy_kwh(o)
    return r


lib.tuya_cover_open.argtypes = [ctypes.c_void_p]
lib.tuya_cover_open.restype = ctypes.c_int


def tuya_cover_open(o):
    """cover open (seatuya_class(3))."""
    r = lib.tuya_cover_open(o)
    return r


lib.tuya_cover_close.argtypes = [ctypes.c_void_p]
lib.tuya_cover_close.restype = ctypes.c_int


def tuya_cover_close(o):
    """cover close (seatuya_class(3))."""
    r = lib.tuya_cover_close(o)
    return r


lib.tuya_cover_stop.argtypes = [ctypes.c_void_p]
lib.tuya_cover_stop.restype = ctypes.c_int


def tuya_cover_stop(o):
    """cover stop (seatuya_class(3))."""
    r = lib.tuya_cover_stop(o)
    return r


lib.tuya_cover_set_position.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_cover_set_position.restype = ctypes.c_int


def tuya_cover_set_position(o, pct):
    """cover set position (seatuya_class(3))."""
    r = lib.tuya_cover_set_position(o, pct)
    return r


lib.tuya_cover_get_position.argtypes = [ctypes.c_void_p]
lib.tuya_cover_get_position.restype = ctypes.c_int


def tuya_cover_get_position(o):
    """cover get position (seatuya_class(3))."""
    r = lib.tuya_cover_get_position(o)
    return r


lib.tuya_fan_on.argtypes = [ctypes.c_void_p]
lib.tuya_fan_on.restype = ctypes.c_int


def tuya_fan_on(o):
    """fan on (seatuya_class(3))."""
    r = lib.tuya_fan_on(o)
    return r


lib.tuya_fan_off.argtypes = [ctypes.c_void_p]
lib.tuya_fan_off.restype = ctypes.c_int


def tuya_fan_off(o):
    """fan off (seatuya_class(3))."""
    r = lib.tuya_fan_off(o)
    return r


lib.tuya_fan_set_speed.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_fan_set_speed.restype = ctypes.c_int


def tuya_fan_set_speed(o, pct):
    """fan set speed (seatuya_class(3))."""
    r = lib.tuya_fan_set_speed(o, pct)
    return r


lib.tuya_fan_set_preset.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_fan_set_preset.restype = ctypes.c_int


def tuya_fan_set_preset(o, preset):
    """fan set preset (seatuya_class(3))."""
    r = lib.tuya_fan_set_preset(o, _s(preset))
    return r


lib.tuya_humidifier_on.argtypes = [ctypes.c_void_p]
lib.tuya_humidifier_on.restype = ctypes.c_int


def tuya_humidifier_on(o):
    """humidifier on (seatuya_class(3))."""
    r = lib.tuya_humidifier_on(o)
    return r


lib.tuya_humidifier_off.argtypes = [ctypes.c_void_p]
lib.tuya_humidifier_off.restype = ctypes.c_int


def tuya_humidifier_off(o):
    """humidifier off (seatuya_class(3))."""
    r = lib.tuya_humidifier_off(o)
    return r


lib.tuya_humidifier_set_target.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_humidifier_set_target.restype = ctypes.c_int


def tuya_humidifier_set_target(o, rh):
    """humidifier set target (seatuya_class(3))."""
    r = lib.tuya_humidifier_set_target(o, rh)
    return r


lib.tuya_humidifier_set_mode.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_humidifier_set_mode.restype = ctypes.c_int


def tuya_humidifier_set_mode(o, mode):
    """humidifier set mode (seatuya_class(3))."""
    r = lib.tuya_humidifier_set_mode(o, _s(mode))
    return r


lib.tuya_vacuum_start.argtypes = [ctypes.c_void_p]
lib.tuya_vacuum_start.restype = ctypes.c_int


def tuya_vacuum_start(o):
    """vacuum start (seatuya_class(3))."""
    r = lib.tuya_vacuum_start(o)
    return r


lib.tuya_vacuum_stop.argtypes = [ctypes.c_void_p]
lib.tuya_vacuum_stop.restype = ctypes.c_int


def tuya_vacuum_stop(o):
    """vacuum stop (seatuya_class(3))."""
    r = lib.tuya_vacuum_stop(o)
    return r


lib.tuya_vacuum_return_to_base.argtypes = [ctypes.c_void_p]
lib.tuya_vacuum_return_to_base.restype = ctypes.c_int


def tuya_vacuum_return_to_base(o):
    """vacuum return to base (seatuya_class(3))."""
    r = lib.tuya_vacuum_return_to_base(o)
    return r


lib.tuya_lock_unlock.argtypes = [ctypes.c_void_p]
lib.tuya_lock_unlock.restype = ctypes.c_int


def tuya_lock_unlock(o):
    """lock unlock (seatuya_class(3))."""
    r = lib.tuya_lock_unlock(o)
    return r


lib.tuya_lock_is_locked.argtypes = [ctypes.c_void_p]
lib.tuya_lock_is_locked.restype = ctypes.c_int


def tuya_lock_is_locked(o):
    """lock is locked (seatuya_class(3))."""
    r = lib.tuya_lock_is_locked(o)
    return r


lib.tuya_water_heater_on.argtypes = [ctypes.c_void_p]
lib.tuya_water_heater_on.restype = ctypes.c_int


def tuya_water_heater_on(o):
    """water heater on (seatuya_class(3))."""
    r = lib.tuya_water_heater_on(o)
    return r


lib.tuya_water_heater_off.argtypes = [ctypes.c_void_p]
lib.tuya_water_heater_off.restype = ctypes.c_int


def tuya_water_heater_off(o):
    """water heater off (seatuya_class(3))."""
    r = lib.tuya_water_heater_off(o)
    return r


lib.tuya_water_heater_set_temp.argtypes = [ctypes.c_void_p, ctypes.c_double]
lib.tuya_water_heater_set_temp.restype = ctypes.c_int


def tuya_water_heater_set_temp(o, celsius):
    """water heater set temp (seatuya_class(3))."""
    r = lib.tuya_water_heater_set_temp(o, celsius)
    return r


lib.tuya_water_heater_get_temp.argtypes = [ctypes.c_void_p]
lib.tuya_water_heater_get_temp.restype = ctypes.c_double


def tuya_water_heater_get_temp(o):
    """water heater get temp (seatuya_class(3))."""
    r = lib.tuya_water_heater_get_temp(o)
    return r


lib.tuya_valve_open.argtypes = [ctypes.c_void_p]
lib.tuya_valve_open.restype = ctypes.c_int


def tuya_valve_open(o):
    """valve open (seatuya_class(3))."""
    r = lib.tuya_valve_open(o)
    return r


lib.tuya_valve_close.argtypes = [ctypes.c_void_p]
lib.tuya_valve_close.restype = ctypes.c_int


def tuya_valve_close(o):
    """valve close (seatuya_class(3))."""
    r = lib.tuya_valve_close(o)
    return r


lib.tuya_siren_on.argtypes = [ctypes.c_void_p]
lib.tuya_siren_on.restype = ctypes.c_int


def tuya_siren_on(o):
    """siren on (seatuya_class(3))."""
    r = lib.tuya_siren_on(o)
    return r


lib.tuya_siren_off.argtypes = [ctypes.c_void_p]
lib.tuya_siren_off.restype = ctypes.c_int


def tuya_siren_off(o):
    """siren off (seatuya_class(3))."""
    r = lib.tuya_siren_off(o)
    return r


lib.tuya_siren_set_volume.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_siren_set_volume.restype = ctypes.c_int


def tuya_siren_set_volume(o, pct):
    """siren set volume (seatuya_class(3))."""
    r = lib.tuya_siren_set_volume(o, pct)
    return r


lib.tuya_siren_set_tone.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_siren_set_tone.restype = ctypes.c_int


def tuya_siren_set_tone(o, tone):
    """siren set tone (seatuya_class(3))."""
    r = lib.tuya_siren_set_tone(o, _s(tone))
    return r


# ---- The Tuya cloud ----


lib.tuya_cloud_new.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)]
lib.tuya_cloud_new.restype = ctypes.c_int


def tuya_cloud_new(region, key, secret):
    """a client of the Tuya cloud's OpenAPI, a handle into *out.

    Returns (result, out)."""
    _out = ctypes.c_void_p()
    r = lib.tuya_cloud_new(_s(region), _s(key), _s(secret), ctypes.byref(_out))
    return r, _out.value


lib.tuya_cloud_free.argtypes = [ctypes.c_void_p]
lib.tuya_cloud_free.restype = None


def tuya_cloud_free(c):
    """free the handle."""
    r = lib.tuya_cloud_free(c)


lib.tuya_cloud_use_https.argtypes = [ctypes.c_void_p]
lib.tuya_cloud_use_https.restype = ctypes.c_int


def tuya_cloud_use_https(c):
    """use the HTTPS transport of libseatuya_cloud."""
    r = lib.tuya_cloud_use_https(c)
    return r


lib.tuya_cloud_call.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_cloud_call.restype = ctypes.c_int


def tuya_cloud_call(c, method, path, body):
    """a signed call of the OpenAPI, the result as JSON into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_cloud_call(c, _s(method), _s(path), _s(body), ctypes.byref(_out))
    return r, _out.value


lib.tuya_cloud_device_info.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_cloud_device_info.restype = ctypes.c_int


def tuya_cloud_device_info(c, device_id, key):
    """a fact of a device (local_key, name, ...) into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_cloud_device_info(c, _s(device_id), _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_cloud_devices.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_cloud_devices.restype = ctypes.c_int


def tuya_cloud_devices(c, device_id):
    """the devices of the account of a device: how many, or a negative code."""
    r = lib.tuya_cloud_devices(c, _s(device_id))
    return r


lib.tuya_cloud_device_at.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_cloud_device_at.restype = ctypes.c_int


def tuya_cloud_device_at(c, i, key):
    """a fact of the I-th device listed by tuya_cloud_devices into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_cloud_device_at(c, i, _s(key), ctypes.byref(_out))
    return r, _out.value


lib.tuya_cloud_thing_model.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_cloud_thing_model.restype = ctypes.c_int


def tuya_cloud_thing_model(c, device_id):
    """a device's thing model, as JSON text into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_cloud_thing_model(c, _s(device_id), ctypes.byref(_out))
    return r, _out.value


lib.tuya_thing2dev.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_thing2dev.restype = ctypes.c_int


def tuya_thing2dev(c, model_json, product_id, product_name):
    """a thing model to the text of a .device file into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_thing2dev(c, _s(model_json), _s(product_id), _s(product_name), ctypes.byref(_out))
    return r, _out.value


lib.tuya_cloud_error.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_cloud_error.restype = ctypes.c_int


def tuya_cloud_error(c):
    """why the last call failed: the code, and the words into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_cloud_error(c, ctypes.byref(_out))
    return r, _out.value


lib.tuya_report_make.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_report_make.restype = ctypes.c_int


def tuya_report_make(c, device_id):
    """make the report of a device product, the text of its .device into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_report_make(c, _s(device_id), ctypes.byref(_out))
    return r, _out.value


lib.tuya_report_install.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_report_install.restype = ctypes.c_int


def tuya_report_install(c):
    """write the report made where tuya_model_load finds it, the path into *out.

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_report_install(c, ctypes.byref(_out))
    return r, _out.value


lib.tuya_report_state.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_report_state.restype = ctypes.c_int


def tuya_report_state(c, product_id):
    """the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code."""
    r = lib.tuya_report_state(c, _s(product_id))
    return r


lib.tuya_report_answer.argtypes = [ctypes.c_void_p, ctypes.c_int]
lib.tuya_report_answer.restype = ctypes.c_int


def tuya_report_answer(c, yes):
    """record the user's answer (1 yes, 0 no) for the report last made."""
    r = lib.tuya_report_answer(c, yes)
    return r


lib.tuya_report_send.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_report_send.restype = ctypes.c_int


def tuya_report_send(c, product_id):
    """send the kept report of a product after a yes."""
    r = lib.tuya_report_send(c, _s(product_id))
    return r


lib.tuya_report_set_url.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
lib.tuya_report_set_url.restype = ctypes.c_int


def tuya_report_set_url(c, url):
    """the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)."""
    r = lib.tuya_report_set_url(c, _s(url))
    return r


lib.tuya_report_url.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_char_p)]
lib.tuya_report_url.restype = ctypes.c_int


def tuya_report_url(c):
    """the address reports go to, into *out (empty when there is none).

    Returns (result, out)."""
    _out = ctypes.c_char_p()
    r = lib.tuya_report_url(c, ctypes.byref(_out))
    return r, _out.value
