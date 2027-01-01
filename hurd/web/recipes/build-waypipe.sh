#!/bin/bash
# waypipe's C program (waypipe-c) of the tag v0.10.6 for the GNU Hurd, in the source's folder. With waypipe-0.10.6-hurd.patch on it.
# Needs meson ninja-build pkg-config liblz4-dev libzstd-dev.
set -e
export LC_ALL=C.UTF-8 PKG_CONFIG_PATH=/usr/local/lib/pkgconfig
[ -d b ] || meson setup b --prefix=/usr/local --libdir=lib --buildtype=release -Dwerror=false -Dbuild_rs=false -Dbuild_c=true -Dman-pages=disabled \
    -Dtests=false -Dwith_video=disabled -Dwith_dmabuf=disabled -Dwith_systemtap=false -Dwith_secctx=disabled -Dc_args=-DPATH_MAX=4096
/usr/bin/ninja -C b
