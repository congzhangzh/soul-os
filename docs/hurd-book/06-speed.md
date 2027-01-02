# 6. Speed

State: half. The clock, and creating and deleting files, are repaired and tested on test machines. Reading through the file server, and several processors, are open.

The aim is simple to say: **the desktop should feel as quick as macOS.** macOS is the fair comparison, because it grew from the same root. Its kernel is based on Mach 3.0, as GNU Mach's ancestors are. But Apple links Mach together with
the file system, the network and everything else into one kernel address space [33]. The Hurd keeps them apart. Where macOS makes a call, the Hurd sends a message. So some numbers can become equal, and some cannot.

## One test, three systems

[`osbench.c`](../../hurd/speed/osbench.c) measures what the *system* costs. Microseconds, the median of seven rounds:

| | Hurd before | Hurd after | Linux | macOS | After / macOS |
|---|---|---|---|---|---|
| 1000 steps of arithmetic | 3.1 | 3.1 | 3.1 | 4.4 | 0.7 |
| copy 1 MB in memory | 9.8 | 9.8 | 10.0 | 19.6 | 0.5 |
| **ask for the time** | 6.7 | **0.20** | 0.02 | 0.01 | 15 |
| read 1 byte of a file in memory | 3.5 | 3.4 | 1.8 | 0.31 | 11 |
| read 64 KB of a file in memory | 13 | 13 | 2.7 | 1.5 | 9 |
| stat | 6.7 | 6.4 | 0.8 | 0.5 | 13 |
| open and close a file | 5.6 | 5.5 | 2.0 | 4.3 | 1.3 |
| **create and delete a file** | 421 | **25**, with a journal: not on the new disks yet | 37 | 29 | 0.9 |
| **a byte through a pipe** | 22 | **3.6** | 0.8 | 0.4 | 9 |
| **poll, nothing there** | 25 | **3.6** | 0.4 | 5.6 | 0.6 |
| **a byte to another program and back** | 44 | **8.3** | 5.5 | 3.3 | 2.6 |
| **start and end a thread** | 19 | **7.3** | 23 | 14 | 0.5 |
| fork and wait | 168 | 112 | 137 | 272 | 0.4 |
| start a program and wait | 617 | 484 | 486 | 957 | 0.5 |
| **sleep for 1 ms** | 20,000 | **2,000** | 1,053 | 1,513 | 1.3 |

*The setting, which matters:* the Hurd is a virtual machine with one processor and KVM, on the same computer as the Linux column. macOS runs on another, newer computer, directly on the hardware. So the last column
compares two whole systems as a person meets them, not two kernels on equal ground. Times below 0.1 are at the edge of what the test can see. "Before" and "after" are medians of three runs of the same kernel source, built with the same
options, without and with the two changes described below. Creating and deleting a file was not changed by them (412); its 25 comes from the journal, described after them, and `stat` and the reading of 1 byte are then 9.6 and 5.3 instead of the
numbers in the table.

## What we believed first, and what was true

The first version of this chapter said: *messages cost 5 to 10 microseconds each, a pipe is two of them, a program that answers is four.* It sounded right, because a microkernel sends messages and everybody knows that this is its price.
It was wrong, and measuring one more thing showed it. A bare message to the kernel and back takes **0.2 microseconds**.

The other 6.5 went into reading a clock. To know the time *between* two ticks, the kernel read a timer chip, the HPET. In a virtual machine this chip does not exist: each look at it stops the machine, wakes the program that plays the
chip, and starts the machine again. And nearly everyone asks for the time. The Hurd's pipes note it at every read and every write. So do `poll` and the start of a thread. A byte through a pipe paid for it more than once.

*Lesson:* the slowest thing in the table was in none of the lines that looked slow. A known explanation is the best hiding place for a fault.

## The clock: two changes

**1. A thousand ticks a second instead of a hundred.** A sleep starts somewhere between two ticks and ends at the second one after it. With 100 ticks that makes 20 ms for a wish of 1 ms; on a busy desktop we saw 47. With 1000 ticks it is 2. Every animation,
cursor and sound buffer waits for that tick. Some other places had quietly relied on the number 100: the Linux drivers inside the kernel, and the measurement of another timer at boot. The timer chip cannot divide to exactly 1 ms, so the kernel now counts
the true length of a tick, or the clock would gain 13 seconds a day.

**2. The time from the processor's own counter.** Every processor counts its cycles, and reading the counter takes a few nanoseconds and never leaves the virtual machine. The kernel measures at boot how fast it counts, and each tick starts it afresh, so an
error cannot grow. With several processors it is used only if the processor promises that the counter never changes its pace; otherwise the chip stays in use.

**What it does not change:** work inside a program, and files.

**What it gives to sound.** PipeWire had needed blocks of 1024 frames, 21 ms. With 512 and 256 the old kernel destroyed the sound; with the new one each sample of both came back (with 256 somebody was late one to three times, without a loss). At 128
frames, 3 ms, one run of two was right.

**What it costs.** An idle Hurd now takes 0.9 to 1.0 % of one processor of the computer under it; before, 0.5 %. Seen from inside a busy machine the loss is smaller than the noise.

**Is the clock still right?** It loses 0.8 millionths against the computer under it; before, 15. On a busy machine that got only half a processor, 0.4; the old one was wrong by 308. It never went back in 100 million readings. A machine that is paused
stays behind by the length of the pause, as before.

**Does everything else still work?** Wayland's 148 cases, three times; PipeWire's 50; our event library's 76: the same results on the old and on the new kernel.

**Limits.** With several processors the counter needs a virtual machine that is told to show that its pace never changes; without that only the first change works. Neither has been tried on a real computer. The patches and the recipe are in
[`hurd/speed`](../../hurd/speed).

## Files: a journal

*State: half. What follows was measured and is right, but with a journal a new system can stand still in its first start. The start scripts make no journal until that is repaired ([the count](../../hurd/speed/README.md)).*

Creating and deleting a file took 421 microseconds, and macOS needs 29. The time was the disk's. Each change of a folder was written at once, and the next change of the same folder waited until the disk had it. On a folder that lives in memory the
same steps take 3 to 8.

A **journal** ends the waiting. The system notes first, in one place, what it is about to change, so the folders themselves may be written later, in any order. The file server that Debian ships for the Hurd can do it already. It only has to be
switched on, with one command on a disk that is not in use: `tune2fs -j`.

| Microseconds | Without a journal | With |
|---|---|---|
| create | 207 | 7.9 |
| delete | 204 | 7.3 |
| rename | 212 | 8.9 |
| make a folder | 493 | 214 |
| delete a folder | 727 | 37 |
| stat | 6.4 | 9.6 |
| read 1 byte | 3.6 | 5.3 |

**More important than the speed: a hard stop.** We killed the machine, as a loss of power would, and looked at the disk with the repair that runs at every start.

- *Without a journal* the disk often needed a person: the start stops at a question, and whoever sits far away has lost the machine. In four rounds of different work this happened three times; earlier rounds were not all the same either.
- *With a journal* it repaired itself both times that we tried. A whole machine with two such disks, killed while it worked, came back to its login by itself.
- *Files saved with care* (`fsync`, then a rename) were never lost, with or without.
- *A trap that stays:* a new file of the last seconds, written without `fsync`, is there after the stop, has the right name and the right length, and holds only zeros. Without a journal it is simply gone. So a file that is there is not yet a file that was saved: a program that cares must call `fsync`.

These are a few cases, each tried once or twice. They say what can happen, not how often.

**Why the new disks do not have it yet.** With a journal, a new system can stand still in its first start: 10 of 57 did with Debian's kernel, 46 of 65 with ours, whose finer clock makes it far more frequent. Without a journal none of 254 did. The journal had been tested well and had
passed a few first starts, by luck; a clean machine at GitHub showed the fault before a release carried it. Two parts of the file server wait for each other; a repair is being tested. Until then way 1 makes its disk without a journal, and creating a file costs what it always did.

**The price** is 3 microseconds for each question about a file, and 2 for each small read.

**What still works with it:** the same tests as before, on a disk with a journal and Debian's own file server: 76 of 76 for the event calls, Wayland's 148 cases with the same result as without, and 50 of 50 for PipeWire.

**The other way** is a patch for disks without a journal. It writes folders later too, but always before the file entries that depend on them: 16.5 microseconds for creating and deleting. In the middle of hard work its disk still needed a person, so the
journal will be the better advice, once it is safe. A first form of this patch forgot the order. It was just as quick, and after a hard stop 49 of 50 saved files were broken. *Lesson:* a speed test alone would have called it finished.

## Every message a little quicker

Asking about a file is four messages: two questions from the program to the file server, and two answers. We looked 3000 times where the processor is during the cheapest such question. About a third of the time went into the registers for
computing with fractions. When the kernel changed from one thread to another, it left the old contents in them, and the first instruction that used them stopped with a trap, so that they could be exchanged then. That was clever
when few programs computed. Today the C library copies memory with these registers, so nearly every thread trapped, each time.

The patch exchanges them in the change itself. Linux took the same step years ago.

| Microseconds | Before | After |
|---|---|---|
| stat | 6.55 | 5.27 |
| read 1 byte | 3.36 | 3.02 |
| a byte through a pipe | 3.68 | 2.97 |
| a byte to another program and back | 8.40 | 6.69 |
| start a program and wait | 483 | 457 |

**How do we know that the registers are still right?** A mistake here would not crash; it would give a wrong number in somebody's calculation, some day. So a test lets twelve threads hold values of their own in all these registers and compares
them after the others have run: 688,800 checks on one processor and 1,466,400 on four, none wrong. And because a test that finds nothing proves nothing (section 3.6), the kernel was broken on purpose, one register in one of 3000 changes:
the test found it 117 times in 540,000.

**What it does not do:** it does not bring `stat` near macOS, which needs 0.5. For that the question itself must need fewer messages. The patch is not in a release yet.

## A picture over a long line

State of this section: repaired, tested on an artificial line and on a real one. Missing: a long run, a machine with one processor on the real line, and a ready disk that carries it.

A remote desktop from another continent was slow in a way no faster computer would cure. The network programs of the Hurd all use one server, `pfinet`, and its TCP was taken from Linux 2.2.12 [35]. TCP has to guess how much a line can
carry. That code guesses from lost packets: one lost, so the line is full, so send half as much. In a cable that is nearly always right. On a line of 270 milliseconds that loses a few packets in a hundred by chance, it is nearly
always wrong, and the sender never recovers before the next loss.

It is no fault of the Hurd alone. On the same line, Linux with its older methods is just as slow. What makes Linux quick there is BBR, from Google: "packet loss is not equivalent to congestion", so measure what arrives instead [36].

The first patch brings a small form of that idea into pfinet. On long lines it counts how many packets arrive in each round trip and does not fall below that number, whatever gets lost.

| 270 ms, 7 packets in 100 lost | Before | After | Linux with BBR |
|---|---|---|---|
| a picture of 150 KB, the middle one of 20 | 7.0 s | 1.1 s | 1.0 s |
| a long transfer | 169 kbit/s | 2256 kbit/s | 5300 kbit/s |

**The silence after the loss.** Speed was only half of it. Some transfers stopped for many seconds and then went on as if nothing had happened. When a packet is lost, TCP waits for a moment and sends it again; how long it waits follows from the round
trip it has measured. The old code measured nothing at the moment a connection was accepted, so it began with a cautious 3 seconds, and doubled that after each failure: 6, 12, 24. And when the packet sent again was lost as well, it tried with one single packet and doubled
again. Two smaller patches repair both: one measures from the first packet, the other sends a few packets instead of one and keeps its patience for a line that really is crowded.

**The test that changed the patch.** A sender that ignores losses can do harm: when a line really is full, pushing on makes it worse for everybody. So the same test ran on a narrow line with no chance losses at all. The first version was *slower*
there than the old code, 1016 against 1332 kbit/s, because it kept too much on the way. Now it sends twice of what arrives only while that brings more, and half as much again later; and when more than one packet in five is lost, nothing on top.
With all three patches it gets 1526 to 1742. Beside an old sender on the same line it still takes more than its half, as BBR does.

*Lesson:* the line that made us look was not the one that found the mistake.

**Good on the test line, bad on the real one.** Then came the real line: a virtual machine, a server far away, 200 milliseconds, and a VPN between them. The first files went through well, and then none did. The fault was not in the new code. When the VPN program
takes a packet from the tunnel, `pfinet` frees the packet and wakes up everybody who waits for room. It did that without the lock that guards its TCP. A woken thread looked, found nothing to do and lay down again, and the same call woke it again, round and round. One
processor was busy with that, and the whole machine was late: a pause of 10 milliseconds took up to 1.3 seconds. The old code has the same lines. The repair is a few lines long: take the lock.

| 1.5 MB over the real line | Whole |
|---|---|
| Debian's `pfinet` | 1 of 4 within 90 seconds |
| with the lock only | 1 of 5 within 25 to 30 seconds; no more late pauses |
| with the three TCP patches only, after each of two starts | 2 good, then 2 cut |
| with all four | 15 of 15, in 8 to 18 seconds |
| a Linux machine on the same line | all, in 4 to 9 seconds |

Why the first files went through is not known.

*Lesson:* the test line went through the network card, the real one through the tunnel. A test that leaves out one part of the way says nothing about that part.

## The plan, by what a person would notice

| | What | State |
|---|---|---|
| 1 | the clock | done, on a test machine |
| 2 | asking for the time | done by the same work. Below 0.20 would need a page that programs can read without asking; nobody would feel it |
| 3 | pipes, local sockets, poll | five times as quick, without touching them |
| 4 | creating files | a journal does it, but with one new systems can stand still; taken back until the repair is tested |
| 5 | asking about files, reading small pieces | being studied: 13 and 11 times macOS, and a journal adds to it. Each message is 10 to 20 % quicker with a patch. Next: no new mapping of the file for each small read, and fewer messages for a question |
| 6 | drawing and compressing the picture on several processors | open. The kernel for several processors is not stable (section 3.10). The largest gain left for a remote desktop |

What will stay: a read through a file server costs messages and a change from one program to another, and macOS's does not. That difference is the price of a design in which a broken file system is a broken program, not a dead machine.

The rule for every repair: the same test before and after, on an idle machine, three times, and Wayland's and PipeWire's own tests again, since a faster clock that loses a tick is worse than a slow one.
