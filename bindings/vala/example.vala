/* example.vala -- the Vala binding, read-only: the device [sousvide] of
 * seatuya.conf, its data points, and nothing written.
 *
 *   valac --pkg seatuya-raw --vapidir=. seatuya.vala example.vala \
 *         -X -lseatuya -X -L/usr/local/lib -X -Wl,-rpath,/usr/local/lib
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */

int main () {
	print ("seatuya %s\n", Seatuya.version ());
	try {
		var d = new Seatuya.Device.from_config ("sousvide");
		print ("device %s at %s, protocol %s\n", d.device_id, d.host, d.protocol);
		foreach (var dp in d.refresh ())
			print ("dp %d = %s\n", dp.id, dp.value.to_string ());
		d.close ();
	} catch (Seatuya.Error e) {
		printerr ("example: %s\n", e.message);
		return 1;
	} catch (Seatuya.ConfigError e) {
		printerr ("example: %s\n", e.message);
		return 1;
	}
	return 0;
}
