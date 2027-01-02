#!/bin/bash
# build-gnumach.sh [up|smp]...: GNU Mach with the patches gnumach-*.patch, built on Linux for the Hurd (amd64), with Debian's options. Result: out/gnumach-KIND.gz
#   Needs: git gcc make flex bison autoconf automake. WORK=... is the folder for it (default: ./work). Half a minute on 8 processors.
# Install: copy it to the Hurd's /boot and give it a menu entry of its own in /boot/grub/grub.cfg; keep the old kernel as the second one.
set -euo pipefail
here=$(cd "$(dirname "$0")/.." && pwd); W=${WORK:-$PWD/work}; mkdir -p "$W/out"; cd "$W"
base=3f85993064e9       # upstream, 2026-12-30. Not older: the second patch needs its "pit: Use mode 0 for delays" in a virtual machine
fetch() { [ -d "$1" ] || git clone -q "https://git.savannah.gnu.org/git/hurd/$1.git" "$1"; }
fetch gnumach; fetch mig
[ -d src ] || { git -C gnumach worktree prune; git -C gnumach worktree add -q --detach "$W/src" "$base"
                for p in "$here"/patches/gnumach-*.patch; do git -C src apply "$p"; done; (cd src; autoreconf -fi > ../autoreconf.log 2>&1); }
conf() { k=$1; shift; mkdir -p "src/b-$k"; cd "src/b-$k"
         [ -f config.status ] || ../configure --build=x86_64-linux-gnu --host=x86_64-gnu CC=gcc LD=ld --prefix=/usr --disable-net-group \
             --disable-pcmcia-group --disable-wireless-group --disable-user32 MAKEINFO=true LDFLAGS=-no-pie \
             CFLAGS="-Wall -g -O2 -pipe -fno-strict-aliasing -no-pie -fno-PIE -fno-pie" "$@" > conf.log; }
if [ ! -x mi/bin/x86_64-gnu-mig ]; then      # the message compiler, which needs the kernel's headers first
    (conf headers MIG=true; make install-data DESTDIR="$W/headers" MAKEINFO=true > install.log 2>&1)
    (cd mig; autoreconf -fi > ar.log 2>&1; ./configure --target=x86_64-gnu --prefix="$W/mi" TARGET_CC=gcc "TARGET_CPPFLAGS=-I$W/headers/usr/include" > c.log
     make > m.log 2>&1; make install >> m.log 2>&1)
fi
for k in "${@:-up}"; do
    (o=; [ "$k" != smp ] || o=--enable-ncpus=8; conf "$k" MIG="$W/mi/bin/x86_64-gnu-mig" $o
     make -j"$(nproc)" gnumach MAKEINFO=true > make.log 2>&1 || { grep -m5 -i error make.log; exit 1; }
     strip -o k.elf gnumach; gzip -9nc k.elf > "$W/out/gnumach-$k.gz"); ls -l "out/gnumach-$k.gz"
done
