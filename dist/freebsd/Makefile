PORTNAME=	seatuya
DISTVERSION=	0.1.0
CATEGORIES=	net

MAINTAINER=	MAINTAINER_EMAIL
COMMENT=	C library for local Tuya device communication
WWW=		https://github.com/MAINTAINER/seatuya

LICENSE=	ISCL MIT UNLICENSE
LICENSE_COMB=	multi
LICENSE_FILE=	${WRKSRC}/COPYING

USES=		autoreconf libtool
GNU_CONFIGURE=	yes
USE_LDCONFIG=	yes
INSTALL_TARGET=	install-strip

PLIST_SUB=	VERSION=${DISTVERSION}

post-install:
	${FIND} ${STAGEDIR} -name '*.la' -delete

.include <bsd.port.mk>
