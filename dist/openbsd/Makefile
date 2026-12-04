COMMENT =	C library for local Tuya device control

DISTNAME =	seatuya-0.2.0

CATEGORIES =	net

HOMEPAGE =	https://github.com/MAINTAINER/seatuya

MAINTAINER =	MAINTAINER_EMAIL

# ISC; vendored parts MIT, Unlicense and public domain (COPYING)
PERMIT_PACKAGE =	Yes

WANTLIB +=	c

CONFIGURE_STYLE =	gnu
AUTOCONF_VERSION =	2.71
AUTOMAKE_VERSION =	1.16

pre-configure:
	cd ${WRKSRC} && AUTOCONF_VERSION=${AUTOCONF_VERSION} \
		AUTOMAKE_VERSION=${AUTOMAKE_VERSION} autoreconf -fi

.include <bsd.port.mk>
