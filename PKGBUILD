# Maintainer: LiteShell contributors
# Prebuilt package: installs the GitHub release archive built by GitHub Actions.
# Source build recipe lives in PKGBUILD.source:
#
#   makepkg -si -p PKGBUILD.source

pkgname=liteshell
pkgver=0.1.0
pkgrel=2
pkgdesc='Minimal Plasma 6 shell replacement for KWin Wayland (panel, launcher, media, vitals, control center) (prebuilt)'
arch=('x86_64')
url='https://github.com/falderian1/liteshell'
license=('GPL-2.0-or-later')
depends=('qt6-base' 'qt6-declarative' 'qt6-svg' 'kglobalaccel' 'kglobalacceld'
         'layer-shell-qt' 'wayland')
optdepends=('wireplumber: volume via wpctl'
            'libpulse: volume via pactl'
            'brightnessctl: brightness fallback when PowerDevil/sysfs unavailable'
            'networkmanager: Wi-Fi toggle via nmcli'
            'bluez-utils: Bluetooth toggle via bluetoothctl'
            'wl-clipboard: clipboard history (wl-paste/wl-copy)'
            'power-profiles-daemon: power profile switching'
            'systemsettings: KDE Settings button'
            'nvidia-utils: NVIDIA GPU usage/temperature')
options=('!strip' '!debug')

_asset="liteshell-$pkgver-x86_64.tar.gz"
_url="https://github.com/falderian1/liteshell/releases/download/v$pkgver"
source=("$_url/$_asset" "$_url/$_asset.sha256")
sha256sums=('SKIP' 'SKIP')

prepare() {
  cd "$srcdir"
  sha256sum -c "$_asset.sha256"
}

package() {
  cp -a "$srcdir/${_asset%.tar.gz}/." "$pkgdir/"
}
