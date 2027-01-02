# The day the Hurd stopped making you wait

*Batch of 2 January 2027: releases v20270102.1, .2 and .3. What changes for you. The [technology report](technology-report.md) tells why.*

**You want to see the Hurd.** You have heard of it: GNU's own kernel, begun in 1990. Until now an evening went by with images, installers and boot menus before you saw a login, if you saw one.

Now you have a Linux computer with Podman or Docker, and you type two lines:

```
./1-debootstrap.sh
./run.sh debootstrap
```

The first one makes a disk. With a good connection you can get a coffee; on a slow one the download is most of the time. The second one starts it. Less than half a minute later you log in, in a system that is yours, made from
packages that you can list.

**You try something, and it answers.** Before, a program on the Hurd that asked for a pause of a thousandth of a second got twenty. You never saw that number, but you felt it: everything that waits a little, many times, waited twenty times
longer. Now it gets two. Making and deleting files, as each program does when it is unpacked or built, is sixteen times as quick.

**The machine ends without warning.** Perhaps the laptop's battery is empty. Before, the Hurd often stopped at the next start with a question about its disk, and waited for somebody who knew the answer. Now the disk keeps a
journal. In our test the virtual machine is cut off while it writes, and it comes back to the login by itself. We have not tried a real power cut. What a program had saved properly is there. The last seconds of a program that did *not* ask for its file to be saved can still be lost: the file may be there and hold
nothing but zeros.

**You want your tools.** `uv`, which fetches Python programs and packages, runs on the Hurd. A new environment is there in under a second, and a package can be installed into it.

**And the first release had a fault.** The new system could not refresh its list of packages, because a key was missing. We found it within half an hour, by using our own disk, and the second release repaired it. If you have the first one, make the disk again.

## What is still not good

- **No desktop yet in this batch.** You get a login. The desktop by one script is the next batch.
- **Not as quick as macOS everywhere.** Waiting is close now. Asking about a file still takes ten times as long.
- **One processor.** The kernel for several is not stable.
- **Keep nothing precious in it.** One of our older machines, without the journal, had its file system stand still twice during this work, each time when it was told to write everything to the disk (`sync`). The disk could be repaired, and the last files written were gone. We do not know the cause yet.
