#!/bin/bash
# Way 3: a Hurd without a disk. Kernel and system come over the network into memory, your work lies on an NFS server.
#   ./1-debootstrap.sh first; then
#   ./3-nfs.sh            makes out/net/ and starts a machine from it: ssh -i out/key -p 2226 root@127.0.0.1, your work is in /work
#   ./3-nfs.sh files      only makes out/net/, for your own web server and real computers (see README.md)
#   WORK=folder           what the machine sees as /work (default: out/work)
# Everything in the system itself is gone at the next start: each start is the same fresh Hurd. What should stay belongs into /work.
# Not the root on NFS: the Hurd's NFS client has no mmap yet, and without it no shared library can be loaded from there.
. "$(dirname "$0")/tools.sh"
MEM=${MEM_NET:-4G}; net=$OUT/net; say() { echo "== $(date -u +%T) $*"; }; key
[ -e $OUT/debootstrap.qcow2 ] || { echo "first ./1-debootstrap.sh" >&2; exit 1; }
mkdir -p $net $OUT/work

if [ ! -e $net/root.gz ]; then
    say "1/2 the system as one file for the memory"
    qemu-img convert -O raw $OUT/debootstrap.qcow2 /root/disk.raw
    dd if=/root/disk.raw of=/root/root.img bs=1M skip=1 conv=sparse status=none; rm /root/disk.raw
    e2fsck -fy /root/root.img > /root/fsck.log 2>&1 || [ $? -le 1 ] || { cat /root/fsck.log; exit 1; }
    tune2fs -O ^has_journal /root/root.img > /root/tune2fs.log 2>&1 || { cat /root/tune2fs.log; exit 1; }      # memory is gone at the end anyhow
    # the kernel of the disk's menu: the first one is ours, with the memory disk from ../patches/gnumach-3-memory-disk.patch; KERNEL=debian: Debian's
    f=$(debugfs -R "cat /boot/grub/grub.cfg" /root/root.img 2>/dev/null | awk -v last="${KERNEL:-}" '$1=="multiboot"{sub("/boot/","",$2); if (!k || last=="debian") k=$2} END{print k}'); debugfs -R "dump /boot/$f $net/gnumach.gz" /root/root.img 2>/dev/null
    for f in pci-arbiter acpi rumpdisk ext2fs exec; do debugfs -R "dump /hurd/$f.static $net/$f.static" /root/root.img 2>/dev/null; done
    printf '# the root file system is in memory\n' > /root/fstab
    printf '#!/bin/sh\n[ -e /etc/ssh/ssh_host_ed25519_key ] || { ssh-keygen -A; /etc/init.d/ssh restart; }\n[ -x /root/work.sh ] \&\& /root/work.sh\n' | sed 's/\\&/\&/g' > /root/rc.local
    cat > /root/work.sh <<'W'
#!/bin/sh
# your work: the NFS export of the computer that started this machine; its ports are in /etc/work
. /etc/work
mkdir -p /work
settrans -ac /work $NFS --nfs-program=3 --mount-port=$MOUNT_PORT --nfs-port=$NFS_PORT $SERVER:$EXPORT
W
    # Debian's client speaks only UDP and stumbles over this server's file handles; ours has the repairs (../patches/hurd-nfs-*). OUT/nfs: your own build
    client=$OUT/nfs; [ -e $client ] || client=$(part hurd-nfs 7e8a2fac132d4a63f78dda7e7d50920a82d54e58e744beeaba900ff1ccdd0e11)
    printf 'SERVER=10.0.2.2\nEXPORT=/work\nMOUNT_PORT=20480\nNFS_PORT=20490\nNFS="/usr/local/libexec/nfs --tcp"\n' > /root/work
    { for f in fstab rc.local; do echo "rm /etc/$f"; echo "write /root/$f /etc/$f"; done; echo "sif /etc/rc.local mode 0100755"
      echo "write /root/work.sh /root/work.sh"; echo "sif /root/work.sh mode 0100755"; echo "write /root/work /etc/work"
      echo "mkdir /usr/local/libexec"; echo "write $client /usr/local/libexec/nfs"; echo "sif /usr/local/libexec/nfs mode 0100755"; } > /root/changes
    debugfs -w -f /root/changes /root/root.img > /root/debugfs.log 2>&1
    resize2fs -M /root/root.img > /root/resize.log 2>&1 || { cat /root/resize.log; exit 1; }
    blocks=$(dumpe2fs -h /root/root.img 2>/dev/null | awk '/^Block count/{print $3}')
    resize2fs /root/root.img $((blocks * 4 + 307200))K >> /root/resize.log 2>&1      # 300 MB free
    gzip -6 < /root/root.img > $net/root.gz.new; mv $net/root.gz.new $net/root.gz
fi
# GRUB for the network card, loaded by iPXE (or by any PXE server as the boot file)
cat > /root/early.cfg <<'G'
serial --unit=0 --speed=115200
terminal_output console serial
if [ -z "$net_default_server" ]; then net_bootp; fi
configfile $prefix/grub.cfg
G
PORT_WEB=${PORT_WEB:-8089}
grub-mkimage -O i386-pc-pxe -c /root/early.cfg -p "(http,10.0.2.2:$PORT_WEB)" -o $net/grub.pxe pxe net http tftp multiboot normal configfile serial terminal gzio echo test
cat > $net/grub.cfg <<'G'
set timeout=1
menuentry "Debian GNU/Hurd, in memory" {
  multiboot $prefix/gnumach.gz root=gunzip:device:rd0 console=com0
  module --nounzip $prefix/root.gz initrd '$(ramdisk-create)'
  module $prefix/ext2fs.static ext2fs --multiboot-command-line='${kernel-command-line}' --host-priv-port='${host-port}' --device-master-port='${device-port}' --exec-server-task='${exec-task}' -T typed '${root}' '$(task-create)' '$(task-resume)'
  module $prefix/exec.static exec '$(exec-task=task-create)'
}
G
printf '#!ipxe\ndhcp\nchain http://10.0.2.2:%s/grub.pxe\n' "$PORT_WEB" > $net/boot.ipxe
mine -R $net $OUT/work; ls -lh $net; [ "${1:-}" != files ] || exit 0

say "2/2 web server, NFS server, and a machine without a disk"
python3 -m http.server -d $net --bind 127.0.0.1 "$PORT_WEB" > $OUT/net.web.log 2>&1 &
echo "$OUT/work 127.0.0.1(rw,no_root_squash,insecure)" > /root/exports; ln -s $OUT/work /work; echo "/work 127.0.0.1(rw,no_root_squash,insecure)" >> /root/exports
unfsd -d -p -t -n 20490 -m 20480 -l 127.0.0.1 -e /root/exports > $OUT/net.nfs.log 2>&1 &
echo "ssh -i out/key -p $PORT root@127.0.0.1"
machine net -kernel /usr/lib/ipxe/ipxe.lkrn -initrd $net/boot.ipxe -nic "user,model=e1000,hostfwd=tcp:127.0.0.1:$PORT-:22"
