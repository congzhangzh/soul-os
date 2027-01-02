# Technology report: a screen for an ordinary user

*Fourth batch of 2 January 2027. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/03-how-it-works.md), and [how to build and use the server](../../../hurd/screen/README.md).*

"Before" is release 20270102.4, or, where it says so, our own tests on the way to this one.

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| the desktop on the machine's own screen was the administrator's | only root may map the card's memory and use its ports | a small server owns the card; the desktop asks it through libdrm | root → an ordinary account | the automatic test lists who runs what |
| everybody who came by saw the desktop | it started open | it starts locked | open → a password first | wrong and right password tried by hand |
| keyboard and mouse belong to root | the console's files know no `chown` | a starter opens them and hands the open files over | — | typed by hand, on the screen |
| in our tests the remote desktop was missing after some starts, on some computers | the registers of new Intel processors (AMX) do not fit into the kernel's message; a signal handler then destroys registers of the program it interrupts, and bash loses the output of a command | the kernel leaves these registers off | 100 of 100 reads lost → none | counted on nine machines with such a processor; see section 5 |
| no sound | the sound system was not on the disk | PipeWire and WirePlumber, with one setting for the Hurd | none → over remote desktop | ten minutes without a break, on a machine at work |
| in our tests `sudo` complained in each terminal | the desktop's own setting for the dynamic linker went on to the programs it starts | the setting is taken out after the start | one line of error → none | `sudo` in the terminal, over RDP |

## 1. The card behind a file

On Linux the kernel owns the graphics card, and programs ask it through DRM. The Hurd's kernel has no such part. It does have a good place for one: a *translator*, an ordinary program that stands behind a file. Ours stands behind `/dev/dri/card0`, and the owner and mode of that file decide who may have the screen. That is the whole system of rights, and
it was there already.

A desktop does not notice the difference, because it does not talk to the file itself. It uses libdrm, the same library as on Linux. libdrm sends each request as one remote call, and the server answers.

Each program that opens the card gets a piece of ordinary memory for its pictures. The server copies them to the card. The card's memory is never handed out, so no program can read what another one shows. The copy is cheap where little changes: 13 ms for a whole picture of 1280 by 800, a tenth of a millisecond for a rectangle of 200 by 40.

## 2. Keyboard and mouse

The Hurd's console offers them as two files that belong to root. A small starter opens them, becomes the user and runs the desktop, which inherits the open files. When the desktop ends, the starter gives the card back first and the keyboard after that. In this order the text console comes back.

Hurd 0.9's console counts each opening of its keyboard but only the last closing. With two readers the text never returns. So there is one reader, and the server is told to keep its hands off.

## 3. The lock

It belongs to Soul Desktop, which can now start locked by itself. The password is checked by PAM, as everywhere on Debian. The lock stands before the first picture, so there is no moment in which the desktop can be seen.

## 4. What the tests look at now

The test of the desktop looks at which user runs which program, takes a picture of the screen and looks at the port of the remote desktop. It had counted itself: the line that searched for a program contained the program's name. That is repaired. By hand, on a disk built from nothing: the lock, a wrong password, the right one, the terminal, the remote
desktop beside it, and the end with `halt`, after which the machine was off in 9.7 seconds.

## 5. A command that says nothing

In 13 of 120 starts on GitHub's machines commands lost their output, and in 5 of these the remote desktop was missing. On ours: never. In the start script, `$(id -g soul)` had given nothing: no message, exit code 0.

- **The chain.** `thread_get_state` hands a thread's registers over in an array of at most 1024 words, 4 KiB. With AMX the state of the large registers takes 11 KiB, so the call fails for every thread. The C library calls it before each signal handler. When
  it fails, it takes the x87 registers alone, and after the handler the interrupted program goes on with changed vector registers. The function that repeats an interrupted request (`_hurd_intr_rpc_mach_msg`) keeps 16 bytes of it in such a register. The
  pipe's server gets rubbish and answers `MIG_BAD_ARGUMENTS`; bash ends its reading at any error, as if there were no output.
- **The repair** is in the kernel, when it sets up the processor: the two AMX bits stay out of XCR0. The state is then smaller than 3 KiB. Patch: `hurd/patches/gnumach-4-amx.patch`; test: `hurd/speed/signal-read.c`.

| | reads with a signal that were lost | registers changed by a handler |
|---|---|---|
| a kernel that claims 11 KiB | 100 of 100 | 20 of 20 |
| the same kernel, repaired | 0 of 100 | 0 of 20 |

| 153 starts on GitHub's machines, before the repair | starts | with lost output |
|---|---|---|
| Intel Xeon 6975P-C and 8573C, with AMX | 54 | 13 |
| Intel Xeon 8370C, AMD EPYC 7763, 9V74 and 9V45, without AMX | 99 | 0 |

Then the proof on real processors: 16 of GitHub's machines, each with both kernels, seven starts of each where the processor has AMX, one of each where it has not.

| Processor | Kernel | Starts | with lost output | Reads with a signal that were lost | Desktop not complete |
|---|---|---|---|---|---|
| with AMX: nine machines (Intel Xeon 6973P-C, 6975P-C, 8573C) | before | 63 | 25 | 6200 of 6200 | 3 |
| the same nine | repaired | 63 | 0 | 0 of 6300 | 0 |
| without AMX: seven machines | before | 7 | 0 | 0 | 0 |
| the same seven | repaired | 7 | 0 | 0 | 0 |

In one more of the 63 starts before the repair, ssh never answered, though the console showed its login; nothing could be counted there. The flag decides, not the name: one of the Xeon 8573C showed no AMX and lost nothing.

It is not our kernel's fault alone: in the first count 8 of 27 starts with Debian's kernel lost output, and 5 of 27 with ours. Our first explanation, and the repair that followed from it, were wrong; the count showed it.

## 6. Open

| What | What we know |
|---|---|
| a real graphics card | one virtual card is supported, the one that QEMU and Bochs show |
| tearing | the card's memory holds one picture; there is no second one to switch to |
| several people on one screen | needs a login screen that gives the screen to one user after the other |
| one desktop for the screen and for far away | they are two sessions today |
| a server that is killed | its last picture stays on the screen |
| a start without a network | 2 of 120 on GitHub's machines, both on the same one; cause not known |
| about three dark seconds at the start | while the console hands over the screen |
