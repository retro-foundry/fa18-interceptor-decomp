#!/bin/sh
# Run every old-versus-new harness against a base revision (the commit before the change being
# checked) and fail if any reports a difference.
#   EQUIV_IMAGE=build/gen/game_image.bin tools/equiv/run_all.sh BASE_REV [ITERATIONS] [SEED]
# The faces harness calls the old split_edge by address, so give it a base before EdgePoints (e3523be).
set -u
here=$(cd "$(dirname "$0")" && pwd)
rev=${1:?usage: run_all.sh BASE_REV [ITERATIONS] [SEED]}; n=${2:-3000}; seed=${3:-1}
bad=0
for h in template stage order faces circle corner; do
    printf '%-9s ' "$h"
    r=$rev; [ "$h" = faces ] && [ "${FACES_REV:-}" ] && r=$FACES_REV
    EQUIV_OLD_REV=$r "$here/run_$h.sh" "$n" "$seed" 2>&1 | tail -1 | tee /dev/stderr | grep -q ' 0 DIFFER' || bad=1
done
exit $bad
