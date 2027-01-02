# Try it without installing anything

*Fifth batch of 2 January 2027. What changes for you. The [technology report](technology-report.md) tells how.*

**In release 20270102.4 you had to make a disk first.** One script, then another, and some minutes of waiting, only to see whether you like it. Now there is one file, `soul-live.iso`, and you start it.

```
qemu-system-x86_64 -accel kvm -cpu host -m 4G -vga std -cdrom soul-live.iso -nic user,model=e1000
```

A menu comes up. It starts by itself after five seconds. Then a few words tell you what happens: the system is being loaded into memory, the name is `soul`, the password is `soul`. About half a minute later the locked screen is there, with its clock. You type the password, and the desktop opens.

**Nothing on your computer changes.** The whole system lives in the machine's memory. It touches no disk. Turn it off, and it is as if it had never been there. You can try everything, break everything, and start again.

**One file for many machines.** It starts as a DVD and as a USB stick, with the old kind of firmware (BIOS) and with the new one (UEFI). You don't have to know which one you have.

**The door to the network is closed at first.** Everybody knows the password, so the first entry of the menu lets nobody in from outside. If you want to come in by ssh or remote desktop, take the second entry.

## What is still not good

- **Virtual machines only.** Our screen knows one graphics card so far, the one that QEMU shows. On a real computer no desktop would appear, and we have not tried one. That is the next large step.
- **It needs hardware virtualisation (KVM).** That is how a processor helps a virtual machine. Without it the system started in our one try, but the screen stayed black.
- **It keeps nothing.** Your files are gone when you turn it off. To keep them, take [the disk](../../../hurd/start/README.md).
- **It wants memory.** Give it 4 GB. With 2.5 GB it starts, but little is left for your programs.
- **Its room is small.** About 200 MB are free. When they are full, a program says so, and the desktop goes on. We have not tried how long you can browse before that.
- **It cannot install itself yet.**
