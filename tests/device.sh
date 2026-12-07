#! /bin/sh
# tests/device.sh -- devfmt(1) and seatuya-device(5), for make check.
#   every.device: every statement; its canonical form is a fixed point, and the
#     canonical form of the canonical form is itself;
#   bad-*.device: each must be refused, with the message in its first line.
# Run from the top of the build tree: sh tests/device.sh
set -u
dir=${DEVDIR:-tests/device}
devfmt=${DEVFMT:-tools/devfmt}
tmp=test_devfmt.d   # in the build directory: make check touches nothing outside it
mkdir -p "$tmp" || exit 1
cleanup() { rm -f "$tmp/c1.device" "$tmp/c2.device" "$tmp/err" "$tmp/s.device" "$tmp/e.device"; rmdir "$tmp"; }
trap cleanup EXIT
fail=0 n=0

n=$((n + 1))
if "$devfmt" "$dir/every.device" > "$tmp/c1.device" &&
   "$devfmt" "$tmp/c1.device" > "$tmp/c2.device" &&
   cmp -s "$tmp/c1.device" "$tmp/c2.device" &&
   "$devfmt" -c "$tmp/c1.device" > /dev/null; then :
else echo "FAIL: every.device does not reach a fixed point"; fail=1
fi

n=$((n + 1))
if cmp -s "$tmp/c1.device" "$dir/every.canon"; then :
else echo "FAIL: every.device's canonical form differs from every.canon"; diff "$dir/every.canon" "$tmp/c1.device" | head; fail=1
fi

for f in "$dir"/bad-*.device; do
	n=$((n + 1))
	want=$(sed -n '1s/^# want: //p' "$f")
	if "$devfmt" "$f" > /dev/null 2> "$tmp/err"; then
		echo "FAIL: $f was accepted"; fail=1
	elif ! grep -qF -- "$want" "$tmp/err"; then
		echo "FAIL: $f: wanted \"$want\", got: $(head -n 1 "$tmp/err")"; fail=1
	fi
done

# checksums: as written "unchanged"; one byte changed, "edited"; devfmt -w keeps it "edited"
n=$((n + 1))
cp "$dir/checksum.device" "$tmp/s.device"
s1=$("$devfmt" -s "$tmp/s.device")
sed 's/"Sous vide"/"Sous-vide"/' "$tmp/s.device" > "$tmp/e.device"
s2=$("$devfmt" -s "$tmp/e.device")
"$devfmt" -w "$tmp/e.device"
s3=$("$devfmt" -s "$tmp/e.device")
case "$s1|$s2|$s3" in
*": unchanged|"*": edited|"*": edited") ;;
*) echo "FAIL: checksums: $s1 | $s2 | $s3"; fail=1 ;;
esac

[ $fail = 0 ] && echo "$n checks passed"
exit $fail
