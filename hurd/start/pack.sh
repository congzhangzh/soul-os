#!/bin/bash
# A disk to give away:  ./1-debootstrap.sh && PUBLIC=1 ./desktop.sh && ./pack.sh NAME      makes out/NAME.qcow2 (small), out/NAME.packages.txt and out/NAME.sha256
. "$(dirname "$0")/tools.sh"
name=${1:?a name, such as soul-os-hurd-20270102}; t=/root/t.raw; at="$t?offset=$((2048 * 512))"
qemu-img convert -O raw $OUT/desktop.qcow2 $t
# a file or socket that was deleted while a program still had it open keeps its space when the Hurd halts: give that space back. Any other fault ends this, unrepaired
harmless='^$|^e2fsck |^Pass [1-5]: |^Deleted inode [0-9]+ has zero dtime\. |^Inodes that were part of a corrupted orphan linked list found\. |^Inode [0-9]+ was part of the orphaned inode list\. |^(Block|Inode) bitmap differences: |^(Free blocks|Free inodes) count wrong |^Fix\? |^[^ ]*: \*+ (FILE SYSTEM WAS MODIFIED|WARNING: Filesystem still has errors) \*+$|^[^ ]*: [0-9]+/[0-9]+ files '
e2fsck -fn "$at" > /root/check 2>&1 || true
if grep -vE "$harmless" /root/check; then echo "the file system has another fault than deleted files: this disk is not packed" >&2; exit 1; fi
echo "deleted files that still had space: $(grep -cE '^Deleted inode|^Inode [0-9]+ was' /root/check || true)"
e2fsck -fy "$at" > /root/check 2>&1 || [ $? = 1 ] || { cat /root/check; exit 1; }      # 1: repaired
e2fsck -fn "$at" > /root/check 2>&1 || { cat /root/check; exit 1; }
# nothing of the maker's: no key of root, no keys or certificate of the machine (each makes its own at its first start, so a disk that ran once is not packed)
for f in /root/.ssh/authorized_keys /etc/ssh/ssh_host_ed25519_key /root/.bash_history /home/soul/.config/freerdp /home/soul/.soul-rdp.log; do ! debugfs -R "stat $f" "$at" 2>/dev/null | grep -q '^Inode' || { echo "$f is on the disk: make it with PUBLIC=1" >&2; exit 1; }; done
# what is on it, and where the source of each Debian package lies
debugfs -R "cat /var/lib/dpkg/status" "$at" 2>/dev/null | awk -v a="$ARCHIVE" 'BEGIN { RS = ""; print "# Debian packages on this disk: name, version, source. Their source code: " a " and http://snapshot.debian.org/package/SOURCE/VERSION/" }
    /\nStatus: install ok installed/ { n = v = s = ""; c = split($0, l, "\n"); for (i = 1; i <= c; i++) { if (l[i] ~ /^Package: /) n = substr(l[i], 10); if (l[i] ~ /^Version: /) v = substr(l[i], 10); if (l[i] ~ /^Source: /) s = substr(l[i], 9) } print n, v, (s ? s : n) }' > $OUT/$name.packages.txt
# what was deleted still lies in the free blocks: zeros over it, and then the whole disk must not know the maker's key any more
dd if=$t of=/root/fs.raw bs=1M skip=1 conv=sparse status=none; zerofree /root/fs.raw; e2fsck -fn /root/fs.raw > /root/check 2>&1 || { cat /root/check; exit 1; }
dd if=/root/fs.raw of=$t bs=1M seek=1 conv=notrunc status=none; rm /root/fs.raw
! LC_ALL=C grep -aqF "$(cut -d' ' -f2 $OUT/key.pub)" $t || { echo "the maker's key is still in the disk" >&2; exit 1; }
qemu-img convert -O qcow2 -c -o compression_type=zstd $t $OUT/$name.qcow2
(cd $OUT; sha256sum $name.qcow2 > $name.sha256); mine $OUT/$name.*; ls -l $OUT/$name.*; wc -l < $OUT/$name.packages.txt
