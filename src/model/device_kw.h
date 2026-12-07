/*
 * device_kw.h -- the keywords of seatuya-device(5), as the parser
 * generated from grammars/seatuya-device.hbnf writes them on its tape
 * (a T_KW word holds one of these), and as devfile.c reads them.
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef DEVICE_KW_H
#define DEVICE_KW_H

enum device_kw {
	K_NONE = 0,
	K_MODEL, K_AMEND, K_NAME, K_ORIGIN, K_CHECKSUM, K_LEGACY,
	K_PRODUCT, K_MANUFACTURER, K_MODEL_ID,
	K_ENTITY, K_CLASS, K_CATEGORY, K_TRANSLATION, K_TONLY, K_PLACEHOLDER,
	K_HIDDEN, K_UNAVAILABLE, K_DEPRECATED, K_MODE, K_BOX, K_SLIDER,
	K_DP, K_UNIT, K_OPTIONAL, K_READONLY, K_PERSIST, K_SENSITIVE, K_FORCE,
	K_RANGE, K_MASK, K_MASK_SIGNED, K_LITTLE, K_BYTES, K_PRECISION, K_FIELD,
	K_MAP, K_CONDITION, K_RAW, K_VALUE, K_SCALE, K_STEP, K_INVERT,
	K_REDIRECT, K_INVALID, K_DEFAULT, K_TARGET_RANGE, K_CONSTRAINT,
	K_AVAILABLE, K_MIRROR, K_SOURCE, K_ICON, K_ICON_PRIORITY,
	K_COUNT
};

#endif /* DEVICE_KW_H */
