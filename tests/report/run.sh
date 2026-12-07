#! /bin/sh
# run.sh -- seatuya-report against a fake server (tests/report/fake_https.c), in a temporary
# $XDG_STATE_HOME and $XDG_DATA_HOME: a product it has, one it lacks with no terminal (-n),
# and, when script(1) gives a terminal, the answers no and yes, and a yes sent later.
#     sh tests/report/run.sh ./seatuya-report-fake [./seatuya-collect]
# With seatuya-collect, the report sent is given to it, as a server would.
# Each scenario runs in a new directory under test_report_prog.d, which this script never
# deletes: make clean does.
prog=$1
collect=$2
mkdir -p test_report_prog.d || exit 2
t=$(mktemp -d test_report_prog.d/run.XXXXXX) || exit 2
t=$(cd "$t" && pwd)
printf '{"apiKey":"fakeaccessid00000001","apiSecret":"fakesecret0123456789abcdef012345","apiRegion":"us","apiDeviceID":"fakedevice0000000001"}' > "$t/tt.json"
n=0 bad=0
ck() {   # ck WHAT COMMAND...
	what=$1
	shift
	n=$((n + 1))
	if "$@" >/dev/null 2>&1; then echo "  ok   $what"; else echo "  FAIL $what"; bad=$((bad + 1)); fi
}
# a new state and data directory for the next scenario
fresh() {
	s=$(mktemp -d "$t/s.XXXXXX") || exit 2
	export XDG_STATE_HOME="$s/state" XDG_DATA_HOME="$s/data" XDG_DATA_DIRS=/nonexistent
	dev="$s/data/seatuya/devices/cloud_zztestisv300w01.device"
	journal="$s/state/seatuya/report.journal"
}
run() { "$prog" -c "$t/tt.json" "$@" > "$t/out" 2>&1 < /dev/null; }
asked() { printf '%s\n' "$1" | script -qec "$prog -c $t/tt.json $2" /dev/null > "$t/out" 2>&1; }

fresh
# the run-time models (db/) found by XDG_DATA_DIRS: one file of the database stands for "seatuya has it"
mkdir -p "$s/dirs/seatuya/devices" && cp "${REPORT_SRC:-tests}/../db/inkbird_sousvide_cooker.device" "$s/dirs/seatuya/devices/"
ck "a product seatuya has: known" sh -c "XDG_DATA_DIRS='$s/dirs' FAKE_PRODUCT=ljrmmds82n6kln4u '$prog' -c '$t/tt.json' </dev/null | grep -c 'ljrmmds82n6kln4u is known' | grep -qx 2"
ck "  nothing installed" test ! -e "$s/data/seatuya/devices"
fresh
run -n
ck "-n: the model installed" test -s "$dev"
ck "  not asked, nothing recorded" test ! -e "$journal"
ck "  no secret in the model" sh -c "! grep -q 'fakedevice\|fakelocalkey\|192.168\|fakeuid\|Kitchen' '$dev'"
if command -v script >/dev/null 2>&1; then
	asked n ""
	ck "then asked, with a terminal" grep -q 'Send it to help make seatuya better' "$t/out"
	ck "  no: recorded" grep -q '"event":"no","before":"unasked","after":"declined"' "$journal"
	ck "  nothing sent" sh -c "! grep -q 'fake server' '$t/out'"
	asked y ""
	ck "  not asked again" sh -c "! grep -q 'Send it' '$t/out'"
	fresh
	asked y fakedevice0000000001
	ck "yes, with no address: kept" grep -q 'is kept, to send' "$t/out"
	ck "  recorded" grep -q '"after":"accepted"' "$journal"
	FAKE_POST_FILE="$t/posted" run -u https://reports.example.org/seatuya
	ck "  sent later, to an address" grep -q 'got a report' "$t/out"
	if [ -n "$collect" ]; then
		REQUEST_METHOD=POST CONTENT_TYPE='text/plain; charset=utf-8' \
		    CONTENT_LENGTH=$(wc -c < "$t/posted" | tr -d ' ') SEATUYA_COLLECT_DIR="$t/collected" \
		    "$collect" < "$t/posted" > "$t/collect.out" 2>&1
		ck "  and seatuya-collect takes what was sent" grep -q '^Status: 201 ' "$t/collect.out"
	fi
	ck "  recorded" grep -q '"event":"sent","before":"accepted","after":"sent"' "$journal"
	run -u https://reports.example.org/seatuya
	ck "  sent once" sh -c "! grep -q 'got a report' '$t/out'"
else
	echo "  (no script(1): the questions are not tried)"
fi
echo "$n checks, $bad failures"
[ "$bad" -eq 0 ]
