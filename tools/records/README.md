# Typed record accessors: generators

Game memory is the original big-endian 68000 image, reached through
`rd_u16(addr)`, `wr_u32(addr, v)` and friends (`src/game/memory.h`). The code
used to compute addresses by hand (`rd_s16(record + 0x0C)`); it now reads
fields through accessors declared in `src/game/record.h`:

    GAME_GET(ControlRecord, record, x_fraction)
    GAME_VAR_SET(Vars_C4, view_mode, 2)

These scripts did that conversion and generated the layout headers. Their
output is checked in, so you only need them to change a layout, name a field,
or confirm that the checked-in files still match.

## What is generated

| Header | Contents |
|---|---|
| `src/game/records.h`, `src/world/placement_records.h`, `src/flight/record_layouts.h`, `src/render/render_layouts.h`, `src/audio/audio_records.h` | records named by hand in `rules/types.json` |
| `src/game/game_vars.h` | fixed-address game variables, one struct per 64 KB page of RAM; names and comments come from `globals.h` |
| `src/game/shapes.h` | placeholder shapes (`Shape_w0_w2`: words at +0 and +2) for pointers whose record is not understood yet |
| `src/*/frame_layouts.h`, `tools/native/frame_layouts.h` | one struct per routine for its 68000 stack frame |

`src/game/record.h` is written by hand. Each generated struct has a literal
offset and a negative-array-size check for every field, so a compiler that lays
it out differently fails to build; the accessors themselves use the literal
offsets and expand to the same `rd_`/`wr_` call as before. Everything is plain
C99, because the Amiga builds use vbcc.

## Scripts

- `recfix.py` is the core: it finds constant-offset accesses, builds each
  type's layout from the offsets and widths the code uses, writes the headers,
  and rewrites the call sites (see its docstring for the rules syntax).
- `gamevars.py` does the same for accesses at fixed addresses in game RAM.
- `ternary.py` turns `rd_u8(c ? A : B)` into `c ? rd_u8(A) : rd_u8(B)` first.
- `autoframes.py`, `autotypes.py` generate rules for what the hand-written rules
  do not cover: one struct per routine frame, and a shape per remaining pointer
  role.
- `manual.py` makes the few hand edits the generators do not own.
- `suggest_control_records.py` proposed `rules/auto_records.rules` once; it is
  not part of the run.
- `rules/` holds the hand-written rules and type definitions.

## Running

    tools/records/regenerate.sh

The generators rewrite raw accesses, so they cannot run on the converted tree.
The script makes a git worktree of the commit before the conversion, runs them
there, and compares the result with `src/` and `tools/` here; it should report
that they are identical. `--keep` leaves the worktree to inspect.

To change a layout, edit `rules/`, run with `--keep`, and merge the difference
from the kept tree into this one. Do not copy whole files over: edits made after
the conversion would be lost.

    tools/records/verify_behaviour.sh --adf /path/to/fa18.adf

builds the pre-conversion game and this tree's, runs both headless on several
demo scenarios, and compares the RAM dump, last frame, audio, status JSON and
flight trace byte for byte.

## Things to know

- `GAME_GET(T, base, field)` reads with the field's *declared* type. Changing a
  member's type changes what every plain `GAME_GET` of it returns (a flip from
  `s16` to `u16` once broke an `== -1` test), so check its uses first. The
  generators fix each field's type the first time it is decided.
- Most control-record fields keep offset names (`f56`) because nothing in the
  repo says what they are. `Shape_*` names only describe width and offset.
- The `Slot` type in `rules/types.json` is unused: its rule sits under the wrong
  `@file` in `rules/math.rules`. Fixing that changes the generated output.
- vbcc has not been tried on the result.
