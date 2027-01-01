/* Soul's core without X11: what it calls of wlroots' Xwayland part does nothing here. wlr_xwayland_create says there is none,
 * so the core never has an X11 window and never comes to the others. */
#include <stddef.h>
void *wlr_xwayland_create(void *display, void *compositor, int lazy) { return NULL; }
#define NOTHING(name) void name(void) {}
NOTHING(wlr_xwayland_destroy)
NOTHING(wlr_xwayland_set_cursor)
NOTHING(wlr_xwayland_set_seat)
NOTHING(wlr_xwayland_surface_activate)
NOTHING(wlr_xwayland_surface_close)
NOTHING(wlr_xwayland_surface_configure)
NOTHING(wlr_xwayland_surface_restack)
NOTHING(wlr_xwayland_surface_set_fullscreen)
NOTHING(wlr_xwayland_surface_set_maximized)
NOTHING(wlr_xwayland_surface_set_minimized)
void *wlr_xwayland_get_xwm_connection(void *x) { return NULL; }
int wlr_xwayland_surface_has_window_type(void *surface, int type) { return 0; }
