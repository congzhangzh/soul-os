# A desktop where there was a login

*Second batch of 2 January 2027: release v20270102.4. What changes for you. The [technology report](technology-report.md) tells how.*

**The last release gave you a login.** White letters on black, and a system that answers. Correct, and not much to look at. This one adds a line:

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Then you open a VNC viewer on `127.0.0.1:5900`. VNC is a way to look at another screen; most Linux systems have a viewer for it ready to install.

**The first picture is calm.** A dark blue ground. At the top a light bar with one word, *Soul*, and the time. At the bottom, in the middle, two tiles: one shows all your windows, the other opens a terminal. At the right edge a small round button. Nothing blinks, nothing asks you to sign up, nothing explains itself over your work.

**You click on the terminal.** It opens, and you type `uname -a`. The answer says GNU. Under this window there is no Linux, but a small kernel and a handful of ordinary programs that do what a big kernel does elsewhere: one is the disk, one is the network, one is the console that lends the desktop its screen.

![A terminal on the Hurd](../../../hurd/desktop/desktop.png)

**You can take it apart.** That is allowed, even meant. The desktop is on a disk of its own, and your first disk stays as it was. Broken? Delete the file, run the script again, and a few minutes later you are back. And each part of it is listed: where it comes from, which version, what we changed.

## What is still not good

- **It is for looking and trying, not for your mail.** The desktop runs as the administrator, because only the administrator may use the screen. An account of your own comes next.
- **No sound, no web browser, no login from another computer.** They exist as recipes, and they are being put on the disk now.
- **Some things in the menu do nothing yet.** Preferences is one.
- **End it with `halt`.** If the machine just stops, its next start may ask a question about the disk.
- **Nobody but us has used it yet.** If you are the first and something is in your way, that is exactly what we want to hear.
