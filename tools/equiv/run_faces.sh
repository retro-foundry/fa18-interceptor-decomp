#!/bin/sh
# Old (git REV) versus new render/faces.c, fuzzed.
#   tools/equiv/run_faces.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
mkdir -p "$work/old/render"
git -C "$root" show "$rev:src/render/faces.c" > "$work/old/render/old_faces.c"
git -C "$root" show "$rev:src/render/faces.h" > "$work/old/render/faces.h"   # the old header beside the old source wins
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I"$work/old" -I$here/shim -include $here/shim/compat.h -include $here/shim/compat.h -I$root/src -c "$work/old/render/old_faces.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/render/faces.c" -o "$work/new.o"
sp=; grep -q StreamPtr "$root/src/render/faces.h" && sp=-DNEW_STREAM_PTR
$cc $sp "$here/faces_equiv.c" "$work/old.o" "$work/new.o" -o "$work/faces_equiv"
"$work/faces_equiv" "$@"
