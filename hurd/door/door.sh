#!/bin/bash
# In the container: an X screen of the machine's size that only this container has, a VNC viewer over all of it, and the RDP kit's server
# that shares it. As root it sets the password, then everything runs as soul; only soul may log in.
set -euo pipefail
if [ "$(id -u)" = 0 ]; then
    printf 'soul:%s\n' "$(cat /etc/soul-os-password)" | chpasswd
    install -d -o soul -g soul -m 700 /run/user/1000; install -d -m 1777 /tmp/.X11-unix
    exec setpriv --reuid soul --regid soul --init-groups env -i PATH="$PATH" LANG=C.UTF-8 HOME=/home/soul USER=soul XDG_RUNTIME_DIR=/run/user/1000 \
        SIZE="${SIZE:-1280x800}" bash "$0"
fi
export DISPLAY=:9 XAUTHORITY=$XDG_RUNTIME_DIR/xauth
xauth -q add :9 . "$(head -c 16 /dev/urandom | od -An -tx1 | tr -d ' \n')"
# Four lines taller than the machine: a viewer that fills a screen without a window manager shows nothing (TigerVNC 1.15)
Xvfb :9 -screen 0 "${SIZE%x*}x$((${SIZE#*x} + 4))x24" -nolisten tcp -nolisten local -auth "$XAUTHORITY" & x=$!
for _ in $(seq 50); do [ -S /tmp/.X11-unix/X9 ] && break; sleep 0.1; done
# every key belongs to the machine, none to the viewer (TigerVNC 1.16 has another option for it than 1.15)
keys=-MenuKey=; if (xtigervncviewer --help 2>&1 || true) | grep -q ShortcutModifiers; then keys=-ShortcutModifiers=; fi
# the machine may come and go: the viewer tries again
while kill -0 $x 2>/dev/null; do
    xtigervncviewer -geometry="$SIZE+0+0" -RemoteResize=0 "$keys" -AlertOnFatalError=0 -ReconnectOnError=0 -SecurityTypes=None \
        -PreferredEncoding=Raw -Shared 127.0.0.1::5926 || true; sleep 2
done &
exec /opt/freerdp-host/bin/freerdp-shadow-cli /subsystem:x11 /port:23388 /sec:tls -sec-nla /gfx-av1 /gfx-av2 /log-level:INFO
