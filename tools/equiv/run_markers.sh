#!/bin/sh
# Build the old (from git REV, default the commit before the rewrite) and new marker
# modules into one host program and fuzz them against each other.
#   tools/equiv/run_markers.sh [ITERATIONS] [SEED]
set -e
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
rev=${EQUIV_OLD_REV:-1ff1fb6}
work=${EQUIV_WORK:-$(mktemp -d)}; [ -n "$EQUIV_WORK" ] || trap 'rm -rf "$work"' EXIT; mkdir -p "$work"
mkdir -p "$work/old" "$work/oldinc/cockpit"
for h in flight_markers.h frame_layouts.h; do git -C "$root" show "$rev:src/cockpit/$h" > "$work/oldinc/cockpit/$h"; done
for f in cockpit/flight_markers.c cockpit/frame_markers.c cockpit/frame_labels.c; do
    git -C "$root" show "$rev:src/$f" | sed 's/frame-7,0/frame-8,0/g' > "$work/old/$(basename "$f")"
done
renames="-Ddraw_view_grid_and_markers=old_draw_view_grid_and_markers -Ddraw_scene_position_labels=old_draw_scene_position_labels
 -Ddraw_class_twenty_marker=old_draw_class_twenty_marker
 -Ddraw_record_position_marker=old_draw_record_position_marker -Dnative_frame_grid_and_markers=old_native_frame_grid_and_markers
 -Dnative_frame_scene_labels=old_native_frame_scene_labels -Dnative_draw_position_number=old_native_draw_position_number"
cc="gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I$here/shim -include $here/shim/compat.h -I$root/src"
objs=""
for f in flight_markers frame_markers frame_labels; do
    gcc -m32 -std=gnu11 -O2 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -I"$work/oldinc" -I$here/shim -include $here/shim/compat.h -I$root/src $renames -c "$work/old/$f.c" -o "$work/old_$f.o"; objs="$objs $work/old_$f.o"
done
for f in cockpit/flight_markers cockpit/frame_markers cockpit/frame_labels; do
    $cc -c "$root/src/$f.c" -o "$work/new_$(basename $f).o"; objs="$objs $work/new_$(basename $f).o"
done
$cc "$here/markers_equiv.c" $objs -o "$work/markers_equiv"
"$work/markers_equiv" "$@"
