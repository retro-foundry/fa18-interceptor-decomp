#!/bin/bash
# Apply a per-file rewrite tool to each candidate file, keeping (and committing) a file only when
# it builds, its m68k code does not grow, and verify_hoist.py can undo the change to the previous text
# (NO_UNDO=1 skips that last test, for rewrites that are not undoable text edits).
#   nix develop .#local --command tools/records/greedy_apply.sh "Message" tools/records/hoist_exprs.py [tool args]
cd "$(dirname "$0")/../.."
msg=$1; tool=$2; shift 2
for f in $(python3 "$tool" src "$@" --list | awk 'NF==2 && $1 ~ /\.c$/ {print $1}'); do
  python3 "$tool" src "$@" --files "$f" > /dev/null
  if tools/records/objdiff.sh HEAD "src/$f" 2>&1 | grep -q "NEWFAIL\|GREW" || { [ -z "${NO_UNDO:-}" ] && ! python3 tools/records/verify_hoist.py HEAD "src/$f" | grep -q "1 ok, 0 differ"; }; then
    git checkout -q -- src; echo "reverted $f"
  else
    git add -A src
    git commit -q -m "$msg: $f

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"
    echo "kept     $f"
  fi
done
