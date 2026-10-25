#!/bin/sh
# Normalised disassembly of every object of the RTG-040 gcc build, to check that a source change leaves the
# generated code alone:   nix develop .#local --command sh tools/native/asm_snapshot.sh OUT_DIR
# Addresses are dropped (a size change in one function must not shift the diff of the next); each file is one object.
set -eu
O=${OBJ:-build/amiga-gcc-obj}; D=$1; mkdir -p "$D"; rm -f "$D"/*.s
# stale objects of a failed compile would make any change look identical
if [ -s "$O/errors.log" ] && grep -q "error" "$O/errors.log"; then echo "the last build had errors (see $O/errors.log): not snapshotting" >&2; exit 1; fi
for f in "$O"/*.o; do
  b=$(basename "$f" .o)
  m68k-amigaos-objdump -dr --no-show-raw-insn "$f" | sed -E 's/^ *[0-9a-f]+:[[:space:]]+//; s/^[0-9a-f]+ </</; /file format/d' > "$D/$b.s"
done
