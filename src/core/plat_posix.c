/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * seatuya platform layer -- POSIX implementation.
 *
 * Serves Linux, macOS, the BSDs, QNX Neutrino and WSL.  Contains no
 * conditional compilation: anything that differs between those is a
 * different file, selected by configure.  See plat_win32.c for the
 * Winsock implementation, which is a different API rather than a
 * variant of this one, and random_*.c / subnet_*.c for the pieces
 * that vary within the POSIX family.
 */


#include "config.h"  /* first: the feature-test macros configure chose */
#include "seatuya_plat.h"
#include "seatuya_core.h"
#include "sa.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>

static int
sock_of(tuya_sock_t s)
{
	return (int)s;
}

/* ------------------------------------------------------------------ */
/*  errno mapping                                                     */
/* ------------------------------------------------------------------ */

static int map_err(int e)
{
	if (e == EWOULDBLOCK || e == EAGAIN || e == EINTR) return TUYA_ERR_AGAIN;
	if (e == ETIMEDOUT) return TUYA_ERR_TIMEOUT;
	if (e == ECONNREFUSED || e == EHOSTUNREACH || e == ENETUNREACH)
		return TUYA_ERR_CONNECT;
	return TUYA_ERR_IO;
}

/* ------------------------------------------------------------------ */
/*  init / cleanup                                                    */
/* ------------------------------------------------------------------ */

static int plat_refs = 0;

int tuya_plat_init(void)
{
	plat_refs++;
	/*
	 * A device closing the connection mid-write must surface as an
	 * error return, not kill the process.  Set once here rather than
	 * per-send with MSG_NOSIGNAL, which macOS lacks.
	 */
	signal(SIGPIPE, SIG_IGN);
	return TUYA_OK;
}

void tuya_plat_cleanup(void)
{
	if (plat_refs > 0) plat_refs--;
}

/* ------------------------------------------------------------------ */
/*  platform identification                                           */
/* ------------------------------------------------------------------ */

static int plat_cached = -1;

enum tuya_plat_kind tuya_plat_kind(void)
{
	if (plat_cached < 0) {
		char rel[256];
		FILE *f;

		plat_cached = tuya_plat_native_kind();

		/*
		 * WSL identifies itself in the kernel release string:
		 * "microsoft" in both versions, "WSL2" in the second.  On a
		 * non-Linux POSIX system this file simply does not exist and
		 * the native answer stands.
		 */
		f = fopen("/proc/sys/kernel/osrelease", "r");
		if (f) {
			if (fgets(rel, (int)sizeof rel, f)) {
				char low[256];
				size_t i;
				for (i = 0; i < sizeof low - 1 && rel[i]; i++)
					low[i] = (char)((rel[i] >= 'A' && rel[i] <= 'Z')
					                ? rel[i] + 32 : rel[i]);
				low[i] = '\0';
				if (strstr(low, "microsoft") || strstr(low, "wsl"))
					plat_cached = strstr(low, "wsl2") ? TUYA_PLAT_WSL2
					                                  : TUYA_PLAT_WSL1;
			}
			fclose(f);
		}
	}
	return (enum tuya_plat_kind)plat_cached;
}

const char *tuya_plat_name(void)
{
	switch (tuya_plat_kind()) {
	case TUYA_PLAT_WIN32: return "win32";
	case TUYA_PLAT_WSL1:  return "wsl1";
	case TUYA_PLAT_WSL2:  return "wsl2";
	case TUYA_PLAT_QNX:   return "qnx";
	case TUYA_PLAT_HAIKU: return "haiku";
	default:              return "posix";
	}
}

int tuya_wsl_interop(void)
{
	enum tuya_plat_kind k = tuya_plat_kind();

	if (k != TUYA_PLAT_WSL1 && k != TUYA_PLAT_WSL2) return 0;
	if (access("/proc/sys/fs/binfmt_misc/WSLInterop", F_OK) == 0) return 1;
	if (access("/proc/sys/fs/binfmt_misc/WSLInterop-late", F_OK) == 0) return 1;
	return getenv("WSL_INTEROP") != NULL;
}

/* ------------------------------------------------------------------ */
/*  time                                                              */
/* ------------------------------------------------------------------ */

int64_t tuya_now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void tuya_sleep_ms(int ms)
{
	struct timespec ts;
	ts.tv_sec  = ms / 1000;
	ts.tv_nsec = (long)(ms % 1000) * 1000000L;
	nanosleep(&ts, NULL);
}

/* ------------------------------------------------------------------ */
/*  sockets                                                           */
/* ------------------------------------------------------------------ */

int tuya_sock_nonblocking(tuya_sock_t s, int on)
{
	int fl = fcntl(sock_of(s), F_GETFL, 0);
	if (fl < 0) return TUYA_ERR_IO;
	fl = on ? (fl | O_NONBLOCK) : (fl & ~O_NONBLOCK);
	return fcntl(sock_of(s), F_SETFL, fl) == 0 ? TUYA_OK : TUYA_ERR_IO;
}

int tuya_sock_wait(tuya_sock_t s, int want_write, int timeout_ms)
{
	struct pollfd p;
	int r;

	memset(&p, 0, sizeof p);
	p.fd = sock_of(s);
	p.events = (short)(want_write ? POLLOUT : POLLIN);

	r = poll(&p, 1, timeout_ms);
	if (r < 0)  return map_err(errno);
	if (r == 0) return 0;
	if (p.revents & (POLLERR | POLLNVAL)) return TUYA_ERR_IO;
	return 1;
}

void tuya_sock_close(tuya_sock_t s)
{
	if (s != TUYA_SOCK_INVALID) close(sock_of(s));
}

int tuya_sock_send(tuya_sock_t s, const void *buf, int len)
{
	int n = (int)send(sock_of(s), buf, (size_t)len, 0);
	return (n < 0) ? map_err(errno) : n;
}

int tuya_sock_recv(tuya_sock_t s, void *buf, int cap)
{
	int n = (int)recv(sock_of(s), buf, (size_t)cap, 0);
	return (n < 0) ? map_err(errno) : n;   /* 0 means the peer closed */
}

int tuya_tcp_connect(const char *host, int port, int timeout_ms,
                     int nonblock, tuya_sock_t *out)
{
	struct addrinfo hints, *res = NULL, *ai;
	char portstr[16];
	int rc, err = TUYA_ERR_CONNECT, tried = 0;

	if (!host || !out) return TUYA_ERR_INVAL;
	*out = TUYA_SOCK_INVALID;

	snprintf(portstr, sizeof portstr, "%d", port ? port : TUYA_DEFAULT_PORT);

	memset(&hints, 0, sizeof hints);
	hints.ai_family   = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

	if (getaddrinfo(host, portstr, &hints, &res) != 0 || !res)
		return TUYA_ERR_RESOLVE;

	for (ai = res; ai; ai = ai->ai_next) {
		tuya_sock_t s = (tuya_sock_t)socket(ai->ai_family, ai->ai_socktype,
		                                    ai->ai_protocol);
		int one = 1;

		if (sock_of(s) < 0) continue;
		tried = 1;

		/* frames are small; latency beats packing */
		setsockopt(sock_of(s), IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);

		if (tuya_sock_nonblocking(s, 1) != TUYA_OK) {
			tuya_sock_close(s);
			continue;
		}

		rc = connect(sock_of(s), ai->ai_addr, ai->ai_addrlen);
		if (rc == 0) {
			if (!nonblock) tuya_sock_nonblocking(s, 0);
			*out = s;
			freeaddrinfo(res);
			return TUYA_OK;
		}
		if (errno != EINPROGRESS && errno != EINTR) {
			err = map_err(errno);
			tuya_sock_close(s);
			continue;
		}
		if (nonblock) {
			*out = s;
			freeaddrinfo(res);
			return TUYA_ERR_AGAIN;
		}

		rc = tuya_sock_wait(s, 1, timeout_ms);
		if (rc == 1 && tuya_tcp_connect_finish(s) == TUYA_OK) {
			tuya_sock_nonblocking(s, 0);
			*out = s;
			freeaddrinfo(res);
			return TUYA_OK;
		}
		err = (rc == 0) ? TUYA_ERR_TIMEOUT : TUYA_ERR_CONNECT;
		tuya_sock_close(s);
	}

	freeaddrinfo(res);
	return tried ? err : TUYA_ERR_NOMEM;   /* no socket could be made */
}

int tuya_tcp_connect_finish(tuya_sock_t s)
{
	int soerr = 0;
	socklen_t len = (socklen_t)sizeof soerr;

	if (getsockopt(sock_of(s), SOL_SOCKET, SO_ERROR, &soerr, &len) != 0)
		return TUYA_ERR_IO;
	return soerr ? map_err(soerr) : TUYA_OK;
}

int tuya_udp_listen(int port, tuya_sock_t *out)
{
	struct sockaddr_in sa;
	tuya_sock_t s;
	int one = 1;

	if (!out) return TUYA_ERR_INVAL;
	*out = TUYA_SOCK_INVALID;

	s = (tuya_sock_t)socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_of(s) < 0) return TUYA_ERR_IO;

	setsockopt(sock_of(s), SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
	setsockopt(sock_of(s), SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
	/*
	 * The BSDs and macOS need SO_REUSEPORT to share 6666/6667 with
	 * another listener; Linux does not for UDP.  Absent on some
	 * systems, so it is set through a helper that configure resolves
	 * rather than an #ifdef here.
	 */
	tuya_plat_set_reuseport(s);

	memset(&sa, 0, sizeof sa);
	sa.sin_family      = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_ANY);
	sa.sin_port        = htons((unsigned short)port);

	if (bind(sock_of(s), (struct sockaddr *)&sa, sizeof sa) != 0) {
		int e = map_err(errno);
		tuya_sock_close(s);
		return e;
	}
	*out = s;
	return TUYA_OK;
}

int tuya_udp_recv(tuya_sock_t s, void *buf, int cap,
                  char *from, int fromcap, int timeout_ms)
{
	struct sockaddr_in sa;
	socklen_t slen = (socklen_t)sizeof sa;
	int rc, n;

	rc = tuya_sock_wait(s, 0, timeout_ms);
	if (rc <= 0) return rc;

	memset(&sa, 0, sizeof sa);
	n = (int)recvfrom(sock_of(s), buf, (size_t)cap, 0,
	                  (struct sockaddr *)&sa, &slen);
	if (n < 0) return map_err(errno);

	if (from && fromcap > 0) {
		if (!inet_ntop(AF_INET, &sa.sin_addr, from, (socklen_t)fromcap))
			from[0] = '\0';
	}
	return n;
}

int tuya_local_subnet(char *addr, int addrcap, int *prefix_len)
{
	struct sockaddr_in probe, local;
	socklen_t len = (socklen_t)sizeof local;
	tuya_sock_t s;

	if (!addr || addrcap < 16) return TUYA_ERR_INVAL;
	if (prefix_len) *prefix_len = 24;

	/*
	 * Learn the outbound interface without sending anything: connect
	 * a UDP socket to an off-link address and ask the kernel which
	 * source it chose.  No routing-table parsing, identical on every
	 * POSIX target.
	 */
	s = (tuya_sock_t)socket(AF_INET, SOCK_DGRAM, 0);
	if (sock_of(s) < 0) return TUYA_ERR_IO;

	memset(&probe, 0, sizeof probe);
	probe.sin_family      = AF_INET;
	probe.sin_port        = htons(53);
	probe.sin_addr.s_addr = inet_addr("192.0.2.1");   /* TEST-NET-1 */

	if (connect(sock_of(s), (struct sockaddr *)&probe, sizeof probe) != 0 ||
	    getsockname(sock_of(s), (struct sockaddr *)&local, &len) != 0) {
		tuya_sock_close(s);
		return TUYA_ERR_IO;
	}
	tuya_sock_close(s);

	if (!inet_ntop(AF_INET, &local.sin_addr, addr, (socklen_t)addrcap))
		return TUYA_ERR_IO;

	/* prefix lookup varies within the POSIX family: see subnet_*.c */
	if (prefix_len)
		*prefix_len = tuya_plat_prefix_for(local.sin_addr.s_addr);
	return TUYA_OK;
}


uint32_t tuya_ipv4_parse(const char *dotted)
{
	struct in_addr ia;
	if (!dotted || inet_pton(AF_INET, dotted, &ia) != 1) return 0;
	return (uint32_t)ia.s_addr;
}

int tuya_ipv4_format(uint32_t addr_be, char *out, int cap)
{
	struct in_addr ia;
	ia.s_addr = addr_be;
	return inet_ntop(AF_INET, &ia, out, (socklen_t)cap) ? TUYA_OK : TUYA_ERR_IO;
}

/* ------------------------------------------------------------------ */
/*  helper subprocess (WSL2 -> Win32 call-out)                        */
/* ------------------------------------------------------------------ */

int tuya_run_helper(const char *exe, const char *const *argv,
                    char *out, int cap, int timeout_ms)
{
	int fds[2], got = 0, status = 0;
	int64_t deadline;
	pid_t pid;

	if (!exe || !out || cap < 1) return TUYA_ERR_INVAL;
	out[0] = '\0';
	if (pipe(fds) != 0) return TUYA_ERR_IO;

	pid = fork();
	if (pid < 0) { close(fds[0]); close(fds[1]); return TUYA_ERR_IO; }

	if (pid == 0) {
		const char *args[32];
		int i = 0;
		args[i++] = exe;
		while (argv && argv[i - 1] != NULL && i < 31) {
			args[i] = argv[i - 1];
			if (!args[i]) break;
			i++;
		}
		args[i] = NULL;
		dup2(fds[1], 1);
		close(fds[0]);
		close(fds[1]);
		/* execv/execvp, not system(): no shell, so no quoting or injection */
		if (strchr(exe, '/'))
			execv(exe, (char *const *)args);
		else
			execvp(exe, (char *const *)args);
		_exit(127);
	}

	close(fds[1]);
	deadline = tuya_now_ms() + timeout_ms;

	for (;;) {
		struct pollfd p;
		int remain = (int)(deadline - tuya_now_ms());
		int r, n;

		if (remain < 0) remain = 0;
		p.fd = fds[0];
		p.events = POLLIN;
		p.revents = 0;

		r = poll(&p, 1, remain);
		if (r < 0) { if (errno == EINTR) continue; break; }
		if (r == 0) break;

		n = (int)read(fds[0], out + got, (size_t)(cap - 1 - got));
		if (n <= 0) break;
		got += n;
		if (got >= cap - 1) break;
	}
	out[got] = '\0';
	close(fds[0]);

	if (waitpid(pid, &status, WNOHANG) == 0) {
		kill(pid, SIGTERM);
		waitpid(pid, &status, 0);
	}
	return got;
}

int tuya_find_helper(char *path, int cap)
{
	const char *env = getenv("SEATUYA_SCAN_EXE");
	char buf[512];
	ssize_t n;

	if (!path || cap < 2) return TUYA_ERR_INVAL;

	if (env && access(env, X_OK) == 0) {
		snprintf(path, (size_t)cap, "%s", env);
		return TUYA_OK;
	}

	n = readlink("/proc/self/exe", buf, sizeof buf - 1);
	if (n > 0) {
		char *slash;
		buf[n] = '\0';
		slash = strrchr(buf, '/');
		if (slash) {
			*slash = '\0';
			snprintf(path, (size_t)cap, "%s/seatuya-scan.exe", buf);
			if (access(path, X_OK) == 0) return TUYA_OK;
		}
	}

	/*
	 * WSL's PATH includes the Windows PATH when interop is enabled,
	 * so a helper installed on the Windows side is reachable by name.
	 */
	snprintf(path, (size_t)cap, "seatuya-scan.exe");
	return tuya_wsl_interop() ? TUYA_OK : TUYA_ERR_STATE;
}

/* ------------------------------------------------------------------ */
/*  Where models are loaded from at run time (model.c)                */
/* ------------------------------------------------------------------ */

static void
model_dir(tuya_sa_t *out, const char *base, size_t n)
{
	if (n == 0 || base[0] != '/')
		return;   /* XDG: a relative path is invalid and ignored */
	tuya_sa_catb(out, base, n);
	tuya_sa_cats(out, "/seatuya/devices\n");
}

void
tuya_plat_model_dirs(tuya_sa_t *out)
{
	const char *home = getenv("XDG_DATA_HOME");
	if (home && home[0] == '/') {
		model_dir(out, home, strlen(home));
	} else if ((home = getenv("HOME")) && home[0] == '/') {
		tuya_sa_cats(out, home);
		tuya_sa_cats(out, "/.local/share/seatuya/devices\n");
	}
	const char *dirs = getenv("XDG_DATA_DIRS");
	if (!dirs || !dirs[0])
		dirs = "/usr/local/share:/usr/share";
	while (*dirs) {
		size_t n = strcspn(dirs, ":");
		model_dir(out, dirs, n);
		dirs += n;
		if (*dirs == ':')
			dirs++;
	}
}

void
tuya_plat_state_dir(tuya_sa_t *out)
{
	const char *s = getenv("XDG_STATE_HOME");
	if (s && s[0] == '/') {
		tuya_sa_cats(out, s);
		tuya_sa_cats(out, "/seatuya");
	} else if ((s = getenv("HOME")) && s[0] == '/') {
		tuya_sa_cats(out, s);
		tuya_sa_cats(out, "/.local/state/seatuya");
	}
}

int
tuya_plat_mkdirs(const char *path)
{
	tuya_sa_t p = { 0 };
	int rc = 0;
	tuya_sa_cats(&p, path);
	for (char *q = p.s + 1; ; q++) {
		if (*q == '/' || *q == 0) {
			char c = *q;
			*q = 0;
			if (mkdir(p.s, 0700) != 0 && errno != EEXIST)
				rc = -1;
			*q = c;
			if (!c || rc)
				break;
		}
	}
	tuya_sa_free(&p);
	return rc;
}

int
tuya_plat_write_file(const char *path, const char *data, size_t len)
{
	tuya_sa_t tmp = { 0 };
	int fd, rc = -1;
	tuya_sa_printf(&tmp, "%s.XXXXXX", path);
	if ((fd = mkstemp(tmp.s)) < 0)
		goto out;
	for (size_t off = 0; off < len;) {
		ssize_t w = write(fd, data + off, len - off);
		if (w < 0 && errno == EINTR)
			continue;
		if (w <= 0) {
			close(fd);
			unlink(tmp.s);
			goto out;
		}
		off += (size_t)w;
	}
	if (fsync(fd) != 0 || close(fd) != 0 || rename(tmp.s, path) != 0)
		unlink(tmp.s);
	else
		rc = 0;
out:
	tuya_sa_free(&tmp);
	return rc;
}
