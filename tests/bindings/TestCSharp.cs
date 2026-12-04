// TestCSharp.cs -- the C# binding (bindings/csharp) against tests/fakedev:
// the scenario every binding's test follows.  Built with the binding by
// tests/bindings.sh (warnings are errors) and run with SEATUYA_LIB,
// FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.
#nullable enable

using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using Seatuya;

public static class TestCSharp
{
    const string KEY = "0123456789abcdef";
    const string DEV = "bfa1b2c3d4e5f60718293a";
    static readonly string TMP = Environment.GetEnvironmentVariable("TMPDIR_BIND") ?? ".";
    static int failed;

    static string Show(object? o) => o switch
    {
        null => "null",
        string s => $"\"{s}\"",
        System.Collections.IDictionary d => "{" + string.Join(", ", d.Keys.Cast<object>().Select(k => $"{k}: {Show(d[k])}")) + "}",
        System.Collections.IEnumerable e => "[" + string.Join(", ", e.Cast<object?>().Select(Show)) + "]",
        _ => o.ToString() ?? "",
    };

    static void Check(string name, object? got, object? want)
    {
        if (Show(got) == Show(want))
            Console.WriteLine($"PASS: {name}");
        else
        {
            Console.WriteLine($"FAIL: {name}: got {Show(got)}, want {Show(want)}");
            failed++;
        }
    }

    static Process Fake(string version, string log)
    {
        var psi = new ProcessStartInfo(Environment.GetEnvironmentVariable("FAKEDEV")!)
        {
            RedirectStandardOutput = true,
        };
        foreach (var a in new[] { "-v", version, "-k", KEY, "-i", DEV, "-l", log, "-t", "60",
                                  "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}" })
            psi.ArgumentList.Add(a);
        var p = Process.Start(psi)!;
        p.StandardOutput.ReadLine();    // "ready"
        return p;
    }

    static void Stop(Process p)
    {
        p.Kill();
        p.WaitForExit();
    }

    static List<string> Controls(string log) =>
        File.ReadAllLines(log).Where(l => l.Contains(" CONTROL ")).Select(l => l[(l.IndexOf(' ') + 1)..].Trim()).ToList();

    static int? Code(Action a)
    {
        try
        {
            a();
            return null;
        }
        catch (SeatuyaException e)
        {
            return e.Code;
        }
    }

    // every string the library gives the caller to free is freed once: this
    // build defines no tuya_free_string of its own, so the count is of the
    // calls that return one, each read and freed by SeatuyaFFI.Take

    public static int Main()
    {
        Check("version", SeatuyaFFI.tuya_version(), "0.2.0");
        Check("enum", new[] { (int)SeatuyaFFI.Err.ErrTimeout, (int)SeatuyaFFI.Protocol.V35 }, new[] { -6, 3 });
        Check("a bad version throws", Code(() => new Device(DEV, "127.0.0.1", KEY, "9.9")), SeatuyaFFI.TUYA_ERR_INVAL);

        foreach (var v in new[] { "3.3", "3.5" })
        {
            string log = Path.Combine(TMP, $"fake-cs-{v}.log");
            Check($"{v} refused", Code(() => new Device(DEV, "127.0.0.1", KEY, v)), SeatuyaFFI.TUYA_ERR_CONNECT);

            var f = Fake(v, log);
            using (var d = new Device(DEV, "127.0.0.1", KEY, v))
            {
                Check($"{v} established", d.IsEstablished, true);
                Check($"{v} DeviceId", d.DeviceId, DEV);
                Check($"{v} refresh", d.Refresh(), new Dictionary<int, object?> { [1] = false, [2] = -5, [3] = "hello", [4] = 2.5 });
                Check($"{v} d[3]", d[3], "hello");
                d[1] = true;
                d.Write(new Dictionary<int, object?> { [2] = 450, [3] = "world" });
                Check($"{v} after the writes", d.Refresh(), new Dictionary<int, object?> { [1] = true, [2] = 450, [3] = "world", [4] = 2.5 });
                var seen = new List<string>();
                d.Trace((sent, frame) => seen.Add($"{sent}/{frame.Length > 20}"));
                d.Ping();
                d.Trace(null);
                Check($"{v} trace: the heartbeat out, its answer in", seen, new[] { "True/True", "False/True" });
                d.SendRaw(d.FrameBuild(SeatuyaFFI.TUYA_CMD_DP_QUERY));
                d.FrameDecode(d.RecvFrame(30));
                Check($"{v} frames by hand", d[3], "world");
            }

            // v1's SeatuyaApi, on the same fake
#pragma warning disable CS0618
            using (var dev = SeatuyaApi.Create(DEV, "127.0.0.1", KEY, v)!)
            {
                Check($"{v} v1 IsConnected", SeatuyaApi.IsConnected(dev), true);
                Check($"{v} v1 IsDevice22", SeatuyaApi.IsDevice22(dev), false);
                Check($"{v} v1 status", SeatuyaApi.Status(dev)?.Contains("\"world\""), true);
                SeatuyaApi.TurnOff(dev, 1);
                SeatuyaApi.SetValueInt(dev, 2, 7);
                Check($"{v} v1 protocol", SeatuyaApi.GetProtocol(dev), v == "3.3" ? TuyaProtocol.V33 : TuyaProtocol.V35);
            }
#pragma warning restore CS0618
            Stop(f);
            Check($"{v} the device received", Controls(log),
                  new[] { "CONTROL 1=true", "CONTROL 2=450 3=\"world\"", "CONTROL 1=false", "CONTROL 2=7" });
        }

        // the handshake a step at a time, through the raw layer
        {
            var f = Fake("3.5", Path.Combine(TMP, "fake-cs-hs.log"));
            Check("hs new", SeatuyaFFI.tuya_new(out nint h, SeatuyaFFI.TUYA_PROTO_V35), 0);
            SeatuyaFFI.tuya_set_credentials(h, DEV, KEY);
            Check("hs connect_tcp", SeatuyaFFI.tuya_connect_tcp(h, "127.0.0.1", 0), 0);
            Check("hs session_begin", SeatuyaFFI.tuya_session_begin(h), 0);
            var buf = new byte[4096];
            int n = SeatuyaFFI.tuya_recv_frame(h, buf, 0);
            Check("hs answer", n > 0, true);
            Check("hs session_end", SeatuyaFFI.tuya_session_end(h, buf.AsSpan(0, Math.Max(n, 0))), 0);
            Check("hs established", SeatuyaFFI.tuya_session(h), SeatuyaFFI.TUYA_SESSION_ESTABLISHED);
            SeatuyaFFI.tuya_free(h);
            Stop(f);
        }

        // seatuya.conf
        {
            string conf = Path.Combine(TMP, "seatuya-cs.conf");
            File.WriteAllText(conf, $"[kitchen]\ndevice_id = \"{DEV}\"\nlocal_key = \"{KEY}\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n");
            var f = Fake("3.3", Path.Combine(TMP, "fake-cs-conf.log"));
            using (var d = Device.FromConfig("kitchen", conf))
                Check("conf: FromConfig", d.Refresh()[3], "hello");
            Stop(f);
            bool threw = false;
            try
            {
                using var c = new Config(Path.Combine(TMP, "absent.conf"));
            }
            catch (IOException)
            {
                threw = true;
            }
            Check("conf: absent", threw, true);
        }

        Console.WriteLine($"{failed} failed");
        return failed == 0 ? 0 : 1;
    }
}
