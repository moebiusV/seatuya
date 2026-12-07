#!/bin/sh
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
# cloud2dev(1) offline: a saved thing model to a .device file, byte for byte what
# tests/cloud/isv300w.device holds; a bad product is refused; no arguments is a usage error.
bin=${CLOUD2DEV:-../cloud2dev} data=${CLOUD_DATA:-cloud}
tmp=$(mktemp -d) || exit 1
trap 'rm -r "$tmp"' EXIT
fail=0
"$bin" -f "$data/isv300w-thing-model.json" -p zztestisv300w01 -n ISV-300W -o "$tmp/out.device" || fail=1
cmp -s "$tmp/out.device" "$data/isv300w.device" || { echo 'FAIL: the .device differs'; fail=1; }
"$bin" -f "$data/isv300w-thing-model.json" -p 'a/b' > /dev/null 2>&1 && { echo 'FAIL: a bad product id was taken'; fail=1; }
"$bin" > /dev/null 2>&1
[ $? -eq 2 ] || { echo 'FAIL: no arguments is not a usage error'; fail=1; }
[ $fail -eq 0 ] && echo 'cloud2dev: ok'
exit $fail
