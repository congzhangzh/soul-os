# 4. Four ways to start a Hurd

State: half. Ways 1 and 2 are proved from nothing to a login, and way 1 also on a clean machine at GitHub. Way 3 is proved on our own machine only: at GitHub it starts and lets one log in, but a file written there did not
reach the server. Way 4 has shown the installer's menu, and was not followed to the end.

A port that only its makers can start stays with its makers. So each way is one script, in [`hurd/start`](../../hurd/start), and needs Linux with Docker or Podman. KVM makes it fast.

| | Way | For whom | What comes out |
|---|---|---|---|
| 1 | `1-debootstrap.sh`: a disk from Debian's packages | who wants to know what is inside, or to change it | a small disk, ready for ssh |
| 2 | `2-installer.sh`: Debian's own installer, without questions | who wants what Debian offers, as Debian makes it | the official system |
| 3 | `3-nfs.sh`: no disk, files from a server | who builds on Linux and runs on the Hurd | a machine that forgets, with a folder that does not |
| 4 | `netboot/custom.ipxe`: an entry for netboot.xyz | who has a network and a real or virtual machine | the installer, chosen from a menu |

## Way 1: from packages to a disk

debootstrap [23] unpacks packages on Linux and then lets the new system finish its own installation. The second half needs the Hurd itself, since its programs do not run on Linux. So the first boot is not a login; it
is the rest of the installation, and the machine turns itself off when it is done.

- **Time:** 2 minutes 19 seconds, with KVM and the packages already downloaded; 165 packages.
- **The same every time:** the packages come from a frozen day of Debian's archive [24], not from "today". That makes the contents repeatable. The disk is not identical bit for bit, which is what "reproducible"
  means in the strict sense [25].
- **Proof:** login by ssh with a key made for this disk, its own name, network by DHCP, a page fetched by HTTP, `apt-get check`, a clean end.

What was in the way: a container without root may not make device files; the boot loader had to be put on a disk that no machine had started; and the order in which the Hurd's first servers start is known only to its
own packages.

## Way 2: Debian's installer, without questions

Debian's installer reads its answers from a file (*preseeding* [26]). The file is put into the official image; nothing else in it is changed. The password of the administrator is random for each run, and a key opens ssh.

- **Time:** seven and a half minutes, then a login after 23 seconds.
- **Proof:** one complete installation, started twice: 335 packages, none broken, network. It has not been repeated from the beginning.
- **The trap: memory.** With 2 GB one installation stood still while it read the list of Debian's packages. The installer's screen showed nothing; only the kernel's own console said *unable to recycle any page*: it found no
  memory that it could free. With 4 GB the CD cannot be mounted; likely because QEMU then puts a part of the memory where the CD drive's driver cannot reach it. With 3 GB both work, so the script takes 3. Two earlier runs had
  stopped before that, at the kernel package; that they had the same cause is not shown.

## Way 3: no disk at all

The machine loads a small system into memory over the network and then mounts a folder of the Linux host by NFS. One can edit and compile on Linux and run on the Hurd in the next second. When the machine breaks, a restart repairs it.

**Proof:** reading, writing, renaming, deleting, and a program started from that folder. This way found the bug in the NFS client (section 3.8), because it used another server than everybody else.

**Open:** the same proof on a clean machine. There the login works, but a file written in the folder does not arrive. The proof above used an NFS client with our newest patch, built by hand; whether the released client or only the timing is to blame is being looked at.

Also open: the whole system cannot live on NFS yet. Shared libraries need `mmap`, which the client does not have.

## Way 4: a menu entry

netboot.xyz [27] is a boot menu that loads systems over the network, and it takes entries of one's own. The Hurd's kernel needs to be given several files with arguments, in a form that the loader below the menu (iPXE [28])
does not offer for 64-bit Hurd as we tried it. So the entry loads Debian's small installer image whole, by MEMDISK [29], which makes a disk out of memory.

**Open:** a complete installation this way, and an entry in the public menu, so that nobody needs ours.
