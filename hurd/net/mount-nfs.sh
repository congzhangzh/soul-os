#!/bin/bash
# Mounts an NFS export over TCP on the Hurd: ./mount-nfs.sh SERVER:/PATH FOLDER [OPTION...]
#   ./mount-nfs.sh 192.0.2.10:/srv/data /mnt/data
# Options go to the client (/usr/local/libexec/nfs --help), e.g. --soft=3 or, for a server without portmapper,
# --mount-port=20048 --nfs-port=2049. Unmount with: settrans -fg FOLDER
set -euo pipefail
export LC_ALL=C
what=${1:?SERVER:/PATH}; where=${2:?FOLDER}; shift 2
mkdir -p "$where"; log=$(mktemp)
# The client keeps running and would hold this terminal open, so its words go to a file.
settrans -a "$where" /usr/local/libexec/nfs --tcp --nfs-program=3 "$@" "$what" > "$log" 2>&1 < /dev/null || { cat "$log" >&2; rm -f "$log"; exit 1; }
rm -f "$log"; df -h "$where"
