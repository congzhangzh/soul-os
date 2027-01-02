#!/bin/bash
# The desktop on a disk of way 1:  ./1-debootstrap.sh && ./desktop.sh && ./run.sh desktop      then a VNC viewer on 127.0.0.1:5900 or an RDP program to 127.0.0.1:3388, user soul, password soul
# PASSWORD=...: of the user soul (default: soul; only your own computer can reach the machine).  PUBLIC=1: a disk to give away, without your key for root (pack.sh)
# It copies out/debootstrap.qcow2, starts the copy, adds Debian's packages and our archive (hurd/desktop/build.sh), and ends it. The first disk stays as it is.
. "$(dirname "$0")/tools.sh"
name=desktop; disk=$OUT/$name.qcow2; [ ! -e $disk ] || { echo "$disk is there already; move it away first" >&2; exit 1; }
[ -e $OUT/debootstrap.qcow2 ] || { echo "first: ./1-debootstrap.sh" >&2; exit 1; }
say() { echo "== $(date -u +%T) $*"; }
in_hurd() { LC_ALL=C ssh -i $OUT/key -p "$PORT" -o BatchMode=yes -o ConnectTimeout=5 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR root@127.0.0.1 "$@"; }

say "1/3 our parts"
parts=$(part hurd-desktop.tar.xz 5bcd3523a8d26fc4d11be82a9a7a05af06ea8c307ca47f090e6c96de81dbe5cf)
cp $OUT/debootstrap.qcow2 $disk.new
machine $name.make -no-reboot -drive file=$disk.new,format=qcow2 -nic "user,model=e1000,hostfwd=tcp:127.0.0.1:$PORT-:22" & qemu=$!
trap 'kill $qemu 2>/dev/null' EXIT
for _ in $(seq 150); do in_hurd true 2>/dev/null && break; kill -0 $qemu; sleep 2; done

say "2/3 Debian's packages, of the same moment as the disk ($SNAPSHOT)"
xz -dc "$parts" | in_hurd 'tar -xf - -C /'      # the new Hurd has no xz yet
proxy=; [ -z "${APT_PROXY:-}" ] || proxy="-o Acquire::http::Proxy=${APT_PROXY/127.0.0.1/10.0.2.2}"      # this computer, seen from the machine
keep=$OUT/packages/desktop; mkdir -p $keep; cache=/var/cache/apt/archives      # the downloads stay here for the next time
tar -C $keep -c . | in_hurd "tar -x --no-same-owner -C $cache"
in_hurd "set -e; export DEBIAN_FRONTEND=noninteractive
    for s in sid unreleased; do echo \"deb [check-valid-until=no] $ARCHIVE \$s main\"; done > /root/snapshot.list
    apt-get() { command apt-get -q -o Dir::Etc::sourcelist=/root/snapshot.list -o Acquire::Retries=8 $proxy \"\$@\"; }
    apt-get update
    apt-get install -y --no-install-recommends \$(cat /usr/local/share/doc/hurd-desktop/packages.txt) \
        python3-gi python3-gi-cairo python3-cairo gir1.2-gtk-4.0 dconf-cli dbus librsvg2-common adwaita-icon-theme fonts-cantarell fonts-dejavu-core xkb-data \
        gir1.2-webkit-6.0 ca-certificates sudo adduser
    rm /root/snapshot.list" > $OUT/$name.make.apt.log 2>&1 || { tail -20 $OUT/$name.make.apt.log; exit 1; }

in_hurd "cd $cache; tar -c *.deb; apt-get clean" | tar -x --no-same-owner -C $keep; mine -R $keep

say "3/3 your account, and the desktop starts with the machine"
# on the Hurd useradd stops after the first file of /etc/skel, so the files are copied once more
printf 'soul:%s\n' "${PASSWORD:-soul}" | in_hurd 'set -e; id soul > /dev/null 2>&1 || useradd -m -s /bin/bash soul; cp -r /etc/skel/. /home/soul; chown -R soul:soul /home/soul; chpasswd; adduser -q soul sudo'
in_hurd 'mkdir -p /etc/boot.d; printf "#!/bin/sh\n( sleep 6; exec /usr/local/bin/soul-rdp start ) > /var/log/soul-rdp.log 2>&1 < /dev/null &\n" > /etc/boot.d/soul-rdp; chmod 755 /etc/boot.d/soul-rdp'
[ "${SOUND:-}" = 1 ] || in_hurd 'chmod a-x /usr/local/bin/pipewire-session'      # sound is still being tested. SOUND=1 starts it: the machine can stand still with it; not with files you need
# the system's own words go to the serial port; these stand on the screen until the desktop comes
in_hurd 'cat /boot/grub/grub.cfg' | awk '{ print } /^menuentry / { for (i = 0; i < 9; i++) print "  echo"; print "  echo \"                                  Soul OS\"\n  echo\n  echo \"                 Your desktop will be here in a few seconds.\"" }' > /root/menu
grep -q "Soul OS" /root/menu; in_hurd 'cat > /boot/grub/grub.cfg' < /root/menu
in_hurd 'set -e; mkdir -p /etc/boot.d; printf "#!/bin/sh\n( for i in \$(seq 150); do [ -e /dev/cons/kbd ] && [ -e /dev/cons/mouse ] && break; sleep 0.2; done; LOCKED=1 exec /usr/local/bin/soul-screen start ) > /dev/null 2>&1 < /dev/null &\n" > /etc/boot.d/soul-screen; chmod 755 /etc/boot.d/soul-screen
    grep -q boot.d /etc/rc.local || echo "run-parts /etc/boot.d" >> /etc/rc.local
    rm -f /etc/ssh/ssh_host_*; [ "'"${PUBLIC:-}"'" != 1 ] || { rm -rf /root/.ssh /root/.bash_history /var/log/*.log /var/cache/apt/*.bin /tmp/*; : > /etc/machine-id; rm -f /var/lib/dbus/machine-id; }
    sync; halt' || true
for _ in $(seq 60); do grep -aqiE 'halted|In tight loop|power off' $OUT/$name.make.log && break; kill -0 $qemu 2>/dev/null || break; sleep 1; done
kill $qemu 2>/dev/null || true; wait $qemu 2>/dev/null || true; trap - EXIT
mv $disk.new $disk; mine $disk $OUT/$name.make*; say "ready: $disk     ./run.sh $name, then a VNC viewer on 127.0.0.1:5900 or an RDP program to 127.0.0.1:3388, user soul, password soul"
