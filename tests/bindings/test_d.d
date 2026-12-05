/**
 * test_d.d -- the D binding (bindings/d) against tests/fakedev: the
 * scenario every binding's test follows.  Built with the binding by
 * tests/bindings.sh (warnings are errors) and run with FAKEDEV and
 * TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC licence: see
 * COPYING.
 */
module test_d;

import core.stdc.stdlib : exit;
import std.algorithm : canFind, filter, map, sort;
import std.array : array, join;
import std.conv : to;
import std.file : readText, write;
import std.process : environment, kill, Pid, pipe, spawnProcess, wait;
import std.stdio : File, stdin, stderr, writeln;
import std.string : indexOf, splitLines, strip;

import seatuya;
import seatuya.ffi;

enum KEY = "0123456789abcdef";
enum DEV = "bfa1b2c3d4e5f60718293a";
string tmp;
int failed;

void check(T)(string name, T got, T want)
{
	if (got == want)
		writeln("PASS: ", name);
	else
	{
		writeln("FAIL: ", name, ": got [", got, "], want [", want, "]");
		failed++;
	}
}

/// data points as "1=false 2=-5 3=hello 4=2.5"
string show(Value[int] m)
{
	return m.keys.sort.map!(k => k.to!string ~ "=" ~ text(m[k])).join(" ");
}

struct Fake
{
	Pid pid;
	File out_;
}

Fake fake(string v, string log)
{
	auto p = pipe();
	auto pid = spawnProcess([environment["FAKEDEV"], "-v", v, "-k", KEY, "-i", DEV, "-l", log,
			"-t", "60", "-s", `{"1":false,"2":-5,"3":"hello","4":2.5}`], stdin, p.writeEnd);
	p.readEnd.readln(); // "ready"
	return Fake(pid, p.readEnd);
}

void stop(Fake f)
{
	kill(f.pid);
	wait(f.pid);
}

string controls(string log)
{
	return log.readText.splitLines.filter!(l => l.canFind(" CONTROL "))
		.map!(l => l[l.indexOf(' ') + 1 .. $].strip).join("|");
}

/// opening DEV in VERSION: its error code, or 0
int openCode(string v)
{
	try
	{
		auto d = Device.open(DEV, "127.0.0.1", KEY, v, 0, 500);
		return 0;
	}
	catch (SeatuyaException e)
		return e.code;
}

void main()
{
	tmp = environment.get("TMPDIR_BIND", ".");

	check("version", seatuyaVersion(), "0.2.0");
	check("enum", TUYA_ERR_TIMEOUT.to!string ~ TUYA_PROTO_V35.to!string, "-63");
	check("errstr", tuya_errstr(TUYA_ERR_TIMEOUT).to!string, "timed out");
	check("a bad version", openCode("9.9"), TUYA_ERR_INVAL);

	foreach (v; ["3.3", "3.5"])
	{
		auto log = tmp ~ "/fake-d-" ~ v ~ ".log";
		check(v ~ " refused", openCode(v), TUYA_ERR_CONNECT);
		auto f = fake(v, log);
		{
			auto d = Device.open(DEV, "127.0.0.1", KEY, v);
			check(v ~ " established", d.isEstablished, true);
			check(v ~ " device_id", d.deviceId, DEV);
			check(v ~ " protocol", d.protocol, v);
			check(v ~ " refresh", show(d.refresh()), "1=false 2=-5 3=hello 4=2.5");
			check(v ~ " get 3", text(d.get(3).get), "hello");
			check(v ~ " absent", d.get(99).isNull, true);
			d.set(1, true);
			d.write([3: Value("world"), 2: Value(450)]);
			check(v ~ " after the writes", show(d.refresh()), "1=true 2=450 3=world 4=2.5");
			string[] seen;
			d.trace((bool sent, const(ubyte)[] frame) {
				seen ~= (sent ? "out" : "in") ~ (frame.length > 20 ? " frame" : "");
			});
			d.ping();
			d.trace(null);
			check(v ~ " trace: the heartbeat out, its answer in", seen.join(","), "out frame,in frame");
			d.sendRaw(d.frameBuild(TUYA_CMD_DP_QUERY));
			d.frameDecode(d.recvFrame(30));
			check(v ~ " frames by hand", text(d.get(3).get), "world");
			check(v ~ " status_json", d.statusJson.canFind(`"world"`), true);
			// the last two writes the device is to receive
			d.set(1, false);
			d.set(2, 7);
			d.close();
			d.close();
			int code;
			try
				d.ping();
			catch (SeatuyaException e)
				code = e.code;
			check(v ~ " closed", code, TUYA_ERR_STATE);
		}
		stop(f);
		check(v ~ " the device received", controls(log),
			`CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7`);
	}

	// the handshake a step at a time, through the raw layer
	{
		auto f = fake("3.5", tmp ~ "/fake-d-hs.log");
		tuya_device_t* h;
		check("hs new", tuya_new(&h, "3.5"), 0);
		check("hs credentials", tuya_set_credentials(h, DEV, KEY), 0);
		check("hs connect_tcp", tuya_connect_tcp(h, "127.0.0.1", 0), 0);
		check("hs session_begin", tuya_session_begin(h), 0);
		auto buf = new ubyte[4096];
		const n = tuya_recv_frame(h, buf.ptr, cast(int) buf.length, 0);
		check("hs answer", n > 0, true);
		check("hs session_end", tuya_session_end(h, buf.ptr, n > 0 ? n : 0), 0);
		check("hs established", tuya_session(h), TUYA_SESSION_ESTABLISHED);
		tuya_free(h);
		stop(f);
	}

	// seatuya.conf
	{
		auto conf = tmp ~ "/seatuya-d.conf";
		write(conf, "[kitchen]\ndevice_id = \"" ~ DEV ~ "\"\nlocal_key = \"" ~ KEY
				~ "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n");
		auto f = fake("3.3", tmp ~ "/fake-d-conf.log");
		{
			auto d = Device.fromConfig("kitchen", conf);
			check("conf: from_config", text(d.refresh()[3]), "hello");
		}
		stop(f);
		auto c = Config.load(conf);
		check("conf: get", c.get("kitchen", "version"), "3.3");
		check("conf: absent key", c.get("kitchen", "nothing", "absent"), "absent");
		c.close();
		c.close();
		check("conf: closed", c.get("kitchen", "version", "absent"), "absent");
		bool threw;
		try
			Config.load(tmp ~ "/absent.conf");
		catch (SeatuyaException)
			threw = true;
		check("conf: absent file", threw, true);
	}

	writeln(failed, " failed");
	exit(failed ? 1 : 0);
}
