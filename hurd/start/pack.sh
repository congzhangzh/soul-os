#!/bin/bash
# A disk to give away:  ./1-debootstrap.sh && PUBLIC=1 ./desktop.sh && ./pack.sh NAME      makes out/NAME.qcow2 (small), out/NAME.packages.txt and out/NAME.sha256
. "$(dirname "$0")/tools.sh"
name=${1:?a name, such as soul-os-hurd-20270102}; t=/root/t.raw; at="$t?offset=$((2048 * 512))"
qemu-img convert -O raw $OUT/desktop.qcow2 $t
e2fsck -fn "$at" > /root/check 2>&1 || { cat /root/check; exit 1; }
# nothing of the maker's: no key of root, no keys of the machine
for f in /root/.ssh/authorized_keys /etc/ssh/ssh_host_ed25519_key /root/.bash_history; do ! debugfs -R "stat $f" "$at" 2>/dev/null | grep -q '^Inode' || { echo "$f is on the disk: make it with PUBLIC=1" >&2; exit 1; }; done
# what is on it, and where the source of each Debian package lies
debugfs -R "cat /var/lib/dpkg/status" "$at" 2>/dev/null | awk -v a="$ARCHIVE" 'BEGIN { RS = ""; print "# Debian packages on this disk: name, version, source. Their source code: " a " and http://snapshot.debian.org/package/SOURCE/VERSION/" }
    /\nStatus: install ok installed/ { n = v = s = ""; c = split($0, l, "\n"); for (i = 1; i <= c; i++) { if (l[i] ~ /^Package: /) n = substr(l[i], 10); if (l[i] ~ /^Version: /) v = substr(l[i], 10); if (l[i] ~ /^Source: /) s = substr(l[i], 9) } print n, v, (s ? s : n) }' > $OUT/$name.packages.txt
qemu-img convert -O qcow2 -c -o compression_type=zstd $t $OUT/$name.qcow2
(cd $OUT; sha256sum $name.qcow2 > $name.sha256); mine $OUT/$name.*; ls -l $OUT/$name.*; wc -l < $OUT/$name.packages.txt
