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
#define SFD_CLOEXEC O_CLOEXEC
#define SFD_NONBLOCK O_NONBLOCK
struct signalfd_siginfo { uint32_t ssi_signo; int32_t ssi_errno, ssi_code; uint32_t ssi_pid, ssi_uid; uint8_t pad[108]; };	/* only ssi_signo is filled in */
int signalfd(int fd, const sigset_t *mask, int flags);
#ifdef __cplusplus
}
#endif
