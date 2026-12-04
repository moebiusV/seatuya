// Seatuya.cs -- the C# binding of libseatuya: v1's names, kept.
//
// v1's enums, TuyaDevice and SeatuyaApi, as they were, now over
// SeatuyaFFI (SeatuyaFFI.g.cs, made by tools/genapi from
// api/seatuya.api).  They are deprecated with the C calls under them;
// seatuya(3) says what replaces each, and Device.cs has the 0.2.0 way.
// Under [DllImport], v1's bools were read as 4-byte Win32 BOOLs where
// the library returns one byte; SeatuyaFFI reads one byte.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
// Usage (v1):
//   using var dev = SeatuyaApi.Create(deviceId, "192.168.1.50", localKey, "3.4");
//   Console.WriteLine(SeatuyaApi.TurnOn(dev, 1));
//   Console.WriteLine(SeatuyaApi.Status(dev));
//   SeatuyaApi.TurnOff(dev, 1);

#nullable enable
#pragma warning disable CS0618    // v1 is built over v1's (deprecated) calls

using System;
using System.Runtime.InteropServices;

namespace Seatuya
{
    // --- Enums ---
    public enum TuyaCommand
    {
        CmdUdp                = 0,
        CmdApConfig           = 1,
        CmdActive             = 2,
        CmdBind               = 3,
        CmdRenameGw           = 4,
        CmdRenameDevice       = 5,
        CmdUnbind             = 6,
        CmdControl            = 7,
        CmdStatus             = 8,
        CmdHeartBeat          = 9,
        CmdDpQuery            = 10,
        CmdQueryWifi          = 11,
        CmdTokenBind          = 12,
        CmdControlNew         = 13,
        CmdEnableWifi         = 14,
        CmdDpQueryNew         = 16,
        CmdSceneExecute       = 17,
        CmdUpdateDps          = 18,
        CmdUdpNew             = 19,
        CmdApConfigNew        = 20,
        CmdGetLocalTime       = 28,
        CmdWeatherOpen        = 32,
        CmdWeatherData        = 33,
        CmdStateUploadSyn     = 34,
        CmdStateUploadSynRecv = 35,
        CmdHeartBeatStop      = 37,
        CmdStreamTrans        = 38,
        CmdGetWifiStatus      = 43,
        CmdWifiConnectTest    = 44,
        CmdGetMac             = 45,
        CmdGetIrStatus        = 46,
        CmdIrTxRxTest         = 47,
        CmdLanGwActive        = 240,
        CmdLanSubDevRequest   = 241,
        CmdLanDeleteSubDev    = 242,
        CmdLanReportSubDev    = 243,
        CmdLanScene           = 244,
        CmdLanPubCloudCfg     = 245,
        CmdLanPubAppCfg       = 246,
        CmdLanExportAppCfg    = 247,
        CmdLanPubScenePanel   = 248,
        CmdLanRemoveGw        = 249,
        CmdLanCheckGwUpdate   = 250,
        CmdLanGwUpdate        = 251,
        CmdLanSetGwChannel    = 252,
    }

    public enum TuyaProtocol  { V31, V33, V34, V35 }
    public enum SessionState  { Invalid, Starting, Finalizing, Established }
    public enum SocketState   { NoSuchHost, NoSockAvail, Failed, Disconnected,
                                Connecting, Connected, Ready, Receiving }

    // --- SafeHandle for automatic cleanup ---
    public sealed class TuyaDevice : SafeHandle
    {
        public TuyaDevice() : base(IntPtr.Zero, true) { }
        internal TuyaDevice(nint h) : base(IntPtr.Zero, true) { SetHandle(h); }
        public override bool IsInvalid => handle == IntPtr.Zero;
        protected override bool ReleaseHandle()
        {
            SeatuyaFFI.tuya_destroy(handle);
            return true;
        }
    }

    // --- Public API (v1) ---
    public static class SeatuyaApi
    {
        private static nint H(TuyaDevice dev) => dev.DangerousGetHandle();

        public static string Version => SeatuyaFFI.tuya_version() ?? "";

        // Lifecycle
        public static TuyaDevice? Create(string deviceId, string address,
                                         string localKey, string version)
        {
            nint h = SeatuyaFFI.tuya_create(deviceId, address, localKey, version);
            return h == 0 ? null : new TuyaDevice(h);
        }

        public static TuyaDevice? Alloc(string version)
        {
            nint h = SeatuyaFFI.tuya_alloc(version);
            return h == 0 ? null : new TuyaDevice(h);
        }

        // Credentials
        public static void SetCredentials(TuyaDevice dev, string id, string key)
            => SeatuyaFFI.tuya_set_credentials(H(dev), id, key);
        public static string? GetDeviceId(TuyaDevice dev) => SeatuyaFFI.tuya_get_device_id(H(dev));
        public static string? GetLocalKey(TuyaDevice dev) => SeatuyaFFI.tuya_get_local_key(H(dev));
        public static string? GetIp(TuyaDevice dev) => SeatuyaFFI.tuya_get_ip(H(dev));

        // Connection
        public static bool Connect(TuyaDevice dev, string hostname) => SeatuyaFFI.tuya_connect(H(dev), hostname);
        public static void Disconnect(TuyaDevice dev) => SeatuyaFFI.tuya_disconnect(H(dev));
        public static bool IsConnected(TuyaDevice dev) => SeatuyaFFI.tuya_is_connected(H(dev));
        public static bool Reconnect(TuyaDevice dev) => SeatuyaFFI.tuya_reconnect(H(dev));

        // Retry
        public static void SetRetryLimit(TuyaDevice dev, int limit) => SeatuyaFFI.tuya_set_retry_limit(H(dev), limit);
        public static void SetRetryDelay(TuyaDevice dev, int ms) => SeatuyaFFI.tuya_set_retry_delay(H(dev), ms);
        public static int GetRetryLimit(TuyaDevice dev) => SeatuyaFFI.tuya_get_retry_limit(H(dev));
        public static int GetRetryDelay(TuyaDevice dev) => SeatuyaFFI.tuya_get_retry_delay(H(dev));

        // Session
        public static bool NegotiateSession(TuyaDevice dev, string key) => SeatuyaFFI.tuya_negotiate_session(H(dev), key);

        // State queries
        public static TuyaProtocol GetProtocol(TuyaDevice dev) => (TuyaProtocol)SeatuyaFFI.tuya_get_protocol(H(dev));
        public static SessionState GetSessionState(TuyaDevice dev) => (SessionState)SeatuyaFFI.tuya_get_session_state(H(dev));
        public static SocketState GetSocketState(TuyaDevice dev) => (SocketState)SeatuyaFFI.tuya_get_socket_state(H(dev));
        public static int GetLastError(TuyaDevice dev) => SeatuyaFFI.tuya_get_last_error(H(dev));

        // Async
        public static void SetAsyncMode(TuyaDevice dev, bool flag) => SeatuyaFFI.tuya_set_async_mode(H(dev), flag);

        // High-level round-trip
        public static string? SetValueBool(TuyaDevice dev, int dp, bool value) => SeatuyaFFI.tuya_set_value_bool(H(dev), dp, value);
        public static string? SetValueInt(TuyaDevice dev, int dp, int value) => SeatuyaFFI.tuya_set_value_int(H(dev), dp, value);
        public static string? SetValueString(TuyaDevice dev, int dp, string value) => SeatuyaFFI.tuya_set_value_string(H(dev), dp, value);
        public static string? SetValueFloat(TuyaDevice dev, int dp, double value) => SeatuyaFFI.tuya_set_value_float(H(dev), dp, value);
        public static string? TurnOn(TuyaDevice dev, int switchDp = 1) => SeatuyaFFI.tuya_turn_on(H(dev), switchDp);
        public static string? TurnOff(TuyaDevice dev, int switchDp = 1) => SeatuyaFFI.tuya_turn_off(H(dev), switchDp);
        public static string? Status(TuyaDevice dev) => SeatuyaFFI.tuya_status(H(dev));
        public static string? Heartbeat(TuyaDevice dev) => SeatuyaFFI.tuya_heartbeat(H(dev));

        // device22
        public static void SetDevice22(TuyaDevice dev, string? nullDpsJson) => SeatuyaFFI.tuya_set_device22(H(dev), nullDpsJson);
        public static bool IsDevice22(TuyaDevice dev) => SeatuyaFFI.tuya_is_device22(H(dev));
    }
}
