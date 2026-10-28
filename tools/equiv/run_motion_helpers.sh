#!/bin/sh
# Old (git REV) versus new flight/flight_motion_helpers.c (test_component_motion, test_face_motion), fuzzed.
#   tools/equiv/run_motion_helpers.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/flight/flight_motion_helpers.c" > "$work/old_flight_motion_helpers.c"
mkdir -p "$work/oldinc/flight" "$work/oldinc/render"   # the old headers (prototypes, frame layouts) of the revision under test
for hh in flight_motion_helpers.h frame_layouts.h; do git -C "$root" show "$rev:src/flight/$hh" > "$work/oldinc/flight/$hh"; done
git -C "$root" show "$rev:src/render/plane_tests.h" > "$work/oldinc/render/plane_tests.h"
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -I"$work/oldinc" -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_flight_motion_helpers.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/flight/flight_motion_helpers.c" -o "$work/new.o"
$cc "$here/motion_helpers_equiv.c" "$work/old.o" "$work/new.o" -o "$work/motion_helpers_equiv"
"$work/motion_helpers_equiv" "$@"
