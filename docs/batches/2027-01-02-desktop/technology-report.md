# Technology report: the desktop by one script

*Second batch of 2 January 2027: release v20270102.4. The same batch [from the user's side](story.md). More depth and the sources: [the book](../../hurd-book/README.md), chapters 3 and 4.*

## Summary

| Problem | Cause | Change | Before → after | Sure? |
|---|---|---|---|---|
| the desktop ran only on our own machine | eight parts built by hand, over a day, in an order that nobody had written down | one list of sources, one build script, one archive of 8 MB | a day → two minutes on a finished disk | made on a fresh disk; GitHub repeats it |
| "it starts" is not "one can see it" | a login says nothing about a screen | the test asks for the desktop's two halves and keeps a picture of the screen | no test → a test with a picture | the picture was looked at, too |
| files without clear rights | no licence in the repository, and one library without a licence file | Apache 2.0, patches under their projects' licences; each part's licence text in the archive | open → stated | the build stops when a text is missing |

## 1. From a day's work to a list

`hurd/desktop/sources.list.txt` has one line for each part that Debian does not have in the form we need: the file, its checksum, where it comes from, our patch, its licence. Wayland, libdrm, wlroots, foot, grim, GTK 4, gtk4-layer-shell, Soul Desktop. Four of them carry a patch of ours. `build.sh` reads the list in a fresh Hurd, builds in
order, and packs what it made.

What the programs need from Debian is not written by hand. The script asks each finished program which libraries it loads, and Debian which package they belong to. A list written by hand is right on the day it is written.

`hurd/start/desktop.sh` copies the disk of way 1, starts the copy, unpacks the archive, installs the packages of the same frozen day as the system itself, and lets the desktop start with the machine. The first disk is not touched.

## 2. Which server owns the screen

On Linux a compositor asks the kernel for the graphics card. Here the console server has the screen, the keyboard and the mouse, and our part in wlroots borrows them from it. Only root may ask. That is the whole reason why this desktop runs as root, and the first thing to change.

Everything is drawn by the processor, in the 1280 by 800 that the virtual machine offers.

## 3. Three traps

- **A fresh disk has no `xz`.** The archive is packed with it. Our older machine had the program, so the fault stayed hidden until the script met a disk of its own making. It is unpacked on Linux now.
- **The licence that is no file.** libdrm has none; its words stand at the top of five source files. The first archive went without them and was never published. Now the build collects them, and it stops if any part has no licence text.
- **A test client that could not point.** Our small VNC program clicked, and nothing happened. The fault was ours: without one word in its greeting, QEMU does not send positions. A person's viewer sends it. The product was right and the test was wrong: a repair at the product would have broken something that worked.

## 4. How we know

On a fresh disk: login after 16 seconds, 295 packages, no package half installed, 1000 pauses of 1 ms in 2 to 3 seconds, both halves of the desktop running, and a picture of 65 KB that shows them. By hand, over VNC: a click opened the terminal, and the commands typed into it ran. The archive was searched for names and paths of the machine that made it: none.

## 5. Corrected from the first batch

We wrote that a journal stops new systems only together with our faster clock. That was wrong: it does so with Debian's kernel too, only less often (10 of 57 first starts, against 46 of 65). The disks have no journal, so nobody was hurt by it, and [the first report](../2027-01-02/technology-report.md) says how we came to believe it.

## 6. Open

| What | What we know |
|---|---|
| an ordinary user instead of root | works over the remote connection already; on the machine's own screen the console has to lend its devices to a user |
| sound, browser, login from another computer | each works on our own machine; being put into the archive |
| Preferences does nothing | the desktop calls `xdg-open`, which is not on the disk |
| a hard stop | may need a person at the next start, until the journal is repaired |
