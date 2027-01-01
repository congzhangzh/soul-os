#!/bin/bash
# On the Linux machine, as a normal user with podman:  run-linux-side.sh "the public key of the Hurd's user"  [PORT]
# sshd is on 127.0.0.1 only: a virtual machine on this computer reaches it at its host's address. For a Hurd on another computer
# set LISTEN to an address of a private network. On the Hurd, ~/.ssh/config then says:
#   Host far
#     HostName 192.0.2.1
#     Port 22442
#     User web
#     IdentityFile ~/.ssh/id_far
set -e
cd "$(dirname "$0")"
# waypipe's source is not kept here: the tag v0.10.6, packed the way the Containerfile wants it
[ -s waypipe-0.10.6.tgz ] || { t=$(mktemp -d); git -c advice.detachedHead=false clone -q --depth 1 -b v0.10.6 https://gitlab.freedesktop.org/mstoeckl/waypipe.git "$t/waypipe"
    git -C "$t/waypipe" archive --prefix=waypipe-0.10.6/ -o "$PWD/waypipe-0.10.6.tgz" HEAD; rm -rf "$t"; }
podman build ${BASE:+--build-arg BASE="$BASE"} -t hurd-chromium:dev .
podman run -d --name hurd-chromium --restart=unless-stopped --shm-size=1g -p "${LISTEN:-127.0.0.1}:${2:-22442}:2222" -e AUTHORIZED_KEY="${1:?the public key}" hurd-chromium:dev
