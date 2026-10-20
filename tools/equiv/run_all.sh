#!/bin/sh
# Run every old-versus-new harness against a base revision (the commit before the change being
# checked) and fail if any reports a difference. Each also fails when only the new code makes an
# out-of-range access ("native data range invalid" on the Amiga) that the old code does not.
#   EQUIV_IMAGE=build/gen/game_image.bin tools/equiv/run_all.sh BASE_REV [ITERATIONS] [SEED]
# run_markers.sh is not in the list: it compares against the pre-rewrite marker modules (1ff1fb6) only.
# BASE_REV must define the same entry points the harnesses call (split_edge takes an EdgePoints *).
set -u
here=$(cd "$(dirname "$0")" && pwd)
rev=${1:?usage: run_all.sh BASE_REV [ITERATIONS] [SEED]}; n=${2:-3000}; seed=${3:-1}
bad=0
run() {   # name, environment words...
    name=$1; shift
    printf '%-10s ' "$name"
    env EQUIV_OLD_REV=$rev "$@" 2>&1 | tail -1 | tee /dev/stderr | grep -q ' 0 DIFFER' || bad=1
}
for h in template stage order faces circle corner scan flight postflight postflight_file menu_context display_setup input_device map_packet projection_readouts normalise control_records flight_controls record_actions motion_helpers draw_stream; do
    run "$h" "$here/run_$h.sh" "$n" "$seed"
done
for which in 0 1 2 3; do   # dispatch, spawn, update_scene_regions, collide_scene_motion
    run "dyn$which" DYN_ONLY=$which "$here/run_dyn.sh" "$n" "$seed"
done
exit $bad
