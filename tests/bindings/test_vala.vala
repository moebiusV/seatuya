/* test_vala.vala -- the Vala binding (bindings/vala) against
 * tests/fakedev: the scenario every binding's test follows.  Compiled by
 * tests/bindings.sh with the binding (warnings are errors) and run with
 * FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
 * licence: see COPYING. */

const string KEY = "0123456789abcdef";
const string DEV = "bfa1b2c3d4e5f60718293a";

int failed = 0;
string tmp;
string seen;

void check_eq (string name, string got, string want) {
	if (got == want) {
		print ("PASS: %s\n", name);
	} else {
		print ("FAIL: %s: got [%s], want [%s]\n", name, got, want);
		failed++;
	}
}

string yes_no (bool b) {
	return b ? "yes" : "no";
}

/* data points as "1=false 2=-5 3=hello 4=2.5" */
string show (Seatuya.Dp[] d) {
	var sb = new StringBuilder ();
	var l = new GLib.List<Seatuya.Dp> ();
	foreach (var x in d)
		l.append (x);
	l.sort ((a, b) => a.id - b.id);
	foreach (var x in l) {
		if (sb.len > 0)
			sb.append_c (' ');
		sb.append ("%d=%s".printf (x.id, x.value.to_string ()));
	}
	return sb.str;
}

/* a fakedev, started and ready */
Subprocess fake (string v, string log) throws GLib.Error {
	string[] argv = { Environment.get_variable ("FAKEDEV"), "-v", v, "-k", KEY, "-i", DEV,
	                  "-l", log, "-t", "60", "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}" };
	var p = new Subprocess.newv (argv, SubprocessFlags.STDOUT_PIPE);
	new DataInputStream (p.get_stdout_pipe ()).read_line ();   /* "ready" */
	return p;
}

void stop (Subprocess p) throws GLib.Error {
	p.send_signal (Posix.Signal.TERM);
	p.wait ();
}

/* the device's CONTROL lines, joined by | */
string controls (string log) throws GLib.Error {
	string text;
	FileUtils.get_contents (log, out text);
	var sb = new StringBuilder ();
	foreach (string line in text.split ("\n")) {
		int k = line.index_of (" CONTROL ");
		if (k >= 0) {
			if (sb.len > 0)
				sb.append_c ('|');
			sb.append (line.substring (k + 1).strip ());
		}
	}
	return sb.str;
}

/* opening DEV in v: how it failed */
string open_reason (string v) {
	try {
		var d = new Seatuya.Device (DEV, "127.0.0.1", KEY, v, 0, 500);
		d.close ();
		return "opened";
	} catch (Seatuya.Error e) {
		if (e is Seatuya.Error.INVAL)
			return "inval";
		if (e is Seatuya.Error.CONNECT)
			return "connect";
		return "other";
	}
}

void run_protocol (string v) throws GLib.Error {
	string log = "%s/fake-vala-%s.log".printf (tmp, v);
	check_eq (v + " refused", open_reason (v), "connect");
	var f = fake (v, log);
	var d = new Seatuya.Device (DEV, "127.0.0.1", KEY, v);
	check_eq (v + " established", yes_no (d.established), "yes");
	check_eq (v + " device_id", d.device_id, DEV);
	check_eq (v + " protocol", d.protocol, v);
	check_eq (v + " refresh", show (d.refresh ()), "1=false 2=-5 3=hello 4=2.5");
	check_eq (v + " get 3", d.get (3).to_string (), "hello");
	check_eq (v + " absent", yes_no (d.get (99) != null), "no");
	d.set_bool (1, true);
	d.write ({ new Seatuya.Dp (3, new Seatuya.Value.from_string ("world")),
	           new Seatuya.Dp (2, new Seatuya.Value.from_int (450)) });
	check_eq (v + " after the writes", show (d.refresh ()), "1=true 2=450 3=world 4=2.5");
	seen = "";
	d.trace ((sent, frame) => {
		if (seen != "")
			seen += ",";
		seen += (sent ? "out" : "in") + (frame.length > 20 ? " frame" : "");
	});
	d.ping ();
	d.trace (null);
	check_eq (v + " trace: the heartbeat out, its answer in", seen, "out frame,in frame");
	d.send_raw (d.frame_build (Seatuya.Raw.TUYA_CMD_DP_QUERY));
	d.frame_decode (d.recv_frame (30));
	check_eq (v + " frames by hand", d.get (3).to_string (), "world");
	check_eq (v + " status_json", yes_no (d.status_json.contains ("\"world\"")), "yes");
	d.set_bool (1, false);
	d.set_int (2, 7);
	d.close ();
	d.close ();
	string closed = "none";
	try {
		d.ping ();
	} catch (Seatuya.Error e) {
		if (e is Seatuya.Error.STATE)
			closed = "state";
	}
	check_eq (v + " closed", closed, "state");
	stop (f);
	check_eq (v + " the device received", controls (log),
	          "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7");
}

void run_handshake () throws GLib.Error {
	var f = fake ("3.5", tmp + "/fake-vala-hs.log");
	Seatuya.Raw.DeviceT* h = null;
	check_eq ("hs new", Seatuya.Raw.@new (&h, "3.5").to_string (), "0");
	uint8[] buf = new uint8[4096];
	check_eq ("hs credentials", Seatuya.Raw.set_credentials (h, DEV, KEY).to_string (), "0");
	check_eq ("hs connect_tcp", Seatuya.Raw.connect_tcp (h, "127.0.0.1", 0).to_string (), "0");
	check_eq ("hs session_begin", Seatuya.Raw.session_begin (h).to_string (), "0");
	int n = Seatuya.Raw.recv_frame (h, buf, buf.length, 0);
	check_eq ("hs answer", yes_no (n > 0), "yes");
	check_eq ("hs session_end", Seatuya.Raw.session_end (h, buf, int.max (n, 0)).to_string (), "0");
	check_eq ("hs established", Seatuya.Raw.session (h).to_string (),
	          Seatuya.Raw.TUYA_SESSION_ESTABLISHED.to_string ());
	Seatuya.Raw.free (h);
	stop (f);
}

void run_conf () throws GLib.Error {
	string conf = tmp + "/seatuya-vala.conf";
	FileUtils.set_contents (conf, "[kitchen]\ndevice_id = \"%s\"\nlocal_key = \"%s\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n".printf (DEV, KEY));
	var f = fake ("3.3", tmp + "/fake-vala-conf.log");
	var d = new Seatuya.Device.from_config ("kitchen", conf);
	check_eq ("conf: from_config", d.refresh ()[2].value.to_string (), "hello");
	d.close ();
	stop (f);
	var c = new Seatuya.Config (conf);
	check_eq ("conf: get", c.get ("kitchen", "version") ?? "(null)", "3.3");
	check_eq ("conf: absent key", yes_no (c.get ("kitchen", "nothing") != null), "no");
	c.close ();
	c.close ();
	check_eq ("conf: closed", yes_no (c.get ("kitchen", "version") != null), "no");
	string r = "loaded";
	try {
		new Seatuya.Config (tmp + "/absent.conf");
	} catch (Seatuya.ConfigError e) {
		r = "raised";
	}
	check_eq ("conf: absent file", r, "raised");
}

int main () {
	tmp = Environment.get_variable ("TMPDIR_BIND") ?? ".";
	try {
		check_eq ("version", Seatuya.version (), "0.2.0");
		check_eq ("enum", "%d%d".printf (Seatuya.Raw.TUYA_ERR_TIMEOUT, Seatuya.Raw.TUYA_PROTO_V35), "-63");
		check_eq ("errstr", Seatuya.errstr (Seatuya.Raw.TUYA_ERR_TIMEOUT), "timed out");
		check_eq ("a bad version", open_reason ("9.9"), "inval");
		run_protocol ("3.3");
		run_protocol ("3.5");
		run_handshake ();
		run_conf ();
	} catch (GLib.Error e) {
		print ("FAIL: uncaught: %s\n", e.message);
		failed++;
	}
	print ("%d failed\n", failed);
	return failed == 0 ? 0 : 1;
}
