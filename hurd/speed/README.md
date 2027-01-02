# Speed

What the system costs, and the repairs. The story with the reasons is chapter 6 of [the book](../../docs/hurd-book/06-speed.md).

| File | What it is |
|---|---|
| `osbench.c` | the same test for the Hurd, Linux and macOS: one number for each thing a program asks of the system |
| `clockbench.c` | Hurd only: how long waits of 1 to 17 ms take, what each way to read the time costs |
| `filebench.c` | what each step with files costs: create, close, delete, link, rename, folders; give it an empty folder |
| `mono.c` | reads the clock without a break: does it ever go back |
| `sound-blocks.sh` | PipeWire with blocks of 1024 down to 128 frames: does each sample come back |
| `signal-read.c` | does a program still get its data when a signal comes while it waits |
| `build-gnumach.sh` | GNU Mach with our patches, built on Linux in half a minute (`up` for one processor, `smp` for several) |

## Repair 1: the clock (two patches for GNU Mach, on upstream's 3f85993 of 2026-12-30)

- `../patches/gnumach-1-clock-1000.patch`: 1000 ticks a second instead of 100.
- `../patches/gnumach-2-processor-counter.patch`: the time between two ticks comes from the processor's counter and not from the HPET, a chip that QEMU
  plays: each look at it left the virtual machine and took 6.4 us. A message to the kernel takes 0.2 us. The library of pipes and local sockets asks for the time at
  each read and write, and so do `poll` and the start of a thread.

Microseconds, the median of three runs, one processor, 2 GB, KVM, idle; both kernels built from the same source with the same options:

| | before | after |
|---|---|---|
| sleep for 1 ms | 19,999 | 2,000 |
| ask for the time | 6.75 | 0.20 |
| a byte through a pipe | 21.6 | 3.6 |
| poll, nothing there | 24.7 | 3.6 |
| a byte to another thread and back (pipes) | 43.7 | 8.6 |
| a byte to another program and back (local socket) | 43.7 | 8.3 |
| start and end a thread | 19.2 | 7.3 |
| fork and wait | 168 | 112 |
| start a program and wait | 617 | 484 |
| read 1 byte of a file | 3.5 | 3.4 |
| stat | 6.7 | 6.4 |
| create and delete a file | 430 | 412 |

Files did not change: their time goes somewhere else, see repair 2.

**Sound.** With the block size forced, each sample compared, idle and with a program that eats the processor:

| frames in a block | before | after |
|---|---|---|
| 1024 (21 ms) | all right | all right |
| 512 (11 ms) | destroyed | all right |
| 256 (5 ms) | destroyed | all right; somebody was late one to three times, without a loss |
| 128 (3 ms) | destroyed | right in one run of two |

`web/pipewire/10-hurd.conf` still says 1024. With this kernel, 512 is safe and 256 worked. Without the forced size a test says nothing: `pw-play` asks for
100 ms and gets blocks of 2048.

**What it costs.** The load that an idle Hurd puts on one processor of the host, seen from outside:

| | 100 ticks, HPET | 1000 ticks, HPET | 1000 ticks, processor's counter |
|---|---|---|---|
| one processor | 0.5 % | 1.7 % | 0.9 to 1.0 % |
| four processors (SMP kernel) | 0.7 % | 4.1 % | 3.3 % |

Arithmetic in a busy machine lost 0.7 % with 1000 ticks and the HPET; with the counter the loss is smaller than the noise.

**Is the clock right?** Measured against the host: it loses 0.8 millionths (before: 15). With half a processor taken away from a busy machine: 0.4 millionths, where
the old kernel was wrong by 308. It never went back, in 100 million reads. A machine that is paused stays behind by the length of the pause, as before: the kernel counts ticks.
The counter is measured once, at the start; only the time since the last tick, 1 ms, comes from it, so a wrong measurement cannot add up.

**Tests.** On the old and on the new kernel the same: our eventfds 76 of 76; Wayland's 148 cases, three times, each with the same result; PipeWire's own 50 of 50.

**Limits**
- A sleep of 1 ms takes 2: it begins at a tick and ends at the second one after it. Less needs a timer that is set for the moment it is needed.
- Several processors: the counter is used only if the processor says that it is invariant. QEMU hides that; `-cpu host,+invtsc` shows it. (QEMU then
  refuses to save the running machine; that is from its documentation, not tried.) Without it the SMP kernel stays with the HPET and gets the faster ticks only.
- Debian's source of 2026-12-09 takes both patches, but needs upstream's 3f85993 as well: without it the counter cannot be measured under KVM.
- Not tested: a real computer, the 32-bit kernel with its Linux drivers (they keep their 100 ticks), Xen.

**A third patch** belongs to this kernel: `../patches/gnumach-3-memory-disk.patch`, from Debian's own package (by Jérémie Koenig). Upstream does not have it, and
without it our kernel could not start from a disk in memory, as way 3 of [`../start`](../start) does. With it, a machine without a disk logs in after 23 s, and 1000
sleeps of 1 ms take 2 s there instead of 20.

**A fourth patch** has nothing to do with speed: `../patches/gnumach-4-amx.patch` leaves the registers of AMX switched off. Without it, on new Intel processors, a shell
loses the output of its commands now and then. The story: [chapter 3](../../docs/hurd-book/03-how-it-works.md), section 3.9.

## Repair 2: files (a journal, or one patch for ext2fs)

**Do not use the journal yet, with any kernel.** On 2027-01-02 we counted first starts of a new system (way 1 of `../start`), on our computer and on GitHub's:

| stood still | with a journal | without |
|---|---|---|
| kernel with the faster clock (patches 1 and 2, or 1 to 3) | 18 of 34, 28 of 31 | 0 of 48, 0 of 125 |
| Debian's kernel | 0 of 19, 10 of 38 | 0 of 21, 0 of 60 |

Two parts of the file server wait for each other; the faster clock only makes it more frequent. A repair is being tested. Until then the start scripts make disks without a journal. What follows was measured on machines that did start.

Creating and deleting a file took 420 us, and macOS needs 29. The time was the disk's: each change of a folder was written at once, and the next change of the same
folder waited until the disk had it. The same steps on a tmpfs take 3 to 8 us. There are two ways out:

1. **A journal.** The file server that Debian ships (0.9.git20261028-5) has one, and then it does not write folders at once. Nothing to build: `tune2fs -j <partition>`
   while the file system is not in use, or `mke2fs -j` for a new one.
2. **`../patches/hurd-ext2fs-1-directories.patch`** for disks without a journal: folders go to the disk with the sync every 30 seconds, and always before an inode is
   written on purpose. It is made on Debian's source of that version.

Microseconds, medians, one processor, KVM, idle, the kernel of repair 1:

| | as shipped, no journal | as shipped, journal | patch, no journal |
|---|---|---|---|
| create and delete a file (`osbench`) | 421 | 25 | 16.5 |
| create | 207 | 7.9 | 6.1 |
| delete | 204 | 7.3 | 5.3 |
| rename | 212 | 8.9 | 7.9 |
| make a folder | 493 | 214 | 17 |
| delete a folder | 727 | 37 | 24 |
| stat (`osbench`) | 6.4 | 9.6 | 6.6 |
| read 1 byte (`filebench`) | 3.6 | 5.3 | 3.5 |

**What is left when the machine is killed.** QEMU is killed hard, then `e2fsck -p`, the repair that runs at boot without asking, looks at the disk. "A person" means that
the boot stops at a prompt:

| | as shipped, no journal | as shipped, journal | patch, no journal |
|---|---|---|---|
| 3 s after 200 new files, 20 folders and 50 saved files | a person | repairs itself | repairs itself |
| 12 s after the same | a person | not tried | repairs itself |
| 38 s after the same | repairs itself | not tried | not tried (an earlier form of the patch did) |
| in the middle of hard work by four programs | a person | repairs itself | **a person** |
| files saved with fsync and rename | none lost | none lost | none lost |
| new files of the last seconds, without fsync | gone | there, with the right length, but **only zeros inside** | gone |

Each case ran once or twice, so this says what can happen and not how often. First rounds of the test, two of them on disks that had been through a crash before,
were not all the same: as shipped, the disk once repaired itself 3 s after making files and folders alone, and once needed a person 40 s after.

**So: a journal, once it is repaired.** It is the only one of the three that came up alone after each crash, and it needs no new program. It costs 3 us at each `stat` and 2 us at each
small read. The patch is for disks that stay without one; with a journal it changes nothing.

An earlier form of the patch only left out the write. It was as quick, and after a crash 49 of 50 saved files were broken: the folder on the disk still named the old
inode, which was deleted there already. That is why the order matters, and why a test of speed alone is not enough.

Still right, with the patch and no journal, and with the journal and the file server as shipped: 76 of 76 checks of eventfds, Wayland's 148 cases three times with the same
result as before, PipeWire's 50 of 50. A whole machine with two journaled disks, killed while it worked, came back to the login by itself.
Not tried: a full disk, `--sync`, real hardware. Known limit of the patch: when the cache of the disk is full, or the kernel needs the memory, inodes can still go out
before the folders.
