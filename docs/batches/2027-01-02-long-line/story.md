# The long way home

*Sixth batch of 2 January 2027, about the network. What changes for you. The [technology report](technology-report.md) tells how.*

**Your Hurd stands in one country, and you sit in another.** You copy a small file, a megabyte and a half. It runs, stops, runs, stops, and after a minute and a half you give up. The Linux computer beside it, on the same line, sends the same file in about five seconds.

So it is not your line, and not the distance. It was the Hurd.

**Now the same file takes 8 to 18 seconds, each time.** Not as fast as Linux, but it arrives, and the tenth time it arrives as the first. In our test of a remote desktop on a line that loses packets, a picture that used to take seven seconds takes about one.

**And the computer stays calm.** With a VPN, the old system had moments in which everything was late: a program that wanted to rest for a hundredth of a second came back after more than a second, even one that had nothing to do with the network. That was one fault in one place. In our tests it is gone.

## What is still not good

- **Linux is still about twice as fast** on the same long line.
- **It helps what your Hurd sends.** What it receives depends on the other side.
- **A very bad line still has pauses.** When 15 or more packets in a hundred are lost in each direction, a transfer can stand still for ten seconds.
- **It is not on the ready disk yet.** It comes as patches for now. A built program waits for a long test first.
- **Tried on one real line,** from a virtual machine to a server far away, on one day.
