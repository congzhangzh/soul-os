# Technology report: a screen for an ordinary user

*Fourth batch of 2 January 2027. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/03-how-it-works.md), and [how to build and use the server](../../../hurd/screen/README.md).*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| the desktop on the machine's own screen was the administrator's | only root may map the card's memory and use its ports | a small server owns the card; the desktop asks it through libdrm | root → an ordinary account | the automatic test lists who runs what |
| everybody who came by saw the desktop | it started open | it starts locked | open → a password first | wrong and right password tried by hand |
| keyboard and mouse belong to root | the console's files know no `chown` | a starter opens them and hands the open files over | — | typed by hand, on the screen |
| `sudo` complained in each terminal | the desktop's own setting for the dynamic linker went on to the programs it starts | the setting is taken out after the start | one line of error → none | `sudo` in the terminal, over RDP |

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

## 5. Open

| What | What we know |
|---|---|
| a real graphics card | one virtual card is supported, the one that QEMU and Bochs show |
| tearing | the card's memory holds one picture; there is no second one to switch to |
| several people on one screen | needs a login screen that gives the screen to one user after the other |
| one desktop for the screen and for far away | they are two sessions today |
| a server that is killed | its last picture stays on the screen |
| about three dark seconds at the start | while the console hands over the screen |
