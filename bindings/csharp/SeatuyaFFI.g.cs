// SeatuyaFFI.g.cs -- the raw layer of seatuya's C# binding.
// Made by tools/genapi from api/seatuya.api (make api): do not edit.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#nullable enable

using System;
using System.Collections.Concurrent;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Seatuya;

/// <summary>
/// Every call of libseatuya (seatuya(3)) through [LibraryImport], under its
/// C name, over blittable types only.  A handle is an nint (0 for NULL); a
/// string is a string (UTF-8), and one the caller must free is copied and
/// freed here; bytes are a ReadOnlySpan&lt;byte&gt;; an out argument is an
/// out parameter; a buffer the call fills is a Span&lt;byte&gt; whose length
/// is its capacity; an array is a ReadOnlySpan&lt;ushort&gt;; a callback is a
/// delegate, kept alive while it is set.  The library is SEATUYA_LIB, or
/// libseatuya found the usual way.
/// </summary>
public static unsafe partial class SeatuyaFFI
{
    private const string Lib = "seatuya";

    /* callbacks, kept alive while they are set: "call handle" -> delegate */
    private static readonly ConcurrentDictionary<string, Delegate> Callbacks = new();

    static SeatuyaFFI()
    {
        try
        {
            NativeLibrary.SetDllImportResolver(typeof(SeatuyaFFI).Assembly, Resolve);
        }
        catch (InvalidOperationException)
        {
            /* the program set its own resolver: it finds the library */
        }
    }

    private static nint Resolve(string name, Assembly asm, DllImportSearchPath? path)
    {
        if (name != Lib)
            return 0;
        string? p = Environment.GetEnvironmentVariable("SEATUYA_LIB");
        if (!string.IsNullOrEmpty(p))
            return NativeLibrary.Load(p);
        if (NativeLibrary.TryLoad(name, asm, path, out nint h))
            return h;
        return NativeLibrary.TryLoad("libseatuya.so.2", out h) ? h : 0;
    }

    /* S as NUL-terminated UTF-8, or null */
    private static byte[]? Utf8(string? s) => s == null ? null : Encoding.UTF8.GetBytes(s + "\0");

    private static void Keep(string call, nint handle, Delegate? d)
    {
        string k = call + " " + handle;
        if (d == null)
            Callbacks.TryRemove(k, out _);
        else
            Callbacks[k] = d;
    }


    // enum tuya_err
    public const int TUYA_OK = 0;
    public const int TUYA_ERR_INVAL = -1;
    public const int TUYA_ERR_NOMEM = -2;
    public const int TUYA_ERR_STATE = -3;
    public const int TUYA_ERR_RESOLVE = -4;
    public const int TUYA_ERR_CONNECT = -5;
    public const int TUYA_ERR_TIMEOUT = -6;
    public const int TUYA_ERR_IO = -7;
    public const int TUYA_ERR_PROTOCOL = -8;
    public const int TUYA_ERR_CRYPTO = -9;
    public const int TUYA_ERR_SESSION = -10;
    public const int TUYA_ERR_DEVICE = -11;
    public const int TUYA_ERR_NOSPACE = -12;
    public const int TUYA_ERR_AGAIN = -13;
    public const int TUYA_ERR_ABSENT = -14;

    /// <summary>enum tuya_err</summary>
    public enum Err
    {
        Ok = 0,
        ErrInval = -1,
        ErrNomem = -2,
        ErrState = -3,
        ErrResolve = -4,
        ErrConnect = -5,
        ErrTimeout = -6,
        ErrIo = -7,
        ErrProtocol = -8,
        ErrCrypto = -9,
        ErrSession = -10,
        ErrDevice = -11,
        ErrNospace = -12,
        ErrAgain = -13,
        ErrAbsent = -14,
    }

    // enum tuya_command
    public const int TUYA_CMD_UDP = 0;
    public const int TUYA_CMD_AP_CONFIG = 1;
    public const int TUYA_CMD_ACTIVE = 2;
    public const int TUYA_CMD_BIND = 3;
    public const int TUYA_CMD_RENAME_GW = 4;
    public const int TUYA_CMD_RENAME_DEVICE = 5;
    public const int TUYA_CMD_UNBIND = 6;
    public const int TUYA_CMD_CONTROL = 7;
    public const int TUYA_CMD_STATUS = 8;
    public const int TUYA_CMD_HEART_BEAT = 9;
    public const int TUYA_CMD_DP_QUERY = 10;
    public const int TUYA_CMD_QUERY_WIFI = 11;
    public const int TUYA_CMD_TOKEN_BIND = 12;
    public const int TUYA_CMD_CONTROL_NEW = 13;
    public const int TUYA_CMD_ENABLE_WIFI = 14;
    public const int TUYA_CMD_DP_QUERY_NEW = 16;
    public const int TUYA_CMD_SCENE_EXECUTE = 17;
    public const int TUYA_CMD_UPDATEDPS = 18;
    public const int TUYA_CMD_UDP_NEW = 19;
    public const int TUYA_CMD_AP_CONFIG_NEW = 20;
    public const int TUYA_CMD_GET_LOCAL_TIME = 28;
    public const int TUYA_CMD_WEATHER_OPEN = 32;
    public const int TUYA_CMD_WEATHER_DATA = 33;
    public const int TUYA_CMD_STATE_UPLOAD_SYN = 34;
    public const int TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35;
    public const int TUYA_CMD_HEART_BEAT_STOP = 37;
    public const int TUYA_CMD_STREAM_TRANS = 38;
    public const int TUYA_CMD_GET_WIFI_STATUS = 43;
    public const int TUYA_CMD_WIFI_CONNECT_TEST = 44;
    public const int TUYA_CMD_GET_MAC = 45;
    public const int TUYA_CMD_GET_IR_STATUS = 46;
    public const int TUYA_CMD_IR_TX_RX_TEST = 47;
    public const int TUYA_CMD_LAN_GW_ACTIVE = 240;
    public const int TUYA_CMD_LAN_SUB_DEV_REQUEST = 241;
    public const int TUYA_CMD_LAN_DELETE_SUB_DEV = 242;
    public const int TUYA_CMD_LAN_REPORT_SUB_DEV = 243;
    public const int TUYA_CMD_LAN_SCENE = 244;
    public const int TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245;
    public const int TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246;
    public const int TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247;
    public const int TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248;
    public const int TUYA_CMD_LAN_REMOVE_GW = 249;
    public const int TUYA_CMD_LAN_CHECK_GW_UPDATE = 250;
    public const int TUYA_CMD_LAN_GW_UPDATE = 251;
    public const int TUYA_CMD_LAN_SET_GW_CHANNEL = 252;

    /// <summary>enum tuya_command</summary>
    public enum Command
    {
        Udp = 0,
        ApConfig = 1,
        Active = 2,
        Bind = 3,
        RenameGw = 4,
        RenameDevice = 5,
        Unbind = 6,
        Control = 7,
        Status = 8,
        HeartBeat = 9,
        DpQuery = 10,
        QueryWifi = 11,
        TokenBind = 12,
        ControlNew = 13,
        EnableWifi = 14,
        DpQueryNew = 16,
        SceneExecute = 17,
        Updatedps = 18,
        UdpNew = 19,
        ApConfigNew = 20,
        GetLocalTime = 28,
        WeatherOpen = 32,
        WeatherData = 33,
        StateUploadSyn = 34,
        StateUploadSynRecv = 35,
        HeartBeatStop = 37,
        StreamTrans = 38,
        GetWifiStatus = 43,
        WifiConnectTest = 44,
        GetMac = 45,
        GetIrStatus = 46,
        IrTxRxTest = 47,
        LanGwActive = 240,
        LanSubDevRequest = 241,
        LanDeleteSubDev = 242,
        LanReportSubDev = 243,
        LanScene = 244,
        LanPublishCloudConfig = 245,
        LanPublishAppConfig = 246,
        LanExportAppConfig = 247,
        LanPublishScenePanel = 248,
        LanRemoveGw = 249,
        LanCheckGwUpdate = 250,
        LanGwUpdate = 251,
        LanSetGwChannel = 252,
    }

    // enum tuya_protocol
    public const int TUYA_PROTO_V31 = 0;
    public const int TUYA_PROTO_V33 = 1;
    public const int TUYA_PROTO_V34 = 2;
    public const int TUYA_PROTO_V35 = 3;

    /// <summary>enum tuya_protocol</summary>
    public enum Protocol
    {
        V31 = 0,
        V33 = 1,
        V34 = 2,
        V35 = 3,
    }

    // enum tuya_session_state
    public const int TUYA_SESSION_INVALID = 0;
    public const int TUYA_SESSION_STARTING = 1;
    public const int TUYA_SESSION_FINALIZING = 2;
    public const int TUYA_SESSION_ESTABLISHED = 3;

    /// <summary>enum tuya_session_state</summary>
    public enum SessionState
    {
        Invalid = 0,
        Starting = 1,
        Finalizing = 2,
        Established = 3,
    }

    // enum tuya_socket_state
    public const int TUYA_SOCK_NO_SUCH_HOST = 0;
    public const int TUYA_SOCK_NO_SOCK_AVAIL = 1;
    public const int TUYA_SOCK_FAILED = 2;
    public const int TUYA_SOCK_DISCONNECTED = 3;
    public const int TUYA_SOCK_CONNECTING = 4;
    public const int TUYA_SOCK_CONNECTED = 5;
    public const int TUYA_SOCK_READY = 6;
    public const int TUYA_SOCK_RECEIVING = 7;

    /// <summary>enum tuya_socket_state</summary>
    public enum SocketState
    {
        NoSuchHost = 0,
        NoSockAvail = 1,
        Failed = 2,
        Disconnected = 3,
        Connecting = 4,
        Connected = 5,
        Ready = 6,
        Receiving = 7,
    }

    public const int TUYA_DEFAULT_PORT = 6668;

    public const int TUYA_DEFAULT_RETRY_LIMIT = 5;

    public const int TUYA_DEFAULT_RETRY_DELAY_MS = 100;

    public const int TUYA_DEFAULT_TIMEOUT_MS = 1000;

    // enum tuya_value_type
    public const int TUYA_VAL_NONE = 0;
    public const int TUYA_VAL_BOOL = 1;
    public const int TUYA_VAL_INT = 2;
    public const int TUYA_VAL_STR = 3;
    public const int TUYA_VAL_JSON = 4;
    public const int TUYA_VAL_NUMBER = 5;

    /// <summary>enum tuya_value_type</summary>
    public enum ValueType
    {
        None = 0,
        Bool = 1,
        Int = 2,
        Str = 3,
        Json = 4,
        Number = 5,
    }

    public const int TUYA_MAX_FRAME = 4096;

    /// <summary>told of each frame sent or received; bytes come as a byte[]</summary>
    public delegate void TraceFn(nint ctx, int tx, byte[] buf);

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    private delegate void TraceFnNative(nint ctx, int tx, byte* buf, int len);

    private static nint _tuya_trace_fn(TraceFn? fn, out Delegate? keep)
    {
        if (fn == null)
        {
            keep = null;
            return 0;
        }
        TraceFnNative n = (ctx, tx, buf, len) =>
        {
            try
            {
                fn(ctx, tx, new ReadOnlySpan<byte>(buf, Math.Max(len, 0)).ToArray());
            }
            catch (Exception e)
            {
                Console.Error.WriteLine(e);    // an exception must not cross into C
            }
        };
        keep = n;
        return Marshal.GetFunctionPointerForDelegate(n);
    }

    // enum tuya_report_state
    public const int TUYA_REPORT_UNASKED = 0;
    public const int TUYA_REPORT_DECLINED = 1;
    public const int TUYA_REPORT_ACCEPTED = 2;
    public const int TUYA_REPORT_SENT = 3;

    /// <summary>enum tuya_report_state</summary>
    public enum ReportState
    {
        Unasked = 0,
        Declined = 1,
        Accepted = 2,
        Sent = 3,
    }

    // ---- Version ----

    [LibraryImport(Lib, EntryPoint = "tuya_version")]
    private static partial byte* c_tuya_version();

    /// <summary>the library's version, "0.2.0"</summary>
    public static string? tuya_version()
    {
        var r = c_tuya_version();
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_abi_version")]
    private static partial int c_tuya_abi_version();

    /// <summary>the ABI generation, raised only when a symbol changes meaning or goes</summary>
    public static int tuya_abi_version()
    {
        var r = c_tuya_abi_version();
        return r;
    }

    // ---- Status codes ----

    [LibraryImport(Lib, EntryPoint = "tuya_errstr")]
    private static partial byte* c_tuya_errstr(int err);

    /// <summary>the words for a status code</summary>
    public static string? tuya_errstr(int err)
    {
        var r = c_tuya_errstr(err);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    // ---- Rules ----

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Constants ----

    // ---- Protocol names ----

    [LibraryImport(Lib, EntryPoint = "tuya_protocol_parse")]
    private static partial int c_tuya_protocol_parse(byte* s, int* @out);

    /// <summary>a protocol version from its name, "3.1" to "3.5"</summary>
    public static int tuya_protocol_parse(string? s, out int @out)
    {
        fixed (byte* _s = Utf8(s))
        {
            int _out;
            var r = c_tuya_protocol_parse(_s, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_protocol_name")]
    private static partial int c_tuya_protocol_name(int p, nint* @out);

    /// <summary>the name of a protocol version, "3.3", into *out</summary>
    public static int tuya_protocol_name(int p, out nint @out)
    {
        nint _out;
        var r = c_tuya_protocol_name(p, &_out);
        @out = _out;
        return r;
    }

    // ---- Handles ----

    [LibraryImport(Lib, EntryPoint = "tuya_new")]
    private static partial int c_tuya_new(nint* @out, byte* version);

    /// <summary>a new handle, not connected, into *out</summary>
    public static int tuya_new(out nint @out, string? version)
    {
        fixed (byte* _version = Utf8(version))
        {
            nint _out;
            var r = c_tuya_new(&_out, _version);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_open")]
    private static partial int c_tuya_open(nint* @out, byte* device_id, byte* host, byte* local_key, byte* version);

    /// <summary>a new handle into *out, its credentials set, connected and negotiated</summary>
    public static int tuya_open(out nint @out, string? device_id, string? host, string? local_key, string? version)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _host = Utf8(host))
        fixed (byte* _local_key = Utf8(local_key))
        fixed (byte* _version = Utf8(version))
        {
            nint _out;
            var r = c_tuya_open(&_out, _device_id, _host, _local_key, _version);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_free")]
    private static partial void c_tuya_free(nint dev);

    /// <summary>disconnect and free a handle</summary>
    public static void tuya_free(nint dev)
    {
        c_tuya_free(dev);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_protocol")]
    private static partial int c_tuya_set_protocol(nint dev, byte* version);

    /// <summary>change the protocol of a handle that is not connected</summary>
    public static int tuya_set_protocol(nint dev, string? version)
    {
        fixed (byte* _version = Utf8(version))
        {
            var r = c_tuya_set_protocol(dev, _version);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_overlay_apply")]
    private static partial int c_tuya_overlay_apply(nint dev, byte* product_id, byte* config_stem);

    /// <summary>set a handle's protocol and device22 from what is known of the product</summary>
    public static int tuya_overlay_apply(nint dev, string? product_id, string? config_stem)
    {
        fixed (byte* _product_id = Utf8(product_id))
        fixed (byte* _config_stem = Utf8(config_stem))
        {
            var r = c_tuya_overlay_apply(dev, _product_id, _config_stem);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_credentials")]
    private static partial int c_tuya_set_credentials(nint dev, byte* device_id, byte* local_key);

    /// <summary>set the device id and local key</summary>
    public static int tuya_set_credentials(nint dev, string? device_id, string? local_key)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _local_key = Utf8(local_key))
        {
            var r = c_tuya_set_credentials(dev, _device_id, _local_key);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_device_id")]
    private static partial int c_tuya_device_id(nint dev, nint* @out);

    /// <summary>the device id, into *out</summary>
    public static int tuya_device_id(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_device_id(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_local_key")]
    private static partial int c_tuya_local_key(nint dev, nint* @out);

    /// <summary>the local key, into *out</summary>
    public static int tuya_local_key(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_local_key(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_host")]
    private static partial int c_tuya_host(nint dev, nint* @out);

    /// <summary>the host it connects to, into *out</summary>
    public static int tuya_host(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_host(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_protocol")]
    private static partial int c_tuya_protocol(nint dev);

    /// <summary>the protocol version</summary>
    public static int tuya_protocol(nint dev)
    {
        var r = c_tuya_protocol(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_session")]
    private static partial int c_tuya_session(nint dev);

    /// <summary>the state of the session</summary>
    public static int tuya_session(nint dev)
    {
        var r = c_tuya_session(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_socket")]
    private static partial int c_tuya_socket(nint dev);

    /// <summary>the state of the socket</summary>
    public static int tuya_socket(nint dev)
    {
        var r = c_tuya_socket(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_errno")]
    private static partial int c_tuya_errno(nint dev);

    /// <summary>the status code of the handle's last failing call, TUYA_OK when it succeeded</summary>
    public static int tuya_errno(nint dev)
    {
        var r = c_tuya_errno(dev);
        return r;
    }

    // ---- Connection ----

    [LibraryImport(Lib, EntryPoint = "tuya_connect")]
    private static partial int c_tuya_connect(nint dev, byte* host, int port);

    /// <summary>connect to a host and port and negotiate the session</summary>
    public static int tuya_connect(nint dev, string? host, int port)
    {
        fixed (byte* _host = Utf8(host))
        {
            var r = c_tuya_connect(dev, _host, port);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_connect_resume")]
    private static partial int c_tuya_connect_resume(nint dev);

    /// <summary>carry on a non-blocking connect</summary>
    public static int tuya_connect_resume(nint dev)
    {
        var r = c_tuya_connect_resume(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_disconnect")]
    private static partial void c_tuya_disconnect(nint dev);

    /// <summary>close the connection</summary>
    public static void tuya_disconnect(nint dev)
    {
        c_tuya_disconnect(dev);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_reconnect")]
    private static partial int c_tuya_reconnect(nint dev);

    /// <summary>reconnect to the same host, with a status code</summary>
    public static int tuya_reconnect(nint dev)
    {
        var r = c_tuya_reconnect(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_fd")]
    private static partial nint c_tuya_fd(nint dev);

    /// <summary>the socket, for an event loop; -1 when not connected</summary>
    public static nint tuya_fd(nint dev)
    {
        var r = c_tuya_fd(dev);
        return r;
    }

    // ---- Timing and retry ----

    [LibraryImport(Lib, EntryPoint = "tuya_set_timeout")]
    private static partial int c_tuya_set_timeout(nint dev, int ms);

    /// <summary>the deadline of a round trip, in milliseconds</summary>
    public static int tuya_set_timeout(nint dev, int ms)
    {
        var r = c_tuya_set_timeout(dev, ms);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_retry")]
    private static partial int c_tuya_set_retry(nint dev, int limit, int delay_ms);

    /// <summary>how often, and how far apart, a failed exchange is retried</summary>
    public static int tuya_set_retry(nint dev, int limit, int delay_ms)
    {
        var r = c_tuya_set_retry(dev, limit, delay_ms);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_timeout")]
    private static partial int c_tuya_timeout(nint dev);

    /// <summary>the deadline of a round trip, in milliseconds</summary>
    public static int tuya_timeout(nint dev)
    {
        var r = c_tuya_timeout(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_retry_limit")]
    private static partial int c_tuya_retry_limit(nint dev);

    /// <summary>how often a failed exchange is retried</summary>
    public static int tuya_retry_limit(nint dev)
    {
        var r = c_tuya_retry_limit(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_retry_delay")]
    private static partial int c_tuya_retry_delay(nint dev);

    /// <summary>the milliseconds between retries</summary>
    public static int tuya_retry_delay(nint dev)
    {
        var r = c_tuya_retry_delay(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_nonblocking")]
    private static partial int c_tuya_set_nonblocking(nint dev, int enable);

    /// <summary>non-blocking mode on (1) or off (0)</summary>
    public static int tuya_set_nonblocking(nint dev, int enable)
    {
        var r = c_tuya_set_nonblocking(dev, enable);
        return r;
    }

    // ---- device22 ----

    [LibraryImport(Lib, EntryPoint = "tuya_set_poll_dps")]
    private static partial int c_tuya_set_poll_dps(nint dev, ushort* dps, int n);

    /// <summary>the data points a device22 status query asks for</summary>
    public static int tuya_set_poll_dps(nint dev, ReadOnlySpan<ushort> dps)
    {
        fixed (ushort* _dps = dps)
        {
            var r = c_tuya_set_poll_dps(dev, _dps, dps.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_device22")]
    private static partial void c_tuya_set_device22(nint dev, byte* null_dps_json);

    /// <summary>poll the data points named (device22 mode), or stop with NULL</summary>
    public static void tuya_set_device22(nint dev, string? null_dps_json)
    {
        fixed (byte* _null_dps_json = Utf8(null_dps_json))
        {
            c_tuya_set_device22(dev, _null_dps_json);
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_is_device22")]
    private static partial byte c_tuya_is_device22(nint dev);

    /// <summary>whether device22 mode is on</summary>
    public static bool tuya_is_device22(nint dev)
    {
        var r = c_tuya_is_device22(dev);
        return r != 0;
    }

    // ---- Data points ----

    [LibraryImport(Lib, EntryPoint = "tuya_refresh")]
    private static partial int c_tuya_refresh(nint dev);

    /// <summary>ask the device for its data points and keep them on the handle</summary>
    public static int tuya_refresh(nint dev)
    {
        var r = c_tuya_refresh(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_ping")]
    private static partial int c_tuya_ping(nint dev);

    /// <summary>a heartbeat: whether the device answers</summary>
    public static int tuya_ping(nint dev)
    {
        var r = c_tuya_ping(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_count")]
    private static partial int c_tuya_dp_count(nint dev);

    /// <summary>how many data points the handle holds</summary>
    public static int tuya_dp_count(nint dev)
    {
        var r = c_tuya_dp_count(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_index")]
    private static partial int c_tuya_dp_index(nint dev, ushort dp);

    /// <summary>the position of data point dp, or -1</summary>
    public static int tuya_dp_index(nint dev, int dp)
    {
        var r = c_tuya_dp_index(dev, (ushort)dp);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_id_at")]
    private static partial ushort c_tuya_dp_id_at(nint dev, int i);

    /// <summary>the id of the data point at position i</summary>
    public static int tuya_dp_id_at(nint dev, int i)
    {
        var r = c_tuya_dp_id_at(dev, i);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_type_at")]
    private static partial int c_tuya_dp_type_at(nint dev, int i);

    /// <summary>the kind of the value at position i, enum tuya_value_type</summary>
    public static int tuya_dp_type_at(nint dev, int i)
    {
        var r = c_tuya_dp_type_at(dev, i);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_int_at")]
    private static partial int c_tuya_dp_int_at(nint dev, int i);

    /// <summary>the value at position i, a bool or int</summary>
    public static int tuya_dp_int_at(nint dev, int i)
    {
        var r = c_tuya_dp_int_at(dev, i);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dp_str_at")]
    private static partial int c_tuya_dp_str_at(nint dev, int i, nint* @out);

    /// <summary>the value at position i as text, into *out</summary>
    public static int tuya_dp_str_at(nint dev, int i, out nint @out)
    {
        nint _out;
        var r = c_tuya_dp_str_at(dev, i, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_status_json")]
    private static partial int c_tuya_status_json(nint dev, nint* @out);

    /// <summary>the data points as the device sent them, JSON, into *out</summary>
    public static int tuya_status_json(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_status_json(dev, &_out);
        @out = _out;
        return r;
    }

    // ---- Writing data points ----

    [LibraryImport(Lib, EntryPoint = "tuya_write_begin")]
    private static partial int c_tuya_write_begin(nint dev);

    /// <summary>open a batch of writes</summary>
    public static int tuya_write_begin(nint dev)
    {
        var r = c_tuya_write_begin(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_bool")]
    private static partial int c_tuya_write_bool(nint dev, ushort dp, int value);

    /// <summary>add a bool (0 or 1) to the batch</summary>
    public static int tuya_write_bool(nint dev, int dp, int value)
    {
        var r = c_tuya_write_bool(dev, (ushort)dp, value);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_int")]
    private static partial int c_tuya_write_int(nint dev, ushort dp, int value);

    /// <summary>add an integer to the batch</summary>
    public static int tuya_write_int(nint dev, int dp, int value)
    {
        var r = c_tuya_write_int(dev, (ushort)dp, value);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_str")]
    private static partial int c_tuya_write_str(nint dev, ushort dp, byte* value);

    /// <summary>add a string to the batch</summary>
    public static int tuya_write_str(nint dev, int dp, string? value)
    {
        fixed (byte* _value = Utf8(value))
        {
            var r = c_tuya_write_str(dev, (ushort)dp, _value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_number")]
    private static partial int c_tuya_write_number(nint dev, ushort dp, byte* text);

    /// <summary>add a number, given as text, to the batch</summary>
    public static int tuya_write_number(nint dev, int dp, string? text)
    {
        fixed (byte* _text = Utf8(text))
        {
            var r = c_tuya_write_number(dev, (ushort)dp, _text);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_commit")]
    private static partial int c_tuya_write_commit(nint dev);

    /// <summary>send the batch in one frame and keep the answer</summary>
    public static int tuya_write_commit(nint dev)
    {
        var r = c_tuya_write_commit(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_write_abort")]
    private static partial void c_tuya_write_abort(nint dev);

    /// <summary>drop the batch</summary>
    public static void tuya_write_abort(nint dev)
    {
        c_tuya_write_abort(dev);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_bool")]
    private static partial int c_tuya_set_bool(nint dev, ushort dp, int value);

    /// <summary>write one bool (0 or 1)</summary>
    public static int tuya_set_bool(nint dev, int dp, int value)
    {
        var r = c_tuya_set_bool(dev, (ushort)dp, value);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_int")]
    private static partial int c_tuya_set_int(nint dev, ushort dp, int value);

    /// <summary>write one integer</summary>
    public static int tuya_set_int(nint dev, int dp, int value)
    {
        var r = c_tuya_set_int(dev, (ushort)dp, value);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_str")]
    private static partial int c_tuya_set_str(nint dev, ushort dp, byte* value);

    /// <summary>write one string</summary>
    public static int tuya_set_str(nint dev, int dp, string? value)
    {
        fixed (byte* _value = Utf8(value))
        {
            var r = c_tuya_set_str(dev, (ushort)dp, _value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_number")]
    private static partial int c_tuya_set_number(nint dev, ushort dp, byte* text);

    /// <summary>write one number, given as text</summary>
    public static int tuya_set_number(nint dev, int dp, string? text)
    {
        fixed (byte* _text = Utf8(text))
        {
            var r = c_tuya_set_number(dev, (ushort)dp, _text);
            return r;
        }
    }

    // ---- Raw frames ----

    [LibraryImport(Lib, EntryPoint = "tuya_frame_build")]
    private static partial int c_tuya_frame_build(nint dev, int cmd, byte* payload, byte* @out, int cap);

    /// <summary>an encrypted frame for a command, into the caller's buffer</summary>
    public static int tuya_frame_build(nint dev, int cmd, string? payload, Span<byte> @out)
    {
        fixed (byte* _payload = Utf8(payload))
        fixed (byte* _out = @out)
        {
            var r = c_tuya_frame_build(dev, cmd, _payload, _out, @out.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_frame_decode")]
    private static partial int c_tuya_frame_decode(nint dev, byte* @in, int len);

    /// <summary>decrypt a received frame and keep its data points</summary>
    public static int tuya_frame_decode(nint dev, ReadOnlySpan<byte> @in)
    {
        fixed (byte* _in = @in)
        {
            var r = c_tuya_frame_decode(dev, _in, @in.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_send")]
    private static partial int c_tuya_send(nint dev, byte* buf, int len);

    /// <summary>send bytes as they are</summary>
    public static int tuya_send(nint dev, ReadOnlySpan<byte> buf)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_send(dev, _buf, buf.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_recv")]
    private static partial int c_tuya_recv(nint dev, byte* buf, int cap);

    /// <summary>receive what bytes there are</summary>
    public static int tuya_recv(nint dev, Span<byte> buf)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_recv(dev, _buf, buf.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_recv_frame")]
    private static partial int c_tuya_recv_frame(nint dev, byte* buf, int cap, int minsize);

    /// <summary>receive one whole frame</summary>
    public static int tuya_recv_frame(nint dev, Span<byte> buf, int minsize)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_recv_frame(dev, _buf, buf.Length, minsize);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_readable")]
    private static partial int c_tuya_readable(nint dev);

    /// <summary>1 when a receive would not wait</summary>
    public static int tuya_readable(nint dev)
    {
        var r = c_tuya_readable(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_writable")]
    private static partial int c_tuya_writable(nint dev);

    /// <summary>1 when a send would not wait</summary>
    public static int tuya_writable(nint dev)
    {
        var r = c_tuya_writable(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_trace")]
    private static partial void c_tuya_set_trace(nint dev, nint cb, nint ctx);

    /// <summary>a function told of every frame, for debugging</summary>
    public static void tuya_set_trace(nint dev, TraceFn? cb, nint ctx)
    {
        nint _cb = _tuya_trace_fn(cb, out Delegate? _cbKeep);
        c_tuya_set_trace(dev, _cb, ctx);
        Keep("tuya_set_trace", dev, _cbKeep);
    }

    // ---- The handshake, step by step ----

    [LibraryImport(Lib, EntryPoint = "tuya_connect_tcp")]
    private static partial int c_tuya_connect_tcp(nint dev, byte* host, int port);

    /// <summary>connect to a host and port without the handshake</summary>
    public static int tuya_connect_tcp(nint dev, string? host, int port)
    {
        fixed (byte* _host = Utf8(host))
        {
            var r = c_tuya_connect_tcp(dev, _host, port);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_session_begin")]
    private static partial int c_tuya_session_begin(nint dev);

    /// <summary>send the handshake's opening frame</summary>
    public static int tuya_session_begin(nint dev)
    {
        var r = c_tuya_session_begin(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_session_end")]
    private static partial int c_tuya_session_end(nint dev, byte* @in, int len);

    /// <summary>check the device's answer and send the closing frame</summary>
    public static int tuya_session_end(nint dev, ReadOnlySpan<byte> @in)
    {
        fixed (byte* _in = @in)
        {
            var r = c_tuya_session_end(dev, _in, @in.Length);
            return r;
        }
    }

    // ---- Configuration files ----

    [LibraryImport(Lib, EntryPoint = "tuya_conf_load")]
    private static partial int c_tuya_conf_load(byte* path, nint* @out);

    /// <summary>read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out</summary>
    public static int tuya_conf_load(string? path, out nint @out)
    {
        fixed (byte* _path = Utf8(path))
        {
            nint _out;
            var r = c_tuya_conf_load(_path, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_load_tinytuya")]
    private static partial int c_tuya_conf_load_tinytuya(byte* path, nint* @out);

    /// <summary>read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out</summary>
    public static int tuya_conf_load_tinytuya(string? path, out nint @out)
    {
        fixed (byte* _path = Utf8(path))
        {
            nint _out;
            var r = c_tuya_conf_load_tinytuya(_path, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_error")]
    private static partial int c_tuya_conf_error(nint conf, nint* @out);

    /// <summary>why the file was not read: the code, and the words into *out</summary>
    public static int tuya_conf_error(nint conf, out nint @out)
    {
        nint _out;
        var r = c_tuya_conf_error(conf, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_get")]
    private static partial int c_tuya_conf_get(nint conf, byte* table, byte* key, nint* @out);

    /// <summary>the value of KEY in [TABLE], into *out</summary>
    public static int tuya_conf_get(nint conf, string? table, string? key, out nint @out)
    {
        fixed (byte* _table = Utf8(table))
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_conf_get(conf, _table, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_set")]
    private static partial int c_tuya_conf_set(byte* path, byte* table, byte* key, byte* value);

    /// <summary>write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept</summary>
    public static int tuya_conf_set(string? path, string? table, string? key, string? value)
    {
        fixed (byte* _path = Utf8(path))
        fixed (byte* _table = Utf8(table))
        fixed (byte* _key = Utf8(key))
        fixed (byte* _value = Utf8(value))
        {
            var r = c_tuya_conf_set(_path, _table, _key, _value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_free")]
    private static partial void c_tuya_conf_free(nint conf);

    /// <summary>free the handle</summary>
    public static void tuya_conf_free(nint conf)
    {
        c_tuya_conf_free(conf);
    }

    // ---- Models and entities ----

    [LibraryImport(Lib, EntryPoint = "tuya_model_count")]
    private static partial int c_tuya_model_count();

    /// <summary>how many models there are</summary>
    public static int tuya_model_count()
    {
        var r = c_tuya_model_count();
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_model_at")]
    private static partial int c_tuya_model_at(int i, nint* @out);

    /// <summary>the stem of the Ith model (0 up, in the order of the stems), into *out</summary>
    public static int tuya_model_at(int i, out nint @out)
    {
        nint _out;
        var r = c_tuya_model_at(i, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_model_for_product")]
    private static partial int c_tuya_model_for_product(byte* product_id, int i, nint* @out);

    /// <summary>the stem of the Ith model that lists the product id (run-time models first), into *out</summary>
    public static int tuya_model_for_product(string? product_id, int i, out nint @out)
    {
        fixed (byte* _product_id = Utf8(product_id))
        {
            nint _out;
            var r = c_tuya_model_for_product(_product_id, i, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_model_info")]
    private static partial int c_tuya_model_info(byte* stem, byte* key, nint* @out);

    /// <summary>a fact about the model of STEM, into *out</summary>
    public static int tuya_model_info(string? stem, string? key, out nint @out)
    {
        fixed (byte* _stem = Utf8(stem))
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_model_info(_stem, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_model_load")]
    private static partial int c_tuya_model_load(byte* path);

    /// <summary>load the models of a .device file, or of every one in a directory, over those held: how many</summary>
    public static int tuya_model_load(string? path)
    {
        fixed (byte* _path = Utf8(path))
        {
            var r = c_tuya_model_load(_path);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_model_error")]
    private static partial int c_tuya_model_error(nint* @out);

    /// <summary>what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out</summary>
    public static int tuya_model_error(out nint @out)
    {
        nint _out;
        var r = c_tuya_model_error(&_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_model")]
    private static partial int c_tuya_set_model(nint dev, byte* stem_or_product);

    /// <summary>set a device's model, by stem or product id</summary>
    public static int tuya_set_model(nint dev, string? stem_or_product)
    {
        fixed (byte* _stem_or_product = Utf8(stem_or_product))
        {
            var r = c_tuya_set_model(dev, _stem_or_product);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_match_model")]
    private static partial int c_tuya_match_model(nint dev, byte* product_id, nint* @out);

    /// <summary>the stem of the model a product id would get on this device, into *out</summary>
    public static int tuya_match_model(nint dev, string? product_id, out nint @out)
    {
        fixed (byte* _product_id = Utf8(product_id))
        {
            nint _out;
            var r = c_tuya_match_model(dev, _product_id, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_device_model")]
    private static partial int c_tuya_device_model(nint dev, nint* @out);

    /// <summary>the stem of a device's model, into *out</summary>
    public static int tuya_device_model(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_device_model(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_entity_count")]
    private static partial int c_tuya_entity_count(nint dev);

    /// <summary>how many entities a device's model has</summary>
    public static int tuya_entity_count(nint dev)
    {
        var r = c_tuya_entity_count(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_entity_at")]
    private static partial int c_tuya_entity_at(nint dev, int i, nint* @out);

    /// <summary>the key of the Ith entity, into *out</summary>
    public static int tuya_entity_at(nint dev, int i, out nint @out)
    {
        nint _out;
        var r = c_tuya_entity_at(dev, i, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_entity_info")]
    private static partial int c_tuya_entity_info(nint dev, byte* ent, byte* key, nint* @out);

    /// <summary>a fact about an entity, into *out</summary>
    public static int tuya_entity_info(nint dev, string? ent, string? key, out nint @out)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_entity_info(dev, _ent, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_count")]
    private static partial int c_tuya_prop_count(nint dev, byte* ent);

    /// <summary>how many properties an entity has</summary>
    public static int tuya_prop_count(nint dev, string? ent)
    {
        fixed (byte* _ent = Utf8(ent))
        {
            var r = c_tuya_prop_count(dev, _ent);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_at")]
    private static partial int c_tuya_prop_at(nint dev, byte* ent, int i, nint* @out);

    /// <summary>the name of the Ith property of an entity, into *out</summary>
    public static int tuya_prop_at(nint dev, string? ent, int i, out nint @out)
    {
        fixed (byte* _ent = Utf8(ent))
        {
            nint _out;
            var r = c_tuya_prop_at(dev, _ent, i, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_info")]
    private static partial int c_tuya_prop_info(nint dev, byte* ent, byte* prop, byte* key, nint* @out);

    /// <summary>a fact about a property, into *out</summary>
    public static int tuya_prop_info(nint dev, string? ent, string? prop, string? key, out nint @out)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_prop_info(dev, _ent, _prop, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get")]
    private static partial int c_tuya_get(nint dev, byte* ent, byte* prop, nint* @out);

    /// <summary>the value of a property, into *out</summary>
    public static int tuya_get(nint dev, string? ent, string? prop, out nint @out)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            nint _out;
            var r = c_tuya_get(dev, _ent, _prop, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set")]
    private static partial int c_tuya_set(nint dev, byte* ent, byte* prop, byte* value);

    /// <summary>set a property to a value, by the rules of the model</summary>
    public static int tuya_set(nint dev, string? ent, string? prop, string? value)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        fixed (byte* _value = Utf8(value))
        {
            var r = c_tuya_set(dev, _ent, _prop, _value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_preview")]
    private static partial int c_tuya_set_preview(nint dev, byte* ent, byte* prop, byte* value, nint* @out);

    /// <summary>the ID=JSON lines tuya_set would write, into *out; writes nothing</summary>
    public static int tuya_set_preview(nint dev, string? ent, string? prop, string? value, out nint @out)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        fixed (byte* _value = Utf8(value))
        {
            nint _out;
            var r = c_tuya_set_preview(dev, _ent, _prop, _value, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_entity_error")]
    private static partial int c_tuya_entity_error(nint dev, nint* @out);

    /// <summary>why the last entity call failed, into *out</summary>
    public static int tuya_entity_error(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_entity_error(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_has_value")]
    private static partial int c_tuya_prop_has_value(nint dev, byte* ent, byte* prop);

    /// <summary>TUYA_OK when a property has a value now</summary>
    public static int tuya_prop_has_value(nint dev, string? ent, string? prop)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_has_value(dev, _ent, _prop);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_int")]
    private static partial int c_tuya_prop_int(nint dev, byte* ent, byte* prop);

    /// <summary>a property's value as an int (0 when it has none)</summary>
    public static int tuya_prop_int(nint dev, string? ent, string? prop)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_int(dev, _ent, _prop);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_float")]
    private static partial double c_tuya_prop_float(nint dev, byte* ent, byte* prop);

    /// <summary>a property's value as a double (0 when it has none)</summary>
    public static double tuya_prop_float(nint dev, string? ent, string? prop)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_float(dev, _ent, _prop);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_bool")]
    private static partial int c_tuya_prop_bool(nint dev, byte* ent, byte* prop);

    /// <summary>a property's value as 0 or 1 (0 when it has none)</summary>
    public static int tuya_prop_bool(nint dev, string? ent, string? prop)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_bool(dev, _ent, _prop);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_set_int")]
    private static partial int c_tuya_prop_set_int(nint dev, byte* ent, byte* prop, int value);

    /// <summary>set a property to an int, by the rules of the model</summary>
    public static int tuya_prop_set_int(nint dev, string? ent, string? prop, int value)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_set_int(dev, _ent, _prop, value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_set_float")]
    private static partial int c_tuya_prop_set_float(nint dev, byte* ent, byte* prop, double value);

    /// <summary>set a property to a double, by the rules of the model</summary>
    public static int tuya_prop_set_float(nint dev, string? ent, string? prop, double value)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_set_float(dev, _ent, _prop, value);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_prop_set_bool")]
    private static partial int c_tuya_prop_set_bool(nint dev, byte* ent, byte* prop, int value);

    /// <summary>set a property to 0 or 1, by the rules of the model</summary>
    public static int tuya_prop_set_bool(nint dev, string? ent, string? prop, int value)
    {
        fixed (byte* _ent = Utf8(ent))
        fixed (byte* _prop = Utf8(prop))
        {
            var r = c_tuya_prop_set_bool(dev, _ent, _prop, value);
            return r;
        }
    }

    // ---- Device classes ----

    [LibraryImport(Lib, EntryPoint = "tuya_obj_open")]
    private static partial int c_tuya_obj_open(nint dev, nint* @out);

    /// <summary>an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)</summary>
    public static int tuya_obj_open(nint dev, out nint @out)
    {
        nint _out;
        var r = c_tuya_obj_open(dev, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_obj_free")]
    private static partial void c_tuya_obj_free(nint o);

    /// <summary>free the handle</summary>
    public static void tuya_obj_free(nint o)
    {
        c_tuya_obj_free(o);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_obj_role_dp")]
    private static partial int c_tuya_obj_role_dp(nint o, byte* role);

    /// <summary>obj role dp (seatuya_class(3))</summary>
    public static int tuya_obj_role_dp(nint o, string? role)
    {
        fixed (byte* _role = Utf8(role))
        {
            var r = c_tuya_obj_role_dp(o, _role);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_obj_has_role")]
    private static partial int c_tuya_obj_has_role(nint o, byte* role);

    /// <summary>obj has role (seatuya_class(3))</summary>
    public static int tuya_obj_has_role(nint o, string? role)
    {
        fixed (byte* _role = Utf8(role))
        {
            var r = c_tuya_obj_has_role(o, _role);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_is")]
    private static partial int c_tuya_is(nint o, byte* stem);

    /// <summary>is (seatuya_class(3))</summary>
    public static int tuya_is(nint o, string? stem)
    {
        fixed (byte* _stem = Utf8(stem))
        {
            var r = c_tuya_is(o, _stem);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_obj_get_num")]
    private static partial double c_tuya_obj_get_num(nint o, byte* role);

    /// <summary>obj get num (seatuya_class(3))</summary>
    public static double tuya_obj_get_num(nint o, string? role)
    {
        fixed (byte* _role = Utf8(role))
        {
            var r = c_tuya_obj_get_num(o, _role);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_obj_get_bool")]
    private static partial int c_tuya_obj_get_bool(nint o, byte* role);

    /// <summary>obj get bool (seatuya_class(3))</summary>
    public static int tuya_obj_get_bool(nint o, string? role)
    {
        fixed (byte* _role = Utf8(role))
        {
            var r = c_tuya_obj_get_bool(o, _role);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_switchable_on")]
    private static partial int c_tuya_switchable_on(nint o);

    /// <summary>switchable on (seatuya_class(3))</summary>
    public static int tuya_switchable_on(nint o)
    {
        var r = c_tuya_switchable_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_switchable_off")]
    private static partial int c_tuya_switchable_off(nint o);

    /// <summary>switchable off (seatuya_class(3))</summary>
    public static int tuya_switchable_off(nint o)
    {
        var r = c_tuya_switchable_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_switchable_toggle")]
    private static partial int c_tuya_switchable_toggle(nint o);

    /// <summary>switchable toggle (seatuya_class(3))</summary>
    public static int tuya_switchable_toggle(nint o)
    {
        var r = c_tuya_switchable_toggle(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_switchable_is_on")]
    private static partial int c_tuya_switchable_is_on(nint o);

    /// <summary>switchable is on (seatuya_class(3))</summary>
    public static int tuya_switchable_is_on(nint o)
    {
        var r = c_tuya_switchable_is_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dimmable_set_percent")]
    private static partial int c_tuya_dimmable_set_percent(nint o, int pct);

    /// <summary>dimmable set percent (seatuya_class(3))</summary>
    public static int tuya_dimmable_set_percent(nint o, int pct)
    {
        var r = c_tuya_dimmable_set_percent(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_dimmable_get_percent")]
    private static partial int c_tuya_dimmable_get_percent(nint o);

    /// <summary>dimmable get percent (seatuya_class(3))</summary>
    public static int tuya_dimmable_get_percent(nint o)
    {
        var r = c_tuya_dimmable_get_percent(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_mode_set")]
    private static partial int c_tuya_mode_set(nint o, byte* role, byte* mode);

    /// <summary>mode set (seatuya_class(3))</summary>
    public static int tuya_mode_set(nint o, string? role, string? mode)
    {
        fixed (byte* _role = Utf8(role))
        fixed (byte* _mode = Utf8(mode))
        {
            var r = c_tuya_mode_set(o, _role, _mode);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_climate_set_temp")]
    private static partial int c_tuya_climate_set_temp(nint o, double celsius);

    /// <summary>climate set temp (seatuya_class(3))</summary>
    public static int tuya_climate_set_temp(nint o, double celsius)
    {
        var r = c_tuya_climate_set_temp(o, celsius);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_climate_get_temp")]
    private static partial double c_tuya_climate_get_temp(nint o);

    /// <summary>climate get temp (seatuya_class(3))</summary>
    public static double tuya_climate_get_temp(nint o)
    {
        var r = c_tuya_climate_get_temp(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_climate_set_mode")]
    private static partial int c_tuya_climate_set_mode(nint o, byte* mode);

    /// <summary>climate set mode (seatuya_class(3))</summary>
    public static int tuya_climate_set_mode(nint o, string? mode)
    {
        fixed (byte* _mode = Utf8(mode))
        {
            var r = c_tuya_climate_set_mode(o, _mode);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_climate_set_preset")]
    private static partial int c_tuya_climate_set_preset(nint o, byte* preset);

    /// <summary>climate set preset (seatuya_class(3))</summary>
    public static int tuya_climate_set_preset(nint o, string? preset)
    {
        fixed (byte* _preset = Utf8(preset))
        {
            var r = c_tuya_climate_set_preset(o, _preset);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_bulb_on")]
    private static partial int c_tuya_bulb_on(nint o);

    /// <summary>bulb on (seatuya_class(3))</summary>
    public static int tuya_bulb_on(nint o)
    {
        var r = c_tuya_bulb_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_bulb_off")]
    private static partial int c_tuya_bulb_off(nint o);

    /// <summary>bulb off (seatuya_class(3))</summary>
    public static int tuya_bulb_off(nint o)
    {
        var r = c_tuya_bulb_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_bulb_set_brightness")]
    private static partial int c_tuya_bulb_set_brightness(nint o, int pct);

    /// <summary>bulb set brightness (seatuya_class(3))</summary>
    public static int tuya_bulb_set_brightness(nint o, int pct)
    {
        var r = c_tuya_bulb_set_brightness(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_bulb_set_color_temp")]
    private static partial int c_tuya_bulb_set_color_temp(nint o, int pct);

    /// <summary>bulb set color temp (seatuya_class(3))</summary>
    public static int tuya_bulb_set_color_temp(nint o, int pct)
    {
        var r = c_tuya_bulb_set_color_temp(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_outlet_on")]
    private static partial int c_tuya_outlet_on(nint o);

    /// <summary>outlet on (seatuya_class(3))</summary>
    public static int tuya_outlet_on(nint o)
    {
        var r = c_tuya_outlet_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_outlet_off")]
    private static partial int c_tuya_outlet_off(nint o);

    /// <summary>outlet off (seatuya_class(3))</summary>
    public static int tuya_outlet_off(nint o)
    {
        var r = c_tuya_outlet_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_outlet_power_w")]
    private static partial double c_tuya_outlet_power_w(nint o);

    /// <summary>outlet power w (seatuya_class(3))</summary>
    public static double tuya_outlet_power_w(nint o)
    {
        var r = c_tuya_outlet_power_w(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_outlet_energy_kwh")]
    private static partial double c_tuya_outlet_energy_kwh(nint o);

    /// <summary>outlet energy kwh (seatuya_class(3))</summary>
    public static double tuya_outlet_energy_kwh(nint o)
    {
        var r = c_tuya_outlet_energy_kwh(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cover_open")]
    private static partial int c_tuya_cover_open(nint o);

    /// <summary>cover open (seatuya_class(3))</summary>
    public static int tuya_cover_open(nint o)
    {
        var r = c_tuya_cover_open(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cover_close")]
    private static partial int c_tuya_cover_close(nint o);

    /// <summary>cover close (seatuya_class(3))</summary>
    public static int tuya_cover_close(nint o)
    {
        var r = c_tuya_cover_close(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cover_stop")]
    private static partial int c_tuya_cover_stop(nint o);

    /// <summary>cover stop (seatuya_class(3))</summary>
    public static int tuya_cover_stop(nint o)
    {
        var r = c_tuya_cover_stop(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cover_set_position")]
    private static partial int c_tuya_cover_set_position(nint o, int pct);

    /// <summary>cover set position (seatuya_class(3))</summary>
    public static int tuya_cover_set_position(nint o, int pct)
    {
        var r = c_tuya_cover_set_position(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cover_get_position")]
    private static partial int c_tuya_cover_get_position(nint o);

    /// <summary>cover get position (seatuya_class(3))</summary>
    public static int tuya_cover_get_position(nint o)
    {
        var r = c_tuya_cover_get_position(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_fan_on")]
    private static partial int c_tuya_fan_on(nint o);

    /// <summary>fan on (seatuya_class(3))</summary>
    public static int tuya_fan_on(nint o)
    {
        var r = c_tuya_fan_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_fan_off")]
    private static partial int c_tuya_fan_off(nint o);

    /// <summary>fan off (seatuya_class(3))</summary>
    public static int tuya_fan_off(nint o)
    {
        var r = c_tuya_fan_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_fan_set_speed")]
    private static partial int c_tuya_fan_set_speed(nint o, int pct);

    /// <summary>fan set speed (seatuya_class(3))</summary>
    public static int tuya_fan_set_speed(nint o, int pct)
    {
        var r = c_tuya_fan_set_speed(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_fan_set_preset")]
    private static partial int c_tuya_fan_set_preset(nint o, byte* preset);

    /// <summary>fan set preset (seatuya_class(3))</summary>
    public static int tuya_fan_set_preset(nint o, string? preset)
    {
        fixed (byte* _preset = Utf8(preset))
        {
            var r = c_tuya_fan_set_preset(o, _preset);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_humidifier_on")]
    private static partial int c_tuya_humidifier_on(nint o);

    /// <summary>humidifier on (seatuya_class(3))</summary>
    public static int tuya_humidifier_on(nint o)
    {
        var r = c_tuya_humidifier_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_humidifier_off")]
    private static partial int c_tuya_humidifier_off(nint o);

    /// <summary>humidifier off (seatuya_class(3))</summary>
    public static int tuya_humidifier_off(nint o)
    {
        var r = c_tuya_humidifier_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_humidifier_set_target")]
    private static partial int c_tuya_humidifier_set_target(nint o, int rh);

    /// <summary>humidifier set target (seatuya_class(3))</summary>
    public static int tuya_humidifier_set_target(nint o, int rh)
    {
        var r = c_tuya_humidifier_set_target(o, rh);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_humidifier_set_mode")]
    private static partial int c_tuya_humidifier_set_mode(nint o, byte* mode);

    /// <summary>humidifier set mode (seatuya_class(3))</summary>
    public static int tuya_humidifier_set_mode(nint o, string? mode)
    {
        fixed (byte* _mode = Utf8(mode))
        {
            var r = c_tuya_humidifier_set_mode(o, _mode);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_vacuum_start")]
    private static partial int c_tuya_vacuum_start(nint o);

    /// <summary>vacuum start (seatuya_class(3))</summary>
    public static int tuya_vacuum_start(nint o)
    {
        var r = c_tuya_vacuum_start(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_vacuum_stop")]
    private static partial int c_tuya_vacuum_stop(nint o);

    /// <summary>vacuum stop (seatuya_class(3))</summary>
    public static int tuya_vacuum_stop(nint o)
    {
        var r = c_tuya_vacuum_stop(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_vacuum_return_to_base")]
    private static partial int c_tuya_vacuum_return_to_base(nint o);

    /// <summary>vacuum return to base (seatuya_class(3))</summary>
    public static int tuya_vacuum_return_to_base(nint o)
    {
        var r = c_tuya_vacuum_return_to_base(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_lock_unlock")]
    private static partial int c_tuya_lock_unlock(nint o);

    /// <summary>lock unlock (seatuya_class(3))</summary>
    public static int tuya_lock_unlock(nint o)
    {
        var r = c_tuya_lock_unlock(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_lock_is_locked")]
    private static partial int c_tuya_lock_is_locked(nint o);

    /// <summary>lock is locked (seatuya_class(3))</summary>
    public static int tuya_lock_is_locked(nint o)
    {
        var r = c_tuya_lock_is_locked(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_water_heater_on")]
    private static partial int c_tuya_water_heater_on(nint o);

    /// <summary>water heater on (seatuya_class(3))</summary>
    public static int tuya_water_heater_on(nint o)
    {
        var r = c_tuya_water_heater_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_water_heater_off")]
    private static partial int c_tuya_water_heater_off(nint o);

    /// <summary>water heater off (seatuya_class(3))</summary>
    public static int tuya_water_heater_off(nint o)
    {
        var r = c_tuya_water_heater_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_water_heater_set_temp")]
    private static partial int c_tuya_water_heater_set_temp(nint o, double celsius);

    /// <summary>water heater set temp (seatuya_class(3))</summary>
    public static int tuya_water_heater_set_temp(nint o, double celsius)
    {
        var r = c_tuya_water_heater_set_temp(o, celsius);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_water_heater_get_temp")]
    private static partial double c_tuya_water_heater_get_temp(nint o);

    /// <summary>water heater get temp (seatuya_class(3))</summary>
    public static double tuya_water_heater_get_temp(nint o)
    {
        var r = c_tuya_water_heater_get_temp(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_valve_open")]
    private static partial int c_tuya_valve_open(nint o);

    /// <summary>valve open (seatuya_class(3))</summary>
    public static int tuya_valve_open(nint o)
    {
        var r = c_tuya_valve_open(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_valve_close")]
    private static partial int c_tuya_valve_close(nint o);

    /// <summary>valve close (seatuya_class(3))</summary>
    public static int tuya_valve_close(nint o)
    {
        var r = c_tuya_valve_close(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_siren_on")]
    private static partial int c_tuya_siren_on(nint o);

    /// <summary>siren on (seatuya_class(3))</summary>
    public static int tuya_siren_on(nint o)
    {
        var r = c_tuya_siren_on(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_siren_off")]
    private static partial int c_tuya_siren_off(nint o);

    /// <summary>siren off (seatuya_class(3))</summary>
    public static int tuya_siren_off(nint o)
    {
        var r = c_tuya_siren_off(o);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_siren_set_volume")]
    private static partial int c_tuya_siren_set_volume(nint o, int pct);

    /// <summary>siren set volume (seatuya_class(3))</summary>
    public static int tuya_siren_set_volume(nint o, int pct)
    {
        var r = c_tuya_siren_set_volume(o, pct);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_siren_set_tone")]
    private static partial int c_tuya_siren_set_tone(nint o, byte* tone);

    /// <summary>siren set tone (seatuya_class(3))</summary>
    public static int tuya_siren_set_tone(nint o, string? tone)
    {
        fixed (byte* _tone = Utf8(tone))
        {
            var r = c_tuya_siren_set_tone(o, _tone);
            return r;
        }
    }

    // ---- The Tuya cloud ----

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_new")]
    private static partial int c_tuya_cloud_new(byte* region, byte* key, byte* secret, nint* @out);

    /// <summary>a client of the Tuya cloud's OpenAPI, a handle into *out</summary>
    public static int tuya_cloud_new(string? region, string? key, string? secret, out nint @out)
    {
        fixed (byte* _region = Utf8(region))
        fixed (byte* _key = Utf8(key))
        fixed (byte* _secret = Utf8(secret))
        {
            nint _out;
            var r = c_tuya_cloud_new(_region, _key, _secret, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_free")]
    private static partial void c_tuya_cloud_free(nint c);

    /// <summary>free the handle</summary>
    public static void tuya_cloud_free(nint c)
    {
        c_tuya_cloud_free(c);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_use_https")]
    private static partial int c_tuya_cloud_use_https(nint c);

    /// <summary>use the HTTPS transport of libseatuya_cloud</summary>
    public static int tuya_cloud_use_https(nint c)
    {
        var r = c_tuya_cloud_use_https(c);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_call")]
    private static partial int c_tuya_cloud_call(nint c, byte* method, byte* path, byte* body, nint* @out);

    /// <summary>a signed call of the OpenAPI, the result as JSON into *out</summary>
    public static int tuya_cloud_call(nint c, string? method, string? path, string? body, out nint @out)
    {
        fixed (byte* _method = Utf8(method))
        fixed (byte* _path = Utf8(path))
        fixed (byte* _body = Utf8(body))
        {
            nint _out;
            var r = c_tuya_cloud_call(c, _method, _path, _body, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_device_info")]
    private static partial int c_tuya_cloud_device_info(nint c, byte* device_id, byte* key, nint* @out);

    /// <summary>a fact of a device (local_key, name, ...) into *out</summary>
    public static int tuya_cloud_device_info(nint c, string? device_id, string? key, out nint @out)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_cloud_device_info(c, _device_id, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_devices")]
    private static partial int c_tuya_cloud_devices(nint c, byte* device_id);

    /// <summary>the devices of the account of a device: how many, or a negative code</summary>
    public static int tuya_cloud_devices(nint c, string? device_id)
    {
        fixed (byte* _device_id = Utf8(device_id))
        {
            var r = c_tuya_cloud_devices(c, _device_id);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_device_at")]
    private static partial int c_tuya_cloud_device_at(nint c, int i, byte* key, nint* @out);

    /// <summary>a fact of the I-th device listed by tuya_cloud_devices into *out</summary>
    public static int tuya_cloud_device_at(nint c, int i, string? key, out nint @out)
    {
        fixed (byte* _key = Utf8(key))
        {
            nint _out;
            var r = c_tuya_cloud_device_at(c, i, _key, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_thing_model")]
    private static partial int c_tuya_cloud_thing_model(nint c, byte* device_id, nint* @out);

    /// <summary>a device's thing model, as JSON text into *out</summary>
    public static int tuya_cloud_thing_model(nint c, string? device_id, out nint @out)
    {
        fixed (byte* _device_id = Utf8(device_id))
        {
            nint _out;
            var r = c_tuya_cloud_thing_model(c, _device_id, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_thing2dev")]
    private static partial int c_tuya_thing2dev(nint c, byte* model_json, byte* product_id, byte* product_name, nint* @out);

    /// <summary>a thing model to the text of a .device file into *out</summary>
    public static int tuya_thing2dev(nint c, string? model_json, string? product_id, string? product_name, out nint @out)
    {
        fixed (byte* _model_json = Utf8(model_json))
        fixed (byte* _product_id = Utf8(product_id))
        fixed (byte* _product_name = Utf8(product_name))
        {
            nint _out;
            var r = c_tuya_thing2dev(c, _model_json, _product_id, _product_name, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_cloud_error")]
    private static partial int c_tuya_cloud_error(nint c, nint* @out);

    /// <summary>why the last call failed: the code, and the words into *out</summary>
    public static int tuya_cloud_error(nint c, out nint @out)
    {
        nint _out;
        var r = c_tuya_cloud_error(c, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_make")]
    private static partial int c_tuya_report_make(nint c, byte* device_id, nint* @out);

    /// <summary>make the report of a device product, the text of its .device into *out</summary>
    public static int tuya_report_make(nint c, string? device_id, out nint @out)
    {
        fixed (byte* _device_id = Utf8(device_id))
        {
            nint _out;
            var r = c_tuya_report_make(c, _device_id, &_out);
            @out = _out;
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_install")]
    private static partial int c_tuya_report_install(nint c, nint* @out);

    /// <summary>write the report made where tuya_model_load finds it, the path into *out</summary>
    public static int tuya_report_install(nint c, out nint @out)
    {
        nint _out;
        var r = c_tuya_report_install(c, &_out);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_state")]
    private static partial int c_tuya_report_state(nint c, byte* product_id);

    /// <summary>the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code</summary>
    public static int tuya_report_state(nint c, string? product_id)
    {
        fixed (byte* _product_id = Utf8(product_id))
        {
            var r = c_tuya_report_state(c, _product_id);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_answer")]
    private static partial int c_tuya_report_answer(nint c, int yes);

    /// <summary>record the user's answer (1 yes, 0 no) for the report last made</summary>
    public static int tuya_report_answer(nint c, int yes)
    {
        var r = c_tuya_report_answer(c, yes);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_send")]
    private static partial int c_tuya_report_send(nint c, byte* product_id);

    /// <summary>send the kept report of a product after a yes</summary>
    public static int tuya_report_send(nint c, string? product_id)
    {
        fixed (byte* _product_id = Utf8(product_id))
        {
            var r = c_tuya_report_send(c, _product_id);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_set_url")]
    private static partial int c_tuya_report_set_url(nint c, byte* url);

    /// <summary>the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)</summary>
    public static int tuya_report_set_url(nint c, string? url)
    {
        fixed (byte* _url = Utf8(url))
        {
            var r = c_tuya_report_set_url(c, _url);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_report_url")]
    private static partial int c_tuya_report_url(nint c, nint* @out);

    /// <summary>the address reports go to, into *out (empty when there is none)</summary>
    public static int tuya_report_url(nint c, out nint @out)
    {
        nint _out;
        var r = c_tuya_report_url(c, &_out);
        @out = _out;
        return r;
    }
}
