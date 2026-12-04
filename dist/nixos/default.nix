{ lib
, stdenv
, fetchFromGitHub
, autoreconfHook
}:

stdenv.mkDerivation rec {
  pname = "seatuya";
  version = "0.2.0";

  src = fetchFromGitHub {
    owner = "MAINTAINER";
    repo = "seatuya";
    rev = "v${version}";
    hash = "sha256-PLACEHOLDER";
  };

  nativeBuildInputs = [
    autoreconfHook
  ];

  doCheck = true;

  meta = with lib; {
    description = "C library for local Tuya device communication";
    longDescription = ''
      seatuya is a C library for local communication with Tuya smart
      devices, protocol versions 3.1, 3.3, 3.4 and 3.5, with a flat C API
      made for foreign-function interfaces.  It needs libc alone.
    '';
    homepage = "https://github.com/MAINTAINER/seatuya";
    license = with licenses; [ isc mit unlicense publicDomain ];
    maintainers = [ ];
    platforms = platforms.unix;
  };
}
