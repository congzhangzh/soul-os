# Soul OS

A modern desktop that is to run on GNU Hurd, grown on Linux first. [The plan](docs/VISION.v1.txt).

**Now: phase I, the container.** [Soul Desktop](https://github.com/congzhangzh/soul-desktop) on Debian forky (the next release), with D-Bus,
PipeWire, the desktop portals and Chromium. It uses the Linux kernel of the computer it runs on. The same desktop over RDP: [rdp/](rdp/README.md).

**On the Hurd:** Soul Desktop runs in a virtual machine, on the machine's own screen: [hurd/](hurd/README.md).
Start a Hurd of your own with one command: [hurd/start/](hurd/start/README.md). How all of it was made, and what comes next: [the book](docs/hurd-book/README.md).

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
