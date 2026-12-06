/* Copyright (c) 2026 David Walther.  ISC licence: see COPYING. */
/*
 * Seatuya.h -- the Objective-C binding of libseatuya: Foundation classes
 * over the C API.  Objective-C is C, so the raw layer is seatuya.h itself
 * (generated from api/seatuya.api), and every C call stays open to the
 * caller through -handle.  Written for GNUstep with GCC's runtime (no ARC,
 * no blocks: retain and release as Cocoa always did); Apple's Foundation
 * takes it as well.
 *
 *     NSError *err = nil;
 *     SeatuyaDevice *d = [SeatuyaDevice deviceWithId: devId host: @"192.168.1.50"
 *                             localKey: key version: @"3.5" error: &err];
 *     NSDictionary *dps = [d refresh: &err];      // 1 => YES, 2 => 450 ...
 *     [d setBool: YES forDp: 1 error: &err];        // one data point
 *     [d write: values error: &err];                // several, in one frame
 *     [d close];
 *
 * (GCC has no @YES or @{...} literals: make the dictionary of writes with
 * NSNumber's numberWithBool:, numberWithInt: and numberWithDouble:.)
 *
 * A call that can fail returns NO or nil and sets *error (when error is
 * not NULL) to an NSError in SeatuyaErrorDomain whose code is the
 * TUYA_ERR_* status.  A data point's value is an NSNumber (a bool, an int
 * or a double), an NSString, or a SeatuyaJSON (an object or array).
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#ifndef SEATUYA_OBJC_H
#define SEATUYA_OBJC_H

#import <Foundation/Foundation.h>

#include <seatuya/seatuya.h>

/** the NSError domain of a failed call: its code is a TUYA_ERR_* status */
extern NSString *const SeatuyaErrorDomain;

/** the library's version, @"0.2.0" */
NSString *SeatuyaVersion(void);

/** a data point's value that is an object or array, as its text */
@interface SeatuyaJSON : NSObject
{
	NSString *text;
}
+ (instancetype)jsonWithText: (NSString *)text;
- (NSString *)text;
@end

@class SeatuyaDevice;

/** told of each frame a device sends or receives */
@protocol SeatuyaTracer
- (void)seatuyaDevice: (SeatuyaDevice *)device sent: (BOOL)sent frame: (NSData *)frame;
@end

/** one device; -close (or its release) frees it */
@interface SeatuyaDevice : NSObject
{
	tuya_device_t *h;
	id<SeatuyaTracer> tracer;
}

/** a device, connected to HOST in protocol VERSION */
+ (instancetype)deviceWithId: (NSString *)deviceId host: (NSString *)host
    localKey: (NSString *)localKey version: (NSString *)version error: (NSError **)error;
/** the same, with a port (0: the protocol's), a timeout (-1: the default),
    and whether to connect */
+ (instancetype)deviceWithId: (NSString *)deviceId host: (NSString *)host
    localKey: (NSString *)localKey version: (NSString *)version port: (int)port
    timeoutMs: (int)timeoutMs connect: (BOOL)connect error: (NSError **)error;
/** the device [NAME] of seatuya.conf at PATH (nil: the usual place) */
+ (instancetype)deviceFromConfig: (NSString *)name path: (NSString *)path error: (NSError **)error;

/** frees the device; it may be sent more than once */
- (void)close;
/** the C handle, for any call of seatuya.h; NULL once closed */
- (tuya_device_t *)handle;

- (BOOL)reconnect: (NSError **)error;
- (void)disconnect;
- (NSString *)deviceId;
- (NSString *)host;
/** the protocol's name, @"3.5" */
- (NSString *)protocolName;
/** the session's state, a TUYA_SESSION_* value */
- (int)session;
- (BOOL)isConnected;
- (BOOL)isEstablished;

/** asks the device for its data points: number to value, or nil */
- (NSDictionary *)refresh: (NSError **)error;
/** the data points the last exchange left */
- (NSDictionary *)dps;
/** one data point's value, or nil when the device has none */
- (id)valueForDp: (int)dp;

/** writes number to value in one frame, in the order of the numbers: an
    NSNumber made from a BOOL is a bool, one from a double a number, any
    other an int; an NSString or a SeatuyaJSON its text */
- (BOOL)write: (NSDictionary *)values error: (NSError **)error;
- (BOOL)setBool: (BOOL)value forDp: (int)dp error: (NSError **)error;
- (BOOL)setInt: (int)value forDp: (int)dp error: (NSError **)error;
- (BOOL)setDouble: (double)value forDp: (int)dp error: (NSError **)error;
- (BOOL)setString: (NSString *)value forDp: (int)dp error: (NSError **)error;

/** sends a heartbeat and waits for its answer */
- (BOOL)ping: (NSError **)error;
/** the last answer as the device sent it, or nil */
- (NSString *)statusJSON;

/** an encrypted frame for CMD (a TUYA_CMD_* value), with PAYLOAD (nil:
    the command's own) */
- (NSData *)frameBuild: (int)cmd payload: (NSString *)payload error: (NSError **)error;
/** decrypts a received frame and keeps its data points */
- (BOOL)frameDecode: (NSData *)frame error: (NSError **)error;
/** sends bytes as they are */
- (BOOL)sendRaw: (NSData *)bytes error: (NSError **)error;
/** receives one whole frame, of MINSIZE bytes at least */
- (NSData *)recvFrame: (int)minsize error: (NSError **)error;

/** told of every frame; nil stops it.  Not retained, as delegates are not. */
- (void)setTracer: (id<SeatuyaTracer>)tracer;
- (id<SeatuyaTracer>)tracer;
@end

/** seatuya.conf (seatuya.conf(5)), or a tinytuya.json; -close (or its
    release) frees it */
@interface SeatuyaConfig : NSObject
{
	tuya_conf_t *c;
}
/** the file at PATH (nil: the usual place) */
+ (instancetype)configWithPath: (NSString *)path error: (NSError **)error;
+ (instancetype)tinytuyaWithPath: (NSString *)path error: (NSError **)error;
/** KEY in [TABLE] (nil: tinytuya.json's top level), or nil */
- (NSString *)valueForTable: (NSString *)table key: (NSString *)key;
/** frees it; it may be sent more than once */
- (void)close;
@end

#endif /* SEATUYA_OBJC_H */
