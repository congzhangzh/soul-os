#!/bin/bash
# build.sh SOUL: in the Hurd, build Soul's core in SOUL, the source of soul-desktop with our patch. It needs wlroots from
# here (README.md), libxcb-icccm4-dev and libxcb-ewmh-dev. WLROOTS is wlroots' source: its headers about Xwayland are
# not installed when it is built without X11.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); cd "$1"; export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig; mkdir -p out/x/wlr
cp -r "${WLROOTS:?the source of wlroots}"/include/wlr/xwayland* out/x/wlr/
X=$(pkg-config --variable=pkgdatadir wayland-protocols)
I=$X/unstable/keyboard-shortcuts-inhibit/keyboard-shortcuts-inhibit-unstable-v1.xml
wayland-scanner client-header "$X/stable/xdg-shell/xdg-shell.xml" out/xdg-shell-client-protocol.h
wayland-scanner private-code "$X/stable/xdg-shell/xdg-shell.xml" out/a.c
wayland-scanner client-header "$I" out/keyboard-shortcuts-inhibit-client-protocol.h
wayland-scanner private-code "$I" out/b.c
wayland-scanner server-header protocol/wlr-layer-shell-unstable-v1.xml out/wlr-layer-shell-unstable-v1-protocol.h
wayland-scanner server-header protocol/gtk-shell.xml out/gtk-shell-protocol.h
wayland-scanner private-code protocol/gtk-shell.xml out/c.c
# shellcheck disable=SC2046
gcc -g -O2 -Wall -Wno-unused-parameter -shared -fPIC -o libsoul.so core.c "$here/xwayland-none.c" out/[abc].c -Iout -Iout/x \
    $(pkg-config --cflags --libs wlroots-0.20 wayland-server wayland-client xkbcommon pixman-1 xcb) -Wl,-rpath,/usr/local/lib -Wl,--no-undefined
