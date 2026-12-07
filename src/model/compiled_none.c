/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * compiled_none.c -- the list of models compiled in, when none is: the
 * library by itself holds no models and reads .device files at run time.
 * A program that links libseatuya_catalog.a first gets the list gencat
 * wrote (catalog.d/registry.c) instead: that archive holds model.o too, so
 * the linker never takes this one.
 */
#include "config.h"   /* first: the feature-test macros configure chose */
#include "seatuya_catalog.h"

const tuya_cat_device_t *const tuya_cat_compiled[] = { 0 };
