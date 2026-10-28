#!/bin/bash
# Compare the m68k object code of source files before and after a change.
#   nix develop .#local --command tools/records/objdiff.sh BASE_REV [FILE...]
# Compiles each FILE (default: every src/*.c changed since BASE_REV) from BASE_REV and from the
# working tree with the game's build flags, disassembles both and prints, per file, whether the
# instruction streams match once addresses are removed, or how many lines differ. A pure
# retyping (GAME_REF -> typed pointer) normally compiles to identical code, so a difference
# points at an address, width or sign that changed. Not a proof for a rewrite, only a filter.
set -u
base=${1:?usage: objdiff.sh BASE_REV [FILE...]}; shift
R=$(cd "$(dirname "$0")/../.." && pwd); cd "$R"
SDK=$R/build/amiga-rtg-sdk/ext/CGraphX/C/Include
work=${OBJDIFF_WORK:-$(mktemp -d)}; mkdir -p "$work"; tree=$work/base
[ -d "$tree" ] || git worktree add --detach "$tree" "$base" > /dev/null
[ $# -gt 0 ] || set -- $(git diff --name-only "$base" -- 'src/*.c')
EMBED=""; [ -f build/amiga-gcc-obj/game_image_init.c ] && EMBED="-DFA18_EMBEDDED_IMAGE"
flags="$EMBED -fno-aggressive-loop-optimizations -I$R/build/amiga-gcc-shim -mcrt=nix20 -m68040 -msoft-float -O2 -std=gnu11 -DFA18_NATIVE -DFA18_AMIGA -DFA18_COMPACT_VIDEO -DFA18_AMIGA_PACKED_STORAGE -DFA18_AMIGA_RTG040 -fno-strict-aliasing -fwrapv -I$SDK"
norm() { m68k-amigaos-objdump -dr --no-show-raw-insn "$1" | sed -E "/file format/d" | sed -E 's/^ *[0-9a-f]+:[ \t]*//; s/0x[0-9a-f]+ <([^>+]*)(\+0x[0-9a-f]+)?>/<\1>/; s/^[0-9a-f]+ </</; /^$/d'; }
# the same with registers masked and the instructions sorted: it survives register allocation and
# instruction order changes, so what differs is a different set of operations, widths, offsets or calls
shape() { sed -E 's/\<[ad][0-7]\>|\<sp\>/R/g; s/\<fp[0-7]\>/R/g' "$1" | sort; }
same=0; shaped=0; differ=0; grew=0
for f in "$@"; do
  [ -f "$tree/$f" ] || { echo "new     $f"; continue; }
  n=$(echo "$f" | tr / _)
  (cd "$tree" && m68k-amigaos-gcc $flags -Isrc -include src/platform/runtime_memory.h -c "$f" -o "$work/$n.old.o") 2>/dev/null || { echo "oldfail $f"; continue; }
  m68k-amigaos-gcc $flags -Isrc -include src/platform/runtime_memory.h -c "$f" -o "$work/$n.new.o" 2>/dev/null || { echo "NEWFAIL $f"; differ=$((differ+1)); continue; }
  a=$(m68k-amigaos-size "$work/$n.old.o" | tail -1 | cut -f1); c=$(m68k-amigaos-size "$work/$n.new.o" | tail -1 | cut -f1)
  [ "$c" -gt "$a" ] && { grew=$((grew+1)); echo "GREW    $f ($a -> $c bytes of code)"; }
  norm "$work/$n.old.o" > "$work/$n.old.s"; norm "$work/$n.new.o" > "$work/$n.new.s"
  d=$(diff "$work/$n.old.s" "$work/$n.new.s" | grep -c '^[<>]')
  if [ "$d" -eq 0 ]; then same=$((same+1)); echo "same    $f"
  else
    s=$(diff <(shape "$work/$n.old.s") <(shape "$work/$n.new.s") | grep -c '^[<>]')
    if [ "$s" -eq 0 ]; then shaped=$((shaped+1)); echo "shape   $f ($d lines, same operations)"; else differ=$((differ+1)); echo "differ  $f ($d lines, $s differ by operation)"; fi
  fi
done
echo "$same identical, $shaped same operations, $differ differ, $grew grew"
[ "$grew" -eq 0 ]
[ -n "${OBJDIFF_WORK:-}" ] || git worktree remove --force "$tree" 2>/dev/null
