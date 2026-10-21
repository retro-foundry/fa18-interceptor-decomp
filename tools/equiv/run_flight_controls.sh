#!/bin/sh
# Old (git REV) versus new flight/main_loop_flight_controls.c (advance_main_loop_flight_controls), fuzzed.
#   tools/equiv/run_flight_controls.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/flight/main_loop_flight_controls.c" > "$work/old_main_loop_flight_controls.c"
mkdir -p "$work/oldinc/flight"   # the old headers (prototypes, frame layouts) of the revision under test
for hh in main_loop_flight_controls.h frame_layouts.h; do git -C "$root" show "$rev:src/flight/$hh" > "$work/oldinc/flight/$hh"; done
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -I"$work/oldinc" -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_main_loop_flight_controls.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/flight/main_loop_flight_controls.c" -o "$work/new.o"
$cc "$here/flight_controls_equiv.c" "$here/flight_stubs.c" "$work/old.o" "$work/new.o" -o "$work/flight_controls_equiv"
"$work/flight_controls_equiv" "$@"
