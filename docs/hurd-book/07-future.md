# 7. What comes next

State: full, and changing. The order is the plan; there are no dates.

## The aim: fit for every day

A system is good when somebody uses it on an ordinary Tuesday and does not think about it. That is the aim now, and it comes before every new feature. Three systems show us what to reach for, and none of them is to be copied:

- from **macOS** the feeling: it answers at once, it is calm, and things are where one looks for them. There we want to be better, not equal;
- from **FreeBSD** the simplicity that gives power: one whole system that belongs together, few commands, one book that tells the truth about it;
- from **Linux** the freedom to try: any program, any idea, and a way back when it was a bad one.

What is our own is the ground below: a system made of servers, in which a part can be looked at, replaced or taken away while the rest goes on.

So "fit for every day" is a list, and each line has a test. A line counts when the test has passed on a machine made by our own scripts, not when it worked once.

| # | A day needs | Done when | Today |
|---|---|---|---|
| 1 | a machine that never stands still | 24 hours of ordinary work on three machines, no standstill | **no:** two faults. An older machine's file system stood still after `sync`: cause found, repair in test. New systems with a journal can stand still in their first start: the journal is taken back, the cause found, a repair in test |
| 2 | nothing lost when it ends without warning | cut off in the middle of writing, it comes back by itself and saved files are whole | not yet: it needs the journal, and that waits for line 1 |
| 3 | from the start to the desktop without a question | under 20 seconds to a desktop that answers | a login after 16 seconds; the desktop comes by itself, its time is not measured |
| 4 | my own account | an ordinary user with a password; nothing of the desktop runs as root | yes: over the remote connection, and on the machine's own screen behind a password |
| 5 | the web | a browser in the dock, an hour of reading and writing in it | it is in the dock of a new disk and shows ordinary pages; nobody has spent an hour with it |
| 6 | sound | a video with sound, in step | over the remote connection, ten minutes without a break; not tried with a video |
| 7 | files: find, open, copy, and from my other computer | each of them without a terminal | not looked at yet |
| 8 | a setting that I can change | each entry in the settings does something | some do nothing |
| 9 | a new program, and a way back | one command installs, one command returns to yesterday | installing works; the way back is a copy of the disk, by hand |
| 10 | an answer at once | 9 of 10 letters on the screen within 0.1 seconds, also while something is being built | 0.11 in the browser with nothing else running |
| 11 | help | a stranger gets through the first hour with this book alone | nobody has tried |

Lines 1 and 2 are the kernel and the files. Lines 3 to 6 are one piece of work: the finished parts come onto the disk that a script makes. Lines 7 to 11 come after that.

A second browser is a choice too: Firefox and Chromium both run as windows from a Linux machine beside the Hurd, until one of them runs on the Hurd itself.

## Soon

1. **Speed** (chapter 6): the clock, and creating files, are done on test machines; asking about files and reading small pieces next. Then a journal on every new disk, when it is safe.
2. **The four ways on a clean machine:** the third and the fourth finished, and all of them run by a robot after each change, so that "works for us" becomes "works".
3. **Sound over a slow line:** the repaired server keeps a good setting; it still has to find one when nothing moves on the screen.
4. **With and without a virtual machine.** Today only QEMU is tried, the disk starts in the old way (BIOS), and nothing was ever started on a real computer. It should be equally easy in both places. The form is **one image for a USB stick and a DVD:** it starts the desktop without
   installing anything, and it can install it. First in a virtual machine, where the whole system lies in memory (way 3 of chapter 4 does half of that already). The same image should start from the menu of netboot.xyz and from one's own network. Then the program that installs it. Then a real computer, old (BIOS) or new (UEFI), with the plain picture that the firmware
   offers: the server behind `/dev/dri/card0` (section 3.3) could show it without a driver for each card. Then the network card, and the ready disk in the forms that VirtualBox and VMware take. The rest is number 12.
5. **The other tools a developer types on the first evening,** now that uv runs, and a ready uv to download.

## Then

6. **Sending the work home.** Each patch belongs to somebody: Wayland, wlroots, GTK, PipeWire, WirePlumber, waypipe, FreeRDP, tinc, uv, two Rust libraries, the Hurd. The small repairs first, because nobody has to discuss them: -1 is not a length, process 1 may be its own parent,
   a file handle is rounded up. Each project has its own rules, and a person will send and defend each patch.
7. **The Linux calls into the C library,** if its developers want them there.
8. **Several processors,** without losing the disk.
9. **A limit for memory,** so that one program cannot take the system with it.
10. **The Hurd's network path,** so that a burst of packets is not lost.
11. **The desktop portal and screen sharing:** PipeWire already carries the pictures.

## Far

12. **All of the real hardware.** Graphics with speed, sound, Wi-Fi. NetBSD's drivers running as programs (rump) are the most promising way, because they fit the Hurd's idea.
13. **Chromium on the Hurd itself.** Its base would stand on the library of chapter 5; its sandbox would have to be built anew, and the Hurd may have the better parts for that: a program that gets no port to a server cannot reach it.
14. **A system that starts into the desktop** and no longer needs Linux anywhere.

## How to help

- **Use it** and tell what is in your way. Chapter 2 grew out of one evening with one person.
- **Take one line** of the table in chapter 6, or one open point from chapter 4.
- **Bring one program** to the Hurd with the check list of chapter 5, and send the repair to that program's authors.
- **Correct this book.** A wrong number is a fault like any other.
