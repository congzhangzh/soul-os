#!/bin/bash
# PipeWire and WirePlumber as programs use them, nobody links anything by hand:
#   sound: pw-play plays a tone to the sink without hardware, pw-record records that sink; the recording is compared with the tone
#   video: PipeWire's example video-src sends pictures, frames (frames.c, linked with libpipewire-0.3) takes and counts them
# Run in the session where "pipewire-session start" was run:   pipewire-auto-test.sh [PIPEWIRE'S SOURCE FOLDER]
here=$(cd "$(dirname "$0")/.." && pwd); src=${1:-}
export LC_ALL=C.UTF-8 LD_LIBRARY_PATH=/usr/local/lib PKG_CONFIG_PATH=/usr/local/lib/pkgconfig
d=$(mktemp -d); cd "$d" || exit 1; trap 'kill $(jobs -p) 2> /dev/null; rm -rf "$d"' EXIT
python3 - <<'P'
import wave, array, math
w = wave.open("tone.wav", "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000)
a = array.array("h")
for i in range(48000 * 3):
    a.append(int(12000 * math.sin(i * i / 9e6) + i % 997)); a.append(int(9000 * math.sin(i / 17) - i % 1009))
w.writeframes(a.tobytes())
P
pw-record -P '{ stream.capture.sink = true }' --rate 48000 --channels 2 --format s16 rec.wav & r=$!
sleep 3; pw-play tone.wav; sleep 1; kill -INT $r; wait $r
python3 - <<'P'
import wave, array, sys
def read(n):
    w = wave.open(n); a = array.array("h"); a.frombytes(w.readframes(w.getnframes())); return a
t, r = read("tone.wav"), read("rec.wav")
at = r.tobytes().find(t[2000:2064].tobytes())
if at < 0: sys.exit(f"SOUND BAD: the tone is not in the recording ({len(r) // 2} frames)")
at = at // 2 - 2000; n = min(len(t), len(r) - at); start = max(0, -at)
wrong = sum(t[i] != r[i + at] for i in range(start, n))
print(f"sound: of {len(t) // 2} frames {(n - start) // 2} came back, {wrong} samples differ")
P
gcc -O2 -o frames "$here/pipewire/frames.c" $(pkg-config --cflags --libs libpipewire-0.3) 2> cc.log || { cat cc.log; exit 1; }
[ -n "$src" ] || { echo "video: not tested, no source folder given"; exit; }
timeout 20 "$src/b/src/examples/video-src" > /dev/null 2>&1 & sleep 2; timeout 15 ./frames 6
