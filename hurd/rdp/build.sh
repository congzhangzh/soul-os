#!/bin/bash
# build.sh FREERDP: in the Hurd, the RDP kit's server from its source (release-20270101.6 with the two
# ../patches/freerdp-release-20270101.6-*.patch),
# installed into /opt/freerdp-host. Needs cmake ninja-build libssl-dev libpam0g-dev libcjson-dev libaom-dev libopus-dev libxkbcommon-dev
# wayland-protocols, and our Wayland in /usr/local; with our PipeWire there too (../web/README.md) the session has sound. With the kernel for
# several CPUs (gnumach-image-amd64-smp) it takes a minute; that kernel has crashed once, so build on a machine you can lose.
set -euo pipefail
src=$(realpath "$1"); b=${BUILD:-$src-build}; export LC_ALL=C PKG_CONFIG_PATH=/usr/local/lib/pkgconfig LD_LIBRARY_PATH=/usr/local/lib
off=(); for o in CLIENT CLIENT_COMMON CLIENT_CHANNELS SHADOW_X11 SHADOW_MUTTER SHADOW_KWIN SHADOW_PIPEWIRE SHADOW_SESMAN SHADOW_USB SHADOW_DRIVE SHADOW_CAMERA PROXY \
    PLATFORM_SERVER SAMPLE X11 WAYLAND PULSE ALSA OSS CUPS PCSC KRB5 FUSE OPENH264 FFMPEG SWSCALE VIDEO_FFMPEG DAV1D AV1_VAAPI GFX_AV2 AVM SYSTEMD SSO_MIB MANPAGES
do off+=("-DWITH_$o=OFF"); done
quiet=ON; ! pkg-config --exists libpipewire-0.3 || quiet=OFF
cmake -G Ninja -S "$src" -B "$b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/freerdp-host "-DCMAKE_C_FLAGS=${CFLAGS:-} -DPATH_MAX=4096" \
    -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF -DBUILD_TESTING=OFF -DCHANNEL_URBDRC=OFF "${off[@]}" -DWITH_SERVER=ON -DWITH_SHADOW=ON -DWITH_SHADOW_WLROOTS=ON \
    -DWITH_SHADOW_NO_SOUND=$quiet -DWITH_WINPR_TOOLS=ON -DWITH_GFX_AV1=ON -DWITH_AOM=ON -DWITH_OPUS=ON -DWITH_UNICODE_BUILTIN=ON -DWITH_INTERNAL_MD4=ON -DWITH_INTERNAL_RC4=ON
# only what the word smp starts uses the other CPUs, and it wants whole paths
if [ -x /usr/sbin/smp ] && uname -v | grep -q smp; then smp=(/usr/sbin/smp); else smp=(); fi
"${smp[@]}" /usr/bin/ninja -C "$b" install
