# Maintainer: TheBuddy59 TheSilvie59@gmail.com
pkgname=cwallpaper
_reponame=cwallpaper
pkgver=0.9.1
pkgrel=1
pkgdesc="A wallpaper utility for Wayland/Hyprland written in C++/Qt"
arch=('x86_64')
url="https://github.com/TheBuddy59/c-radial-menu"
license=('GPL3')
depends=('qt6-base' 'qt6-wayland')
makedepends=('cmake' 'ninja' 'gcc')
source=("${pkgname}-${pkgver}.tar.gz::https://github.com/TheBuddy59/${_reponame}/archive/refs/tags/v${pkgver}.tar.gz")
sha256sums=('SKIP')

build() {
    cd "${srcdir}/${pkgname}-${pkgver}"

    cmake -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build
}

package() {
    cd "${srcdir}/${pkgname}-${pkgver}"

    DESTDIR="${pkgdir}" cmake --install build
    
     install -Dm755 "build/${pkgname}" "${pkgdir}/usr/bin/${pkgname}"
}

