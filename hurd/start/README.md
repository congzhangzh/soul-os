# Four ways to start a Hurd

Each is a script that anybody can repeat: a Linux computer, Podman or Docker, no root. Everything else (debootstrap, QEMU, GRUB, iPXE, an NFS server) is in a tool container that the scripts build by themselves (`Containerfile`).

| | Way | Command | Good for |
|---|---|---|---|
| 1 | A disk from Debian's packages | `./1-debootstrap.sh` | development: the same moment of Debian's archive gives the same packages, and you choose them |
| 2 | Debian's own installer, hands-free | `./2-installer.sh` | the system as Debian makes it |
| 3 | No disk: the system comes over the network into memory, your work is on NFS | `./3-nfs.sh` | many machines, fresh at each start |
| 4 | From the menu of [netboot.xyz](https://netboot.xyz) | `netboot/custom.ipxe` | a real computer, without a stick or CD |

After 1 or 2, start the machine and log in, with the key that the scripts made (there are no passwords):

```
./run.sh debootstrap          # or: ./run.sh installer
ssh -i out/key -p 2226 root@127.0.0.1
```

With the desktop: `./desktop.sh` after way 1, then `./run.sh desktop` and a VNC viewer on 127.0.0.1:5900 ([more](../desktop/README.md)).

## The desktop without installing: one image for a DVD and a USB stick

```
./1-debootstrap.sh && PUBLIC=1 ./desktop.sh && ./live.sh      # makes out/soul-live.iso
./live.sh dvd                                                 # or: stick, uefi; then a VNC viewer on 127.0.0.1:5900, name soul, password soul
```

With any QEMU: `qemu-system-x86_64 -accel kvm -cpu host -m 4G -vga std -cdrom soul-live.iso -nic user,model=e1000`.

- **For virtual machines, so far.** The screen's server knows only the card that QEMU and Bochs show; on a real computer no desktop would appear.
- **Memory:** 4 GB is our advice. It comes up with 2.5 GB, but little is left for programs.
- **Nothing is kept.** The whole system is in memory: no disk is touched, and when the machine is turned off, all that you made is gone. About 200 MB are free for your files; then programs say "No space left on device".
- **The network:** the first entry of the menu lets nobody in, because everybody knows the password. The second one starts ssh and RDP.
- **How:** GRUB loads the kernel and the packed system (`root.gz`) through the computer's own BIOS or UEFI, so the Hurd needs no driver for the stick. The kernel keeps the file as a memory disk, and the root file system unpacks it into its own memory. With UEFI the kernel is started by the second edition of GRUB's protocol (`multiboot2`): only that one says where the ACPI tables are, and without them the kernel stops.
- **Licences:** GRUB is under the GPL, version 3 or later; the kernel, the Hurd and Debian's packages are under their own, in `/usr/share/doc`. `SOURCES.txt` in the image names each package, its version and where its source lies.

`./test.sh live ./live.sh dvd` (or `stick`, `uefi`) starts the image, logs in by the second entry and looks at the desktop; with `ENTRY=1` it checks that the first entry lets nobody in.

**State (2 January 2027):** 1, 2 and 3 are proved from nothing to a login; 4 was seen up to the installer. [More](../../docs/hurd-book/04-start.md)

Files that Debian does not have yet come from this repository's [release](https://github.com/congzhangzh/soul-os/releases/tag/hurd-parts-20270102.5). Way 1 gets a kernel with a faster clock (the second entry of the boot menu is Debian's own; `KERNEL=debian` leaves ours out). Way 3 runs on the same kernel and gets a repaired NFS client.

The disk of way 1 has no journal: after a hard stop the next start may wait for a person who repairs it (`fsck`). End the machine with `halt`. A journal would repair it alone, but with one a new system can stand still ([the count](../speed/README.md)).

`./test.sh debootstrap ./run.sh debootstrap` starts a machine, logs in, looks whether packages and network are in order, and ends it; GitHub does that with ways 1 and 3 on a clean computer at each change.

`./run.sh desktop & python3 film.py 5900 out/soul-os.webp` films a locked desktop disk as a person would use it: password, terminal, browser, two windows, overview. It needs Pillow. GitHub records the film anew at each build of the desktop.

Everything the scripts make lies in `out/`. With KVM (`/dev/kvm`) each way takes minutes, without it hours. Podman without root needs the package `crun` to use KVM; else the scripts take Docker if it is there.
