# 7. What comes next

State: full, and changing. The order is the plan; there are no dates.

## Soon

1. **Speed** (chapter 6): the clock, and creating files, are done on test machines; asking about files and reading small pieces next. Then a journal on every new disk.
2. **The four ways on a clean machine:** the third and the fourth finished, and all of them run by a robot after each change, so that "works for us" becomes "works".
3. **Sound over a slow line:** the repaired server keeps a good setting; it still has to find one when nothing moves on the screen.
4. **The other tools a developer types on the first evening,** now that uv runs, and a ready uv to download.

## Then

5. **Sending the work home.** Each patch belongs to somebody: Wayland, wlroots, GTK, PipeWire, WirePlumber, waypipe, FreeRDP, tinc, uv, two Rust libraries, the Hurd. The small repairs first, because nobody has to discuss them: -1 is not a length, process 1 may be its own parent,
   a file handle is rounded up. Each project has its own rules, and a person will send and defend each patch.
6. **The Linux calls into the C library,** if its developers want them there.
7. **Several processors,** without losing the disk.
8. **A limit for memory,** so that one program cannot take the system with it.
9. **The Hurd's network path,** so that a burst of packets is not lost.
10. **The desktop portal and screen sharing:** PipeWire already carries the pictures.

## Far

11. **Real hardware.** Graphics, sound, Wi-Fi. NetBSD's drivers running as programs (rump) are the most promising way, because they fit the Hurd's idea.
12. **Chromium on the Hurd itself.** Its base would stand on the library of chapter 5; its sandbox would have to be built anew, and the Hurd may have the better parts for that: a program that gets no port to a server cannot reach it.
13. **A system that starts into the desktop** and no longer needs Linux anywhere.

## How to help

- **Use it** and tell what is in your way. Chapter 2 grew out of one evening with one person.
- **Take one line** of the table in chapter 6, or one open point from chapter 4.
- **Bring one program** to the Hurd with the check list of chapter 5, and send the repair to that program's authors.
- **Correct this book.** A wrong number is a fault like any other.
