# Maintainer: LiteShell contributors
pkgname=liteshell
pkgver=0.1.0
pkgrel=1
pkgdesc="Minimal Plasma 6 panel replacement for KWin Wayland (signal-driven taskbar, no thumbnails)"
arch=('x86_64')
license=('GPL-2.0-or-later')
depends=('qt6-declarative' 'qt6-svg' 'kglobalaccel' 'kglobalacceld' 'layer-shell-qt' 'wayland')
makedepends=('cmake' 'pkgconf' 'qt6-base')
source=()
sha256sums=()

build() {
  cmake -S "$startdir" -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
  cmake --build build
}

package() {
  DESTDIR="$pkgdir" cmake --install build
}
