#!/bin/bash
# Starts a finished disk: ./run.sh NAME        (out/NAME.qcow2; ssh on port 2226 of this computer only)
#   ssh -i out/key -p 2226 root@127.0.0.1       PORT=... MEM=4G are yours to choose; end it with "halt" inside or Ctrl+C here
. "$(dirname "$0")/tools.sh"
name=${1:?which disk? one of: $(cd $OUT; ls ./*.qcow2 2>/dev/null | sed 's#./##; s/.qcow2//' | tr '\n' ' ')}
echo "ssh -i out/key -p $PORT root@127.0.0.1"
screen=(); [ "$name" != desktop ] || { screen=(-vnc "127.0.0.1:${VNC:-0}"); echo "the desktop: a VNC viewer on 127.0.0.1:$((5900 + ${VNC:-0})), of this computer only"; }
machine "$name" "${screen[@]}" -drive "file=$OUT/$name.qcow2,format=qcow2" -nic "user,model=e1000,hostfwd=tcp:127.0.0.1:$PORT-:22"
