#!/bin/sh
# Regenerate src/data/game_data.c from the user's disk:
#   sh tools/native/regen_game_data.sh [path/to/fa18.adf]
# Needs gcc (-m32), python3 with pyelftools. The result is committed (the game's data as source).
set -eu
ADF=${1:-${FA18_ADF:-../local/media/fa18.adf}}
T=$(mktemp -d)
gcc -std=gnu11 -O1 -w -I src tools/native/gen_game_image.c src/assets/disk.c src/assets/hunk.c src/assets/media.c src/assets/sha256.c -o "$T/gen"
"$T/gen" "$ADF" "$T/init.c" "$T/image.bin"
python3 - "$T" <<'P'
import re,sys
T=sys.argv[1]
t=open(T+'/init.c').read()
i=t.index('native_image_reloc_offsets[')
body=t[t.index('{',i)+1:t.index('};',i)]
open(T+'/relocs.txt','w').write(' '.join(re.findall(r'\d+',body)))
j=t.index('const uint32_t native_game_low_first')
open(T+'/low.c','w').write(t[j:])
P
python3 tools/native/extract_model_data.py "$T/image.bin" "$T/relocs.txt" src/game/model_data.h
printf '#include "game/game_image.h"\nGameData probe_gamedata;\n' > "$T/probe.c"
gcc -m32 -g -gdwarf-4 -fms-extensions -w -I src -c "$T/probe.c" -o "$T/probe.o"
mkdir -p src/data
LAYOUT_OUT=src/diagnostics/game_data_layout.c ORIGINAL_ADDRESS_RANGES=tools/native/data_original_addresses.txt ZERO_FILLERS=${ZERO_FILLERS:-tools/native/data_unused.txt} python3 tools/native/emit_game_data.py "$T/probe.o" "$T/image.bin" "$T/relocs.txt" "$T/low.c" src/data/game_data.c
rm -rf "$T"
