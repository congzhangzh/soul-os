/* Two things WebKitGTK needs here, loaded before it (LD_PRELOAD), in its helper processes too.
 * cc -O2 -shared -fPIC -o libgdk-no-x11.so gdk-no-x11.c $(pkg-config --cflags --libs gobject-2.0)
 *
 * 1. Debian's WebKitGTK for the Hurd asks GTK for seven X11 functions; a GTK built for Wayland alone has none of them, and the
 * library does not load. Here they are, with the answer "this is not an X11 display": WebKit asks for the type first and then
 * leaves the others alone.
 * 2. A monitor may say that it does not know its size in millimetres (0: a virtual machine's screen). WebKit divides by it, and each
 * page but the first gets the zoom "not a number" and shows one colour. Such a monitor is given the size that makes 96 dots an inch. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <glib-object.h>

/* types that no object has */
typedef struct { GObject o; } NoDisplay;
typedef struct { GObjectClass c; } NoDisplayClass;
typedef struct { GObject o; } NoMonitor;
typedef struct { GObjectClass c; } NoMonitorClass;
G_DEFINE_TYPE(NoDisplay, gdk_x11_display, G_TYPE_OBJECT)
G_DEFINE_TYPE(NoMonitor, gdk_x11_monitor, G_TYPE_OBJECT)
static void gdk_x11_display_class_init(NoDisplayClass *c) { (void)c; }
static void gdk_x11_display_init(NoDisplay *d) { (void)d; }
static void gdk_x11_monitor_class_init(NoMonitorClass *c) { (void)c; }
static void gdk_x11_monitor_init(NoMonitor *m) { (void)m; }

void *gdk_x11_display_get_xdisplay(void *display);
void *gdk_x11_display_get_xcursor(void *display, void *cursor);
void *gdk_x11_display_get_egl_display(void *display);
unsigned long gdk_x11_surface_get_xid(void *surface);
void gdk_x11_monitor_get_workarea(void *monitor, int *area);
void *gdk_x11_display_get_xdisplay(void *display) { (void)display; return NULL; }
void *gdk_x11_display_get_xcursor(void *display, void *cursor) { (void)display; (void)cursor; return NULL; }
void *gdk_x11_display_get_egl_display(void *display) { (void)display; return NULL; }
unsigned long gdk_x11_surface_get_xid(void *surface) { (void)surface; return 0; }
void gdk_x11_monitor_get_workarea(void *monitor, int *area) { (void)monitor; area[0] = area[1] = area[2] = area[3] = 0; }

typedef struct { int x, y, width, height; } Area;
static int millimetres(void *monitor, const char *name, int height) {
	int (*real)(void *) = (int (*)(void *))dlsym(RTLD_NEXT, name);
	void (*area)(void *, Area *) = (void (*)(void *, Area *))dlsym(RTLD_NEXT, "gdk_monitor_get_geometry");
	int mm = real ? real(monitor) : 0;
	Area a = { 0 };
	if (mm > 0 || !area) return mm;
	area(monitor, &a);
	return (int)((height ? a.height : a.width) * 25.4 / 96 + 0.5);
}
int gdk_monitor_get_width_mm(void *monitor);
int gdk_monitor_get_height_mm(void *monitor);
int gdk_monitor_get_width_mm(void *monitor) { return millimetres(monitor, "gdk_monitor_get_width_mm", 0); }
int gdk_monitor_get_height_mm(void *monitor) { return millimetres(monitor, "gdk_monitor_get_height_mm", 1); }
