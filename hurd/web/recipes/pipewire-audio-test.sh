#!/bin/bash
# PipeWire's first sound on the Hurd: a tone goes pw-play -> a sink without hardware -> its monitor -> pw-record, and the recording is compared
# with the tone. Without a session manager nobody links the parts, so pw-link does. Run it where the daemon's XDG_RUNTIME_DIR is set.
set -e
d=${1:-$(mktemp -d)}; mkdir -p "$d"; cd "$d"; pids=
trap 'kill $pids 2> /dev/null || true' EXIT
ports='adapter.auto-port-config = { mode = dsp monitor = true position = preserve }'
# two different whole-number melodies, left and right, that never repeat within a second: a lost or doubled block shows
python3 - <<'P'
import wave, array, math
w = wave.open("tone.wav", "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000)
a = array.array("h")
for i in range(48000 * 3):
    a.append(int(12000 * math.sin(i * i / 9e6) + i % 997)); a.append(int(9000 * math.sin(i / 17) - i % 1009))
w.writeframes(a.tobytes())
P
pw-cli -m create-node adapter "{ factory.name = support.null-audio-sink node.name = null-sink media.class = Audio/Sink audio.position = [ FL FR ] $ports }" > cli.log 2>&1 < <(sleep 60) & pids="$pids $!"
sleep 2
pw-record -P "{ node.name = rec $ports }" --rate 48000 --channels 2 --format s16 rec.wav > rec.log 2>&1 & rec=$!; pids="$pids $rec"
pw-play -P "{ node.name = play $ports }" tone.wav > play.log 2>&1 & play=$!; pids="$pids $play"
sleep 2; pw-link -o; pw-link -i
for c in FL FR; do pw-link null-sink:monitor_$c rec:input_$c; done
pw-link play null-sink         # both channels in one call, or the second one misses the start
pw-link -l
time wait $play
sleep 1; kill -INT $rec; wait $rec || true
python3 - <<'P'
import wave, array, sys
def read(n):
    w = wave.open(n); a = array.array("h"); a.frombytes(w.readframes(w.getnframes())); return a
t, r = read("tone.wav"), read("rec.wav")
key = t[2000:2064].tobytes(); at = r.tobytes().find(key)
if at < 0: sys.exit(f"the tone is not in the recording ({len(r) // 2} frames, loudest {max(map(abs, r), default=0)})")
at = at // 2 - 2000; n = min(len(t), len(r) - at); start = max(0, -at)
wrong = [i for i in range(start, n) if t[i] != r[i + at]]
print(f"recorded {len(r) // 2} frames; the tone starts at frame {at // 2}; of its {len(t) // 2} frames {(n - start) // 2} are there,"
      f" {len(wrong)} samples differ" + (f", the first at {wrong[0] // 2}, by at most {max(abs(t[i] - r[i + at]) for i in wrong)}" if wrong else ""))
P
