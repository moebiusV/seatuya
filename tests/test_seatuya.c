/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
#include "config.h"  /* first: the feature-test macros configure chose */
#include <stdio.h>
#include <string.h>
#include <seatuya.h>

/* a string getter's text ("" when it gave a code instead) and its code */
static const char *
str_of(int (*get)(const tuya_device_t *, const char **),
    const tuya_device_t *d, int *rc)
{
	const char *s = NULL;
	int r = get(d, &s);

	if (rc != NULL)
		*rc = r;
	return s;
}

static int failures = 0;

static void
check(const char *name, int condition)
{
	if (condition) {
		printf("  PASS: %s\n", name);
	} else {
		printf("  FAIL: %s\n", name);
		failures++;
	}
}

static void
test_version(void)
{
	const char *ver = tuya_version();
	check("version is non-null", ver != NULL);
	check("version is non-empty", ver && strlen(ver) > 0);
}

static void
test_new_free(void)
{
	static const struct { const char *name; enum tuya_protocol p; } vs[] = {
		{ "3.1", TUYA_PROTO_V31 }, { "3.3", TUYA_PROTO_V33 },
		{ "3.4", TUYA_PROTO_V34 }, { "3.5", TUYA_PROTO_V35 },
	};
	enum tuya_protocol p;
	tuya_device_t *dev;

	for (size_t i = 0; i < sizeof vs / sizeof vs[0]; i++) {
		char what[64];
		snprintf(what, sizeof what, "protocol_parse %s", vs[i].name);
		check(what, tuya_protocol_parse(vs[i].name, &p) == TUYA_OK
		    && p == vs[i].p);
		snprintf(what, sizeof what, "new %s", vs[i].name);
		check(what, tuya_new(&dev, vs[i].name) == TUYA_OK && dev != NULL);
		if (dev) {
			check("its protocol", tuya_protocol(dev) == vs[i].p);
			{
				const char *nm = NULL;

				check("its name", tuya_protocol_name(
				    tuya_protocol(dev), &nm) == TUYA_OK &&
				    strcmp(nm, vs[i].name) == 0);
			}
			tuya_free(dev);
		}
	}
	check("protocol_parse 9.9 refused",
	    tuya_protocol_parse("9.9", &p) == TUYA_ERR_INVAL);
	check("protocol_parse NULL refused",
	    tuya_protocol_parse(NULL, &p) == TUYA_ERR_INVAL);
	dev = (tuya_device_t *)1;
	check("new 9.9 refused, *out NULL",
	    tuya_new(&dev, "9.9") == TUYA_ERR_INVAL && dev == NULL);
	check("new NULL refused", tuya_new(&dev, NULL) == TUYA_ERR_INVAL);
	if (tuya_new(&dev, "3.3") == TUYA_OK) {
		check("set_protocol 3.5",
		    tuya_set_protocol(dev, "3.5") == TUYA_OK
		    && tuya_protocol(dev) == TUYA_PROTO_V35);
		check("set_protocol 9.9 refused",
		    tuya_set_protocol(dev, "9.9") == TUYA_ERR_INVAL
		    && tuya_protocol(dev) == TUYA_PROTO_V35);
		tuya_free(dev);
	}

	/* nothing listens on this machine's own 6668: refused at once */
	dev = (tuya_device_t *)1;
	check("open, nothing listening: ERR_CONNECT",
	    tuya_open(&dev, "id", "127.0.0.1", "0123456789abcdef",
	        "3.3") == TUYA_ERR_CONNECT);
	check("open, failed: *out NULL", dev == NULL);
}

static void
test_initial_state(void)
{
	tuya_device_t *dev;
	if (tuya_new(&dev, "3.3") != TUYA_OK) {
		printf("  SKIP: could not create device\n");
		return;
	}
	check("initial session state is INVALID",
	      tuya_session(dev) == TUYA_SESSION_INVALID);
	check("initial socket state is DISCONNECTED",
	      tuya_socket(dev) == TUYA_SOCK_DISCONNECTED);
	check("no socket initially", tuya_fd(dev) == -1);
	check("errno OK", tuya_errno(dev) == TUYA_OK);
	check("device22 off", !tuya_is_device22(dev));
	tuya_set_device22(dev, "{\"101\":null}");
	check("device22 on", tuya_is_device22(dev));
	tuya_set_device22(dev, NULL);
	check("device22 off again", !tuya_is_device22(dev));
	tuya_free(dev);
}

static void
test_credentials(void)
{
	tuya_device_t *dev;
	if (tuya_new(&dev, "3.3") != TUYA_OK) {
		printf("  SKIP: could not create device\n");
		return;
	}

	/* No credentials initially */
	{
		int rc;
		const char *s;

		s = str_of(tuya_device_id, dev, &rc);
		check("device_id initially absent, \"\"", rc == TUYA_ERR_ABSENT && s && !*s);
		s = str_of(tuya_local_key, dev, &rc);
		check("local_key initially absent, \"\"", rc == TUYA_ERR_ABSENT && s && !*s);
		s = str_of(tuya_host, dev, &rc);
		check("host initially absent, \"\"", rc == TUYA_ERR_ABSENT && s && !*s);
	}

	/* a local key is an AES-128 key: 16 characters */
	check("set returns OK",
	      tuya_set_credentials(dev, "test_dev_id", "test_local_key16") == TUYA_OK);
	check("device_id set correctly",
	      strcmp(str_of(tuya_device_id, dev, NULL), "test_dev_id") == 0);
	check("local_key set correctly",
	      strcmp(str_of(tuya_local_key, dev, NULL), "test_local_key16") == 0);

	tuya_set_credentials(dev, "new_id", "new_key_16_chars");
	check("device_id updated", strcmp(str_of(tuya_device_id, dev, NULL), "new_id") == 0);
	check("local_key updated",
	      strcmp(str_of(tuya_local_key, dev, NULL), "new_key_16_chars") == 0);

	/* Refused, and the credentials kept: a key no device could use, a
	   missing one, an id too long */
	check("a 7-character key refused",
	      tuya_set_credentials(dev, "other", "new_key") == TUYA_ERR_INVAL);
	check("a missing key refused",
	      tuya_set_credentials(dev, "other", NULL) == TUYA_ERR_INVAL);
	check("a 32-character id refused",
	      tuya_set_credentials(dev, "0123456789abcdef0123456789abcdef",
	                           "new_key_16_chars") == TUYA_ERR_INVAL);
	check("errno INVAL", tuya_errno(dev) == TUYA_ERR_INVAL);
	check("device_id kept", strcmp(str_of(tuya_device_id, dev, NULL), "new_id") == 0);
	check("local_key kept",
	      strcmp(str_of(tuya_local_key, dev, NULL), "new_key_16_chars") == 0);

	tuya_free(dev);
}

static void
test_not_connected(void)
{
	tuya_device_t *dev;
	if (tuya_new(&dev, "3.3") != TUYA_OK) {
		printf("  SKIP: could not create device\n");
		return;
	}
	tuya_set_credentials(dev, "test_dev_id", "test_local_key16");
	check("refresh, not connected: ERR_STATE",
	      tuya_refresh(dev) == TUYA_ERR_STATE);
	check("set_bool, not connected: ERR_STATE",
	      tuya_set_bool(dev, 1, 1) == TUYA_ERR_STATE);
	check("set_int, not connected: ERR_STATE",
	      tuya_set_int(dev, 1, 42) == TUYA_ERR_STATE);
	check("set_str, not connected: ERR_STATE",
	      tuya_set_str(dev, 1, "test") == TUYA_ERR_STATE);
	check("set_number, not connected: ERR_STATE",
	      tuya_set_number(dev, 1, "3.14") == TUYA_ERR_STATE);
	check("set_number, text that is no number: INVAL",
	      tuya_set_number(dev, 1, "3,14") == TUYA_ERR_INVAL);
	check("ping, not connected: ERR_STATE",
	      tuya_ping(dev) == TUYA_ERR_STATE);
	check("reconnect without a host: ERR_STATE",
	      tuya_reconnect(dev) == TUYA_ERR_STATE);
	check("no data points", tuya_dp_count(dev) == 0);
	tuya_free(dev);
}

static void
test_retry_settings(void)
{
	tuya_device_t *dev;
	if (tuya_new(&dev, "3.3") != TUYA_OK) {
		printf("  SKIP: could not create device\n");
		return;
	}
	check("default retry limit is 5",
	      tuya_retry_limit(dev) == TUYA_DEFAULT_RETRY_LIMIT);
	check("default retry delay is 100",
	      tuya_retry_delay(dev) == TUYA_DEFAULT_RETRY_DELAY_MS);
	check("set_retry 3 200", tuya_set_retry(dev, 3, 200) == TUYA_OK);
	check("retry limit 3", tuya_retry_limit(dev) == 3);
	check("retry delay 200", tuya_retry_delay(dev) == 200);
	check("set_retry 0 (no retries)", tuya_set_retry(dev, 0, 200) == TUYA_OK);
	check("retry limit 0", tuya_retry_limit(dev) == 0);
	tuya_free(dev);
}

static void
test_null_safety(void)
{
	/* None of these should crash */
	tuya_free(NULL);
	tuya_disconnect(NULL);
	check("set_credentials(NULL): INVAL",
	      tuya_set_credentials(NULL, "id", "key") == TUYA_ERR_INVAL);
	check("connect_port(NULL): INVAL",
	      tuya_connect(NULL, "localhost", 0) == TUYA_ERR_INVAL);
	check("refresh(NULL): INVAL", tuya_refresh(NULL) == TUYA_ERR_INVAL);
	check("reconnect_rc(NULL): INVAL",
	      tuya_reconnect(NULL) == TUYA_ERR_INVAL);
	check("fd(NULL) is -1", tuya_fd(NULL) == -1);
	{
		int rc;
		const char *s = str_of(tuya_device_id, NULL, &rc);

		check("device_id(NULL): STATE and \"\"", rc == TUYA_ERR_STATE && s && !*s);
	}
	check("is_device22(NULL) is false", !tuya_is_device22(NULL));
	check("frame_build(NULL): INVAL",
	      tuya_frame_build(NULL, TUYA_CMD_DP_QUERY, "{}", NULL, 0)
	          == TUYA_ERR_INVAL);
	check("errstr is never NULL", tuya_errstr(12345) != NULL);
	{
		/* a handle with no credentials has no frame codec yet */
		tuya_device_t *d = NULL;
		unsigned char b[64];

		if (tuya_new(&d, "3.3") == TUYA_OK) {
			check("frame_build before credentials: STATE",
			      tuya_frame_build(d, TUYA_CMD_DP_QUERY, NULL, b, (int)sizeof b)
			          == TUYA_ERR_STATE);
			check("frame_decode before credentials: STATE",
			      tuya_frame_decode(d, b, (int)sizeof b) == TUYA_ERR_STATE);
			tuya_free(d);
		}
	}
	check("null safety: no crashes", 1);
}

int
main(void)
{
	printf("seatuya test suite\n");
	printf("==================\n\n");

	printf("version:\n");
	test_version();

	printf("\nnew/free:\n");
	test_new_free();

	printf("\ninitial state:\n");
	test_initial_state();

	printf("\ncredentials:\n");
	test_credentials();

	printf("\nnot connected:\n");
	test_not_connected();

	printf("\nretry settings:\n");
	test_retry_settings();

	printf("\nnull safety:\n");
	test_null_safety();

	printf("\n------------------\n");
	if (failures == 0)
		printf("All tests passed.\n");
	else
		printf("%d test(s) FAILED.\n", failures);

	return failures ? 1 : 0;
}
