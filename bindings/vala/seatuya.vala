/* seatuya.vala -- the idiomatic layer of seatuya's Vala binding: the
 * namespace Seatuya, over the generated raw layer seatuya-raw.vapi
 * (Seatuya.Raw).
 *
 *   try {
 *       var d = new Seatuya.Device (device_id, "192.168.1.50", local_key, "3.5");
 *       foreach (var dp in d.refresh ())          // Seatuya.Dp: id and value
 *           print ("%d = %s\n", dp.id, dp.value.to_string ());
 *       d.set_bool (1, true);                     // one data point
 *       d.write ({ new Seatuya.Dp (1, new Seatuya.Value.from_bool (true)),
 *                  new Seatuya.Dp (2, new Seatuya.Value.from_int (500)) });
 *       var k = new Seatuya.Device.from_config ("sousvide");   // seatuya.conf
 *   } catch (Seatuya.Error e) {
 *       print ("%s\n", e.message);
 *   }
 *
 * A failed call throws Seatuya.Error, whose code says why (Error.TIMEOUT,
 * Error.CONNECT, Error.STATE ...); `e is Seatuya.Error.TIMEOUT` tests it.
 * A value is a Seatuya.Value: its kind says which of b, i, f and s
 * holds it (an object or array is ValueKind.JSON, its text in s).  A
 * device is freed by close () or by the last reference to it, and the
 * trace is a delegate.  The raw layer stays open: device.handle for any
 * call of Seatuya.Raw.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */

namespace Seatuya {

	/* the TUYA_ERR_* statuses */
	public errordomain Error {
		INVAL, NOMEM, STATE, RESOLVE, CONNECT, TIMEOUT, IO, PROTOCOL,
		CRYPTO, SESSION, DEVICE, NOSPACE, AGAIN, UNKNOWN
	}

	/* a configuration file that cannot be read */
	public errordomain ConfigError {
		LOAD
	}

	/* the library's version, "0.2.0" */
	public string version () {
		return Raw.version () ?? "";
	}

	/* a TUYA_ERR_* status in words: "timed out" */
	public string errstr (int code) {
		return Raw.errstr (code) ?? "";
	}

	/* RC when it is not negative; else the Error for it */
	/* the three getters of the device handle, "" when absent */
	internal string? dev_str (Raw.DeviceT* h, int which) {
		char* p = null;
		int rc;
		switch (which) {
		case 0: rc = Raw.device_id (h, &p); break;
		case 1: rc = Raw.host (h, &p); break;
		case 2: rc = Raw.status_json (h, &p); break;
		default: rc = Raw.protocol_name (Raw.protocol (h), &p); break;
		}
		return got (rc, p);
	}

	/* the string a library getter put into P: null when absent */
	internal string? got (int rc, char* p) {
		if (rc != Raw.TUYA_OK || p == null)
			return null;
		return (string) p;
	}

	[CCode (cname = "g_ascii_formatd", cheader_filename = "glib.h")]
	extern unowned string g_ascii_formatd (char* buffer, int buf_len, string format, double d);

	/* X as a JSON number that reads back as the same number, a point in every
	 * locale (g_ascii_formatd ignores the locale); null when not finite */
	internal string? json_number (double x) {
		if (x != x || x > double.MAX || x < -double.MAX)
			return null;
		char[] buf = new char[32];
		string t = "";
		for (int digits = 15; digits <= 17; digits++) {
			t = g_ascii_formatd (buf, 32, "%%.%dg".printf (digits), x).dup ();
			if (double.parse (t) == x)
				break;
		}
		return t;
	}

	internal int check (int rc, string? what = null) throws Error {
		if (rc >= 0)
			return rc;
		string text = errstr (rc);
		string msg = what == null ? text : "%s: %s".printf (what, text);
		switch (rc) {
		case Raw.TUYA_ERR_INVAL: throw new Error.INVAL ("%s", msg);
		case Raw.TUYA_ERR_NOMEM: throw new Error.NOMEM ("%s", msg);
		case Raw.TUYA_ERR_STATE: throw new Error.STATE ("%s", msg);
		case Raw.TUYA_ERR_RESOLVE: throw new Error.RESOLVE ("%s", msg);
		case Raw.TUYA_ERR_CONNECT: throw new Error.CONNECT ("%s", msg);
		case Raw.TUYA_ERR_TIMEOUT: throw new Error.TIMEOUT ("%s", msg);
		case Raw.TUYA_ERR_IO: throw new Error.IO ("%s", msg);
		case Raw.TUYA_ERR_PROTOCOL: throw new Error.PROTOCOL ("%s", msg);
		case Raw.TUYA_ERR_CRYPTO: throw new Error.CRYPTO ("%s", msg);
		case Raw.TUYA_ERR_SESSION: throw new Error.SESSION ("%s", msg);
		case Raw.TUYA_ERR_DEVICE: throw new Error.DEVICE ("%s", msg);
		case Raw.TUYA_ERR_NOSPACE: throw new Error.NOSPACE ("%s", msg);
		case Raw.TUYA_ERR_AGAIN: throw new Error.AGAIN ("%s", msg);
		default: throw new Error.UNKNOWN ("%s", msg);
		}
	}

	public enum ValueKind {
		BOOL, INT, FLOAT, STRING, JSON
	}

	/* a data point's value: b, i, f or s, as kind says */
	public class Value {
		public ValueKind kind;
		public bool b = false;
		public int i = 0;
		public double f = 0.0;
		public string s = "";

		public Value.from_bool (bool v) {
			kind = ValueKind.BOOL;
			b = v;
		}

		public Value.from_int (int v) {
			kind = ValueKind.INT;
			i = v;
		}

		public Value.from_double (double v) {
			kind = ValueKind.FLOAT;
			f = v;
		}

		public Value.from_string (string v) {
			kind = ValueKind.STRING;
			s = v;
		}

		public Value.from_json (string v) {
			kind = ValueKind.JSON;
			s = v;
		}

		/* the value as text: true, 450, 2.5, hello */
		public string to_string () {
			switch (kind) {
			case ValueKind.BOOL: return b ? "true" : "false";
			case ValueKind.INT: return i.to_string ();
			case ValueKind.FLOAT: return f.to_string ();
			default: return s;
			}
		}
	}

	/* one data point: its number and its value */
	public class Dp {
		public int id;
		public Value value;

		public Dp (int id, Value value) {
			this.id = id;
			this.value = value;
		}
	}

	/* one device */
	public class Device {
		/* called for every frame sent or received */
		public delegate void TraceFunc (bool sent, uint8[] frame);

		private Raw.DeviceT* h = null;
		private TraceFunc? tracer = null;

		/* a device, connected to host (port 0: the protocol's) in protocol
		 * version, unless connect is false; timeout_ms -1 keeps the library's */
		public Device (string device_id, string host, string local_key,
		               string version = "3.3", int port = 0, int timeout_ms = -1,
		               bool connect = true) throws Error {
			setup (device_id, host, local_key, version, port, timeout_ms, connect);
		}

		/* the device [name] of seatuya.conf at path (null: the usual place) */
		public Device.from_config (string name, string? path = null) throws Error, ConfigError {
			var c = new Config (path);
			string? id = c.get (name, "device_id");
			string? ip = c.get (name, "ip");
			string? key = c.get (name, "local_key");
			string ver = c.get (name, "version") ?? "3.3";
			c.close ();
			if (id == null || ip == null || key == null)
				throw new Error.INVAL ("[%s] lacks device_id, ip or local_key", name);
			setup (id, ip, key, ver, 0, -1, true);
		}

		private void setup (string device_id, string host, string local_key, string version,
		                    int port, int timeout_ms, bool connect) throws Error {
			check (Raw.@new (&h, version), "tuya_new \"%s\"".printf (version));
			try {
				check (Raw.set_credentials (h, device_id, local_key), "credentials");
				if (timeout_ms >= 0)
					check (Raw.set_timeout (h, timeout_ms), "timeout");
				if (connect)
					check (Raw.connect (h, host, port), "connect %s".printf (host));
			} catch (Error e) {
				close ();
				throw e;
			}
		}

		~Device () {
			close ();
		}

		/* frees the device; it may be called more than once */
		public void close () {
			if (h != null) {
				Raw.set_trace (h, null, null);
				Raw.free (h);
				h = null;
			}
			tracer = null;
		}

		public bool closed {
			get { return h == null; }
		}

		/* the raw handle, for Seatuya.Raw's calls: the layers stay open */
		public Raw.DeviceT* handle {
			get { return h; }
		}

		private Raw.DeviceT* live () throws Error {
			if (h == null)
				throw new Error.STATE ("the device is closed");
			return h;
		}

		public void reconnect () throws Error {
			check (Raw.reconnect (live ()), "reconnect");
		}

		public void disconnect () throws Error {
			Raw.disconnect (live ());
		}

		public string device_id {
			owned get { return h == null ? "" : (dev_str (h, 0) ?? ""); }
		}

		public string host {
			owned get { return h == null ? "" : (dev_str (h, 1) ?? ""); }
		}

		/* the protocol's name, "3.5" */
		public string protocol {
			owned get { return h == null ? "" : (dev_str (h, 3) ?? ""); }
		}

		/* the session's state, a Raw.TUYA_SESSION_* value; -1 when closed */
		public int session {
			get { return h == null ? -1 : Raw.session (h); }
		}

		public bool connected {
			get { return h != null && Raw.fd (h) >= 0; }
		}

		public bool established {
			get { return session == Raw.TUYA_SESSION_ESTABLISHED; }
		}

		/* the last answer as the device sent it, or null */
		public string? status_json {
			owned get { return h == null ? null : dev_str (h, 2); }
		}

		private string? dp_str (int i) {
			char* p = null;
			int rc = Raw.dp_str_at (h, i, &p);
			return got (rc, p);
		}

		private Value? value_at (int i) {
			switch (Raw.dp_type_at (h, i)) {
			case Raw.TUYA_VAL_BOOL: return new Value.from_bool (Raw.dp_int_at (h, i) != 0);
			case Raw.TUYA_VAL_INT: return new Value.from_int ((int) Raw.dp_int_at (h, i));
			case Raw.TUYA_VAL_STR: return new Value.from_string (dp_str (i) ?? "");
			case Raw.TUYA_VAL_JSON: return new Value.from_json (dp_str (i) ?? "");
			case Raw.TUYA_VAL_NUMBER:
				string s = dp_str (i) ?? "";
				int n;
				double x;
				if (int.try_parse (s, out n))
					return new Value.from_int (n);
				if (double.try_parse (s, out x))
					return new Value.from_double (x);
				return new Value.from_json (s);
			default:
				return null;
			}
		}

		/* the data points the last exchange left */
		public Dp[] dps () throws Error {
			live ();
			Dp[] r = {};
			int n = Raw.dp_count (h);
			for (int i = 0; i < n; i++) {
				Value? v = value_at (i);
				if (v != null)
					r += new Dp ((int) Raw.dp_id_at (h, i), v);
			}
			return r;
		}

		/* asks the device for its data points */
		public Dp[] refresh () throws Error {
			check (Raw.refresh (live ()), "refresh");
			return dps ();
		}

		/* one data point's value, or null when the device has none */
		public Value? get (int dp) throws Error {
			live ();
			if (dp < 0 || dp > 65535)
				return null;
			int i = Raw.dp_index (h, (uint16) dp);
			return i < 0 ? null : value_at (i);
		}

		/* writes data points in one frame, in the order of their numbers */
		public void write (Dp[] values) throws Error {
			live ();
			Dp[] sorted = values;
			for (int i = 1; i < sorted.length; i++) {
				Dp t = sorted[i];
				int j = i - 1;
				while (j >= 0 && sorted[j].id > t.id) {
					sorted[j + 1] = sorted[j];
					j--;
				}
				sorted[j + 1] = t;
			}
			check (Raw.write_begin (h), "write");
			bool ok = false;
			try {
				foreach (Dp d in sorted) {
					if (d.id < 0 || d.id > 65535)
						throw new Error.INVAL ("dp %d", d.id);
					int rc;
					switch (d.value.kind) {
					case ValueKind.BOOL: rc = Raw.write_bool (h, (uint16) d.id, d.value.b ? 1 : 0); break;
					case ValueKind.INT: rc = Raw.write_int (h, (uint16) d.id, d.value.i); break;
					case ValueKind.FLOAT: rc = Raw.write_number (h, (uint16) d.id, json_number (d.value.f) ?? "nan"); break;
					default: rc = Raw.write_str (h, (uint16) d.id, d.value.s); break;
					}
					check (rc, "dp %d".printf (d.id));
				}
				ok = true;
			} finally {
				if (!ok)
					Raw.write_abort (h);
			}
			check (Raw.write_commit (h), "write");
		}

		public void set_bool (int dp, bool v) throws Error {
			write ({ new Dp (dp, new Value.from_bool (v)) });
		}

		public void set_int (int dp, int v) throws Error {
			write ({ new Dp (dp, new Value.from_int (v)) });
		}

		public void set_double (int dp, double v) throws Error {
			write ({ new Dp (dp, new Value.from_double (v)) });
		}

		public void set_string (int dp, string v) throws Error {
			write ({ new Dp (dp, new Value.from_string (v)) });
		}

		/* sends a heartbeat and waits for its answer */
		public void ping () throws Error {
			check (Raw.ping (live ()), "ping");
		}

		/* frames and bytes (the lower layers) */

		/* an encrypted frame for cmd (a Raw.TUYA_CMD_* value), with payload
		 * (null: the command's own) */
		public uint8[] frame_build (int cmd, string? payload = null) throws Error {
			uint8[] buf = new uint8[Raw.TUYA_MAX_FRAME];
			int n = check (Raw.frame_build (live (), cmd, payload, buf, buf.length), "frame_build");
			buf.resize (n);
			return buf;
		}

		/* decrypts a received frame and keeps its data points */
		public void frame_decode (uint8[] frame) throws Error {
			check (Raw.frame_decode (live (), frame, frame.length), "frame_decode");
		}

		/* sends bytes as they are; how many were sent */
		public int send_raw (uint8[] bytes) throws Error {
			return check (Raw.send (live (), bytes, bytes.length), "send_raw");
		}

		/* receives one whole frame, of min_size bytes at least */
		public uint8[] recv_frame (int min_size = 0) throws Error {
			uint8[] buf = new uint8[Raw.TUYA_MAX_FRAME];
			int n = check (Raw.recv_frame (live (), buf, buf.length, min_size), "recv_frame");
			buf.resize (n);
			return buf;
		}

		private static void trampoline (void* ctx, int tx, uint8* buf, int len) {
			unowned Device d = (Device) ctx;
			if (d.tracer == null)
				return;
			uint8[] f = new uint8[len > 0 ? len : 0];
			if (len > 0 && buf != null)
				Memory.copy (f, buf, len);
			d.tracer (tx != 0, f);
		}

		/* calls f (sent, frame) for every frame sent or received; null stops it */
		public void trace (owned TraceFunc? f) throws Error {
			live ();
			bool on = f != null;
			tracer = (owned) f;
			if (on)
				Raw.set_trace (h, trampoline, (void*) this);
			else
				Raw.set_trace (h, null, null);
		}
	}

	/* seatuya.conf (seatuya.conf(5)), or a tinytuya.json */
	public class Config {
		private Raw.ConfT* c = null;

		/* the file at path (null: the usual place); throws when it cannot be read */
		public Config (string? path = null, bool tinytuya = false) throws ConfigError {
			Raw.ConfT* cp = null;
			if (tinytuya)
				Raw.conf_load_tinytuya (path, &cp);
			else
				Raw.conf_load (path, &cp);
			c = cp;
			if (c == null)
				throw new ConfigError.LOAD ("out of memory");
			char* ep = null;
			Raw.conf_error (c, &ep);
			string? e = got (Raw.TUYA_OK, ep);
			if (e != null && e != "") {
				string msg = e;
				close ();
				throw new ConfigError.LOAD ("%s", msg);
			}
		}

		~Config () {
			close ();
		}

		/* key in [table] (null: tinytuya.json's top level), or null */
		public string? get (string? table, string key) {
			if (c == null)
				return null;
			char* p = null;
			int rc = Raw.conf_get (c, table, key, &p);
			return got (rc, p);
		}

		/* frees it; it may be called more than once */
		public void close () {
			if (c != null)
				Raw.conf_free (c);
			c = null;
		}
	}
}
