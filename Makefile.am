SUBDIRS = include src tests examples bindings
ACLOCAL_AMFLAGS = -I m4

EXTRA_DIST = README.md COPYING AUTHORS NEWS ChangeLog INSTALL POLICIES fetch-deps.sh \
	README.distributions \
	seatuya.lsp \
	tuya-devices.lsp \
	find-lib.lsp \
	libtls.lsp \
	crypto.lsp \
	grammars/seatuya.conf.hbnf grammars/tinytuya.json.hbnf \
	grammars/toml.hbnf grammars/toml-tokens.hbnf \
	grammars/json.hbnf grammars/json-tokens.hbnf \
	grammars/common.hbnf grammars/ascii.hbnf \
	tools/regen-parsers.sh \
	dist/rpm/seatuya.spec \
	dist/debian/control \
	dist/debian/rules \
	dist/debian/changelog \
	dist/debian/copyright \
	dist/debian/source/format \
	dist/debian/libseatuya0.install \
	dist/debian/libseatuya-dev.install \
	dist/arch/PKGBUILD \
	dist/alpine/APKBUILD \
	dist/freebsd/Makefile \
	dist/freebsd/pkg-descr \
	dist/freebsd/pkg-plist \
	dist/freebsd/distinfo \
	dist/openbsd/Makefile \
	dist/openbsd/pkg/DESCR \
	dist/openbsd/pkg/PLIST \
	dist/netbsd/Makefile \
	dist/netbsd/DESCR \
	dist/netbsd/PLIST \
	dist/netbsd/distinfo \
	dist/gentoo/seatuya-0.1.0.ebuild \
	dist/gentoo/metadata.xml \
	dist/nixos/default.nix \
	dist/slackware/seatuya.SlackBuild \
	dist/slackware/slack-desc \
	dist/slackware/seatuya.info

dist_man_MANS = seatuya.3 seatuya.conf.5 tinytuya.json.5

# for the maintainer only: regenerate src/seatuya_conf.c and src/tinytuya_conf.c from grammars/
# (needs hbnf, which the build does not):
#     make regen-parsers HBNF=/path/to/hbnf HBNF_TEMPLATES=/path/to/hbnf/templates
HBNF = hbnf
HBNF_TEMPLATES =
regen-parsers:
	HBNF='$(HBNF)' HBNF_TEMPLATES='$(HBNF_TEMPLATES)' sh $(srcdir)/tools/regen-parsers.sh
.PHONY: regen-parsers
