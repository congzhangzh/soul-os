#!/bin/bash
# The desktop without installing anything: one image for a USB stick and for a DVD, for BIOS and for UEFI. The whole system runs in memory, no disk is touched, and everything is gone at the end.
#   ./1-debootstrap.sh && PUBLIC=1 ./desktop.sh      first; then
#   ./live.sh             makes out/live/ (the kernel, the system as one packed file, the menu) and out/soul-live.iso from it
#   ./live.sh dvd         makes them if they are not there, and starts the image as a DVD in a machine with a BIOS;    user soul, password soul
#   ./live.sh stick       the same file as a USB stick, BIOS;    ./live.sh uefi: as a USB stick, UEFI;    MEM=...: the machine's memory (default 4G)
# GRUB loads everything through the computer's own BIOS or UEFI, so the Hurd needs no driver for the stick.
# The first entry of the menu lets nobody in over the network, because everybody knows the password; the second one starts ssh and RDP.
. "$(dirname "$0")/tools.sh"
MEM=${MEM_LIVE:-4G}; live=$OUT/live; iso=$OUT/soul-live.iso; say() { echo "== $(date -u +%T) $*"; }
for f in /usr/lib/grub/x86_64-efi /usr/share/OVMF; do [ -e $f ] || { echo "the image of the tools is older than this script: remove it (docker rmi hurd-start), the next start makes it new" >&2; exit 1; }; done

if [ ! -e $live/root.gz ]; then
    [ -e $OUT/desktop.qcow2 ] || { echo "first: ./1-debootstrap.sh && PUBLIC=1 ./desktop.sh" >&2; exit 1; }
    say "1/2 the system as one file for the memory"
    mkdir -p $live; r=/root/root.img
    qemu-img convert -O raw $OUT/desktop.qcow2 /root/disk.raw
    dd if=/root/disk.raw of=$r bs=1M skip=1 conv=sparse status=none; rm /root/disk.raw
    e2fsck -fy $r > /root/fsck.log 2>&1 || [ $? -le 1 ] || { cat /root/fsck.log; exit 1; }
    tune2fs -O ^has_journal $r > /root/tune2fs.log 2>&1 || { cat /root/tune2fs.log; exit 1; }      # memory is gone at the end anyhow
    f=$(debugfs -R "cat /boot/grub/grub.cfg" $r 2>/dev/null | awk '$1 == "multiboot" { sub("/boot/", "", $2); print $2; exit }'); debugfs -R "dump /boot/$f $live/gnumach.gz" $r 2>/dev/null
    for f in ext2fs exec; do debugfs -R "dump /hurd/$f.static $live/$f.static" $r 2>/dev/null; done
    for f in $live/gnumach.gz $live/ext2fs.static $live/exec.static; do [ -s "$f" ] || { echo "$f is not on the disk" >&2; exit 1; }; done
    printf '# the root file system is in memory\n' > /root/fstab
    cat > /root/rc.local <<'R'
#!/bin/sh
# soul.remote on the kernel's line (the second entry of the menu): ssh and RDP. Else this machine has no ssh keys, so sshd does not start, and no RDP server
if grep -q soul.remote /proc/cmdline; then
    [ -e /etc/ssh/ssh_host_ed25519_key ] || { ssh-keygen -A; /etc/init.d/ssh restart; }
else
    rm -f /etc/boot.d/soul-rdp
fi
run-parts /etc/boot.d
R
    { for f in fstab rc.local; do echo "rm /etc/$f"; echo "write /root/$f /etc/$f"; done; echo "sif /etc/rc.local mode 0100755"; } > /root/changes
    debugfs -w -f /root/changes $r > /root/debugfs.log 2>&1
    own=$(makers_traces $r); if [ -n "$own" ]; then echo "$own"; echo "so this image is only for yourself; PUBLIC=1 ./desktop.sh makes a disk without that"; fi
    e2fsck -fy $r > /root/fsck.log 2>&1 || [ $? -le 1 ] || { cat /root/fsck.log; exit 1; }
    zerofree $r; [ -n "$own" ] || ! LC_ALL=C grep -aqF "$(cut -d' ' -f2 $OUT/key.pub)" $r || { echo "the maker's key is still in the system" >&2; exit 1; }
    resize2fs -M $r > /root/resize.log 2>&1 || { cat /root/resize.log; exit 1; }
    blocks=$(dumpe2fs -h $r 2>/dev/null | awk '/^Block count/ { print $3 }')
    resize2fs $r $((blocks * 4 + 307200))K >> /root/resize.log 2>&1      # 300 MB free
    e2fsck -fn $r > /root/fsck.log 2>&1 || { cat /root/fsck.log; exit 1; }
    { package_list $r; echo "# The image itself: GRUB $(dpkg-query -W -f '${Version}' grub-common) of Debian, GPL version 3 or later; its source: http://snapshot.debian.org/package/grub2/"
      echo "# Kernel, screen and desktop: https://github.com/congzhangzh/soul-os, folder hurd"; } > $live/SOURCES.txt
    gzip -6 -n < $r > $live/root.gz.new; echo "the system: $(($(stat -c %s $r) >> 20)) MB, packed $(($(stat -c %s $live/root.gz.new) >> 20)) MB"; mv $live/root.gz.new $live/root.gz; rm $r
fi
entry() {      # TITLE WORDS-FOR-THE-KERNEL
    cat <<G
menuentry "$1" {
  echo
  echo "                                  Soul OS"
  echo
  echo "       The system is being loaded into memory. From a slow stick or a DVD"
  echo "       this takes a minute or more. Then your desktop comes by itself."
  echo
  echo "       Name: soul     Password: soul"
  echo "       Nothing is written to your disks. When you turn the computer off,"
  echo "       all that you made here is gone."
  \$kernel \$live/gnumach.gz root=gunzip:device:rd0 console=com0$2
  \$module --nounzip \$live/root.gz initrd '\$(ramdisk-create)'
  \$module \$live/ext2fs.static ext2fs --multiboot-command-line='\${kernel-command-line}' --host-priv-port='\${host-port}' --device-master-port='\${device-port}' --exec-server-task='\${exec-task}' -T typed '\${root}' '\$(task-create)' '\$(task-resume)'
  \$module \$live/exec.static exec '\$(exec-task=task-create)'
}
G
}
{ boot_head 5; cat <<'G'
set live=/live
set kernel=multiboot; set module=module
# UEFI: only the second edition of GRUB's protocol hands the kernel the place of the ACPI tables, and a screen without a text mode
if [ "$grub_platform" = efi ]; then set kernel=multiboot2; set module=module2; insmod all_video; fi
G
  entry "Soul OS, without installing: everything is gone when you turn it off" ""
  entry "The same, open to the network by ssh and RDP: everybody knows the password" " soul.remote"; } > $live/grub.cfg
if [ ! -e $iso ] || [ $live/root.gz -nt $iso ] || [ "$0" -nt $iso ]; then
    say "2/2 the image"
    grub-mkrescue -o $iso.new /live=$live /boot/grub/grub.cfg=$live/grub.cfg -- -volid SOUL_LIVE -uid 0 -gid 0 > /root/iso.log 2>&1 || { cat /root/iso.log; exit 1; }
    mv $iso.new $iso; cp $live/SOURCES.txt $OUT/soul-live.packages.txt; (cd $OUT; sha256sum soul-live.iso > soul-live.sha256)
fi
mine -R $live $OUT/soul-live.*; ls -l $live $iso; [ -n "${1:-}" ] || exit 0

nic="user,model=e1000,hostfwd=tcp:127.0.0.1:$PORT-:22,hostfwd=tcp:127.0.0.1:${RDP:-3388}-:3388"
screen="127.0.0.1:${VNC:-0}"; echo "the machine's screen: a VNC viewer on 127.0.0.1:$((5900 + ${VNC:-0})), of this computer only"
stick=(-drive "if=none,id=stick,format=raw,readonly=on,file=$iso" -device qemu-xhci -device "usb-storage,drive=stick,bootindex=0")
case $1 in
dvd)   machine live -vnc "$screen" -boot d -cdrom $iso -nic "$nic" ;;
stick) machine live -vnc "$screen" "${stick[@]}" -nic "$nic" ;;
uefi)  cp /usr/share/OVMF/OVMF_VARS_4M.fd /root/vars.fd
       machine live -vnc "$screen" "${stick[@]}" -nic "$nic" -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd -drive if=pflash,format=raw,file=/root/vars.fd ;;
*)     echo "dvd, stick or uefi" >&2; exit 2 ;;
esac
