#pragma once
/* libdrm's headers ask for this BSD file, and wlroots for libdrm's. The Hurd has no graphics interface that would answer such a
 * request, so these numbers only have to compile. The Hurd's own macros cannot hold a struct. Only for files that include drm.h. */
#include <sys/ioctl.h>
#undef _IOC
#undef _IO
#undef _IOR
#undef _IOW
#undef _IOWR
#define IOC_VOID 0x20000000ul
#define IOC_OUT 0x40000000ul
#define IOC_IN 0x80000000ul
#define IOC_INOUT (IOC_IN | IOC_OUT)
#define _IOC(inout, group, num, len) ((unsigned long)((inout) | (((len) & 0x1ffful) << 16) | ((group) << 8) | (num)))
#define _IO(g, n) _IOC(IOC_VOID, (g), (n), 0)
#define _IOR(g, n, t) _IOC(IOC_OUT, (g), (n), sizeof(t))
#define _IOW(g, n, t) _IOC(IOC_IN, (g), (n), sizeof(t))
#define _IOWR(g, n, t) _IOC(IOC_INOUT, (g), (n), sizeof(t))
