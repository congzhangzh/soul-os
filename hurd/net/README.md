# tinc and an NFS client on Debian GNU/Hurd (amd64), first version

Two things Debian does not offer on the Hurd: a node of a tinc VPN, and an NFS client that talks to a Linux server of
today. Both work. Tested on 1 January 2027 in one virtual machine (QEMU/KVM, 1 CPU, 4 GB, Debian sid, hurd
0.9.git20261028), with the Linux side on the same computer. So the speeds below are upper limits of the software, not of
a real network.

| File | What it is |
|---|---|
| `build.sh` | builds and installs both, on the Hurd, as root: `./build.sh [tinc] [nfs]` |
| `start-tinc.sh` | starts a tinc network; writes its `tinc-up` when there is none |
| `start-at-boot` | starts a tinc network at every boot, once copied to `/etc/boot.d` |
| `mount-nfs.sh` | mounts an export |
| `hurd-route.c` | adds or removes a route (Debian has no `route` or `ip` for the Hurd); `build.sh` installs it |
| `../patches/tinc-1.1-gnu-hurd.patch` | for tinc 1.1, git 211e3dfaef32d8736962e25f0b096dad951b7104 (1.1pre18) |
| `../patches/hurd-nfs-1-fixes.patch`, `-2-mount-v3`, `-3-tcp`, `-4-handle-padding` | in this order, for the Hurd, git 21702377adec7cbab9671a1839d0c297e9d3b13d |

## tinc

The Hurd has no tun driver in its kernel. Its TCP/IP server, pfinet, makes the interface and offers it as `/dev/tun0`, one
raw IP packet per read or write. The patch adds a device for that and asks pfinet for the interface if it is missing.

    ./build.sh tinc
    # configuration in /etc/tinc/NETNAME, as on any system; Device = /dev/tun0 is the default
    ADDRESS=192.0.2.2 NETWORK=192.0.2.0/24 ./start-tinc.sh NETNAME

Measured, against a tinc node on Linux:

| Test | Result |
|---|---|
| ping from the Hurd, 200 packets | none lost, 0.8 ms on average |
| ping from Linux to the Hurd | none lost, 0.8 ms |
| TCP from the Hurd / to the Hurd (iperf3) | 29 / 25 to 39 Mbit/s |
| data path | direct, by UDP, packets up to 1518 bytes |
| ordinary network while the tunnel is up | works |
| two Hurd machines joined to each other | no packet lost, 2 ms; ssh answers through the tunnel |
| tincd stopped and started again; machine rebooted, then tincd started | works |

Limits:

- `Mode = router` only: pfinet's tunnel carries IP packets, no Ethernet frames.
- IPv6 inside the tunnel is not tested.
- An interface cannot be taken away again. After `tinc stop` it stays, without traffic, until the next boot.
- pfinet gives the interface the netmask /32, so the network behind the tunnel needs its own route: `hurd-route` in `tinc-up`.
- If pfinet cannot make the interface it ends, and the machine's whole network with it. Seen in its source, not in the tests.
  Have a console at hand the first time.
- tinc's own test suite does not run: its Python part waits without end before it starts tincd.
- Nothing starts tincd at boot by itself: see `start-at-boot`. Run by hand it works; a whole boot with it is not tested yet.

To join a real network: make the node's own key on the Hurd (`tinc -n NETNAME init NAME`; an invitation with `tinc join` is
not tested), add `Subnet = 192.0.2.2/32` to its host file, exchange host files with one node of the network, name that node
in `tinc.conf` (`ConnectTo = OTHER`), then start as above. Use an address and a name that nobody else there has.

A machine behind QEMU's own network (`-nic user`) joins through the computer it runs on: as `Address` in that
node's host file put the gateway the machine sees. That node sees it under an address of its own, which would mislead the others, so put `IndirectData = yes`
and `TCPOnly = yes` into the machine's `tinc.conf`: all its data then goes through that node. The node needs only the new
host file, no restart (seen with three nodes of a later build of tinc 1.1). The first one or two packets to a new member are lost while the keys are
exchanged. Look first at what the machine offers (ssh, a remote desktop): every member of the network can reach it from then on.

## NFS

The Hurd's own client, `/hurd/nfs`, speaks NFS 2 and 3, but only over UDP. Linux has dropped version 2 and answers
version 3 only over TCP unless its administrator turns UDP on. The patches add TCP (`--tcp`), version 3 of the mount
protocol, and repair what the tests ran into.

    ./build.sh nfs
    ./mount-nfs.sh 192.0.2.10:/srv/data /mnt/data
    settrans -fg /mnt/data          # unmount

Measured, against the NFS server in the Linux kernel (7.2) with its default protocols:

| Test | Result |
|---|---|
| list, read, write | work; the SHA-256 of 10 MB files is the same on both sides, both ways |
| speed, 10 MB | read 12 to 19 MB/s, write 29 to 31 MB/s |
| 4 readers and 4 writers at once | all SHA-256 right |
| folder with 500 files: list, `cp -a`, `diff -r` | the same |
| mkdir, rename, hard and symbolic links, chmod, chown, truncate, delete, df | work |
| another user than root | has their own rights, and no others |
| server away for 5 seconds during a write | the write waits, then goes on; SHA-256 right |
| server away, mounted with `--soft=2` | "Connection timed out" after about 2 seconds |
| a static or dynamic program started from the export; compiling in it | work |

Limits:

- **No mmap** ("No such device"). So shared libraries cannot be loaded from the export, and `git` cannot work in it.
  The client has no pager; that is the next larger piece of work.
- No file locks across machines, no NFS version 4, no Kerberos.
- One request after the other for each file, 8 KB per read. Over a distant line that is slow: with 50 ms there and back
  at most about 160 KB/s (calculated). `--read-size=65536` should help there; it works, but was not tried over a distant line.
- Now and then a transfer stands still for up to 3 seconds. The Hurd loses packets when more than 16 arrive in one burst:
  a Mach port holds no more messages than that. The client keeps its TCP window small to avoid it. Other programs that
  download over TCP meet the same loss.
- `cp -a` warns "failed to preserve authorship" for a file whose author is not its owner: the protocol has no author.
- Nothing mounts at boot.

To mount a real export: the server must offer NFS 3 over TCP (`rpcinfo -p SERVER` shows `100003 3 tcp`) and list this
machine in its exports. The client uses a port below 1024, as Linux asks by default. Behind an address translation, like
QEMU's user network, that port changes and the export needs the option `insecure`. Only that second case is tested. If the
portmapper (port 111) is not reachable, give both ports: `--mount-port=20048 --nfs-port=2049`. NFS 3 is not encrypted and
trusts the client's user numbers, so use it in a private network or through a tunnel.

If the server can turn on UDP (`udp=y` under `[nfsd]` in `/etc/nfs.conf`), the unpatched client works as well:
`settrans -a /mnt/data /hurd/nfs --nfs-program=3 192.0.2.10:/srv/data`.

## Building

- `gnumach-dev` must be as new as `libc0.3-dev`. With an older one no program that includes `<hurd.h>` compiles
  ("unknown type name processor_name_array_t"). The script asks for the newest; that also brings a new kernel for the next boot.
- meson needs `--wrap-mode=nodownload`, or it stops for a long time while it looks for libraries in the internet.
- The linker warns about an executable stack in the NFS client; the original has the same.
