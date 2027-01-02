#!/bin/sh
# Soul OS on the GNU Hurd, ready to start:  sh soul-os.sh soul-os-hurd-….qcow2       needs only QEMU (Debian: apt install qemu-system-x86)
#   Your desktop:  an RDP program to 127.0.0.1:3388, user soul, password soul          A shell:  ssh -p 2226 soul@127.0.0.1    ("sudo" works, same password)
#   Only this computer can reach it. Everybody knows the password: change it ("passwd") before you ever let another computer in.
#   End it with "sudo halt" inside. MEM=4G, RDP=3389 and SSH=2222 are yours to choose.
disk=${1:?which disk? sh soul-os.sh FILE.qcow2}
if [ -w /dev/kvm ]; then fast="-accel kvm -cpu host"; else fast="-accel tcg,thread=multi"; echo "No KVM here: it runs, but many times slower, and its clock may be wrong" >&2; fi
echo "starting; in about half a minute: RDP to 127.0.0.1:${RDP:-3388}, user soul, password soul"
# shellcheck disable=SC2086
exec qemu-system-x86_64 $fast -m "${MEM:-3G}" -nodefaults -display none -vga std -serial "file:$disk.log" -drive "file=$disk,format=qcow2" \
    -nic "user,model=e1000,hostfwd=tcp:127.0.0.1:${SSH:-2226}-:22,hostfwd=tcp:127.0.0.1:${RDP:-3388}-:3388"
