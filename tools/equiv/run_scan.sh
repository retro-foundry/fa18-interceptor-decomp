#!/bin/sh
# Old (git REV) versus new math/fixed_math.c (condition_table_scan), fuzzed.
#   tools/equiv/run_scan.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/math/fixed_math.c" > "$work/old_fixed_math.c"
mkdir -p "$work/oldinc/math"; git -C "$root" show "$rev:src/math/fixed_math.h" > "$work/oldinc/math/fixed_math.h"
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I"$work/oldinc" -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_fixed_math.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/math/fixed_math.c" -o "$work/new.o"
$cc "$here/scan_equiv.c" "$work/old.o" "$work/new.o" -o "$work/scan_equiv"
"$work/scan_equiv" "$@"
