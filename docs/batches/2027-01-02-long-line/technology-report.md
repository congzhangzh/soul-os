# Technology report: TCP over a long line, and a wake-up without end

*Sixth batch of 2 January 2027. The same batch [from the user's side](story.md). More depth: [the book](../../hurd-book/README.md), chapter 6.*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| next to nothing gets through a long line that loses packets | TCP of Linux 2.2 halves its speed at each loss | patch 1: does not go below what is measured to arrive | 3 MB at 270 ms, 7 % lost: 169 → 2256 kbit/s | measured, artificial line, three runs |
| silence for 3, 6, 12 seconds | no round trip measured when a connection is accepted; the wait doubles | patches 2 and 3 | 15 % lost each way: 0 to 74 → 556 to 978 kbit/s | measured, 6 and 8 runs |
| through a VPN all of it is slow again, and the whole machine is late | the tunnel device frees a packet without the global lock | patch 4 | a sleep of 10 ms took up to 1279 ms → 44 ms | measured on a real line, old beside new |

On a real long line, from a virtual machine to a server far away, about 200 ms and 7 to 15 % of the pings lost, 1.5 MB through a VPN: before, one of four transfers was whole within 90 seconds (it took 59.6); with all four patches 15 of 15, in 7.9 to 18.4 seconds. A Linux machine on the same line: 4 to 9.

## 1. What a lost packet means

See [chapter 6 of the book](../../hurd-book/06-speed.md) and [the network's README](../../../hurd/net/README.md) for the first three patches, with all numbers and the comparison with Linux.

## 2. Good on the test line, bad on the real one

With the first three patches the artificial line was fine at every loss rate we tried. On the real line the first transfer was good, and a later one never ended. We looked for the fault in our own new code for hours, and it was not there. Three steps led away from it:

- The same file to the computer that carries the virtual machine, without the long line: 0.07 seconds directly, 0.4 through the VPN. Not the short way.
- A recording at the network card: after each silence of 2 to 12 seconds a whole bundle left at once, with no confirmation just before it. Only a timer could have woken the sender.
- The numbers inside the network server, read while it ran: the timer was not long, it was **overdue**. And an unrelated program that wanted to sleep 10 ms slept up to 1.36 seconds. The whole machine was late.

The artificial line went over the network card, the real one through the VPN's tunnel device. That was the difference we had not seen.

## 3. The wake-up without end

pfinet protects its TCP code with one global lock. One place did not take it: when a program reads a packet from the tunnel device, the packet is freed, the sending socket gets room again, and all threads that wait for room are woken up, with `pthread_cond_broadcast`.

The C library on the Hurd wakes threads as long as the queue of waiters is not empty. Anywhere else the one who wakes holds the global lock, so a woken thread cannot come back before all are awake. Here it could: it looks, finds nothing to do, waits again, and stands in the queue again, and the same broadcast wakes it again. One processor runs in this circle, and every timer of the machine comes late.

The repair gives back the lock of the device first and then frees the packet with the global lock held. The transmit path takes the global lock first and the device's second, so the two are never held the other way round.

## 4. How we know

- Without and with patch 4, in turn on the same machine and line, two starts each: without it two good transfers after each start, then none whole (4 good, then 4 of 4 cut); with it 11 of 11 whole, and 4 of 4 more in a later run.
- The time in the network server during a transfer: 60 to 87 % of a processor without patch 4, under 0.5 % with it.
- Debian's network server with patch 4 only: sleeps of at most 26 ms, but one of five transfers whole within 25 to 30 seconds. So patch 4 ends the standstill, and the first three make the line quick. Both are needed.
- A short line, 400 seconds of many small transfers, eight at once: with patches 1 and 2 beside the old server 4 pauses of more than 2.5 seconds against 109, the longest 3.1 against 92 seconds. With all four, in a run of its own: 34,165 transfers, none failed, one pause of 4.9 seconds. In that last run the old server was not running, so there is no comparison from the same minutes.

## 5. Not solved, not known

| What | What we know |
|---|---|
| why the first transfers after a start are good | not found |
| does a machine with one processor have the fault with tunnels? | it did not show in a short test there; not proven either way |
| a long run | not done yet, so the ready disk does not have these patches |
| the C library's loop | any program that wakes without its lock can fall into the same trap; not changed |
| the kernel keeps at most 16 waiting messages for the network server | more packets at once are dropped; the next thing to look at |
| IPv6 | the same code, not tested |
