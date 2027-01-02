#!/bin/bash
# test.sh NAME COMMAND...: starts a machine with COMMAND, logs in by ssh, looks around, and ends it.  PATIENCE=seconds until the login (300)
#   CUT=1: ends the machine in the middle of its work, as when the power goes; the next test wants it back by itself, with the file it had saved (needs a journal)
#   ./test.sh debootstrap ./run.sh debootstrap      ./test.sh installer ./run.sh installer      ./test.sh net ./3-nfs.sh      ./test.sh desktop ./run.sh desktop
#   ./test.sh live ./live.sh dvd      also stick, uefi: the second entry of its menu, with ssh;   ENTRY=1: the first one, which must let nobody in
set -uo pipefail; cd "$(dirname "$0")"; out=${OUT:-out}; name=$1; command=$2; shift; port=${PORT:-2226}
rm -f "$out/$name.log"; "$@" > "$out/$name.test.log" 2>&1 < /dev/null & run=$!
in_hurd() { LC_ALL=C ssh -i "$out/key" -p "$port" -o BatchMode=yes -o ConnectTimeout=5 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR root@127.0.0.1 "$@"; }
monitor() { for e in ${ENGINE:-docker podman}; do "$e" exec "hurd-start-$(basename "$command" .sh)" sh -c "echo '$1' | socat - unix:/out/$name.monitor" > /dev/null 2>&1 && break; done; }
picture() { monitor "screendump /out/$name.png -f png"; sleep 2; size=$(stat -c %s "$out/$name.png" 2>/dev/null || echo 0); echo "the picture of the screen: $out/$name.png, $size bytes"; [ "$size" -gt 20000 ]; }
# a connection alone proves nothing, QEMU takes it even when no server runs: so the first packet of RDP, and its answer
rdp() { timeout 20 bash -c 'exec 3<> "/dev/tcp/127.0.0.1/$0"; printf "\x03\x00\x00\x13\x0e\xe0\x00\x00\x00\x00\x00\x01\x00\x08\x00\x03\x00\x00\x00" >&3; [ "$(head -c 2 <&3 | od -An -tx1)" = " 03 00" ]' "${RDP:-3388}" 2>/dev/null; }
if [ "$name" = live ]; then      # an image for everybody has no key of ours: in as the user soul, with the password, and sudo
    ask=$(mktemp); printf '#!/bin/sh\necho soul\n' > "$ask"; chmod 700 "$ask"
    in_hurd() { SSH_ASKPASS=$ask SSH_ASKPASS_REQUIRE=force LC_ALL=C ssh -p "$port" -o PreferredAuthentications=password -o NumberOfPasswordPrompts=1 -o ConnectTimeout=5 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR soul@127.0.0.1 \
        "echo soul | sudo -S -p '' env PATH=/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin bash -c $(printf %q "$*")"; }
fi
# whatever happens, no machine is left behind: ask the Hurd to halt, then QEMU to quit
end() {
    [ -n "${cut:-}" ] || in_hurd 'sync; halt' > /dev/null 2>&1; for _ in $(seq ${cut:-30}); do kill -0 $run 2>/dev/null || return 0; sleep 1; done
    [ -n "${cut:-}" ] || echo "the machine did not turn itself off; ended by force"
    monitor quit; wait $run
}
trap end EXIT
t=$SECONDS
says() { { tr -d '\0' < "$out/$name.log"; } 2>/dev/null | grep -aq "$1"; }
if [ "$name" = live ]; then
    rm -f "$out/live.png"; until says "The same, open"; do kill -0 $run 2>/dev/null && [ $((SECONDS - t)) -lt "${PATIENCE:-300}" ] || { echo "no menu"; tail -n 20 "$out/$name.test.log"; exit 1; }; sleep 0.3; done; t=$SECONDS
    if [ "${ENTRY:-2}" = 1 ]; then
        cut=1      # no way in, so no way to halt it
        until says "login:"; do kill -0 $run 2>/dev/null && [ $((SECONDS - t)) -lt "${PATIENCE:-300}" ] || { echo "no login after $((SECONDS - t)) s"; tail -c 1500 "$out/$name.log"; exit 1; }; sleep 1; done
        echo "login on the console after $((SECONDS - t)) s"; sleep 40; picture; ok=$?
        for p in "$port" "${RDP:-3388}"; do [ -z "$(timeout 5 bash -c 'exec 3<> "/dev/tcp/127.0.0.1/$0" && head -c 4 <&3' "$p" 2>/dev/null | tr -d '\0')" ] || { echo "something answers on port $p"; ok=1; }; done
        ! rdp || { echo "an RDP server answers"; ok=1; }
        [ $ok = 0 ] && echo "nobody gets in over the network" && echo "ok: live, first entry"; exit $ok
    fi
    monitor "sendkey down"; monitor "sendkey ret"
fi
until in_hurd true 2>/dev/null; do
    kill -0 $run 2>/dev/null && [ $((SECONDS - t)) -lt "${PATIENCE:-300}" ] || { echo "no login after $((SECONDS - t)) s"; tail -n 20 "$out/$name.test.log"; tail -c 1500 "$out/$name.log"; exit 1; }
    sleep 2
done
echo "login after $((SECONDS - t)) s"
# a name, the packages in order, fresh package lists with a good signature; without a disk also a file on the NFS server, written there and read here
in_hurd 'set -e; uname -srm; [ "$(uname -s)" = GNU ]; echo "$(dpkg -l | grep -c ^ii) packages"; [ -z "$(dpkg --audit)" ]; apt-get check > /dev/null; apt-get -o Acquire::Retries=5 update > /tmp/update 2>&1 || true; if grep -E "^(W|E|Err)" /tmp/update; then exit 1; fi; grep -q "^Reading package lists" /tmp/update; echo "the network works, and apt takes the package lists"; t=$SECONDS; perl -e "select undef, undef, undef, 0.001 for 1 .. 1000"; echo "1000 sleeps of 1 ms took $((SECONDS - t)) s"'; ok=$?
if [ "$name" = net ] && [ $ok = 0 ]; then word="hello $RANDOM"; in_hurd "echo $word > /work/from-the-hurd" && [ "$(cat "$out/work/from-the-hurd")" = "$word" ] && echo "the file on NFS arrived"; ok=$?; fi
if [ -e "$out/$name.cut" ] && [ $ok = 0 ]; then
    in_hurd '[ "$(cat /root/saved)" = "$(seq 20000 | cksum)" ] && seq 20000 | cmp - /root/saved.data && rm -r /root/saved /root/saved.data /root/busy' && echo "back by itself after the cut, the saved file is whole"; ok=$?; rm "$out/$name.cut"
fi
if [ -n "${CUT:-}" ] && [ $ok = 0 ]; then      # files saved with sync, then thousands made and deleted while the machine is cut off
    in_hurd 'seq 20000 > /root/saved.data; seq 20000 | cksum > /root/saved; mkdir -p /root/busy; sync
        nohup sh -c "i=0; while :; do i=\$((i + 1)); mkdir /root/busy/\$i; echo \$i > /root/busy/\$i/a; echo \$i > /root/busy/\$i/b; rm /root/busy/\$i/a; done" > /dev/null 2>&1 < /dev/null &
        sleep 8; n=$(ls /root/busy | wc -l); echo "cut off while it makes files, $n folders so far"; [ "$n" -gt 20 ]'; ok=$?
    cut=1; touch "$out/$name.cut"
fi
# the desktop on the screen: it starts locked, as the user soul, and the machine's screen shows more than a black field; the picture stays in OUT
if [[ $name =~ ^(desktop|live)$ ]] && [ $ok = 0 ]; then
    # the brackets: else the pattern finds the shell that asks
    for _ in $(seq 60); do in_hurd 'soul-screen state > /dev/null && pgrep -f "/opt/soul/[d]ock.py" > /dev/null' && break; sleep 2; done; sleep 10
    in_hurd 'soul-screen state && pgrep -f "/opt/soul/[d]ock.py" > /dev/null && echo "the dock runs" && pgrep -f "/opt/soul/[l]ock.py" > /dev/null && echo "it is locked"'; ok=$?
    [ $ok = 0 ] || in_hurd 'tail -20 /var/log/soul-screen.log'
    picture || ok=1
    # the person's own desktop: it runs as the user soul, the server too, the port answers; the sound system runs
    in_hurd 'for i in $(seq 40); do [ "$(soul-rdp state | grep -c " runs$")" = 2 ] && break; sleep 2; done; soul-rdp state; ps -eo user,args | grep -E "^ *soul .*(compositor.py|wireplumber|freerdp-shadow-cli)" | wc -l | grep -qx "[3-9]"' && echo "the desktop and the server of the user soul run" || {
        ok=1; in_hurd 'for f in /var/log/soul-rdp.log /home/soul/.soul-desktop.log /home/soul/.soul-rdp.log; do echo "--- $f"; tail -40 $f; done; ls -la /run/user /run/user/*; ps -eo pid,user,etime,args | tail -40; uptime; vmstat'; }
    # of the desktop on the screen only its starter and the server of the card are root's
    in_hurd 'pid=$(cat /run/user/$(id -u soul)/soul/pid); ps -eo pid,user,args | grep -qE "^ *$pid +soul .*/opt/soul/compositor.py"' && echo "the desktop on the screen is the user soul's" || ok=1
    in_hurd 'ps -eo user,args | grep -E "^ *root +([^ ]*python3 [^ ]*/opt/soul/|dbus-run-session|dbus-daemon .*--session|[^ ]*foot|[^ ]*freerdp-shadow)"' && { echo "this runs as root"; ok=1; } || echo "no program of the desktop runs as root"
    rdp && echo "the RDP server answers" || { echo "no answer of an RDP server"; ok=1; }
fi
[ $ok = 0 ] && echo "ok: $name"; exit $ok
