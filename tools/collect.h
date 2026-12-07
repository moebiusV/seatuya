/*
 * collect.h -- the core of seatuya-collect(8): a report checked, and
 * stored under its SHA-256, never over another (collect.c).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef COLLECT_H
#define COLLECT_H

#include <stddef.h>

#include "devmodel.h"

enum { TUYA_COLLECT_MAX = 65536 };   /* the largest model of db/ is under 19 KB */

/*
 * 0 when BODY (N bytes) is a report seatuya-collect takes: UTF-8 without
 * NUL, at most TUYA_COLLECT_MAX bytes, one model of seatuya-device(5) and
 * nothing else, origin cloud, named cloud_PRODUCT for the product it
 * lists, that the catalogue builder accepts.  Its stem and product are
 * put in STEM and PRODUCT.  -1, and why in ERR, when it is not.
 */
int tuya_collect_check(const char *body, size_t n, tuya_sa_t *stem, tuya_sa_t *product,
    tuya_sa_t *err);

/*
 * BODY stored as DIR/reports/SHA256.device (a temporary file in DIR/tmp,
 * linked into place: an existing file is never replaced), and a line
 * appended to DIR/collect.journal.  1 when stored, 0 when the same report
 * was held already, -1 (why in ERR) when it cannot be.
 */
int tuya_collect_store(const char *dir, const char *body, size_t n, const char *stem,
    const char *product, long long now_ms, char sha[65], tuya_sa_t *err);

#endif /* COLLECT_H */
