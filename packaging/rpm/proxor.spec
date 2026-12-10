Name:           proxor
# rpm defines %version and %release from these tags, so a tag that reads its own macro
# name re-expands: Release: %{?release}...%{?dist} produced 1.fc44.fc44. Take the values
# from macros that rpm does not own.
Version:        %{?proxor_version}%{!?proxor_version:0}
Release:        %{?proxor_release}%{!?proxor_release:1}%{?dist}
Summary:        Qt proxy client for sing-box profiles
License:        GPL-3.0-or-later
URL:            https://github.com/Ogstra/proxor
Source0:        proxor-%{version}.tar.gz
BuildArch:       x86_64
BuildRequires:   cmake ninja-build gcc-c++ golang qt6-qtbase-devel qt6-qtsvg-devel qt6-qtmultimedia-devel qt6-qttools-devel qt6-linguist qt6-qttranslations yaml-cpp-devel zxing-cpp-devel protobuf-devel
# Qt Svg is reached through its image format and icon engine plugins, so the linker drops
# the library as unneeded and no automatic dependency is generated for it. Without it the
# icons do not render at all.
Requires:        qt6-qtsvg qt6-qtmultimedia

%description
Qt client for sing-box profiles. TUN authorization is explicitly initiated by
the user and this package never grants capabilities during installation.

%prep
%autosetup -n proxor-%{version}

%build
./libs/build_public_res.sh
GOOS=linux GOARCH=amd64 ./libs/build_go.sh
%cmake -GNinja -DQT_VERSION_MAJOR=6 -DCMAKE_BUILD_TYPE=Release -DNKR_PACKAGE=ON
%cmake_build

%install
DESTDIR="%{buildroot}" ./packaging/linux/stage-native-root.sh --gui redhat-linux-build/proxor --core deployment/linux64/proxor_core --geodata deployment/public_res --channel rpm
install -Dpm0644 assets/linux/proxor.desktop %{buildroot}%{_datadir}/applications/proxor.desktop
install -Dpm0644 assets/res/public/proxor.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/proxor.png
for s in 16 24 32 48; do install -Dpm0644 "assets/linux/icons/hicolor/${s}x${s}/apps/proxor.png" "%{buildroot}%{_datadir}/icons/hicolor/${s}x${s}/apps/proxor.png"; done

%files
%{_bindir}/proxor
/usr/lib/proxor/proxor
/usr/lib/proxor/proxor_core
%{_datadir}/proxor/geoip.dat
%{_datadir}/proxor/geosite.dat
%{_datadir}/proxor/geoip.db
%{_datadir}/proxor/geosite.db
%{_datadir}/proxor/package-channel
%{_datadir}/applications/proxor.desktop
%{_datadir}/icons/hicolor/256x256/apps/proxor.png
%{_datadir}/icons/hicolor/16x16/apps/proxor.png
%{_datadir}/icons/hicolor/24x24/apps/proxor.png
%{_datadir}/icons/hicolor/32x32/apps/proxor.png
%{_datadir}/icons/hicolor/48x48/apps/proxor.png

%changelog
* Thu Sep 11 2026 Proxor maintainers <maintainers@ogstra.github.io> - %{version}-1
- Native Fedora package from verified source archive
