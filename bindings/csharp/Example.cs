// Example.cs -- the C# binding, read-only: connect, read the data points,
// close.  Set TUYA_DEVICE_ID, TUYA_LOCAL_KEY, TUYA_IP and TUYA_VERSION, or
// TUYA_CONF_NAME for a device in seatuya.conf.  dotnet run runs it.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#nullable enable

using System;

namespace Seatuya
{
    public static class Example
    {
        public static int Main()
        {
            string Env(string k, string d) => Environment.GetEnvironmentVariable(k) ?? d;

            Console.WriteLine($"seatuya {SeatuyaFFI.tuya_version()}");
            string? name = Environment.GetEnvironmentVariable("TUYA_CONF_NAME");
            using Device d = name != null
                ? Device.FromConfig(name)
                : new Device(Env("TUYA_DEVICE_ID", "0123456789abcdef01234567"),
                             Env("TUYA_IP", "192.168.1.50"),
                             Env("TUYA_LOCAL_KEY", "0123456789abcdef"),
                             Env("TUYA_VERSION", "3.4"));
            Console.WriteLine($"protocol {d.Protocol}, established {d.IsEstablished}");
            foreach (var (dp, value) in d.Refresh())
                Console.WriteLine($"  dp {dp}: {value}");
            return 0;
        }
    }
}
