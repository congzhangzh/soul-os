# 1. Where it comes from

State: full.

## The Hurd

Most systems keep files, network, processes and permissions in one program, the kernel. If one part fails, all of it does, and only the administrator can change it.
The Hurd takes these duties out of the kernel. What is left, GNU Mach, moves messages, memory and threads; each other duty is an ordinary program, called a *server*.

The most useful idea in it is the **translator**: a server that sits on a name in the file system [3]. Whoever opens `/servers/socket/2` talks to the TCP/IP server,
`pfinet` [4]. Whoever opens a folder with an NFS translator on it talks to a distant computer. Any user may put a translator on a file of their own. There is nothing to
"mount" in the sense of other systems, and no permission to ask for.

The design has had honest critics, among them its own developers. Walfield and Brinkmann described in 2007 how the architecture handles names, resources and trust, and
where it falls short [2]. We met one of these places ourselves: when memory runs out, no server can be made to answer for it, and the whole system goes down
(chapter 3).

Debian has carried a Hurd port for many years [1]. It is the reason that this project was possible at all: most of Debian's packages exist for it, a compiler
for Rust among them, and a 64-bit version now too. What did not exist was a desktop made of today's parts.

## The idea

The plan of this project ([the vision](../VISION.v1.txt)) says it in one line: *Incubate on Linux. Build on GNU Hurd. Reuse the open-source ecosystem.*

Three decisions in it shaped everything that followed:

1. **Linux first, the Hurd as the goal.** The desktop was made to work in a Linux container, where a mistake costs a second. Only then did it move.
2. **Reuse before reinventing.** No own toolkit, no own sound server, no own browser. What is missing below them is what we build.
3. **Drawing by the processor first.** A graphics card needs a driver that the Hurd does not have. A desktop that is drawn in software can exist today.

The plan also names its largest risk: *"assuming that a portable userspace library automatically works on Hurd."* That was right. Chapter 3 is the list of places
where it did not.

## The first day

All of chapter 3 was first seen working on 1 January 2027. The order is the useful part, because each step could only be looked at through the one before:

| Step | What could be seen |
|---|---|
| The desktop in a Linux container | the picture that the Hurd had to reach |
| epoll, timerfd, signalfd and eventfd as a library | Wayland's own tests, on the Hurd |
| wlroots with a screen in memory | one terminal window, in a picture file |
| a driver for the machine's own screen, keyboard and mouse | the same window, on the monitor |
| GTK for Wayland, then Soul Desktop | the whole desktop |
| a remote desktop server beside the machine, then inside it | the desktop, from another place |
| a VPN node, an NFS client | the machine as a member of a network |
| a browser, sound, Chromium's window from Linux | a desktop that a person can use for an hour |

On the next day came the ways for others to repeat it (chapter 4), and the question of chapter 5: how not to do this again for every program.

## What we would tell ourselves at the start

- **Get hardware virtualization first.** Wayland's tests took 90 minutes in an emulated machine and 8 seconds with KVM.
- **Make it visible first.** One window and one picture of it settle more questions than a day of reading.
- **Run the same test on Linux.** Otherwise one debugs the test.
- **Expect one deep trap per layer, not many small ones.** The names that were missing took minutes. An error number with one bit too many took longer than all of them.
