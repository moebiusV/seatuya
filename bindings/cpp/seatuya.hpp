// seatuya.hpp -- the C++ binding of libseatuya: header-only RAII over the C
// API (seatuya.h, the raw layer) and seatuya_gen.hpp (its enums and
// constants, made by tools/genapi from api/seatuya.api).  C++17.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
//
//     seatuya::device d("bfa1...", "192.168.1.50", key, seatuya::Protocol::V35);
//     auto dps = d.refresh();            // std::map<uint16_t, seatuya::value>
//     d.set(1, true);                    // one data point
//     d.write({{1, true}, {2, 500}});    // several, in one frame
//
// A failed call throws seatuya::error, whose code() is the TUYA_ERR_*
// status.  Every string the library returns is copied at once (they
// belong to the handle); nothing is the caller's to free.  The lower
// layers stay open: frame_build, send_raw, recv_frame, frame_decode and
// trace on the same device, and handle() for any C call.
#ifndef SEATUYA_HPP
#define SEATUYA_HPP

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "seatuya_gen.hpp"

namespace seatuya {

// a call failed: code() is its status, a negative TUYA_ERR_*
class error : public std::runtime_error {
public:
	error(int code, const std::string &what)
	    : std::runtime_error(what.empty() ? std::string(tuya_errstr(code))
	                                      : what + ": " + tuya_errstr(code)),
	      code_(code) {}
	int code() const noexcept { return code_; }
	Err err() const noexcept { return static_cast<Err>(code_); }

private:
	int code_;
};

namespace detail {
inline int check(int rc, const char *what)
{
	if (rc < 0)
		throw error(rc, what);
	return rc;
}

inline std::string str(const char *s) { return s ? std::string(s) : std::string(); }

// the string a getter hands out in *out ("" when absent); its code is ignored
template <class F>
inline std::string got(F f)
{
	const char *s = "";
	f(&s);
	return str(s);
}

// a finite double as JSON number text: shortest that round-trips, a point in every locale
inline std::string number_text(double x)
{
	if (!std::isfinite(x))
		throw error(TUYA_ERR_INVAL, "number");
	// the fewest digits that read back the same (std::to_chars for double is
	// not in every libstdc++); the locale's decimal comma becomes a point
	char buf[64];
	for (int prec = 1; prec <= 17; prec++) {
		std::snprintf(buf, sizeof buf, "%.*g", prec, x);
		if (std::strtod(buf, nullptr) == x)
			break;
	}
	for (char *p = buf; *p; p++)
		if (*p == ',')
			*p = '.';
	return std::string(buf);
}
}  // namespace detail

// the library's version, "0.2.0"
inline std::string version() { return tuya_version(); }

// a data point's value; a JSON value (TUYA_VAL_JSON) is its text, and a
// number that is not a 32-bit integer (TUYA_VAL_NUMBER) a double
using value = std::variant<std::monostate, bool, std::int32_t, double, std::string>;

// seatuya.conf (seatuya.conf(5)), or a tinytuya.json
class config {
public:
	explicit config(const std::string &path = std::string(), bool tinytuya = false)
	{
		const char *p = path.empty() ? nullptr : path.c_str();
		c_ = nullptr;
		tinytuya ? tuya_conf_load_tinytuya(p, &c_) : tuya_conf_load(p, &c_);
		if (!c_)
			throw std::bad_alloc();
		const char *e = "";
		if (tuya_conf_error(c_, &e) != TUYA_OK) {
			std::string why(e);
			tuya_conf_free(c_);
			throw std::runtime_error(why);
		}
	}
	~config() { tuya_conf_free(c_); }
	config(const config &) = delete;
	config &operator=(const config &) = delete;

	// KEY in [TABLE], or "" when it is not given (has() tells)
	std::string get(const std::string &table, const std::string &key) const
	{
		return detail::got([&](const char **o) { return tuya_conf_get(c_, table.c_str(), key.c_str(), o); });
	}
	bool has(const std::string &table, const std::string &key) const
	{
		const char *o;
		return tuya_conf_get(c_, table.c_str(), key.c_str(), &o) == TUYA_OK;
	}

private:
	tuya_conf_t *c_;
};

inline Protocol parse_protocol(const std::string &v)
{
	enum tuya_protocol p;
	detail::check(tuya_protocol_parse(v.c_str(), &p), ("protocol " + v).c_str());
	return static_cast<Protocol>(p);
}

// one device: owns its handle; move-only
class device {
public:
	// a handle, not connected
	explicit device(Protocol p)
	{
		const char *name = "";
		tuya_protocol_name(static_cast<enum tuya_protocol>(p), &name);
		detail::check(tuya_new(&h_, name), "tuya_new");
		trace_ = std::make_unique<trace_fn>();
	}

	// a handle with its credentials, connected (and negotiated)
	device(const std::string &device_id, const std::string &host,
	    const std::string &local_key, Protocol p = Protocol::V33, int port = 0)
	    : device(p)
	{
		credentials(device_id, local_key);
		connect(host, port);
	}

	// the device [NAME] of seatuya.conf (PATH, or the usual place)
	static device from_config(const std::string &name, const std::string &path = std::string())
	{
		config c(path);
		for (const char *k : { "device_id", "ip", "local_key" })
			if (!c.has(name, k))
				throw std::runtime_error("[" + name + "] lacks " + k);
		std::string v = c.has(name, "version") ? c.get(name, "version") : "3.3";
		return device(c.get(name, "device_id"), c.get(name, "ip"),
		    c.get(name, "local_key"), parse_protocol(v));
	}

	~device() { tuya_free(h_); }
	device(device &&o) noexcept : h_(std::exchange(o.h_, nullptr)), trace_(std::move(o.trace_)) {}
	device &operator=(device &&o) noexcept
	{
		if (this != &o) {
			tuya_free(h_);
			h_ = std::exchange(o.h_, nullptr);
			trace_ = std::move(o.trace_);
		}
		return *this;
	}
	device(const device &) = delete;
	device &operator=(const device &) = delete;

	// the raw handle, for any C call: the layers stay open
	tuya_device_t *handle() const noexcept { return h_; }

	// -- connection
	void credentials(const std::string &device_id, const std::string &local_key)
	{
		detail::check(tuya_set_credentials(h_, device_id.c_str(), local_key.c_str()),
		    "credentials");
	}
	void connect(const std::string &host, int port = 0)
	{
		detail::check(tuya_connect(h_, host.c_str(), port), ("connect " + host).c_str());
	}
	void reconnect() { detail::check(tuya_reconnect(h_), "reconnect"); }
	void disconnect() { tuya_disconnect(h_); }

	std::string device_id() const { return detail::got([&](const char **o) { return tuya_device_id(h_, o); }); }
	std::string local_key() const { return detail::got([&](const char **o) { return tuya_local_key(h_, o); }); }
	std::string host() const { return detail::got([&](const char **o) { return tuya_host(h_, o); }); }
	Protocol protocol() const { return static_cast<Protocol>(tuya_protocol(h_)); }
	SessionState session() const { return static_cast<SessionState>(tuya_session(h_)); }
	SocketState socket() const { return static_cast<SocketState>(tuya_socket(h_)); }
	std::intptr_t fd() const { return tuya_fd(h_); }
	bool connected() const { return tuya_fd(h_) >= 0; }

	int timeout_ms() const { return tuya_timeout(h_); }
	void timeout_ms(int ms) { detail::check(tuya_set_timeout(h_, ms), "timeout"); }
	void retry(int limit, int delay_ms) { detail::check(tuya_set_retry(h_, limit, delay_ms), "retry"); }

	// -- data points
	std::map<std::uint16_t, value> refresh()
	{
		detail::check(tuya_refresh(h_), "refresh");
		return dps();
	}

	// the data points the last exchange left
	std::map<std::uint16_t, value> dps() const
	{
		std::map<std::uint16_t, value> m;
		for (int i = 0, n = tuya_dp_count(h_); i < n; i++)
			m.emplace(tuya_dp_id_at(h_, i), at(i));
		return m;
	}

	// data point DP; throws std::out_of_range when it is not there
	value operator[](std::uint16_t dp) const
	{
		int i = tuya_dp_index(h_, dp);
		if (i < 0)
			throw std::out_of_range("seatuya: no data point " + std::to_string(dp));
		return at(i);
	}

	void set(std::uint16_t dp, const value &v) { write({ { dp, v } }); }

	// several data points in one frame
	void write(std::initializer_list<std::pair<std::uint16_t, value>> values)
	{
		write_range(values.begin(), values.end());
	}
	void write(const std::map<std::uint16_t, value> &values)
	{
		write_range(values.begin(), values.end());
	}

	void ping() { detail::check(tuya_ping(h_), "ping"); }

	// the last answer as the device sent it, or ""
	std::string status_json() const { return detail::got([&](const char **o) { return tuya_status_json(h_, o); }); }

	// -- frames and bytes (the lower layers)
	std::vector<unsigned char> frame_build(Command cmd, const char *payload = nullptr)
	{
		std::vector<unsigned char> f(MAX_FRAME);
		int n = detail::check(tuya_frame_build(h_, static_cast<enum tuya_command>(cmd), payload,
		                          f.data(), static_cast<int>(f.size())), "frame_build");
		f.resize(static_cast<std::size_t>(n));
		return f;
	}
	void frame_decode(const std::vector<unsigned char> &f)
	{
		detail::check(tuya_frame_decode(h_, f.data(), static_cast<int>(f.size())), "frame_decode");
	}
	int send_raw(const std::vector<unsigned char> &b)
	{
		return detail::check(tuya_send(h_, b.data(), static_cast<int>(b.size())), "send_raw");
	}
	std::vector<unsigned char> recv_frame(int minsize = 0)
	{
		std::vector<unsigned char> f(MAX_FRAME);
		int n = detail::check(tuya_recv_frame(h_, f.data(), static_cast<int>(f.size()), minsize),
		    "recv_frame");
		f.resize(static_cast<std::size_t>(n));
		return f;
	}

	// fn(sent, frame) for every frame sent (true) or received; an empty
	// function stops it
	using trace_fn = std::function<void(bool, const std::vector<unsigned char> &)>;
	void trace(trace_fn fn)
	{
		*trace_ = std::move(fn);
		if (*trace_)
			tuya_set_trace(h_, &device::trampoline, trace_.get());
		else
			tuya_set_trace(h_, nullptr, nullptr);
	}

private:
	tuya_device_t *h_ = nullptr;
	std::unique_ptr<trace_fn> trace_;   // its address stays put when the device moves

	static void trampoline(void *ctx, int tx, const unsigned char *buf, int len)
	{
		auto *fn = static_cast<trace_fn *>(ctx);
		if (fn && *fn)
			(*fn)(tx != 0, std::vector<unsigned char>(buf, buf + len));
	}

	value at(int i) const
	{
		switch (static_cast<ValueType>(tuya_dp_type_at(h_, i))) {
		case ValueType::BOOL:
			return tuya_dp_int_at(h_, i) != 0;
		case ValueType::INT:
			return static_cast<std::int32_t>(tuya_dp_int_at(h_, i));
		case ValueType::NUMBER:
			return std::stod(detail::got([&](const char **o) { return tuya_dp_str_at(h_, i, o); }));
		case ValueType::STR:
		case ValueType::JSON:
			return detail::got([&](const char **o) { return tuya_dp_str_at(h_, i, o); });
		default:
			return std::monostate();
		}
	}

	template <class It>
	void write_range(It b, It e)
	{
		detail::check(tuya_write_begin(h_), "write");
		try {
			for (; b != e; ++b) {
				std::uint16_t dp = b->first;
				const value &v = b->second;
				int rc;
				if (auto p = std::get_if<bool>(&v))
					rc = tuya_write_bool(h_, dp, *p ? 1 : 0);
				else if (auto p = std::get_if<std::int32_t>(&v))
					rc = tuya_write_int(h_, dp, *p);
				else if (auto p = std::get_if<double>(&v))
					rc = tuya_write_number(h_, dp, detail::number_text(*p).c_str());
				else if (auto p = std::get_if<std::string>(&v))
					rc = tuya_write_str(h_, dp, p->c_str());
				else
					rc = TUYA_ERR_INVAL;
				detail::check(rc, ("dp " + std::to_string(dp)).c_str());
			}
		} catch (...) {
			tuya_write_abort(h_);
			throw;
		}
		detail::check(tuya_write_commit(h_), "write");
	}
};

}  // namespace seatuya

#endif  // SEATUYA_HPP
