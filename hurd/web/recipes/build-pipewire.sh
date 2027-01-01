#!/bin/bash
# PipeWire 1.6.12 for the GNU Hurd, in the source's folder with pipewire-1.6.12-hurd.patch on it. WirePlumber comes after it and links the
# programs to each other (build-wireplumber.sh); both are started by pipewire-session.
# Needs: meson ninja-build pkg-config libsndfile1-dev libdbus-1-dev libreadline-dev libncurses-dev, and our epoll-shim in /usr/local.
set -e
export LC_ALL=C.UTF-8 PKG_CONFIG_PATH=/usr/local/lib/pkgconfig
smp=; ! /usr/sbin/smp /bin/true 2> /dev/null || smp=/usr/sbin/smp        # only with the kernel for several CPUs
[ -d b ] || meson setup b --prefix=/usr/local --libdir=lib --buildtype=release -Dauto_features=disabled \
    -Ddbus=enabled -Dsndfile=enabled -Dreadline=enabled -Dpw-cat=enabled -Dspa-plugins=enabled -Dsupport=enabled -Daudioconvert=enabled \
    -Daudiomixer=enabled -Daudiotestsrc=enabled -Dvideotestsrc=enabled -Dvideoconvert=enabled -Dcontrol=enabled \
    -Dpipewire-jack=disabled -Dpipewire-v4l2=disabled -Dflatpak=disabled -Dexamples=enabled -Dtests=enabled -Dsession-managers=[] \
    -Dlegacy-rtkit=false -Drlimits-install=false -Dudevrulesdir=/usr/local/lib/udev/rules.d
$smp /usr/bin/ninja -C b -k 0 ${J:--j7}
