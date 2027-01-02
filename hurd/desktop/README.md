# The desktop as one archive

`hurd/start/desktop.sh` puts [Soul Desktop](https://github.com/congzhangzh/soul-desktop) on the disk of way 1:

```
cd hurd/start
./1-debootstrap.sh          # a Hurd
./desktop.sh                # a copy of it, with the desktop: Debian's packages and our archive
./run.sh desktop            # leave it running
```

**Your desktop:** an RDP program to `127.0.0.1:3388`, user `soul`, password `soul` (`PASSWORD=... ./desktop.sh` chooses another). It is an ordinary account; `sudo` works with the same password. With it come a terminal and a web browser, *Web*.

**The machine's own screen:** a VNC viewer to `127.0.0.1:5900`. This one still runs as root, because only root may reach the card: for looking, not for your mail.

![A terminal on the Hurd](desktop.png)

Only your own computer can reach the two, and the login by `ssh -i out/key -p 2226 root@127.0.0.1`. Everybody knows the password: change it with `passwd` before you let another computer in. In the machine, as root: `soul-rdp start`, `stop`, `state` for
your desktop, `soul-screen start`, `stop`, `state` for the one on the screen.

| File | What it is |
|---|---|
| `sources.list.txt` | each part that Debian does not have in the form we need: version, sum, where it comes from, our patch, its licence |
| `build.sh` | builds all of them in a fresh Hurd and packs them: `hurd-desktop.tar.xz` |
| `soul-screen` | starts and stops the desktop on the machine's own screen |

**Sound** is on the disk, but off: it is still being tested. `SOUND=1 ./desktop.sh` turns it on, but the machine can stand still with it: not with files you need. How it all works: [the book](../../docs/hurd-book/03-how-it-works.md).
