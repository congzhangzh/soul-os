# SPDX-License-Identifier: GPL-2.0-or-later
# LIBDRM: libdrm's source with hurd/patches/libdrm-2.4.134-hurd.patch. PREFIX: where "make install" puts the two programs
PREFIX ?= /usr/local
MACHINE := $(shell gcc -print-multiarch)
CFLAGS = -O2 -g -Wall -Wextra -Wno-unused-parameter
CPPFLAGS = -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64 -I. -I$(LIBDRM)/include/drm

all: hurd-drm soul-seat

# both sides must speak the same: the patch carries its own copy of these three
same:
	for f in hurd_drm.defs hurd_drm.h hurd_drm_types.h; do cmp $$f $(LIBDRM)/$$f || exit 1; done

soul-seat: soul-seat.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $<
hurd-drm: hurd-drm.o hurd_drm_server.o
	$(CC) -o $@ $^ -ltrivfs -lports -lshouldbeinlibc -lpthread
hurd-drm.o: hurd-drm.c server.h hurd_drm.h hurd_drm_server.h | same
hurd_drm_server.o: hurd_drm_server.c server.h
hurd_drm_server.h: hurd_drm_server.c
hurd_drm_server.c: hurd_drm.defs
	gcc -E -x c -I/usr/include/$(MACHINE) $< '-DHURD_DRM_IMPORTS=import "hurd_drm_types.h"; import "server.h";' \
		'-DHURD_DRM_INTRAN=trivfs_protid_t drm_begin_protid (drm_file_t)' \
		'-DHURD_DRM_INTRAN_PAYLOAD=trivfs_protid_t drm_begin_protid_payload' \
		'-DHURD_DRM_DESTRUCTOR=drm_end_protid (trivfs_protid_t)' | mig -cc cat - /dev/null -subrprefix __ -prefix S_ \
		-user /dev/null -header /dev/null -server hurd_drm_server.c -sheader hurd_drm_server.h
install: all
	install -D -m 755 hurd-drm $(PREFIX)/sbin/hurd-drm
	install -D -m 755 soul-seat $(PREFIX)/sbin/soul-seat
clean:
	rm -f hurd-drm soul-seat *.o hurd_drm_server.[ch]
.PHONY: all same install clean
