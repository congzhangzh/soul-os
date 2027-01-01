#pragma once
#include <fcntl.h>
#include <time.h>
/* Who makes such a descriptor closes it through us, so that it leaves its sets and its thread ends. Not a macro: many structs have
 * a member called close. */
#pragma redefine_extname close epoll_shim_close
#ifdef __cplusplus
extern "C" {
#endif
int close(int fd);
#define TFD_CLOEXEC O_CLOEXEC
#define TFD_NONBLOCK O_NONBLOCK
#define TFD_TIMER_ABSTIME 1
/* A repeating timer that ran out several times before the read: the first read says 1, the rest comes with the next one */
int timerfd_create(int clock, int flags);
int timerfd_settime(int fd, int flags, const struct itimerspec *new_value, struct itimerspec *old_value);
int timerfd_gettime(int fd, struct itimerspec *value);
#ifdef __cplusplus
}
#endif
