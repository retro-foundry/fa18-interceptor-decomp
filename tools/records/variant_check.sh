#!/bin/bash
# Compile every source of each build variant (syntax only) at a base revision and in the working
# tree, and report any variant whose set of failing files or error count changed. Covers the
# m68k-amigaos-gcc builds that exist here (RTG-020/040/060, AGA-040/060, with the flags
# scripts/build_amiga.py gives vbcc) and the host build. vbcc itself is not available.
#   nix develop .#local --command tools/records/variant_check.sh BASE_REV
set -u
base=${1:?usage: variant_check.sh BASE_REV}
R=$(cd "$(dirname "$0")/../.." && pwd); cd "$R"
SDK=$R/build/amiga-rtg-sdk/ext/CGraphX/C/Include
work=${VARIANT_WORK:-$(mktemp -d)}; tree=$work/base
[ -d "$tree" ] || git worktree add --detach "$tree" "$base" > /dev/null
sources() {   # $1 = tree, $2 = amiga|host
  (cd "$1" && python3 - "$2" <<'P'
import re,sys
s=open('src/core_sources.cmake').read()
names=re.search(r'set\(FA18_CORE_SOURCES\s+([^)]*)\)',s)[1].split()
if sys.argv[1]=='amiga':
    names+=['platform/file_io_amiga.c','platform/amiga_rtg.c','platform/amiga_common.c','platform/amiga_audio.c','platform/amiga_memory.c','platform/amiga_main.c','render/atmosphere.c','platform/aga_video.c']
else:
    names+=['platform/pcm_output.c','platform/file_io_host.c']
for n in names: print('src/'+n)
P
  )
}
amiga_flags="-mcrt=nix20 -msoft-float -O1 -std=gnu11 -fno-strict-aliasing -fwrapv -w -DFA18_NATIVE -DFA18_AMIGA -DFA18_COMPACT_VIDEO -DFA18_AMIGA_PACKED_STORAGE -I$R/build/amiga-gcc-shim -Isrc -I$SDK -include src/platform/runtime_memory.h"
declare -A variants=(
  [RTG-020]="-m68020 $amiga_flags"
  [RTG-040]="-m68040 $amiga_flags -DFA18_AMIGA_RTG040"
  [RTG-060]="-m68060 $amiga_flags -DFA18_AMIGA_RTG060"
  [AGA-040]="-m68040 $amiga_flags -DFA18_AMIGA_AGA040"
  [AGA-060]="-m68060 $amiga_flags -DFA18_AMIGA_AGA060"
)
check() {  # tree variant-flags cc kind
  local t=$1 flags=$2 cc=$3 kind=$4 fails=0 errs=0 list=""
  for s in $(sources "$t" "$kind"); do
    [ -f "$t/$s" ] || { list="$list $s(missing)"; fails=$((fails+1)); continue; }
    out=$(cd "$t" && $cc -fsyntax-only $flags "$s" 2>&1 >/dev/null | grep -c "error")
    [ "$out" -gt 0 ] && { fails=$((fails+1)); errs=$((errs+out)); list="$list $s"; }
  done
  echo "$fails $errs$list"
}
bad=0
for v in RTG-020 RTG-040 RTG-060 AGA-040 AGA-060; do
  a=$(check "$tree" "${variants[$v]}" m68k-amigaos-gcc amiga); b=$(check "$R" "${variants[$v]}" m68k-amigaos-gcc amiga)
  if [ "$a" = "$b" ]; then echo "$v: same as base (${a%% *} files fail to compile in both)"; else echo "$v: CHANGED"; echo "  base: $a"; echo "  now:  $b"; bad=1; fi
done
host="-std=gnu11 -O1 -w -DFA18_NATIVE -DFA18_COMPACT_VIDEO -Isrc"
a=$(check "$tree" "$host" gcc host); b=$(check "$R" "$host" gcc host)
if [ "$a" = "$b" ]; then echo "host native: same as base (${a%% *} files fail to compile in both)"; else echo "host native: CHANGED"; echo "  base: $a"; echo "  now:  $b"; bad=1; fi
[ -n "${VARIANT_WORK:-}" ] || git worktree remove --force "$tree" 2>/dev/null
exit $bad
