# Maintainer: LiteShell contributors
pkgname=liteshell
pkgver=0.1.0
pkgrel=2
pkgdesc="Minimal Plasma 6 shell replacement for KWin Wayland (panel, launcher, media, vitals, control center)"
arch=('x86_64')
license=('GPL-2.0-or-later')
depends=('qt6-base' 'qt6-declarative' 'qt6-svg' 'kglobalaccel' 'kglobalacceld'
         'layer-shell-qt' 'wayland')
makedepends=('cmake' 'pkgconf')
optdepends=('wireplumber: volume via wpctl'
            'libpulse: volume via pactl'
            'brightnessctl: brightness fallback when PowerDevil/sysfs unavailable'
            'networkmanager: Wi-Fi toggle via nmcli'
            'bluez-utils: Bluetooth toggle via bluetoothctl'
            'wl-clipboard: clipboard history (wl-paste/wl-copy)'
            'power-profiles-daemon: power profile switching'
            'systemsettings: KDE Settings button'
            'nvidia-utils: NVIDIA GPU usage/temperature')
source=()
sha256sums=()

if [[ -z ${BUILDDIR:-} || $BUILDDIR == "$startdir" ]]; then
  BUILDDIR="$startdir/target/makepkg"
fi

build() {
  cmake -S "$startdir" -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
  cmake --build build
}

package() {
  DESTDIR="$pkgdir" cmake --install build
}
