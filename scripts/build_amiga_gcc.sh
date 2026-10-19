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
# The game image generated from the disk, so the game never reads the executable.
# FA18_ADF names the disk (default ../local/media/fa18.adf); without it the game loads the executable at run time.
ADF=${FA18_ADF:-$R/../local/media/fa18.adf}
EMBED=
if [ -f "$ADF" ]; then
    gcc -std=gnu11 -O1 -w -I src tools/native/gen_game_image.c src/assets/disk.c src/assets/hunk.c src/assets/media.c src/assets/sha256.c -o "$O/gen_game_image" \
        && "$O/gen_game_image" "$ADF" "$O/game_image_init.c" && EMBED=-DFA18_EMBEDDED_IMAGE
fi
python3 - > $O/sources.txt <<'P'
import re
s=open('src/core_sources.cmake').read()
names=re.search(r'set\(FA18_CORE_SOURCES\s+([^)]*)\)',s)[1].split()
omit={'render/presentation.c','render/extended.c','diagnostics/replay.c','diagnostics/frame_capture.c','diagnostics/flight_trace.c','diagnostics/audio_trace.c'}
names=[n for n in names if n not in omit]
names+=['platform/file_io_amiga.c','platform/amiga_rtg.c','platform/amiga_common.c','platform/amiga_audio.c','platform/amiga_memory.c','platform/amiga_main.c','render/atmosphere.c','platform/aga_video.c']
for n in names: print('src/'+n)
print('build/amiga-gcc-obj/atmosphere_assets.c'); print('build/amiga-gcc-obj/integer_tables.c')
import os
if os.path.exists('build/amiga-gcc-obj/game_image_init.c'): print('build/amiga-gcc-obj/game_image_init.c')
P
FLAGS="$EMBED -fno-aggressive-loop-optimizations -I$R/build/amiga-gcc-shim -mcrt=nix20 -m68040 -msoft-float -O2 -std=gnu11 -DFA18_NATIVE -DFA18_AMIGA -DFA18_COMPACT_VIDEO -DFA18_AMIGA_PACKED_STORAGE -DFA18_AMIGA_RTG040 -fno-strict-aliasing -fwrapv -Isrc -I$SDK -include src/platform/runtime_memory.h"
: > $O/errors.log
while read s; do
  o=$O/$(echo $s | tr / _).o
  m68k-amigaos-gcc $FLAGS -c $s -o $o 2>>$O/errors.log || echo "FAIL $s"
done < $O/sources.txt
grep -c 'error' $O/errors.log
OBJS=$(sed "s#.*#$O/\$(echo & | tr / _).o#" $O/sources.txt | while read l; do eval echo $l; done)
m68k-amigaos-gcc -mcrt=nix20 -m68040 -msoft-float $OBJS -o $O/FA18-RTG-040-gcc -lm 2>$O/link.log; echo "link exit $?"; head -20 $O/link.log
