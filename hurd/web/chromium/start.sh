#!/bin/bash
# sshd for the user "web" only, with the key given in AUTHORIZED_KEY. It listens on port 2222 in the container.
set -e
install -m600 -o web -g web <(echo "${AUTHORIZED_KEY:?a public key}") /home/web/.ssh/authorized_keys
install -d -m700 -o web -g web /run/web      # a login by systemd would make it; waypipe puts its socket there
ssh-keygen -A > /dev/null
exec /usr/sbin/sshd -D -e -p 2222 -o AllowUsers=web -o PasswordAuthentication=no -o KbdInteractiveAuthentication=no -o PermitRootLogin=no \
    -o AllowStreamLocalForwarding=yes -o StreamLocalBindUnlink=yes -o X11Forwarding=no -o UsePAM=no -o SetEnv=XDG_RUNTIME_DIR=/run/web
