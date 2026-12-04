# Copyright 2026 Gentoo Authors
# Distributed under the terms of the GNU General Public License v2

EAPI=8

inherit autotools

DESCRIPTION="C library for local Tuya device communication"
HOMEPAGE="https://github.com/MAINTAINER/seatuya"
SRC_URI="https://github.com/MAINTAINER/${PN}/archive/v${PV}.tar.gz -> ${P}.tar.gz"

LICENSE="ISC MIT Unlicense public-domain"
SLOT="0"
KEYWORDS="~amd64 ~x86 ~arm ~arm64"


src_prepare() {
	default
	eautoreconf
}

src_configure() {
	econf
}

src_compile() {
	emake
}

src_test() {
	emake check
}

src_install() {
	default
	find "${ED}" -name '*.la' -delete || die
}
