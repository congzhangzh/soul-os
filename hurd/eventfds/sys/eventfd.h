#pragma once
#include <fcntl.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define EFD_CLOEXEC O_CLOEXEC
#define EFD_NONBLOCK O_NONBLOCK
typedef uint64_t eventfd_t;
int eventfd(unsigned int start, int flags);	/* a read gives one write's number, not the sum; no EFD_SEMAPHORE */
int eventfd_read(int fd, eventfd_t *value);
int eventfd_write(int fd, eventfd_t value);
#ifdef __cplusplus
}
#endif
