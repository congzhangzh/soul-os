#!/bin/bash
# Is the running container a working desktop? From the project's folder, after 'docker compose up -d':
#   test/smoke.sh [folder for the pictures]
# It opens a terminal and Chromium in that desktop. The checks that need nothing from each other run at the same time.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
out=${1:-$HOME/scratch/soul-os/$(date +%Y%m%d-%H%M%S)}; mkdir -p "$out"; res=$(mktemp -d); trap 'rm -rf "$res"' EXIT
port=${SOUL_OS_PORT:-6080}
d() { docker compose exec -T desktop bash -c 'export DBUS_SESSION_BUS_ADDRESS=unix:path=$XDG_RUNTIME_DIR/bus SOUL_STATE=$XDG_RUNTIME_DIR/soul-desktop; export WAYLAND_DISPLAY=$(cat $SOUL_STATE/display) XDG_CURRENT_DESKTOP=Soul:wlroots; '"$1"; }
within() { local n=$1; shift; for _ in $(seq $((n * 2))); do "$@" >/dev/null 2>&1 && return 0; sleep 0.5; done; return 1; }
check() { local what=$1 log; log=$(mktemp -p "$res"); shift; if "$@" > "$log" 2>&1; then echo "PASS $what"; else echo "FAIL $what"; tail -5 "$log" | sed 's/^/     /'; touch "$res/failed"; fi; }

up() { within 20 d 'soul ask "{\"do\":\"windows\"}" | grep -q "^\["'; }
parts() { within 10 d '[ $(pgrep -fc "(dock|circle|messages)\.py") -ge 3 ]'; }
typing() { d 'rm -f ~/typed; setsid foot -e sh -c "read l; echo \$l > ~/typed; sleep 20" >/dev/null 2>&1 &'; sleep 2
           d 'soul key "hello soul os"; soul key -k Return'; within 5 d 'grep -qx "hello soul os" ~/typed'; }
sound() { within 10 d 'pw-cli info 0 > /dev/null && pw-dump | grep "wireplumber" > /dev/null'; }
portal() { d 'gdbus introspect --session --dest org.freedesktop.portal.Desktop --object-path /org/freedesktop/portal/desktop | tee /dev/stderr | grep -q "interface org.freedesktop.portal.ScreenCast" '; }
filechooser() { d 'gdbus introspect --session --dest org.freedesktop.portal.Desktop --object-path /org/freedesktop/portal/desktop | grep -q "interface org.freedesktop.portal.FileChooser"'; }
page() { curl -sf "http://127.0.0.1:$port/vnc.html" | grep -i novnc > /dev/null; }      # not grep -q: it stops reading, and curl calls that an error
web() { within 10 page; }
ws() { curl -s -m 3 -o /dev/null -w '%{http_code}' --http1.1 -H 'Connection: Upgrade' -H 'Upgrade: websocket' -H 'Sec-WebSocket-Version: 13' \
       -H 'Sec-WebSocket-Protocol: binary' -H "Sec-WebSocket-Key: $(head -c 16 /dev/urandom | base64)" "http://127.0.0.1:$port/websockify?token=$1"; }
door() { [ "$(ws "$(d 'cat ~/.config/soul-os/token')")" = 101 ]; }
locked() { [ "$(ws wrong)" != 101 ]; }
chromium() { d 'echo "<meta charset=utf-8><title>soul-os-page</title><h1>Chromium in Soul OS</h1><p>中文 日本語 français</p><input autofocus size=40 oninput=\"document.title=this.value\">" > ~/page.html
                setsid chromium --no-first-run --user-data-dir=$HOME/tmp-chromium file://$HOME/page.html > ~/chromium.log 2>&1 &'
             within 20 d 'soul ask "{\"do\":\"windows\"}" | grep -q soul-os-page'; }
# it once crashed a second after its window opened, without a keyboard: so it must still be there later, and take keys
stays() { sleep 6; d 'soul key "typed in chromium"'; within 5 d 'soul ask "{\"do\":\"windows\"}" | grep -q "typed in chromium"'; }
nox() { d '! command -v Xwayland && ! command -v Xorg && ! ls /tmp/.X11-unix/* 2>/dev/null && [ -z "$(pgrep -i xwayland)" ]'; }
sandbox() { within 20 d 'for p in $(pgrep -f "type=renderer"); do [ "$(readlink /proc/$p/ns/user)" != "$(readlink /proc/self/ns/user)" ] && grep -q "Seccomp:.2" /proc/$p/status && exit 0; done; exit 1'; }

check "Soul answers" up
check "dock, circle and messages run" parts &
check "sound: PipeWire and WirePlumber" sound &
check "portal: screen sharing" portal &
check "portal: choosing a file" filechooser &
check "the page for your browser" web &
check "the door opens with the secret word" door &
check "and stays shut without it" locked &
wait
check "no X server: Wayland only" nox
check "typing reaches a terminal" typing
check "Chromium shows a page" chromium
check "Chromium stays, and typing reaches its page" stays
check "Chromium's sandbox is on" sandbox
sleep 1; d 'soul shot ~/shot.png && cat ~/shot.png' > "$out/desktop.png"; d 'tail -20 ~/chromium.log' > "$out/chromium.log"
d 'pkill -f tmp-chromium; rm -rf ~/tmp-chromium ~/page.html ~/typed ~/shot.png ~/chromium.log'
echo "pictures: $out"
[ ! -e "$res/failed" ]
