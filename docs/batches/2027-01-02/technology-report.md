# Technology report: a Hurd by one script, its clock, its files

*Batch of 2 January 2027: releases v20270102.1, .2 and .3. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/README.md), chapters 4 to 6.*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| a pause of 1 ms takes 20 | 100 clock ticks a second, and a wait is rounded up | 1000 ticks | 20,000 → 2,000 µs | measured, three runs |
| pipes, sockets, `poll`, asking for the time are slow | each look at the clock read the HPET, which KVM emulates: 6.4 µs every time | the processor's own counter between two ticks | time 6.7 → 0.20 µs, pipe 22 → 3.6, socket 44 → 8.3 | measured, three runs |
| creating and deleting a file takes 421 µs, and a hard stop may need a person | each change of a folder is written at once; nobody can know in which order the last writes arrived | a journal was tried and **taken back** (section 2) | unchanged: 421 µs | measured |
| no easy way to a Hurd | — | three scripted ways | login from nothing | ways 1 and 3 on GitHub's clean machine, way 2 twice on ours |
| `uv` does not know the system | three libraries and its own list of platforms | three patches | runs | version, environment, packages, a compiled one |

Setting: a virtual machine with one processor and KVM, idle, medians. Nothing was tried on a real computer, and the hard stops ended the virtual machine from outside; no real power cut.

## 1. The clock: two changes

**What we believed.** A message between two programs costs 5 to 10 microseconds on the Hurd; so everything that is made of messages must be slow. **What was true.** A message costs 0.2. The rest was the clock.

GNU Mach looks at the time whenever it changes from one thread to another, to count what each one used. It read the HPET for that. On a real computer this is a slow read; under KVM it leaves the virtual machine, and QEMU answers. One look: 6.4 µs. A
byte through a pipe needs several changes, so several looks.

The patch reads the processor's counter (TSC), measured once against the HPET at the start, and only for the time since the last tick. An error therefore cannot grow for longer than a thousandth of a second. The second patch raises the ticks from 100 to 1000 a second. Its price:
an idle machine uses 0.9 to 1.0 % of a processor instead of 0.5.

Files: `hurd/patches/gnumach-1-clock-1000.patch`, `gnumach-2-processor-counter.patch`; the measurements are in `hurd/speed/`.

**Checked with it:** 76 of 76 cases for the event calls, Wayland's 148 cases three times with the same result as before, 50 of 50 for PipeWire. Sound in blocks of 512 and 256 frames now keeps its rhythm; blocks of 128 did in one of two runs.

## 2. Files: a cure that we took back

The file server that Debian ships can keep a journal already; the disks are made without one. On test machines it did what we hoped:

| Microseconds | Without | With |
|---|---|---|
| create | 207 | 7.9 |
| delete | 204 | 7.3 |
| stat | 6.4 | 9.6 |
| read 1 byte | 3.6 | 5.3 |

A machine that was cut off in the middle of its writing came back by itself, with the saved files whole. All our tests were green. Then GitHub's clean machine made a new disk, and the new system stood still in its first start, for 40 minutes, before the first package was unpacked. So we counted first starts:

| | Debian's kernel | our kernel with the faster clock |
|---|---|---|
| without a journal | 0 of 81 stood still | 0 of 173 |
| with a journal | **10 of 57** | **46 of 65** |

(On our own computer and on GitHub's together.) So the journal alone is the fault, in the file server as Debian ships it; the faster clock only makes it far more frequent. *Our own mistake on the way:* our computer alone showed 0 of 19 with Debian's kernel, and for a quarter of an hour we believed, and wrote in the notes of release .3, that it takes both. No release carried the journal. The cause is found: two parts of the file server wait for each other. A repair is being tested.

*Lesson:* "it passed" is a number of tries, not a word. One start in two fails, and a test that starts once is green half of the time.

We also wrote a patch for disks without a journal (`hurd-ext2fs-1-directories.patch`, 16.5 µs). Its first form was as quick, and after a hard stop 49 of 50 saved files were broken. The order of the writes is the whole difference, and no speed test shows it.

## 3. Three ways to start, and what a clean machine taught

- **Way 1** unpacks Debian's packages on Linux; the first start of the Hurd finishes the installation. The packages come from one frozen day of Debian's archive.
- **Way 2** runs Debian's installer with the answers already given.
- **Way 3** has no disk: the system comes into memory, a folder comes from Linux by NFS. It needed a patch of Debian's in our kernel, for the disk in memory.
- **Way 4**, an entry for netboot.xyz, is not finished. It stops with *No root file system is defined*.

Two faults showed only on a clean machine, where nothing had been prepared by hand. Our NFS client lay on our own machine and in no public place. And Debian's client speaks UDP, while our server listened only to TCP. A third one showed when we used the new disk for real work: it lacked `debian-ports-archive-keyring`, so `apt-get update` refused the archive;
our test had asked only `apt-get check`, which looks at what is installed. The test now runs `apt-get update` and fails on the old disk.

## 4. uv

About 650 libraries, and three did not know the Hurd: `cap-primitives`, `aws-lc-sys`, and an allocator that is left out. uv itself needs one more system in its list. **Not solved:** nobody publishes a Python for the Hurd, so uv uses Debian's, and uv's own tests have not been run.

## 5. Open

| What | What we know |
|---|---|
| the kernel for several processors stands still under load | seen twice, once with an assertion in `vm_page_seg_free_to_buddy`, once without a word; being studied |
| a new system with a journal stands still | 10 of 57 first starts with Debian's kernel, 46 of 65 with ours; cause found, repair in test |
| a root file system stands still after `sync` | twice on one older machine; the cause is found, a repair is being tested |
| `stat` and small reads | 10 times macOS: four messages for one question |
| patches to the projects | prepared, none sent yet |
