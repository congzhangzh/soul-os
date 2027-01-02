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

## TCP over a long line

Everything that leaves the Hurd by TCP goes through pfinet, whose TCP is that of Linux 2.2. It takes each lost packet for a sign that the line is crowded, and halves its speed. On a long line that loses
a few packets in a hundred by chance, next to nothing is left. Three patches change that, and a fourth repairs a fault with tunnels, in this order, for Debian's hurd 0.9.git20261028-5:

| Patch in `../patches/` | What it does |
|---|---|
| [`hurd-pfinet-1-long-paths.patch`](../patches/hurd-pfinet-1-long-paths.patch) | on paths of 30 ms and more: measures how many packets really arrive in one round trip, and does not go below that. Goes above it by half, to notice when the line can carry more, and by as much again at the beginning |
| [`hurd-pfinet-2-round-trip-at-accept.patch`](../patches/hurd-pfinet-2-round-trip-at-accept.patch) | measures the round trip already when a connection is accepted. Without that, the first lost packet cost 3 seconds, the next 6, then 12 |
| [`hurd-pfinet-3-lost-retransmissions.patch`](../patches/hurd-pfinet-3-lost-retransmissions.patch) | when a packet sent again is lost too: sends a few instead of one, and waits longer only after six failures in a row; not when the line is crowded |
| [`hurd-pfinet-4-tunnel-lock.patch`](../patches/hurd-pfinet-4-tunnel-lock.patch) | for VPNs: frees a packet that was read from a tunnel with the lock of the TCP code held. Applies alone, too |

The idea of the first is that of [BBR](https://www.ietf.org/archive/id/draft-cardwell-iccrg-bbr-congestion-control-00.txt), in a much simpler form: no even spacing of the packets, no search for the shortest round trip.

Measured with the first three on an artificial line (Linux' netem): 270 ms there and back, 20 Mbit/s, chance losses towards the receiver. 3 MB, kbit/s, the middle one of three runs, all senders at once:

| Packets lost | pfinet before | pfinet with the patches | Linux, Reno | Linux, CUBIC | Linux, BBR |
|---|---|---|---|---|---|
| none | 1780 | 2906 | 6959 | 3568 | 4380 |
| 1 % | 582 | 3455 | 499 | 1297 | 5917 |
| 3 % | 305 | 3172 | 317 | 368 | 6078 |
| 7 % | 169 | 2256 | 162 | 186 | 5300 |
| 15 % | 86 | 1425 | 105 | 104 | 4219 |

With losses in both directions it is harder, since the confirmations get lost too. 1.5 MB, several runs, kbit/s from the slowest to the quickest: with 15 % lost each way 0 to 74 before, 556 to 978 with the patches, 1242 to 1995 for Linux
with BBR; with 25 % 358 to 794 with the patches, 0 to 1918 for BBR. The longest pauses in those runs of ours were 10 and 11 seconds; most were 1 to 6.

For a remote desktop the time until a picture is there counts more. 20 pictures on one standing connection, half a second of pause after each; seconds, the middle one / nine of ten were quicker than:

| Packets lost, size | before | with the patches | Linux, BBR |
|---|---|---|---|
| 2 %, 40 KB | 0.92 / 1.73 | 0.55 / 0.56 | 0.67 / 0.93 |
| 2 %, 150 KB | 3.26 / 5.10 | 0.60 / 1.46 | 0.83 / 0.94 |
| 7 %, 40 KB | 2.32 / 3.01 | 0.56 / 1.00 | 0.74 / 1.00 |
| 7 %, 150 KB | 7.02 / 9.47 | 1.10 / 2.38 | 0.96 / 1.23 |

**Standstills on a short line.** Many transfers of 1 KB to 2 MB, eight at once, for 400 seconds, no delay and no chance losses. Side by side, with the first two patches: before, 109 of 15,037 transfers stood still for more than
2.5 seconds, the longest for 92; with the patches 4 of 15,035, the longest for 3.1. With all patches, in a run of its own: 1 of 34,165, for 4.9 seconds, and none failed. What is left begins with packets that get lost inside the Hurd: the
kernel keeps at most 16 waiting messages for the network server.

**When the line really is crowded** (2 Mbit/s, a short queue, no chance losses) it must not push. Alone it gets 1526 to 1742 kbit/s in five runs, and 4 to 9 % of the packets are dropped (before 1661 and 4 %, Reno 1844 and 2 %, BBR 1777 and 3 %,
one run each). Beside a Reno sender, measured with the first patch only, it takes more than its half: 1182 to 473, much like BBR (1392 to 413). A first version always sent twice of what arrives; it did worse than the old code here, and was changed.

**What stays as it was:** the speed on paths under 30 ms, and peers without SACK or timestamps.

**On a real line, through a VPN:** from a virtual machine to a server far away, about 200 ms, 7 to 15 % of the pings lost. 1.5 MB arrived whole 15 of 15 times in 7.9 to 18.4 seconds with all four patches; with Debian's pfinet 1 of 4 within 90 seconds. Without the
fourth patch the first files went through, and then the whole machine came to be late: a pause of 10 ms took up to 1.3 seconds, with it 0.044. The [report](../../docs/batches/2027-01-02-long-line/technology-report.md) tells how it was found.

**Limits:** it helps what the Hurd *sends*; for what it receives, the sender decides. There was no long run yet. IPv6 uses the same code and was not tested.

To build it: Debian's source of the hurd package, `patch -p1`, `configure`, then `make` in the libraries pfinet needs and in `pfinet`. The new `/hurd/pfinet` is used from the next start.

## Building

- `gnumach-dev` must be as new as `libc0.3-dev`. With an older one no program that includes `<hurd.h>` compiles
  ("unknown type name processor_name_array_t"). The script asks for the newest; that also brings a new kernel for the next boot.
- meson needs `--wrap-mode=nodownload`, or it stops for a long time while it looks for libraries in the internet.
- The linker warns about an executable stack in the NFS client; the original has the same.
