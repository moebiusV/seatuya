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

/* a malloc'd result: shown, then freed as the API says */
static void
owned(const char *what, char *s)
{
	show(what, s);
	tuya_free_string(s);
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

/* tuya_heartbeat in a child process, given SECS to answer: what it
   returns, or "hangs" */
static void
heartbeat_limited(tuya_device_t *d, int secs)
{
	int pfd[2], st;
	char out[1024];
	ssize_t n, got = 0;
	pid_t pid;
	if (pipe(pfd) != 0)
		return;
	if ((pid = fork()) == 0) {
		char *r = tuya_heartbeat(d);
		close(pfd[0]);
		if (r && write(pfd[1], r, strlen(r)) < 0)
			_exit(1);
		_exit(r ? 0 : 3);
	}
	close(pfd[1]);
	for (int i = 0; i < secs * 10; i++) {
		if (waitpid(pid, &st, WNOHANG) == pid) {
			while ((n = read(pfd[0], out + got,
			    sizeof out - 1 - (size_t)got)) > 0)
				got += n;
			out[got] = '\0';
			close(pfd[0]);
			show("heartbeat", WIFEXITED(st) && WEXITSTATUS(st) == 0
			    ? out : NULL);
			return;
		}
		usleep(100000);
	}
	kill(pid, SIGKILL);
	waitpid(pid, NULL, 0);
	close(pfd[0]);
	printf("heartbeat: hangs (no answer in %d s)\n", secs);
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
	d = tuya_alloc(version);
	yesno("alloc", d != NULL);
	if (!d) {
		stop_fake(pid, log);
		return;
	}
	num("get_protocol", tuya_get_protocol(d));
	num("get_session_state", tuya_get_session_state(d));
	num("get_socket_state", tuya_get_socket_state(d));
	tuya_set_credentials(d, DEV, KEY);
	show("get_device_id", tuya_get_device_id(d));
	show("get_local_key", tuya_get_local_key(d));
	tuya_set_retry_limit(d, 3);
	tuya_set_retry_delay(d, 50);
	num("get_retry_limit", tuya_get_retry_limit(d));
	num("get_retry_delay", tuya_get_retry_delay(d));
	yesno("is_device22", tuya_is_device22(d));

	yesno("connect", tuya_connect(d, "127.0.0.1"));
	yesno("is_connected", tuya_is_connected(d));
	show("get_ip", tuya_get_ip(d));
	num("get_socket_state", tuya_get_socket_state(d));
	if (tuya_get_protocol(d) >= TUYA_PROTO_V34) {
		yesno("negotiate_session", tuya_negotiate_session(d, KEY));
		num("get_session_state", tuya_get_session_state(d));
	}

	owned("status", tuya_status(d));
	owned("turn_on 1", tuya_turn_on(d, 1));
	owned("set_value_int 2 42", tuya_set_value_int(d, 2, 42));
	owned("set_value_string 3 world", tuya_set_value_string(d, 3, "world"));
	owned("set_value_bool 1 false", tuya_set_value_bool(d, 1, false));
	owned("set_value_float 4 2.5", tuya_set_value_float(d, 4, 2.5));
	owned("turn_off 1", tuya_turn_off(d, 1));
	heartbeat_limited(d, 10);
	owned("status again", tuya_status(d));

	/* the raw path: a payload, a frame, sent and received, decoded */
	owned("generate_payload DP_QUERY",
	    tuya_generate_payload(d, tuya_get_protocol(d) >= TUYA_PROTO_V34
	        ? TUYA_CMD_DP_QUERY_NEW : TUYA_CMD_DP_QUERY, DEV, NULL));
	{
		char *p = tuya_generate_payload(d, tuya_get_protocol(d)
		    >= TUYA_PROTO_V34 ? TUYA_CMD_DP_QUERY_NEW
		    : TUYA_CMD_DP_QUERY, DEV, NULL);
		n = p ? tuya_build_message(d, buf, tuya_get_protocol(d)
		    >= TUYA_PROTO_V34 ? TUYA_CMD_DP_QUERY_NEW : TUYA_CMD_DP_QUERY,
		    p, KEY) : -1;
		tuya_free_string(p);
		yesno("build_message gives a frame", n > 0);
		num("send sends it all", tuya_send(d, buf, n) == n);
		usleep(200000);
		n = tuya_receive(d, buf, (int)sizeof buf, 30);
		yesno("receive gets a frame", n > 0);
		owned("decode_message", n > 0
		    ? tuya_decode_message(d, buf, n, KEY) : NULL);
	}

	/* async mode and the socket tests */
	tuya_set_async_mode(d, true);
	yesno("is_socket_writable", tuya_is_socket_writable(d));
	yesno("is_socket_readable (nothing sent)", tuya_is_socket_readable(d));
	tuya_set_async_mode(d, false);

	tuya_disconnect(d);
	yesno("is_connected after disconnect", tuya_is_connected(d));
	yesno("reconnect", tuya_reconnect(d));
	yesno("is_connected after reconnect", tuya_is_connected(d));
	num("get_session_state after reconnect", tuya_get_session_state(d));
	owned("status after reconnect", tuya_status(d));
	num("get_last_error", tuya_get_last_error(d));

	/* device22: the data points to ask for */
	tuya_set_device22(d, "{\"1\":null,\"2\":null}");
	yesno("is_device22 after set_device22", tuya_is_device22(d));
	owned("status as device22", tuya_status(d));
	tuya_destroy(d);

	/* all in one call */
	d = tuya_create(DEV, "127.0.0.1", KEY, version);
	yesno("create", d != NULL);
	if (d) {
		num("create: get_session_state", tuya_get_session_state(d));
		owned("create: status", tuya_status(d));
		tuya_destroy(d);
	}

	/* a wrong key: nothing readable comes back */
	d = tuya_create(DEV, "127.0.0.1", "fedcba9876543210", version);
	yesno("create with a wrong key", d != NULL);
	if (d) {
		owned("wrong key: status", tuya_status(d));
		tuya_destroy(d);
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
		tuya_conf_t *c = tuya_conf_load(argv[2]);
		show("conf_error", tuya_conf_error(c));
		show("conf_get sousvide ip", tuya_conf_get(c, "sousvide", "ip"));
		show("conf_get sousvide version",
		    tuya_conf_get(c, "sousvide", "version"));
		show("conf_get none", tuya_conf_get(c, "nosuch", "key"));
		tuya_conf_free(c);
		c = tuya_conf_load_tinytuya("/nonexistent/tinytuya.json");
		show("conf_load_tinytuya, no file: error", tuya_conf_error(c)
		    ? "an error" : NULL);
		tuya_conf_free(c);
	}

	for (size_t i = 0; i < sizeof vs / sizeof vs[0]; i++)
		one_version(argv[1], vs[i], argv[3]);
	return 0;
}
