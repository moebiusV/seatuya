Name:           seatuya
Version:        0.2.0
Release:        1%{?dist}
Summary:        C library for local Tuya device communication

License:        ISC AND MIT AND Unlicense AND LicenseRef-Fedora-Public-Domain
URL:            https://github.com/MAINTAINER/seatuya
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  autoconf
BuildRequires:  automake
BuildRequires:  libtool

%description
seatuya is a C library for local communication with Tuya smart
devices, protocol versions 3.1, 3.3, 3.4 and 3.5, with a flat C API
made for foreign-function interfaces.  It needs libc alone.

%package        devel
Summary:        Development files for %{name}
Requires:       %{name}%{?_isa} = %{version}-%{release}

%description    devel
Headers, symlinks, and manpage for developing against %{name}.

%prep
%setup -q

%build
autoreconf -fi
%configure
%make_build

%install
%make_install
find %{buildroot} -name '*.la' -delete

%check
%make_build check

%files
%license COPYING
%doc README.md NEWS
%{_libdir}/libseatuya.so.*

%files devel
%{_includedir}/seatuya/seatuya.h
%{_libdir}/libseatuya.so
%{_mandir}/man3/seatuya.3*
%{_mandir}/man5/seatuya.api.5*
%{_mandir}/man5/seatuya.conf.5*
%{_datadir}/seatuya/
%{_mandir}/man5/tinytuya.json.5*

%changelog
# Packager: add your changelog entries below in standard RPM format.
# * Thu Mar 06 2026 Your Name <your@email.com> - 0.2.0-1
# - Initial package
