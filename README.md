# Soul OS

A modern desktop that is to run on GNU Hurd, grown on Linux first. [The plan](docs/VISION.v1.txt).

![Soul OS on the GNU Hurd: the locked screen, the password, a terminal that names its kernel, two windows side by side, a page from the web, and all windows at once](https://raw.githubusercontent.com/congzhangzh/soul-os/demo/soul-os.webp)

*No Linux under this desktop: the kernel is GNU Mach, the system is the Hurd. Filmed by [a script](hurd/start/film.py) from the screen of the disk that we give away; only the waiting is shortened.*

**Now: phase I, the container.** [Soul Desktop](https://github.com/congzhangzh/soul-desktop) on Debian forky (the next release), with D-Bus,
PipeWire, the desktop portals and Chromium. It uses the Linux kernel of the computer it runs on. The same desktop over RDP: [rdp/](rdp/README.md).

**On the Hurd:** Soul Desktop runs in a virtual machine, on the machine's own screen: [hurd/](hurd/README.md).
Start a Hurd of your own with one command: [hurd/start/](hurd/start/README.md). How all of it was made, and what comes next: [the book](docs/hurd-book/README.md).
What each batch of releases changes, as a story for users and a report for engineers: [batch by batch](docs/batches/README.md).

```
docker compose up -d --build
docker compose logs | grep Open:      # the address for your browser, with its secret word
test/smoke.sh                         # is it all there?
docker compose down                   # stop; your files stay in the volume "home" (down -v removes them too)
```

Only this computer can reach it (127.0.0.1:6080). Another port: `SOUL_OS_PORT=6090 docker compose up -d`.

## What to know

- **Wayland only.** There is no X server in it, so programs that know only X11 do not run. (Debian's Chromium still brings
  X11's client libraries along; nothing uses them here.)
- **Chromium's sandbox is on.** `container/seccomp.json` is Docker's own list plus `clone` and `unshare`, which the sandbox needs.
- **No sound in your browser:** programs can play, but this way of watching carries the picture only.
- **It draws in software**, without the graphics card.
- If the build finds no servers (Docker's own network without a name service), put `SOUL_OS_BUILD_NETWORK=host` in `.env`.

## Licence

Soul OS is under the [Apache License 2.0](LICENSE), as Soul Desktop is. Two things are not:

- **Patches** (`hurd/patches/`, `hurd/uv/` where it changes other projects): each is under the licence of the project that it changes, for example GPL for GNU Mach and the Hurd, LGPL for GTK, MIT for
  wlroots and Wayland.
- **Files that name another licence in their first lines:** `hurd/net/hurd-route.c` and the server in `hurd/screen/` (GPL, version 2 or later), the rest of `hurd/screen/` (MIT).

What the scripts download stays under its own licence. The desktop's archive carries those texts in `/usr/local/share/doc/hurd-desktop`.
