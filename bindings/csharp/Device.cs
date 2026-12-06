// Device.cs -- the C# binding of libseatuya: the idiomatic layer, over
// SeatuyaFFI.  Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
//   using var d = new Device(deviceId, "192.168.1.50", localKey, "3.5");
//   foreach (var (dp, v) in d.Refresh()) Console.WriteLine($"{dp}: {v}");
//   d[1] = true;                                   // one data point
//   d.Write(new Dictionary<int, object?> { [1] = true, [2] = 500 });  // in one frame
//   using var k = Device.FromConfig("sousvide");   // from seatuya.conf
#nullable enable

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;

namespace Seatuya
{
    /// <summary>A call failed: Code is its status, a negative TUYA_ERR_*.</summary>
    public class SeatuyaException : Exception
    {
        public int Code { get; }
        public SeatuyaFFI.Err Err => (SeatuyaFFI.Err)Code;

        public SeatuyaException(int code, string? what = null)
            : base(what == null ? SeatuyaFFI.tuya_errstr(code) : $"{what}: {SeatuyaFFI.tuya_errstr(code)}")
        {
            Code = code;
        }

        internal static int Check(int rc, string what)
        {
            if (rc < 0)
                throw new SeatuyaException(rc, what);
            return rc;
        }
    }

    /// <summary>the string a getter left in an out slot (the library owns it): copied</summary>
    internal static class Str
    {
        internal static string? Get(int rc, nint p) => rc == SeatuyaFFI.TUYA_OK ? Marshal.PtrToStringUTF8(p) : null;
    }

    /// <summary>seatuya.conf (seatuya.conf(5)), or a tinytuya.json.</summary>
    public sealed class Config : IDisposable
    {
        private nint c;

        /// <summary>the file at PATH (null: the usual seatuya.conf)</summary>
        public Config(string? path = null, bool tinytuya = false)
        {
            if (tinytuya)
                SeatuyaFFI.tuya_conf_load_tinytuya(path, out c);
            else
                SeatuyaFFI.tuya_conf_load(path, out c);
            if (c == 0)
                throw new OutOfMemoryException("seatuya: no memory for the configuration");
            int rc = SeatuyaFFI.tuya_conf_error(c, out nint msg);
            if (rc != SeatuyaFFI.TUYA_OK)
            {
                string err = Marshal.PtrToStringUTF8(msg) ?? "";
                Dispose();
                throw new IOException(err.Length > 0 ? err : SeatuyaFFI.tuya_errstr(rc));
            }
        }

        /// <summary>KEY in [TABLE] (null: tinytuya.json's top level), or null</summary>
        public string? Get(string? table, string key)
        {
            ObjectDisposedException.ThrowIf(c == 0, this);
            return SeatuyaFFI.tuya_conf_get(c, table, key, out nint v) == SeatuyaFFI.TUYA_OK ? Marshal.PtrToStringUTF8(v) : null;
        }

        public void Dispose()
        {
            if (c != 0)
                SeatuyaFFI.tuya_conf_free(c);
            c = 0;
        }
    }

    /// <summary>
    /// One device, connected; freed by Dispose (using), or when it is
    /// collected.  A data point's value is a bool, an int, a long or double
    /// (a raw number), or a string (JSON as its text).  The lower layers stay
    /// open: FrameBuild, SendRaw, RecvFrame, FrameDecode, Trace, and Handle
    /// for any call of SeatuyaFFI.
    /// </summary>
    public sealed class Device : IDisposable
    {
        private sealed class Handle_ : SafeHandle
        {
            public Handle_(nint h) : base(IntPtr.Zero, true) { SetHandle(h); }
            public override bool IsInvalid => handle == IntPtr.Zero;
            protected override bool ReleaseHandle()
            {
                SeatuyaFFI.tuya_set_trace(handle, null, 0);
                SeatuyaFFI.tuya_free(handle);
                return true;
            }
        }

        private readonly Handle_ h;

        public Device(string deviceId, string host, string localKey, string version = "3.3",
                      int port = 0, int timeoutMs = -1, bool connect = true)
        {
            SeatuyaException.Check(SeatuyaFFI.tuya_new(out nint raw, ProtocolName(ParseProtocol(version))), "tuya_new");
            h = new Handle_(raw);
            try
            {
                SeatuyaException.Check(SeatuyaFFI.tuya_set_credentials(raw, deviceId, localKey), "credentials");
                if (timeoutMs >= 0)
                    SeatuyaException.Check(SeatuyaFFI.tuya_set_timeout(raw, timeoutMs), "timeout");
                if (connect)
                    SeatuyaException.Check(SeatuyaFFI.tuya_connect(raw, host, port), $"connect {host}");
            }
            catch
            {
                Dispose();
                throw;
            }
        }

        /// <summary>the device [NAME] of seatuya.conf (PATH, or the usual place)</summary>
        public static Device FromConfig(string name, string? path = null)
        {
            string? id, ip, key, ver;
            using (var c = new Config(path))
            {
                id = c.Get(name, "device_id");
                ip = c.Get(name, "ip");
                key = c.Get(name, "local_key");
                ver = c.Get(name, "version");
            }
            if (id == null || ip == null || key == null)
                throw new KeyNotFoundException($"[{name}] lacks device_id, ip or local_key");
            return new Device(id, ip, key, ver ?? "3.3");
        }

        /// <summary>"3.5" as a TUYA_PROTO_* value</summary>
        public static int ParseProtocol(string version)
        {
            SeatuyaException.Check(SeatuyaFFI.tuya_protocol_parse(version, out int p), $"protocol \"{version}\"");
            return p;
        }

        /// <summary>the raw handle, for SeatuyaFFI's calls: the layers stay open</summary>
        public nint Handle
        {
            get
            {
                if (h.IsClosed || h.IsInvalid)
                    throw new SeatuyaException(SeatuyaFFI.TUYA_ERR_STATE, "closed");
                return h.DangerousGetHandle();
            }
        }

        public void Dispose() => h?.Dispose();

        // -- connection
        public void Reconnect() => SeatuyaException.Check(SeatuyaFFI.tuya_reconnect(Handle), "reconnect");
        public void Disconnect() => SeatuyaFFI.tuya_disconnect(Handle);
        public string? DeviceId => Str.Get(SeatuyaFFI.tuya_device_id(Handle, out nint p), p);
        public string? LocalKey => Str.Get(SeatuyaFFI.tuya_local_key(Handle, out nint p), p);
        public string? Host => Str.Get(SeatuyaFFI.tuya_host(Handle, out nint p), p);
        public string? Protocol => ProtocolName(SeatuyaFFI.tuya_protocol(Handle));

        private static string? ProtocolName(int proto) => Str.Get(SeatuyaFFI.tuya_protocol_name(proto, out nint p), p);
        public SeatuyaFFI.SessionState Session => (SeatuyaFFI.SessionState)SeatuyaFFI.tuya_session(Handle);
        public SeatuyaFFI.SocketState Socket => (SeatuyaFFI.SocketState)SeatuyaFFI.tuya_socket(Handle);
        public nint Fd => SeatuyaFFI.tuya_fd(Handle);
        public bool IsConnected => Fd >= 0;
        public bool IsEstablished => Session == SeatuyaFFI.SessionState.Established;

        public int TimeoutMs
        {
            get => SeatuyaFFI.tuya_timeout(Handle);
            set => SeatuyaException.Check(SeatuyaFFI.tuya_set_timeout(Handle, value), "timeout");
        }

        public void SetRetry(int limit, int delayMs)
            => SeatuyaException.Check(SeatuyaFFI.tuya_set_retry(Handle, limit, delayMs), "retry");

        // -- data points

        /// <summary>ask the device for its data points: dp -> value, in its order</summary>
        public Dictionary<int, object?> Refresh()
        {
            SeatuyaException.Check(SeatuyaFFI.tuya_refresh(Handle), "refresh");
            return Dps();
        }

        /// <summary>the data points the last exchange left</summary>
        public Dictionary<int, object?> Dps()
        {
            nint d = Handle;
            var m = new Dictionary<int, object?>();
            int n = SeatuyaFFI.tuya_dp_count(d);
            for (int i = 0; i < n; i++)
                m[SeatuyaFFI.tuya_dp_id_at(d, i)] = ValueAt(d, i);
            return m;
        }

        /// <summary>one data point: get throws KeyNotFoundException when there is none</summary>
        public object? this[int dp]
        {
            get
            {
                int i = SeatuyaFFI.tuya_dp_index(Handle, dp);
                if (i < 0)
                    throw new KeyNotFoundException($"no data point {dp}");
                return ValueAt(Handle, i);
            }
            set => Write(new[] { KeyValuePair.Create(dp, value) });
        }

        /// <summary>write dp -> value in one frame: bool, int, long or double, string</summary>
        public void Write(IEnumerable<KeyValuePair<int, object?>> values)
        {
            nint d = Handle;
            SeatuyaException.Check(SeatuyaFFI.tuya_write_begin(d), "write");
            try
            {
                foreach (var (dp, v) in values)
                {
                    int rc = v switch
                    {
                        bool b => SeatuyaFFI.tuya_write_bool(d, dp, b ? 1 : 0),
                        int or short or byte => SeatuyaFFI.tuya_write_int(d, dp, Convert.ToInt32(v, CultureInfo.InvariantCulture)),
                        long or float or double or decimal => WriteNumber(d, dp, Convert.ToDouble(v, CultureInfo.InvariantCulture)),
                        _ => SeatuyaFFI.tuya_write_str(d, dp, Convert.ToString(v, CultureInfo.InvariantCulture) ?? ""),
                    };
                    SeatuyaException.Check(rc, $"dp {dp}");
                }
            }
            catch
            {
                SeatuyaFFI.tuya_write_abort(d);
                throw;
            }
            SeatuyaException.Check(SeatuyaFFI.tuya_write_commit(d), "write");
        }

        /// <summary>a number as the shortest text that round-trips, a point in every locale</summary>
        private static int WriteNumber(nint d, int dp, double x) =>
            double.IsFinite(x)
                ? SeatuyaFFI.tuya_write_number(d, dp, x.ToString("R", CultureInfo.InvariantCulture))
                : SeatuyaFFI.TUYA_ERR_INVAL;

        public void Write(Dictionary<int, object?> values) => Write((IEnumerable<KeyValuePair<int, object?>>)values);

        public void Ping() => SeatuyaException.Check(SeatuyaFFI.tuya_ping(Handle), "ping");

        /// <summary>the last answer as the device sent it, or null</summary>
        public string? StatusJson => Str.Get(SeatuyaFFI.tuya_status_json(Handle, out nint p), p);

        // -- frames and bytes (the lower layers)

        public byte[] FrameBuild(int cmd, string? payload = null)
        {
            var buf = new byte[SeatuyaFFI.TUYA_MAX_FRAME];
            int n = SeatuyaException.Check(SeatuyaFFI.tuya_frame_build(Handle, cmd, payload, buf), "FrameBuild");
            return buf[..n];
        }

        public void FrameDecode(ReadOnlySpan<byte> frame)
            => SeatuyaException.Check(SeatuyaFFI.tuya_frame_decode(Handle, frame), "FrameDecode");

        public int SendRaw(ReadOnlySpan<byte> data)
            => SeatuyaException.Check(SeatuyaFFI.tuya_send(Handle, data), "SendRaw");

        public byte[] RecvFrame(int minsize = 0)
        {
            var buf = new byte[SeatuyaFFI.TUYA_MAX_FRAME];
            int n = SeatuyaException.Check(SeatuyaFFI.tuya_recv_frame(Handle, buf, minsize), "RecvFrame");
            return buf[..n];
        }

        /// <summary>fn(sent, frame) for every frame sent (true) or received; null stops</summary>
        public void Trace(Action<bool, byte[]>? fn)
            => SeatuyaFFI.tuya_set_trace(Handle, fn == null ? null : (ctx, tx, frame) => fn(tx != 0, frame), 0);

        private static string? DpStr(nint d, int i) => Str.Get(SeatuyaFFI.tuya_dp_str_at(d, i, out nint p), p);

        private static object? ValueAt(nint d, int i)
        {
            int t = SeatuyaFFI.tuya_dp_type_at(d, i);
            if (t == SeatuyaFFI.TUYA_VAL_BOOL)
                return SeatuyaFFI.tuya_dp_int_at(d, i) != 0;
            if (t == SeatuyaFFI.TUYA_VAL_INT)
                return SeatuyaFFI.tuya_dp_int_at(d, i);
            if (t == SeatuyaFFI.TUYA_VAL_NUMBER)
            {
                string s = DpStr(d, i) ?? "0";
                return long.TryParse(s, NumberStyles.Integer, CultureInfo.InvariantCulture, out long l)
                    ? l : double.Parse(s, CultureInfo.InvariantCulture);
            }
            if (t == SeatuyaFFI.TUYA_VAL_STR || t == SeatuyaFFI.TUYA_VAL_JSON)
                return DpStr(d, i);
            return null;
        }
    }
}
