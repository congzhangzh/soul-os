/* SPDX-License-Identifier: GPL-2.0-or-later
 * hurd-drm: the server behind /dev/dri/card0 on the GNU Hurd. It alone touches the graphics card; others ask it through libdrm.
 *
 * Who may ask: whoever may read and write the file /dev/dri/card0. Without both, an open gives nothing but the file's stat.
 * Pictures: each open has one piece of ordinary memory for its dumb buffers, made for it alone. mmap() of the file gives that
 *   piece and nothing else: never the card's memory, never another open's. The server copies a picture to the card.
 * The card: QEMU's and Bochs's (PCI 1234:1111). The size is set through two I/O ports, the memory is the PCI region 0.
 * Text: while a picture is on the screen the Hurd's console stays away; it comes back when the picture goes. The console's keyboard
 *   must have one opener only (hurd 0.9 counts each open but only the last close), so a program that reads it opens it itself,
 *   and this server is started with --console-held. */
#include <argp.h>
#include <errno.h>
#include <error.h>
#include <fcntl.h>
#include <glob.h>
#include <hurd/ports.h>
#include <hurd/trivfs.h>
#include <mach/mach4.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/io.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <unistd.h>
#include "drm.h"
#include "drm_fourcc.h"
#include "drm_mode.h"
#include "hurd_drm.h"
#include "server.h"
#include "hurd_drm_server.h"

#define TEXT_MEMORY (256 * 1024)	/* the console's text and font lie at the start of the card's memory: we begin behind them */
#define ARENA_SIZE ((size_t)128 << 20)	/* room for one open's buffers; a page costs memory only once it is used */
#define ARENAS 16
#define BUFFERS 64			/* of one open */
#define FRAMEBUFFERS 64			/* of all */
#define EVENTS 16
#define FRAME_NS 16666667

enum { CRTC_ID = 1, ENCODER_ID, CONNECTOR_ID, FIRST_FB_ID };

struct buffer {
	uint32_t handle;		/* 0: nobody's name for it, a framebuffer may still show it */
	int refs;			/* 0: this place is free */
	size_t offset, size;		/* in the arena */
};

struct event {
	union {				/* of one size */
		struct drm_event_vblank flip;
		struct drm_event_crtc_sequence sequence;
	} what;
	uint64_t due;
};

struct client {				/* one open of the file */
	uint8_t *arena;
	size_t used;			/* above it the arena was never touched, so it is zero */
	mach_port_t object;		/* the arena, for mmap() */
	uint32_t last_handle;
	struct buffer buffers[BUFFERS];
	struct event events[EVENTS];
	int event_count;
	bool was_master;
};

struct framebuffer {
	uint32_t id, width, height, pitch, offset, format;
	struct client *client;
	struct buffer *buffer;
};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static struct client *master;
static int arenas;
static struct framebuffer framebuffers[FRAMEBUFFERS];
static uint32_t last_fb = FIRST_FB_ID - 1;
static uint64_t flip_due;		/* the last flip counts as shown from here on */
static int console_held;		/* somebody else keeps the console off the screen */

/* ---- the card (from our own wlroots backend, MIT) ---- */

struct vga_regs { uint8_t misc, seq[5], crtc[25], gfx[9], attr[21]; };

static struct {
	uint8_t *memory;		/* all of it */
	size_t memory_size, start, stride;
	int console;			/* holding the console's keyboard keeps the console off the screen */
	struct vga_regs text;
	struct drm_mode_modeinfo mode;
	struct framebuffer *fb;		/* on the screen; NULL: the text is */
	uint32_t x, y;			/* the picture's place in it */
} card = { .console = -1 };

enum { DISPI_ID, DISPI_XRES, DISPI_YRES, DISPI_BPP, DISPI_ENABLE, DISPI_BANK, DISPI_VIRT_WIDTH, DISPI_VIRT_HEIGHT,
	DISPI_X, DISPI_Y, DISPI_MEMORY_64K };
#define DISPI_ON (0x01 | 0x40 | 0x80)	/* on, linear memory, do not wipe it */

static void dispi_write(uint16_t index, uint16_t value) { outw(index, 0x1ce); outw(value, 0x1cf); }
static uint16_t dispi_read(uint16_t index) { outw(index, 0x1ce); return inw(0x1cf); }

static void vga_save(struct vga_regs *r) {
	r->misc = inb(0x3cc);
	for (int i = 0; i < 5; i++) { outb(i, 0x3c4); r->seq[i] = inb(0x3c5); }
	for (int i = 0; i < 25; i++) { outb(i, 0x3d4); r->crtc[i] = inb(0x3d5); }
	for (int i = 0; i < 9; i++) { outb(i, 0x3ce); r->gfx[i] = inb(0x3cf); }
	for (int i = 0; i < 21; i++) { inb(0x3da); outb(i, 0x3c0); r->attr[i] = inb(0x3c1); }
	inb(0x3da); outb(0x20, 0x3c0);
}

static void vga_restore(const struct vga_regs *r) {
	outb(r->misc, 0x3c2);
	for (int i = 0; i < 5; i++) { outb(i, 0x3c4); outb(r->seq[i], 0x3c5); }
	outb(0x11, 0x3d4); outb(inb(0x3d5) & 0x7f, 0x3d5);	/* registers 0 to 7 are locked by this bit */
	for (int i = 0; i < 25; i++) { outb(i, 0x3d4); outb(i == 0x11 ? r->crtc[i] & 0x7f : r->crtc[i], 0x3d5); }
	outb(0x11, 0x3d4); outb(r->crtc[0x11], 0x3d5);
	for (int i = 0; i < 9; i++) { outb(i, 0x3ce); outb(r->gfx[i], 0x3cf); }
	for (int i = 0; i < 21; i++) { inb(0x3da); outb(i, 0x3c0); outb(r->attr[i], 0x3c0); }
	inb(0x3da); outb(0x20, 0x3c0);
}

static void card_open(void) {
	char region[128] = "";
	glob_t g;
	if (glob("/servers/bus/pci/*/*/*/*/config", 0, NULL, &g) == 0) {
		for (size_t i = 0; i < g.gl_pathc && !region[0]; i++) {
			uint32_t id = 0;
			int fd = open(g.gl_pathv[i], O_RDONLY | O_CLOEXEC);
			if (fd >= 0 && pread(fd, &id, sizeof(id), 0) == sizeof(id) && id == 0x11111234) {
				snprintf(region, sizeof(region), "%.*sregion0", (int)strlen(g.gl_pathv[i]) - 6, g.gl_pathv[i]);
			}
			if (fd >= 0) {
				close(fd);
			}
		}
		globfree(&g);
	}
	if (!region[0]) {
		error(1, 0, "no graphics card of QEMU or Bochs (PCI 1234:1111), and no other is known here yet");
	}
	if (ioperm(0x1ce, 3, 1) < 0 || ioperm(0x3c0, 0x20, 1) < 0) {
		error(1, errno, "no right to use the card's ports: run as root");
	}
	uint16_t id = dispi_read(DISPI_ID);
	if ((id & 0xfff0) != 0xb0c0) {
		error(1, 0, "the card does not answer: 0x%x", id);
	}
	struct stat st;
	int fd = open(region, O_RDWR | O_CLOEXEC);
	if (fd < 0 || fstat(fd, &st) < 0) {
		error(1, errno, "%s", region);
	}
	card.memory_size = (size_t)dispi_read(DISPI_MEMORY_64K) * 65536;
	if (card.memory_size > (size_t)st.st_size) {
		card.memory_size = st.st_size;
	}
	card.memory = mmap(NULL, card.memory_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (card.memory == MAP_FAILED) {
		error(1, errno, "cannot map %s", region);
	}
	close(fd);
}

static bool mode_fits(uint32_t width, uint32_t height) {
	size_t stride = (size_t)width * 4;
	return width >= 320 && height >= 200 && width <= 2560 && height <= 1600 && width % 8 == 0 &&
		height * stride + TEXT_MEMORY + stride <= card.memory_size;
}

static void text_back(void) {
	if (!card.fb) {
		return;
	}
	card.fb = NULL;
	dispi_write(DISPI_ENABLE, 0);
	vga_restore(&card.text);
	if (card.console >= 0) {
		close(card.console);		/* now the console may draw again */
		card.console = -1;
	}
}

/* Copy this part of the framebuffer, in its own coordinates, to where it is on the screen */
static void show(uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2) {
	const struct framebuffer *fb = card.fb;
	x1 = x1 < card.x ? card.x : x1;
	y1 = y1 < card.y ? card.y : y1;
	x2 = x2 > card.x + card.mode.hdisplay ? card.x + card.mode.hdisplay : x2;
	y2 = y2 > card.y + card.mode.vdisplay ? card.y + card.mode.vdisplay : y2;
	const uint8_t *from = fb->client->arena + fb->buffer->offset + fb->offset;
	uint8_t *to = card.memory + card.start;
	for (uint32_t y = y1; y < y2 && x1 < x2; y++) {
		memcpy(to + (y - card.y) * card.stride + (size_t)(x1 - card.x) * 4, from + (size_t)y * fb->pitch + (size_t)x1 * 4,
			(size_t)(x2 - x1) * 4);
	}
}

static void mode_set(const struct drm_mode_modeinfo *mode, struct framebuffer *fb, uint32_t x, uint32_t y) {
	bool same = card.fb && card.mode.hdisplay == mode->hdisplay && card.mode.vdisplay == mode->vdisplay;
	if (!card.fb) {
		if (!console_held) {		/* the console leaves the screen */
			card.console = open("/dev/cons/kbd", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		}
		vga_save(&card.text);
	}
	card.fb = fb;
	card.mode = *mode;
	card.x = x;
	card.y = y;
	if (!same) {
		card.stride = (size_t)mode->hdisplay * 4;
		size_t line = (TEXT_MEMORY + card.stride - 1) / card.stride;
		card.start = line * card.stride;
		dispi_write(DISPI_ENABLE, 0);
		dispi_write(DISPI_XRES, mode->hdisplay);
		dispi_write(DISPI_YRES, mode->vdisplay);
		dispi_write(DISPI_BPP, 32);
		dispi_write(DISPI_ENABLE, DISPI_ON);
		dispi_write(DISPI_VIRT_WIDTH, mode->hdisplay);
		dispi_write(DISPI_X, 0);
		dispi_write(DISPI_Y, line);
		inb(0x3da); outb(0x20, 0x3c0);
	}
	show(0, 0, fb->width, fb->height);
}

/* ---- buffers ---- */

static size_t page_up(size_t n) { return (n + vm_page_size - 1) & ~(size_t)(vm_page_size - 1); }

/* Each open has its own memory object */
static error_t arena_make(struct client *c) {
	vm_address_t a = 0, at;
	vm_size_t size;
	vm_prot_t prot, max;
	vm_inherit_t inherit;
	boolean_t shared;
	mach_port_t name = MACH_PORT_NULL;
	vm_offset_t offset;
	if (c->arena) {
		return 0;
	}
	if (arenas == ARENAS) {
		return ENOSPC;
	}
	error_t err = vm_map(mach_task_self(), &a, ARENA_SIZE, 0, TRUE, MEMORY_OBJECT_NULL, 0, FALSE,
		VM_PROT_READ | VM_PROT_WRITE, VM_PROT_READ | VM_PROT_WRITE, VM_INHERIT_NONE);
	if (err) {
		return ENOMEM;
	}
	*(volatile uint8_t *)a = 0;		/* there is no object before the first touch, and the proxy needs one */
	err = vm_region_create_proxy(mach_task_self(), a, VM_PROT_READ | VM_PROT_WRITE, ARENA_SIZE, &c->object);
	if (!err) {
		at = a;
		err = vm_region(mach_task_self(), &at, &size, &prot, &max, &inherit, &shared, &name, &offset);
		if (!err && (at != a || size != ARENA_SIZE || offset != 0)) {
			err = EIO;
		}
		if (MACH_PORT_VALID(name)) {
			mach_port_deallocate(mach_task_self(), name);
		}
		if (err) {
			mach_port_deallocate(mach_task_self(), c->object);
		}
	}
	if (err) {
		vm_deallocate(mach_task_self(), a, ARENA_SIZE);
		c->object = MACH_PORT_NULL;
		return EIO;
	}
	c->arena = (uint8_t *)a;
	arenas++;
	return 0;
}

static struct buffer *buffer_find(struct client *c, uint32_t handle) {
	for (int i = 0; handle && i < BUFFERS; i++) {
		if (c->buffers[i].refs && c->buffers[i].handle == handle) {
			return &c->buffers[i];
		}
	}
	return NULL;
}

static error_t buffer_make(struct client *c, struct drm_mode_create_dumb *a) {
	if (!a->width || !a->height || a->width > 8192 || a->height > 8192 || a->bpp < 8 || a->bpp > 32 || a->bpp % 8 || a->flags) {
		return EINVAL;
	}
	uint32_t pitch = (a->width * (a->bpp / 8) + 63) & ~63u;
	size_t size = page_up((size_t)pitch * a->height), at = 0;
	error_t err = arena_make(c);
	if (err) {
		return err;
	}
	struct buffer *b = NULL;
	for (int i = 0; i < BUFFERS && !b; i++) {
		b = c->buffers[i].refs ? NULL : &c->buffers[i];
	}
	for (int i = 0; i < BUFFERS; i++) {		/* the first gap: step over what is in the way until nothing is */
		struct buffer *o = &c->buffers[i];
		if (o->refs && at < o->offset + o->size && o->offset < at + size) {
			at = o->offset + o->size;
			i = -1;
		}
	}
	if (!b || at + size > ARENA_SIZE) {
		return ENOMEM;
	}
	if (at < c->used) {
		memset(c->arena + at, 0, (at + size < c->used ? at + size : c->used) - at);
	}
	c->used = at + size > c->used ? at + size : c->used;
	*b = (struct buffer){ .handle = ++c->last_handle, .refs = 1, .offset = at, .size = size };
	a->handle = b->handle;
	a->pitch = pitch;
	a->size = size;
	return 0;
}

static struct framebuffer *fb_find(uint32_t id) {
	for (int i = 0; id && i < FRAMEBUFFERS; i++) {
		if (framebuffers[i].id == id) {
			return &framebuffers[i];
		}
	}
	return NULL;
}

static error_t fb_make(struct client *c, struct drm_mode_fb_cmd2 *a) {
	struct buffer *b = buffer_find(c, a->handles[0]);
	if (!b) {
		return ENOENT;
	}
	if ((a->pixel_format != DRM_FORMAT_XRGB8888 && a->pixel_format != DRM_FORMAT_ARGB8888) || a->flags ||
			a->handles[1] || a->handles[2] || a->handles[3] ||
			!a->width || !a->height || a->width > 8192 || a->height > 8192 || a->pitches[0] < a->width * 4 ||
			a->pitches[0] % 4 || a->offsets[0] % 4 ||
			a->offsets[0] + (uint64_t)a->pitches[0] * (a->height - 1) + a->width * 4 > b->size) {
		return EINVAL;
	}
	for (int i = 0; i < FRAMEBUFFERS; i++) {
		struct framebuffer *fb = &framebuffers[i];
		if (!fb->id) {
			*fb = (struct framebuffer){ ++last_fb, a->width, a->height, a->pitches[0], a->offsets[0], a->pixel_format, c, b };
			b->refs++;
			a->fb_id = fb->id;
			return 0;
		}
	}
	return ENOSPC;
}

static void fb_remove(struct framebuffer *fb) {
	if (card.fb == fb) {
		text_back();
	}
	fb->buffer->refs--;
	fb->id = 0;
}

/* ---- the requests ---- */

static uint64_t now_ns(void) {
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static const uint16_t sizes[][2] = { {1280, 800}, {1920, 1080}, {1680, 1048}, {1440, 896}, {1280, 720}, {1024, 768}, {800, 600} };
#define SIZES (sizeof(sizes) / sizeof(sizes[0]))

/* This card has no real timings; these give a program its 60 pictures a second */
static struct drm_mode_modeinfo mode_info(int i) {
	uint16_t w = sizes[i][0], h = sizes[i][1];
	struct drm_mode_modeinfo m = { .hdisplay = w, .hsync_start = w + 48, .hsync_end = w + 80, .htotal = w + 160,
		.vdisplay = h, .vsync_start = h + 3, .vsync_end = h + 9, .vtotal = h + 30, .vrefresh = 60,
		.type = DRM_MODE_TYPE_DRIVER | (i ? 0 : DRM_MODE_TYPE_PREFERRED) };
	m.clock = ((uint32_t)m.htotal * m.vtotal * 60 + 500) / 1000;
	snprintf(m.name, sizeof(m.name), "%ux%u", w, h);
	return m;
}

struct answer { char bytes[4096]; size_t size; };

/* An array goes along if the caller has room for all of it; the count is told in any case */
static void answer_array(struct answer *o, const void *data, uint64_t n, size_t size, uint64_t room) {
	if (n && n <= room && o->size + n * size <= sizeof(o->bytes)) {
		memcpy(o->bytes + o->size, data, n * size);
		o->size += n * size;
	}
}

static error_t set_crtc(struct client *c, const struct drm_mode_crtc *a, const char *more, size_t more_size) {
	uint32_t connector = 0;
	if (c != master) {
		return EACCES;
	}
	if (a->crtc_id != CRTC_ID) {
		return ENOENT;
	}
	if (!a->mode_valid || !a->fb_id) {
		if (a->count_connectors) {
			return EINVAL;
		}
		text_back();
		return 0;
	}
	struct framebuffer *fb = a->fb_id == ~0u ? card.fb : fb_find(a->fb_id);
	if (!fb || fb->client != c) {
		return ENOENT;
	}
	if (more_size == 4) {
		memcpy(&connector, more, 4);
	}
	if (a->count_connectors != 1 || connector != CONNECTOR_ID || !mode_fits(a->mode.hdisplay, a->mode.vdisplay) ||
			fb->width < a->mode.hdisplay || fb->height < a->mode.vdisplay) {
		return EINVAL;
	}
	if (a->x > fb->width - a->mode.hdisplay || a->y > fb->height - a->mode.vdisplay) {
		return ENOSPC;
	}
	mode_set(&a->mode, fb, a->x, a->y);
	return 0;
}

static error_t dirty(struct client *c, const struct drm_mode_fb_dirty_cmd *a, const char *more, size_t more_size) {
	struct framebuffer *fb = fb_find(a->fb_id);
	if (c != master) {
		return EACCES;
	}
	if (!fb || fb->client != c) {
		return ENOENT;
	}
	if (more_size != (size_t)a->num_clips * sizeof(struct drm_clip_rect)) {
		return EINVAL;
	}
	if (fb != card.fb) {
		return 0;
	}
	if (!a->num_clips) {
		show(0, 0, fb->width, fb->height);
	}
	for (uint32_t i = 0; i < a->num_clips; i++) {
		struct drm_clip_rect r;
		memcpy(&r, more + i * sizeof(r), sizeof(r));
		show(r.x1, r.y1, r.x2, r.y2);
	}
	return 0;
}

/* The card tells no vertical blank: a sixtieth of a second by the clock stands for it, and its number is the sequence */
static uint64_t sequence_now(void) { return now_ns() / FRAME_NS; }

static error_t event_add(struct client *c, const struct event *e) {
	int i = c->event_count;
	if (i == EVENTS) {
		return ENOMEM;
	}
	for (; i > 0 && c->events[i - 1].due > e->due; i--) {
		c->events[i] = c->events[i - 1];
	}
	c->events[i] = *e;
	c->event_count++;
	pthread_cond_broadcast(&changed);
	return 0;
}

/* The picture is copied at once, its event comes with the next blank */
static error_t page_flip(struct client *c, const struct drm_mode_crtc_page_flip *a) {
	struct framebuffer *fb = fb_find(a->fb_id);
	if (c != master) {
		return EACCES;
	}
	if (a->crtc_id != CRTC_ID || !fb || fb->client != c) {
		return ENOENT;
	}
	if ((a->flags & ~DRM_MODE_PAGE_FLIP_EVENT) || a->reserved || (card.fb && (fb->width != card.fb->width ||
			fb->height != card.fb->height))) {
		return EINVAL;
	}
	if (!card.fb || flip_due > now_ns()) {
		return EBUSY;
	}
	uint64_t next = sequence_now() + 1, due = next * FRAME_NS;
	if (a->flags & DRM_MODE_PAGE_FLIP_EVENT) {
		struct event e = { .due = due, .what.flip = { .base = { DRM_EVENT_FLIP_COMPLETE, sizeof(struct drm_event_vblank) },
			.user_data = a->user_data, .tv_sec = due / 1000000000, .tv_usec = due % 1000000000 / 1000,
			.sequence = next, .crtc_id = CRTC_ID } };
		error_t err = event_add(c, &e);
		if (err) {
			return err;
		}
	}
	flip_due = due;
	card.fb = fb;
	show(0, 0, fb->width, fb->height);
	return 0;
}

static error_t queue_sequence(struct client *c, struct drm_crtc_queue_sequence *a) {
	uint64_t now = sequence_now();
	if (a->crtc_id != CRTC_ID) {
		return ENOENT;
	}
	if (a->flags & ~(DRM_CRTC_SEQUENCE_RELATIVE | DRM_CRTC_SEQUENCE_NEXT_ON_MISS)) {
		return EINVAL;
	}
	if (a->flags & DRM_CRTC_SEQUENCE_RELATIVE) {
		a->sequence += now;
	}
	if (a->sequence <= now && (a->flags & DRM_CRTC_SEQUENCE_NEXT_ON_MISS)) {
		a->sequence = now + 1;
	}
	if (a->sequence > INT64_MAX / FRAME_NS) {
		return EINVAL;
	}
	struct event e = { .due = a->sequence * FRAME_NS, .what.sequence = { .base = { DRM_EVENT_CRTC_SEQUENCE,
		sizeof(struct drm_event_crtc_sequence) }, .user_data = a->user_data, .time_ns = a->sequence * FRAME_NS,
		.sequence = a->sequence } };
	return event_add(c, &e);
}

static error_t get_cap(struct drm_get_cap *a) {
	switch (a->capability) {
	case DRM_CAP_DUMB_BUFFER:
	case DRM_CAP_TIMESTAMP_MONOTONIC:
	case DRM_CAP_CRTC_IN_VBLANK_EVENT: a->value = 1; return 0;
	case DRM_CAP_DUMB_PREFERRED_DEPTH: a->value = 24; return 0;
	case DRM_CAP_CURSOR_WIDTH:
	case DRM_CAP_CURSOR_HEIGHT: a->value = 64; return 0;
	case DRM_CAP_VBLANK_HIGH_CRTC:
	case DRM_CAP_DUMB_PREFER_SHADOW:
	case DRM_CAP_PRIME:
	case DRM_CAP_ASYNC_PAGE_FLIP:
	case DRM_CAP_ADDFB2_MODIFIERS:
	case DRM_CAP_PAGE_FLIP_TARGET:
	case DRM_CAP_SYNCOBJ:
	case DRM_CAP_SYNCOBJ_TIMELINE: a->value = 0; return 0;
	default: return EINVAL;
	}
}

union request {
	char bytes[HURD_DRM_STRUCT_MAX];
	struct drm_version version;
	struct drm_get_cap cap;
	struct drm_mode_card_res res;
	struct drm_mode_crtc crtc;
	struct drm_mode_get_encoder encoder;
	struct drm_mode_get_connector connector;
	struct drm_mode_create_dumb create;
	struct drm_mode_map_dumb map;
	struct drm_mode_destroy_dumb destroy;
	struct drm_mode_fb_cmd fb;
	struct drm_mode_fb_cmd2 fb2;
	struct drm_mode_fb_dirty_cmd dirty;
	struct drm_mode_crtc_page_flip flip;
	struct drm_crtc_get_sequence get_sequence;
	struct drm_crtc_queue_sequence queue_sequence;
	uint32_t id;
};

/* Q is the request's struct, MORE the arrays behind it; O gets the struct back and the arrays that the caller asked for */
static error_t request(struct trivfs_protid *cred, struct client *c, uint32_t number, union request *q,
		const char *more, size_t more_size, struct answer *o) {
	static const char name[] = "hurd-dispi", date[] = "20270102", text[] = "QEMU and Bochs on the GNU Hurd";
	const uint32_t crtc = CRTC_ID, encoder = ENCODER_ID, connector = CONNECTOR_ID;
	uint32_t ids[FRAMEBUFFERS];
	struct drm_mode_modeinfo modes[SIZES];
	struct buffer *b;
	struct framebuffer *fb;
	int n = 0;

	switch (number) {
	case DRM_IOCTL_VERSION: {
		struct drm_version *v = &q->version, old = *v;
		v->version_major = 1;
		v->version_minor = v->version_patchlevel = 0;
		answer_array(o, name, v->name_len = strlen(name), 1, old.name_len);
		answer_array(o, date, v->date_len = strlen(date), 1, old.date_len);
		answer_array(o, text, v->desc_len = strlen(text), 1, old.desc_len);
		return 0;
	}
	case DRM_IOCTL_GET_CAP:
		return get_cap(&q->cap);
	case DRM_IOCTL_SET_MASTER:
		if (master == c) {
			return 0;
		}
		if (!c->was_master && !cred->isroot) {
			return EACCES;
		}
		if (master) {
			return EBUSY;
		}
		master = c;
		c->was_master = true;
		return 0;
	case DRM_IOCTL_DROP_MASTER:
		if (master != c) {
			return EINVAL;
		}
		master = NULL;
		return 0;
	case DRM_IOCTL_MODE_GETRESOURCES: {
		struct drm_mode_card_res *r = &q->res, old = *r;
		for (int i = 0; i < FRAMEBUFFERS; i++) {
			if (framebuffers[i].id && framebuffers[i].client == c) {
				ids[n++] = framebuffers[i].id;
			}
		}
		answer_array(o, ids, r->count_fbs = n, 4, old.count_fbs);
		answer_array(o, &crtc, r->count_crtcs = 1, 4, old.count_crtcs);
		answer_array(o, &connector, r->count_connectors = 1, 4, old.count_connectors);
		answer_array(o, &encoder, r->count_encoders = 1, 4, old.count_encoders);
		r->min_width = r->min_height = 1;
		r->max_width = r->max_height = 8192;
		return 0;
	}
	case DRM_IOCTL_MODE_GETCRTC:
		if (q->crtc.crtc_id != CRTC_ID) {
			return ENOENT;
		}
		q->crtc = (struct drm_mode_crtc){ .crtc_id = CRTC_ID };
		if (card.fb) {
			q->crtc.fb_id = card.fb->client == c ? card.fb->id : 0;
			q->crtc.x = card.x;
			q->crtc.y = card.y;
			q->crtc.mode = card.mode;
			q->crtc.mode_valid = 1;
		}
		return 0;
	case DRM_IOCTL_MODE_SETCRTC:
		return set_crtc(c, &q->crtc, more, more_size);
	case DRM_IOCTL_MODE_GETENCODER:
		if (q->encoder.encoder_id != ENCODER_ID) {
			return ENOENT;
		}
		q->encoder = (struct drm_mode_get_encoder){ .encoder_id = ENCODER_ID, .encoder_type = DRM_MODE_ENCODER_DAC,
			.crtc_id = card.fb ? CRTC_ID : 0, .possible_crtcs = 1 };
		return 0;
	case DRM_IOCTL_MODE_GETCONNECTOR: {
		struct drm_mode_get_connector *k = &q->connector, old = *k;
		if (k->connector_id != CONNECTOR_ID) {
			return ENOENT;
		}
		for (size_t i = 0; i < SIZES; i++) {
			if (mode_fits(sizes[i][0], sizes[i][1])) {
				modes[n++] = mode_info(i);
			}
		}
		*k = (struct drm_mode_get_connector){ .connector_id = CONNECTOR_ID, .encoder_id = card.fb ? ENCODER_ID : 0,
			.connector_type = DRM_MODE_CONNECTOR_VGA, .connector_type_id = 1, .connection = 1 /* connected */,
			.subpixel = 1 /* unknown */ };
		answer_array(o, &encoder, k->count_encoders = 1, 4, old.count_encoders);
		answer_array(o, modes, k->count_modes = n, sizeof(modes[0]), old.count_modes);
		return 0;
	}
	case DRM_IOCTL_MODE_CREATE_DUMB:
		return buffer_make(c, &q->create);
	case DRM_IOCTL_MODE_MAP_DUMB:
		if (!(b = buffer_find(c, q->map.handle))) {
			return ENOENT;
		}
		q->map.offset = b->offset;
		return 0;
	case DRM_IOCTL_MODE_DESTROY_DUMB:
	case DRM_IOCTL_GEM_CLOSE:		/* both structs begin with the handle */
		if (!(b = buffer_find(c, q->destroy.handle))) {
			return ENOENT;
		}
		b->handle = 0;
		b->refs--;
		return 0;
	case DRM_IOCTL_MODE_ADDFB: {
		struct drm_mode_fb_cmd2 two = { .width = q->fb.width, .height = q->fb.height, .pixel_format = DRM_FORMAT_XRGB8888,
			.handles = { q->fb.handle }, .pitches = { q->fb.pitch } };
		if (q->fb.bpp != 32 || (q->fb.depth != 24 && q->fb.depth != 32)) {
			return EINVAL;
		}
		error_t err = fb_make(c, &two);
		q->fb.fb_id = two.fb_id;
		return err;
	}
	case DRM_IOCTL_MODE_ADDFB2:
		return fb_make(c, &q->fb2);
	case DRM_IOCTL_MODE_RMFB:
		if (!(fb = fb_find(q->id)) || fb->client != c) {
			return ENOENT;
		}
		fb_remove(fb);
		return 0;
	case DRM_IOCTL_MODE_DIRTYFB:
		return dirty(c, &q->dirty, more, more_size);
	case DRM_IOCTL_MODE_PAGE_FLIP:
		return page_flip(c, &q->flip);
	case DRM_IOCTL_CRTC_GET_SEQUENCE:
		if (q->get_sequence.crtc_id != CRTC_ID) {
			return ENOENT;
		}
		q->get_sequence.active = card.fb != NULL;
		q->get_sequence.sequence = sequence_now();
		q->get_sequence.sequence_ns = q->get_sequence.sequence * FRAME_NS;
		return 0;
	case DRM_IOCTL_CRTC_QUEUE_SEQUENCE:
		return queue_sequence(c, &q->queue_sequence);
	default:
		return EINVAL;
	}
}

kern_return_t S_hurd_drm_call(struct trivfs_protid *cred, int number, const_drm_bytes_t in, mach_msg_type_number_t in_size,
		drm_bytes_t *out, mach_msg_type_number_t *out_size) {
	size_t size = ((uint32_t)number >> 16) & 0x1fff;
	union request q = {0};
	struct answer o;
	if (!cred) {
		return EOPNOTSUPP;
	}
	struct client *c = cred->po->hook;
	if (!c) {				/* opened without the right to read and write */
		return EBADF;
	}
	if (size > sizeof(q) || in_size < size || in_size > HURD_DRM_BYTES_MAX) {
		return EINVAL;
	}
	memcpy(&q, in, size);
	o.size = size;
	pthread_mutex_lock(&lock);
	error_t err = request(cred, c, number, &q, in + size, in_size - size, &o);
	pthread_mutex_unlock(&lock);
	if (err) {
		return err;
	}
	memcpy(o.bytes, &q, size);
	if (o.size > *out_size) {
		void *p = mmap(NULL, o.size, PROT_READ | PROT_WRITE, MAP_ANON, -1, 0);
		if (p == MAP_FAILED) {
			return ENOMEM;
		}
		*out = p;
	}
	memcpy(*out, o.bytes, o.size);
	*out_size = o.size;
	return 0;
}

/* ---- the file ---- */

struct port_class *protid_class;
static struct port_class *control_class;
static struct port_bucket *bucket;

int trivfs_fstype = FSTYPE_DEV;
int trivfs_fsid = 0;
int trivfs_support_read = 1;
int trivfs_support_write = 1;
int trivfs_support_exec = 0;
int trivfs_allow_open = O_READ | O_WRITE;

void trivfs_modify_stat(struct trivfs_protid *cred, struct stat *st) {
	st->st_mode = (st->st_mode & ~S_IFMT) | S_IFCHR;
	st->st_rdev = makedev(226, 0);		/* as on Linux: libdrm asks for it */
	st->st_size = 0;
}

static error_t opened(struct trivfs_peropen *po) {
	if ((po->openmodes & (O_READ | O_WRITE)) != (O_READ | O_WRITE)) {
		return 0;
	}
	struct client *c = calloc(1, sizeof(*c));
	if (!c) {
		return ENOMEM;
	}
	pthread_mutex_lock(&lock);
	if (!master) {
		master = c;
		c->was_master = true;
	}
	pthread_mutex_unlock(&lock);
	po->hook = c;
	return 0;
}

static void closed(struct trivfs_peropen *po) {
	struct client *c = po->hook;
	if (!c) {
		return;
	}
	pthread_mutex_lock(&lock);
	for (int i = 0; i < FRAMEBUFFERS; i++) {
		if (framebuffers[i].id && framebuffers[i].client == c) {
			fb_remove(&framebuffers[i]);
		}
	}
	if (master == c) {
		master = NULL;
	}
	if (c->arena) {
		mach_port_deallocate(mach_task_self(), c->object);
		vm_deallocate(mach_task_self(), (vm_address_t)c->arena, ARENA_SIZE);
		arenas--;
	}
	pthread_mutex_unlock(&lock);
	free(c);
}

error_t trivfs_goaway(struct trivfs_control *control, int flags) {
	pthread_mutex_lock(&lock);
	if (!(flags & FSYS_GOAWAY_FORCE) && ports_count_class(protid_class) > 0) {
		ports_enable_class(protid_class);
		pthread_mutex_unlock(&lock);
		return EBUSY;
	}
	text_back();
	exit(0);
}

/* mmap(): one memory object for the whole file, and for each open its own */
kern_return_t trivfs_S_io_map(struct trivfs_protid *cred, mach_port_t reply, mach_msg_type_name_t reply_type,
		mach_port_t *rd, mach_msg_type_name_t *rd_type, mach_port_t *wr, mach_msg_type_name_t *wr_type) {
	if (!cred) {
		return EOPNOTSUPP;
	}
	struct client *c = cred->po->hook;
	if (!c) {
		return EBADF;
	}
	pthread_mutex_lock(&lock);
	error_t err = arena_make(c);
	pthread_mutex_unlock(&lock);
	if (!err) {
		*rd = *wr = c->object;
		*rd_type = *wr_type = MACH_MSG_TYPE_COPY_SEND;
	}
	return err;
}

/* read(): the events that are due */
static size_t events_due(struct client *c) {
	size_t n = 0;
	uint64_t now = now_ns();
	while (n < (size_t)c->event_count && c->events[n].due <= now) {
		n++;
	}
	return n;
}

/* Wait until an event is due, or until END (0: for ever). With the lock held */
static error_t events_wait(struct client *c, uint64_t end) {
	error_t err = 0;
	while (!events_due(c)) {
		uint64_t now = now_ns(), until = c->event_count ? c->events[0].due : 0;
		if (end && now >= end) {
			return ETIMEDOUT;
		}
		until = end && (!until || end < until) ? end : until;
		struct timespec t;
		if (until) {				/* the condition wants the wall clock */
			clock_gettime(CLOCK_REALTIME, &t);
			uint64_t wall = t.tv_nsec + (until > now ? until - now : 0);
			t.tv_sec += wall / 1000000000;
			t.tv_nsec = wall % 1000000000;
		}
		err = pthread_hurd_cond_timedwait_np(&changed, &lock, until ? &t : NULL);
		if (err && err != ETIMEDOUT) {
			return EINTR;
		}
	}
	return 0;
}

kern_return_t trivfs_S_io_read(struct trivfs_protid *cred, mach_port_t reply, mach_msg_type_name_t reply_type,
		data_t *data, mach_msg_type_number_t *data_size, loff_t offset, vm_size_t amount) {
	if (!cred) {
		return EOPNOTSUPP;
	}
	struct client *c = cred->po->hook;
	if (!c) {
		return EBADF;
	}
	size_t n = 0, one = sizeof(c->events[0].what), room = (amount < *data_size ? amount : *data_size) / one;
	error_t err = 0;
	pthread_mutex_lock(&lock);
	if (!events_due(c)) {
		err = cred->po->openmodes & O_NONBLOCK ? EWOULDBLOCK : events_wait(c, 0);
	}
	if (!err) {
		n = events_due(c);
		n = n < room ? n : room;
		for (size_t i = 0; i < n; i++) {
			memcpy(*data + i * one, &c->events[i].what, one);
		}
		c->event_count -= n;
		memmove(c->events, c->events + n, c->event_count * sizeof(c->events[0]));
	}
	pthread_mutex_unlock(&lock);
	*data_size = n * one;
	return err;
}

static error_t wait_for(struct trivfs_protid *cred, mach_port_t reply, uint64_t end, int *type) {
	if (!cred) {
		return EOPNOTSUPP;
	}
	struct client *c = cred->po->hook;
	if (!c) {
		return EBADF;
	}
	*type &= SELECT_READ;
	if (!*type) {
		return 0;
	}
	ports_interrupt_self_on_port_death(cred, reply);
	pthread_mutex_lock(&lock);
	error_t err = events_wait(c, end);
	pthread_mutex_unlock(&lock);
	if (err) {
		*type = 0;
	}
	return err == ETIMEDOUT ? 0 : err;
}

error_t trivfs_S_io_select(struct trivfs_protid *cred, mach_port_t reply, mach_msg_type_name_t reply_type, int *type) {
	return wait_for(cred, reply, 0, type);
}

error_t trivfs_S_io_select_timeout(struct trivfs_protid *cred, mach_port_t reply, mach_msg_type_name_t reply_type,
		struct timespec end, int *type) {	/* END is a time of the wall clock */
	struct timespec wall;
	clock_gettime(CLOCK_REALTIME, &wall);
	int64_t left = (int64_t)(end.tv_sec - wall.tv_sec) * 1000000000 + end.tv_nsec - wall.tv_nsec;
	return wait_for(cred, reply, now_ns() + (left > 0 ? left : 0), type);
}

static int demuxer(mach_msg_header_t *in, mach_msg_header_t *out) {
	mig_routine_t routine = S_hurd_drm_server_routine(in);
	if (routine) {
		routine(in, out);
		return TRUE;
	}
	return trivfs_demuxer(in, out);
}

static error_t option(int key, char *arg, struct argp_state *state) {
	if (key != 'c') {
		return ARGP_ERR_UNKNOWN;
	}
	console_held = 1;
	return 0;
}

int main(int argc, char **argv) {
	static const struct argp_option options[] = {
		{ "console-held", 'c', NULL, 0, "Another program keeps the console off the screen, by holding /dev/cons/kbd open", 0 }, { 0 } };
	static const struct argp argp = { options, option, NULL, "The server behind /dev/dri/card0.", NULL, NULL, NULL };
	struct trivfs_control *control;
	mach_port_t bootstrap;
	argp_parse(&argp, argc, argv, 0, NULL, NULL);
	task_get_bootstrap_port(mach_task_self(), &bootstrap);
	if (bootstrap == MACH_PORT_NULL) {
		error(1, 0, "start it with settrans");
	}
	card_open();
	trivfs_peropen_create_hook = opened;
	trivfs_peropen_destroy_hook = closed;
	error_t err = trivfs_add_port_bucket(&bucket);
	err = err ? err : trivfs_add_control_port_class(&control_class);
	err = err ? err : trivfs_add_protid_port_class(&protid_class);
	err = err ? err : trivfs_startup(bootstrap, 0, control_class, bucket, protid_class, bucket, &control);
	if (err) {
		error(1, err, "cannot start");
	}
	mach_port_deallocate(mach_task_self(), bootstrap);
	for (;;) {
		ports_manage_port_operations_multithread(bucket, demuxer, 30 * 1000, 0, NULL);
	}
}
