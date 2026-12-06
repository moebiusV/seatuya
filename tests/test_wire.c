/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * test_wire -- every call of seatuya's API, on the wire, against
 * tests/fake/fakedev.c (a pretend device on 127.0.0.1:6668), in protocols 3.1,
 * 3.3, 3.4 and 3.5.
 *
 *     test_wire FAKEDEV CONFFILE LOGDIR > wire.out
 *
 * It prints what each call returns, one line each, with any byte that
 * is not printable ASCII as \xNN, and after each protocol the fake's own
 * log of what it received.  The fake reports a fixed time, so every
 * frame, and every CRC, is the same on every run; the library's own
 * clock, in a payload it makes, is shown as "t":"T".
 *
 * What it found in v1 on its first run (2026-12-03), pinned then as v1
 * did it, and fixed when v1's calls went over the C core (plan step C4,
 * the same day; NEWS says what changed in wire.expected and why):
 *   - 3.1 answers carry the first byte of the frame's CRC after the
 *     JSON (deps/tuyapp/src/tuyaAPI31.cpp:174 appends payloadSize + 1);
 *     an answer of two frames carries one each.
 *   - tuya_heartbeat in 3.1 and 3.3 never returns: the device's answer
 *     is a 28-byte acknowledgement, tuyapp's receive() reads anything
 *     under 30 bytes as "more to come", and then loops forever with the
 *     old count when nothing comes (deps/tuyapp/src/tuyaTCP.cpp:303-336).
 *     The test makes that call in a child process and reports "hangs".
 *   - a write to a connection the device has closed kills the caller
 *     with SIGPIPE: v1 never ignores it.  The test ignores it itself
 *     (the core now ignores SIGPIPE for the process when a handle is
 *     made: src/core/plat_posix.c, tuya_plat_init).
 *   - 3.1 frames were signed with 24 characters of the MD5 digest, not
 *     the 16 devices use; 3.4 controls lacked their "3.4" header; a new
 *     3.5 handle had session state 1 where the others had 0.  tests/wire.sh compares that with tests/wire.expected,
 * which pins what the library does.  It was written from v1 (C++ over
 * tuyapp) on 2026-12-03, before the C core replaced tuyapp: whatever
 * changes in it is a change in what the library does, to be explained.
 *
 * On 2026-12-04 the original calls went (one API, POLICIES 3.9) and this
 * test moved to their newer forms, call for call: the frames the fake
 * received stayed byte for byte the same in every protocol, and so did
 * every answer; a failure is now named ("timed out") where it was NULL.
 *
 * It needs port 6668 on 127.0.0.1 free; wire.sh skips otherwise.
 */

#include "config.h"
#include "seatuya.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *KEY = "0123456789abcdef";
static const char *DEV = "bfa1b2c3d4e5f60718293a";
static const char *TIME = "1764800000";

/* JSON with every "t":NNN (or "t":"NNN") made "t":T, printed after WHAT */
static void
show(const char *what, const char *s)
{
	printf("%s: ", what);
	if (!s) {
		printf("NULL\n");
		return;
	}
	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		if (strncmp((const char *)p, "\"t\":\"", 5) == 0) {
			/* the library's own clock, in what it would send */
			fputs("\"t\":\"T", stdout);
			p += 5;
			while (p[1] >= '0' && p[1] <= '9')
				p++;
		} else if (*p < 0x20 || *p > 0x7e || *p == '\\')
			printf("\\x%02x", *p);
		else
			putchar(*p);
	putchar('\n');
}

/* a status code: "OK", or its words */
static void
rc(const char *what, int r)
{
	printf("%s: %s\n", what, r == TUYA_OK ? "OK" : tuya_errstr(r));
}

/* a string getter's text; NULL when it gave a code instead, as the
   getters that returned NULL did, so the golden text stays as it was */
static const char *
text(int r, const char *s)
{
	return r == TUYA_OK ? s : NULL;
}

static void
show_got(const char *what, int (*get)(const tuya_device_t *, const char **),
    const tuya_device_t *d)
{
	const char *s = NULL;
	int r = get(d, &s);

	show(what, text(r, s));
}

/* a round trip: the device's answer as it sent it, or the failure */
static void
answer(const char *what, tuya_device_t *d, int r)
{
	if (r == TUYA_OK)
		show_got(what, tuya_status_json, d);
	else
		rc(what, r);
}

static void
yesno(const char *what, int b)
{
	printf("%s: %s\n", what, b ? "true" : "false");
}

static void
num(const char *what, long n)
{
	printf("%s: %ld\n", what, n);
}

/* the fake, started for VERSION; its pid, its log in LOG */
static pid_t
start_fake(const char *fake, const char *version, const char *log)
{
	int pfd[2];
	char line[64];
	pid_t pid;
	if (pipe(pfd) != 0)
		return -1;
	pid = fork();
	if (pid == 0) {
		dup2(pfd[1], 1);
		close(pfd[0]);
		execl(fake, fake, "-v", version, "-k", KEY, "-i", DEV, "-l", log,
		    "-T", TIME, "-t", "300", (char *)NULL);
		_exit(127);
	}
	close(pfd[1]);
	FILE *f = fdopen(pfd[0], "r");
	if (!f || !fgets(line, sizeof line, f) || strncmp(line, "ready", 5)) {
		if (f) fclose(f);
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		return -1;
	}
	fclose(f);
	return pid;
}

/* the fake stopped, and its log printed one connection at a time (the
   lines of two connections can interleave either way round when the
   library reconnects) */
static void
stop_fake(pid_t pid, const char *log)
{
	char line[512];
	FILE *f;
	int more = 1;
	kill(pid, SIGTERM);
	waitpid(pid, NULL, 0);
	printf("-- the device received:\n");
	for (int conn = 1; more; conn++) {
		more = 0;
		if (!(f = fopen(log, "r")))
			return;
		while (fgets(line, sizeof line, f)) {
			int id = atoi(line);
			char *rest = strchr(line, ' ');
			if (id > conn)
				more = 1;
			if (id == conn && rest)
				printf("   %d:%s", id, rest);
		}
		fclose(f);
	}
}

static void
one_version(const char *fake, const char *version, const char *logdir)
{
	char log[512];
	unsigned char buf[4096];
	tuya_device_t *d;
	int n;
	pid_t pid;

	snprintf(log, sizeof log, "%s/fakedev-%s.log", logdir, version);
	printf("== protocol %s\n", version);
	if ((pid = start_fake(fake, version, log)) < 0) {
		printf("the fake did not start\n");
		return;
	}

	/* the handle, step by step */
	enum tuya_protocol proto;
	enum tuya_command query;
	rc("protocol_parse", tuya_protocol_parse(version, &proto));
	query = proto >= TUYA_PROTO_V34 ? TUYA_CMD_DP_QUERY_NEW
	    : TUYA_CMD_DP_QUERY;
	rc("new", tuya_new(&d, version));
	if (!d) {
		stop_fake(pid, log);
		return;
	}
	num("protocol", tuya_protocol(d));
	num("session", tuya_session(d));
	num("socket", tuya_socket(d));
	rc("set_credentials", tuya_set_credentials(d, DEV, KEY));
	show_got("device_id", tuya_device_id, d);
	show_got("local_key", tuya_local_key, d);
	rc("set_retry", tuya_set_retry(d, 3, 50));
	num("retry_limit", tuya_retry_limit(d));
	num("retry_delay", tuya_retry_delay(d));
	yesno("is_device22", tuya_is_device22(d));

	rc("connect", tuya_connect(d, "127.0.0.1", 0));
	yesno("fd >= 0", tuya_fd(d) >= 0);
	show_got("host", tuya_host, d);
	num("socket", tuya_socket(d));
	num("session", tuya_session(d));

	answer("refresh", d, tuya_refresh(d));
	answer("set_bool 1 true", d, tuya_set_bool(d, 1, 1));
	answer("set_int 2 42", d, tuya_set_int(d, 2, 42));
	answer("set_str 3 world", d, tuya_set_str(d, 3, "world"));
	answer("set_bool 1 false", d, tuya_set_bool(d, 1, 0));
	answer("set_number 4 2.5", d, tuya_set_number(d, 4, "2.5"));
	answer("set_bool 1 false (turn_off)", d, tuya_set_bool(d, 1, 0));
	rc("ping", tuya_ping(d));
	answer("refresh again", d, tuya_refresh(d));

	/* the raw path: a frame, sent and received, decoded */
	n = tuya_frame_build(d, query, NULL, buf, (int)sizeof buf);
	yesno("frame_build gives a frame", n > 0);
	num("send sends it all", tuya_send(d, buf, n) == n);
	usleep(200000);
	n = tuya_recv_frame(d, buf, (int)sizeof buf, 30);
	yesno("recv_frame gets a frame", n > 0);
	answer("frame_decode", d, n > 0 ? tuya_frame_decode(d, buf, n) : n);

	/* non-blocking mode and the socket tests */
	rc("set_nonblocking", tuya_set_nonblocking(d, 1));
	yesno("writable", tuya_writable(d));
	yesno("readable (nothing sent)", tuya_readable(d));
	rc("set_nonblocking off", tuya_set_nonblocking(d, 0));

	tuya_disconnect(d);
	yesno("fd >= 0 after disconnect", tuya_fd(d) >= 0);
	rc("reconnect", tuya_reconnect(d));
	yesno("fd >= 0 after reconnect", tuya_fd(d) >= 0);
	num("session after reconnect", tuya_session(d));
	answer("refresh after reconnect", d, tuya_refresh(d));
	rc("errno", tuya_errno(d));

	/* device22: the data points to ask for */
	tuya_set_device22(d, "{\"1\":null,\"2\":null}");
	yesno("is_device22 after set_device22", tuya_is_device22(d));
	answer("refresh as device22", d, tuya_refresh(d));
	tuya_free(d);

	/* all in one call */
	rc("open", tuya_open(&d, DEV, "127.0.0.1", KEY, version));
	if (d) {
		num("open: session", tuya_session(d));
		answer("open: refresh", d, tuya_refresh(d));
		tuya_free(d);
	}

	/* a wrong key: nothing readable comes back */
	rc("open with a wrong key",
	    tuya_open(&d, DEV, "127.0.0.1", "fedcba9876543210", version));
	if (d) {
		answer("wrong key: refresh", d, tuya_refresh(d));
		tuya_free(d);
	}

	stop_fake(pid, log);
}

int
main(int argc, char **argv)
{
	const char *vs[] = { "3.1", "3.3", "3.4", "3.5" };
	if (argc != 4) {
		fprintf(stderr, "usage: test_wire FAKEDEV CONFFILE LOGDIR\n");
		return 2;
	}
	setvbuf(stdout, NULL, _IOLBF, 0);
	signal(SIGPIPE, SIG_IGN);
	show("version", tuya_version());

	/* the configuration reader, on one file */
	{
		tuya_conf_t *c = NULL;
		const char *s = NULL;
		int r;

		tuya_conf_load(argv[2], &c);
		r = tuya_conf_error(c, &s);
		show("conf_error", r == TUYA_OK ? NULL : s);
		r = tuya_conf_get(c, "sousvide", "ip", &s);
		show("conf_get sousvide ip", text(r, s));
		r = tuya_conf_get(c, "sousvide", "version", &s);
		show("conf_get sousvide version", text(r, s));
		r = tuya_conf_get(c, "nosuch", "key", &s);
		show("conf_get none", text(r, s));
		tuya_conf_free(c);
		r = tuya_conf_load_tinytuya("/nonexistent/tinytuya.json", &c);
		show("conf_load_tinytuya, no file: error", r == TUYA_ERR_IO
		    ? "an error" : NULL);
		tuya_conf_free(c);
	}

	for (size_t i = 0; i < sizeof vs / sizeof vs[0]; i++)
		one_version(argv[1], vs[i], argv[3]);
	return 0;
}
