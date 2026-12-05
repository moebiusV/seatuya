/*
 * test_objc.m -- the Objective-C binding (bindings/objc) against
 * tests/fakedev: the scenario every binding's test follows.  Built with
 * the binding by tests/bindings.sh (warnings are errors) and run with
 * FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
 * licence: see COPYING.
 */
#import "Seatuya.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static NSString *const KEY = @"0123456789abcdef";
static NSString *const DEV = @"bfa1b2c3d4e5f60718293a";
static NSString *tmp;
static int failed;

static void
check(NSString *name, NSString *got, NSString *want)
{
	if ((got == nil && want == nil) || [got isEqualToString: want])
		printf("PASS: %s\n", [name UTF8String]);
	else {
		printf("FAIL: %s: got [%s], want [%s]\n", [name UTF8String], [[got description] UTF8String],
		    [[want description] UTF8String]);
		failed++;
	}
}

static NSString *
num(int n)
{
	return [NSString stringWithFormat: @"%d", n];
}

static NSString *
yes(BOOL b)
{
	return b ? @"true" : @"false";
}

/* a value as text: true, 450, 2.5, hello */
static NSString *
text(id v)
{
	if ([v isKindOfClass: [NSNumber class]]) {
		const char *t = [v objCType];
		if (strcmp(t, @encode(BOOL)) == 0 || strcmp(t, "B") == 0)
			return yes([v boolValue]);
		if (strcmp(t, @encode(double)) == 0)
			return [NSString stringWithFormat: @"%g", [v doubleValue]];
		return num([v intValue]);
	}
	return [v description];
}

/* data points as "1=false 2=-5 3=hello 4=2.5" */
static NSString *
show(NSDictionary *m)
{
	NSArray *keys = [[m allKeys] sortedArrayUsingSelector: @selector(compare:)];
	NSMutableArray *parts = [NSMutableArray array];
	NSUInteger i;

	for (i = 0; i < [keys count]; i++) {
		id k = [keys objectAtIndex: i];
		[parts addObject: [NSString stringWithFormat: @"%@=%@", k, text([m objectForKey: k])]];
	}
	return [parts componentsJoinedByString: @" "];
}

/* a fakedev, started and ready */
static pid_t
fake(NSString *v, NSString *log)
{
	int fd[2];
	char line[16];
	pid_t pid;
	FILE *fp;

	if (pipe(fd) != 0 || (pid = fork()) < 0)
		abort();
	if (pid == 0) {
		dup2(fd[1], 1);
		close(fd[0]);
		close(fd[1]);
		execl(getenv("FAKEDEV"), "fakedev", "-v", [v UTF8String], "-k", [KEY UTF8String],
		    "-i", [DEV UTF8String], "-l", [log UTF8String], "-t", "60",
		    "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}", (char *)NULL);
		_exit(127);
	}
	close(fd[1]);
	fp = fdopen(fd[0], "r");
	if (!fp || !fgets(line, sizeof line, fp))       /* "ready" */
		abort();
	fclose(fp);
	return pid;
}

static void
stop(pid_t pid)
{
	kill(pid, SIGTERM);
	waitpid(pid, NULL, 0);
}

static NSString *
controls(NSString *log)
{
	NSArray *lines = [[NSString stringWithContentsOfFile: log] componentsSeparatedByString: @"\n"];
	NSMutableArray *got = [NSMutableArray array];
	NSUInteger i;

	for (i = 0; i < [lines count]; i++) {
		NSString *l = [lines objectAtIndex: i];
		NSRange r = [l rangeOfString: @" CONTROL "];
		if (r.location != NSNotFound)
			[got addObject: [[l substringFromIndex: r.location + 1]
			    stringByTrimmingCharactersInSet: [NSCharacterSet whitespaceAndNewlineCharacterSet]]];
	}
	return [got componentsJoinedByString: @"|"];
}

/* opening DEV in VERSION: its error code, or 0 */
static int
openCode(NSString *v)
{
	NSError *err = nil;
	SeatuyaDevice *d = [SeatuyaDevice deviceWithId: DEV host: @"127.0.0.1" localKey: KEY
	    version: v port: 0 timeoutMs: 500 connect: YES error: &err];

	if (d) {
		[d close];
		return 0;
	}
	return (int)[err code];
}

@interface Saw : NSObject <SeatuyaTracer>
{
@public
	NSMutableArray *seen;
}
@end

@implementation Saw
- (void)seatuyaDevice: (SeatuyaDevice *)d sent: (BOOL)sent frame: (NSData *)frame
{
	(void)d;
	[seen addObject: [NSString stringWithFormat: @"%@%@", sent ? @"out" : @"in",
	    [frame length] > 20 ? @" frame" : @""]];
}
@end

int
main(void)
{
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	NSArray *versions = [NSArray arrayWithObjects: @"3.3", @"3.5", nil];
	NSUInteger k;
	NSError *err = nil;
	const char *t = getenv("TMPDIR_BIND");

	tmp = t ? [NSString stringWithUTF8String: t] : @".";
	check(@"version", SeatuyaVersion(), @"0.2.0");
	check(@"enum", [NSString stringWithFormat: @"%d%d", TUYA_ERR_TIMEOUT, TUYA_PROTO_V35], @"-63");
	check(@"errstr", [NSString stringWithUTF8String: tuya_errstr(TUYA_ERR_TIMEOUT)], @"timed out");
	check(@"a bad version", num(openCode(@"9.9")), num(TUYA_ERR_INVAL));

	for (k = 0; k < [versions count]; k++) {
		NSAutoreleasePool *p = [[NSAutoreleasePool alloc] init];
		NSString *v = [versions objectAtIndex: k];
		NSString *log = [NSString stringWithFormat: @"%@/fake-objc-%@.log", tmp, v];
		SeatuyaDevice *d;
		Saw *saw = [[[Saw alloc] init] autorelease];
		NSMutableDictionary *w = [NSMutableDictionary dictionary];
		NSData *frame;
		pid_t f;

		check([v stringByAppendingString: @" refused"], num(openCode(v)), num(TUYA_ERR_CONNECT));
		f = fake(v, log);
		d = [SeatuyaDevice deviceWithId: DEV host: @"127.0.0.1" localKey: KEY version: v error: &err];
		check([v stringByAppendingString: @" opened"], d ? @"yes" : [err localizedDescription], @"yes");
		check([v stringByAppendingString: @" established"], yes([d isEstablished]), @"true");
		check([v stringByAppendingString: @" device_id"], [d deviceId], DEV);
		check([v stringByAppendingString: @" protocol"], [d protocolName], v);
		check([v stringByAppendingString: @" refresh"], show([d refresh: &err]), @"1=false 2=-5 3=hello 4=2.5");
		check([v stringByAppendingString: @" get 3"], text([d valueForDp: 3]), @"hello");
		check([v stringByAppendingString: @" absent"], [d valueForDp: 99], nil);
		[d setBool: YES forDp: 1 error: &err];
		[w setObject: @"world" forKey: [NSNumber numberWithInt: 3]];
		[w setObject: [NSNumber numberWithInt: 450] forKey: [NSNumber numberWithInt: 2]];
		check([v stringByAppendingString: @" write"], yes([d write: w error: &err]), @"true");
		check([v stringByAppendingString: @" after the writes"], show([d refresh: &err]),
		    @"1=true 2=450 3=world 4=2.5");
		saw->seen = [NSMutableArray array];
		[d setTracer: saw];
		[d ping: &err];
		[d setTracer: nil];
		check([v stringByAppendingString: @" trace: the heartbeat out, its answer in"],
		    [saw->seen componentsJoinedByString: @","], @"out frame,in frame");
		[d sendRaw: [d frameBuild: TUYA_CMD_DP_QUERY payload: nil error: &err] error: &err];
		frame = [d recvFrame: 30 error: &err];
		[d frameDecode: frame error: &err];
		check([v stringByAppendingString: @" frames by hand"], text([d valueForDp: 3]), @"world");
		check([v stringByAppendingString: @" status_json"],
		    yes([[d statusJSON] rangeOfString: @"\"world\""].location != NSNotFound), @"true");
		/* the last two writes the device is to receive */
		[d setBool: NO forDp: 1 error: &err];
		[d setInt: 7 forDp: 2 error: &err];
		[d close];
		[d close];
		err = nil;
		check([v stringByAppendingString: @" closed"], yes([d ping: &err]), @"false");
		check([v stringByAppendingString: @" closed: its code"], num((int)[err code]), num(TUYA_ERR_STATE));
		stop(f);
		check([v stringByAppendingString: @" the device received"], controls(log),
		    @"CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7");
		[p release];
	}

	/* the handshake a step at a time, through the raw layer */
	{
		pid_t f = fake(@"3.5", [tmp stringByAppendingString: @"/fake-objc-hs.log"]);
		tuya_device_t *h = NULL;
		unsigned char buf[4096];
		int n;

		check(@"hs new", num(tuya_new(&h, "3.5")), @"0");
		check(@"hs credentials", num(tuya_set_credentials(h, [DEV UTF8String], [KEY UTF8String])), @"0");
		check(@"hs connect_tcp", num(tuya_connect_tcp(h, "127.0.0.1", 0)), @"0");
		check(@"hs session_begin", num(tuya_session_begin(h)), @"0");
		n = tuya_recv_frame(h, buf, (int)sizeof buf, 0);
		check(@"hs answer", yes(n > 0), @"true");
		check(@"hs session_end", num(tuya_session_end(h, buf, n > 0 ? n : 0)), @"0");
		check(@"hs established", num(tuya_session(h)), num(TUYA_SESSION_ESTABLISHED));
		tuya_free(h);
		stop(f);
	}

	/* seatuya.conf */
	{
		NSString *conf = [tmp stringByAppendingString: @"/seatuya-objc.conf"];
		NSString *body = [NSString stringWithFormat:
		    @"[kitchen]\ndevice_id = \"%@\"\nlocal_key = \"%@\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n",
		    DEV, KEY];
		pid_t f;
		SeatuyaDevice *d;
		SeatuyaConfig *c;

		[body writeToFile: conf atomically: YES];
		f = fake(@"3.3", [tmp stringByAppendingString: @"/fake-objc-conf.log"]);
		d = [SeatuyaDevice deviceFromConfig: @"kitchen" path: conf error: &err];
		check(@"conf: from_config", text([[d refresh: &err] objectForKey: [NSNumber numberWithInt: 3]]),
		    @"hello");
		[d close];
		stop(f);
		c = [SeatuyaConfig configWithPath: conf error: &err];
		check(@"conf: get", [c valueForTable: @"kitchen" key: @"version"], @"3.3");
		check(@"conf: absent key", [c valueForTable: @"kitchen" key: @"nothing"], nil);
		[c close];
		[c close];
		check(@"conf: closed", [c valueForTable: @"kitchen" key: @"version"], nil);
		err = nil;
		c = [SeatuyaConfig configWithPath: [tmp stringByAppendingString: @"/absent.conf"] error: &err];
		check(@"conf: absent file", yes(c == nil && err != nil), @"true");
	}

	printf("%d failed\n", failed);
	[pool release];
	return failed != 0;
}
