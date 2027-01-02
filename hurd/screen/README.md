# The screen for an ordinary user

On Linux the kernel owns the graphics card, and an ordinary user's desktop asks it for pictures through DRM. The Hurd's kernel does not do that, and it need not: here a server does it. `hurd-drm` is a
translator, a program behind a file. The file is `/dev/dri/card0`, and programs use it through the same library as on Linux, libdrm. So nothing of a desktop has to run as root.

| File | What it is | Licence, and what it is taken from |
|---|---|---|
| `hurd-drm.c`, `server.h`, `Makefile` | the server; it alone touches the card | GPL, version 2 or later: the frame after the Hurd's `trans/random.c`, `trans/password.c` and `libtrivfs/mig-decls.h`; the part for the card from our wlroots backend (MIT) |
| `hurd_drm.defs`, `hurd_drm.h`, `hurd_drm_types.h` | the one remote call between libdrm and the server | MIT, new |
| `soul-seat.c` | the starter that hands keyboard and mouse to a user's desktop | MIT; the part for the virtual machine's mouse from our wlroots backend |
| `../patches/libdrm-2.4.134-hurd.patch` | the other side, in libdrm, with a copy of the three files of the call | MIT |
| `../patches/wlroots-0.20.2-hurd.patch` | `backend/hurd`, which draws through libdrm | MIT |

## Build and use

In the Hurd, with Debian's `gcc make mig hurd-dev gnumach-dev`, and libdrm's source with our patch: `make install LIBDRM=/path/to/libdrm-2.4.134`. Then as root, for a user who may have the screen:

```
mkdir -p /dev/dri; touch /dev/dri/card0; chown USER /dev/dri/card0; chmod 600 /dev/dri/card0
settrans -a /dev/dri/card0 /usr/local/sbin/hurd-drm
```

The owner and the mode of the file decide who may use the card; everybody else gets "permission denied". A program needs nothing that is special for the Hurd:

```c
int fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
drmModeCreateDumbBuffer(fd, 1280, 800, 32, 0, &handle, &pitch, &size);
drmModeAddFB(fd, 1280, 800, 24, 32, pitch, handle, &fb);
drmModeMapDumbBuffer(fd, handle, &offset);
uint32_t *picture = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, offset);
drmModeSetCrtc(fd, crtc, fb, 0, 0, &connector, 1, &mode);      /* on the screen */
drmModeDirtyFB(fd, fb, clips, count);                          /* these rectangles have changed */
```

Page flips with their event, and the event of the next vertical blank (`drmCrtcQueueSequence`), work too. When the program ends, is killed or takes its picture down, the text console comes back.

## How it works

- **One call.** The Hurd's own `ioctl()` describes its arguments in the request's number and cannot carry DRM's large structs with pointers in them. So libdrm sends each request as one remote call: the struct, and its arrays behind it.
- **Memory.** Each open has its own object: ordinary memory in which its pictures lie. The server copies them to the card. The card's memory is never handed out.
- **Copying is cheap when little changes.** At 1280x800 a whole picture takes 13 ms, a rectangle of 200x40 a tenth of a millisecond. So a desktop does well to use `drmModeDirtyFB` with the rectangles that changed.
- **Starting other programs.** At a fork Mach gives a shared mapping that is smaller than its memory object a copy of its own, in the parent too; after that the server would see nothing new.
  Our libdrm marks the mappings of a card as not inherited before each fork. So they are not there in the child, unlike on Linux.
- **Keyboard and mouse.** The console's `/dev/cons/kbd` and `/dev/cons/mouse` belong to root and know no `chown`. `soul-seat USER COMMAND` opens them, becomes the user and runs the command, which finds the numbers of the open
  files in `WLR_HURD_INPUT`. It also passes on what the virtual machine says about the mouse's place, which only root may read, and it gives the console back when the command ends.
- **One reader of the keyboard.** The console of Hurd 0.9 counts each look at `/dev/cons/kbd`, but only the last close. With a second one the text never comes back. So while `soul-seat` holds it, the server is started with
  `--console-held` and keeps its hands off, and nobody else should open that file, or even ask for its date.

## What it cannot do yet

- One card, the one that QEMU and Bochs show (PCI 1234:1111), with one screen and 32 bits a pixel. No real card.
- No cursor plane, no other planes, no atomic requests, no sharing of pictures between programs (PRIME), no 3D.
- No double buffer in the card: a fast picture can tear.
- 128 MB of pictures for each open, 16 opens that have pictures.
- If the server itself is killed, its last picture stays.
- After the first desktop since the start of the machine has ended, the console lacks the lines that it wrote while the desktop came up. It takes the login all the same.
