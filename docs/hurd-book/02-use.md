# 2. What it is like to use

State: half. The measurements over a distant line come from one evening and one person. Missing: tests with other people, accessibility, a printer, a camera, files over
the remote connection.

An operating system is judged by what a person can do with it, so this chapter comes before the technical one.

## Before and now

| A person wants to | On Debian GNU/Hurd before | Now |
|---|---|---|
| see a modern desktop | X11 with older desktops | a dock, a menu bar, windows side by side, an overview, all on Wayland |
| use it on the machine's own screen | yes, X11 | yes, and the text screen comes back when the desktop ends |
| use it from another computer or a phone | by ssh, text only, or an X server on the other side | an RDP program; seen with one on a phone and with FreeRDP |
| hear something | no | yes, over the remote connection |
| browse the web | text browsers, some older graphical ones | a WebKit browser on the Hurd itself; Chromium as a window, running on a Linux machine beside it |
| reach files on a Linux server | only if the server turned on an old protocol | yes, NFS 3 over TCP |
| put the machine into a private network | no | yes, as a tinc node |
| start one from nothing | a ready image, or an installer with questions | one command (chapter 4) |

The middle column is what Debian's packages offered when we began; it is our own reading of them, not a survey.

## Speed: the limits that matter

People judge a computer by delays, and the limits have been the same for decades: up to **0.1 second** feels immediate; up to **1 second** keeps the thought together,
though one notices it; beyond **10 seconds** attention is gone [5]. So these are the numbers to hold against:

| What | Measured | Verdict |
|---|---|---|
| A letter typed in the WebKit browser until it is on the screen | half within 30 ms, 9 of 10 within 110 ms, the slowest 241 ms | immediate, nearly always |
| The same in Chromium's window, both machines on one computer | 9 of 10 within 31 ms, the slowest 766 ms | immediate, with rare pauses |
| A canvas that moves | 32 to 34 pictures a second | smooth enough to read and work, not for games |
| Starting 100 small programs one after another | 0.08 s (0.05 s on Linux, same computer) | no difference to feel |
| A shell loop of 200,000 steps | 0.32 s (0.35 s on Linux) | the same |

The screen was looked at every 30 ms, so smaller times cannot be told apart.

The last two lines answer the first question everybody asks: *is the Hurd slow because it is a microkernel?* For work inside a program, no. With hardware virtualization
the processor does the same work at the same speed. What costs is elsewhere: at every step outside the program, and in waiting. Chapter 6 has the numbers. Over a distance, something
else decides:

## Distance: what a phone taught us

A desktop from far away is a different test. One evening a phone was connected over a slow line. The server measured it at every login:

- between **55 and 506 kbit/s**;
- answers after **0.1 to 0.3 s** when the line was quiet, and after **more than 2 s** when it was full.

This is what went wrong, in the order a person meets it. Each time the fault was not where it seemed to be.

1. **"Insufficient privileges."** The person had logged in as the administrator. The desktop belonged to another user, and the server was right to refuse. But the phone's
   program showed only Windows' words for it. *Lesson:* the server knows the real reason ("this session belongs to …") and has no way to say it in a protocol that only
   carries numbers [6]. So the instructions must say which name to use, in the first line.
2. **"Activation timed out."** The line was full: at that moment one of our own builds was downloading over it. The name was right, the picture came too late. *Lesson:* a slow line looks
   exactly like a broken server.
3. **It works, but it crawls.** The server followed the line and sent less picture, as it should. But whenever it had *no new measurement*, it took the line for unlimited and
   switched the sound back from 32 kbit/s to full size. On a line of 400 kbit/s the sound then arrived up to 30 seconds late and pushed the picture aside. The repair
   is one condition: *no knowledge is no reason to send more.* Old and new server were then run side by side, each on a line of 300 kbit/s. Both turned the sound down. The old one turned it up again after 20
   seconds, the new one had not when the test ended, 56 seconds after it had turned the sound down. *What is left:* the server measures the line by the pictures it sends. If nothing moves on the screen after the login, it learns nothing, and the sound
   starts and stays at full size. The repair keeps a good setting; it does not find one.
4. **No sound from the browser.** Chromium runs on another machine, and the bridge that carries its window (waypipe) carries no sound. Now the same ssh connection carries a second
   channel: the browser speaks to what looks like a local PulseAudio socket, and at the other end PipeWire in the Hurd plays it. A test tone arrived at its full
   strength; a long listening test is open.

None of the four is about the Hurd. All four decide whether a person says "it works".

## Small things that count

- **One name, one password, one key.** The desktop has its own user. The administrator comes in by key only.
- **The machine comes back by itself.** The desktop, its sound and its network are started at boot. (Seen for each part by itself; the whole way after a real restart of the
  machine is tested on a copy only.)
- **`python`, `curl`, `sudo`.** The first thing a person types is not the desktop, it is a command they know. Three of them were missing on the first evening. Chapter 5 begins there.
- **A machine that sleeps is a machine that is down.** The computer under the virtual machine went to sleep by itself from its login screen, after
  the person there had logged out. Everything on it survived, but from far away that looks the same as a crash.

## What is still bad

- One user at a time. The machine's own screen and the remote desktop are two desktops, and the screen has one size; the remote one takes the size of the window.
- A real loss of power or memory ends the whole system (chapter 3).
- The browser on the Hurd has no sandbox. Use it for pages you trust.
- No sound card, no graphics card, no Wi-Fi: this is a system for virtual machines and for remote use today.
- Nobody has tested it with a screen reader, a large font or only a keyboard.
