/* SPDX-License-Identifier: GPL-2.0-or-later
 * What MIG's server side needs: from a port to the open file behind it. After the Hurd's libtrivfs/mig-decls.h. */
#pragma once
#include <hurd/ports.h>
#include <hurd/trivfs.h>

extern struct port_class *protid_class;

static inline trivfs_protid_t __attribute__((unused)) drm_begin_protid(mach_port_t port) {
	return ports_lookup_port(NULL, port, protid_class);
}

static inline trivfs_protid_t __attribute__((unused)) drm_begin_protid_payload(uintptr_t payload) {
	return ports_lookup_payload(NULL, payload, protid_class);
}

static inline void __attribute__((unused)) drm_end_protid(trivfs_protid_t cred) {
	if (cred) {
		ports_port_deref(cred);
	}
}
