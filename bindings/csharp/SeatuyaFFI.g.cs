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
        return NativeLibrary.TryLoad("libseatuya.so.0", out h) ? h : 0;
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

    [LibraryImport(Lib, EntryPoint = "tuya_free_string")]
    private static partial void c_tuya_free_string(nint str);

    /* a string the caller frees: copied, then freed */
    private static string? Take(nint p)
    {
        if (p == 0)
            return null;
        string? s = Marshal.PtrToStringUTF8(p);
        c_tuya_free_string(p);
        return s;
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

    public const int TUYA_RECOMMENDED_BUFSIZE = 1024;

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

    // ---- Tuya command types ----

    // ---- Protocol versions ----

    // ---- Session state ----

    // ---- Socket state ----

    // ---- Opaque device handle ----

    // ---- Lifecycle ----

    [LibraryImport(Lib, EntryPoint = "tuya_create")]
    private static partial nint c_tuya_create(byte* device_id, byte* address, byte* local_key, byte* version);

    /// <summary>a handle for a device, connected and its session negotiated</summary>
    [Obsolete("use tuya_open")]
    public static nint tuya_create(string? device_id, string? address, string? local_key, string? version)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _address = Utf8(address))
        fixed (byte* _local_key = Utf8(local_key))
        fixed (byte* _version = Utf8(version))
        {
            var r = c_tuya_create(_device_id, _address, _local_key, _version);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_alloc")]
    private static partial nint c_tuya_alloc(byte* version);

    /// <summary>a handle for a device that speaks VERSION, not connected</summary>
    [Obsolete("use tuya_new")]
    public static nint tuya_alloc(string? version)
    {
        fixed (byte* _version = Utf8(version))
        {
            var r = c_tuya_alloc(_version);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_destroy")]
    private static partial void c_tuya_destroy(nint dev);

    /// <summary>disconnect and free the handle</summary>
    [Obsolete("use tuya_free")]
    public static void tuya_destroy(nint dev)
    {
        c_tuya_destroy(dev);
    }

    // ---- Credentials ----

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

    [LibraryImport(Lib, EntryPoint = "tuya_get_device_id")]
    private static partial byte* c_tuya_get_device_id(nint dev);

    /// <summary>the device id set</summary>
    [Obsolete("use tuya_device_id")]
    public static string? tuya_get_device_id(nint dev)
    {
        var r = c_tuya_get_device_id(dev);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_local_key")]
    private static partial byte* c_tuya_get_local_key(nint dev);

    /// <summary>the local key set</summary>
    [Obsolete("use tuya_local_key")]
    public static string? tuya_get_local_key(nint dev)
    {
        var r = c_tuya_get_local_key(dev);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_ip")]
    private static partial byte* c_tuya_get_ip(nint dev);

    /// <summary>the address connected to</summary>
    [Obsolete("use tuya_host")]
    public static string? tuya_get_ip(nint dev)
    {
        var r = c_tuya_get_ip(dev);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    // ---- Connection ----

    [LibraryImport(Lib, EntryPoint = "tuya_connect")]
    private static partial byte c_tuya_connect(nint dev, byte* hostname);

    /// <summary>connect to the device at HOSTNAME, port 6668</summary>
    [Obsolete("use tuya_connect_port")]
    public static bool tuya_connect(nint dev, string? hostname)
    {
        fixed (byte* _hostname = Utf8(hostname))
        {
            var r = c_tuya_connect(dev, _hostname);
            return r != 0;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_disconnect")]
    private static partial void c_tuya_disconnect(nint dev);

    /// <summary>close the connection</summary>
    public static void tuya_disconnect(nint dev)
    {
        c_tuya_disconnect(dev);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_is_connected")]
    private static partial byte c_tuya_is_connected(nint dev);

    /// <summary>whether it is connected</summary>
    [Obsolete("use tuya_fd, -1 when not connected")]
    public static bool tuya_is_connected(nint dev)
    {
        var r = c_tuya_is_connected(dev);
        return r != 0;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_reconnect")]
    private static partial byte c_tuya_reconnect(nint dev);

    /// <summary>connect again, and negotiate the session again in 3.4 and 3.5</summary>
    [Obsolete("use tuya_reconnect_rc")]
    public static bool tuya_reconnect(nint dev)
    {
        var r = c_tuya_reconnect(dev);
        return r != 0;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_retry_limit")]
    private static partial void c_tuya_set_retry_limit(nint dev, int limit);

    /// <summary>how many times a round trip retries</summary>
    [Obsolete("use tuya_set_retry")]
    public static void tuya_set_retry_limit(nint dev, int limit)
    {
        c_tuya_set_retry_limit(dev, limit);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_retry_delay")]
    private static partial void c_tuya_set_retry_delay(nint dev, int delay_ms);

    /// <summary>the milliseconds between retries</summary>
    [Obsolete("use tuya_set_retry")]
    public static void tuya_set_retry_delay(nint dev, int delay_ms)
    {
        c_tuya_set_retry_delay(dev, delay_ms);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_retry_limit")]
    private static partial int c_tuya_get_retry_limit(nint dev);

    /// <summary>how many times a round trip retries</summary>
    [Obsolete("use tuya_retry_limit")]
    public static int tuya_get_retry_limit(nint dev)
    {
        var r = c_tuya_get_retry_limit(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_retry_delay")]
    private static partial int c_tuya_get_retry_delay(nint dev);

    /// <summary>the milliseconds between retries</summary>
    [Obsolete("use tuya_retry_delay")]
    public static int tuya_get_retry_delay(nint dev)
    {
        var r = c_tuya_get_retry_delay(dev);
        return r;
    }

    // ---- Session negotiation (required for protocol 3.4+) ----

    [LibraryImport(Lib, EntryPoint = "tuya_negotiate_session")]
    private static partial byte c_tuya_negotiate_session(nint dev, byte* local_key);

    /// <summary>negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)</summary>
    [Obsolete("tuya_connect_port negotiates")]
    public static bool tuya_negotiate_session(nint dev, string? local_key)
    {
        fixed (byte* _local_key = Utf8(local_key))
        {
            var r = c_tuya_negotiate_session(dev, _local_key);
            return r != 0;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_negotiate_session_start")]
    private static partial byte c_tuya_negotiate_session_start(nint dev, byte* local_key);

    /// <summary>send the first message of the negotiation</summary>
    [Obsolete("tuya_connect_port negotiates")]
    public static bool tuya_negotiate_session_start(nint dev, string? local_key)
    {
        fixed (byte* _local_key = Utf8(local_key))
        {
            var r = c_tuya_negotiate_session_start(dev, _local_key);
            return r != 0;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_negotiate_session_finalize")]
    private static partial byte c_tuya_negotiate_session_finalize(nint dev, byte* buf, int size, byte* local_key);

    /// <summary>finish the negotiation with the device's answer</summary>
    [Obsolete("tuya_connect_port negotiates")]
    public static bool tuya_negotiate_session_finalize(nint dev, ReadOnlySpan<byte> buf, string? local_key)
    {
        fixed (byte* _buf = buf)
        fixed (byte* _local_key = Utf8(local_key))
        {
            var r = c_tuya_negotiate_session_finalize(dev, _buf, buf.Length, _local_key);
            return r != 0;
        }
    }

    // ---- State queries ----

    [LibraryImport(Lib, EntryPoint = "tuya_get_protocol")]
    private static partial int c_tuya_get_protocol(nint dev);

    /// <summary>the protocol version</summary>
    [Obsolete("use tuya_protocol")]
    public static int tuya_get_protocol(nint dev)
    {
        var r = c_tuya_get_protocol(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_session_state")]
    private static partial int c_tuya_get_session_state(nint dev);

    /// <summary>the state of the session</summary>
    [Obsolete("use tuya_session")]
    public static int tuya_get_session_state(nint dev)
    {
        var r = c_tuya_get_session_state(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_socket_state")]
    private static partial int c_tuya_get_socket_state(nint dev);

    /// <summary>the state of the connection</summary>
    [Obsolete("use tuya_socket")]
    public static int tuya_get_socket_state(nint dev)
    {
        var r = c_tuya_get_socket_state(dev);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_get_last_error")]
    private static partial int c_tuya_get_last_error(nint dev);

    /// <summary>the last error of the connection, an errno value</summary>
    [Obsolete("use tuya_errno")]
    public static int tuya_get_last_error(nint dev)
    {
        var r = c_tuya_get_last_error(dev);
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

    // ---- Async mode ----

    [LibraryImport(Lib, EntryPoint = "tuya_set_async_mode")]
    private static partial void c_tuya_set_async_mode(nint dev, byte async);

    /// <summary>make receives return at once when nothing is waiting</summary>
    [Obsolete("use tuya_set_nonblocking")]
    public static void tuya_set_async_mode(nint dev, bool async)
    {
        c_tuya_set_async_mode(dev, (byte)(async ? 1 : 0));
    }

    [LibraryImport(Lib, EntryPoint = "tuya_is_socket_readable")]
    private static partial byte c_tuya_is_socket_readable(nint dev);

    /// <summary>whether something is waiting to be read</summary>
    [Obsolete("use tuya_readable")]
    public static bool tuya_is_socket_readable(nint dev)
    {
        var r = c_tuya_is_socket_readable(dev);
        return r != 0;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_is_socket_writable")]
    private static partial byte c_tuya_is_socket_writable(nint dev);

    /// <summary>whether the connection can be written</summary>
    [Obsolete("use tuya_writable")]
    public static bool tuya_is_socket_writable(nint dev)
    {
        var r = c_tuya_is_socket_writable(dev);
        return r != 0;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_session_ready")]
    private static partial byte c_tuya_set_session_ready(nint dev);

    /// <summary>mark the session ready (async use, 3.4 and 3.5)</summary>
    [Obsolete("tuya_connect_port makes the session ready")]
    public static bool tuya_set_session_ready(nint dev)
    {
        var r = c_tuya_set_session_ready(dev);
        return r != 0;
    }

    // ---- Message building and decoding ----

    [LibraryImport(Lib, EntryPoint = "tuya_build_message")]
    private static partial int c_tuya_build_message(nint dev, byte* buf, int cmd, byte* payload, byte* key);

    /// <summary>a frame for CMD carrying PAYLOAD, into BUF</summary>
    [Obsolete("use tuya_frame_build")]
    public static int tuya_build_message(nint dev, Span<byte> buf, int cmd, string? payload, string? key)
    {
        if (buf.Length < 1024)
            throw new ArgumentException("fewer than 1024 bytes", nameof(buf));
        fixed (byte* _buf = buf)
        fixed (byte* _payload = Utf8(payload))
        fixed (byte* _key = Utf8(key))
        {
            var r = c_tuya_build_message(dev, _buf, cmd, _payload, _key);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_decode_message")]
    private static partial nint c_tuya_decode_message(nint dev, byte* buf, int size, byte* key);

    /// <summary>the payload of the frames in BUF</summary>
    [Obsolete("use tuya_frame_decode")]
    public static string? tuya_decode_message(nint dev, ReadOnlySpan<byte> buf, string? key)
    {
        fixed (byte* _buf = buf)
        fixed (byte* _key = Utf8(key))
        {
            var r = c_tuya_decode_message(dev, _buf, buf.Length, _key);
            return Take(r);
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_generate_payload")]
    private static partial nint c_tuya_generate_payload(nint dev, int cmd, byte* device_id, byte* datapoints);

    /// <summary>the JSON payload of CMD for a device</summary>
    [Obsolete("use tuya_frame_build with a NULL payload")]
    public static string? tuya_generate_payload(nint dev, int cmd, string? device_id, string? datapoints)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _datapoints = Utf8(datapoints))
        {
            var r = c_tuya_generate_payload(dev, cmd, _device_id, _datapoints);
            return Take(r);
        }
    }

    // ---- Raw send/receive ----

    [LibraryImport(Lib, EntryPoint = "tuya_send")]
    private static partial int c_tuya_send(nint dev, byte* buf, int size);

    /// <summary>send bytes as they are</summary>
    [Obsolete("use tuya_send_raw")]
    public static int tuya_send(nint dev, ReadOnlySpan<byte> buf)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_send(dev, _buf, buf.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_receive")]
    private static partial int c_tuya_receive(nint dev, byte* buf, int maxsize, int minsize);

    /// <summary>receive bytes as they come</summary>
    [Obsolete("use tuya_recv_frame")]
    public static int tuya_receive(nint dev, Span<byte> buf, int minsize)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_receive(dev, _buf, buf.Length, minsize);
            return r;
        }
    }

    // ---- High-level round-trip operations ----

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

    [LibraryImport(Lib, EntryPoint = "tuya_set_value_bool")]
    private static partial nint c_tuya_set_value_bool(nint dev, int dp, byte value);

    /// <summary>set data point DP to a boolean</summary>
    [Obsolete("use tuya_set_bool")]
    public static string? tuya_set_value_bool(nint dev, int dp, bool value)
    {
        var r = c_tuya_set_value_bool(dev, dp, (byte)(value ? 1 : 0));
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_value_int")]
    private static partial nint c_tuya_set_value_int(nint dev, int dp, int value);

    /// <summary>set data point DP to an integer</summary>
    [Obsolete("use tuya_set_int")]
    public static string? tuya_set_value_int(nint dev, int dp, int value)
    {
        var r = c_tuya_set_value_int(dev, dp, value);
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_value_string")]
    private static partial nint c_tuya_set_value_string(nint dev, int dp, byte* value);

    /// <summary>set data point DP to a string</summary>
    [Obsolete("use tuya_set_str")]
    public static string? tuya_set_value_string(nint dev, int dp, string? value)
    {
        fixed (byte* _value = Utf8(value))
        {
            var r = c_tuya_set_value_string(dev, dp, _value);
            return Take(r);
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_set_value_float")]
    private static partial nint c_tuya_set_value_float(nint dev, int dp, double value);

    /// <summary>set data point DP to a number</summary>
    [Obsolete("use tuya_set_double")]
    public static string? tuya_set_value_float(nint dev, int dp, double value)
    {
        var r = c_tuya_set_value_float(dev, dp, value);
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_turn_on")]
    private static partial nint c_tuya_turn_on(nint dev, int switch_dp);

    /// <summary>set the switch data point to true</summary>
    [Obsolete("use tuya_set_bool")]
    public static string? tuya_turn_on(nint dev, int switch_dp)
    {
        var r = c_tuya_turn_on(dev, switch_dp);
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_turn_off")]
    private static partial nint c_tuya_turn_off(nint dev, int switch_dp);

    /// <summary>set the switch data point to false</summary>
    [Obsolete("use tuya_set_bool")]
    public static string? tuya_turn_off(nint dev, int switch_dp)
    {
        var r = c_tuya_turn_off(dev, switch_dp);
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_status")]
    private static partial nint c_tuya_status(nint dev);

    /// <summary>the device's data points</summary>
    [Obsolete("use tuya_refresh and the tuya_dp_* accessors")]
    public static string? tuya_status(nint dev)
    {
        var r = c_tuya_status(dev);
        return Take(r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_heartbeat")]
    private static partial nint c_tuya_heartbeat(nint dev);

    /// <summary>send a heartbeat</summary>
    [Obsolete("use tuya_ping")]
    public static string? tuya_heartbeat(nint dev)
    {
        var r = c_tuya_heartbeat(dev);
        return Take(r);
    }

    // ---- Memory management ----

    /// <summary>free a string the library returned to the caller (this layer frees the strings it returns already)</summary>
    public static void tuya_free_string(nint str) => c_tuya_free_string(str);

    // ---- Configuration files ----

    [LibraryImport(Lib, EntryPoint = "tuya_conf_load")]
    private static partial nint c_tuya_conf_load(byte* path);

    /// <summary>read seatuya.conf at PATH</summary>
    public static nint tuya_conf_load(string? path)
    {
        fixed (byte* _path = Utf8(path))
        {
            var r = c_tuya_conf_load(_path);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_load_tinytuya")]
    private static partial nint c_tuya_conf_load_tinytuya(byte* path);

    /// <summary>read tinytuya.json at PATH</summary>
    public static nint tuya_conf_load_tinytuya(string? path)
    {
        fixed (byte* _path = Utf8(path))
        {
            var r = c_tuya_conf_load_tinytuya(_path);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_error")]
    private static partial byte* c_tuya_conf_error(nint conf);

    /// <summary>why the file was not read, or NULL</summary>
    public static string? tuya_conf_error(nint conf)
    {
        var r = c_tuya_conf_error(conf);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_get")]
    private static partial byte* c_tuya_conf_get(nint conf, byte* table, byte* key);

    /// <summary>the value of KEY in [TABLE]</summary>
    public static string? tuya_conf_get(nint conf, string? table, string? key)
    {
        fixed (byte* _table = Utf8(table))
        fixed (byte* _key = Utf8(key))
        {
            var r = c_tuya_conf_get(conf, _table, _key);
            return Marshal.PtrToStringUTF8((nint)r);
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_conf_free")]
    private static partial void c_tuya_conf_free(nint conf);

    /// <summary>free the handle</summary>
    public static void tuya_conf_free(nint conf)
    {
        c_tuya_conf_free(conf);
    }

    // ---- Constants ----

    // ---- The 0.2.0 interface: rules ----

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
    private static partial byte* c_tuya_protocol_name(int p);

    /// <summary>the name of a protocol version, "3.3"</summary>
    public static string? tuya_protocol_name(int p)
    {
        var r = c_tuya_protocol_name(p);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    // ---- Handles ----

    [LibraryImport(Lib, EntryPoint = "tuya_new")]
    private static partial int c_tuya_new(nint* @out, int proto);

    /// <summary>a new handle, not connected, into *out</summary>
    public static int tuya_new(out nint @out, int proto)
    {
        nint _out;
        var r = c_tuya_new(&_out, proto);
        @out = _out;
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_open")]
    private static partial int c_tuya_open(nint* @out, byte* device_id, byte* host, byte* local_key, int proto);

    /// <summary>a new handle into *out, its credentials set, connected and negotiated</summary>
    public static int tuya_open(out nint @out, string? device_id, string? host, string? local_key, int proto)
    {
        fixed (byte* _device_id = Utf8(device_id))
        fixed (byte* _host = Utf8(host))
        fixed (byte* _local_key = Utf8(local_key))
        {
            nint _out;
            var r = c_tuya_open(&_out, _device_id, _host, _local_key, proto);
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
    private static partial int c_tuya_set_protocol(nint dev, int proto);

    /// <summary>change the protocol of a handle that is not connected</summary>
    public static int tuya_set_protocol(nint dev, int proto)
    {
        var r = c_tuya_set_protocol(dev, proto);
        return r;
    }

    [LibraryImport(Lib, EntryPoint = "tuya_device_id")]
    private static partial byte* c_tuya_device_id(nint dev);

    /// <summary>the device id</summary>
    public static string? tuya_device_id(nint dev)
    {
        var r = c_tuya_device_id(dev);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_local_key")]
    private static partial byte* c_tuya_local_key(nint dev);

    /// <summary>the local key</summary>
    public static string? tuya_local_key(nint dev)
    {
        var r = c_tuya_local_key(dev);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_host")]
    private static partial byte* c_tuya_host(nint dev);

    /// <summary>the host it connects to</summary>
    public static string? tuya_host(nint dev)
    {
        var r = c_tuya_host(dev);
        return Marshal.PtrToStringUTF8((nint)r);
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

    // ---- Connection ----

    [LibraryImport(Lib, EntryPoint = "tuya_connect_port")]
    private static partial int c_tuya_connect_port(nint dev, byte* host, int port);

    /// <summary>connect to a host and port and negotiate the session</summary>
    public static int tuya_connect_port(nint dev, string? host, int port)
    {
        fixed (byte* _host = Utf8(host))
        {
            var r = c_tuya_connect_port(dev, _host, port);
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

    [LibraryImport(Lib, EntryPoint = "tuya_reconnect_rc")]
    private static partial int c_tuya_reconnect_rc(nint dev);

    /// <summary>reconnect to the same host, with a status code</summary>
    public static int tuya_reconnect_rc(nint dev)
    {
        var r = c_tuya_reconnect_rc(dev);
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

    // ---- Poll set (device22) ----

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
    private static partial byte* c_tuya_dp_str_at(nint dev, int i);

    /// <summary>the value at position i as text</summary>
    public static string? tuya_dp_str_at(nint dev, int i)
    {
        var r = c_tuya_dp_str_at(dev, i);
        return Marshal.PtrToStringUTF8((nint)r);
    }

    [LibraryImport(Lib, EntryPoint = "tuya_status_json")]
    private static partial byte* c_tuya_status_json(nint dev);

    /// <summary>the data points as the device sent them, JSON</summary>
    public static string? tuya_status_json(nint dev)
    {
        var r = c_tuya_status_json(dev);
        return Marshal.PtrToStringUTF8((nint)r);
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

    [LibraryImport(Lib, EntryPoint = "tuya_write_double")]
    private static partial int c_tuya_write_double(nint dev, ushort dp, double value);

    /// <summary>add a number with a fraction to the batch</summary>
    public static int tuya_write_double(nint dev, int dp, double value)
    {
        var r = c_tuya_write_double(dev, (ushort)dp, value);
        return r;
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

    [LibraryImport(Lib, EntryPoint = "tuya_set_double")]
    private static partial int c_tuya_set_double(nint dev, ushort dp, double value);

    /// <summary>write one number with a fraction</summary>
    public static int tuya_set_double(nint dev, int dp, double value)
    {
        var r = c_tuya_set_double(dev, (ushort)dp, value);
        return r;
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

    [LibraryImport(Lib, EntryPoint = "tuya_send_raw")]
    private static partial int c_tuya_send_raw(nint dev, byte* buf, int len);

    /// <summary>send bytes as they are</summary>
    public static int tuya_send_raw(nint dev, ReadOnlySpan<byte> buf)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_send_raw(dev, _buf, buf.Length);
            return r;
        }
    }

    [LibraryImport(Lib, EntryPoint = "tuya_recv_raw")]
    private static partial int c_tuya_recv_raw(nint dev, byte* buf, int cap);

    /// <summary>receive what bytes there are</summary>
    public static int tuya_recv_raw(nint dev, Span<byte> buf)
    {
        fixed (byte* _buf = buf)
        {
            var r = c_tuya_recv_raw(dev, _buf, buf.Length);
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
}
