#!/bin/sh
# Old (git REV) versus new game/stage_tables.c (sort_display_list_retained), fuzzed.
#   tools/equiv/run_stage.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/game/stage_tables.c" > "$work/old_stage_tables.c"
mkdir -p "$work/oldinc/game"; git -C "$root" show "$rev:src/game/stages.h" > "$work/oldinc/game/stages.h"
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I"$work/oldinc" -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_stage_tables.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/game/stage_tables.c" -o "$work/new.o"
$cc "$here/stage_equiv.c" "$work/old.o" "$work/new.o" -o "$work/stage_equiv"
"$work/stage_equiv" "$@"
