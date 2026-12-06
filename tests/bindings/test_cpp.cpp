// test_cpp.cpp -- the C++ binding (bindings/cpp) against tests/fakedev: the
// scenario every binding's test follows.  Built and run by
// tests/bindings.sh, with SEATUYA_LIB, BINDINGS and FAKEDEV set.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "seatuya.hpp"

namespace {

const char KEY[] = "0123456789abcdef";
const char DEV[] = "bfa1b2c3d4e5f60718293a";
int failed = 0;

template <class A, class B>
void check(const std::string &name, const A &got, const B &want)
{
	if (got == want) {
		std::cout << "PASS: " << name << std::endl;
	} else {
		std::cout << "FAIL: " << name << std::endl;
		failed++;
	}
}

// tests/fakedev speaking VERSION, logging to LOG: its pid, once it is ready
pid_t fake(const char *version, const std::string &log)
{
	int p[2];
	if (pipe(p) != 0)
		std::abort();
	pid_t pid = fork();
	if (pid == 0) {
		dup2(p[1], 1);
		close(p[0]);
		close(p[1]);
		const char *fd = std::getenv("FAKEDEV");
		execl(fd, fd, "-v", version, "-k", KEY, "-i", DEV, "-l", log.c_str(), "-t", "60",
		    "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}", (char *)nullptr);
		_exit(127);
	}
	close(p[1]);
	char c;
	while (read(p[0], &c, 1) == 1 && c != '\n')
		;
	close(p[0]);
	return pid;
}

void stop(pid_t pid)
{
	kill(pid, SIGTERM);
	waitpid(pid, nullptr, 0);
}

std::string controls(const std::string &log)
{
	std::ifstream f(log);
	std::string line, all;
	while (std::getline(f, line))
		if (line.find(" CONTROL ") != std::string::npos)
			all += line.substr(line.find(' ') + 1) + "|";
	return all;
}

}  // namespace

int main()
{
	using seatuya::value;
	std::string tmp = std::getenv("TMPDIR_BIND") ? std::getenv("TMPDIR_BIND") : ".";

	check("version", seatuya::version(), std::string("0.2.0"));
	check("enum", static_cast<int>(seatuya::Protocol::V35), 3);
	check("string literal is a string", std::holds_alternative<std::string>(value("x")), true);
	try {
		seatuya::parse_protocol("9.9");
		check("a bad version throws", false, true);
	} catch (const seatuya::error &e) {
		check("a bad version throws", e.err() == seatuya::Err::ERR_INVAL, true);
	}

	for (const char *v : { "3.3", "3.5" }) {
		std::string V(v), log = tmp + "/fake-cpp-" + V + ".log";
		seatuya::Protocol p = seatuya::parse_protocol(V);
		try {
			seatuya::device d(DEV, "127.0.0.1", KEY, p);
			check(V + " refused", false, true);
		} catch (const seatuya::error &e) {
			check(V + " refused", e.err() == seatuya::Err::ERR_CONNECT, true);
		}

		pid_t pid = fake(v, log);
		{
			seatuya::device d(DEV, "127.0.0.1", KEY, p);
			check(V + " session", d.session() == seatuya::SessionState::ESTABLISHED, true);
			check(V + " device_id", d.device_id(), std::string(DEV));
			auto m = d.refresh();
			check(V + " refresh",
			    m == std::map<std::uint16_t, value>{ { 1, false }, { 2, -5 },
			                                         { 3, std::string("hello") }, { 4, 2.5 } },
			    true);
			check(V + " [3]", std::get<std::string>(d[3]), std::string("hello"));
			d.set(1, true);
			d.write({ { 2, 450 }, { 3, "world" } });
			m = d.refresh();
			check(V + " after the writes",
			    m == std::map<std::uint16_t, value>{ { 1, true }, { 2, 450 },
			                                         { 3, std::string("world") }, { 4, 2.5 } },
			    true);
			std::string seen;
			d.trace([&](bool sent, const std::vector<unsigned char> &f) {
				seen += sent ? "out" : "in";
				seen += f.size() > 20 ? "+" : "-";
			});
			d.ping();
			d.trace(nullptr);
			check(V + " trace: the heartbeat out, its answer in", seen, std::string("out+in+"));
			seatuya::device moved = std::move(d);   // the trace and handle move with it
			auto f = moved.frame_build(seatuya::Command::DP_QUERY);
			moved.send_raw(f);
			moved.frame_decode(moved.recv_frame(30));
			check(V + " frames by hand", std::get<std::string>(moved[3]), std::string("world"));
			check(V + " moved from", d.handle() == nullptr, true);
			moved.set(1, false);
			moved.set(2, 7);
		}
		stop(pid);
		check(V + " the device received", controls(log),
		    std::string("CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7|"));
	}

	// the handshake a step at a time, through the C calls under handle()
	{
		pid_t pid = fake("3.5", tmp + "/fake-cpp-hs.log");
		seatuya::device d(seatuya::Protocol::V35);
		d.credentials(DEV, KEY);
		tuya_device_t *h = d.handle();
		check("hs connect_tcp", tuya_connect_tcp(h, "127.0.0.1", 0), 0);
		check("hs session_begin", tuya_session_begin(h), 0);
		auto f = d.recv_frame();
		check("hs session_end", tuya_session_end(h, f.data(), static_cast<int>(f.size())), 0);
		check("hs established", d.session() == seatuya::SessionState::ESTABLISHED, true);
		stop(pid);
	}

	// seatuya.conf
	{
		std::string conf = tmp + "/seatuya-cpp.conf";
		std::ofstream(conf) << "[kitchen]\ndevice_id = \"" << DEV << "\"\nlocal_key = \"" << KEY
		                    << "\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n";
		pid_t pid = fake("3.3", tmp + "/fake-cpp-conf.log");
		{
			auto d = seatuya::device::from_config("kitchen", conf);
			check("conf: from_config", std::get<std::string>(d.refresh()[3]), std::string("hello"));
		}
		stop(pid);
		try {
			seatuya::config c(tmp + "/absent.conf");
			check("conf: absent", false, true);
		} catch (const std::runtime_error &) {
			check("conf: absent", true, true);
		}
	}

	std::cout << failed << " failed\n";
	return failed ? 1 : 0;
}
