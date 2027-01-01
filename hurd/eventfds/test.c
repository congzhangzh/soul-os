/* The same questions to Linux's own calls (the control) and to eventfds.c. Each line: ok or NOT OK. */
#define _GNU_SOURCE
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/signalfd.h>
#include <sys/timerfd.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifndef OURS
static int epoll_show_outside(int ep) { (void)ep; return 0; }
#endif
static int bad, count;
#define OK(x) do { int r_ = !!(x); count++; if (!r_) bad++; printf("%s  %s:%d  %s\n", r_ ? "ok    " : "NOT OK", __func__, __LINE__, #x); } while (0)
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int readable(int fd, int wait) { struct pollfd p = { fd, POLLIN, 0 }; return poll(&p, 1, wait) == 1 && p.revents & POLLIN; }
static int add(int ep, int fd, uint32_t ev, int tag) { struct epoll_event e = { .events = ev, .data.fd = tag }; return epoll_ctl(ep, EPOLL_CTL_ADD, fd, &e); }
static int one(int ep, int wait) { struct epoll_event e; int n = epoll_wait(ep, &e, 1, wait); return n == 1 ? e.data.fd : -1; }
static void set(int fd, int first, int every) {
	struct itimerspec v = { { every / 1000, every % 1000 * 1000000 }, { first / 1000, first % 1000 * 1000000 } };
	timerfd_settime(fd, 0, &v, NULL);
}

static void events(void) {
	int f = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC), d = dup(f);
	uint64_t v = 5, got = 0;
	OK(!readable(d, 0)); OK(write(f, &v, 8) == 8); OK(readable(d, 0)); OK(read(d, &got, 8) == 8 && got == 5);
	OK(!readable(f, 0)); OK(read(f, &got, 8) == -1 && errno == EAGAIN);
	close(f); close(d);
	f = eventfd(3, 0); OK(read(f, &got, 8) == 8 && got == 3); close(f);
}

static void sets(void) {
	int ep = epoll_create1(EPOLL_CLOEXEC), a[2], b[2];
	char c;
	pipe(a); pipe(b);
	OK(add(ep, a[0], EPOLLIN, 1) == 0); OK(add(ep, a[0], EPOLLIN, 1) == -1 && errno == EEXIST); OK(add(ep, b[0], EPOLLIN, 2) == 0);
	OK(add(ep, 999, EPOLLIN, 1) == -1 && errno == EBADF); OK(one(ep, 0) == -1);
	double t = ms(); OK(one(ep, 50) == -1); t = ms() - t; OK(t >= 49 && t < 150);
	write(a[1], "x", 1); OK(one(ep, -1) == 1); OK(one(ep, 0) == 1);			/* still there: level, not edge */
	write(b[1], "x", 1); int x = one(ep, 0), y = one(ep, 0); OK(x != y && x > 0 && y > 0);	/* both get their turn */
	struct epoll_event e[4]; OK(epoll_wait(ep, e, 4, 0) == 2);
	read(a[0], &c, 1); read(b[0], &c, 1); OK(epoll_wait(ep, e, 4, 0) == 0);
	e[0] = (struct epoll_event){ .events = EPOLLIN | EPOLLONESHOT, .data.fd = 7 }; OK(epoll_ctl(ep, EPOLL_CTL_MOD, a[0], e) == 0);
	write(a[1], "x", 1); OK(one(ep, 0) == 7); OK(one(ep, 0) == -1);
	e[0].events = EPOLLIN; e[0].data.fd = 7; epoll_ctl(ep, EPOLL_CTL_MOD, a[0], e); OK(one(ep, 0) == 7);
	e[0].events = 0; epoll_ctl(ep, EPOLL_CTL_MOD, a[0], e); OK(one(ep, 0) == -1);
	OK(epoll_ctl(ep, EPOLL_CTL_DEL, a[0], NULL) == 0); OK(epoll_ctl(ep, EPOLL_CTL_DEL, a[0], NULL) == -1 && errno == ENOENT);
	int old = b[0]; close(b[0]); close(b[1]); pipe(b); OK(b[0] == old);		/* the same number, another pipe: must not be in the set */
	write(b[1], "x", 1); OK(one(ep, 0) == -1); OK(add(ep, b[0], EPOLLIN, 9) == 0); OK(one(ep, 0) == 9);
	close(b[1]); read(b[0], &c, 1);			/* the other end is gone: EPOLLHUP, or (the Hurd) EPOLLIN and a read of 0 */
	OK(epoll_wait(ep, e, 4, 0) == 1 && (e[0].events & EPOLLHUP || read(b[0], &c, 1) == 0));
	OK(add(ep, a[1], EPOLLOUT, 4) == 0); OK(epoll_wait(ep, e, 4, 0) == 2);
	close(a[0]); close(a[1]); close(b[0]); OK(epoll_wait(ep, e, 4, 0) == 0); close(ep);
}

static void timers(void) {
	int f = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC), d = dup(f), g = timerfd_create(CLOCK_MONOTONIC, 0);
	uint64_t n = 0;
	set(f, 40, 0); double t = ms(); OK(!readable(d, 10)); OK(readable(d, 1000)); t = ms() - t; OK(t >= 39 && t < 120);
	printf("        a 40 ms timer took %.2f ms\n", t);
	OK(read(f, &n, 8) == 8 && n == 1); OK(!readable(f, 60));
	set(f, 20, 0); usleep(50000); set(f, 0, 0); OK(!readable(f, 0));		/* disarmed: what ran out is forgotten */
	set(f, 2000, 0); set(g, 20, 0); t = ms(); OK(readable(g, 1000)); OK(ms() - t < 500);	/* a later one does not hold up an earlier one */
	struct itimerspec v; timerfd_gettime(f, &v); OK(v.it_value.tv_sec <= 2 && v.it_value.tv_sec >= 1);
	set(f, 20, 20); t = ms(); usleep(130000); printf("        slept %.1f ms\n", ms() - t); OK(read(f, &n, 8) == 8);
	uint64_t more = 0; OK(readable(f, 200)); OK(read(f, &more, 8) == 8 && n + more >= 6 && n + more <= 9); printf("        a 20 ms timer ran out %d + %d times\n", (int)n, (int)more);
	close(f); close(g); close(d);
}

static int handled;
static void handler(int s) { (void)s; handled++; }
static void signals(void) {
	sigset_t m;
	sigemptyset(&m); sigaddset(&m, SIGUSR1); signal(SIGUSR1, handler);
	int f = signalfd(-1, &m, SFD_NONBLOCK | SFD_CLOEXEC), g = signalfd(-1, &m, SFD_NONBLOCK);
	sigprocmask(SIG_BLOCK, &m, NULL);
	int ep = epoll_create1(0); add(ep, f, EPOLLIN, 1); add(ep, g, EPOLLIN, 2);
	struct epoll_event e[4]; struct signalfd_siginfo i;
	OK(epoll_wait(ep, e, 4, 0) == 0);
	for (int k = 0; k < 5; k++) {
		kill(getpid(), SIGUSR1); OK(epoll_wait(ep, e, 4, 1000) == 2);
		OK(read(f, &i, sizeof i) == sizeof i && i.ssi_signo == SIGUSR1); read(g, &i, sizeof i);
	}
	close(f); close(g); close(ep); sigset_t left; sigpending(&left); int wait_ = sigismember(&left, SIGUSR1); sigprocmask(SIG_UNBLOCK, &m, NULL); usleep(20000); int early = handled;
	kill(getpid(), SIGUSR1); usleep(50000); OK(handled - early == 1); if (early) printf("        handled %d, %d of them before the last kill, pending then %d\n", handled, early, wait_);			/* nobody takes it from the handler afterwards */
}

static int ep_, fd_;
static void *later(void *x) { usleep(50000); if (x) add(ep_, fd_, EPOLLIN, 3); else write(fd_, "12345678", 8); return NULL; }
static void outside(void) {
	int in = epoll_create1(0), out = epoll_create1(0), a[2], d = dup(in);
	char c[8];
	pthread_t t;
	pipe(a); OK(add(out, d, EPOLLIN, 5) == 0);					/* an epoll's copy in an epoll */
	OK(one(out, 30) == -1); add(in, a[0], EPOLLIN, 1); OK(one(out, 30) == -1);
	write(a[1], "x", 1); OK(one(out, 1000) == 5); OK(one(out, 0) == 5); OK(one(in, 0) == 1); OK(one(out, 1000) == 5);
	read(a[0], c, 1); one(in, 0); usleep(20000); one(in, 0); OK(one(out, 30) == -1);
	close(out); close(d); close(in); close(a[0]); close(a[1]);

	ep_ = epoll_create1(0); fd_ = eventfd(0, EFD_NONBLOCK); OK(epoll_show_outside(ep_) == 0);
	add(ep_, fd_, EPOLLIN, 3); OK(!readable(ep_, 20));
	pthread_create(&t, NULL, later, NULL); OK(readable(ep_, 2000)); pthread_join(t, NULL); OK(one(ep_, 0) == 3); read(fd_, c, 8);
	int late = 0, lost = 0;								/* no wake-up may get lost */
	for (int k = 0; k < 300; k++) { write(fd_, "12345678", 8); if (!readable(ep_, 1000)) lost++; while (one(ep_, 0) == 3) read(fd_, c, 8); }
	for (int k = 0; k < 20 && readable(ep_, 5); k++) { one(ep_, 0); late++; }
	OK(lost == 0); OK(late < 20 && !readable(ep_, 20)); printf("        left-over wake-ups at the end: %d\n", late);
	epoll_ctl(ep_, EPOLL_CTL_DEL, fd_, NULL); write(fd_, "12345678", 8); OK(!readable(ep_, 20));
	pthread_create(&t, NULL, later, (void *)1); OK(one(ep_, 2000) == 3); pthread_join(t, NULL);	/* added while another thread waits */
	pid_t p = fork();
	if (!p) { close(ep_); close(fd_); int f = eventfd(1, 0); _exit(readable(f, 0) ? 0 : 1); }
	int st; waitpid(p, &st, 0); OK(st == 0); OK(one(ep_, 0) == 3);
	close(ep_); close(fd_);
}

int main(void) {
	setvbuf(stdout, NULL, _IONBF, 0); alarm(50);
	events(); sets(); timers(); signals(); outside();
	double t = ms();
	int f = eventfd(0, EFD_NONBLOCK), ep = epoll_create1(0);
	uint64_t v = 1;
	add(ep, f, EPOLLIN, 1);
	for (int k = 0; k < 2000; k++) { write(f, &v, 8); one(ep, 0); read(f, &v, 8); }
	printf("        one write, wait, read: %.1f us\n", (ms() - t) / 2);
	printf("%d of %d ok\n", count - bad, count);
	return bad != 0;
}
