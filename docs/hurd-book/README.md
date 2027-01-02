# A desktop on the Hurd

*How a modern desktop came to run on GNU Hurd, what it is like to use, how it works underneath, and what is still to do.*

Two systems meet in this book. **GNU Hurd** is the GNU project's own replacement for the Unix kernel: a set of servers on top of the Mach microkernel, begun in
1990 [22] and never in wide use. **Soul Desktop** is a small desktop for Linux, made from Wayland, GTK and Python. Soul OS puts the second on the first.

The book is for three readers. If you want to **use** it, read chapters 2 and 4. If you want to **bring a program** to the Hurd, read chapters 3 and 5: most of what
stopped us will stop you too. If you want to **help**, chapters 6 and 7 say what is open.

## The book is alive

It is written along with the work, by topic, not as a diary. A chapter about unfinished work is there from its first day, as half a chapter, and says what is missing.
It is finished when the work is. What came out when is told elsewhere, [batch by batch](../batches/README.md).

| Chapter | About | State |
|---|---|---|
| [1. Where it comes from](01-past.md) | the Hurd, the idea, the first day | full |
| [2. What it is like to use](02-use.md) | what a person can do now and could not before; speed, sound, distance | half: numbers over a distant line come from one evening; no test with other people |
| [3. How it works](03-how-it-works.md) | each layer: what was missing, what we did, the trap, the proof, the limit | full for what exists |
| [4. Four ways to start a Hurd](04-start.md) | from nothing to a login, each with one command | half: three ways proved, two of them on a clean machine, and the desktop by one script; the fourth is open |
| [5. Living with everybody else's software](05-compatibility.md) | why one shared layer beats a patch in every program; Python and uv as the example | half: uv runs; other tools, and the C library, are open |
| [6. Speed](06-speed.md) | the Hurd, Linux and macOS in one test; where the time goes and what will be done | half: the clock and the network over a long line repaired, measured and tested; creating files measured, but not safe yet; reading and several processors open |
| [7. What comes next](07-future.md) | the plan, in order, and how to help | full, and changing |
| [Sources](sources.md) | every work that is cited | |

## How to read a claim

- A number without a source was measured by us, in the setting that stands beside it.
- **Seen** means that we ran it and looked. **Calculated**, **likely** and **not tested** mean what they say.
- All of it ran in virtual machines. Nothing here has been tried on a real computer.

## One rule

**Change the lowest layer that can carry the change.** Everything in chapter 3 follows from it, and chapter 5 explains why it matters for the Hurd beyond this project.
