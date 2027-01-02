#!/bin/sh
# build.sh FOLDER: uv for the Hurd, built in the Hurd. Needs 3 GB in FOLDER, 2 GB of memory for each of the JOBS, and
#   apt install git rustc cargo cmake patch
# The program: FOLDER/target/release/uv. FOLDER/uv and FOLDER/vendor are fetched if they are not there.
set -eu
here=$(cd "$(dirname "$0")" && pwd); v=0.14.0; mkdir -p "$1"; cd "$1"; top=$PWD
[ -d uv ] || git clone -q --depth 1 -b $v https://github.com/astral-sh/uv uv
rm -f uv/rust-toolchain.toml          # it asks for rustup, which has nothing for the Hurd
[ -d vendor ] || (cd uv && cargo vendor --locked ../vendor > /dev/null)
if [ ! -e patched ]; then
  patch -s -p1 -d uv < "$here/../patches/uv-$v-hurd.patch"
  for c in cap-primitives-4.0.3 aws-lc-sys-0.47.0; do
    d=vendor/${c%-*}; patch -s -p1 -d "$d" < "$here/../patches/$c-hurd.patch"
    # cargo compares each file with a list of checksums: the list of a changed library becomes empty
    python3 -c 'import json, sys; p = sys.argv[1]; j = json.load(open(p, encoding="utf-8")); j["files"] = {}; json.dump(j, open(p, "w", encoding="utf-8"))' "$d/.cargo-checksum.json"
  done
  touch patched
fi
mkdir -p .cargo
printf '[source.crates-io]\nreplace-with = "vendored-sources"\n[source.vendored-sources]\ndirectory = "%s/vendor"\n' "$top" > .cargo/config.toml
# the library's own source of random numbers does not know the Hurd; it uses the system's then
export AWS_LC_SYS_NO_JITTER_ENTROPY=1 CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_DEBUG=0 CARGO_TARGET_DIR="$top/target"
cd uv && exec cargo build --offline --release -p uv --bin uv -j "${JOBS:-2}"
