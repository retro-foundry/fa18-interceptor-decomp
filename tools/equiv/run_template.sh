#!/bin/sh
# Old (git REV) versus new world/template_placements.c, fuzzed.
#   tools/equiv/run_template.sh [ITERATIONS] [SEED]      EQUIV_OLD_REV selects the old commit (default HEAD)
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-HEAD}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
git -C "$root" show "$rev:src/world/template_placements.c" > "$work/old_template_placements.c"
mkdir -p "$work/oldinc/flight" "$work/oldinc/world"; git -C "$root" show "$rev:src/flight/control_records.h" > "$work/oldinc/flight/control_records.h"; git -C "$root" show "$rev:src/world/template_placements.h" > "$work/oldinc/world/template_placements.h"   # the old prototypes (addresses in, addresses out)
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
gcc -m32 -I"$work/oldinc" -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src -Drefresh_template_placements=old_refresh_template_placements -Drefresh_template_placements_observed=old_refresh_template_placements_observed \
    -Dretain_complete_placement_packs=old_retain_complete_placement_packs -c "$work/old_template_placements.c" -o "$work/old.o"
$cc -c "$root/src/world/template_placements.c" -o "$work/new.o"
$cc "$here/template_equiv.c" "$work/old.o" "$work/new.o" -o "$work/template_equiv"
"$work/template_equiv" "$@"
