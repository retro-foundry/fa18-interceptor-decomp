# Typed record accessors: generators

Game memory is the original big-endian 68000 image, reached through
`rd_u16(addr)`, `wr_u32(addr, v)` and friends (`src/game/memory.h`). The code
used to compute addresses by hand (`rd_s16(record + 0x0C)`); it now reads and
writes fields as members of packed structs overlaid on the image with
`GAME_REF` (`src/game/record.h`):

    GAME_REF(ControlRecord, record)->height
    GAME_REF(Vars_C4, Vars_C4_base)->view_mode = 2

Members are read as stored, so this is right only on big-endian targets (the
Amiga) and has no range guard; the desktop and web builds do not compile it.

These scripts did that conversion and generated the layout headers. Their
output is checked in, so you only need them to change a layout, name a field,
or confirm that the checked-in files still match.

## What is generated

| Header | Contents |
|---|---|
| `src/game/records.h`, `src/world/placement_records.h`, `src/flight/record_layouts.h`, `src/render/render_layouts.h`, `src/audio/audio_records.h` | records named by hand in `rules/types.json` |
| `src/game/game_vars.h` | fixed-address game variables, one struct per 64 KB page of RAM; names and comments come from `globals.h` |
| `src/game/shapes.h` | placeholder shapes (`Shape_w0_w2`: words at +0 and +2) for pointers whose record is not understood yet; the ones nothing uses any more were removed |
| `src/*/frame_layouts.h`, `tools/native/frame_layouts.h` | one struct per routine for its 68000 stack frame |

`src/game/record.h` is written by hand. Each generated struct has a literal
offset and a negative-array-size check for every field, so a compiler that lays
it out differently fails to build. The generators first write per-field
`GAME_GET`/`GAME_SET` macros; `structify.py` then replaces every call with the
member access and deletes the macros. The structs need GCC (`packed`).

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
- `structify.py` runs last and turns the accessor macros into struct member
  accesses (`GAME_ADDR(T, base, member)` and `rd_`/`wr_` remain for indexed
  accesses past a struct).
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

## After the conversion: reducing GAME_REF and checking it

The tree was converted with the generators above; the later work (fewer `GAME_REF` calls,
typed locals) used these, all of which run on the converted tree:

- `objdiff.sh BASE_REV FILE...` compiles each file at BASE_REV and now with the game's flags and
  reports `same`, `differ` (instructions changed) or `GREW`. Run it inside `nix develop .#local`
  (outside it there is no m68k compiler and it prints `oldfail`). A hoisted pointer usually
  changes the instruction stream but should not grow it.
- `verify_hoist.py REV [FILE...]` undoes the `T *v = GAME_REF(T, p);` hoists in both versions and
  checks the sources are then equal. It does not recognise declarations that were reformatted.
- `hoist_refs.py`, `hoist_exprs.py`, `pointer_locals.py` introduce those hoists and byte cursors;
  `retype_typed.py`/`retype_greedy.sh`/`greedy_apply.sh` retype address handles and keep a file only
  if its code does not grow.
- `shape_reads.py` rewrites read-only `GAME_REF(Shape_X, a)->member` as
  `((type)stream_word|long|byte(a + offset))` (`src/game/stream.h`), `shape_refs.py` does the same
  for a hoisted `Shape_X *v = GAME_REF(Shape_X, a);` and its uses. Offsets and types come from
  `shapes.h`. Both cost code (one range check per access instead of one per pointer), so check each
  file with `objdiff.sh` and keep the files where the growth is acceptable.
- `prune_dead.py LINK_LOG` removes functions the linker's `--gc-sections` dropped and nothing else
  mentions; build the log with a `-ffunction-sections -Wl,--gc-sections -Wl,--print-gc-sections`
  variant of `scripts/build_amiga_gcc.sh` and check the collected executable is byte-identical.
- `tools/equiv/run_all.sh BASE_REV` runs the host differential harnesses (old from git against new,
  random inputs on the real game image) and reports a difference when only the new code makes an
  out-of-range access. Add a deliberate mutation when you write one, to prove it can fail.
  `tools/equiv/turn_rate_check.c` compares the typed table reads with the old ones exhaustively.

`GAME_REF` and `GAME_PTR` check their address when the pointer is created, not when it is used.
Hoisting one above an `if`, `goto` or early return that used to skip the access can make the game
abort with "native data range invalid" on an address the old code never touched (a frame
reference for `frame - 5` with frame 0 did exactly that). Create the pointer where it is first used,
or as `cond ? GAME_REF(...) : NULL`.

## Things to know

- `GAME_GET(T, base, field)` reads with the field's *declared* type. Changing a
  member's type changes what every plain `GAME_GET` of it returns (a flip from
  `s16` to `u16` once broke an `== -1` test), so check its uses first. The
  generators fix each field's type the first time it is decided.
- Most control-record fields keep offset names (`f56`) because nothing in the
  repo says what they are. `Shape_*` names only describe width and offset.
- The `Slot` type in `rules/types.json` is unused: its rule sits under the wrong
  `@file` in `rules/math.rules`. Fixing that changes the generated output.
- `regenerate.sh` compares against a base commit older than later upstream changes, so it reports differences in files these scripts do not own.
