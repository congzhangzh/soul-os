# Web browser, Chromium and PipeWire on Debian GNU/Hurd (amd64), first version

2027-01-01. Tested in one virtual machine (QEMU with KVM, 1 processor, 4 GB of memory) that runs Soul Desktop on our wlroots, Wayland 1.26,
GTK 4.20.3 built for Wayland, and our epoll library (`epoll-shim`).

| Part | State |
|---|---|
| A browser on the Hurd itself | works: WebKitGTK 2.50.6 in a native Wayland window, https, Javascript, tabs |
| PipeWire 1.6.12 and WirePlumber 0.5.21 | work: sound and video go from program to program, no sound hardware |
| Sound over RDP | works: what programs play goes through PipeWire to the RDP kit's server and to the client |
| Chromium 156 | works as a window of the Hurd's desktop, but it **runs on a Linux machine**; there is no Chromium for the Hurd |

## 1. The browser: `soul-web`

`browser/soul-web` is a small Python program on GTK 4 and Debian's own WebKitGTK 6.0. Address bar and search, back, forward, reload, tabs,
find in page, zoom, downloads, cookies. It has an icon and a menu entry; the dock reads those when the desktop starts.

Checked:
- https pages open, by typing (Ctrl+L) and by clicking a link.
- A test page: typing into a field, a button, a canvas at 32 to 34 pictures a second, a worker, localStorage, WebAssembly is
  there. 50 million turns of a loop take about 0.5 s.
- Typing in the address bar: 30 of 30 letters seen; half of them within 30 ms, 9 of 10 within 110 ms, the slowest 241 ms. The screen was
  looked at every 30 ms, so smaller times cannot be told apart.

Two repairs were needed, both in `browser/gdk-no-x11.c`, a small library loaded before WebKit:
- Debian's WebKitGTK wants seven X11 functions of GTK, and a GTK for Wayland alone has none: it did not even load.
- The screen of a virtual machine says it is 0 mm wide. Every page after the first then got the zoom "not a number" and showed one colour.

Limits:
- **WebKit's sandbox is not there on the Hurd** (it is made of Linux parts), and the test session runs as root. Use it as an ordinary user, and for pages you trust.
- No graphics card: everything is drawn by the processor, no WebGL.
- Sound and video in pages: not tested. WebKit is not told about PipeWire.
- In one test the last two letters typed right before a mouse click were lost. Reason not known.
- Some sites could not be reached from the test network, so they were not tried.

## 2. PipeWire and WirePlumber

`../patches/pipewire-1.6.12-hurd.patch`, `../patches/wireplumber-0.5.21-hurd.patch`; build with `recipes/build-pipewire.sh` and
`recipes/build-wireplumber.sh`. `pipewire-session start` starts both, `pipewire-session stop` ends them. `../rdp/soul-rdp start` starts them with
the desktop.

Checked:
- PipeWire's own tests: 50 of 50. WirePlumber's own tests were not built or run.
- `pw-cli info 0` answers: version "1.6.12", name "pipewire-0".
- Sound, linked by WirePlumber alone: of 144000 frames 144000 came back, 0 samples differ (`recipes/pipewire-auto-test.sh`). By hand with
  pw-link the same, three times (`recipes/pipewire-audio-test.sh`).
- Video, which is what a desktop sharing server needs: `pipewire/frames.c`, a small client of its own linked with libpipewire-0.3, took
  145 pictures of 1280x800 in 6 s from PipeWire's example source, all different, 25.0 a second (25 were asked for).
- `pkg-config --modversion libpipewire-0.3` says 1.6.12. Programs need `PKG_CONFIG_PATH=/usr/local/lib/pkgconfig` and
  `LD_LIBRARY_PATH=/usr/local/lib`.

What the Hurd needed, beyond missing names:
- Error numbers there are 0x40000000 + n. PipeWire marks "the answer comes later" with the same bit, so a driver's positive EBUSY was
  waited for without end and no graph ever started. **Other code that returns positive error numbers through PipeWire has the same trap.**
- A file must be open for writing to be locked.
- Process 1 is its own parent. WirePlumber walks up the parents until 0: it never came back, ate all memory in under a minute and the
  system went down. Repaired in `lib/wp/proc-utils.c`.

Limits:
- **Blocks of 1024 frames (21 ms) or more.** With 512, 105470 samples of the recording were wrong; with 256 the tone was not found. The timers
  are 10 ms coarse. `pipewire/10-hurd.conf` sets 1024.
- No sound hardware, no Bluetooth, no camera: only a sink without hardware ("No sound hardware").
- No real-time priority, no choice of processor for a thread, no priority inheritance; the log says so at each start.
- PipeWire does not learn who the other side of its socket is (the Hurd has no such call that PipeWire knows), so its rules by program or
  user cannot be trusted. Everybody who can open the socket is let in: keep `$XDG_RUNTIME_DIR` closed to others.
- Pictures go through shared memory that is copied; no graphics memory.
- The desktop does not offer its own screen through PipeWire yet: only the library and the way through it are proved. No portal was tried.

## 3. Chromium

### A native port: not now

Looked up in the source of 156.0.8078.159:
- `build/build_config.h` ends in `#error Please add support for your platform`: the Hurd is not in its list.
- `build/config/BUILDCONFIG.gn` ends in `assert(false, "Unsupported target_os")`: no toolchain for it either.
- `base/` waits with epoll and eventfd on Linux (`message_pump_epoll.cc`), and `mojo/core` builds `channel_linux` for Linux only. Our library
  could carry the first; the second would need the plain POSIX way.
- The sandbox (`sandbox/linux`) is seccomp and namespaces. The Hurd has neither, so a port would run without one.
- Not checked, from general knowledge: V8, the process metrics and crashpad read Linux's `/proc`; the source is several GB when unpacked and a
  build takes many processor hours and far more memory than this machine has.

### What works: Chromium on Linux, its window here

`far-chromium` starts Chromium on a Linux machine over ssh, and waypipe carries its Wayland window over. It is a normal window: its own icon
in the dock, the desktop's menu, tiling.

- Linux side: `chromium/run-linux-side.sh "PUBLIC KEY"`, a container without root with Chromium, sshd (one user, key only) and waypipe.
- Hurd side: `recipes/build-waypipe.sh` with `../patches/waypipe-0.10.6-hurd.patch`, then `recipes/install.sh`, and a host `far` in `~/.ssh/config`
  (example in `run-linux-side.sh`).
- waypipe is the C program of the tag v0.10.6 on both sides (it calls itself 0.11.0). Patch: the Hurd answers -1, "no limit", when asked how
  many pieces one write may have; waypipe took that as the number and wrote nothing, for ever.

Checked:
- Pages opened by typing into the address bar.
- Typing: 30 of 30 letters seen; 9 of 10 within 31 ms, which is the first look at the screen after the key; the slowest 766 ms. **Both sides were
  on the same computer**: over a real line add its round trip, and the time for big pictures when scrolling.
- Chromium's own sandbox is on, in the container without root ("You are adequately sandboxed").

Limits:
- No Linux machine, no Chromium. Its files and downloads are on that machine; its sound comes through the same ssh connection into the desktop's PipeWire (a test tone arrived; long listening is not tested). Copy and paste between the two was not tested.
- No graphics card on either side; scrolling and video were not measured.
- When the ssh connection breaks, the window is gone.
- The dock pins one browser and picks the shortest file name, so it picks Chromium. Without `chromium.desktop` it picks `soul-web`.

## Hurd itself, seen on the way

- The kernel for several processors (`gnumach-image-amd64-smp`) stopped once during a parallel build:
  `vm_page_seg_free_to_buddy: Assertion 'page->order == VM_PAGE_ORDER_UNLISTED' failed`; the disk needed a repair by hand. Everything above was
  tested with the kernel for one processor.
- When memory runs out the system goes down: the pager lost data and the file system's own process died. A limit per program would help.

## Files

- `browser/` the browser, its library, icon and menu entry
- `pipewire/` settings, start script, `frames.c`
- `chromium/` the Linux side, `far-chromium`, menu entry
- `../patches/` against the untouched upstream releases, `patch -p1`
- `recipes/` builds, `install.sh`, tests

Upstream archives used (sha256): PipeWire 1.6.12 `73dd5d5c7e67993d33de0930df5189bd5cb8883d8e3c81ab7866b1370f029eb3`, WirePlumber 0.5.21
`163f8e49725a1d442c7223799fad4764b1e07b18fd8218d6a4f9b2ac3096f844`.
