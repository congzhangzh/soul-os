#!/bin/bash
# run.sh ADDRESS[,ADDRESS...]: RDP on port 23388 of these addresses shows the screen that QEMU offers as VNC on 127.0.0.1:5926.
# The user is soul, the password the one that rdp/run.sh made (~/.config/soul-os/rdp-password). Build the image of rdp/ first.
set -euo pipefail
[ -n "${1:-}" ] || { sed -n '2,3s/^# //p' "$0" >&2; exit 2; }
cd "$(dirname "$0")"; publish=(); for a in ${1//,/ }; do publish+=(-p "$a:${SOUL_OS_DOOR_PORT:-23388}:23388/tcp"); done
podman build -q -t soul-os-door:dev ${SOUL_OS_RDP_IMAGE:+--build-arg BASE=$SOUL_OS_RDP_IMAGE} . > /dev/null
# -T: of this computer's own ports the container reaches this one, the machine's screen
podman run -d --name soul-os-door --network pasta:-T,5926 --secret soul-os-rdp-password,target=/etc/soul-os-password,mode=0400 "${publish[@]}" soul-os-door:dev
