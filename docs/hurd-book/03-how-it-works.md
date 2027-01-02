# 3. How it works

State: full for what exists. Each section has the same five parts: what was **missing**, what was **done**, the **trap** that cost the time, the **proof**, and where it **stops**.

```
 Soul Desktop  (dock, bar, windows: Python, GTK 4, C)         soul-web (WebKitGTK)    Chromium's window
        |                                                          |                  (runs on Linux, comes by waypipe)
 GTK 4.20 for Wayland, gtk4-layer-shell ---------------------------+
        |
 wlroots 0.20 ---- backend/hurd: the machine's own screen, keyboard, mouse
        |     \--- headless: no screen; the RDP server shows it to a person far away, with sound from PipeWire
        |
 Wayland 1.26
        |
 eventfds: epoll, timerfd, signalfd, eventfd      tinc (VPN) and the NFS client talk to pfinet, the Hurd's TCP/IP
        |                                                          |
 GNU C library, the Hurd's servers, GNU Mach ----------------------+
```

How much was needed, by part:

| Part | Lines in our patch or source | What kind of work |
|---|---|---|
| epoll, timerfd, signalfd, eventfd | 467, new | a library |
| Wayland | 77 | small repairs |
| the server for the graphics card, and the starter | 1278, new | a program behind `/dev/dri/card0`, and one that hands over keyboard and mouse |
| libdrm | 357 | the way from a program to that server |
| wlroots | 758, most of it one new file | a driver for screen, keyboard and mouse |
| GTK | 12 | one missing header |
| Soul Desktop | 71 | one socket, two places only for Linux, a way to start |
| RDP server (FreeRDP) | 278 in three patches | missing calls, sound on a slow line, another size at the login |
| PipeWire, WirePlumber | 309, 44 | two deep traps, many small ones |
| waypipe | 19 | one wrong number |
| tinc | 294, most of it new files | a tunnel device |
| NFS client | 1016 in three patches, and a fourth of two lines | TCP, a newer mount protocol, repairs |

A patch's lines count its context too. The sum is small because the first line of the table carries the others.

## 3.1 The event loop

**Missing.** A desktop is a program that waits: for a key, a picture, a clock, a message. Linux has four calls for it that turn everything into a file descriptor: `epoll` waits for
many of them [7], `timerfd` is a clock [8], `signalfd` a signal [9], `eventfd` a counter [10]. Wayland and nearly everything modern above it is written around them. The Hurd has
`poll()` and threads.

**Done.** [`hurd/eventfds`](../../hurd/eventfds). Each such descriptor is a *datagram socket connected to itself*. Something written into it makes it readable, for every program
that holds it and through every copy of it; that is just what the kernel's own objects do on Linux. One thread writes for all timers, one for each signal in use. `epoll_wait` is
a `poll` over the set. The BSDs have had the same need, and a library for it, epoll-shim [11]; ours carries its name, so programs find it the way they do there.

**The trap: `close()`.** On Linux a closed descriptor leaves its epoll sets by itself. A library learns nothing of it, and would go on waiting for a number that soon belongs to
another file. So it has to see each `close()` of the program that uses it. epoll-shim's authors call their own solution to this "very ugly hacks" [11]; there is no pretty one
outside the kernel or the C library.

**A second trap: the clock on the wall.** A timer "in 30 seconds" must not move when somebody sets the time; a timer "at 8 o'clock" must. Both kinds are told apart now, and a test
sets the clock to see it.

**Proof.** Wayland's own 148 test cases end as they do on Linux, three times in a row. Our own test passes, and the same test passes on Linux's real calls (`make control`), so the test
itself is right.

**Stops at.** No edge-triggered epoll. Timers are as coarse as the kernel's clock: 10 ms, or 1 ms with the kernel of chapter 6. Section 3.6 shows who suffers.

## 3.2 Wayland

**Missing.** A word in the build file, and a call. A Wayland server asks who is at the other end of a socket, to decide whom it trusts. Linux answers with a process and user number. The Hurd
has no such call that Wayland knows.

**Done.** The folder of the socket stands for the person: only its owner can enter it. So `XDG_RUNTIME_DIR` must have mode 700. That is the lock on the door, the only one.

**Stops at.** A program cannot be told apart from another of the same user.

## 3.3 Screen, keyboard and mouse

**Missing.** Linux offers graphics through DRM and input through evdev and libinput. wlroots, the library under many Wayland desktops [12], has backends for these. The Hurd has neither.

**Done.** Three pieces, in [`hurd/screen`](../../hurd/screen/README.md) and in our patches for libdrm and wlroots:

- *A server for the card.* `hurd-drm` is a translator, a program behind a file. The file is `/dev/dri/card0`, as on Linux, and its owner and mode decide who may have the screen. Only this server touches the card. A program's
  pictures lie in ordinary memory that the server made for that program alone; the server copies them to the card. So a desktop needs no right that an ordinary user does not have, and it cannot read another one's picture.
- *libdrm.* Programs use the library that they use on Linux. The Hurd's own `ioctl()` cannot carry DRM's requests, because it describes the arguments in the request's number and has no room for structs with pointers to arrays. Our
  libdrm sends each request as one remote call, the struct and its arrays behind it.
- *A backend for wlroots*, `backend/hurd`. It draws through libdrm and tells the server which rectangles have changed. That matters, because each picture is copied: a whole one of 1280 by 800 takes 13 ms, a rectangle of 200 by 40 a
  tenth of a millisecond.

*Keyboard and mouse.* The Hurd's console offers them as the files `/dev/cons/kbd` and `/dev/cons/mouse`, which is the translator idea at its best: one program lends its devices to another through names. They belong to root, so a
small starter, `soul-seat`, opens them, becomes the user and runs the desktop with the files open. While a program holds the keyboard the console leaves the screen alone, and when it is closed the text comes back.

*Mouse in a virtual machine.* QEMU's own port (vmmouse) tells the exact place and the wheel. A plain PS/2 mouse would drift against the pointer outside. Only root may read that port, so the starter does it and passes the words on through a pipe.

**The traps.**

- The console of Hurd 0.9 hands over one mouse event *less* than the reader has room for. A reader that asks for one gets none, and waits for ever. We ask for 17.
- The same console counts every opening of the keyboard, but only the last closing. With two readers the text never comes back. So there is one.
- At a fork Mach gives a shared mapping that is smaller than its memory object a copy of its own, in the parent too. After the desktop had started its first program, the server saw no new picture. Our libdrm marks these mappings as
  not inherited before each fork.

**How it was before.** The first version had no server: the desktop itself mapped the card's memory from `/dev/mem` and set the size through two I/O ports. That was quick to write and worked well, but only root may do it, and then the whole desktop is root.

**Stops at.** One card, the one that QEMU and Bochs show (PCI 1234:1111). One picture in the card's memory, so a fast picture can tear. If the server itself is killed, its last picture stays.

## 3.4 GTK and Soul Desktop

**Missing.** Debian builds GTK for the Hurd with X11 only.

**Done.** GTK built for Wayland, with one header. In Soul itself 16 changed lines: Python removes a socket's file at the end by asking the socket for its path, which the Hurd does not tell;
two calls in the C core exist only on Linux; and `soul hurd` starts it on the machine's own screen.

**Worth noticing.** A complete desktop needed a patch of 71 lines, and only 16 of them are changes. The server for its screen, far below, has more than a thousand. That is the rule of this book at work: the change had already been made further down.

## 3.5 A desktop for somebody far away

**First step, from outside.** A container beside QEMU shows the machine's screen over RDP ([`hurd/door`](../../hurd/door)). The server is not changed at all: a VNC viewer draws QEMU's picture on
an X screen that exists only in memory, and the server shares that X screen, keys and mouse included. It works for anything that can draw a window. It is a camera in front of a monitor, though: the size
is the monitor's, and there is no sound.

**Second step, the real one.** The server runs in the Hurd and shares a Soul that has no monitor ([`hurd/rdp`](../../hurd/rdp)). It needed:

- a replacement for `memfd_create` [13], which gives memory without a name that two programs can share: here a shared memory object whose name is taken away at once;
- a few definitions that the Hurd writes differently, and its own numbers for device calls;
- sound that may be absent, so that the server could be tried before PipeWire ran.

The picture goes over RDP's graphics channel [14]; with the kit's own client it can be AV1, which is the kit's addition.

**Proof.** Login, typing, a refused wrong password, a killed server that comes back while the desktop lives on.

**Stops at.** One user. This desktop and the one on the machine's own screen are two. All of it is drawn *and* compressed by one processor.

## 3.6 Sound

**Missing.** Names and headers, as everywhere. PipeWire moves sound and video between programs as a graph [15]; WirePlumber decides who is connected to whom.

**Two traps** cost more than everything else together. Both wait for anybody who brings programs to the Hurd:

- **Error numbers are large there.** On Linux `EBUSY` is 16. On the Hurd every error is 0x40000000 plus a small number, because errors and Mach's own codes share one space. PipeWire
  marks "the answer comes later" with *that same bit* in the same integer. So a driver's harmless "busy" looked like a promise, and the whole graph waited for an answer that nobody owed.
- **Process 1 is its own parent.** On Linux the parent of process 1 is 0. WirePlumber walks up from parent to parent until it meets 0. Here it never did. It wrote down each step, took all memory in
  under a minute, and the system with it.

Neither is a fault of the Hurd, and neither is quite a fault of the program. POSIX promises neither small error numbers nor a parent 0. Linux just always had them.

**Proof.** PipeWire's 50 tests. 144,000 frames sent, 144,000 came back, none different. The same way carries sound over RDP.

**Stops at.** With Debian's kernel, blocks of 1024 frames (21 ms) or more: with 512 the 10 ms clock wakes the graph too late, and the recording is destroyed. With the kernel of chapter 6, 512 and 256 are right. No sound hardware.

*A test that saw nothing:* our first tests of small blocks set the size in PipeWire's configuration and believed it. But the player asks for 100 ms of its own, and the blocks were 2048 frames whatever the configuration said. Only a size that is forced
tests small blocks. The results above come from forced sizes.

## 3.7 Browsers

**On the Hurd itself.** Debian's WebKitGTK wanted seven X11 functions that a GTK without X11 does not have; a small library, loaded before it, provides them. Then every page after the first was one single colour.
The screen of a virtual machine says that it is 0 mm wide. WebKit divided by it, the zoom became "not a number", and every length on the page with it. WebKit's sandbox is made of Linux parts and does not exist on the Hurd.

**Chromium** is not ported. Its build stops with "please add support for your platform", its processes talk through Linux calls, and its sandbox is seccomp and namespaces. So it runs on a Linux machine,
and waypipe [16] brings its window over ssh. waypipe asks the system how many pieces one write may have. The Hurd answers -1, which in POSIX means "no limit". waypipe took -1 as the number and wrote nothing, for ever.
That was the whole patch.

## 3.8 Network

**A VPN node.** tinc [17] needs a tunnel device. `pfinet` can make one and offer it as `/dev/tun0`; the patch asks for it. pfinet gives the interface a netmask of /32, and Debian has no `route` program for the
Hurd, so there is a small one (`hurd-route.c`).

**Files from a Linux server.** The Hurd's own NFS client spoke UDP, which Linux has turned off. Now it speaks TCP, and version 3 of the mount protocol.

**A bug that Linux had hidden.** With a second server, unfs3 [18], every file had a wrong type, owner and size. In NFS 3 a file handle may have any length up to 64 bytes [19], and on the wire all data is padded to a
multiple of four [20]. The client divided the length by four and rounded *down*. Linux's handles divide by four, so nobody had seen it. unfs3's do not, and everything behind the handle was read one word off. The
repair is two lines. *A test against one server tests that server.*

**The trap under all of it.** A Mach port holds 16 messages. Each incoming packet is one. A burst of more than 16 loses some, and a TCP download then stands still for one to three seconds. The NFS client keeps its window small
to live with it. The real repair belongs into the Hurd's network path, and every download on the Hurd would gain.

**A trap in the virtual network.** QEMU can pass a port of the computer on to the machine [21]. The machine then sees the caller's *own* address. As soon as the Hurd had joined a VPN, it knew another road to
that address, answered by it, and the answer was lost. Only callers from the VPN were cut off, which made it look like their fault. A small forwarder on the computer, so that all calls come from there, ends it.

**Stops at.** No `mmap` over NFS: no shared library can be loaded from there, and git cannot work in it.

## 3.9 A command that says nothing

**Seen.** After 5 of 120 starts on GitHub's machines, the remote desktop was missing. On our own computer: never, in more than a hundred starts. The start script had asked for the number of a user's group, `$(id -g soul)`, and had got
an empty answer. No error message, and the exit code said that all was well. For some seconds every such question of the script stayed without an answer, and then all was right again.

**Two wrong tracks.** First we blamed the program that was asked, and had the shell look it up itself. The next count, 120 starts, showed the same fault. Then we looked at the signal that tells a shell "your child has ended": does it
destroy a read that is under way? A test said no, 1200 times. The test was too polite. Its signal handler did nothing, and a real one works.

**The cause** is a box that is too small. A processor has registers for large numbers, and with each generation they grow. The matrix registers of new Intel processors (AMX) bring them to 11 KiB for each program. The Hurd's kernel hands a program's
registers over in a message with room for 1024 numbers, which is 4 KiB. So there the request always fails. The C library makes it before each signal handler, to put everything back afterwards. When it fails, the library says nothing and takes the
old set of 1987, without the large registers. After the handler the program goes on with what the handler left in them.

Mostly nobody notices. But the C library keeps a part of each request to a server in such a register. Bash starts one command after another; the signal for the end of the first comes while it waits for the output of the second. The
library repeats the interrupted request, with rubbish in it. The server refuses. And bash takes every error at this place for "no output".

**The repair** is one line in the kernel: the matrix registers stay switched off. Nothing on the Hurd uses them, and programs ask before they do.

**Proof.** We own no such processor. So we built a kernel that only *claims* to have registers of 11 KiB: 100 of 100 reads with a signal were lost, and the handler had changed the registers 20 times out of 20. The same kernel with the
repair: none, and none. From the other side, 153 starts on GitHub's machines: 13 of 54 lost output on processors with AMX, none of 99 on the others, among them an Intel without AMX. It was the same with Debian's own kernel.
Then both kernels on nine of GitHub's machines with AMX, 63 starts each: before the repair 25 lost output, with it none.

**What it teaches.** A fault that only some computers show is not a fault of timing until the computers have been compared. And a test has to do what real programs do.

## 3.10 What did not work

- **The kernel for several processors** stopped once in a parallel build (`vm_page_seg_free_to_buddy: Assertion failed`), and the disk needed a repair by hand. We use it only on a machine that may be lost.
  A second time, with six compilers at work, two of them were killed by errors that made no sense in a compiler that runs well elsewhere (an illegal instruction at the first byte of a function), and two minutes later the
  machine stood still: no message, all eight processors asleep, nobody left to wake them. The cause is not known. The state is kept for whoever looks for it.
- **Full memory takes the whole system down.** The pager lost data, and the file system's process died. There is no limit for one program.
- **A picture from outside** first came out white. The order in which three programs start inside one container was wrong; each was healthy.
