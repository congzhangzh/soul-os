# The machine's own screen is yours too

*Fourth batch of 2 January 2027. What changes for you. The [technology report](technology-report.md) tells how.*

**Until now there were two desktops, and only one was yours.** Over remote desktop you had your own account. The machine's own screen showed a desktop of the administrator, open to everybody who came by.

**Now the screen asks who you are.** It starts with the clock, your name and a field for the password. Nothing of the desktop can be seen before. A wrong password is refused, the right one opens your desktop.

![The screen after the start](locked.png)

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Then a VNC viewer on `127.0.0.1:5900` shows the screen, as if you sat at the machine. User `soul`, password `soul`, or the one you gave with `PASSWORD=...`. Remote desktop on `127.0.0.1:3388` works beside it, as before.

**Nothing of your desktop runs as the administrator any more,** here as there. What a program in it does by mistake hits your files, not the system.

**Sound.** What plays on the Hurd comes out of the computer in front of you, over remote desktop. In the last release it was off, because the machine could stand still with it.

**The remote desktop is there after every start.** On some computers with a new Intel processor it was missing now and then, without a word why. The reason was deep in the system and touched every script, not only ours.

**`sudo` is quiet.** In the last release each `sudo` in the terminal first complained about a library. That line is gone.

## What is still not good

- **The screen and remote desktop are two desktops.** A window that you open in one does not show in the other.
- **One person.** The lock knows one account, `soul`. Choosing among several people is not there yet.
- **About three dark seconds** at the start, before the clock comes.
- **Only a virtual machine's screen.** The screen of a real computer does not work yet.
- **A fast picture can tear.**
- **Sound only over remote desktop.** The machine's own screen has none. Ten minutes without a break were tested, not a whole evening, and not a video.
- **Everybody knows the password** until you change it with `passwd`.
