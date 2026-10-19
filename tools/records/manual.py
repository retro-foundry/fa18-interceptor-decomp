# Hand edits that the generators do not own; applied after a reset.
import sys
src = sys.argv[1]
p = f"{src}/game/memory.h"
s = open(p).read()
old = """ * and records are therefore referenced as `gaddr` values with named field
 * offsets. When the last generated routine is gone, these become ordinary C
 * pointers and structs. */"""
new = """ * and records are therefore referenced as `gaddr` values. Record layouts are
 * declared as structs and read through GAME_GET/GAME_SET (see record.h); when
 * the last generated routine is gone, those can become ordinary C pointers. */"""
if old in s:
    open(p, 'w').write(s.replace(old, new))
