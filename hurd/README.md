# The Hurd parts

- `eventfds/`: epoll, timerfd, signalfd and eventfd for the GNU Hurd, as a library in the program itself. It carries the name of the BSDs' library
  (epoll-shim), so Wayland finds it the way it does there. `make check` runs its test, `make control` the same test on Linux's own calls.
- `patches/wayland-1.26.0-hurd.patch`: one word in the build file, the peer's credentials, the loop's descriptor for foreign loops, and a counter in the tests.
- `patches/wlroots-0.20.2-hurd.patch`: two names a newer xkbcommon has, and two lines in tinywl so that grim can take a picture.
- `headers/`: what libdrm asks the BSDs for. `linux/input-event-codes.h` is needed too: copy it from a Linux machine into `/usr/local/include/linux`.

## The first window (2027-01-01)

Wayland 1.26.0, libdrm 2.4.134, wlroots 0.20.2 with tinywl, foot 1.29.0 and grim 1.5.0, each built in the Hurd with meson, `PKG_CONFIG_PATH=/usr/local/lib/pkgconfig`:

- libdrm: `-Dauto_features=disabled -Dtests=false -Dc_args=-DPATH_MAX=4096`
- wlroots: `-Dbackends= -Drenderers= -Dallocators= -Dxwayland=disabled -Dsession=disabled -Dcolor-management=disabled -Dlibliftoff=disabled -Dexamples=false -Dwerror=false`
- foot: `-Ddocs=disabled -Dterminfo=disabled -Dtests=false -Dwerror=false -Dc_args="-DPATH_MAX=4096 -DSO_DOMAIN=39"`
- run: `WLR_BACKENDS=headless WLR_RENDERER=pixman tinywl`, then `WAYLAND_DISPLAY=wayland-0 foot` and `grim picture.png`

The screen is one in memory: nothing is on the machine's own screen yet, and no keyboard or mouse reaches it.

## What is shown, and the limits

Shown on Debian GNU/Hurd amd64 (2027-01-01): all 148 cases of Wayland 1.26.0's tests end as on Linux, three times in a row.

No edge-triggered epoll (EPOLLET is not defined, so a program fails to build instead of hanging), signalfd gives the signal's number only, timers are as
fine as the Hurd's clock (10 ms), and the Hurd cannot say who is at the other end of a socket: the folder of the socket, open to its owner only, stands for that.
