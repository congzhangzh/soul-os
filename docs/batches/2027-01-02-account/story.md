# The desktop is yours now

*Third batch of 2 January 2027. What changes for you. The [technology report](technology-report.md) tells how.*

**In release 20270102.4 you could look at the desktop.** It belonged to the administrator, and the page said: for looking, not for your mail. Now there is an account for you.

```
./1-debootstrap.sh
./desktop.sh
./run.sh desktop
```

Then you open an RDP program, the kind with which people reach a Windows computer, and go to `127.0.0.1:3388`. User `soul`, password `soul`. If you want another password, you say so when you make the disk: `PASSWORD=... ./desktop.sh`.

**The desktop takes the size of your window.** The bar at the top, the dock at the bottom. There are three tiles now, and the new one is a globe. You click it, type an address, and the page comes: on a system without Linux, in a browser that runs on the Hurd itself.

![A page in the browser on the Hurd](browser.png)

**You are an ordinary person on this machine,** and that is the point. What you do by mistake hits your own files, not the system. When you do need the administrator, `sudo` asks for your password.

**The start speaks to you.** Before, the screen stayed almost black for ten seconds, and a stranger could think that it had died. Now it says that your desktop will be here in a few seconds.

Sound, and the machine's own screen behind a password, come in the same release: that is [the fourth batch](../2027-01-02-screen/story.md).

## What is still not good

- **Everybody knows the password.** Only your own computer can reach the machine. Change the password with `passwd` before you let another computer in.
- **The browser is for pages you trust.** The walls that a browser builds around each page on Linux do not exist on the Hurd yet. Sound and video in pages are not tested.
- **End it with `sudo halt`.** If the machine just stops, its next start may ask a question about the disk.
- **Over a long line it can lag.** And where the line loses data, a letter you typed can now and then appear twice or three times. On our own computer, with nothing but the computer between the two, we have seen neither.
