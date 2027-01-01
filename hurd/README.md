# The Hurd parts

- `eventfds/`: epoll, timerfd, signalfd and eventfd for the GNU Hurd, as a library in the program itself. It carries the name of the BSDs' library
  (epoll-shim), so Wayland finds it the way it does there. `make check` runs its test, `make control` the same test on Linux's own calls.
- `patches/wayland-1.26.0-hurd.patch`: one word in the build file, the peer's credentials, the loop's descriptor for foreign loops, and a counter in the tests.
- `patches/wlroots-0.20.2-hurd.patch`: the machine's own screen, keyboard and mouse (`backend/hurd/`), two names a newer xkbcommon
  has, and two lines in tinywl so that grim can take a picture.
- `headers/`: what libdrm asks the BSDs for. `linux/input-event-codes.h` is needed too: copy it from a Linux machine into `/usr/local/include/linux`.

## The first window (2027-01-01)

Wayland 1.26.0, libdrm 2.4.134, wlroots 0.20.2 with tinywl, foot 1.29.0 and grim 1.5.0, each built in the Hurd with meson, `PKG_CONFIG_PATH=/usr/local/lib/pkgconfig`:

- libdrm: `-Dauto_features=disabled -Dtests=false -Dc_args=-DPATH_MAX=4096`
- wlroots: `-Dbackends= -Drenderers= -Dallocators= -Dxwayland=disabled -Dsession=disabled -Dcolor-management=disabled -Dlibliftoff=disabled -Dexamples=false -Dwerror=false`
- foot: `-Ddocs=disabled -Dterminfo=disabled -Dtests=false -Dwerror=false -Dc_args="-DPATH_MAX=4096 -DSO_DOMAIN=39"`
- run: `WLR_BACKENDS=headless WLR_RENDERER=pixman tinywl`, then `WAYLAND_DISPLAY=wayland-0 foot` and `grim picture.png`

That screen is one in memory; grim takes its picture.

## The machine's own screen, keyboard and mouse (2027-01-01)

As root, with the Hurd's console running (Debian starts it with the two repeaters this needs, `--repeat=kbd` and `--repeat=mouse`):

    WLR_BACKENDS=hurd WLR_RENDERER=pixman tinywl -s foot

- The console leaves the screen while the desktop runs and draws its text again when the desktop ends (Alt+Escape in tinywl).
- `WLR_HURD_MODE=1920x1080` picks another size than 1280x800. `WLR_HURD_NO_VMMOUSE=1` takes the plain PS/2 mouse.
- In QEMU (`-vga std`) the mouse's exact place and its wheel come over QEMU's own port. A plain PS/2 mouse has no wheel: the kernel does not pass it on.
- The card is QEMU's and Bochs' (PCI 1234:1111) only. Real cards come later.
- A desktop that is killed or crashes cannot give the text screen back: the last picture stays until a desktop starts and ends properly.
- Hurd 0.9's console gives one mouse event less than a read has room for, so a read for one event gets nothing; we ask for 17.

## What is shown, and the limits

Shown on Debian GNU/Hurd amd64 (2027-01-01): all 148 cases of Wayland 1.26.0's tests end as on Linux, three times in a row.

No edge-triggered epoll (EPOLLET is not defined, so a program fails to build instead of hanging), signalfd gives the signal's number only, timers are as
fine as the Hurd's clock (10 ms), and the Hurd cannot say who is at the other end of a socket: the folder of the socket, open to its owner only, stands for that.
