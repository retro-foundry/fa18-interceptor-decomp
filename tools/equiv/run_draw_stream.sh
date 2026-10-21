#!/bin/sh
# Old (git REV) versus new render/draw_stream.c (the model-frame commands), fuzzed with stubbed primitives.
#   tools/equiv/run_draw_stream.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD); DS_ONLY=n picks one command
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/render/draw_stream.c" > "$work/old_draw_stream.c"
mkdir -p "$work/oldinc/render"   # the old headers (prototypes, frame layouts) of the revision under test
for hh in draw_stream.h frame_layouts.h plane_tests.h projection.h; do git -C "$root" show "$rev:src/render/$hh" > "$work/oldinc/render/$hh"; done
flags="-m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE"
# the commands take either a gaddr or a uint8_t * frame; the harness follows each revision's header
newdef=; grep -q StreamPtr "$root/src/render/draw_stream.h" && newdef="$newdef -DNEW_STREAM_PTR"; grep -q 'uint8_t \*frame' "$root/src/render/draw_stream.h" && newdef="$newdef -DFRAME_POINTER"
grep -q 'uint8_t \*frame' "$work/oldinc/render/draw_stream.h" && newdef="$newdef -DOLD_FRAME_POINTER"
gcc $flags -I"$work/oldinc" -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_draw_stream.c" -o "$work/old0.o"
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
gcc $flags -I$here/shim -include $here/shim/compat.h -I$root/src -c "$root/src/render/draw_stream.c" -o "$work/new.o"
gcc $flags $newdef -I$here/shim -include $here/shim/compat.h -I$root/src "$here/draw_stream_equiv.c" "$work/old.o" "$work/new.o" -o "$work/draw_stream_equiv"
"$work/draw_stream_equiv" "$@"
