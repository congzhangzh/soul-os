#!/bin/bash
# Starts a tinc network on the Hurd: ./start-tinc.sh NETNAME     (configuration in /etc/tinc/NETNAME)
# Stop it with: tinc -n NETNAME stop
# Without a tinc-up script in the configuration, or with the empty one of "tinc init", it writes one: ADDRESS=192.0.2.2 NETWORK=192.0.2.0/24 ./start-tinc.sh NETNAME
set -euo pipefail
export LC_ALL=C PATH=/usr/local/sbin:/usr/sbin:/sbin:$PATH
net=${1:?the name of the network, a folder in /etc/tinc}; conf=/etc/tinc/$net
[ -r "$conf/tinc.conf" ] || { echo "no $conf/tinc.conf" >&2; exit 1; }
if [ ! -e "$conf/tinc-up" ] || grep -q "Unconfigured tinc-up" "$conf/tinc-up"; then   # none, or the empty one of "tinc init"
    : "${ADDRESS:?the address of this node, as in ADDRESS=192.0.2.2}" "${NETWORK:?the network behind the tunnel, as in NETWORK=192.0.2.0/24}"
    cat > "$conf/tinc-up" <<UP
#!/bin/sh
# tincd has already made the interface. pfinet gives it a /32; the network needs its own route.
fsysopts /servers/socket/2 --interface=\$INTERFACE --address=$ADDRESS
hurd-route add $NETWORK \$INTERFACE
UP
    chmod 755 "$conf/tinc-up"
fi
mkdir -p /var/run /var/log
tincd -n "$net" -d1 --logfile="/var/log/tinc.$net.log"
# up to ten seconds for the first other node
for _ in 1 2 3 4 5 6 7 8 9 10; do [ "$(tinc -n "$net" dump reachable nodes 2>/dev/null | wc -l)" -gt 1 ] && break; sleep 1; done
tinc -n "$net" dump reachable nodes
