#! /bin/sh
# run.sh -- seatuya-collect(8) as a web server runs it (CGI: the request in the environment,
# the body on the standard input), in a new directory under test_collect.d, which this script
# never deletes: make clean does.
#     sh tests/collect/run.sh ./seatuya-collect
src=${REPORT_SRC:-tests}
prog=$1
mkdir -p test_collect.d || exit 2
t=$(mktemp -d test_collect.d/run.XXXXXX) || exit 2
t=$(cd "$t" && pwd)
export SEATUYA_COLLECT_DIR="$t/store"
n=0 bad=0
ck() {   # ck WHAT COMMAND...
	what=$1
	shift
	n=$((n + 1))
	if "$@" >/dev/null 2>&1; then echo "  ok   $what"; else echo "  FAIL $what"; bad=$((bad + 1)); fi
}
# post FILE [METHOD [TYPE [LENGTH]]]: the answer in $t/out
post() {
	len=${4-$(wc -c < "$1" | tr -d ' ')}
	REQUEST_METHOD=${2:-POST} CONTENT_TYPE=${3:-text/plain; charset=utf-8} CONTENT_LENGTH=$len \
	    "$prog" < "$1" > "$t/out" 2> "$t/err"
}
status() { head -n 1 "$t/out" | grep -q "^Status: $1 "; }
sha() { if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1; else sha256 -q "$1"; fi; }

# a report as tuya_report_make writes it
{ printf '# a report to seatuya: a model it does not know, sent on the user'"'"'s yes\n'
  printf '# seatuya 0.3.0\n# category mzj\n'
  cat $src/cloud/isv300w.device; } > "$t/report"
h=$(sha "$t/report")

post "$t/report"
ck "a report: 201" status 201
ck "  stored under its SHA-256" cmp "$t/report" "$t/store/reports/$h.device"
ck "  named in the answer" grep -q "stored $h" "$t/out"
ck "  a line of the journal" grep -q "\"event\":\"stored\",\"sha256\":\"$h\",\"before\":\"absent\",\"after\":\"stored\",\"bytes\":$(wc -c < "$t/report" | tr -d ' '),\"stem\":\"cloud_zztestisv300w01\",\"product\":\"zztestisv300w01\"}" "$t/store/collect.journal"
ck "  no temporary file left" sh -c "[ -z \"\$(ls -A '$t/store/tmp')\" ]"
post "$t/report"
ck "the same again: 200" status 200
ck "  journalled, not stored twice" sh -c "[ \$(wc -l < '$t/store/collect.journal') -eq 2 ] && [ \$(ls '$t/store/reports' | wc -l) -eq 1 ] && grep -q '\"event\":\"sent again\"' '$t/store/collect.journal'"

post "$t/report" GET
ck "GET: 405" status 405
post "$t/report" POST text/plain ""
ck "no length: 411" status 411
post "$t/report" POST text/plain 70000
ck "too long: 413, and nothing read" status 413
post "$t/report" POST application/json
ck "not text/plain: 415" status 415
post "$t/report" POST "text/plainx"
ck "  not even almost" status 415
post "$t/report" POST text/plain 9999
ck "shorter than its length: 400" status 400

bad_one() {   # bad_one WHAT TEXT
	printf '%s' "$2" > "$t/bad"
	post "$t/bad"
	ck "$1: 400" status 400
}
bad_one "not a .device" "hello"
bad_one "a model of tuya-local" "$(cat $src/../db/inkbird_sousvide_cooker.device)"
bad_one "named for another product" "$(sed 's/^model cloud_zztestisv300w01/model cloud_other/' $src/cloud/isv300w.device)"
bad_one "two models" "$(cat $src/cloud/isv300w.device; sed 's/zztestisv300w01/zzother/g' $src/cloud/isv300w.device)"
bad_one "an amend" "$(cat $src/cloud/isv300w.device; printf 'amend cloud_zztestisv300w01 {\n}\n')"
bad_one "no entity" "$(printf 'model cloud_zz {\n\torigin cloud\n\tproduct zz\n}\n')"
printf 'model cloud_zz {\n\torigin cloud\n\tname "\377"\n}\n' > "$t/bad"
post "$t/bad"
ck "not UTF-8: 400" status 400
ck "the refused: nothing stored, nothing journalled" sh -c "[ \$(ls '$t/store/reports' | wc -l) -eq 1 ] && [ \$(wc -l < '$t/store/collect.journal') -eq 2 ]"

# twenty reports at once: each stored, each a whole line of the journal
i=0
while [ $i -lt 20 ]; do
	sed "s/zztestisv300w01/zzpar$i/g" "$t/report" > "$t/par$i"
	REQUEST_METHOD=POST CONTENT_TYPE=text/plain CONTENT_LENGTH=$(wc -c < "$t/par$i" | tr -d ' ') \
	    "$prog" < "$t/par$i" > "$t/par$i.out" 2>&1 &
	i=$((i + 1))
done
wait
ck "twenty at once: all stored" sh -c "[ \$(cat '$t'/par*.out | grep -c '^Status: 201 ') -eq 20 ] && [ \$(ls '$t/store/reports' | wc -l) -eq 21 ]"
ck "  the journal: 22 whole lines" sh -c "[ \$(wc -l < '$t/store/collect.journal') -eq 22 ] && [ \$(grep -c '^{\"t\":.*}\$' '$t/store/collect.journal') -eq 22 ]"

SEATUYA_COLLECT_DIR=/nonexistent/x/y post "$t/report"
ck "a store it cannot make: 500" status 500
ck "  the why to the server's log, not to the sender" sh -c "grep -q nonexistent '$t/err' && ! grep -q nonexistent '$t/out'"
echo "$n checks, $bad failures"
[ "$bad" -eq 0 ]
