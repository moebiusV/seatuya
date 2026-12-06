/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * fuzz_api.c -- a libFuzzer target for the parser of api/seatuya.api, the
 * one that genapi reads the description with (POLICIES 6.7): the bytes are
 * handed to api_walk as the text of a description.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "api.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	struct api a;
	char *text = malloc(size + 1);

	if (!text)
		return 0;
	memcpy(text, data, size);
	text[size] = 0;
	memset(&a, 0, sizeof a);
	(void)api_walk(&a, "fuzz.api", text);
	api_free(&a);
	free(text);
	return 0;
}
