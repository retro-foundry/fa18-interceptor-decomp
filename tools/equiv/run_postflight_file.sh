#!/bin/sh
# Old (git REV) versus new menu/postflight_file_callers.c (postflight file callers), fuzzed.
#   tools/equiv/run_postflight_file.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/menu/postflight_file_callers.c" > "$work/old_postflight_file_callers.c"
mkdir -p "$work/oldinc/menu"   # the old headers (prototypes, frame layouts) of the revision under test
for hh in postflight_file_callers.h frame_layouts.h; do git -C "$root" show "$rev:src/menu/$hh" > "$work/oldinc/menu/$hh"; done
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -I"$work/oldinc" -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src -c "$work/old_postflight_file_callers.c" -o "$work/old0.o"
# prefix every global the file defines (the stubs it calls stay unprefixed)
objcopy --prefix-symbols=old_ "$work/old0.o" "$work/old1.o"
nm -u "$work/old0.o" | awk '{print "old_"$2" "$2}' | sort -u > "$work/undef.txt"
objcopy --redefine-syms="$work/undef.txt" "$work/old1.o" "$work/old.o"
$cc -c "$root/src/menu/postflight_file_callers.c" -o "$work/new.o"
$cc "$here/postflight_file_equiv.c" "$work/old.o" "$work/new.o" -o "$work/postflight_file_equiv"
"$work/postflight_file_equiv" "$@"
