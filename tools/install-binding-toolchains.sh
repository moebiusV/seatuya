#!/bin/sh
# install-binding-toolchains.sh -- install, on Debian or Ubuntu, every
# toolchain tests/bindings.sh can use that the distribution packages (and
# .NET and Dart from their vendors), so that make check tests each
# language binding.  Run as root:
#
#     sudo sh tools/install-binding-toolchains.sh
#
# It adds two vendors' apt repositories, each signed by its own key and
# limited to its own list file, and only for what the distribution does
# not package itself:
#
#   .NET   Microsoft's packages-microsoft-prod.deb, which sets up
#          packages.microsoft.com (on Debian; Ubuntu packages .NET)
#   Dart   Google's repository, storage.googleapis.com/download.dartlang.org
#
# then installs from them and from the distribution.  Kotlin has no apt
# repository: the distribution's kotlin package is installed as it is.
# Running it again does no harm.  Copyright (c) 2026 David Walther.  ISC
# licence: see COPYING.
set -eu

if [ "$(id -u)" -ne 0 ]; then
	echo "install-binding-toolchains: run me as root (sudo sh $0)" >&2
	exit 1
fi
. /etc/os-release
case "${ID:-}" in
debian | ubuntu) ;;
*)
	echo "install-binding-toolchains: Debian or Ubuntu only (this is ${ID:-unknown})" >&2
	exit 1
	;;
esac
arch=$(dpkg --print-architecture)
export DEBIAN_FRONTEND=noninteractive

apt-get update
apt-get install -y ca-certificates curl gpg

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# .NET: from the distribution when it has it, else from Microsoft
dotnet=dotnet-sdk-10.0
if ! apt-cache show "$dotnet" >/dev/null 2>&1; then
	echo "== adding Microsoft's repository for .NET ($ID $VERSION_ID)"
	curl -fsSL -o "$tmp/packages-microsoft-prod.deb" \
	    "https://packages.microsoft.com/config/$ID/$VERSION_ID/packages-microsoft-prod.deb"
	dpkg -i "$tmp/packages-microsoft-prod.deb"
fi

# Dart: Google's repository (amd64 only)
dart=
if [ "$arch" = amd64 ]; then
	dart=dart
	if [ ! -f /etc/apt/sources.list.d/dart_stable.list ]; then
		echo "== adding Google's repository for Dart"
		curl -fsSL https://dl-ssl.google.com/linux/linux_signing_key.pub |
		    gpg --dearmor > "$tmp/dart.gpg"
		install -m 0644 "$tmp/dart.gpg" /usr/share/keyrings/dart.gpg
		echo "deb [signed-by=/usr/share/keyrings/dart.gpg arch=amd64] https://storage.googleapis.com/download.dartlang.org/linux/debian stable main" \
		    > "$tmp/dart_stable.list"
		install -m 0644 "$tmp/dart_stable.list" /etc/apt/sources.list.d/dart_stable.list
	fi
else
	echo "== Dart: Google's repository has amd64 only; skipped on $arch"
fi

apt-get update

# seatuya's own build, then one toolchain (and FFI library) per binding
apt-get install -y \
    autoconf automake libtool g++ make pkg-config newlisp \
    python3 \
    rustc \
    ruby ruby-ffi \
    nodejs npm \
    openjdk-25-jdk-headless \
    "$dotnet" \
    golang-go \
    php-cli \
    swiftlang \
    kotlin \
    luajit \
    perl libffi-platypus-perl \
    r-base-core \
    $dart

# the second tier: every language the distribution packages.  A release
# that lacks one of these (Ubuntu 26.04 has no ocaml-nox) skips it, named,
# and its binding is not tested there.
second=
for p in \
    gnat \
    algol68g \
    chicken-bin \
    libchicken-dev \
    clojure \
    libjna-java \
    gnucobol \
    sbcl \
    cl-cffi \
    crystal \
    ldc \
    gdc \
    elixir \
    erlang \
    erlang-dev \
    emacs-nox \
    fennel \
    gfortran \
    fp-compiler \
    gauche \
    gauche-dev \
    ghc \
    guile-3.0 \
    guile-3.0-dev \
    haxe \
    hy \
    gobjc \
    gnustep-devel \
    ocaml-nox \
    ocaml-findlib \
    libctypes-ocaml-dev \
    picolisp \
    swi-prolog-nox \
    racket \
    tcl \
    tcl-dev \
    valac \
    ; do
	if apt-cache policy "$p" 2>/dev/null | grep -q 'Candidate: [^(]'; then
		second="$second $p"
	else
		echo "== $p: not in this release; skipped"
	fi
done
# shellcheck disable=SC2086
apt-get install -y $second

echo "== installed; make check now tests every binding whose toolchain is here"
