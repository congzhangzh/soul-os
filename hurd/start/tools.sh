# Common to all ways; the scripts read it with "." and run themselves again inside the tool container.
#   OUT=folder      where disks, keys and logs go (default: out, beside the scripts)
#   ENGINE=docker   or podman; found by itself
#   KERNEL=debian  Debian's own kernel alone (default: ours with the faster clock first in the menu, Debian's second)
#   SNAPSHOT=...    the moment of Debian's archive that is used: the same moment gives the same packages, today and in years
#   APT_PROXY=http://127.0.0.1:3142    a cache for Debian's packages on this computer, if you have one (default: none)
set -euo pipefail
SNAPSHOT=${SNAPSHOT:-20270101T183840Z}
ARCHIVE=http://snapshot.debian.org/archive/debian-ports/$SNAPSHOT
if [ -z "${IN_TOOLS:-}" ]; then
    here=$(cd "$(dirname "$0")" && pwd); OUT=${OUT:-$here/out}; mkdir -p "$OUT"; OUT=$(cd "$OUT" && pwd)
    kvm=()
    if [ -w /dev/kvm ]; then kvm=(--device /dev/kvm); else echo "No KVM here: the Hurd runs emulated, many times slower" >&2; fi
    # Podman without root: the right to use KVM is a group of yours, and only the runtime crun carries it into the container
    podman_kvm() { [ "$(id -u)" = 0 ] || podman info -f '{{.Host.OCIRuntime.Name}}' 2>/dev/null | grep -q crun; }
    if [ -z "${ENGINE:-}" ]; then
        if command -v podman > /dev/null && { [ -z "${kvm[*]}" ] || podman_kvm; }; then ENGINE=podman
        elif docker info > /dev/null 2>&1; then ENGINE=docker
        elif command -v podman > /dev/null; then ENGINE=podman; echo "Podman needs the package crun to use KVM; without it the Hurd runs emulated, many times slower" >&2
        else echo "Podman or Docker is needed" >&2; exit 1; fi
    fi
    case $ENGINE in *podman) [ -z "${kvm[*]}" ] || ! podman_kvm || [ "$(id -u)" = 0 ] || kvm+=(--group-add keep-groups) ;; esac
    "$ENGINE" image inspect hurd-start > /dev/null 2>&1 || "$ENGINE" build --network host -t hurd-start -f "$here/Containerfile" "$here"
    tty=(); [ ! -t 0 ] || tty=(-it)
    exec "$ENGINE" run --rm "${tty[@]}" "${kvm[@]}" --network host --name "hurd-start-$(basename "$0" .sh)" -e IN_TOOLS=1 -e SNAPSHOT="$SNAPSHOT" -e OWNER="$(id -u):$(id -g)" \
        -e SIZE="${SIZE:-}" -e MEM="${MEM:-}" -e MEM_LIVE="${MEM:-}" -e PORT="${PORT:-}" -e KERNEL="${KERNEL:-}" -e PATIENCE="${PATIENCE:-}" -e APT_PROXY="${APT_PROXY:-}" -e VNC="${VNC:-}" -e RDP="${RDP:-}" -e PASSWORD="${PASSWORD:-}" -e PUBLIC="${PUBLIC:-}" -v "$here:/start:ro" -v "$OUT:/out" hurd-start "/start/$(basename "$0")" "$@"
fi
[ -z "${APT_PROXY:-}" ] || export http_proxy=$APT_PROXY
OUT=/out; SIZE=${SIZE:-8192}; MEM=${MEM:-2G}; PORT=${PORT:-2226}; T=/root/tree
mine() { case $ENGINE_ROOTLESS in yes) ;; *) chown "$OWNER" "$@" ;; esac; }      # the results belong to the person, not to root
ENGINE_ROOTLESS=no; [ "$(awk '{print $3; exit}' /proc/self/uid_map)" = 4294967295 ] || ENGINE_ROOTLESS=yes
accel() { if [ -w /dev/kvm ]; then echo "-accel kvm -cpu host"; else echo "-accel tcg,thread=multi"; fi; }

# part NAME SHA256: what Debian does not have yet, built from this repository (hurd/speed/build-gnumach.sh, hurd/net/build.sh nfs); prints the file
PARTS=https://github.com/congzhangzh/soul-os/releases/download/hurd-parts-20270102.5
part() {
    local f=$OUT/parts/$1; mkdir -p $OUT/parts
    [ -e "$f" ] || { curl -fsSL --retry 8 --retry-all-errors -o "$f.new" "$PARTS/$1" && mv "$f.new" "$f"; } || { echo "could not fetch $PARTS/$1" >&2; return 1; }
    echo "$2  $f" | sha256sum -c --quiet >&2 || return 1
    mine -R $OUT/parts; echo "$f"
}

# A key for root in every machine we make: no passwords
key() { [ -e $OUT/key ] || { ssh-keygen -q -t ed25519 -N '' -C hurd-start -f $OUT/key; mine $OUT/key $OUT/key.pub; }; }

# machine NAME ARGUMENTS...: QEMU with what every Hurd here gets; its words go to OUT/NAME.log
machine() {
    local name=$1; shift
    # shellcheck disable=SC2046
    qemu-system-x86_64 $(accel) -m "$MEM" -nodefaults -display none -vga std -serial "file:$OUT/$name.log" -monitor "unix:$OUT/$name.monitor,server,nowait" "$@"
}

# boot_entry TITLE KERNEL ROOT: an entry of GRUB's menu: the kernel, the buses, the disk driver, the file system, the program loader
boot_head() { printf 'serial --unit=0 --speed=115200\nterminal_output console serial\nset timeout=%s\n' "$1"; }
boot_entry() {
    cat <<G
menuentry "$1" {
  multiboot $2 root=$3 console=com0
  module /hurd/pci-arbiter.static pci-arbiter --host-priv-port='\${host-port}' --device-master-port='\${device-port}' --next-task='\${acpi-task}' '\$(pci-task=task-create)' '\$(task-resume)'
  module /hurd/acpi.static acpi --next-task='\${disk-task}' '\$(acpi-task=task-create)'
  module /hurd/rumpdisk.static rumpdisk --next-task='\${fs-task}' '\$(disk-task=task-create)'
  module /hurd/ext2fs.static ext2fs --multiboot-command-line='\${kernel-command-line}' --exec-server-task='\${exec-task}' -T typed '\${root}' '\$(fs-task=task-create)'
  module /lib/ld-x86-64.so.1 exec /hurd/exec '\$(exec-task=task-create)'
}
G
}

# package_list FILESYSTEM: what is on it, and where the source of each Debian package lies
package_list() {
    debugfs -R "cat /var/lib/dpkg/status" "$1" 2>/dev/null | awk -v a="$ARCHIVE" 'BEGIN { RS = ""; print "# Debian packages on this disk: name, version, source. Their source code: " a " and http://snapshot.debian.org/package/SOURCE/VERSION/" }
        /\nStatus: install ok installed/ { n = v = s = ""; c = split($0, l, "\n"); for (i = 1; i <= c; i++) { if (l[i] ~ /^Package: /) n = substr(l[i], 10); if (l[i] ~ /^Version: /) v = substr(l[i], 10); if (l[i] ~ /^Source: /) s = substr(l[i], 9) } print n, v, (s ? s : n) }'
}
# makers_traces FILESYSTEM: files that only the maker's own disk has (each machine makes its keys and certificate at its first start, so a disk that ran once has them too)
makers_traces() {
    for f in /root/.ssh/authorized_keys /etc/ssh/ssh_host_ed25519_key /root/.bash_history /home/soul/.config/freerdp /home/soul/.soul-rdp.log; do ! debugfs -R "stat $f" "$1" 2>/dev/null | grep -q '^Inode' || echo "$f is on the disk"; done
}
