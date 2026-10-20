#!/bin/bash
# Retype handles to pointers one file at a time, committing each file whose m68k code (and its
# callers') does not grow; repeat with the new candidates until nothing more is accepted.
#   nix develop .#local --command tools/records/retype_greedy.sh [--locals-only]
cd "$(dirname "$0")/../.."
mode=${1:-}
tmp=${TMPDIR:-/tmp}/retype_greedy.$$; mkdir -p "$tmp"
total=0
for round in 1 2 3 4 5 6; do
  python3 tools/records/retype_typed.py src --shapes --ref $mode --list | awk 'NR>1 && $1 ~ /^src/ {print $1}' | sed 's#^src/##' > "$tmp/cand.txt"
  [ -s "$tmp/cand.txt" ] || break
  kept=0
  while read f; do
    python3 tools/records/retype_typed.py src --shapes --ref $mode --files "$f" >/dev/null
    python3 tools/records/drop_aliases.py src >/dev/null
    changed=$(git diff --name-only HEAD -- 'src/*.c' 'src/*.h')
    [ -n "$changed" ] || continue
    if tools/records/objdiff.sh HEAD $(echo "$changed" | grep '\.c$') 2>&1 | grep -q "NEWFAIL\|GREW"; then
      git checkout -q -- src; echo "reverted $f"
    else
      git add -A src
      git commit -q -m "Retype the address handles in $f as pointers

Callers pass GAME_REF(T, address); the m68k code of every touched file is
no larger than before.

Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"
      kept=$((kept+1)); echo "kept     $f"
    fi
  done < "$tmp/cand.txt"
  echo "round $round: kept $kept"; total=$((total+kept))
  [ "$kept" -gt 0 ] || break
done
echo "total kept $total"
