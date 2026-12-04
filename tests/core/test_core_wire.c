/*
 * test_core_wire -- the C core against the fake device (tests/fake), in
 * 3.1, 3.3, 3.4 and 3.5: connect (negotiating where the version does),
 * read, write each kind of value, ping, a device22 read, and a write
 * answered one frame at a time.  The wire is the judge: the fake speaks
 * as real devices do (tinytuya's side of the protocol) and logs NOTE where
 * a client departs from it in a way a device might forgive, BAD where no
 * device would accept it; any such line fails the test.
 *
 *     test_core_wire FAKEDEV LOGDIR
 *
 * Run by core_wire.sh, which skips when port 6668 is taken.
 */

#include "config.h"
#include "seatuya_core.h"
#include "device_link.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static const char KEY[] = "0123456789abcdef";
static const char DEV[] = "bfa1b2c3d4e5f60718293a";

static int ran, fails;

static void ck_int(const char *v, const char *n, long got, long want)
{
	ran++;
	if (got != want) {
		fails++;
		printf("  FAIL %s %-40s got %ld want %ld\n", v, n, got, want);
	} else
		printf("  ok   %s %-40s %ld\n", v, n, got);
}

static pid_t start_fake(const char *fake, const char *version,
                        const char *log, int one_at_a_time)
{
	int pfd[2];
	char line[64];
	pid_t pid;
	FILE *f;

	if (pipe(pfd) != 0) return -1;
	pid = fork();
	if (pid == 0) {
		dup2(pfd[1], 1);
		close(pfd[0]);
		if (one_at_a_time)
			execl(fake, fake, "-v", version, "-k", KEY, "-i", DEV,
			      "-l", log, "-t", "120", "-1", (char *)NULL);
		else
			execl(fake, fake, "-v", version, "-k", KEY, "-i", DEV,
			      "-l", log, "-t", "120", (char *)NULL);
		_exit(127);
	}
	close(pfd[1]);
	f = fdopen(pfd[0], "r");
	if (!f || !fgets(line, sizeof line, f) || strncmp(line, "ready", 5)) {
		if (f) fclose(f);
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		return -1;
	}
	fclose(f);
	return pid;
}

/* stop the fake; print its log; count its NOTE and BAD lines */
static int stop_fake(pid_t pid, const char *log)
{
	char line[512];
	FILE *f;
	int faults = 0;

	kill(pid, SIGTERM);
	waitpid(pid, NULL, 0);
	if (!(f = fopen(log, "r"))) return 1;
	while (fgets(line, sizeof line, f)) {
		printf("     device: %s", line);
		if (strstr(line, " NOTE ") || strstr(line, " BAD "))
			faults++;
	}
	fclose(f);
	return faults;
}

static int dp_int(const tuya_device_t *d, uint16_t dp)
{
	int i = tuya_dp_index(d, dp);
	return i < 0 ? -9999 : (int)tuya_dp_int_at(d, i);
}

static void one_version(const char *fake, const char *v,
                        enum tuya_protocol proto, const char *logdir,
                        int one_at_a_time)
{
	char log[512];
	tuya_device_t *d;
	pid_t pid;
	const char *s;
	static const uint16_t poll[] = { 1, 2, 3 };

	snprintf(log, sizeof log, "%s/core-%s%s.log", logdir, v,
	         one_at_a_time ? "-1" : "");
	if ((pid = start_fake(fake, v, log, one_at_a_time)) < 0) {
		printf("the fake did not start\n");
		exit(77);
	}
	printf("\n%s%s\n", v, one_at_a_time ? ", one frame per write" : "");

	tuya_new(&d, proto);
	tuya_set_credentials(d, DEV, KEY);
	tuya_set_timeout(d, 2000);
	tuya_set_retry(d, 0, 0);

	ck_int(v, "connect", tuya_connect_port(d, "127.0.0.1", 6668), TUYA_OK);
	ck_int(v, "session established", tuya_session(d),
	       TUYA_SESSION_ESTABLISHED);
	ck_int(v, "refresh", tuya_refresh(d), TUYA_OK);
	ck_int(v, "dp 1 is false", dp_int(d, 1), 0);
	ck_int(v, "dp 2 is 0", dp_int(d, 2), 0);
	s = tuya_dp_index(d, 3) < 0 ? NULL : tuya_dp_str_at(d, tuya_dp_index(d, 3));
	ck_int(v, "dp 3 is hello", s && strcmp(s, "hello") == 0, 1);

	ck_int(v, "set bool", tuya_set_bool(d, 1, 1), TUYA_OK);
	ck_int(v, "dp 1 now true", dp_int(d, 1), 1);
	ck_int(v, "set int", tuya_set_int(d, 2, 580), TUYA_OK);
	ck_int(v, "dp 2 now 580", dp_int(d, 2), 580);
	ck_int(v, "set str", tuya_set_str(d, 3, "a\"b"), TUYA_OK);
	ck_int(v, "set double", tuya_set_double(d, 4, 2.5), TUYA_OK);

	tuya_write_begin(d);
	tuya_write_bool(d, 1, 0);
	tuya_write_int(d, 2, 7);
	ck_int(v, "batched write", tuya_write_commit(d), TUYA_OK);
	ck_int(v, "dp 1 false again", dp_int(d, 1), 0);
	ck_int(v, "dp 2 now 7", dp_int(d, 2), 7);

	ck_int(v, "ping", tuya_ping(d), TUYA_OK);

	tuya_set_poll_dps(d, poll, 3);
	tuya_device22_enable(d, 1);
	ck_int(v, "device22 refresh", tuya_refresh(d), TUYA_OK);
	ck_int(v, "device22: dp 2", dp_int(d, 2), 7);
	tuya_device22_enable(d, 0);

	ck_int(v, "reconnect", tuya_reconnect_rc(d), TUYA_OK);
	ck_int(v, "refresh after reconnect", tuya_refresh(d), TUYA_OK);
	ck_int(v, "dp 2 still 7", dp_int(d, 2), 7);

	tuya_disconnect(d);
	tuya_free(d);
	ck_int(v, "the device found nothing to NOTE or call BAD",
	       stop_fake(pid, log), 0);
}

int main(int argc, char **argv)
{
	static const struct { const char *v; enum tuya_protocol p; } vs[] = {
		{ "3.1", TUYA_PROTO_V31 }, { "3.3", TUYA_PROTO_V33 },
		{ "3.4", TUYA_PROTO_V34 }, { "3.5", TUYA_PROTO_V35 }
	};
	size_t i;

	if (argc != 3) {
		fprintf(stderr, "usage: test_core_wire FAKEDEV LOGDIR\n");
		return 2;
	}
	signal(SIGPIPE, SIG_IGN);
	setvbuf(stdout, NULL, _IOLBF, 0);
	for (i = 0; i < sizeof vs / sizeof *vs; i++) {
		one_version(argv[1], vs[i].v, vs[i].p, argv[2], 0);
		one_version(argv[1], vs[i].v, vs[i].p, argv[2], 1);
	}
	printf("\n%d checks, %d failures\n", ran, fails);
	return fails != 0;
}
