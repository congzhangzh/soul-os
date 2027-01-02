# The machine's own screen is yours too

*Fourth batch of 2 January 2027. What changes for you. The [technology report](technology-report.md) tells how.*

**In release 20270102.4 the machine's own screen showed the desktop of the administrator,** open to everybody who came by. The account of your own, from [the third batch](../2027-01-02-account/story.md), would have helped you only over remote desktop.

**Now the screen asks who you are.** It starts with the clock, your name and a field for the password. Nothing of the desktop can be seen before. A wrong password is refused, the right one opens your desktop.

![The screen after the start](locked.png)

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Then a VNC viewer on `127.0.0.1:5900` shows the screen, as if you sat at the machine. User `soul`, password `soul`, or the one you gave with `PASSWORD=...`. Remote desktop on `127.0.0.1:3388` works beside it.

**Nothing of your desktop runs as the administrator any more,** here as there. What a program in it does by mistake hits your files, not the system.

**Sound.** What plays on the Hurd comes out of the computer in front of you, over remote desktop. Release 20270102.4 had no sound.

**It starts on new Intel processors too.** On some of them a command in a script now and then lost its output, without a word why. In our tests the remote desktop was then missing after the start. The reason was deep in the system and touched every script, not only ours.

## What is still not good

- **The screen and remote desktop are two desktops.** A window that you open in one does not show in the other.
- **One person.** The lock knows one account, `soul`. Choosing among several people is not there yet.
- **About three dark seconds** at the start, before the clock comes.
- **Only a virtual machine's screen.** The screen of a real computer does not work yet.
- **A fast picture can tear.**
- **Sound only over remote desktop.** The machine's own screen has none. Ten minutes without a break were tested, not a whole evening, and not a video.
- **Everybody knows the password** until you change it with `passwd`.
