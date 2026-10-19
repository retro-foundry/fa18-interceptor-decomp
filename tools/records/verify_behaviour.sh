#!/bin/sh
# Run the pre-conversion game and this tree's game headless on the same
# scenarios and compare everything they write, byte for byte: the final RAM
# dump, the last frame, the audio, the status JSON and the per-iteration flight
# trace. A compile, a test run and an object-code comparison all passed while a
# pre-decrement was silently lost, and this is the check that caught it.
#
#   tools/records/verify_behaviour.sh --adf PATH [--base REV] [--work DIR]
#
# PATH is the game disk image (read only). Needs cmake and the native build's
# dependencies.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
base=7053de2
adf=
work=

while [ $# -gt 0 ]; do
    case "$1" in
        --adf) adf=$2; shift 2 ;;
        --base) base=$2; shift 2 ;;
        --work) work=$2; shift 2 ;;
        *) echo "usage: $0 --adf PATH [--base REV] [--work DIR]" >&2; exit 2 ;;
    esac
done
[ -n "$adf" ] && [ -f "$adf" ] || { echo "--adf must name the disk image" >&2; exit 2; }
adf=$(cd "$(dirname "$adf")" && pwd)/$(basename "$adf")
[ -n "$work" ] || work=$(mktemp -d)
mkdir -p "$work"
tree=$work/base-tree

cleanup() {
    git -C "$repo" worktree remove --force "$tree" 2>/dev/null || true
    git -C "$repo" worktree prune
}
trap cleanup EXIT

git -C "$repo" worktree add --detach "$tree" "$base" > /dev/null

build() { # source dir, build dir
    cmake -S "$1" -B "$2" -DCMAKE_BUILD_TYPE=Release > /dev/null
    cmake --build "$2" --target fa18_native -j "$(nproc)" > /dev/null
}
echo "building $base and this tree"
build "$tree" "$work/build-base"
build "$repo" "$work/build-new"

run() { # name, binary, args...
    name=$1; bin=$2; shift 2
    dir=$work/run/$name
    rm -rf "$dir"; mkdir -p "$dir"
    ( cd "$dir" && "$bin" --adf "$adf" --headless --save-dir sv --ppm out.ppm \
          --flight-trace trace.txt --data-out data.bin --wav out.wav "$@" \
          > stdout.txt 2> stderr.txt; echo "exit=$?" > exit.txt ) || true
}

failed=0
scenario() { # label, args...
    label=$1; shift
    run "base-$label" "$work/build-base/native/fa18_native" "$@"
    run "new-$label" "$work/build-new/native/fa18_native" "$@"
    same=1
    for f in data.bin out.ppm out.wav stdout.txt trace.txt exit.txt stderr.txt; do
        cmp -s "$work/run/base-$label/$f" "$work/run/new-$label/$f" || { echo "  DIFFERS ($label): $f"; same=0; }
    done
    if [ $same = 1 ]; then
        echo "  identical: $label ($(wc -c < "$work/run/new-$label/trace.txt") trace bytes)"
    else
        failed=1
    fi
}

scenario demo-60 --frames 5000 --demo
scenario demo-x7-wide --frames 3000 --demo --simulation-hz x7 --aspect 16:9
scenario demo-50-fog --frames 3000 --demo --simulation-hz 50 --atmosphere on --interpolation off
scenario demo-original --frames 3000 --demo --timing original
scenario menus --frames 3000

[ $failed = 0 ] && echo "behaviour identical in every scenario" || { echo "BEHAVIOUR DIFFERS" >&2; exit 1; }
