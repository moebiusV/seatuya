# DragonFly BSD dports Makefile (dports follow FreeBSD's ports framework).
PORTNAME=	seatuya
DISTVERSION=	0.2.0
CATEGORIES=	net

MAINTAINER=	MAINTAINER_EMAIL
COMMENT=	C library for local Tuya device communication
WWW=		https://github.com/MAINTAINER/seatuya

LICENSE=	ISCL MIT UNLICENSE
LICENSE_COMB=	multi
LICENSE_FILE=	${WRKSRC}/COPYING

GNU_CONFIGURE=	yes
USES=		libtool
USE_LDCONFIG=	yes
INSTALL_TARGET=	install-strip

post-install:
	${FIND} ${STAGEDIR} -name '*.la' -delete

.include <bsd.port.mk>
