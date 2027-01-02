#!/bin/bash
# Builds and installs tinc 1.1 and an NFS client with TCP on Debian GNU/Hurd (amd64). Run as root on the Hurd itself.
#   ./build.sh [tinc] [nfs]      without arguments: both
# Needs: this folder, ../patches and the internet, for Debian packages and the two sources.
# SRC=/path: where the sources go; a folder tinc/ or hurd/ that is already there is used as it is, unpatched.
# Installs: /usr/local/sbin/{tinc,tincd,hurd-route} and /usr/local/libexec/nfs; no file of a Debian package is replaced.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd); SRC=${SRC:-/usr/local/src/hurd-net}; mkdir -p "$SRC"
TINC=211e3dfaef32d8736962e25f0b096dad951b7104      # tinc 1.1pre18
HURD=21702377adec7cbab9671a1839d0c297e9d3b13d
[ "$(uname -s)" = GNU ] || { echo "This is not the Hurd" >&2; exit 1; }

packages() { apt-get install -y --no-install-recommends -o Acquire::Retries=10 "$@"; }

fetch() {  # NAME URL COMMIT PATCH...
    local d=$SRC/$1 url=$2 commit=$3; shift 3
    [ ! -e "$d" ] || { echo "using $d as it is"; return; }
    rm -rf "$d.new"; git init -q "$d.new"
    for try in 1 2 3 4 5; do git -C "$d.new" fetch -q --depth 1 "$url" "$commit" && break; [ $try != 5 ]; sleep 5; done
    git -C "$d.new" checkout -q FETCH_HEAD
    for p; do patch -d "$d.new" -p1 < "$here/../patches/$p"; done
    mv "$d.new" "$d"
}

tinc() {
    # gnumach-dev by name: a version older than libc0.3-dev's breaks every program that includes <hurd.h>
    packages git ca-certificates gcc meson ninja-build pkgconf gnumach-dev hurd-dev libssl-dev zlib1g-dev liblz4-dev liblzo2-dev libncurses-dev libreadline-dev
    fetch tinc https://github.com/gsliepen/tinc.git $TINC tinc-1.1-gnu-hurd.patch
    cd "$SRC/tinc"
    [ -e build ] || meson setup build --wrap-mode=nodownload --buildtype=release -Ddocs=disabled -Dtests=disabled \
        --prefix=/usr/local --sysconfdir=/etc --localstatedir=/var
    ninja -C build install
    gcc -O2 -Wall -o /usr/local/sbin/hurd-route "$here/hurd-route.c"
    mkdir -p /etc/tinc      # tinc init makes only the folder of its network
    /usr/local/sbin/tincd --version | head -1
}

nfs() {
    packages git ca-certificates gcc gnumach-dev hurd-dev libtirpc-dev
    fetch hurd https://git.savannah.gnu.org/git/hurd/hurd.git $HURD hurd-nfs-1-fixes.patch hurd-nfs-2-mount-v3.patch hurd-nfs-3-tcp.patch hurd-nfs-4-handle-padding.patch
    # The Hurd's own build wants MIG and builds everything; this one program needs neither.
    cd "$SRC/hurd"
    sed 's/MASTER_HURD_VERSION/"0.9"/' version.h.in > version.h
    cd nfs; mkdir -p /usr/local/libexec
    gcc -std=gnu99 -O2 -g -Wall -fno-strict-aliasing -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64 -I/usr/include/tirpc -I.. \
        -o nfs ops.c rpc.c mount.c nfs.c cache.c consts.c main.c name-cache.c storage-info.c \
        -lnetfs -lfshelp -liohelp -lports -lihash -lshouldbeinlibc -ltirpc -lpthread
    install -m 755 nfs /usr/local/libexec/nfs
    /usr/local/libexec/nfs --version
}

for part in "${@:-tinc nfs}"; do for p in $part; do case $p in tinc|nfs) ($p) ;; *) sed -n '2,6s/^# //p' "$0"; exit 2 ;; esac; done; done
