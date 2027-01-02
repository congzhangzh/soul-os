/* SPDX-License-Identifier: MIT
 * The C types of hurd_drm.defs */
#ifndef HURD_DRM_TYPES_H
#define HURD_DRM_TYPES_H
#include <mach/port.h>
typedef mach_port_t drm_file_t;
typedef char *drm_bytes_t;
typedef const char *const_drm_bytes_t;
#endif
