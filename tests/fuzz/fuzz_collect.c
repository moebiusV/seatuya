/*
 * fuzz_collect.c -- a libFuzzer target: seatuya-collect's check of what a
 * stranger posts (collect.c: UTF-8, the .device parser, the builder).
 * make fuzz builds it with clang; run it as  ./fuzz_collect -max_total_time=60 tests/cloud
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "collect.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	tuya_sa_t stem = { 0 }, product = { 0 }, err = { 0 };
	tuya_collect_check((const char *)data, size, &stem, &product, &err);
	tuya_sa_free(&stem);
	tuya_sa_free(&product);
	tuya_sa_free(&err);
	return 0;
}
