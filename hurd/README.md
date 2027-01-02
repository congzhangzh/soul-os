# The Hurd parts

- `eventfds/`: epoll, timerfd, signalfd and eventfd for the GNU Hurd, as a library in the program itself. It carries the name of the BSDs' library
  (epoll-shim), so Wayland finds it the way it does there. `make check` runs its test, `make control` the same test on Linux's own calls.
- `patches/wayland-1.26.0-hurd.patch`: one word in the build file, the peer's credentials, the loop's descriptor for foreign loops, and a counter in the tests.
- `screen/`: a small DRM server, so that an ordinary user can show pictures on the machine's own screen, with [its own page](screen/README.md).
  `patches/libdrm-2.4.134-hurd.patch`: libdrm talks to it.
- `patches/wlroots-0.20.2-hurd.patch`: the machine's own screen, keyboard and mouse (`backend/hurd/`), two names a newer xkbcommon
  has, and two lines in tinywl so that grim can take a picture.
- `start/`: four ways to start a Hurd. `speed/`: a test of what the system costs. [The book](../docs/hurd-book/README.md) tells how all of it works.
- `rdp/`: the RDP kit's server inside the Hurd. `net/`: a tinc node and an NFS client that talks to a Linux server of today, with [their own page](net/README.md).
  `web/`: a browser, PipeWire, and Chromium from a Linux machine as a window of the Hurd's desktop, also with [a page](web/README.md).
- `headers/`: what libdrm asks the BSDs for. `linux/input-event-codes.h` is needed too: copy it from a Linux machine into `/usr/local/include/linux`.

## The first window (2027-01-01)

Wayland 1.26.0, libdrm 2.4.134, wlroots 0.20.2 with tinywl, foot 1.29.0 and grim 1.5.0, each built in the Hurd with meson, `PKG_CONFIG_PATH=/usr/local/lib/pkgconfig`:

- libdrm: `-Dauto_features=disabled -Dtests=false -Dc_args=-DPATH_MAX=4096`
- wlroots: `-Dbackends= -Drenderers= -Dallocators= -Dxwayland=disabled -Dsession=disabled -Dcolor-management=disabled -Dlibliftoff=disabled -Dexamples=false -Dwerror=false`
- foot: `-Ddocs=disabled -Dterminfo=disabled -Dtests=false -Dwerror=false -Dc_args="-DPATH_MAX=4096 -DSO_DOMAIN=39"`
- run: `WLR_BACKENDS=headless WLR_RENDERER=pixman tinywl`, then `WAYLAND_DISPLAY=wayland-0 foot` and `grim picture.png`

That screen is one in memory; grim takes its picture.

## The machine's own screen, keyboard and mouse (2027-01-01)

With the Hurd's console running (Debian starts it with the two repeaters this needs, `--repeat=kbd` and `--repeat=mouse`), and [the server](screen/README.md) started with
`--console-held`. Root starts it, and it runs as USER, to whom `/dev/dri/card0` belongs:

    soul-seat USER env XDG_RUNTIME_DIR=/run/user/UID WLR_BACKENDS=hurd WLR_RENDERER=pixman tinywl -s foot

- The console leaves the screen while the desktop runs and draws its text again when the desktop ends (Alt+Escape in tinywl).
- `WLR_HURD_MODE=1920x1080` picks another size than 1280x800.
- In QEMU (`-vga std`) the mouse's exact place and its wheel come over QEMU's own port. A plain PS/2 mouse has no wheel: the kernel does not pass it on.
- The card is QEMU's and Bochs' (PCI 1234:1111) only. Real cards come later.
- A desktop that is killed or crashes gives the text screen back too: the server and `soul-seat` see to it.
- Hurd 0.9's console gives one mouse event less than a read has room for, so a read for one event gets nothing; we ask for 17.

## Soul Desktop (2027-01-01)

The whole of it runs on the machine's own screen: the dock, the menu bar, the clock, title bars, windows side by side, the overview.

1. Debian's GTK for the Hurd knows only X11. Build GTK 4.20.3 with `patches/gtk-4.20.3-hurd.patch`: `meson setup b --wrap-mode=nofallback --prefix=/usr/local
   --libdir=lib --buildtype=release -Dx11-backend=false -Dwayland-backend=true -Dbroadway-backend=false -Dvulkan=disabled -Dmedia-gstreamer=disabled
   -Dprint-cups=disabled -Dprint-cpdb=disabled -Dintrospection=enabled -Dbuild-demos=false -Dbuild-testsuite=false -Dbuild-examples=false -Dbuild-tests=false`.
   It needs libgtk-4-dev's and librsvg2-dev's dependencies, and about six minutes.
2. gtk4-layer-shell 1.3.0: `-Dvapi=false`.
3. Debian's python3-gi, python3-gi-cairo, python3-cairo, dconf-cli, librsvg2-common, adwaita-icon-theme, fonts-cantarell; foot with `ninja install`.
4. Soul Desktop 20270101.3 with `patches/soul-desktop-20270101.3-hurd.patch`, then `WLROOTS=… soul/build.sh SOUL`.
5. Soul copied to `/opt/soul`; then as root `desktop/soul-screen start USER`. `LOCKED=1` before it: it starts locked.

Not there: X11 programs, and what Soul asks Linux's /proc for (the inspector's numbers, who uses a camera).

## A session over RDP, from the Hurd itself (2027-01-01)

The server of our [RDP kit](https://github.com/congzhangzh/rdp-release-kit) runs inside the Hurd and shares a Soul that has no monitor: a session of its
own for an ordinary user.

1. The kit's FreeRDP, `release-20270101.6` of https://github.com/congzhangzh/FreeRDP, with `patches/freerdp-release-20270101.6-hurd.patch` and `…-sound-on-a-slow-line.patch`; then `rdp/build.sh FREERDP`.
2. Soul Desktop as above, copied to `/opt/soul`; an ordinary user with a password, called `soul` here.
3. As root: `rdp/soul-rdp start` (also `stop`, `state`, and a user's name after it). It listens on port 3388. In QEMU, `hostfwd=tcp:ADDRESS:23388-:3388` lets others in.

Shown: the login with the user's password, the desktop, typing, and that a wrong password is refused; the server comes back when it ends.
The picture goes as AV1 (libaom) or RemoteFX. Sound goes along when PipeWire is there ([web/](web/README.md)). Not there yet: H.264 and AV2, files and USB over RDP,
the client's own screen size (it scales the 1280x720), and the session manager: one user, one desktop.

**Only for a machine you can lose:** this kernel stopped once in a parallel build (`vm_page_seg_free_to_buddy: Assertion failed`), and the disk needed a
repair by hand. `gnumach-image-amd64-smp` lets the Hurd use several CPUs: seven programs at once took 1.6 s instead of about 10. Only what the command `/usr/sbin/smp` starts
runs on them, with the whole path of the program: `/usr/sbin/smp /usr/bin/ninja -j7`.

## The machine's screen over RDP

`door/run.sh ADDRESS` starts a container on the computer that runs QEMU (`-vnc 127.0.0.1:26`): the server of our
[RDP kit](https://github.com/congzhangzh/rdp-release-kit) shows that screen on port 23388 of the addresses you name. The user is `soul`, with the
password of [`rdp/`](../rdp/README.md), whose image it builds on. Nothing is forwarded into the machine itself: the server runs on Linux beside it, not on
the Hurd. It is for the desktop on the machine's own screen. The picture keeps the machine's size (1280x800, `SIZE` in the container's environment), and there is no sound.

## What is shown, and the limits

Shown on Debian GNU/Hurd amd64 (2027-01-01): all 148 cases of Wayland 1.26.0's tests end as on Linux, three times in a row.

No edge-triggered epoll (EPOLLET is not defined, so a program fails to build instead of hanging), signalfd gives the signal's number only, timers are as
fine as the Hurd's clock (10 ms), a timer for a time of day notices within a second that the clock was set,
closing a descriptor ends its watch in an epoll even when a copy (dup) of it lives on, and the Hurd cannot say who is at the other end of a socket: the folder of the socket, open to its owner only, stands for that.
