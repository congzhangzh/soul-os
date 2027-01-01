/* epoll, timerfd, signalfd and eventfd for the GNU Hurd, in the program itself.
 *
 * Each descriptor is a datagram socket connected to itself: what is written to it makes it readable, for every program
 * and through every copy (dup, fork's child, another process), as the kernel's own objects are on Linux.
 *   eventfd   nothing more is needed.
 *   timerfd   one thread for all timers writes the count when one runs out.
 *   signalfd  one thread for each signal number in use waits for it and writes to every signalfd that wants it. On Linux
 *             two signalfds share one signal; here each gets its own notice.
 *   epoll     epoll_wait() is a poll() over the set. Is the epoll itself watched (in another epoll, or after
 *             epoll_show_outside()), a thread of its own polls the set and keeps the descriptor readable.
 * close() is ours too, so that a closed descriptor leaves its sets, as on Linux: under its own name for programs that are linked
 * with us directly, and as epoll_shim_close for all code that includes our headers (the linker gives a program that only uses a
 * library which uses us the C library's close). */
#define _GNU_SOURCE
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include "sys/epoll.h"
#include "sys/eventfd.h"
#include "sys/signalfd.h"
#include "sys/timerfd.h"

extern int __close(int);
#define MAXFD 65536
enum kind { EPOLL, TIMER, SIGNAL };
struct watch { int fd; bool off; uint64_t id; struct epoll_event e; };	/* fd -1: a free place */
struct obj {
	enum kind kind;
	int fd, own;		/* the caller's number, and our copy, good even if the caller closed theirs */
	dev_t dev; ino_t ino;	/* who it is, to know a copy again */
	struct obj *next;
	int refs;		/* calls that are in it now; the last one frees it after close() */
	bool dead;
	struct watch *w; int n, space, first; uint64_t ids;			/* epoll */
	int kick, waiting, stale; uint64_t gen; bool outside, shown; pthread_cond_t go; pthread_t thread;
	int clock, by; bool armed; struct timespec due, every; uint64_t missed;	/* timer; by: the clock that `due` is on */
	sigset_t mask;								/* signal */
};
static pthread_mutex_t L = PTHREAD_MUTEX_INITIALIZER;
static struct obj *objs;
static unsigned char used[MAXFD];	/* may this number be an object or in a set? Read without the lock by close() */

/* ---- the descriptor ---- */
static int self_socket(int flags) {
	struct sockaddr_un a = { .sun_family = AF_UNIX };
	const char *run = getenv("XDG_RUNTIME_DIR");
	char dir[90];
	int s = -1, e;
	for (int i = 0; i < 2; i++) {		/* a folder only we can enter, so nobody else gets at the name */
		if (i == 0 && (!run || run[0] != '/' || strlen(run) > 60)) continue;
		snprintf(dir, sizeof dir, "%s/.evfd-XXXXXX", i ? "/tmp" : run);
		if (!mkdtemp(dir)) continue;
		snprintf(a.sun_path, sizeof a.sun_path, "%s/s", dir);
		s = socket(AF_UNIX, SOCK_DGRAM | (flags & O_CLOEXEC ? SOCK_CLOEXEC : 0), 0);
		if (s >= 0 && (bind(s, (struct sockaddr *)&a, sizeof a) < 0 || connect(s, (struct sockaddr *)&a, sizeof a) < 0)) {
			e = errno; __close(s); s = -1; errno = e;
		}
		e = errno; unlink(a.sun_path); rmdir(dir); errno = e;
		if (s >= 0) break;
	}
	if (s >= MAXFD) { __close(s); errno = EMFILE; return -1; }
	if (s >= 0 && flags & O_NONBLOCK) fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
	return s;
}
static void drain(int fd) { char b[256]; while (recv(fd, b, sizeof b, MSG_DONTWAIT) > 0) {} }
static void nudge(int fd) { send(fd, "", 1, MSG_DONTWAIT); }

/* ---- the objects; L is held in all of these ---- */
static void start(void);
static struct obj *find(int fd, enum kind kind) {
	if (fd < 0) return NULL;
	for (struct obj *o = objs; o; o = o->next) if (o->fd == fd && o->kind == kind) return o;
	struct stat st;
	if (!objs || fstat(fd, &st) < 0 || !S_ISSOCK(st.st_mode)) return NULL;
	for (struct obj *o = objs; o; o = o->next) if (o->kind == kind && o->ino == st.st_ino && o->dev == st.st_dev) return o;
	return NULL;
}
static struct obj *new(enum kind kind, int flags) {
	struct obj *o = calloc(1, sizeof *o);
	struct stat st;
	if (!o) return NULL;
	o->kind = kind; o->kick = -1; o->refs = 1;
	if ((o->fd = self_socket(flags)) < 0) { free(o); return NULL; }
	if ((o->own = fcntl(o->fd, F_DUPFD_CLOEXEC, 0)) < 0 || fstat(o->fd, &st) < 0) {
		int e = errno; __close(o->fd); if (o->own >= 0) __close(o->own); free(o); errno = e; return NULL;
	}
	o->dev = st.st_dev; o->ino = st.st_ino;
	start();
	used[o->fd] = 1; o->next = objs; objs = o;
	return o;
}
static void drop(struct obj *o) {
	if (--o->refs) return;
	__close(o->own); if (o->kick >= 0) __close(o->kick);
	if (o->kind == EPOLL) pthread_cond_destroy(&o->go);
	free(o->w); free(o);
}
/* The set changed: everybody who waits with the old one must look again. The kick stays readable until the last of them has
 * left its poll(); one that comes meanwhile goes round once more. (One kick for each waiter would not do: the first could
 * take two, and the second would sleep on.) */
static void epoll_changed(struct obj *o) {
	o->gen++;
	if (o->waiting && !o->stale) nudge(o->kick);
	o->stale = o->waiting;
}
static void left_poll(struct obj *o, uint64_t gen) { o->waiting--; if (gen != o->gen && --o->stale == 0) drain(o->kick); }

/* ---- timers ---- */
static pthread_cond_t clock_go;
static bool clock_runs;
#define BILLION 1000000000LL
static long long ns(struct timespec t) { return t.tv_sec * BILLION + t.tv_nsec; }
static struct timespec ts(long long n) { return (struct timespec){ n / BILLION, n % BILLION }; }
static long long now(int clock) { struct timespec t; clock_gettime(clock, &t); return ns(t); }
static long long run_out(void) {		/* L is held: tells the timers that are due; gives the time to the next one, or -1 */
	long long least = -1;
	for (struct obj *o = objs; o; o = o->next) {
		if (o->kind != TIMER || !o->armed) continue;
		long long left = ns(o->due) - now(o->by);
		if (left <= 0) {
			uint64_t count = 1;
			long long every = ns(o->every);
			if (every) { count += (uint64_t)(-left / every); o->due = ts(ns(o->due) + (long long)count * every); left = ns(o->due) - now(o->by); }
			else o->armed = false;
			/* Is the last one not read yet, it stays: to take it back and write the sum would leave a moment in
			 * which a reader finds nothing. What was missed comes with the next one. */
			struct pollfd p = { o->own, POLLIN, 0 };
			o->missed += count;
			if (poll(&p, 1, 0) != 1 && send(o->own, &o->missed, sizeof o->missed, MSG_DONTWAIT) > 0) o->missed = 0;
			if (!every) continue;
		}
		if (left < 0) left = 0;
		if (o->by == CLOCK_REALTIME && left > BILLION) left = BILLION;	/* somebody may set that clock: look again each second */
		if (least < 0 || left < least) least = left;
	}
	return least;
}
static void *clock_thread(void *unused) {
	(void)unused;
	pthread_mutex_lock(&L);
	for (;;) {
		long long least = run_out();
		if (least < 0) pthread_cond_wait(&clock_go, &L);
		else { struct timespec t = ts(now(CLOCK_MONOTONIC) + least); pthread_cond_timedwait(&clock_go, &L, &t); }
	}
	return NULL;
}
static int thread(pthread_t *t, void *(*f)(void *), void *data) {	/* with every signal blocked: they belong to the program */
	sigset_t all, before;
	pthread_attr_t a;
	pthread_attr_init(&a); pthread_attr_setstacksize(&a, 256 * 1024);
	sigfillset(&all); pthread_sigmask(SIG_SETMASK, &all, &before);
	int bad = pthread_create(t, &a, f, data);
	pthread_sigmask(SIG_SETMASK, &before, NULL); pthread_attr_destroy(&a);
	return bad;
}
int timerfd_create(int clock, int flags) {
	if (flags & ~(O_CLOEXEC | O_NONBLOCK)) { errno = EINVAL; return -1; }
	struct timespec t;
	if (clock_gettime(clock, &t) < 0) return -1;
	pthread_mutex_lock(&L);
	struct obj *o = new(TIMER, flags);
	int fd = -1;
	if (o) { o->clock = clock; fd = o->fd; }
	pthread_mutex_unlock(&L);
	return fd;
}
static void timer_read(struct obj *o, struct itimerspec *v) {
	long long left = o->armed ? ns(o->due) - now(o->by) : 0;
	v->it_interval = o->every; v->it_value = ts(o->armed && left < 1 ? 1 : left);
}
int timerfd_settime(int fd, int flags, const struct itimerspec *v, struct itimerspec *old) {
	if (flags & ~TFD_TIMER_ABSTIME || v->it_value.tv_nsec < 0 || v->it_value.tv_nsec >= BILLION || v->it_value.tv_sec < 0
	    || v->it_interval.tv_nsec < 0 || v->it_interval.tv_nsec >= BILLION || v->it_interval.tv_sec < 0) { errno = EINVAL; return -1; }
	pthread_mutex_lock(&L);
	struct obj *o = find(fd, TIMER);
	int bad = 0;
	if (!o) bad = fcntl(fd, F_GETFD) < 0 ? EBADF : EINVAL;
	else {
		if (old) timer_read(o, old);
		drain(o->own); o->missed = 0;	/* set again: what ran out before counts no more */
		o->armed = ns(v->it_value) != 0; o->every = v->it_interval;
		/* "in 30 seconds" does not follow a clock that is set, "at 12:00" does */
		o->by = o->clock == CLOCK_REALTIME && !(flags & TFD_TIMER_ABSTIME) ? CLOCK_MONOTONIC : o->clock;
		o->due = flags & TFD_TIMER_ABSTIME ? v->it_value : ts(now(o->by) + ns(v->it_value));
		pthread_t t;
		if (o->armed && !clock_runs) { bad = thread(&t, clock_thread, NULL); if (!bad) { clock_runs = true; pthread_detach(t); } }
		else if (o->armed) pthread_cond_signal(&clock_go);
	}
	pthread_mutex_unlock(&L);
	if (bad) { errno = bad; return -1; }
	return 0;
}
int timerfd_gettime(int fd, struct itimerspec *v) {
	pthread_mutex_lock(&L);
	struct obj *o = find(fd, TIMER);
	if (o) timer_read(o, v);
	pthread_mutex_unlock(&L);
	if (!o) { errno = EINVAL; return -1; }
	return 0;
}

/* ---- events ---- */
int eventfd(unsigned int start_value, int flags) {
	if (flags & ~(O_CLOEXEC | O_NONBLOCK)) { errno = EINVAL; return -1; }
	int fd = self_socket(flags);
	if (fd >= 0 && start_value) eventfd_write(fd, start_value);
	return fd;
}
int eventfd_read(int fd, eventfd_t *v) { return read(fd, v, sizeof *v) == sizeof *v ? 0 : -1; }
int eventfd_write(int fd, eventfd_t v) { return write(fd, &v, sizeof v) == sizeof v ? 0 : -1; }

/* ---- signals ---- */
struct waiter { int want; bool stop; pthread_t thread; };
static struct { struct waiter *by; int users; } sig[NSIG];
static int watched_signals;
static void *signal_thread(void *data) {
	struct waiter *me = data;
	int got;
	bool stop = false;
	sigset_t m;
	sigemptyset(&m); sigaddset(&m, me->want);
	while (!stop) {
		if (sigwait(&m, &got)) continue;
		struct signalfd_siginfo info = { .ssi_signo = (uint32_t)got };
		pthread_mutex_lock(&L);
		stop = me->stop;
		for (struct obj *o = objs; o && !stop; o = o->next)
			if (o->kind == SIGNAL && sigismember(&o->mask, got) == 1) send(o->own, &info, sizeof info, MSG_DONTWAIT);
		pthread_mutex_unlock(&L);
	}
	return NULL;
}
struct ended { int n; struct waiter *w[NSIG]; bool outside; pthread_t thread; };
/* Without L, the thread may want it. Until it has ended it could still take a signal. It ends by its own signal, sent to it alone.
 * Known limit on the Hurd: in some runs a signal that was taken stays pending too, and comes once more when the program closes
 * the signalfd and unblocks it. Seen only while the timer thread runs; the reason is not known. */
static void wait_for(struct ended *e) { for (int i = 0; i < e->n; i++) { pthread_kill(e->w[i]->thread, e->w[i]->want); pthread_join(e->w[i]->thread, NULL); free(e->w[i]); } if (e->outside) pthread_join(e->thread, NULL); }
static void want_signals(struct obj *o, const sigset_t *mask, struct ended *end) {		/* L is held */
	for (int n = 1; n < NSIG; n++) {
		bool had = sigismember(&o->mask, n) == 1, wants = mask && sigismember(mask, n) == 1 && n != SIGKILL && n != SIGSTOP;
		if (wants && !had && sig[n].users++ == 0) {
			struct waiter *w = calloc(1, sizeof *w);
			if (w) w->want = n;
			if (!w || thread(&w->thread, signal_thread, w)) { free(w); sig[n].users = 0; wants = false; }
			else sig[n].by = w;
		}
		if (had && !wants && --sig[n].users == 0) { sig[n].by->stop = true; end->w[end->n++] = sig[n].by; }
		watched_signals += wants - had;
		if (wants) sigaddset(&o->mask, n); else sigdelset(&o->mask, n);
	}
}
int signalfd(int fd, const sigset_t *mask, int flags) {
	if (flags & ~(O_CLOEXEC | O_NONBLOCK)) { errno = EINVAL; return -1; }
	struct ended end = { 0 };
	pthread_mutex_lock(&L);
	struct obj *o = fd == -1 ? new(SIGNAL, flags) : find(fd, SIGNAL);
	if (o) {
		if (fd == -1) sigemptyset(&o->mask);
		want_signals(o, mask, &end); fd = o->fd;
	} else { if (fd != -1) errno = EINVAL; fd = -1; }
	pthread_mutex_unlock(&L);
	wait_for(&end);
	return fd;
}

/* ---- epoll ---- */
static int poll_bits(uint32_t e) { return (e & (EPOLLIN | EPOLLRDNORM) ? POLLIN : 0) | (e & (EPOLLOUT | EPOLLWRNORM) ? POLLOUT : 0) | (e & EPOLLPRI ? POLLPRI : 0); }
static uint32_t epoll_bits(int r, uint32_t want) {
	uint32_t e = (r & POLLIN ? EPOLLIN | EPOLLRDNORM : 0) | (r & POLLOUT ? EPOLLOUT | EPOLLWRNORM : 0) | (r & POLLPRI ? EPOLLPRI : 0);
	return (e & want) | (r & POLLERR ? EPOLLERR : 0) | (r & POLLHUP ? EPOLLHUP : 0);
}
int epoll_create1(int flags) {
	if (flags & ~O_CLOEXEC) { errno = EINVAL; return -1; }
	pthread_mutex_lock(&L);
	struct obj *o = new(EPOLL, flags);
	int fd = -1;
	if (o) {
		pthread_cond_init(&o->go, NULL);
		if ((o->kick = self_socket(O_CLOEXEC | O_NONBLOCK)) >= 0) fd = o->fd;
		else { int e = errno; objs = o->next; used[o->fd] = 0; __close(o->fd); drop(o); errno = e; }
	}
	pthread_mutex_unlock(&L);
	return fd;
}
int epoll_create(int size) { if (size <= 0) { errno = EINVAL; return -1; } return epoll_create1(0); }

struct snap { struct pollfd *p; uint64_t *id, gen; int n; };		/* the set as it was when the poll began; place 0 is the kick */
static bool snap(struct obj *o, struct snap *s) {
	s->p = malloc((size_t)(o->n + 1) * (sizeof *s->p + sizeof *s->id));
	if (!s->p) return false;
	s->id = (uint64_t *)s->p; s->p = (struct pollfd *)(s->id + o->n + 1); s->n = o->n; s->gen = o->gen;
	s->p[0] = (struct pollfd){ o->kick, POLLIN, 0 };
	for (int i = 0; i < o->n; i++) {
		struct watch *w = &o->w[i];
		s->p[i + 1] = (struct pollfd){ w->off ? -1 : w->fd, (short)poll_bits(w->e.events), 0 }; s->id[i + 1] = w->id;
	}
	return true;
}
static void unsnap(struct snap *s) { free(s->id); }
static struct watch *hit(struct obj *o, struct snap *s, int i) {	/* place i answered, and is still the one we asked for? */
	if (!s->p[i + 1].revents || i >= o->n) return NULL;
	struct watch *w = &o->w[i];
	if (w->fd < 0 || w->id != s->id[i + 1]) return NULL;
	if (s->p[i + 1].revents & POLLNVAL) { w->fd = -1; return NULL; }	/* closed behind our back: gone, as on Linux */
	return epoll_bits(s->p[i + 1].revents, w->e.events) ? w : NULL;
}
static void *outside_thread(void *data) {
	struct obj *o = data;
	pthread_mutex_lock(&L);
	while (!o->dead) {
		struct snap s;
		if (o->shown) { pthread_cond_wait(&o->go, &L); continue; }	/* until epoll_wait() has looked at it */
		if (!snap(o, &s)) break;
		o->waiting++;
		pthread_mutex_unlock(&L);
		poll(s.p, (nfds_t)s.n + 1, -1);
		pthread_mutex_lock(&L);
		left_poll(o, s.gen);
		for (int i = 0; i < s.n && !o->shown && !o->dead; i++) if (hit(o, &s, i)) { o->shown = true; nudge(o->own); }
		unsnap(&s);
	}
	drop(o);
	pthread_mutex_unlock(&L);
	return NULL;
}
static int show_outside(struct obj *o) {
	if (o->outside) return 0;
	o->refs++;
	int bad = thread(&o->thread, outside_thread, o);
	if (bad) { o->refs--; return bad; }
	o->outside = true;
	return 0;
}
int epoll_show_outside(int ep) {
	pthread_mutex_lock(&L);
	struct obj *o = find(ep, EPOLL);
	int bad = o ? show_outside(o) : EINVAL;
	pthread_mutex_unlock(&L);
	if (bad) { errno = bad; return -1; }
	return 0;
}
int epoll_ctl(int ep, int op, int fd, struct epoll_event *e) {
	if (fd < 0 || fd >= MAXFD || fcntl(fd, F_GETFD) < 0) { errno = EBADF; return -1; }
	if (op != EPOLL_CTL_DEL && !e) { errno = EFAULT; return -1; }
	if (op != EPOLL_CTL_DEL && e->events & 1u << 31) { errno = EINVAL; return -1; }		/* EPOLLET */
	pthread_mutex_lock(&L);
	struct obj *o = find(ep, EPOLL), *in;
	struct watch *w = NULL, *empty = NULL;
	int bad = o ? 0 : EINVAL;
	for (int i = 0; o && i < o->n; i++) { if (o->w[i].fd == fd) w = &o->w[i]; else if (o->w[i].fd < 0) empty = &o->w[i]; }
	if (bad) {}
	else if (op == EPOLL_CTL_ADD) {
		if (w) bad = EEXIST;
		else if ((in = find(fd, EPOLL)) == o && in) bad = EINVAL;
		else if (in && (bad = show_outside(in))) {}
		else {
			if (!empty && o->n == o->space) {
				int more = o->space ? o->space * 2 : 16;
				struct watch *p = realloc(o->w, (size_t)more * sizeof *p);
				if (p) { o->w = p; o->space = more; }
			}
			if (!empty && o->n < o->space) empty = &o->w[o->n++];
			if (empty) { *empty = (struct watch){ fd, false, ++o->ids, *e }; used[fd] = 1; }
			else bad = ENOMEM;
		}
	} else if (!w) bad = ENOENT;
	else if (op == EPOLL_CTL_MOD) { w->e = *e; w->off = false; w->id = ++o->ids; }
	else if (op == EPOLL_CTL_DEL) w->fd = -1;
	else bad = EINVAL;
	if (!bad) epoll_changed(o);
	pthread_mutex_unlock(&L);
	if (bad) { errno = bad; return -1; }
	return 0;
}
int epoll_pwait(int ep, struct epoll_event *out, int max, int timeout, const sigset_t *mask) {
	if (max <= 0) { errno = EINVAL; return -1; }
	pthread_mutex_lock(&L);
	struct obj *o = find(ep, EPOLL);
	if (!o) { pthread_mutex_unlock(&L); errno = fcntl(ep, F_GETFD) < 0 ? EBADF : EINVAL; return -1; }
	o->refs++;
	long long end = timeout > 0 ? now(CLOCK_MONOTONIC) + timeout * 1000000LL : 0;
	int found = 0, bad = 0;
	for (;;) {
		struct snap s;
		if (clock_runs) run_out();		/* the Hurd wakes the clock's thread only each 10 ms; we are here now */
		if (o->shown) drain(o->own);		/* `shown` stays true, so the thread rests until we have looked */
		if (!snap(o, &s)) { bad = ENOMEM; break; }
		o->waiting++;
		pthread_mutex_unlock(&L);
		long long left = timeout > 0 ? end - now(CLOCK_MONOTONIC) : 0;
		struct timespec t = ts(left > 0 ? left : 0);
		int r = ppoll(s.p, (nfds_t)s.n + 1, timeout < 0 ? NULL : &t, mask), e = errno;
		pthread_mutex_lock(&L);
		left_poll(o, s.gen);
		if (r < 0) bad = e;
		else {
			if (r > 0 && watched_signals) poll(s.p, (nfds_t)s.n + 1, 0);	/* one signal goes to several signalfds: see them all */
			for (int k = 0, from = o->first; k < s.n && found < max; k++) {		/* who was last is not always last */
				int i = (from + k) % s.n;
				struct watch *w = hit(o, &s, i);
				if (!w) continue;
				out[found++] = (struct epoll_event){ epoll_bits(s.p[i + 1].revents, w->e.events), w->e.data };
				if (w->e.events & EPOLLONESHOT) w->off = true;
				o->first = i + 1;
			}
		}
		unsnap(&s);
		if (bad || found || o->dead || timeout == 0 || (timeout > 0 && now(CLOCK_MONOTONIC) >= end)) break;
	}
	if (o->shown) { drain(o->own); o->shown = false; pthread_cond_signal(&o->go); }
	drop(o);
	pthread_mutex_unlock(&L);
	if (bad) { errno = bad; return -1; }
	return found;
}
int epoll_wait(int ep, struct epoll_event *out, int max, int timeout) { return epoll_pwait(ep, out, max, timeout, NULL); }

/* ---- closing, and fork ---- */
/* here `close` is epoll_shim_close, by the headers */
int close(int fd) {
	if (fd < 0 || fd >= MAXFD || !used[fd]) return __close(fd);
	struct ended end = { 0 };
	pthread_mutex_lock(&L);
	used[fd] = 0;
	for (struct obj *o = objs; o; o = o->next)
		for (int i = 0; i < o->n; i++) if (o->w[i].fd == fd) { o->w[i].fd = -1; epoll_changed(o); }
	for (struct obj **p = &objs; *p; p = &(*p)->next) {
		struct obj *o = *p;
		if (o->fd != fd) continue;
		*p = o->next; o->dead = true;
		if (o->kind == SIGNAL) want_signals(o, NULL, &end);
		if (o->kind == EPOLL) { epoll_changed(o); pthread_cond_signal(&o->go); end.outside = o->outside; end.thread = o->thread; }
		drop(o);
		break;
	}
	int r = __close(fd), e = errno;
	pthread_mutex_unlock(&L);
	wait_for(&end);
	errno = e;
	return r;
}
int plain_close(int fd) __asm__("close");
int plain_close(int fd) { return close(fd); }
static void before_fork(void) { pthread_mutex_lock(&L); }
static void in_parent(void) { pthread_mutex_unlock(&L); }
static void in_child(void) {		/* the threads stayed with the parent: the child's copies are plain sockets */
	pthread_mutex_init(&L, NULL);
	for (struct obj *o = objs; o; o = o->next) { __close(o->own); if (o->kick >= 0) __close(o->kick); }
	objs = NULL; clock_runs = false; memset(sig, 0, sizeof sig); watched_signals = 0; memset(used, 0, sizeof used);
}
static void start(void) {
	static bool done;
	if (done) return;
	done = true;
	pthread_condattr_t a;
	pthread_condattr_init(&a); pthread_condattr_setclock(&a, CLOCK_MONOTONIC); pthread_cond_init(&clock_go, &a);
	pthread_atfork(before_fork, in_parent, in_child);
}
