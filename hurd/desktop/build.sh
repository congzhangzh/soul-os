#!/bin/bash
# build.sh FOLDER: in a fresh Hurd (hurd/start, way 1), build the desktop's own parts and pack them: FOLDER/hurd-desktop.tar.xz. As root.
# It fills /usr/local and /opt/soul and packs all of them, so use a machine that has nothing of its own there. About a quarter of an hour on one processor, 3 GB of disk.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1/src"; cd "$1"; top=$PWD
export LC_ALL=C.UTF-8 DEBIAN_FRONTEND=noninteractive PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:/usr/local/share/pkgconfig LD_LIBRARY_PATH=/usr/local/lib
export CFLAGS="-O2 -ffile-prefix-map=$top=." LDFLAGS=-Wl,-rpath,/usr/local/lib
say() { echo "== $(date -u +%T) $*"; }
[ -z "$(find /usr/local /opt -type f 2>/dev/null | head -1)" ] || [ -e "$top/mine" ] || { echo "/usr/local or /opt is not empty: this needs a fresh machine" >&2; exit 1; }
touch "$top/mine"

say "Debian's packages for building"
apt-get install -y -q --no-install-recommends gcc g++ libc6-dev make patch xz-utils meson ninja-build pkgconf libffi-dev libexpat1-dev libpixman-1-dev libxkbcommon-dev \
    hwdata wayland-protocols libfcft-dev libutf8proc-dev libtllist-dev libfontconfig-dev xkb-data libpng-dev python3 python3-gi \
    libgtk-4-dev libgirepository1.0-dev gobject-introspection librsvg2-dev libxcb-icccm4-dev libxcb-ewmh-dev > apt.log 2>&1 || { tail -5 apt.log; exit 1; }

say "sources"
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file sum url patch _; do
    [ -e "src/$file" ] || curl -fsSL --retry 5 -o "src/$file" "$url"
    echo "$sum  src/$file" | sha256sum -c --quiet
    case $file in *.tar.*) n=${file%.tar.*}; [ -e "$n" ] || { mkdir "$n.new"; tar -x --no-same-owner --strip-components=1 -C "$n.new" -f "src/$file"
        [ -z "$patch" ] || patch -s -p1 -d "$n.new" < "$here/../patches/$patch"; mv "$n.new" "$n"; } ;; esac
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
make_one wlroots-0.20.2 -Dbackends= -Drenderers= -Dallocators= -Dxwayland=disabled -Dsession=disabled -Dcolor-management=disabled -Dlibliftoff=disabled -Dexamples=false -Dwerror=false
make_one foot-1.29.0 -Ddocs=disabled -Dterminfo=disabled -Dtests=false -Dwerror=false -Dc_args="$CFLAGS -DPATH_MAX=4096 -DSO_DOMAIN=39"
make_one grim-1.5.0 -Djpeg=disabled -Dwerror=false
make_one gtk-4.20.3 -Dx11-backend=false -Dwayland-backend=true -Dbroadway-backend=false -Dvulkan=disabled -Dmedia-gstreamer=disabled -Dprint-cups=disabled -Dprint-cpdb=disabled \
    -Dintrospection=enabled -Dbuild-demos=false -Dbuild-testsuite=false -Dbuild-examples=false -Dbuild-tests=false
make_one gtk4-layer-shell-1.3.0 -Dexamples=false -Ddocs=false -Dtests=false -Dintrospection=true -Dvapi=false

say "Soul Desktop"
s=soul-desktop-20270101.3; WLROOTS=$top/wlroots-0.20.2 bash "$here/../soul/build.sh" "$top/$s" > soul.log 2>&1 || { tail -25 soul.log; exit 1; }
rm -rf /opt/soul; mkdir -p /opt/soul; cp -r $s/*.py $s/soul $s/LICENSE $s/libsoul.so /opt/soul/
install -m 755 "$here/soul-screen" /usr/local/bin/soul-screen

say "the archive"
list=/usr/local/share/doc/hurd-desktop; mkdir -p $list; cp "$here/sources.list.txt" $list/
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file _; do n=${file%.tar.*}; for l in "$n"/COPYING* "$n"/LICENSE*; do [ ! -f "$l" ] || install -D -m 644 "$l" "$list/$n/$(basename "$l")"; done; done
# libdrm has no licence file: its notices are the comments at the head of the five files that the library is made of
mkdir -p $list/libdrm-2.4.134; for f in xf86drm.c xf86drmHash.c xf86drmRandom.c xf86drmSL.c xf86drmMode.c; do echo "$f"; sed '/^#include/,$d' "libdrm-2.4.134/$f"; done > $list/libdrm-2.4.134/LICENSE
# no part goes out without the words of its licence
grep -v '^#' "$here/sources.list.txt" | while IFS='|' read -r file _; do case $file in *.tar.*) ls "$list/${file%.tar.*}"/* > /dev/null || { echo "no licence text for $file" >&2; exit 1; } ;; esac; done
# the Debian packages that the programs need, found by asking the programs
find /usr/local /opt/soul -type f \( -name '*.so*' -o -perm -100 \) -print0 | { xargs -0 -n 1 ldd 2>/dev/null || true; } | awk '$3 ~ "^/(usr/)?lib/" {print $3}' | sort -u | xargs -n 1 readlink -f | sort -u |
    while read -r l; do dpkg -S "$l" 2>/dev/null || dpkg -S "${l#/usr}" 2>/dev/null || true; done | sed 's/:.*//' | sort -u > packages.txt
cp packages.txt $list/
rm -rf pack; mkdir pack; tar -C / -c --exclude=usr/local/include --exclude='*.a' --exclude='*.pc' --exclude='gir-1.0' --exclude='__pycache__' --exclude=usr/local/share/locale \
    usr/local/bin usr/local/lib usr/local/share opt/soul | tar -x -C pack
find pack -type f \( -name '*.so*' -o -perm -100 \) -exec sh -c 'head -c 4 "$1" | grep -q ELF && strip --strip-unneeded "$1"' _ {} \;
tar --owner=0 --group=0 --numeric-owner --sort=name --mtime=@0 -C pack -cJf hurd-desktop.tar.xz usr opt
say "ready: $top/hurd-desktop.tar.xz $(stat -c %s hurd-desktop.tar.xz) bytes"; sha256sum hurd-desktop.tar.xz
