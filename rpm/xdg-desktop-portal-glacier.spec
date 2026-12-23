Name:       xdg-desktop-portal-glacier
Summary:    xdg-desktop-portal backend for the Glacier UX
Version:    0.1.0
Release:    0
Group:      System/GUI/Other
License:    BSD-3-Clause
URL:        https://github.com/nemomobile-ux/xdg-desktop-portal-glacier
Source:     https://github.com/nemomobile-ux/%{name}/archive/%{version}.tar.gz

BuildRequires:  cmake >= 3.21
BuildRequires:  pkgconfig(Qt6Core) >= 6.8
BuildRequires:  pkgconfig(Qt6DBus)
BuildRequires:  pkgconfig(Qt6Gui)
BuildRequires:  pkgconfig(Qt6Qml)
BuildRequires:  pkgconfig(Qt6Quick)
BuildRequires:  pkgconfig(mlite6)
BuildRequires:  pkgconfig(systemd)

Requires:       xdg-desktop-portal
Requires:       qtquickcontrols-nemo
Requires:       qt6-declarative-imports

%description
A backend of xdg-desktop-portal for the Glacier UX of Nemo Mobile: app chooser, file chooser and the
appearance settings of the Glacier theme, with dialogs that look like the Glacier apps.

%prep
%autosetup -p1

%build
%cmake
%cmake_build

%install
%cmake_install

%files
%license LICENSE
%{_libexecdir}/xdg-desktop-portal-glacier
%{_datadir}/xdg-desktop-portal/portals/glacier.portal
%{_datadir}/dbus-1/services/org.freedesktop.impl.portal.desktop.glacier.service
%{_userunitdir}/xdg-desktop-portal-glacier.service
