# Technology report: the whole system in memory

*Fifth batch of 2 January 2027. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/README.md).*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| to try the desktop, one had to make a disk | there was no image to start from | one file for DVD and stick, which loads the system into memory | two scripts and some minutes → one file | the final image started 3 of 3 times |
| with UEFI the machine started again and again | the kernel did not find the ACPI tables | the boot menu uses the second edition of GRUB's protocol with UEFI | 0 of 4 starts → 3 of 3 | the cause was read from the stopped kernel's memory |
| with UEFI a login, but no desktop | the console ended, because its font was not installed | one more package from Debian | no screen → the desktop | seen, and a picture is taken by the test |

All of it in virtual machines. No real computer has been tried.

## 1. Who reads the stick?

A system that starts from a USB stick needs a driver for that stick, before it has anything else. The Hurd's way there would be long. So the Hurd does not read it. GRUB loads all files while the computer's own firmware still serves the disks: the kernel (255 KB), two small programs for the first steps (the file system and the loader of programs), and one large file, `root.gz`, with
everything else.

The kernel keeps that file as a disk in memory, `rd0`. Then the file system's server, `ext2fs`, opens `gunzip:device:rd0`. That is a store, the Hurd's word for a place where bytes come from, and stores can be stacked: this one unpacks what the one below it gives. Nobody had to write a line of C for it. The pieces were there.

The price is memory. The packed file (300 MB) and the unpacked system are both in it. Just after the start, with both desktops running, about 2 GB are used:

| The machine has | Free after the start |
|---|---|
| 4 GB | 2.0 GB |
| 3 GB | 1.0 GB |
| 2.5 GB | 0.5 GB |

The file system has no journal. A journal protects a disk against a sudden end, and here a sudden end leaves nothing to protect.

## 2. UEFI: a machine that only starts again

With BIOS the image came up at once. With UEFI the menu appeared, the files were loaded, the screen turned dark, and the menu appeared again. No message.

So the emulated machine was told to stop where it would have started again, and the kernel's messages were read out of its memory. The last one: *APIC initialization failed (no ACPI RSDP found)*.

The RSDP is the address of a table, and that table leads to everything a modern PC says about itself. With BIOS it lies in the first megabyte, and a kernel can look for it there. With UEFI it can lie anywhere. The firmware tells the boot loader where, and the boot loader must hand it on. The first edition of GRUB's protocol, *multiboot*, has no field for it. The second one,
*multiboot2*, has [34]. GNU Mach reads it there and only there. It was ready; our menu had asked in the old way.

The change is one line in the menu: with UEFI, `multiboot2` instead of `multiboot`.

## 3. A login without a screen

Now the system came up, and ssh answered. The screen stayed dark. The desktop's log: no `/dev/cons/kbd`. That is the keyboard, and the Hurd's console offers it. The console had ended.

With BIOS the graphics card has a text mode, and the letters come out of the card. UEFI has no text mode, so the console must draw each letter itself, and for that it needs a font. On the disk was a link to one: `/usr/share/hurd/vga-system.bdf`, and it pointed into a package that was not there. Debian's `hurd` package only recommends it, and our disk leaves recommended packages out to stay small.
The console said *Function not implemented*, and ended.

`desktop.sh` now installs the package (`bf-utf-source`, 1 MB to load, 10 MB on the disk).

**What we learned:** a small system is made by leaving things out, and each thing that is left out is a claim that nobody needs it. Here it was true for every machine that we had tried, and false for the first one of another kind.

## 4. Numbers

From the choice in the menu until the system answers, with KVM on a computer that did other work too:

| Started as | Seconds |
|---|---|
| DVD, BIOS | 25, 27, 28, 29 |
| stick, BIOS | 14 |
| stick, UEFI | 17, 14 |

The file has 344 MB. Making it from a finished disk takes 44 seconds, and everything from nothing 7 minutes, when the packages are there already.

**How often tried.** The final image: three starts by the test, as a DVD, as a stick with UEFI, and as a stick by the first menu entry, where neither ssh nor remote desktop may answer. All three good, each with a picture of the locked desktop. Then once by hand: a wrong password is refused, the right one opens the desktop. Two earlier images, made the same way: seven starts, all came up.

**When it is full.** One file was written until nothing more fitted. Programs said *No space left on device*, desktop and login went on, and after the file was deleted all was well.

## 5. Open

| What | What we know |
|---|---|
| a real computer | the server for the screen knows only the card that QEMU and Bochs show. It could take the plain picture that the firmware offers; that is the plan (chapter 7 of the book) |
| VirtualBox, VMware and others | not tried |
| without KVM | tried once, on a busy computer: the system came up after about three minutes, and the screen stayed black. The Hurd's console waits a fixed time for its own start, gave up (*Connection timed out*), and without the console there is no keyboard and no desktop |
| from the network, by iPXE or netboot.xyz | not tried with this image; next |
| an installer | there is none |
| long browsing | not tried until the room is full |
