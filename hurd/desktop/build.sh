#!/bin/bash
# build.sh FOLDER: in a fresh Hurd (hurd/start, way 1), build the desktop's own parts and pack them: FOLDER/hurd-desktop.tar.xz. As root.
# It fills /usr/local and /opt/soul and packs all of them, so use a machine that has nothing of its own there. About half an hour on one processor, 5 GB of disk.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1/src"; cd "$1"; top=$PWD
export LC_ALL=C.UTF-8 DEBIAN_FRONTEND=noninteractive PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:/usr/local/share/pkgconfig LD_LIBRARY_PATH=/usr/local/lib
export CFLAGS="-O2 -ffile-prefix-map=$top=." LDFLAGS=-Wl,-rpath,/usr/local/lib
say() { echo "== $(date -u +%T) $*"; }
[ -z "$(find /usr/local /opt -type f 2>/dev/null | head -1)" ] || [ -e "$top/mine" ] || { echo "/usr/local or /opt is not empty: this needs a fresh machine" >&2; exit 1; }
touch "$top/mine"

say "Debian's packages for building"
apt-get update -q > apt.update.log 2>&1 || { tail -5 apt.update.log; exit 1; }
apt-get install -y -q --no-install-recommends gcc g++ libc6-dev hurd-dev gnumach-dev mig make patch xz-utils meson ninja-build pkgconf libffi-dev libexpat1-dev libpixman-1-dev libxkbcommon-dev \
    hwdata wayland-protocols libfcft-dev libutf8proc-dev libtllist-dev libfontconfig-dev xkb-data libpng-dev python3 python3-gi \
    libgtk-4-dev libgirepository1.0-dev gobject-introspection librsvg2-dev libxcb-icccm4-dev libxcb-ewmh-dev \
    libsndfile1-dev libdbus-1-dev gettext libglib2.0-dev liblua5.4-dev cmake libssl-dev libpam0g-dev libcjson-dev libaom-dev libopus-dev > apt.log 2>&1 || { tail -5 apt.log; exit 1; }

say "sources"
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file sum url patch _; do
    [ -e "src/$file" ] || curl -fsSL --retry 5 -o "src/$file" "$url"
    echo "$sum  src/$file" | sha256sum -c --quiet
    case $file in *.tar.*) n=${file%.tar.*}; [ -e "$n" ] || { mkdir "$n.new"; tar -x --no-same-owner --strip-components=1 -C "$n.new" -f "src/$file"
        for p in $patch; do patch -s -p1 -d "$n.new" < "$here/../patches/$p"; done; mv "$n.new" "$n"; } ;; esac
done
install -D -m 644 src/input-event-codes.h /usr/local/include/linux/input-event-codes.h
install -D -m 644 "$here/../headers/sys/ioccom.h" /usr/local/include/sys/ioccom.h

# make_one FOLDER OPTIONS...: meson's three steps; what it said is in FOLDER.log
make_one() {
    local n=$1; shift; [ ! -e "$n.done" ] || return 0; say "$n"
    { meson setup "$n/b" "$n" --wrap-mode=nofallback --prefix=/usr/local --libdir=lib --buildtype=release "$@" && ninja -C "$n/b" install; } > "$n.log" 2>&1 || { tail -25 "$n.log"; exit 1; }
    touch "$n.done"
}
say "eventfds"; rm -rf eventfds; cp -r "$here/../eventfds" .; make -C eventfds install > eventfds.log 2>&1
make_one wayland-1.26.0 -Ddocumentation=false -Ddtd_validation=false -Dtests=false
make_one libdrm-2.4.134 -Dauto_features=disabled -Dtests=false -Dc_args="$CFLAGS -DPATH_MAX=4096"
say "the screen: the server behind /dev/dri/card0, and the starter that hands over keyboard and mouse"
rm -rf screen; cp -r "$here/../screen" .; make -C screen install LIBDRM="$top/libdrm-2.4.134" > screen.log 2>&1 || { tail -25 screen.log; exit 1; }
make_one wlroots-0.20.2 -Dbackends= -Drenderers= -Dallocators= -Dxwayland=disabled -Dsession=disabled -Dcolor-management=disabled -Dlibliftoff=disabled -Dexamples=false -Dwerror=false
make_one foot-1.29.0 -Ddocs=disabled -Dterminfo=disabled -Dtests=false -Dwerror=false -Dc_args="$CFLAGS -DPATH_MAX=4096 -DSO_DOMAIN=39"
make_one grim-1.5.0 -Djpeg=disabled -Dwerror=false
make_one gtk-4.20.3 -Dx11-backend=false -Dwayland-backend=true -Dbroadway-backend=false -Dvulkan=disabled -Dmedia-gstreamer=disabled -Dprint-cups=disabled -Dprint-cpdb=disabled \
    -Dintrospection=enabled -Dbuild-demos=false -Dbuild-testsuite=false -Dbuild-examples=false -Dbuild-tests=false
make_one gtk4-layer-shell-1.3.0 -Dexamples=false -Ddocs=false -Dtests=false -Dintrospection=true -Dvapi=false

# sound: PipeWire carries it, WirePlumber links the programs
make_one pipewire-1.6.12 -Dauto_features=disabled -Ddbus=enabled -Dsndfile=enabled -Dpw-cat=enabled -Dspa-plugins=enabled -Dsupport=enabled -Daudioconvert=enabled -Daudiomixer=enabled \
    -Dvideoconvert=enabled -Dcontrol=enabled -Dpipewire-jack=disabled -Dpipewire-v4l2=disabled -Dflatpak=disabled -Dexamples=disabled -Dtests=disabled -Dsession-managers=[] \
    -Dlegacy-rtkit=false -Drlimits-install=false -Dudevrulesdir=/usr/local/lib/udev/rules.d
make_one wireplumber-0.5.21 --sysconfdir=/usr/local/etc -Dintrospection=disabled -Ddoc=disabled -Dsystem-lua=true -Delogind=disabled -Dsystemd=disabled -Dsystemd-user-service=false \
    -Dtests=false -Dc_args="$CFLAGS -DPATH_MAX=4096"
install -D -m 755 "$here/../web/pipewire/pipewire-session" /usr/local/bin/pipewire-session
install -D -m 644 "$here/../web/pipewire/10-hurd.conf" /usr/local/share/pipewire/pipewire.conf.d/10-hurd.conf
for c in pipewire/{pipewire,client,pipewire-pulse,filter-chain,jack} wireplumber/wireplumber; do install -D -m 644 "$here/../web/pipewire/20-hurd-memory.conf" /usr/local/share/$c.conf.d/20-hurd-memory.conf; done

say "the server for a login from another computer"
[ -e freerdp.done ] || { BUILD=$top/freerdp-b bash "$here/../rdp/build.sh" freerdp-20270101.6 > freerdp.log 2>&1 || { tail -25 freerdp.log; exit 1; }; touch freerdp.done; }
install -m 755 "$here/../rdp/soul-rdp" /usr/local/bin/soul-rdp

say "the browser"
w=$here/../web/browser; install -m 755 $w/soul-web /usr/local/bin/soul-web
gcc $CFLAGS -Wall -shared -fPIC -o /usr/local/lib/libgdk-no-x11.so $w/gdk-no-x11.c $(pkg-config --cflags --libs gobject-2.0)
install -D -m 644 $w/org.soulos.Web.desktop /usr/local/share/applications/org.soulos.Web.desktop
install -D -m 644 $w/org.soulos.Web.svg /usr/local/share/icons/hicolor/scalable/apps/org.soulos.Web.svg

say "Soul Desktop"
s=soul-desktop-20270102.1; WLROOTS=$top/wlroots-0.20.2 bash "$here/../soul/build.sh" "$top/$s" > soul.log 2>&1 || { tail -25 soul.log; exit 1; }
rm -rf /opt/soul; mkdir -p /opt/soul; cp -r $s/*.py $s/soul $s/LICENSE $s/libsoul.so /opt/soul/
install -m 755 "$here/soul-screen" /usr/local/bin/soul-screen

say "the archive"
list=/usr/local/share/doc/hurd-desktop; mkdir -p $list/screen; cp "$here/sources.list.txt" $list/
cp "$here/../screen/README.md" $list/screen/; cp /usr/share/common-licenses/GPL-2 $list/screen/COPYING
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file _; do n=${file%.tar.*}; for l in "$n"/COPYING* "$n"/LICENSE*; do [ ! -f "$l" ] || install -D -m 644 "$l" "$list/$n/$(basename "$l")"; done; done
# libdrm has no licence file: its notices are the comments at the head of the five files that the library is made of
mkdir -p $list/libdrm-2.4.134; for f in xf86drm.c xf86drmHash.c xf86drmRandom.c xf86drmSL.c xf86drmMode.c; do echo "$f"; sed '/^#include/,$d' "libdrm-2.4.134/$f"; done > $list/libdrm-2.4.134/LICENSE
# no part goes out without the words of its licence
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file _; do case $file in *.tar.*) ls "$list/${file%.tar.*}"/* > /dev/null || { echo "no licence text for $file" >&2; exit 1; } ;; esac; done
# the Debian packages that the programs need, found by asking the programs
find /usr/local /opt/soul /opt/freerdp-host -type f \( -name '*.so*' -o -perm -100 \) -print0 | { LD_LIBRARY_PATH=/usr/local/lib:/opt/freerdp-host/lib xargs -0 -n 1 ldd 2>/dev/null || true; } | awk '$3 ~ "^/(usr/)?lib/" {print $3}' | sort -u | xargs -n 1 readlink -f | sort -u |
    while read -r l; do dpkg -S "$l" 2>/dev/null || dpkg -S "${l#/usr}" 2>/dev/null || true; done | sed 's/:.*//' | sort -u > packages.txt
cp packages.txt $list/
rm -rf pack; mkdir pack; tar -C / -c --exclude=usr/local/include --exclude='*.a' --exclude='*.pc' --exclude='gir-1.0' --exclude='__pycache__' --exclude=usr/local/share/locale \
    --exclude=opt/freerdp-host/include --exclude=opt/freerdp-host/lib/cmake usr/local/bin usr/local/sbin usr/local/lib usr/local/share $([ ! -d /usr/local/etc ] || echo usr/local/etc) opt/soul opt/freerdp-host | tar -x -C pack
find pack -type f \( -name '*.so*' -o -perm -100 \) -exec sh -c 'head -c 4 "$1" | grep -q ELF && strip --strip-unneeded "$1"' _ {} \;
tar --owner=0 --group=0 --numeric-owner --sort=name --mtime=@0 -C pack -cJf hurd-desktop.tar.xz usr opt
say "ready: $top/hurd-desktop.tar.xz $(stat -c %s hurd-desktop.tar.xz) bytes"; sha256sum hurd-desktop.tar.xz
