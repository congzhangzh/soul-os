#!/bin/bash
# sound-blocks.sh: PipeWire with blocks of 1024, 512, 256 and 128 frames, on an idle and on a busy machine: does each sample come back, and how
# often was somebody late (pw-top's ERR). As root; PipeWire and our 10-hurd.conf installed. Q="512 256" chooses the sizes; it takes about a minute.
# The size is forced: pw-play alone asks for 100 ms and gets blocks of 2048, whatever the configuration says.
export LC_ALL=C.UTF-8 XDG_RUNTIME_DIR=/tmp/run LD_LIBRARY_PATH=/usr/local/lib; c=/usr/local/share/pipewire/pipewire.conf.d/10-hurd.conf
d=$(mktemp -d); cp $c $d/10-hurd.conf; cd $d; cat > cmp.py <<'P'
import wave, array, sys
def read(n):
    w = wave.open(n); a = array.array("h"); a.frombytes(w.readframes(w.getnframes())); return a
t, r = read("tone.wav"), read("rec.wav")
at = r.tobytes().find(t[2000:2064].tobytes())
if at < 0: sys.exit(f"the tone is not in the recording ({len(r)//2} frames)")
at = at // 2 - 2000; n = min(len(t), len(r) - at); s = max(0, -at); w = [i // 2 for i in range(s, n) if t[i] != r[i + at]]
print(f"{(n-s)//2} of {len(t)//2} frames, {len(w)} samples differ" + (f", frames {w[0]} to {w[-1]}" if w else ""))
P
python3 - <<'P'
import wave, array, math
w = wave.open("tone.wav", "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000)
a = array.array("h")
for i in range(48000 * 3):
    a.append(int(12000 * math.sin(i * i / 9e6) + i % 997)); a.append(int(9000 * math.sin(i / 17) - i % 1009))
w.writeframes(a.tobytes())
P
sed "s/1024$/64/" $d/10-hurd.conf > $c; pipewire-session stop; sleep 1; pipewire-session start
for q in ${Q:-1024 512 256 128}; do pw-metadata -n settings 0 clock.force-quantum $q > /dev/null 2>&1; for load in idle busy; do hog=; [ $load = busy ] && { sh -c 'while :; do :; done' & hog=$!; }
  pw-record --latency=$q -P '{ stream.capture.sink = true }' --rate 48000 --channels 2 --format s16 rec.wav 2>/dev/null & r=$!; sleep 2; pw-play --latency=$q tone.wav & p=$!; sleep 1
  timeout 4 pw-top -b -n 2 > top.txt 2>&1; wait $p; sleep 1; kill -INT $r; wait $r; [ -z "$hog" ] || kill $hog
  echo "$q $load: $(python3 cmp.py 2>&1) | $(tail -4 top.txt | awk '/hardware/{printf "block %s, late: sink %s ",$3,$9} /pw-record/{printf "rec %s ",$9} /pw-play/{printf "play %s",$9}')"; done; done; cp $d/10-hurd.conf $c; pipewire-session stop
