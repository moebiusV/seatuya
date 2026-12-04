# $NetBSD$

DISTNAME=	seatuya-0.1.0
CATEGORIES=	net
MASTER_SITES=	${MASTER_SITE_GITHUB:=MAINTAINER/}

MAINTAINER=	MAINTAINER_EMAIL
HOMEPAGE=	https://github.com/MAINTAINER/seatuya
COMMENT=	C library for local Tuya device communication
LICENSE=	isc AND mit AND unlicense AND public-domain

USE_LANGUAGES=	c
USE_LIBTOOL=	yes
USE_TOOLS+=	autoconf automake autoreconf gmake
GNU_CONFIGURE=	yes

pre-configure:
	cd ${WRKSRC} && autoreconf -fi

post-install:
	${FIND} ${DESTDIR}${PREFIX} -name '*.la' -delete

.include "../../mk/bsd.pkg.mk"
