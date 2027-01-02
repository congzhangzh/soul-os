# 6. Speed

State: half. Measured, and the causes sorted. Nothing has been repaired yet; each repair will add its numbers here.

The aim is simple to say: **the desktop should feel as quick as macOS.** macOS is the fair comparison, because it grew from the same root. Its kernel is based on Mach 3.0, as GNU Mach's ancestors are. But Apple links Mach together with
the file system, the network and everything else into one kernel address space [33]. The Hurd keeps them apart. Where macOS makes a call, the Hurd sends a message. So some numbers can become equal, and some cannot.

## One test, three systems

[`osbench.c`](../../hurd/speed/osbench.c) measures what the *system* costs. Microseconds, the median of seven rounds:

| | Hurd, idle | Linux | macOS | Hurd / macOS |
|---|---|---|---|---|
| 1000 steps of arithmetic | 3.1 | 3.1 | 4.4 | 0.7 |
| copy 1 MB in memory | 9.8 | 10.0 | 19.6 | 0.5 |
| **ask for the time** | 6.7 | 0.02 | 0.01 | **more than 500** |
| read 1 byte of a file in memory | 3.8 | 1.8 | 0.31 | 12 |
| read 64 KB of a file in memory | 13 | 2.7 | 1.5 | 9 |
| stat | 6.8 | 0.8 | 0.5 | 14 |
| open and close a file | 5.6 | 2.0 | 4.3 | 1.3 |
| **create and delete a file** | 433 | 37 | 29 | **15** |
| a byte through a pipe | 21 | 0.8 | 0.4 | 56 |
| poll, nothing there | 22 | 0.4 | 5.6 | 4 |
| a byte to another program and back | 43 | 5.5 | 3.3 | 13 |
| start and end a thread | 19 | 23 | 14 | 1.3 |
| fork and wait | 150 | 137 | 272 | 0.6 |
| start a program and wait | 596 | 486 | 957 | 0.6 |
| **sleep for 1 ms** | **20,000** | 1,053 | 1,513 | **13** |

*The setting, which matters:* the Hurd is a virtual machine with one processor and KVM, on the same computer as the Linux column. macOS runs on another, newer computer, directly on the hardware. So the last column
compares two whole systems as a person meets them, not two kernels on equal ground. Times below 0.1 are at the edge of what the test can see.

## What the table says

**Computing is not slower.** Nor is starting programs. The old sentence "microkernels are slow" is wrong for both.

**Waiting is slow, and that is what one feels.** A program that wants to rest for one millisecond gets twenty. The kernel's clock ticks a hundred times a second, and a sleep ends at the second tick. An animation, a cursor, a sound buffer, a server that
waits for the next picture: each one waits for that tick. It also explains PipeWire's large blocks (section 3.6). On a busy desktop the same sleep took 47 ms.

**Messages cost 5 to 10 microseconds each.** A pipe is two of them, a program that answers is four. A desktop sends thousands a second.

## The plan, by what a person would notice

| | What | Why it is slow | What could be done | What to hope for |
|---|---|---|---|---|
| 1 | the clock | 100 ticks a second | 1000 ticks, or a timer that is set for the moment it is needed | smooth movement, sound in small blocks; 1 ms takes 2 |
| 2 | asking for the time | a message to the kernel, each time | the kernel shows the time on a page that programs can read | from 6.7 to far below 1 |
| 3 | pipes, local sockets, poll | the scheduler's way from one program to the next | hand the processor straight to the one who is asked | half, perhaps (a guess) |
| 4 | creating files | not known yet | look first | unknown |
| 5 | drawing and compressing the picture on one processor | the kernel for several is not stable enough | find that crash | the largest gain for a remote desktop |

What will stay: a read through a file server costs a message, and macOS's does not. That difference is the price of a design in which a broken file system is a broken program, not a dead machine.

The rule for every repair: the same test before and after, on an idle machine, three times, and Wayland's and PipeWire's own tests again, since a faster clock that loses a tick is worse than a slow one.
