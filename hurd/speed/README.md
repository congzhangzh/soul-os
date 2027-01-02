# Speed

What the system costs, and the repairs. The story with the reasons is chapter 6 of [the book](../../docs/hurd-book/06-speed.md).

| File | What it is |
|---|---|
| `osbench.c` | the same test for the Hurd, Linux and macOS: one number for each thing a program asks of the system |
| `clockbench.c` | Hurd only: how long waits of 1 to 17 ms take, what each way to read the time costs |
| `mono.c` | reads the clock without a break: does it ever go back |
| `sound-blocks.sh` | PipeWire with blocks of 1024 down to 128 frames: does each sample come back |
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

Files did not change: their time goes somewhere else.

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
