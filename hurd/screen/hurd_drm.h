/* SPDX-License-Identifier: MIT
 * How a DRM request travels in hurd_drm_call(), the same for libdrm and the server.
 *   argument: the request's struct, its pointers set to 0, then the arrays that the kernel would read, one behind the other
 *   answer:   the struct as the kernel would leave it, then the arrays that it would write
 * An array is in the answer if the caller's count had room for all of it; else only the new count tells. */
#ifndef HURD_DRM_H
#define HURD_DRM_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "hurd_drm_types.h"

#define HURD_DRM_STRUCT_MAX 256
#define HURD_DRM_BYTES_MAX 65536

struct hurd_drm_array {
	uint16_t pointer, count;	/* where in the struct */
	uint8_t count_size, size;	/* bytes of the count, and of one element; 0 ends the list */
};
struct hurd_drm_layout {
	uint32_t request;
	uint8_t to_server;		/* the arrays go there; else they come back */
	struct hurd_drm_array arrays[4];
};

#define HURD_DRM_ARRAY(type, pointer, count, size) \
	{ offsetof(struct type, pointer), offsetof(struct type, count), sizeof(((struct type *)0)->count), size }

static const struct hurd_drm_layout hurd_drm_layouts[] = {
	{ DRM_IOCTL_VERSION, 0, { HURD_DRM_ARRAY(drm_version, name, name_len, 1),
		HURD_DRM_ARRAY(drm_version, date, date_len, 1), HURD_DRM_ARRAY(drm_version, desc, desc_len, 1) } },
	{ DRM_IOCTL_MODE_GETRESOURCES, 0, { HURD_DRM_ARRAY(drm_mode_card_res, fb_id_ptr, count_fbs, 4),
		HURD_DRM_ARRAY(drm_mode_card_res, crtc_id_ptr, count_crtcs, 4),
		HURD_DRM_ARRAY(drm_mode_card_res, connector_id_ptr, count_connectors, 4),
		HURD_DRM_ARRAY(drm_mode_card_res, encoder_id_ptr, count_encoders, 4) } },
	{ DRM_IOCTL_MODE_GETCONNECTOR, 0, { HURD_DRM_ARRAY(drm_mode_get_connector, encoders_ptr, count_encoders, 4),
		HURD_DRM_ARRAY(drm_mode_get_connector, modes_ptr, count_modes, sizeof(struct drm_mode_modeinfo)),
		HURD_DRM_ARRAY(drm_mode_get_connector, props_ptr, count_props, 4),
		HURD_DRM_ARRAY(drm_mode_get_connector, prop_values_ptr, count_props, 8) } },
	{ DRM_IOCTL_MODE_SETCRTC, 1, { HURD_DRM_ARRAY(drm_mode_crtc, set_connectors_ptr, count_connectors, 4) } },
	{ DRM_IOCTL_MODE_DIRTYFB, 1, { HURD_DRM_ARRAY(drm_mode_fb_dirty_cmd, clips_ptr, num_clips, 8) } },
};

static inline const struct hurd_drm_layout *hurd_drm_layout(uint32_t request) {
	for (size_t i = 0; i < sizeof(hurd_drm_layouts) / sizeof(hurd_drm_layouts[0]); i++) {
		if (hurd_drm_layouts[i].request == request) {
			return &hurd_drm_layouts[i];
		}
	}
	return NULL;
}

/* counts and pointers, little-endian as on every Hurd */
static inline uint64_t hurd_drm_get(const void *at, size_t offset, size_t size) {
	uint64_t v = 0;
	memcpy(&v, (const char *)at + offset, size);
	return v;
}

static inline void hurd_drm_put(void *at, size_t offset, size_t size, uint64_t v) {
	memcpy((char *)at + offset, &v, size);
}

#endif
