#!/bin/bash
# WirePlumber 0.5.21 for the GNU Hurd, in the source's folder with wireplumber-0.5.21-hurd.patch on it, after PipeWire is installed.
# Needs meson ninja-build gettext libglib2.0-dev liblua5.4-dev.
set -e
export LC_ALL=C.UTF-8 PKG_CONFIG_PATH=/usr/local/lib/pkgconfig LD_LIBRARY_PATH=/usr/local/lib
[ -d b ] || meson setup b --prefix=/usr/local --libdir=lib --sysconfdir=/usr/local/etc --buildtype=release -Dintrospection=disabled -Ddoc=disabled \
    -Dsystem-lua=true -Delogind=disabled -Dsystemd=disabled -Dsystemd-user-service=false -Dtests=false -Dc_args=-DPATH_MAX=4096
/usr/bin/ninja -C b
