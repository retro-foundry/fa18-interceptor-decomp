#!/bin/sh
# Recreate the typed-accessor conversion from the source as it was before it,
# and check that the result is identical to this tree.
#
#   tools/records/regenerate.sh [--base REV] [--keep] [--work DIR]
#
# The generators rewrite raw rd_/wr_ calls, so they can only run on source that
# still has them: a git worktree of REV (default: the commit before the
# conversion) is made in DIR (default: a temporary directory), the generators
# run there, and the result is compared with src/ and tools/ of this checkout.
# --keep leaves the worktree behind so the regenerated files can be inspected.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
base=7053de2
keep=0
work=

while [ $# -gt 0 ]; do
    case "$1" in
        --base) base=$2; shift 2 ;;
        --keep) keep=1; shift ;;
        --work) work=$2; shift 2 ;;
        *) echo "usage: $0 [--base REV] [--keep] [--work DIR]" >&2; exit 2 ;;
    esac
done
[ -n "$work" ] || work=$(mktemp -d)
mkdir -p "$work"
tree=$work/tree
auto=$work/auto
cache=$work/layout_cache.json

cleanup() {
    if [ "$keep" = 0 ]; then
        git -C "$repo" worktree remove --force "$tree" 2>/dev/null || true
        git -C "$repo" worktree prune
    else
        echo "kept $tree"
    fi
}
trap cleanup EXIT

rm -rf "$tree" "$auto"
mkdir -p "$auto"
git -C "$repo" worktree add --detach "$tree" "$base" > /dev/null
# The accessor definitions are written by hand, not generated.
cp "$repo/src/game/record.h" "$tree/src/game/record.h"

py() { script=$1; shift; python3 -I "$here/$script" "$@"; }

# One conversion of the pristine tree with the rules in $1 (':'-separated
# directories). Two record rounds surround the fixed-address pass, so that an
# address whose inner read only the fixed-address pass converted is typed too.
full_apply() {
    rm -f "$cache"
    export RECFIX_LAYOUT_CACHE=$cache RECFIX_EXTRA=../tools
    git -C "$tree" checkout -- src tools
    ( cd "$tree"
      py ternary.py src > /dev/null
      py recfix.py genheaders "$1" src > /dev/null
      py recfix.py apply "$1" src > /dev/null
      py gamevars.py apply src > /dev/null
      py recfix.py genheaders "$1" src > /dev/null
      py recfix.py apply "$1" src > /dev/null )
    unset RECFIX_LAYOUT_CACHE
}

rules=$here/rules

echo "stage 1: hand-written rules"
full_apply "$rules"

echo "stage 2: a struct for each routine's stack frame"
( cd "$tree"; RECFIX_EXTRA=../tools py recfix.py scan src > "$work/scan_frames.tsv" )
py autoframes.py "$work/scan_frames.tsv" "$auto"
full_apply "$rules:$auto"

echo "stage 3: placeholder shapes for the pointers that remain"
i=0
while [ $i -lt 4 ]; do
    i=$((i + 1))
    ( cd "$tree"; RECFIX_EXTRA=../tools py recfix.py scanall src > "$work/scanall$i.tsv" )
    [ -s "$work/scanall$i.tsv" ] || { echo "  round $i: nothing left"; break; }
    py autotypes.py "$work/scanall$i.tsv" "$auto" "_$i"
    full_apply "$rules:$auto"
done

echo "final: everything, then the hand edits"
full_apply "$rules:$auto"
( cd "$tree"; py manual.py src )
echo "struct field accesses"
( cd "$tree"; py structify.py src tools/native )

echo "comparing with $repo"
status=0
diff -rq -x __pycache__ "$tree/src" "$repo/src" || status=1
diff -rq -x __pycache__ -x records "$tree/tools" "$repo/tools" || status=1
if [ $status = 0 ]; then
    echo "identical: the generators reproduce src/ and tools/ exactly"
else
    echo "DIFFERENT: see the files listed above" >&2
fi
exit $status
