/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * The protocol overlay (src/core/overlay.c): lookup and its precedence, the
 * defaults on a miss, the poll list, and what applying a row does to a
 * handle.  From seatuya2's test_overlay.c, on the status-code API.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_core.h"
#include "overlay.h"

#include <stdio.h>
#include <string.h>

static int ran = 0, fails = 0;

static void
ck(const char *name, int ok)
{
	ran++;
	if (!ok) {
		fails++;
		printf("  FAIL %s\n", name);
	} else
		printf("  ok   %s\n", name);
}

static void
ci(const char *name, long got, long want)
{
	ran++;
	if (got != want) {
		fails++;
		printf("  FAIL %-42s got %ld want %ld\n", name, got, want);
	} else
		printf("  ok   %-42s %ld\n", name, got);
}

int
main(void)
{
	tuya_overlay_t ov;
	uint16_t dps[32];
	int n;

	printf("table\n");
	ck("table non-empty", tuya_overlay_count() > 0);

	printf("\nlookup by product id\n");
	ci("hit", tuya_overlay_lookup(NULL, "ljrmmds82n6kln4u", NULL, &ov), TUYA_OK);
	ck("ISV-300W is 3.5", strcmp(ov.version, "3.5") == 0);
	ci("no device22 on this device", ov.device22, 0);
	ci("matched by product", ov.kind, TUYA_OVERLAY_PRODUCT);

	printf("\nlookup by config stem\n");
	ci("hit", tuya_overlay_lookup(NULL, NULL, "inkbird_sousvide_cooker", &ov), TUYA_OK);
	ck("version", strcmp(ov.version, "3.5") == 0);
	ci("matched by config", ov.kind, TUYA_OVERLAY_CONFIG);

	printf("\nprecedence\n");
	ci("product beats config",
	    tuya_overlay_lookup(NULL, "ljrmmds82n6kln4u", "inkbird_sousvide_cooker", &ov), TUYA_OK);
	ci("product won", ov.kind, TUYA_OVERLAY_PRODUCT);

	printf("\na miss leaves usable defaults\n");
	ci("miss reported", tuya_overlay_lookup("nope", "nope", "nope", &ov), TUYA_ERR_ABSENT);
	ck("default version", strcmp(ov.version, "3.3") == 0);
	ci("default device22 off", ov.device22, 0);
	ck("no bogus match key", ov.matched == NULL);
	ci("all NULL is a miss, not a crash", tuya_overlay_lookup(NULL, NULL, NULL, &ov), TUYA_ERR_ABSENT);
	ci("no out is refused", tuya_overlay_lookup(NULL, NULL, NULL, NULL), TUYA_ERR_INVAL);

	printf("\nprotocol strings\n");
	{
		enum tuya_protocol p;
		ci("3.5", tuya_protocol_parse("3.5", &p), TUYA_OK);
		ci("  is V35", p, TUYA_PROTO_V35);
		ci("3.22 is not a wire version", tuya_protocol_parse("3.22", &p), TUYA_ERR_INVAL);
		ci("no +dev22 smooshing", tuya_protocol_parse("3.5+dev22", &p), TUYA_ERR_INVAL);
		ci("junk", tuya_protocol_parse("9.9", &p), TUYA_ERR_INVAL);
	}

	printf("\ndps list parsing\n");
	n = tuya_overlay_parse_dps("101,102,103", dps, 32);
	ci("count", n, 3);
	ci("first", dps[0], 101);
	ci("last", dps[2], 103);
	ci("spaces tolerated", tuya_overlay_parse_dps(" 1 , 2 ,3 ", dps, 32), 3);
	ci("empty", tuya_overlay_parse_dps("", dps, 32), 0);
	ci("null", tuya_overlay_parse_dps(NULL, dps, 32), 0);
	ci("junk rejected", tuya_overlay_parse_dps("1,abc", dps, 32), TUYA_ERR_INVAL);
	ci("overflow rejected", tuya_overlay_parse_dps("1,2,3,4", dps, 2), TUYA_ERR_NOSPACE);
	ci("out of range rejected", tuya_overlay_parse_dps("70000", dps, 32), TUYA_ERR_INVAL);
	n = tuya_overlay_parse_dps(tuya_overlay_default_poll, dps, 32);
	ci("the fallback probe set parses", n, 8);

	printf("\napply to a handle\n");
	{
		tuya_device_t *d = NULL;
		ci("new", tuya_new(&d, "3.1"), TUYA_OK);
		tuya_set_credentials(d, "bfa1b2c3d4e5f60718293a", "0123456789abcdef");
		ci("apply", tuya_overlay_apply(d, "ljrmmds82n6kln4u", NULL), TUYA_OK);
		ci("protocol switched to 3.5", tuya_protocol(d), TUYA_PROTO_V35);
		ci("a miss applies the defaults", tuya_overlay_apply(d, "nope", NULL), TUYA_ERR_ABSENT);
		ci("  protocol back to 3.3", tuya_protocol(d), TUYA_PROTO_V33);
		ci("no handle", tuya_overlay_apply(NULL, NULL, NULL), TUYA_ERR_STATE);
		tuya_free(d);
	}
	printf("\n%d checks, %d failures\n", ran, fails);
	return fails != 0;
}
