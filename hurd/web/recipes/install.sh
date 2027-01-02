#!/bin/bash
# Put the browser, PipeWire's settings and the way to a Linux machine's Chromium in place. Run as root on the Hurd, in this folder's parent:
#   bash recipes/install.sh
# Before it: our Wayland, epoll-shim and GTK 4 in /usr/local; for the sound build-pipewire.sh and build-wireplumber.sh, for Chromium
# build-waypipe.sh, each followed by "ninja -C b install". After it: start the desktop again, its dock reads icons only at its start.
set -e
export LC_ALL=C.UTF-8 DEBIAN_FRONTEND=noninteractive
cd "$(dirname "$0")/.."
apt-get install -y -o Acquire::Retries=10 --no-install-recommends gir1.2-webkit-6.0 python3-gi ca-certificates gcc pkg-config libglib2.0-dev
p=${PREFIX:-/usr/local}
install -D -m755 browser/soul-web "$p/bin/soul-web"
install -d "$p/lib"
gcc -O2 -Wall -shared -fPIC -o "$p/lib/libgdk-no-x11.so" browser/gdk-no-x11.c $(pkg-config --cflags --libs gobject-2.0)
install -D -m644 browser/org.soulos.Web.desktop "$p/share/applications/org.soulos.Web.desktop"
install -D -m644 browser/org.soulos.Web.svg "$p/share/icons/hicolor/scalable/apps/org.soulos.Web.svg"
install -D -m755 pipewire/pipewire-session "$p/bin/pipewire-session"
install -D -m644 pipewire/10-hurd.conf "$p/share/pipewire/pipewire.conf.d/10-hurd.conf"
install -D -m755 chromium/far-chromium "$p/bin/far-chromium"
ln -sf far-chromium "$p/bin/far-firefox"
for b in chromium firefox; do install -D -m644 chromium/$b.desktop "$p/share/applications/$b.desktop"; done
echo "in place under $p"
