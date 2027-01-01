# The Hurd parts

- `eventfds/`: epoll, timerfd, signalfd and eventfd for the GNU Hurd, as a library in the program itself. It carries the name of the BSDs' library
  (epoll-shim), so Wayland finds it the way it does there. `make check` runs its test, `make control` the same test on Linux's own calls.
- `patches/wayland-1.26.0-hurd.patch`: one word in the build file, the peer's credentials, the loop's descriptor for foreign loops, and a counter in the tests.

Shown on Debian GNU/Hurd amd64 (2027-01-01): all 148 cases of Wayland 1.26.0's tests end as on Linux, three times in a row.

Limits: no edge-triggered epoll (EPOLLET is not defined, so a program fails to build instead of hanging), signalfd gives the signal's number only, timers are as
fine as the Hurd's clock (10 ms), and the Hurd cannot say who is at the other end of a socket: the folder of the socket, open to its owner only, stands for that.
