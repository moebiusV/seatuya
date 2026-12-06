/*
 * Seatuya.m -- the Objective-C binding of libseatuya (Seatuya.h).
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#import "Seatuya.h"

#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

NSString *const SeatuyaErrorDomain = @"SeatuyaErrorDomain";

NSString *
SeatuyaVersion(void)
{
	return [NSString stringWithUTF8String: tuya_version()];
}

/* NO, with *ERROR made from RC (when ERROR is not NULL) */
static BOOL
fail(int rc, NSString *what, NSError **error)
{
	if (error) {
		NSString *msg = [NSString stringWithFormat: @"%@: %s", what, tuya_errstr(rc)];
		*error = [NSError errorWithDomain: SeatuyaErrorDomain code: rc
		    userInfo: [NSDictionary dictionaryWithObject: msg forKey: NSLocalizedDescriptionKey]];
	}
	return NO;
}

/* YES when RC is not negative; else fail */
static BOOL
ok(int rc, NSString *what, NSError **error)
{
	return rc >= 0 ? YES : fail(rc, what, error);
}

/* an NSString from C, nil for NULL */
static NSString *
str(const char *s)
{
	return s ? [NSString stringWithUTF8String: s] : nil;
}

/* an NSString from a getter's out slot: nil unless RC is OK */
static NSString *
got(int rc, const char *s)
{
	return rc == TUYA_OK ? str(s) : nil;
}

/* a finite double as JSON number text in BUF: the shortest of %.15g to
   %.17g that reads back the same, a point in every locale; 0 when X is
   not finite */
static int
number_text(double x, char *buf, size_t n)
{
	const char *dp = localeconv()->decimal_point;
	int prec;
	char *q;

	if (!isfinite(x))
		return 0;
	for (prec = 15; prec <= 17; prec++) {
		snprintf(buf, n, "%.*g", prec, x);
		if (dp[0] != '\0' && dp[1] == '\0' && dp[0] != '.' && (q = strchr(buf, dp[0])))
			*q = '.';
		if (strtod(buf, NULL) == x)
			break;
	}
	return 1;
}

/* a string for C: NULL for nil or @"" */
static const char *
cstr(NSString *s)
{
	return [s length] ? [s UTF8String] : NULL;
}

@implementation SeatuyaJSON
+ (instancetype)jsonWithText: (NSString *)t
{
	SeatuyaJSON *j = [[[self alloc] init] autorelease];
	j->text = [t copy];
	return j;
}
- (NSString *)text
{
	return text;
}
- (NSString *)description
{
	return text;
}
- (BOOL)isEqual: (id)o
{
	return [o isKindOfClass: [SeatuyaJSON class]] && [text isEqual: [o text]];
}
- (NSUInteger)hash
{
	return [text hash];
}
- (void)dealloc
{
	[text release];
	[super dealloc];
}
@end

/* the C callback: the device's tracer, with the frame copied */
static void
trampoline(void *ctx, int tx, const unsigned char *buf, int len)
{
	SeatuyaDevice *d = (SeatuyaDevice *)ctx;
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	NSData *frame = [NSData dataWithBytes: buf length: buf && len > 0 ? (NSUInteger)len : 0];

	@try {
		[[d tracer] seatuyaDevice: d sent: tx != 0 frame: frame];
	}
	@catch (NSException *e) {
		/* an exception in the tracer goes no further */
	}
	[pool release];
}

@implementation SeatuyaDevice

+ (instancetype)deviceWithId: (NSString *)deviceId host: (NSString *)host
    localKey: (NSString *)localKey version: (NSString *)version error: (NSError **)error
{
	return [self deviceWithId: deviceId host: host localKey: localKey version: version
	    port: 0 timeoutMs: -1 connect: YES error: error];
}

+ (instancetype)deviceWithId: (NSString *)deviceId host: (NSString *)host
    localKey: (NSString *)localKey version: (NSString *)version port: (int)port
    timeoutMs: (int)timeoutMs connect: (BOOL)connect error: (NSError **)error
{
	SeatuyaDevice *d = [[[self alloc] init] autorelease];
	int rc = tuya_new(&d->h, cstr(version));

	if (rc < 0) {
		fail(rc, [NSString stringWithFormat: @"tuya_new \"%@\"", version], error);
		return nil;
	}
	if (!ok(tuya_set_credentials(d->h, cstr(deviceId), cstr(localKey)), @"credentials", error)
	    || (timeoutMs >= 0 && !ok(tuya_set_timeout(d->h, timeoutMs), @"timeout", error))
	    || (connect && !ok(tuya_connect(d->h, cstr(host), port),
		[NSString stringWithFormat: @"connect %@", host], error))) {
		[d close];
		return nil;
	}
	return d;
}

+ (instancetype)deviceFromConfig: (NSString *)name path: (NSString *)path error: (NSError **)error
{
	SeatuyaConfig *c = [SeatuyaConfig configWithPath: path error: error];
	NSString *devId, *ip, *key, *ver;

	if (!c)
		return nil;
	devId = [c valueForTable: name key: @"device_id"];
	ip = [c valueForTable: name key: @"ip"];
	key = [c valueForTable: name key: @"local_key"];
	ver = [c valueForTable: name key: @"version"];
	[c close];
	if (!devId || !ip || !key) {
		fail(TUYA_ERR_INVAL, [NSString stringWithFormat: @"[%@] lacks device_id, ip or local_key",
		    name], error);
		return nil;
	}
	return [self deviceWithId: devId host: ip localKey: key version: ver ? ver : @"3.3"
	    error: error];
}

- (void)close
{
	if (h) {
		tuya_set_trace(h, NULL, NULL);
		tuya_free(h);
		h = NULL;
	}
	tracer = nil;
}

- (void)dealloc
{
	[self close];
	[super dealloc];
}

- (tuya_device_t *)handle
{
	return h;
}

/* YES when the device is open; else fail with TUYA_ERR_STATE */
- (BOOL)open: (NSError **)error
{
	return h ? YES : fail(TUYA_ERR_STATE, @"the device is closed", error);
}

- (BOOL)reconnect: (NSError **)error
{
	return [self open: error] && ok(tuya_reconnect(h), @"reconnect", error);
}

- (void)disconnect
{
	if (h)
		tuya_disconnect(h);
}

- (NSString *)deviceId
{
	const char *s = NULL;
	int rc;

	if (!h)
		return nil;
	rc = tuya_device_id(h, &s);
	return got(rc, s);
}

- (NSString *)host
{
	const char *s = NULL;
	int rc;

	if (!h)
		return nil;
	rc = tuya_host(h, &s);
	return got(rc, s);
}

- (NSString *)protocolName
{
	const char *s = NULL;
	int rc;

	if (!h)
		return nil;
	rc = tuya_protocol_name(tuya_protocol(h), &s);
	return got(rc, s);
}

- (int)session
{
	return h ? (int)tuya_session(h) : TUYA_SESSION_INVALID;
}

- (BOOL)isConnected
{
	return h && tuya_fd(h) >= 0;
}

- (BOOL)isEstablished
{
	return [self session] == TUYA_SESSION_ESTABLISHED;
}

/* the value at position I, or nil */
- (id)valueAt: (int)i
{
	int t = tuya_dp_type_at(h, i);

	switch (t) {
	case TUYA_VAL_BOOL:
		return [NSNumber numberWithBool: tuya_dp_int_at(h, i) != 0];
	case TUYA_VAL_INT:
		return [NSNumber numberWithInt: tuya_dp_int_at(h, i)];
	case TUYA_VAL_NUMBER: {
		const char *s = NULL;
		char *end;
		if (tuya_dp_str_at(h, i, &s) != TUYA_OK)
			s = NULL;
		double x = s ? strtod(s, &end) : 0;
		if (s && *s && *end == '\0')
			return [NSNumber numberWithDouble: x];
		return [SeatuyaJSON jsonWithText: str(s)];
	}
	case TUYA_VAL_STR: {
		const char *s = NULL;
		int rc = tuya_dp_str_at(h, i, &s);

		return got(rc, s);
	}
	case TUYA_VAL_JSON: {
		const char *s = NULL;
		int rc = tuya_dp_str_at(h, i, &s);

		return [SeatuyaJSON jsonWithText: got(rc, s)];
	}
	default:
		return nil;
	}
}

- (NSDictionary *)dps
{
	NSMutableDictionary *m = [NSMutableDictionary dictionary];
	int i, n = h ? tuya_dp_count(h) : 0;

	for (i = 0; i < n; i++) {
		id v = [self valueAt: i];
		if (v)
			[m setObject: v forKey: [NSNumber numberWithInt: tuya_dp_id_at(h, i)]];
	}
	return m;
}

- (NSDictionary *)refresh: (NSError **)error
{
	if (![self open: error] || !ok(tuya_refresh(h), @"refresh", error))
		return nil;
	return [self dps];
}

- (id)valueForDp: (int)dp
{
	int i;

	if (!h || dp < 0 || dp > 65535 || (i = tuya_dp_index(h, (uint16_t)dp)) < 0)
		return nil;
	return [self valueAt: i];
}

/* writes V to DP, inside a write */
- (int)put: (id)v dp: (uint16_t)dp
{
	if ([v isKindOfClass: [NSString class]])
		return tuya_write_str(h, dp, [v UTF8String]);
	if ([v isKindOfClass: [SeatuyaJSON class]])
		return tuya_write_str(h, dp, [[v text] UTF8String]);
	if ([v isKindOfClass: [NSNumber class]]) {
		const char *t = [v objCType];
		if (strcmp(t, @encode(BOOL)) == 0 || strcmp(t, "B") == 0)
			return tuya_write_bool(h, dp, [v boolValue] ? 1 : 0);
		if (strcmp(t, @encode(double)) == 0 || strcmp(t, @encode(float)) == 0)
		{
			char buf[64];

			if (!number_text([v doubleValue], buf, sizeof buf))
				return TUYA_ERR_INVAL;
			return tuya_write_number(h, dp, buf);
		}
		return tuya_write_int(h, dp, [v intValue]);
	}
	return TUYA_ERR_INVAL;
}

- (BOOL)write: (NSDictionary *)values error: (NSError **)error
{
	NSArray *keys;
	NSUInteger i;
	int rc;

	if (![self open: error] || !ok(tuya_write_begin(h), @"write", error))
		return NO;
	keys = [[values allKeys] sortedArrayUsingSelector: @selector(compare:)];
	for (i = 0; i < [keys count]; i++) {
		id k = [keys objectAtIndex: i];
		int dp = [k intValue];
		rc = dp < 0 || dp > 65535 ? TUYA_ERR_INVAL : [self put: [values objectForKey: k] dp: (uint16_t)dp];
		if (rc < 0) {
			tuya_write_abort(h);
			return fail(rc, [NSString stringWithFormat: @"dp %d", dp], error);
		}
	}
	return ok(tuya_write_commit(h), @"write", error);
}

- (BOOL)setBool: (BOOL)value forDp: (int)dp error: (NSError **)error
{
	return [self write: [NSDictionary dictionaryWithObject: [NSNumber numberWithBool: value]
	    forKey: [NSNumber numberWithInt: dp]] error: error];
}

- (BOOL)setInt: (int)value forDp: (int)dp error: (NSError **)error
{
	return [self write: [NSDictionary dictionaryWithObject: [NSNumber numberWithInt: value]
	    forKey: [NSNumber numberWithInt: dp]] error: error];
}

- (BOOL)setDouble: (double)value forDp: (int)dp error: (NSError **)error
{
	return [self write: [NSDictionary dictionaryWithObject: [NSNumber numberWithDouble: value]
	    forKey: [NSNumber numberWithInt: dp]] error: error];
}

- (BOOL)setString: (NSString *)value forDp: (int)dp error: (NSError **)error
{
	return [self write: [NSDictionary dictionaryWithObject: value
	    forKey: [NSNumber numberWithInt: dp]] error: error];
}

- (BOOL)ping: (NSError **)error
{
	return [self open: error] && ok(tuya_ping(h), @"ping", error);
}

- (NSString *)statusJSON
{
	const char *s = NULL;
	int rc;

	if (!h)
		return nil;
	rc = tuya_status_json(h, &s);
	return got(rc, s);
}

- (NSData *)frameBuild: (int)cmd payload: (NSString *)payload error: (NSError **)error
{
	unsigned char buf[TUYA_MAX_FRAME];
	int n;

	if (![self open: error])
		return nil;
	n = tuya_frame_build(h, cmd, cstr(payload), buf, (int)sizeof buf);
	if (!ok(n, @"frame_build", error))
		return nil;
	return [NSData dataWithBytes: buf length: (NSUInteger)n];
}

- (BOOL)frameDecode: (NSData *)frame error: (NSError **)error
{
	return [self open: error]
	    && ok(tuya_frame_decode(h, [frame bytes], (int)[frame length]), @"frame_decode", error);
}

- (BOOL)sendRaw: (NSData *)bytes error: (NSError **)error
{
	return [self open: error]
	    && ok(tuya_send(h, [bytes bytes], (int)[bytes length]), @"send_raw", error);
}

- (NSData *)recvFrame: (int)minsize error: (NSError **)error
{
	unsigned char buf[TUYA_MAX_FRAME];
	int n;

	if (![self open: error])
		return nil;
	n = tuya_recv_frame(h, buf, (int)sizeof buf, minsize);
	if (!ok(n, @"recv_frame", error))
		return nil;
	return [NSData dataWithBytes: buf length: (NSUInteger)n];
}

- (void)setTracer: (id<SeatuyaTracer>)t
{
	tracer = t;
	if (h)
		tuya_set_trace(h, t ? trampoline : NULL, t ? (void *)self : NULL);
}

- (id<SeatuyaTracer>)tracer
{
	return tracer;
}

@end

@implementation SeatuyaConfig

+ (instancetype)load: (NSString *)path tinytuya: (BOOL)tt error: (NSError **)error
{
	SeatuyaConfig *k = [[[self alloc] init] autorelease];
	const char *e = NULL;

	k->c = NULL;
	if (tt)
		tuya_conf_load_tinytuya(cstr(path), &k->c);
	else
		tuya_conf_load(cstr(path), &k->c);
	if (!k->c) {
		fail(TUYA_ERR_NOMEM, @"the configuration", error);
		return nil;
	}
	if (tuya_conf_error(k->c, &e) != TUYA_OK) {
		if (error)
			*error = [NSError errorWithDomain: SeatuyaErrorDomain code: TUYA_ERR_INVAL
			    userInfo: [NSDictionary dictionaryWithObject: str(e)
				forKey: NSLocalizedDescriptionKey]];
		[k close];
		return nil;
	}
	return k;
}

+ (instancetype)configWithPath: (NSString *)path error: (NSError **)error
{
	return [self load: path tinytuya: NO error: error];
}

+ (instancetype)tinytuyaWithPath: (NSString *)path error: (NSError **)error
{
	return [self load: path tinytuya: YES error: error];
}

- (NSString *)valueForTable: (NSString *)table key: (NSString *)key
{
	const char *s = NULL;
	int rc;

	if (!c)
		return nil;
	rc = tuya_conf_get(c, cstr(table), [key UTF8String], &s);
	return got(rc, s);
}

- (void)close
{
	if (c)
		tuya_conf_free(c);
	c = NULL;
}

- (void)dealloc
{
	[self close];
	[super dealloc];
}

@end
