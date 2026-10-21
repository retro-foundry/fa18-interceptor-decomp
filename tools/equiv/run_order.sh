#!/bin/sh
# Old (git REV) versus new world/placement_order.c (order_placement_cache_observed), fuzzed.
#   tools/equiv/run_order.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/world/placement_order.c" > "$work/old_placement_order.c"
mkdir -p "$work/oldinc/flight"; git -C "$root" show "$rev:src/flight/control_records.h" > "$work/oldinc/flight/control_records.h"
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I"$work/oldinc" -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_placement_order.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
# the old placement code gets game addresses from these two
sed -i 's/^old_control_record control_record$/old_control_record old_control_record/; s/^old_workspace_record workspace_record$/old_workspace_record old_workspace_record/' "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/world/placement_order.c" -o "$work/new.o"
$cc "$here/order_equiv.c" "$work/old.o" "$work/new.o" -o "$work/order_equiv"
"$work/order_equiv" "$@"
