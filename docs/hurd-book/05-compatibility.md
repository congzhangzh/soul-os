# 5. Living with everybody else's software

State: half. The idea has been proved in one library. `uv` does not build yet; the list of what stops it is below.

## One evening with a shell

Somebody logs in and types what they would type anywhere:

```
# curl -LsSf https://astral.sh/uv/install.sh | sh
ERROR: unrecognized OS type: GNU
# python
-bash: python: command not found
```

The second was one missing package. The first is the real subject. The installer asks `uname` for the system's name, knows a handful, and "GNU" is not among them. uv's list of supported platforms does not have the Hurd [30]. Rust, the language it
is written in, does: as a target of the third tier, with the standard library and its own tools [31].

So the answer "no" comes from the top, while the bottom would say "probably". That is the usual picture.

## Two roads

**A patch in every program.** Each is small; chapter 3 is full of them. But each must be written, tested, offered, explained and repeated at the next version. There are tens of thousands of programs, and the people who work on the Hurd are few.
One person cannot fight for all of them.

**One layer below them all.** FreeBSD went far down this road: it runs unmodified Linux programs by answering Linux's system calls itself [32]. The BSDs' epoll-shim goes a shorter way: it offers Linux's calls as a *library*, and programs
are compiled against it [11].

The second road, in its shorter form, is the one that fits today:

| | Linux's calls in the kernel (FreeBSD's way) | Linux's calls as a library (our way) |
|---|---|---|
| Programs | unmodified, already compiled | compiled for the Hurd |
| Work | hundreds of calls, `/proc`, `/sys`, threads, signals | the dozen calls that new programs really use |
| Helps the Hurd itself | little: programs stay Linux programs | much: each call may move into the C library later |
| First result | late | already there: four calls carry Wayland, wlroots, PipeWire and the desktop |

The proof for the library is the first line of the table in chapter 3: 467 lines at the bottom, and a whole desktop needed 62.

**Where it should end:** not in our library. In the GNU C library and in the Hurd, so that a program finds `epoll_create1` and `memfd_create` where it looks for them, and nobody has to know our names. Our library is the place where
the behaviour is tried out first.

## What stops uv, as an example

uv is a good test: 648 foreign libraries, all in one build. Most of them already know the Hurd, because somebody was there before. After about 400 of them had been compiled, two had stopped:

| Where | What | Whose work |
|---|---|---|
| `cap-primitives` | the Hurd's file times have another name in Rust's `libc` than on all other systems | one repair in that library's list, or in Rust's `libc`, which would serve everybody |
| `aws-lc-sys` | a cryptography library; its build program stops on an unknown system. The reason is not read yet | open |

After these comes uv itself, which must learn the system's name.

Both lines show the same thing: the fault is never "the Hurd cannot". It is a list on which the Hurd is missing.

## A check list for your own program

What stopped us, in the order of how often:

1. A list of systems without "GNU/Hurd" in it.
2. `PATH_MAX`, which the Hurd does not define: there is no limit.
3. Error numbers that are assumed to be small (section 3.6).
4. "No limit" answered as -1 and taken for a number (section 3.7).
5. `/proc` read for something that POSIX can tell as well.
6. A parent process that must be 0 at the top.
7. epoll, timerfd, signalfd, eventfd: use the library.
