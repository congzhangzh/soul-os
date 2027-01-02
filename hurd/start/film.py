#!/usr/bin/env python3
"""The film of Soul OS, from the real screen of a machine that runs the finished disk.

    ./run.sh desktop &          python3 film.py 5900 out/soul-os.webp

It sits at the machine as a person does, over VNC: it looks at the screen, types and clicks. Nothing is drawn or added. Only the waiting is shortened:
a picture that does not change stands for 0.9 seconds at most. Needs Pillow. It ends with 1 when a step did not change the screen, so a broken desktop makes no film."""
import socket, struct, sys, threading, time
from PIL import Image, ImageChops

KEYS = {"Return": 0xFF0D, "Super": 0xFFEB, "Left": 0xFF51, "Right": 0xFF53, "Ctrl": 0xFFE3, "Shift": 0xFFE1}
LONGEST, STEP, SIZE = 0.9, 0.12, (1152, 720)


class Screen:
    """The machine's screen, keyboard and mouse."""

    def __init__(self, port):
        self.end = time.monotonic() + 120
        while True:
            try:
                self.s = socket.create_connection(("127.0.0.1", port), 10)
                break
            except OSError:
                if time.monotonic() > self.end:
                    raise
                time.sleep(0.2)
        self.s.settimeout(30)
        self.lock, self.frames, self.going = threading.Lock(), [], True
        self.get(12); self.send(b"RFB 003.008\n"); self.get(self.get(1)[0]); self.send(b"\x01"); self.get(4); self.send(b"\x01")
        self.w, self.h = struct.unpack(">HH", self.get(4)); self.get(16); self.get(struct.unpack(">I", self.get(4))[0])
        self.send(struct.pack(">BxxxBBBBHHHBBBxxx", 0, 32, 24, 0, 1, 255, 255, 255, 16, 8, 0))
        self.send(struct.pack(">BxHiii", 2, 3, 0, -223, -257))      # plain pictures, a screen that changes its size, and absolute places for the mouse
        self.s.settimeout(None)         # a screen on which nothing moves says nothing
        self.image, self.seen = Image.new("RGB", (self.w, self.h)), 0

    def send(self, data):
        with self.lock:
            self.s.sendall(data)

    def get(self, n):
        b = bytearray()
        while len(b) < n:
            d = self.s.recv(n - len(b))
            if not d:
                raise EOFError("the machine's screen is gone")
            b += d
        return bytes(b)

    def watch(self):
        """Take a picture each STEP seconds, and keep those that differ from the one before, with their time."""
        whole = 0
        while self.going:
            began = time.monotonic()
            self.send(struct.pack(">BBHHHH", 3, whole, 0, 0, self.w, self.h)); whole = 1
            before = self.image.copy()
            changed = self.update()
            box = ImageChops.difference(before, self.image).getbbox() if changed else None
            if changed is None:
                box = (0, 0, self.w, self.h)
            if box and box[2] - box[0] > 3 and self.w >= 1024:       # not a blinking text cursor, and not the smaller text screen of the first seconds
                self.frames.append((time.monotonic(), self.image.copy()))
            if changed is None:
                whole = 0
            time.sleep(max(0, STEP - (time.monotonic() - began)))

    def update(self):
        while True:
            kind = self.get(1)[0]
            if kind == 3:
                self.get(3); self.get(struct.unpack(">I", self.get(4))[0])
            elif kind == 0:
                break
        self.get(1); changed = False
        for _ in range(struct.unpack(">H", self.get(2))[0]):
            x, y, w, h, how = struct.unpack(">HHHHi", self.get(12))
            if how == -223:
                self.w, self.h = w, h; self.image = Image.new("RGB", (w, h)); changed = None
            elif how == 0:
                part = Image.frombytes("RGB", (w, h), self.get(w * h * 4), "raw", "BGRX")
                if changed is not None and self.image.crop((x, y, x + w, y + h)).tobytes() != part.tobytes():
                    changed = True
                self.image.paste(part, (x, y))
        return changed

    def key(self, *names):
        codes = [KEYS.get(n) or ord(n) for n in names]
        for c in codes:
            self.send(struct.pack(">BBxxI", 4, 1, c)); time.sleep(0.03)
        for c in reversed(codes):
            self.send(struct.pack(">BBxxI", 4, 0, c)); time.sleep(0.03)

    def type(self, text):
        for c in text:
            self.key(*(("Shift", c) if c in ":~?\"" or c.isupper() else (c,))); time.sleep(0.05)
        self.key("Return")

    def move(self, x, y):
        x0, y0 = getattr(self, "at", (self.w // 2, self.h // 2))
        for i in range(1, 9):
            self.send(struct.pack(">BBHH", 5, 0, x0 + (x - x0) * i // 8, y0 + (y - y0) * i // 8)); time.sleep(0.03)
        self.at = (x, y)

    def click(self, x, y):
        self.move(x, y); time.sleep(0.2)
        for b in (1, 0):
            self.send(struct.pack(">BBHH", 5, b, x, y)); time.sleep(0.12)

    def quiet(self, what, seconds=1.0, longest=30, must=True):
        """Wait until the screen has changed since the last step and then stood still for so long."""
        began, n = time.monotonic(), self.seen      # not the number of now: the desktop is often quicker than this program
        while time.monotonic() - began < longest:
            time.sleep(0.1)
            if len(self.frames) > n and time.monotonic() - self.frames[-1][0] > seconds:
                break
        if must and len(self.frames) == n:
            sys.exit(f"nothing changed on the screen: {what}")
        self.seen = len(self.frames)
        print(f"{time.monotonic() - self.start:6.1f} s  {what}", flush=True)


def film(frames, file):
    """Equal pictures are one picture; each stands as long as it really did, but not longer than LONGEST."""
    pictures = [p.resize(SIZE, Image.LANCZOS) for _, p in frames]
    lengths = [int(1000 * min(LONGEST, b[0] - a[0])) for a, b in zip(frames, frames[1:])] + [1800]
    pictures[0].save(file, save_all=True, append_images=pictures[1:], duration=lengths, loop=0, quality=72, method=4, allow_mixed=True)
    print(f"{file}: {len(pictures)} pictures, {sum(lengths) / 1000:.1f} s")


def main(port, file, password="soul"):
    s = Screen(port); s.start = time.monotonic()
    watcher = threading.Thread(target=s.watch, daemon=True); watcher.start()
    while not s.frames or len(s.frames[-1][1].resize((64, 40)).getcolors(4096)) < 40:       # the lock has a clock on a coloured ground
        if time.monotonic() - s.start > 180:
            sys.exit("no locked screen after three minutes")
        time.sleep(0.2)
    s.quiet("the locked screen", 2, 15, must=False); first = max(0, len(s.frames) - 2)
    dock = s.h - 32
    s.type(password); s.quiet("the password opens the desktop", 1.5)
    s.click(s.w // 2 + 64, dock); s.quiet("a terminal", 1.5); s.type("uname -a"); s.quiet("under it: GNU Mach and the Hurd", 1)
    s.key("Super", "Left"); s.quiet("the terminal on the left half")
    s.click(s.w // 2, dock); s.quiet("the browser", 2.5); s.key("Super", "Right"); s.quiet("the browser on the right half", 1.5)
    s.key("Ctrl", "l"); time.sleep(0.3); s.type("https://www.gnu.org/software/hurd/"); began = time.monotonic()
    while len(s.image.crop((s.w // 2 + 20, 120, s.w - 20, s.h - 90)).getcolors(1 << 20)) < 60:      # empty: a few colours; a page has letters with soft edges
        if time.monotonic() - began > 60:
            sys.exit("the browser shows no page after a minute")
        time.sleep(0.2)
    s.quiet("a page from the web", 3)
    s.click(s.w // 2 - 64, dock); s.quiet("the overview of all windows", 1.5); s.key("Super"); s.quiet("and back")
    s.going = False; watcher.join(5)
    film(s.frames[first:], file)


if __name__ == "__main__":
    main(int(sys.argv[1]), sys.argv[2], *sys.argv[3:])
