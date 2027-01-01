#!/bin/bash
# run.sh ADDRESS[,ADDRESS...]: start the container; its session manager answers on port 13388 of these addresses only.
# Nobody can log in without a password: the first start makes one and keeps it in ~/.config/soul-os/rdp-password.
set -euo pipefail
[ -n "${1:-}" ] || { sed -n '2,3s/^# //p' "$0" >&2; exit 2; }
port=${SOUL_OS_RDP_PORT:-13388} secret=$HOME/.config/soul-os/rdp-password
mkdir -p "${secret%/*}"
[ -s "$secret" ] || (umask 077; python3 -c 'import secrets; print(secrets.token_urlsafe(12), end="")' > "$secret")
podman secret exists soul-os-rdp-password || podman secret create soul-os-rdp-password "$secret" > /dev/null
publish=(); for a in ${1//,/ }; do publish+=(-p "$a:$port:13388/tcp"); done
podman run -d --name soul-os-rdp --hostname soul-os --systemd=always --shm-size 1g \
    --secret soul-os-rdp-password,target=/etc/soul-os-password,mode=0400 -v soul-os-rdp-home:/home/soul "${publish[@]}" soul-os-rdp:dev
echo "Log in with an RDP program: ${1%%,*}:$port, user soul, the password is in $secret"
