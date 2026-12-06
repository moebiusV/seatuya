/**
 * package.d -- the idiomatic layer of seatuya's D binding, the module
 * seatuya, over the generated raw layer seatuya.ffi:
 *
 * ---
 * import seatuya;
 * auto d = Device.open(deviceId, "192.168.1.50", localKey, "3.5");
 * auto dps = d.refresh();                  // Value[int]: 1: true, 2: 450 ...
 * d.set(1, true);                          // one data point
 * d.write([1: Value(true), 2: Value(500)]);   // several, in one frame
 * auto k = Device.fromConfig("sousvide");  // from seatuya.conf
 * ---
 *
 * A Device and a Config cannot be copied (move them) and free themselves
 * at the end of their scope, or on close.  A value is a SumType of bool,
 * int, double, string and Json (an object or array, as its text).  A
 * failed call throws SeatuyaException, whose code is the TUYA_ERR_*
 * status.  The lower layers stay open: frameBuild, sendRaw, recvFrame,
 * frameDecode and trace on the same device, and handle for any call of
 * seatuya.ffi.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
module seatuya;

import std.algorithm : sort;
import std.conv : to;
import std.string : fromStringz, toStringz;
import std.sumtype : SumType, match;
import std.typecons : Nullable, nullable;

import seatuya.ffi;

/// an object or array, as its text
struct Json
{
	string text;
}

/// a data point's value
alias Value = SumType!(bool, int, double, string, Json);

/// a value as text: true, 450, 2.5, hello
string text(Value v)
{
	return v.match!(
		(bool b) => b ? "true" : "false",
		(int i) => i.to!string,
		(double x) => x.to!string,
		(string s) => s,
		(Json j) => j.text);
}

/// a failed call: code is the TUYA_ERR_* status
class SeatuyaException : Exception
{
	int code;

	this(int code, string what, string file = __FILE__, size_t line = __LINE__)
	{
		this.code = code;
		super(what ~ ": " ~ tuya_errstr(code).fromStringz.idup, file, line);
	}
}

/// RC when it is not negative; else SeatuyaException
int check(int rc, lazy string what)
{
	if (rc < 0)
		throw new SeatuyaException(rc, what);
	return rc;
}

/// the library's version, "0.2.0"
string seatuyaVersion()
{
	return tuya_version().fromStringz.idup;
}

/// "3.5" as a TUYA_PROTO_* value
int parseProtocol(string ver)
{
	int p;
	check(tuya_protocol_parse(ver.toStringz, &p), "protocol \"" ~ ver ~ "\"");
	return p;
}

// a string for C: null for null or ""
private const(char)* cstr(string s)
{
	return s.length ? s.toStringz : null;
}

// a string from C: "" for NULL
private string dstr(const(char)* p)
{
	return p ? p.fromStringz.idup : "";
}

// the string a getter hands out through its out slot, "" when absent
private string got(scope int delegate(const(char)** out_) f)
{
	const(char)* p = null;
	f(&p);
	return dstr(p);
}

// a finite double as JSON number text: the shortest of %.15g to %.17g
// that reads back the same (std.format is independent of the locale)
private string numberText(double x)
{
	import std.format : format;
	import std.math : isFinite;
	if (!isFinite(x))
		throw new SeatuyaException(TUYA_ERR_INVAL, "number");
	string t;
	foreach (prec; [15, 16, 17])
	{
		t = format("%.*g", prec, x);
		if (t.to!double == x)
			break;
	}
	return t;
}

private final class TraceBox
{
	void delegate(bool sent, const(ubyte)[] frame) dg;
}

private extern (C) void trampoline(void* ctx, int tx, const(ubyte)* buf, int len)
{
	auto box = cast(TraceBox) ctx;
	try
		box.dg(tx != 0, buf && len > 0 ? buf[0 .. len].idup : []);
	catch (Exception)
	{
		// an error in the trace goes no further
	}
}

/// one device
struct Device
{
	private tuya_device_t* h;
	private TraceBox tr;

	@disable this(this);

	~this()
	{
		close();
	}

	/// a device, connected to HOST (port 0: the protocol's) in protocol
	/// VER, unless connect is false; timeoutMs -1: the default
	static Device open(string deviceId, string host, string localKey, string ver = "3.3",
		int port = 0, int timeoutMs = -1, bool connect = true)
	{
		Device d;
		check(tuya_new(&d.h, ver.toStringz), "tuya_new \"" ~ ver ~ "\"");
		check(tuya_set_credentials(d.h, cstr(deviceId), cstr(localKey)), "credentials");
		if (timeoutMs >= 0)
			check(tuya_set_timeout(d.h, timeoutMs), "timeout");
		if (connect)
			check(tuya_connect(d.h, host.toStringz, port), "connect " ~ host);
		return d;
	}

	/// the device [NAME] of seatuya.conf at PATH (null: the usual place)
	static Device fromConfig(string name, string path = null)
	{
		auto c = Config.load(path);
		auto id = c.get(name, "device_id"), ip = c.get(name, "ip");
		auto key = c.get(name, "local_key"), ver = c.get(name, "version", "3.3");
		c.close();
		if (!id.length || !ip.length || !key.length)
			throw new SeatuyaException(TUYA_ERR_INVAL, "[" ~ name ~ "] lacks device_id, ip or local_key");
		return open(id, ip, key, ver);
	}

	/// frees the device; it may be called more than once
	void close() nothrow @nogc
	{
		if (h)
		{
			tuya_set_trace(h, null, null);
			tuya_free(h);
			h = null;
		}
		tr = null;
	}

	/// the raw handle, for seatuya.ffi's calls: the layers stay open
	tuya_device_t* handle()
	{
		if (!h)
			throw new SeatuyaException(TUYA_ERR_STATE, "the device is closed");
		return h;
	}

	bool isOpen() const nothrow @nogc
	{
		return h !is null;
	}

	void reconnect()
	{
		check(tuya_reconnect(handle), "reconnect");
	}

	void disconnect()
	{
		tuya_disconnect(handle);
	}

	string deviceId()
	{
		return got((o) => tuya_device_id(handle, o));
	}

	string host()
	{
		return got((o) => tuya_host(handle, o));
	}

	/// the protocol's name, "3.5"
	string protocol()
	{
		return got((o) => tuya_protocol_name(tuya_protocol(handle), o));
	}

	/// the session's state, a TUYA_SESSION_* value
	int session()
	{
		return tuya_session(handle);
	}

	bool isConnected()
	{
		return tuya_fd(handle) >= 0;
	}

	bool isEstablished()
	{
		return session == TUYA_SESSION_ESTABLISHED;
	}

	private static Nullable!Value valueAt(tuya_device_t* h, int i)
	{
		const t = tuya_dp_type_at(h, i);
		string s() { return got((o) => tuya_dp_str_at(h, i, o)); }
		if (t == TUYA_VAL_BOOL)
			return Value(tuya_dp_int_at(h, i) != 0).nullable;
		if (t == TUYA_VAL_INT)
			return Value(tuya_dp_int_at(h, i)).nullable;
		if (t == TUYA_VAL_NUMBER)
		{
			try
				return Value(s().to!double).nullable;
			catch (Exception)
				return Value(Json(s())).nullable;
		}
		if (t == TUYA_VAL_STR)
			return Value(s()).nullable;
		if (t == TUYA_VAL_JSON)
			return Value(Json(s())).nullable;
		return Nullable!Value.init;
	}

	/// the data points the last exchange left
	Value[int] dps()
	{
		auto d = handle;
		Value[int] m;
		foreach (i; 0 .. tuya_dp_count(d))
		{
			auto v = valueAt(d, i);
			if (!v.isNull)
				m[tuya_dp_id_at(d, i)] = v.get;
		}
		return m;
	}

	/// asks the device for its data points
	Value[int] refresh()
	{
		check(tuya_refresh(handle), "refresh");
		return dps();
	}

	/// one data point's value, if the device has it
	Nullable!Value get(int dp)
	{
		auto d = handle;
		const i = tuya_dp_index(d, cast(ushort) dp);
		return i < 0 ? Nullable!Value.init : valueAt(d, i);
	}

	/// writes one data point: a bool, an int, a double, a string or Json
	void set(T)(int dp, T value)
	{
		write([dp: Value(value)]);
	}

	/// writes data points in one frame, in the order of their numbers
	void write(Value[int] values)
	{
		auto d = handle;
		check(tuya_write_begin(d), "write");
		scope (failure)
			tuya_write_abort(d);
		foreach (dp; values.keys.sort)
		{
			const p = cast(ushort) dp;
			const rc = values[dp].match!(
				(bool b) => tuya_write_bool(d, p, b ? 1 : 0),
				(int i) => tuya_write_int(d, p, i),
				(double x) => tuya_write_number(d, p, numberText(x).toStringz),
				(string s) => tuya_write_str(d, p, s.toStringz),
				(Json j) => tuya_write_str(d, p, j.text.toStringz));
			check(rc, "dp " ~ dp.to!string);
		}
		check(tuya_write_commit(d), "write");
	}

	/// sends a heartbeat and waits for its answer
	void ping()
	{
		check(tuya_ping(handle), "ping");
	}

	/// the last answer as the device sent it, or ""
	string statusJson()
	{
		return got((o) => tuya_status_json(handle, o));
	}

	// frames and bytes (the lower layers)

	/// an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD
	/// (null: the command's own)
	ubyte[] frameBuild(int cmd, string payload = null)
	{
		auto buf = new ubyte[TUYA_MAX_FRAME];
		const n = check(tuya_frame_build(handle, cmd, cstr(payload), buf.ptr, cast(int) buf.length),
			"frame_build");
		return buf[0 .. n];
	}

	/// decrypts a received frame and keeps its data points
	void frameDecode(const(ubyte)[] frame)
	{
		check(tuya_frame_decode(handle, frame.ptr, cast(int) frame.length), "frame_decode");
	}

	/// sends bytes as they are; how many were sent
	int sendRaw(const(ubyte)[] bytes)
	{
		return check(tuya_send(handle, bytes.ptr, cast(int) bytes.length), "send_raw");
	}

	/// receives one whole frame, of MINSIZE bytes at least
	ubyte[] recvFrame(int minsize = 0)
	{
		auto buf = new ubyte[TUYA_MAX_FRAME];
		const n = check(tuya_recv_frame(handle, buf.ptr, cast(int) buf.length, minsize), "recv_frame");
		return buf[0 .. n];
	}

	/// DG(sent, frame) for every frame sent or received; null stops it.
	/// An exception it throws goes no further.
	void trace(void delegate(bool sent, const(ubyte)[] frame) dg)
	{
		auto d = handle;
		tuya_set_trace(d, null, null);
		tr = null;
		if (dg)
		{
			tr = new TraceBox;
			tr.dg = dg;
			tuya_set_trace(d, &trampoline, cast(void*) tr);
		}
	}
}

/// seatuya.conf (seatuya.conf(5)), or a tinytuya.json
struct Config
{
	private tuya_conf_t* c;

	@disable this(this);

	~this()
	{
		close();
	}

	/// the file at PATH (null: the usual place); throws when it cannot
	/// be read
	static Config load(string path = null, bool tinytuya = false)
	{
		Config k;
		if (tinytuya)
			tuya_conf_load_tinytuya(cstr(path), &k.c);
		else
			tuya_conf_load(cstr(path), &k.c);
		if (!k.c)
			throw new SeatuyaException(TUYA_ERR_NOMEM, "the configuration");
		const(char)* e = null;
		if (tuya_conf_error(k.c, &e) != TUYA_OK)
		{
			auto msg = dstr(e);
			k.close();
			throw new SeatuyaException(TUYA_ERR_INVAL, msg);
		}
		return k;
	}

	/// KEY in [TABLE] (null: tinytuya.json's top level), or DEF
	string get(string table, string key, string def = "")
	{
		if (!c)
			return def;
		const(char)* v = null;
		return tuya_conf_get(c, cstr(table), key.toStringz, &v) == TUYA_OK ? dstr(v) : def;
	}

	/// frees it; it may be called more than once
	void close() nothrow @nogc
	{
		if (c)
			tuya_conf_free(c);
		c = null;
	}
}
