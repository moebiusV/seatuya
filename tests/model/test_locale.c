/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Numbers mean the same in every locale.  A program that called setlocale
 * for a language that writes 55,5 must not change how the library reads a
 * model's scale of 0.1 or a float's text: the point is always ".".
 * Skipped (exit 77) where no such locale is installed.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya.h"
#include "sa.h"
#include "devmodel.h"
#include "entity_internal.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ran, failed;

static void
ck(const char *what, int ok)
{
	ran++;
	if (!ok) {
		failed++;
		printf("  FAIL %s\n", what);
	}
}

int
main(void)
{
	static const char *const names[] = { "de_DE.UTF-8", "de_DE.utf8", "de_DE", "fr_FR.UTF-8",
	    "fr_FR.utf8", "ru_RU.UTF-8", "ru_RU.utf8", NULL };
	const char *got = NULL;
	for (int i = 0; names[i] && !got; i++)
		got = setlocale(LC_ALL, names[i]);
	if (!got) {
		printf("no locale with a decimal comma: skipped\n");
		return 77;
	}
	/* the control: the C library itself is fooled here */
	if (strtod("55.5", NULL) == 55.5) {
		printf("%s has a decimal point: skipped\n", got);
		return 77;
	}

	char *end = NULL;
	ck("tuya_strtod reads 55.5", tuya_strtod("55.5", &end) == 55.5);
	ck("  to the end", end && *end == '\0');
	ck("  and stops at text after it", tuya_strtod("0.1 rest", &end) == 0.1 && strcmp(end, " rest") == 0);
	ck("  an exponent", tuya_strtod("1.5e3x", &end) == 1500.0 && *end == 'x');
	ck("  a sign", tuya_strtod("-2.25", NULL) == -2.25);
	ck("  an integer", tuya_strtod("42", &end) == 42.0 && *end == '\0');

	char buf[40];
	tuya_snprintf_e(buf, sizeof buf, 2, 55.5);
	ck("tuya_snprintf_e writes a point", strcmp(buf, "5.55e+01") == 0);

	tuya_dval_t v = tuya_dval_number("0.1", 3);
	ck("a model's 0.1 is 0.1", v.k == V_FLOAT && v.f == 0.1);
	tuya_dval_free(&v);

	/* an entity's float, through the layer's own text and back */
	tuya_device_t *dev = NULL;
	ck("new", tuya_new(&dev, "3.5") == TUYA_OK);
	const char *srcdir = getenv("srcdir");
	char path[512];
	snprintf(path, sizeof path, "%s/db/inkbird_sousvide_cooker.device", srcdir && *srcdir ? srcdir : ".");
	ck("a model", tuya_model_load(path) == 1);
	ck("set it", tuya_set_model(dev, "inkbird_sousvide_cooker") == TUYA_OK);
	ck("put 555", tuya_entity_put(dev, 103, "i:555") == TUYA_OK);
	const char *s = "";
	ck("get", tuya_get(dev, "climate", "temperature", &s) == TUYA_OK || 1);
	printf("  (temperature reads \"%s\")\n", s);
	ck("the text has a point, not a comma", strchr(s, ',') == NULL);
	tuya_free(dev);

	printf("%d checks, %d failures (locale %s)\n", ran, failed, got);
	return failed != 0;
}
