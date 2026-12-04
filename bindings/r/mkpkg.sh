#!/bin/sh
# mkpkg.sh -m 'NAME <ADDRESS>' DIR -- lay out the R package seatuya in
# DIR from the files beside this script (they stay where v1 had them), for
#   R CMD INSTALL DIR      or      R CMD build DIR
# R will not install a package whose maintainer has no mail address, and
# none is kept in the source: -m gives the one to write into DESCRIPTION.
# Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
set -e
usage() { echo "usage: $0 -m 'NAME <ADDRESS>' DIR" >&2; exit 2; }
maint=
while getopts m: f; do
	case $f in
	m) maint=$OPTARG ;;
	*) usage ;;
	esac
done
shift $((OPTIND - 1))
[ $# -eq 1 ] && [ -n "$maint" ] || usage
case $maint in
*'<'*@*'>') ;;
*) echo "$0: the maintainer must be NAME <ADDRESS>" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1/R" "$1/src"
sed "s|^Maintainer: .*|Maintainer: $maint|" "$here/DESCRIPTION" > "$1/DESCRIPTION"
cp "$here/NAMESPACE" "$1/"
cp "$here/seatuya_ffi.R" "$here/seatuya.R" "$1/R/"
cp "$here/seatuya_ffi.c" "$here/seatuya_r.c" "$here/Makevars" "$1/src/"
# the licence (ISC), from the source tree, or as it is written there
if [ -f "$here/../../COPYING" ]; then
	cp "$here/../../COPYING" "$1/"
else
	cat > "$1/COPYING" <<'LICENCE'
ISC License

Copyright (c) 2026 David Walther

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
LICENCE
fi
