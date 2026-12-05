/*
 * example.m -- the Objective-C binding, read-only: the device [sousvide]
 * of seatuya.conf, its data points, and nothing written.
 *
 *   gcc $(gnustep-config --objc-flags) Seatuya.m example.m -o example \
 *       $(gnustep-config --base-libs) -lseatuya
 *
 * Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
 */
#import "Seatuya.h"

#include <stdio.h>

int
main(void)
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	NSError *err = nil;
	SeatuyaDevice *d;
	NSDictionary *dps;
	NSArray *keys;
	NSUInteger i;

	printf("seatuya %s\n", [SeatuyaVersion() UTF8String]);
	d = [SeatuyaDevice deviceFromConfig: @"sousvide" path: nil error: &err];
	dps = d ? [d refresh: &err] : nil;
	if (!dps) {
		fprintf(stderr, "example: %s\n", [[err localizedDescription] UTF8String]);
		[pool release];
		return 1;
	}
	printf("device %s at %s, protocol %s\n", [[d deviceId] UTF8String], [[d host] UTF8String],
	    [[d protocolName] UTF8String]);
	keys = [[dps allKeys] sortedArrayUsingSelector: @selector(compare:)];
	for (i = 0; i < [keys count]; i++) {
		id k = [keys objectAtIndex: i];
		printf("dp %s = %s\n", [[k description] UTF8String],
		    [[[dps objectForKey: k] description] UTF8String]);
	}
	[d close];
	[pool release];
	return 0;
}
