/**
 * example.d -- the D binding, read-only: the device [sousvide] of
 * seatuya.conf, its data points, and nothing written.
 *
 *   ldc2 -I/path/to/bindings/d example.d /path/to/bindings/d/seatuya/*.d -L-lseatuya
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
module example;

import std.algorithm : sort;
import std.stdio : stderr, writeln;

import seatuya;

int main()
{
	writeln("seatuya ", seatuyaVersion());
	try
	{
		auto d = Device.fromConfig("sousvide");
		writeln("device ", d.deviceId, " at ", d.host, ", protocol ", d.protocol);
		auto dps = d.refresh();
		foreach (dp; dps.keys.sort)
			writeln("dp ", dp, " = ", text(dps[dp]));
	}
	catch (SeatuyaException e)
	{
		stderr.writeln("example: ", e.msg);
		return 1;
	}
	return 0;
}
