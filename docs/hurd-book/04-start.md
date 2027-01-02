# 4. Four ways to start a Hurd

State: half. Ways 1, 2 and 3 are proved from nothing to a login. Way 4 has shown the installer, and was not followed to the end. The desktop also starts from one file, in virtual machines only.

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
- **The disk has no journal yet** (chapter 6). A machine that is killed in the middle of its work may stop at its next start with a question about the disk. End it with `halt`.
- **Proof:** login by ssh with a key made for this disk, its own name, network by DHCP, a page fetched by HTTP, `apt-get check`, `apt-get update`, a clean end.
- **What the first release got wrong:** the new system could not refresh its list of packages. The packages come from the archive of Debian's ports, which signs with a key of its own, and that key was not on the disk. Our test did not
  see it, because `apt-get check` looks only at what is installed. It showed when the disk was used for real work, a few minutes after the release. Now the test runs `apt-get update` too, and it fails on the old disk, as it should.

What was in the way: a container without root may not make device files; the boot loader had to be put on a disk that no machine had started; and the order in which the Hurd's first servers start is known only to its
own packages.

## Way 2: Debian's installer, without questions

Debian's installer reads its answers from a file (*preseeding* [26]). The file is put into the official image; nothing else in it is changed. The password of the administrator is random for each run, and a key opens ssh.

- **Time:** seven and a half minutes the first time, ten the second, because it loads over the network; then a login after 23 seconds.
- **Proof:** two complete installations from the beginning: 335 packages, none broken, network. Both on our own machine, not on a clean one. It keeps Debian's kernel, so 1000 sleeps of a millisecond take 22 seconds.
- **The trap: memory.** With 2 GB one installation stood still while it read the list of Debian's packages. The installer's screen showed nothing; only the kernel's own console said *unable to recycle any page*: it found no
  memory that it could free. With 4 GB the CD cannot be mounted; likely because QEMU then puts a part of the memory where the CD drive's driver cannot reach it. With 3 GB both work, so the script takes 3. Two earlier runs had
  stopped before that, at the kernel package; that they had the same cause is not shown.

## Way 3: no disk at all

The machine loads a small system into memory over the network and then mounts a folder of the Linux host by NFS. One can edit and compile on Linux and run on the Hurd in the next second. When the machine breaks, a restart repairs it.

**Proof:** reading, writing, renaming, deleting, and a program started from that folder. This way found the bug in the NFS client (section 3.8), because it used another server than everybody else.

**What the clean machine showed.** At GitHub the login worked, and a file written in the folder did not arrive. Two things had been true only on our own machine. Debian's NFS client speaks UDP, and the script's server listens only to TCP, so
the client waited for ever and the file went into the empty folder below it. And our own client, with which we had proved this way, was built by hand and lay in no public place. Now the script fetches it, and checks its sum.

**The disk in memory is a patch of Debian's.** The original source of the kernel does not have it. So our kernel with the faster clock (chapter 6), built from that source, could not start this way at first, and way 3 ran on Debian's: 1000
sleeps of a millisecond took 20 seconds. With Debian's patch added to ours they take 2, and the login comes after 23 seconds. *Lesson:* a distribution's kernel is more than its version number says; before replacing it, read its patches.

Also open: the whole system cannot live on NFS yet. Shared libraries need `mmap`, which the client does not have.

## And the desktop

A login is for people who like a login. `desktop.sh` takes a copy of way 1's disk and adds [Soul Desktop](https://github.com/congzhangzh/soul-desktop): then the machine shows a screen, a dock and a terminal, and one looks at it with a VNC viewer.

![A terminal on the Hurd, in Soul Desktop](../../hurd/desktop/desktop.png)

- **What comes from where:** 129 packages from Debian, and one archive of 12 MB with the parts that Debian does not have in the form we need: Wayland, the library that draws the windows (wlroots), the server for the graphics card, GTK, a terminal, a small browser, the server for remote desktop, and the desktop. (The first archive had 8 MB and no browser and no remote desktop; the number of packages and the times here are from that one.) Each is listed
  with its version, its sum, our patch and its licence, and a script builds all of them in a fresh Hurd.
- **Time:** the archive is built in a quarter of an hour on one processor. Adding the desktop to a disk takes 2 minutes when the packages are there already; the login then answers after 16 seconds, and the desktop is there some seconds later.
- **Proof:** the test starts the disk, sees the two halves of the desktop run, and takes a picture of the screen. By hand, over VNC and over remote desktop: a wrong password is refused, the right one opens the desktop, a click opens the terminal, and what one types arrives.
- **Two things that only a fresh machine showed.** The disk has no `xz`, so the archive could not be opened there; on the machine that built it, `xz` was of course installed. And a script that asks each program for its libraries stopped
  in silence at the first file that is not a program.
- **The limits:** the screen and the remote desktop are two sessions, a window of one does not show in the other. Sound goes over remote desktop only. The menu's *Preferences* does nothing, for there is no program to open a file with.

## The desktop without a disk

`live.sh` packs the finished desktop disk into one file, `soul-live.iso`, for a DVD and for a USB stick, for BIOS and for UEFI. The whole system runs in memory. It touches no disk, and it keeps nothing.

**How.** GRUB loads all files through the computer's own firmware, so the Hurd needs no driver for the stick. The kernel keeps the packed system as a disk in memory. The file system's server opens it as `gunzip:device:rd0`: one store on top of another, and the upper one unpacks what the lower one gives. Both pieces were in the Hurd already, and no C was written.

**Proof:** the final image started three of three times, as a DVD and as a stick, with BIOS and UEFI, and after the right password the desktop opened. It is there about half a minute after the menu. It wants 4 GB of memory.

**Two things that only UEFI showed.** The kernel learns the place of the ACPI tables only through the second edition of GRUB's protocol [34]; with the first one the machine started again and again, without a word. And the console, which has no text mode there, draws letters itself and needs a font that the small disk had left out. The story of both is in the [report of the fifth batch](../batches/2027-01-02-live/technology-report.md).

**The limits:** virtual machines only, and with KVM: without it the one start we tried ended with a login and a black screen. On a real computer no desktop would appear, because the server for the screen (section 3.3) knows only the card that QEMU and Bochs show. None has been tried.

## Way 4: a menu entry

netboot.xyz [27] is a boot menu that loads systems over the network, and it takes entries of one's own. The Hurd's kernel needs to be given several files with arguments, in a form that the loader below the menu (iPXE [28])
does not offer for 64-bit Hurd as we tried it. So the entry loads Debian's small installer image whole, by MEMDISK [29], which makes a disk out of memory.

**The trap: two dates.** The small image loads the rest of the installer from today's archive. Debian's last published image, of March 2026, no longer fits to that: the tool that makes the file system asked for a newer C library than the
image has. So the entry takes the image that Debian builds every day.

**How far it came.** With the daily image of 1 January 2027 and our answers from way 2, the installer starts, finds the network and loads its parts. Then the partitioner says *No root file system is defined* and begins again; the disk stays
empty. Why is not known: way 2 uses the same answers with the image of March, and there the disk is divided. The entry *Automated install* of the same image did not take what was typed; the one that is marked when the menu opens did.

**Open:** a complete installation this way, and an entry in the public menu, so that nobody needs ours.
