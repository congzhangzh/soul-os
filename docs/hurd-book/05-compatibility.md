# 5. Living with everybody else's software

State: half. The idea has been proved in one library, and `uv` runs. Missing: the other tools of a developer's first evening, and the way into the C library.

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

The proof for the library is the first line of the table in chapter 3: 467 lines at the bottom, and a whole desktop needed 71.

**Where it should end:** not in our library. In the GNU C library and in the Hurd, so that a program finds `epoll_create1` and `memfd_create` where it looks for them, and nobody has to know our names. Our library is the place where
the behaviour is tried out first.

## What stopped uv, as an example

uv is a good test: about 650 foreign libraries, all in one build. Most of them already know the Hurd, because somebody was there before. Three did not, and then uv itself:

| Where | What | The repair |
|---|---|---|
| `cap-primitives` | the Hurd's file times have another name in Rust's `libc` than on other systems; two flags for opening files do not exist | a few lines. In Rust's `libc` they would serve every program |
| `aws-lc-sys` | cryptography. The C library hides newer calls until one asks for them with a word; the build asks on Linux only. Its own source of random numbers took the unknown system for a Mac | one condition; the system's random numbers instead |
| `jemalloc` | a memory allocator whose setup refuses the name `hurd-gnu` | left out, as uv does on FreeBSD and OpenBSD |
| uv | its list of systems | one more system, next to Haiku: nine files, one of them Python |

The repairs are in [`hurd/patches`](../../hurd/patches), the recipe in [`hurd/uv`](../../hurd/uv).

**Seen on the Hurd afterwards:**

```
$ uv --version
uv 0.14.0 (x86_64-unknown-hurd-gnu)
$ uv venv
Using CPython 3.14.11 interpreter at: /usr/bin/python
$ uv pip install --no-binary :all: markupsafe
      Built markupsafe==3.0.4
$ uvx cowsay -t "uv on the Hurd"
```

An environment is there in less than a second. A web client was installed by `uv add` in 7 seconds and fetched a page. The package with compiled parts was compiled, because nobody offers it ready for the Hurd.

**As a file.** The release has uv ready to unpack, built a second time from the recipe alone. What is shown above ran with the first build; with the second one the version, a new environment and one package were tried. Both were built with few jobs at once: with six, on the kernel for several processors, the machine stood still (section 3.10).

**Stops at.** uv's installer script still says "unrecognized OS type: GNU", since uv's authors do not build for the Hurd. Ready Pythons for it do not exist either; uv uses Debian's. uv's own tests have not been run.

All four lines of the table show the same thing: the fault was never "the Hurd cannot". It was a list on which the Hurd is missing.

## A check list for your own program

What stopped us, in the order of how often:

1. A list of systems without "GNU/Hurd" in it.
2. `PATH_MAX`, which the Hurd does not define: there is no limit.
3. Error numbers that are assumed to be small (section 3.6).
4. "No limit" answered as -1 and taken for a number (section 3.7).
5. `/proc` read for something that POSIX can tell as well.
6. A parent process that must be 0 at the top.
7. epoll, timerfd, signalfd, eventfd: use the library.
