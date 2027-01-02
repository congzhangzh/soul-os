# The desktop as one archive

`hurd/start/desktop.sh` puts [Soul Desktop](https://github.com/congzhangzh/soul-desktop) on the disk of way 1:

```
cd hurd/start
./1-debootstrap.sh          # a Hurd
./desktop.sh                # a copy of it, with the desktop: Debian's packages and our archive
./run.sh desktop            # then look at 127.0.0.1:5900 with a VNC viewer
```

![A terminal on the Hurd](desktop.png)

Only your own computer can reach the screen and the login. There is no password: you come in with `ssh -i out/key -p 2226 root@127.0.0.1`. The desktop runs as root, because only root may reach
the card; so use this machine to look and to try, not for your mail. In the machine: `soul-screen start`, `stop`, `state`; what the desktop says is in `/var/log/soul-screen.log`.

| File | What it is |
|---|---|
| `sources.list.txt` | each part that Debian does not have in the form we need: version, sum, where it comes from, our patch, its licence |
| `build.sh` | builds all of them in a fresh Hurd and packs them: `hurd-desktop.tar.xz` |
| `soul-screen` | starts and stops the desktop on the machine's own screen |

**Not in it yet:** sound, the RDP server, and the web browser; their recipes are in [`../web`](../web/README.md) and [`../rdp`](../rdp). How it all works: [the book](../../docs/hurd-book/03-how-it-works.md).
