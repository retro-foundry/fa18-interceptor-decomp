#!/bin/sh
# Build the RTG-040 game with m68k-amigaos-gcc (-mcrt=nix20), from the local dev shell:
#   nix develop .#local --command sh scripts/build_amiga_gcc.sh
# Needs build/amiga-rtg-sdk/ext (the CGraphX devkit, see README-AMIGA.md) and the cybergraphics shim
# in build/amiga-gcc-shim/proto. Objects go to build/amiga-gcc-obj, the executable is FA18-RTG-040-gcc.
# -fno-aggressive-loop-optimizations: a safeguard; loops with a variable bound could still index a fixed table past its declared extent.
set -u
R=$PWD; O=$R/build/amiga-gcc-obj
SDK=$R/build/amiga-rtg-sdk/ext/CGraphX/C/Include
# generated sources
mkdir -p "$O"
gcc -std=c11 -O2 -I src tools/native/gen_atmosphere.c -o "$O/gen_atmosphere" -lm && "$O/gen_atmosphere" "$O/atmosphere_assets.c"
python3 scripts/gen_integer_tables.py "$O/integer_tables.c"
python3 - > $O/sources.txt <<'P'
import re
s=open('src/core_sources.cmake').read()
names=re.search(r'set\(FA18_CORE_SOURCES\s+([^)]*)\)',s)[1].split()
omit={'diagnostics/replay.c','diagnostics/frame_capture.c','diagnostics/flight_trace.c','diagnostics/audio_trace.c','diagnostics/lockstep_dump.c','diagnostics/game_data_layout.c','diagnostics/read_trap.c','diagnostics/model_viewer.c','diagnostics/practice_bot.c'}
names=[n for n in names if n not in omit]
names+=['platform/file_io_amiga.c','platform/amiga_rtg.c','platform/amiga_common.c','platform/amiga_audio.c','platform/amiga_memory.c','platform/amiga_main.c','render/atmosphere.c','platform/aga_video.c']
for n in names: print('src/'+n)
print('build/amiga-gcc-obj/atmosphere_assets.c'); print('build/amiga-gcc-obj/integer_tables.c')
P
FLAGS="-fno-aggressive-loop-optimizations -I$R/build/amiga-gcc-shim -mcrt=nix20 -m68040 -msoft-float -O2 -std=gnu11 -fms-extensions -DFA18_NATIVE -DFA18_AMIGA -DFA18_COMPACT_VIDEO -DFA18_AMIGA_PACKED_STORAGE -DFA18_AMIGA_RTG040 -fno-strict-aliasing -fwrapv -Isrc -I$SDK -include src/platform/runtime_memory.h"
# A change of FLAGS rebuilds everything.
if [ "$(cat $O/flags.txt 2>/dev/null)" != "$FLAGS" ]; then rm -f $O/*.o $O/*.d; echo "$FLAGS" > $O/flags.txt; fi
# Objects are kept between builds: one is rebuilt only when its source or a header it includes (-MMD) is newer.
# The compiles run in parallel.
export FLAGS O
cat > "$O/compile_one.sh" <<'C'
#!/bin/sh
s=$1; o=$O/$(echo $s | tr / _).o; d=$o.d
if [ -f "$o" ] && [ -f "$d" ]; then
  deps=$(sed -e 's/^[^:]*://' -e 's/\\$//' "$d" | tr -s ' ' '\n' | grep -v '^$')
  [ -z "$(find $deps "$s" -newer "$o" -print -quit 2>/dev/null)" ] && exit 0
fi
m68k-amigaos-gcc $FLAGS -MMD -MF "$d" -c "$s" -o "$o" 2>>"$O/errors.$(echo $s | tr / _).log" || echo "FAIL $s"
C
chmod +x "$O/compile_one.sh"
rm -f $O/errors.*.log
xargs -P "$(nproc)" -n 1 "$O/compile_one.sh" < $O/sources.txt
cat $O/errors.*.log > $O/errors.log 2>/dev/null || : > $O/errors.log
grep -c 'error' $O/errors.log
OBJS=$(sed "s#.*#$O/\$(echo & | tr / _).o#" $O/sources.txt | while read l; do eval echo $l; done)
m68k-amigaos-gcc -mcrt=nix20 -m68040 -msoft-float $OBJS -o $O/FA18-RTG-040-gcc -lm 2>$O/link.log; echo "link exit $?"; head -20 $O/link.log
