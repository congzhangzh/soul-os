#!/bin/bash
# Way 2: Debian's official installer, hands-free.
#   ./2-installer.sh          installs into out/installer.qcow2 by itself (preseed.cfg has the answers); then: ./run.sh installer
#   ./2-installer.sh iso      only makes out/installer-auto.iso, for another virtual machine or a CD: IT ERASES THE FIRST DISK THERE, without asking
# The image is Debian's own, checked against the sum below; only the boot menu, the answers and your key are added to it.
MEM=${MEM:-3G}      # with 2 GB the kernel ran out of pages it could free; with 4 GB part of them lie where the CD drive's driver cannot reach
. "$(dirname "$0")/tools.sh"
DATE=20260314; SHA256=500992bc1ba30caa2ee33e1f91b1c160ee3229ab7afce0534404360645c41c94
name=installer; disk=$OUT/$name.qcow2; iso=$OUT/debian-hurd-netinst-$DATE.iso; auto=$OUT/$name-auto.iso
say() { echo "== $(date -u +%T) $*"; }
key

say "1/3 Debian's image of $DATE"
if [ ! -e $iso ]; then
    curl -fL --retry 8 --retry-all-errors -C - -o $iso.part "https://cdimage.debian.org/cdimage/ports/latest/hurd-amd64/$DATE/debian-sid-hurd-amd64-NETINST-1.iso"
    mv $iso.part $iso; mine $iso
fi
echo "$SHA256  $iso" | sha256sum -c --quiet

say "2/3 the answers go in"
xorriso -osirrox on -indev $iso -extract /boot/grub/grub.cfg /root/menu.cfg > /dev/null 2>&1; chmod 644 /root/menu.cfg
python3 - <<'P'
s = open("/root/menu.cfg", encoding="utf-8").read()
for a, b in (("set timeout=-1", "set timeout=3"), ("set default=3", "set default=auto"), ('menuentry "Automated install"', 'menuentry "Automated install" --id auto'),
             ('"auto=true priority=critical TERM=mach-gnu-color"', '"auto=true priority=critical TERM=mach-gnu-color file=/cdrom/preseed.cfg console=com0"')):
    assert s.count(a) == 1, f"the installer's menu has changed: {a}"
    s = s.replace(a, b)
open("/root/menu.cfg", "w", encoding="utf-8").write(s)
P
sed "s#@RANDOM@#$(head -c 30 /dev/urandom | base64 | openssl passwd -6 -stdin)#" /start/preseed.cfg > /root/preseed.cfg
rm -f $auto; xorriso -indev $iso -outdev $auto -boot_image any replay -map /root/menu.cfg /boot/grub/grub.cfg -map /root/preseed.cfg /preseed.cfg -map $OUT/key.pub /key.pub > $OUT/$name.iso.log 2>&1
mine $auto; [ "${1:-}" != iso ] || { say "ready: $auto"; exit; }

say "3/3 the installation"
[ ! -e $disk ] || { echo "$disk is there already; move it away first" >&2; exit 1; }
qemu-img create -q -f qcow2 $disk.new "${SIZE}M"
rm -f $OUT/$name.install.syslog
timeout "${PATIENCE:-7200}" bash -c "$(declare -f machine accel); OUT=$OUT MEM=$MEM; machine $name.install -no-reboot -drive file=$disk.new,format=qcow2,cache=unsafe -serial file:$OUT/$name.install.syslog -cdrom $auto -boot d -nic user,model=e1000" || true
# the last answer in preseed.cfg writes this word; without it the machine ended or hung on the way
grep -aq "hurd-start: installed" $OUT/$name.install.syslog || { tail -n 20 $OUT/$name.install.syslog; echo "the installation did not reach its end" >&2; exit 1; }
mv $disk.new $disk; mine $disk $OUT/*.log; say "ready: $disk     start it with ./run.sh $name"
