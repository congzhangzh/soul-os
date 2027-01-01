#!/bin/bash
# The session inside the container: message bus, sound, Soul, then the way in from a browser. When Soul or the way in
# ends, the container ends.
set -euo pipefail
rm -rf "${XDG_RUNTIME_DIR:?}"/*           # left from before a restart: nothing of it runs any more
logs=$XDG_RUNTIME_DIR/logs; mkdir -p "$logs"

export DBUS_SESSION_BUS_ADDRESS=unix:path=$XDG_RUNTIME_DIR/bus
dbus-daemon --session --address="$DBUS_SESSION_BUS_ADDRESS" --fork --nopidfile
for part in pipewire wireplumber pipewire-pulse; do "$part" > "$logs/$part.log" 2>&1 & done

soul desktop & soul=$!
state=$XDG_RUNTIME_DIR/soul-desktop
for _ in $(seq 150); do [ -s "$state/pid" ] && break; kill -0 $soul || exit 1; sleep 0.1; done
WAYLAND_DISPLAY=$(cat "$state/display"); export WAYLAND_DISPLAY

# Any web page open on the host may try 127.0.0.1, so the address carries a secret word; it stays the same in your home.
secret=$HOME/.config/soul-os/token; mkdir -p "${secret%/*}"
[ -s "$secret" ] || (umask 077; python3 -c 'import secrets; print(secrets.token_urlsafe(24))' > "$secret")
word=$(cat "$secret")
(umask 077; echo "$word: 127.0.0.1:5900" > "$XDG_RUNTIME_DIR/door")
wayvnc 127.0.0.1 5900 > "$logs/wayvnc.log" 2>&1 & vnc=$!
websockify --web /usr/share/novnc --token-plugin TokenFile --token-source "$XDG_RUNTIME_DIR/door" 0.0.0.0:6080 \
    > "$logs/websockify.log" 2>&1 & web=$!

echo "Soul OS is up. Open: http://127.0.0.1:${SOUL_OS_PORT:-6080}/vnc.html?autoconnect=1&resize=remote&path=websockify%3Ftoken%3D$word"
trap 'kill $soul $vnc $web 2>/dev/null' TERM INT
wait -n $soul $vnc $web
