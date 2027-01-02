#!/bin/bash
# Way 1: a Hurd disk from nothing but Debian's packages, made on Linux without root.
#   ./1-debootstrap.sh            makes out/debootstrap.qcow2; then: ./run.sh debootstrap
#   SIZE=20480 (MB)  EXTRA=git,gcc (more packages)  KERNEL=debian (without our faster kernel)
# Linux unpacks the packages (debootstrap --foreign); the Hurd finishes them itself in its first start, because only it can run its programs.
. "$(dirname "$0")/tools.sh"
name=debootstrap; disk=$OUT/$name.qcow2; [ ! -e $disk ] || { echo "$disk is there already; move it away first" >&2; exit 1; }
key; say() { echo "== $(date -u +%T) $*"; }

say "1/4 packages of $SNAPSHOT"
mkdir -p $OUT/packages      # kept, so that a second run need not download
printf 'timeout = 20\ntries = 10\nretry_connrefused = on\n' > /root/.wgetrc      # wget would wait 15 minutes for a server that went silent
# A container without root may not make device files. Linux's are thrown away below, so plain files do for debootstrap.
printf '#!/bin/sh\n[ "$1" != -m ] || shift 2\ntouch "$1"\n' > /usr/local/bin/mknod; chmod 755 /usr/local/bin/mknod
# The DHCP client for the Hurd is only in the ports' small second archive, "unreleased".
# vim-tiny does not fit to vim-common at this moment of the archive; nano is there.
debootstrap --foreign --arch=hurd-amd64 --extra-suites=unreleased --exclude=vim-tiny,vim-common --cache-dir=$OUT/packages \
    --keyring=/usr/share/keyrings/debian-ports-archive-keyring.gpg \
    --include="debian-ports-archive-keyring,openssh-server,ca-certificates,curl,sudo,less,nano,netbase,ifupdown,isc-dhcp-client,gnumach-image-1-amd64${EXTRA:+,$EXTRA}" \
    sid $T "$ARCHIVE/" > $OUT/$name.stage1.log || { tail -5 $OUT/$name.stage1.log; exit 1; }

# coreutils in sid still wants a libssl that sid no longer has (debootstrap says nothing about it); "unreleased" has a newer one.
# The list it is looked up in was checked against the archive's signature by debootstrap.
read -r file sum < <(awk '/^Package: /{p=$2} p=="coreutils" && /^Filename: /{f=$2} p=="coreutils" && /^SHA256: /{s=$2} END{print f, s}' $T/var/lib/apt/lists/*unreleased*Packages)
mkdir -p $T/debootstrap/later; deb=$T/debootstrap/later/$(basename "$file")
curl -fsSL --retry 8 --retry-all-errors -o "$deb" "$ARCHIVE/$file"; echo "$sum  $deb" | sha256sum -c --quiet
mv $T/var/cache/apt/archives/e2fsprogs_*.deb $T/debootstrap/later/

say "2/4 what Linux can prepare"
for d in $T/var/cache/apt/archives/gnumach-image-1.*.deb; do dpkg-deb --fsys-tarfile "$d" | tar -C $T -x ./boot; done
kernel=$(cd $T/boot; ls gnumach-*.gz)
mkdir -p $T/boot/grub $T/root/.ssh; boot_head 2 > $T/boot/grub/grub.cfg
if [ "${KERNEL:-}" != debian ]; then
    k=$(part gnumach-soul.gz e3bf4b377d3e61b5e24122019ab89855325419d6f0b574cf70ad3fc126197b01); cp "$k" $T/boot/gnumach-soul.gz
    boot_entry "Debian GNU/Hurd, kernel with the faster clock" /boot/gnumach-soul.gz part:1:device:wd0 >> $T/boot/grub/grub.cfg
fi
boot_entry "Debian GNU/Hurd" "/boot/$kernel" part:1:device:wd0 >> $T/boot/grub/grub.cfg
install -m 600 $OUT/key.pub $T/root/.ssh/authorized_keys; chmod 700 $T/root/.ssh
# debootstrap copies name and resolver of the computer it runs on: they are nobody else's business
echo hurd > $T/etc/hostname; printf '127.0.0.1 localhost\n127.0.1.1 hurd\n' > $T/etc/hosts; echo "nameserver 10.0.2.3" > $T/etc/resolv.conf
printf '/dev/wd0s1 / ext2 defaults 0 1\n' > $T/etc/fstab
# Linux's device files mean nothing here; the Hurd makes its own. Its first servers need a place to sit down.
find $T/dev -mindepth 1 ! -name MAKEDEV -delete; touch $T/dev/null
mkdir -p $T/servers/{socket,bus}; touch $T/servers/{exec,startup,default-pager,crash,password,shutdown,acpi}
# e2fsprogs wants libcom-err2 configured before it is unpacked, which debootstrap does not see: it comes on its own, afterwards
sed -i 's/\(^\| \)e2fsprogs\( \|$\)/ /' $T/debootstrap/base
mv $T/usr/libexec/runsystem $T/usr/libexec/runsystem.real; install -m 755 /start/first-start $T/usr/libexec/runsystem

say "3/4 the disk"
# No journal (-j): together with the kernel with the faster clock the first start stood still in half of the tries (../speed/README.md)
mke2fs -q -t ext2 -o hurd -O ^resize_inode,^dir_index,^large_file -I 128 -b 4096 -L hurd -d $T /root/fs.raw $((SIZE - 1))M
grub-mkimage -O i386-pc -o /root/core.img -p '(hd0,msdos1)/boot/grub' biosdisk part_msdos ext2 normal multiboot configfile serial terminal gzio echo
/start/put-grub /root/fs.raw /root/core.img /root/disk.raw "$SIZE"; rm /root/fs.raw

say "4/4 the first start: the Hurd configures its own packages"
qemu-img convert -O qcow2 /root/disk.raw $disk.new; rm /root/disk.raw
timeout "${PATIENCE:-7200}" bash -c "$(declare -f machine accel); OUT=$OUT MEM=$MEM; machine $name.first-start -no-reboot -drive file=$disk.new,format=qcow2,cache=unsafe -nic user,model=e1000" || true
grep -a "FIRST-START" $OUT/$name.first-start.log | tr -d '\r'
grep -aq "FIRST-START: .*all done" $OUT/$name.first-start.log || { tail -c 2000 $OUT/$name.first-start.log; exit 1; }
mv $disk.new $disk; mine $disk $OUT/*.log; say "ready: $disk     start it with ./run.sh $name"
