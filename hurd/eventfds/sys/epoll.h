#pragma once
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
/* Who makes such a descriptor closes it through us, so that it leaves its sets and its thread ends. Not a macro: many structs have
 * a member called close. */
#pragma redefine_extname close epoll_shim_close
#ifdef __cplusplus
extern "C" {
#endif
int close(int fd);
#define EPOLL_CLOEXEC O_CLOEXEC
enum EPOLL_EVENTS { EPOLLIN = 0x001, EPOLLPRI = 0x002, EPOLLOUT = 0x004, EPOLLERR = 0x008, EPOLLHUP = 0x010,
	EPOLLRDNORM = 0x040, EPOLLWRNORM = 0x100, EPOLLRDHUP = 0x2000, EPOLLONESHOT = 1 << 30 };
#define EPOLLIN EPOLLIN
#define EPOLLPRI EPOLLPRI
#define EPOLLOUT EPOLLOUT
#define EPOLLERR EPOLLERR
#define EPOLLHUP EPOLLHUP
#define EPOLLRDNORM EPOLLRDNORM
#define EPOLLWRNORM EPOLLWRNORM
#define EPOLLRDHUP EPOLLRDHUP		/* accepted, never reported: EPOLLHUP or a read of 0 says it */
#define EPOLLONESHOT EPOLLONESHOT
/* EPOLLET is not there on purpose: poll() cannot do it, and a program must learn that when it is built */
#define EPOLL_CTL_ADD 1
#define EPOLL_CTL_DEL 2
#define EPOLL_CTL_MOD 3
typedef union epoll_data { void *ptr; int fd; uint32_t u32; uint64_t u64; } epoll_data_t;
struct epoll_event { uint32_t events; epoll_data_t data; };
int epoll_create(int size);
int epoll_create1(int flags);
int epoll_ctl(int ep, int op, int fd, struct epoll_event *e);
int epoll_wait(int ep, struct epoll_event *e, int max, int timeout);
int epoll_pwait(int ep, struct epoll_event *e, int max, int timeout, const sigset_t *mask);
/* Ours: this epoll descriptor will be given to a foreign loop (poll(), Qt, Python ...). From now on a thread keeps it
 * readable while something in it is ready. Not needed for an epoll inside another epoll. */
int epoll_show_outside(int ep);
#ifdef __cplusplus
}
#endif
