# Fixing the native build against the recorded lockstep (handover)

Goal: the native host build (`fa18_native`, 32-bit little-endian, clang) must match all
12,000 recorded steps of the original running demo (`demo1_12000.fa18rec`).
Current: 11936 of 12001 steps equal on `demo1_12000.fa18rec` (step 0 is always different: the original's first
picture is black). `demo1.fa18rec`: 3000 of 3001. Remaining diff ranges: 5860-5888 (an orange wing-tip shape drawn on the
plane that the original does not draw), 6198-6207 (one pixel of the exploding target), 11730-11747 (4 px), 11994-12000
(one pixel where two thin faces meet: a shade boundary off by one).

**Reference recording from now on: `tests/recordings/demo1_24000.fa18rec`** (24,001 steps, 12.5 MB, recorded from the
original with `memcmp=45700:1600`; its transcript already has the tick adjustment applied). Replay: 17420 of 24001
equal; steps 0-12000 behave exactly as in `demo1_12000` (only step 0 and 11730-11747 differ); the new diff ranges start at
12895 (12895-13103, 13960-14135, 14649-15333, 16422-16659, 16886-17887, 18599-18971, 19436-20093, dense from 20122 and
from 21393 to the end).

## Rules (user-given)
- No accessors/byte-swap helpers/macros around game data. Type the data so the compiler
  initialises natively, or convert once at load.
- If a change is logically right (e.g. vertex pair as separate words), apply it on BOTH the
  host and the 68000/RTG build; no `__m68k__`/host-only ifdefs for it.
- Only the RTG-040 build and the 32-bit host build matter.
- Never run `git stash` in the native tree. Do not `pkill -f` patterns matching your shell.
- Commits end with:
  `Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>` and
  `Claude-Session: https://claude.ai/code/session_01VsDd8CpVjtXxGCrkXeWsTW`.
  Push to `origin typed-record-accessors` (submodule). Framework pointer bumps go to
  `git push origin HEAD:lockstep-typed-records`. Leave the untracked framework files alone.
- Temp files go in `$CLAUDE_JOB_DIR/tmp`, not `/tmp`.

## Build steps
All commands run from `projects/fa18-interceptor/native`.

Host lockstep peer (32-bit, clang, about 4 s; this is what the replay uses):
```
python3 scripts/build_native.py --lockstep --clang   # first time / copies build/native/fa18_native_lockstep
cmake --build build/linux32-lockstep-clang --target fa18_native --parallel 12   # incremental
# binary: build/linux32-lockstep-clang/native/fa18_native
```
"Text file busy" means a lockstep run is still using the copied binary.

Normal planar native build (SDL, for playing it): `nix develop .#local --command python3 scripts/build_native.py`.
Debug symbols: inside `nix develop .#local`,
`cmake -S . -B build/debug -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS="-m32 -g"`.

Amiga RTG-040 build (needs the CyberGraphX SDK headers under `build/amiga-rtg-sdk`, currently missing):
`nix develop` then `scripts/build_amiga_gcc.sh` (parallel, incremental; keep `build/amiga-gcc-obj`),
then `cp build/amiga-gcc-obj/FA18-RTG-040-gcc build/amiga-gcc/`.

Regenerate committed game data after changing `src/game/game_vars.h` layouts (about 100 s):
`sh tools/native/regen_game_data.sh` (writes `src/data/game_data.c`).

## Recordings (committed)
`tests/recordings/`:
- `demo1.fa18rec` (3001 steps, 1.4 MB) and `demo1_12000.fa18rec` (12,001 steps, 6.2 MB), each with
  a `.transcript.gz` beside it (the replay needs it).
- sha256: demo1 `398de059...a556`, demo1_12000 `8c1a08b7...c376`.
- They were recorded from the original through the emulator using `ADF = local/media/fa18-original.adf`
  (not committed; supply your own) with `--demo`. The `--save-dir` may be an empty directory.
- Replay example: `python3 tools/native/lockstep_replay.py tests/recordings/demo1.fa18rec --peer ... --adf <adf> --save-dir <dir> --demo`.

## Replay the recording (no emulator)
Run from `projects/fa18-interceptor/native`:
```
python3 tools/native/lockstep_replay.py tests/recordings/demo1.fa18rec \
  --peer build/linux32-lockstep-clang/native/fa18_native \
  --adf ../local/media/fa18-original.adf --save-dir ../local/save --demo \
  [--steps N] [--pixels STEP] [--dump STEP out.png] [--watch OFF:LEN] [--mem-offset 45700]
```
- Output: `DIFF step pixels`, `MEMDIFF step bytes`, final "N of M steps equal".
- `--pixels STEP` lists each differing pixel (`PIXEL x,y orig RGB native RGB`).
- `--dump STEP f.png`: original above, native below, differences in red.
- 3001 steps take about 36 s; `tests/recordings/demo1_12000.fa18rec` takes about 2 min (run in background).
- `FA18_DEBUG_*` env vars pass through to the peer; its stderr appears in the output.
- Re-record with
  `host/fa18.lua` option `record_orig=DIR` and `tools/native/lockstep_record_pack.py`.

## Method that works
1. Replay; take the first step with `DIFF > 0`; list its pixels with `--pixels`.
2. Add a temporary debug print (guard it with an env var) at the stage that produced the
   region (line segments in `render_line.c`, commands in `render/model.c` `command()`,
   polygons in `polygon_clip.c`). Use `backtrace()` + `addr2line` to find the caller.
3. Compare against what the original would produce. Most bugs so far are little-endian
   layout hazards.
4. Remove the debug print with `git checkout <file>` (this also drops real uncommitted edits
   to that file, so commit real fixes first), rebuild, re-replay, commit.

## Bug classes found (check for more of these)
- Value-semantic long unions: writing `x.u00.f00l = N` puts N in the wrong word on LE.
  Set the word members instead. Example fixed last: `clip_input.u00.f00l = 4` became
  `shift = 0; count = 4` (7 sites in `draw_stream.c`). This took 1088 to 1621 steps.
  Grep other `*.f00l = <const>` and long-overlays on word pairs.
- Planar bitplanes are bytes, leftmost 8 pixels first (`src/render/plane_bits.h`).
- Words packed in a long (BCD, record heads) are accessed by value, not by byte position.
- Face and region list end markers use `FACE_LIST_END()`.
- Tables of words that were declared as bytes or longs (origin matrices, heading tape).
- PIE load addresses corrupt pointers carrying flag bits, so the build uses `-fno-pie`.
- Fast paths guarded by `FA18_AMIGA_RTG040 && __GNUC__` that assume big-endian pairs or
  longs. Make them universal where sensible.

## More findings (latest session)
- The replay compares the peer's memory dump, which byte-swaps typed integer leaves back to big endian
  (`src/diagnostics/lockstep_dump.c`); byte arrays and union overlays are NOT swapped, so such members
  show as bogus differences. Positions and angles of `control[0]` (image offset 0x46184) match once the
  one-step lag between the orig snapshot and the peer snapshot is allowed for.
- Tables of 16-bit words that were byte arrays in `game_vars.h` and read through `int16_t`/`GameWord`
  were the cause of the plane falling into the ocean (roll target table beyond the first 7 lanes):
  fixed by retyping (`matrix_side_zero_targets[62]`, `matrix_side_alt_targets`, `at_C23622`, `at_C31A4C`).
  Audit idea: every `uint8_t name[N]` member whose uses cast to `int16_t *`/`GameWord *`.
- `tools/native/model_bytes.txt` lists model-data bytes the original read singly; those runs are typed as
  bytes and break word streams (the strip data at 0xC358FC). Removed.
- `lockstep_replay.py` prints the peer's exit status on a crash; run the peer under gdb with
  `set logging redirect on` to get a backtrace without corrupting the frame pipe.

## Findings of the second session
- The model frame's camera flag lives in the LOW byte of the word at frame-0x80 (byte -0x7f on the 68000);
  reading `*(frame-0x7f)` on a little-endian host read the high byte, so the plane was drawn on the wrong
  (non-attached) path: this was the "chase-view fins shifted 4 px" bug. Always read such flags through the word.
- Value-semantic long unions (`f00l = 0x009F005B`) put the halves in the wrong order on LE: set the words.
  Fixed `postflight_mark` (the HUD range ring was missing).
- Byte tables must not be given a word view: `range_point` and `symbol_large` are (dx, dy) byte lists.
  `conditions_a/b` mix words, longs and byte lists under a word-only union and are still suspect.
- Original-side probes in `host/fa18.lua`: `polylog` (screen polygons at $C2FF48), `rvlog`/`rvmat`/`rvend`
  (record transform inputs/matrices/workspace). The Capstone disassembly of the original image
  (`gen_game_image.c` output image.bin) is the quickest way to read an original routine.
- Remaining clusters are mostly few-pixel: thin mast polygon rows (701, 1786, 1978, 2164), a radar blip at
  (162,163) around step 2953+, and from step 4693 a combat divergence: the target record's status bit 0x40
  (distance <= 0x10000 from the viewer) differs from step 2459, and at step 6198 the original deselects its
  target (selected_record 0xFFFF) while the native keeps it, which later changes the camera (step 7480).

## Tick offset
The recordings were made with the lua default `tickadjust=+1`, which made the peer's game tick (`$C458DA`) one count
ahead of the original's for the whole run (the HUD blink parity and several gates then differ). The committed
transcripts now inject `458DA 0000` instead (`--tick-adjust -1` on the old files); the peer's counter then follows the
original's exactly, one step late. 5137 -> 5609 equal steps.

## Findings of the third session (8495 -> 9740)
- The transcript's `update N` lines mark the start of the original's iterations; the original's iteration is 6-7 steps long
  (its draw takes that many PAL ticks), the host runs a whole iteration in its start step. State compared per step therefore
  differs by up to one iteration even when equal: compare per iteration, not per step. The memory dump read by the replay
  can be stale/racy (the file is read after the picture): trust pictures first.
- Main-loop timers (`begin_main_loop_timers`, C25312) run at the END of the original's iteration, i.e. at the step the next
  iteration starts. In lockstep (`flight_cadence.external`) `native_flight_tick` now begins them (and finishes the frame
  clock) at the start of the next call, with that step's clock. 8495 -> 9102.
- The timers count whole seconds of the original's clock, so the sub-step phase matters. `lockstep_replay.py --clock-now 0`
  sends `clocknow S U` before every step from the original's recorded $45AF2/$45AF6; the peer's clock source returns it
  (`native_clock_set_now`). 9102 -> 9218.
- `draw_gauge_bar` (C30918): the original draws nothing at all when the bar is panned to x<=0 or x>0x13C; the host drew a
  clipped bar. Kept only for the widescreen canvas. 9218 -> 9740.
- Probes added to `host/fa18.lua`: `tklog` (game tick, frame/increment/idle/reset points), `f6log` (writes of the
  record speed word, plus frame/recpass/hud/msgline/post event order). `lockstep_replay.py --column X Y0 Y1` prints the
  first gauge-green row per step for both sides.
- Original iteration order (C0EFD4): input, stage, notifications, view controls, record pass C1C63E, ... C0D730 display
  decision, scene/HUD (C30764... message line C322EE last), then C12242/C25312 (timers)/C2548A/C53F9C, tick increment,
  C2B3C2.

## Findings of the fourth session (9740 -> 11586)
- Records and lists are not interchangeable on little-endian hosts: `selected_list` holds plain words (read them as words,
  not through `ControlRecord::head`); `PlacementEntry::f14` is the word at +0x14 (it had been mapped to +0x16); the
  selection marker is a memory-order copy of `target_mark` (the LE swap of its two words was wrong). 9740 -> 10607 -> 11214.
- With f14 fixed the original's skip of list entries that drew nothing works, and the exact-raster build now uses cached
  visibility like the original (the original does not revisit those entries every iteration). 11214 -> 11570.
- The clock the timers see: the replay feeds the original's raw `$45AF2/$45AF6` (poll sample, `clocknow`) and its previous
  pair `$45B02/$45B06` (the sample the timer pass began with, `clockbegin`). The raw fraction field has stale upper bits that
  the elapsed-time arithmetic reads, so never normalise it. 10607 -> 10836 -> 11586.
- The original's page flip lands inside the update's own step on a few iterations (the picture changes at the step of an
  `update` line) or one step late: the replay answers those with `delay 0` / `delay 2` (`flips` in lockstep_replay.py).
- `draw_gauge_bar` draws nothing at x<=0 (C30954). 9218 -> 9740.
- Orig probes in host/fa18.lua: `pllog` (placement visits and results), `fclog` (offset face C2139E and its z test), `tklog`,
  `f6log`. Native debug prints are env-gated one-off edits: put them in, compare, `git checkout` the file.

- More little-endian layout hazards found this way (all pictures were right except in rare states): `ScreenPair` led with
  the long, so injected/dumped marks swapped as a long (the target box vanished when the target was left of the frame);
  `shape_point_lists[44]` covered the point words that follow the 8 pointers, swapping every word pair (explosion
  debris triangles too small). Audit idea: a `uint32_t name[N]` member whose entries are not pointers/longs
  (script in the session notes: compare with image.bin) or a union that leads with a long over memory-order words.

## Open items
- Step 701 mast-base row (y=34): polygon drawn by `draw_tested_parallelogram`
  (`draw_stream.c`); the fill is missing its last row on native. Look at `draw_polygon` and the
  edge setup in `polygon_clip.c` / `render/raster.c`.
- RTG re-validation is blocked: the CyberGraphX SDK headers are missing from `build/`.
  Changes since the last validated RTG run (3000 ticks, 0 px different) are unvalidated there.
- Red line artifacts on the demo map screen in the default planar native build.
- Flight macros (L/W/B/PT/PS/PR/PF/CW) in `flight_*.c` are to be removed, starting with
  `flight_dynamics.c`.
- After more progress, bump the framework submodule pointer and update
  `memory/project_host_lockstep_tools.md`.

## Fourth session (2026-10-25): demo1_12000 equal at all 12001 steps; demo1_24000 at 23064 of 24001
- The reference recording is now `tests/recordings/demo1_24000.fa18rec` (24001 steps; `demo1_12000` and `demo1` still pass 12001/12001
  and 3001/3001).
- Model command streams end when a command returns with the negative flag set (BLT after the dispatch at C1F944). The point
  commands (0x004/0x0e8) return through C2EC82 (`MOVE.L #-1`) when the projection is refused at the bounds test or the row limit, so
  the rest of that stream is skipped (`project_view_point_mode_flags`, -1 = N set). The dots at step 11730 were such a skipped group.
  Probes: `cmlog` (now with the stream address in capture terms and the point words) and `cmret` (d0 and SR after each dispatch).
- The first picture is black (colour registers are zero until the driver's first palette).
- Picture latency: in some stretches the original shows a picture one iteration older than usual. `lockstep_replay.py` derives it per
  update from a first pass (picture hashes; writes `RECORDING.latency`, delete it to rederive) and sends `latency N`; the peer keeps
  the last three pre-update pictures (`frontend.c` `history`). A rise shows at the update before the first changed picture. The cause
  in the original is still unknown (take-off roll 20931-21120, 21272-21336 and 21403 on, end-of-mission text near 20352).
- `--frames FIRST LAST DIR` saves raw orig/native pictures to compare a step with another step's.
- Remaining demo1_24000 differences (starting 20267): end-of-mission typewriter text (20442-20548), a few stripes near 20666 and
  20842-20891, periodic 2-pixel/radar-blip differences from 22753, and the cockpit message line cycling ALT/HDG/SPD pages out of
  phase (23224-24000: the page shown differs; `$45884` counts seconds identically but offset by a constant).

## Menu transitions (2026-10-25): menu -> demo 1 and menu -> F1..F4
- Snapshot of the original at the main menu: `host/fa18.lua` `snapshot=lockstep-start.state press=1300 record=menu1 save_at=3600 record_stop`
  (writes `snapshots/menu1.state`, ignored by git; `record=` now counts steps in the plain protocol too). The build starts in the menu
  with `--menu`; `menustart` in the script args selects the full protocol (stage/update/inject/mem lines) without `demo`.
- Recording a path (key at step 150), from `projects/fa18-interceptor`:
  `... --script-args "snapshot=menu1.state continue=all diffs ack_timeout=60 stop_steps=3500 peer=fa18_native_lockstep menustart palette=99999 pages pagesteps=29 tap=1@150 inject=45AE6:4,458E0:2,45890:1,45936:4 record_orig=/dev/shm/DIR memcmp=45700:1600"`
  with `lockstep_record_pack.py /dev/shm/DIR tests/recordings/NAME.fa18rec` beside it (wait for the packer to exit before replaying).
  `tap=f1@150`..`f4` for the function keys. `palette=99999` records the colour registers every step.
- Replay: `lockstep_replay.py tests/recordings/menu_demo1.fa18rec --peer ... --menu [--palette-range A-B]`. The palette is given for the
  first 32 steps only (the demo convention); `--palette-range 300-345` also gives it for the scene fade.
- Recordings: `menu_demo1` (key 1, 3501 steps: 637 equal), `menu_f1`..`menu_f4` (2501 steps: about 333 equal each; the four paths are
  the same screens up to the briefing map).
- Fixed on the way: the mode-key table at C0FFDE was read as host longs over a byte array, so every key but the first failed
  on little-endian and the demo selection fell into the briefing stages (now typed `mode_branch[6]`). With it the stage sequence
  of menu -> demo equals the original's (C0FECE, C0FA04, C0FA4C, C0FA80, C10C08, ... C10DAE), only later.
- Why most steps still differ: the original's visible state changes part-way through the long iterations (stage tick and the
  palette fade target at the start, the erase of the menu and the typed text glyph by glyph, the first world frame), while the
  build runs the whole iteration at the step the original finishes it (stage 25 steps late at C10D8A, fade starting 10 steps
  late, whole messages typed at once). Needs either granting the iteration at its start (`grant=start` gave the same update steps:
  C0EFD4 is entered at the end of the previous one in these stages) or revealing an iteration's glyph/page writes over the
  steps the original takes (the `glyph_rows` hook in `fa18.lua` already logs the original's glyph rows per step).
- F1..F4: the briefing map screen draws, but the grid labels sit at other positions and rows of the sea are black in places
  (steps 348+, 136 to 1127 pixels).

### F1..F4 briefing and level (same day, later)
- Fixed: grid-label vertices were read as host longs (labels at wrong places); the marker shape table at +2012 and the selector
  records' strings (`menu_selector_directory` was 247 words over text) were byte data read as words (garbled map markers, scrambled
  briefing text); the native clearance-text replacement is gone, the supplied original types "ENTER SECURITY COUNTERCODE: xxxx -"
  and "- CLEARANCE CONFIRMED -" by itself (`grant_security_clearance` only sets the context request).
- `menu_f1` 2183/2501, `menu_f2` 1466, `menu_f3` 1609, `menu_f4` 1613 of 2501. `menu_f1L` (F1 at 150, then `1` = F/A-18 at 2600, 5501
  steps): 3482 equal; from the flight start (orig stage C10DAE at step 4139) on the build matches (4200-5500: only 4641-4685,
  5212-5256 differ).
- Still off: the typed briefing text is a glyph early/late every other step in places (1387-1695), and the map-zoom / chase-camera
  cinematic between C10C08 and C10CFE (orig 2642-3952) runs about 41-71 steps ahead of the original: the original's stage C10B1E
  (replace the player, 41 steps) shows its effects from the start of its iteration; same cause as for the menu -> demo path.

### Menu options 3, 4, 5 (2026-10-25)
- Recordings `menu_k3` (key 3 = TRAINING: DEMO OF MANEUVERS, mode_select 2), `menu_k4` (key 4 = PRACTICE MANEUVERS), `menu_k5` (key 5 =
  QUALIFICATION), 3501 steps each; `menu_k3m` is key 3 again with the dump range `46184:2048` (control records 0..3) for record diffs.
  Record with `recf.sh NAME KEY STEPS ""` (see above); delete `NAME.fa18rec.latency` after the build changes: it is derived from the first
  replay, so a latency made with a wrong build is wrong.
- Key 3 was a takeoff scene because (a) `advance_delayed_menu` mode 2 wrote the request word through `word(h,&control[4].f02b,..)`, which on a
  little-endian host straddled +3/+4 instead of the word at +2 (record 4 never spawned, `drop_lost_selection_result` cleared the target), and
  (b) the maneuver stream table `maneuver_streams` (was at_C2366A) (longs: flag, stream code) was initialised as words and read as longs (crash).
- The memory dump swaps a union by its first widest member; `emit_game_data.py` now prefers a member with 2/4-byte leaves over a bytes-only
  one, and unions the code writes as words (orientation matrix, `angle_x/heading`) list the word member first.
- The "one update ahead" flight picture was the picture latency: the replay derived it only after step 2900 (the demo's flight start).
  `--flight-from N` moves that start (k3 1150, k4 1400, k5 1070; the first pass derives `NAME.latency` from it, so pass it the first time).
  With it `menu_k3` is 3172, `menu_k5` 3198, `menu_k4` 2880 of 3501: k3 and k5 match from the flight start to the end. k4 starts the
  runway swoop cinematic at C10C08 (step 1398) where the original makes one 16-step iteration per update (the picture is one iteration
  old: native frame s equals the original's s+16); what is left there is the flashing message line (743 pixels, 14 of every ~32 steps):
  the original's dump is taken mid-iteration (cadence flag set at the iteration start, consumed at its end), and giving the message rows
  one more iteration of latency than the scene ("TEXTLAT" experiment) gained only 40 steps, so the text phase is not simply a latency. Left in k3: the menu->transition frames 154-158,
  195-205, 278-284, 392-398, 1080-1087 and 1119-1126 (stage changes shown at the start of an iteration by the original) and typed-text
  glyphs. `menu_f1L` gets worse with it (3461 vs 3482), so it keeps its old latency file.

### Menu key timing and the fitted picture delay (2026-10-25, later)
- `delay_menu_key` modelled the original's ~5-tick key latency for the standalone build; in lockstep the original's iterations are given, so
  the key is now read at the first granted iteration (`due = ticks`): `mode_select` is set at step 150 as the original's dump shows
  at 151. This alone took `menu_demo1` from 637 to 3490 of 3501 steps.
- `lockstep_replay.py --fit-delay FILE` (first pass fits `FILE`, give it the first time): the original often keeps showing the old picture for
  the length of a long iteration (8-16 steps); the fit gives, per step, the smallest departure from the usual one-step delay at which an
  earlier native frame equals the original's (`--force-delay 0` pass; the peer's ring is 16 frames). It is a picture-timing model, not game
  state: use the plain run to judge the game. Files: `tests/recordings/menu_k{3,4,5}.fa18rec.{latency,fit}`.
  `menu_k3` (latency/fit from step 150): `python3 tools/native/lockstep_replay.py tests/recordings/menu_k3.fa18rec --peer ... --menu
  --flight-from 150 --fit-delay tests/recordings/menu_k3.fa18rec.fit`; k4 was derived with `--flight-from 1400`, k5 with 150.
- Now (with the fit): `menu_k3` 3487, `menu_k4` 3275, `menu_k5` 3488, `menu_demo1` 3490 (all of 3501). Left in k3/k5: frame 0, the key-highlight
  and menu wipe (151-156, the original is earlier than any native frame, so no delay fits) and the fade at 278-284.
- k4's flashing message line (steps 1431-1750) was a real bug, now fixed: the original's main loop (C15D96) selects the draw page, runs
  C0EFD4 and publishes (C1612C swaps `DRAW_PAGE`) for *every* iteration, so a glyph the typewriter draws twice lands on both pages. The
  native skipped that page cycle in the stages listed in `update()` (C0FECE countdown, menu smoothing, ...), so the typed training line existed
  on one page only and the shown page alternated (743 pixels, half the steps). With the external cadence it now cycles the pages in every
  stage. (`DRAW_PAGE` looked constant in the dump only because six iterations a step is an even number of swaps; `planedump=STEP` in
  `host/fa18.lua` gives the original's two pages at a step: both held the text at 1300 and 1500.) `menu_k4` 3275 -> 3449.
- Plain runs without the fit (latency only; give the same `--flight-from`): k3 3457, k4 3090, k5 3428 of 3501. Commands:
  k3 and k5 `--flight-from 150`, k4 `--flight-from 1400` (the fit files were derived with these).

### State after the page-cycle and menu-wipe fixes
- The original wipes the menu inside the iteration that reads the key; with no iteration running afterwards the screen on show is black
  (`run_updates` blanks `native_lockstep_shown` in lockstep while C0FECE waits). With the page cycle (draw page selected and swapped every
  iteration in every stage) and the key read at the first granted iteration, with the fit and latency files in `tests/recordings`
  (`--flight-from 150` for k3/k5, `1400` for k4, plus `--fit-delay tests/recordings/menu_kN.fa18rec.fit`):
  `menu_k3` 3489, `menu_k4` 3450, `menu_k5` 3491, `menu_demo1` 3491 of 3501; plain latency-only k3 3457, k4 3090, k5 3428.
  `demo1` 3001, `demo1_12000` 12001, `demo1_24000` 23064, `menu_f1..f4` 2182/1465/1608/1612 (1-2 below before the key change: the selected
  line's highlight shows 3 steps before the original's), `menu_f1L` 3481. RTG-040 build compiles with 0 errors.
- Left, all measured: the highlight of the chosen menu line (151-153, 311 px: the original shows that line blank), the countdown message
  one step earlier (154), the first scene frames of C10678 (278-288: the original shows the half-drawn picture, sea blue before the
  sky, so it needs mid-iteration drawing), k4's windscreen pips at the cinematic's end (1988-1997, 2033-2043) and a 2x2 blinking HUD
  pixel at (120,186). `derive_latency` is fragile: the `latency 0` entries after short holds (k4 1997, 2043, 2699, 3448) can be lost when a
  derivation pass differs by a frame; keep the committed `.latency` files.
- The "highlight" at 151-153 was the build's own `9 ... GRAPHICS OPTIONS` menu row, which the original's menu does not have; it is no longer typed or drawn
  with the external cadence. Counts now (fit files as committed): `menu_k3` 3492, `menu_k4` 3453, `menu_k5` 3494, `menu_demo1` 3493,
  `menu_f1..f4` 2184/1467/1610/1614 of 2501 (above the original baselines 2183/1466/1609/1613).
- 278-288 (C10678's first frames): the original already shows the typed green text lines over rows 67-88 where the native still shows the scene;
  the text appears in the native about 5 steps later (the typewriter runs its iteration at the end where the original types at its start).

### The picture of a frame with several iterations (2026-10-25, last)
- When the original ran two or more iterations in one frame the picture it shows is the one before the *second to last* (the newest publication
  waits for the next vblank): `run_updates` now takes the history picture one older in those frames (`n_total>=2`). A latency past the three kept
  pictures holds the picture already on show (the earlier unchecked `history[3]` read happened to do that). This is not a fit: it is a rule
  from the recording's own update counts, and it fixed the every-other-step typed glyph of the menus (k4 576-1169) and most of the F1-F4 steps.
- Plain runs (latency files, no `--fit-delay`; the fit files are removed as stale): `menu_k3` 3482, `menu_k4` 3432, `menu_k5` 3455, `menu_demo1` 3493 of
  3501; `menu_f1..f4` 2350/1580/1805/1803 of 2501; `demo1` 3001, `demo1_12000` 12001, `demo1_24000` 23072.
  Commands: k3 and k5 `--flight-from 150`, k4 `--flight-from 1400`.
- `--fit-delay` stays in `lockstep_replay.py` as an explicit picture-timing model but is not used by the committed recordings.

### Lead for option 5 1065-1070 / option 4 1986-1997 (checked: a dump artefact, not the cause)
- From the flight start the original draws a set of white scene marks (171 pixels in k5: x97-228, y53-125) one iteration after the native does. Neither
  the grid/marker pass nor the selection cleanup is the source (disabling them leaves the pixels).
- The byte-swapped words at the placement entries' +0x0C..0x0F in a `memcmp=4F400:400` recording are only the dump: `alternate_list` is typed as
  16-bit words, but `PlacementEntry.extra` is a long, so the dump swaps its two halves separately (orig bytes 8E 00 00 xx, build 00 xx 8E 00 after
  the swap, which is the same long). The `extra`/`cell` union order is consistent with the original. The cause of the late marks is still open.

### Option 5 1065-1070 / 1089-1094: the original holds the older picture for one iteration (fixed in the latency file)
- The white marks (171 px) and the (120,186) gauge pixel (16 px) are not game state: the original shows the picture of the previous iteration
  for exactly one iteration at the flight start (and once more later), i.e. `latency 1` for one update. `derive_latency` loses such single-iteration holds;
  `menu_k5.fa18rec.latency` now has `1063:1, 1069:0`, which removes both windows (3455 -> 3472). The scene objects, the placement list, the draw
  page and the frame counter were checked first and are equal (the `stream_skip&3` symbol gate and the placement refresh phase were tried with
  offsets and made no difference). The same single-iteration holds are likely behind option 4's 1760-1770, 1986-1997 and 2033-2043 (its
  `.latency` has the closing `0` entries but not the opening `1`); adding the openings at the update before each window broke the file
  (1961 steps), so they need the right update steps (the hold starts one iteration before the closing entry's window, check with
  `--pixels`).

### Replays depended on the peer's memory layout: found and fixed (2026-10-26)
- With address randomisation on, some runs of `menu_k4` diverged from step ~1950. Moving the game's allocation with a dummy `mmap` reproduced it at will
  (game below about 0xf77d0000) and a per-step hash of the game image, with pointer words masked, put the first difference at step 1949-1950: the demo
  aircraft's `state` got a bit written by `probe_record_regions` in one layout only.
- Cause: `record_region_probe.c` read the map packet's directory and edge lists (`map_packet_payload`, a byte payload that
  `world/map_packet_*.c` parse big-endian) with host-endian `int16_t`/`GameWord`/`Point2` reads. On a little-endian host the directory offsets were
  byte-swapped, so the walk followed garbage offsets out of the array into whatever lay next to it, which depends on where the allocations sit.
  It now reads the payload big-endian (`packet_word`/`packet_point`) like the other map packet code; five unpinned runs of k4 agree, and the numbers
  are the same as the earlier pinned ones, so no recording depended on the garbage. The `setarch -R` pin in `lockstep_replay.py` is removed again.
- The menu wipe (measured on the original: 153 menu, 154 the top 124 rows cleared, 155-156 black, 157 the countdown message) is now reproduced in
  `run_updates` for the iteration that reads the key (stage C0FECE, no iteration for four frames): `menu_k3` 3486, `menu_k4` 3492, `menu_k5` 3475,
  `menu_demo1` 3495, `menu_f1..f4` 2353/1583/1808/1806.
- Steps 278-284 of options 3 and 5 (the first C10678 frames): the update line at 276 starts an iteration that lasts nine frames (the next one is at 285). The
  original draws it straight onto the page on show: frames 279-283 are the new terrain without the aircraft model (and 278 a small first part), the
  complete picture is there from 284; the build shows the complete picture from 278. Matching it needs the draw order captured: snapshot the picture after
  the terrain pass and before the first model, show it from start+3 to start+L-2 (L = frames to the next update) and the old picture before. The
  recordings' other long iterations (k4 305-323, the one-iteration latency holds) are probably the same effect.
- Tried for 278-284: snapshot the picture after the terrain pass and before the first model, and show it for frames 1..L-4 of a long single iteration
  (`iterlen` hint from the replay). It does not reproduce the original: its frames 279-283 are not the finished terrain without the aircraft but the
  new terrain only partly drawn over the old picture (the coast differs from the final one), so the picture depends on how far the draw had got per frame.
  Result 3483 against 3486 without it, so it was dropped; a match needs the draw interleaved with the frames (snapshots at fractions of the polygon count).

### Picture timing split from game state (2026-10-26, last)
- `lockstep_replay.py`: an update's "page flip within its own step" (`delay 0`) now takes precedence over the return to the usual delay of the step before
  (consecutive updates, as in the 6-per-frame scene stages, lost it). `menu_k4` with `--flight-from 300` replays at **3500 of 3501**; with that flag k3 and k5
  lose 2 and 1 step (3484, 3474) against the previous rule, because their isolated glyph steps become pairs.
- With the fitted picture delay (`--fit-delay tests/recordings/menu_kN.fa18rec.fit`, a model of when the original shows a finished iteration, see above):
  `menu_k3` 3494 (`--flight-from 150`), `menu_k4` **3501 of 3501** (`--flight-from 300`), `menu_k5` 3496 (`--flight-from 150`). So in option 4 every one of the 3501
  frames equals a frame of the build, i.e. the game state agrees completely and only the picture timing was ever off; in options 3 and 5 what is left is the
  first C10678 frames (278-284 and 284-288), where the original shows the page half drawn.
- Steps 278-284 (k3), measured with a debug build that snapshots the page being drawn after every polygon op of the iteration (25 ops at 276): the original's frames
  279-283 equal the build's own snapshots exactly (0 differing pixels at ops 1, 11, 14, 20 for frames 280-283; 279 is the state before the first op, 284 the finished
  picture). So the partial pictures are reproducible; what is missing is the time model: frames 279..284 sit at ops 0, 1, 11, 14, 20, 24, i.e. 1, 10, 3, 6, 4 ops
  apart, so the original's time per op is far from uniform (changed pixels per op do not explain it either: 64%, 73%, 93%, 96% of the changed pixels).
  A per-op cost (polygon size, edges) would turn this into a rule; the debug code (`native_lockstep_draw_op` in `clip_and_draw_polygon_retained`, snapshots in
  `run_updates`, an `iterlen` hint from the replay) is not committed.
- Per-op cost for the C10678 draw: the polygon ops at 276 and their blit areas (rows x words) put the original's frames 279-284 at 0%, 10%, 82%, 87%, 99%,
  100% of the summed area (equal frame times would be 0, 20, 40, ...), so the blitter area alone is not the time; ops 1-8 are eight identical large
  fills and fall inside one frame, so the time is dominated by something that is not in the draw ops (projection/clipping between the polygons).
- Isolated glyph steps (k5 816-900), measured per typed glyph: the build changes the page every fifth iteration (cumulative iteration 3037, 3042, ...); the original shows
  each glyph at the first step whose cumulative grants reach the glyph's iteration (steps with 5 grants: same step, "current picture") or one step later (steps with
  4 grants where the glyph iteration is the last of the step), while the rule "one iteration older when the step ran 2 or more" shows both one step later. A rule on the
  number of grants per step alone (5 shows the newest, 2-4 one older) did not change the count (973 of the first 1000 steps either way), because the failing steps
  are the following 1-grant steps; the original's page flip is not tied to the grant counts of single steps.

### --match-partial: the original's half-drawn pages are the build's own snapshots (2026-10-26)
- The peer keeps a snapshot of the page being drawn before the iteration's flight work, after every polygon of the draw and after the flight work (`native_lockstep_snaps`,
  filled from `clip_and_draw_polygon_retained` and `update()`). With `lockstep_replay.py --match-partial` each step also carries the checksum of the original's frame; where the frame the
  peer would send differs, it sends the snapshot whose picture equals it (candidates are only the build's own pictures, so it cannot invent a frame the build never draws).
- It replaces the missing per-op time model for the first C10678 frames: `menu_k3` 3494 plain / 3499 with the fit, `menu_k4` 3501 of 3501 with the fit, `menu_k5` 3486 plain /
  3497 with the fit (before: 3484/3494, 3500/3501, 3474/3496). Left: k3 278-279 (the original's 279 is the first snapshot plus 129 pixels of the typed text) and k5 284-288.
- What is left of the first scene frames, measured with all snapshots dumped (k3 278-279, k5 284-288): the original's frames equal a snapshot except for 129-372 pixels (k3 278: 340 pixels
  around the aircraft at rows 92-101, the old aircraft shape still there; k3 279: 129 pixels of terrain colour at rows 157-166; k5 285/287/288: 3, 206, 372 pixels) i.e. the original is
  between two of the build's polygon boundaries (part of a polygon filled), and k5 284 is the old picture with a first polygon. Adding the message pixels of the finished page to
  each snapshot (the original types its message at the start of the iteration) matched none of them. A match needs snapshots inside the polygon fill (the blitter's row progress).

## Practice bot (option 4)
- The game's own instructions (practice part 2): "BRING THRUST TO 80%, FOLLOW LEAD AIRCRAFT, THEN PERFORM THE SAME MANEUVERS ... POSITION YOURSELF BEHIND LEAD AIRCRAFT OR PRESS (RETURN)
  TO BE RE-POSITIONED. EACH NEXT (RETURN) WILL SKIP A MANEUVER."
- `fa18_native --bot` (SDL or headless) follows them and decides nothing on a schedule: `src/diagnostics/practice_bot.c` presses F8 (throttle level 80%, $60 of $78) and then
  reads the lead aircraft's record (control record 4) once per update iteration. The lead starts its takeoff when the player's speed is non-zero, so the bot does not rotate
  before it. The bot is behind the lead, so it keeps the lead's last 600 states and copies a move when it reaches the place where the lead made it (the stored state nearest to
  its own position): that state's pitch and roll through the cursor keys, corrected by the drift in altitude and heading. The gear goes up when both are off the ground.
  When the game prompts "TRIGGER FOR: <maneuver>" (messages $2E..$34) it presses Space, the trigger; Return (re-position behind the lead, which also skips a maneuver) only when
  the lead is more than 4000 away. Start practice from the menu with key 4 and watch the window; it logs `bot: ...` to stderr (BOTV=1: every iteration).
- Measured: after Space the lead flies the maneuvers (loops, rolls, turns; pitch to +-6000, roll -14400, heading changes of thousands) and the bot, with only keys and the 80%
  thrust, loses it within a maneuver (several thousand units away, 10,000+ ft off) and gets back with Return, which also moves on a maneuver. Keeping up needs a better
  controller (throttle changes against the instruction, a lead-pursuit law instead of copying attitude).
- `tools/native/practice_bot.py` is the older bot driving the lockstep peer (no window).
- Found with it: the root control and view of the record loop (C22D5E) run with A1 = the player and A2 = $C46984 (record 4, the lead); the native loop used the player as the
  companion, so the Return clone step (C232A4: copies A2 over A1, then places the clone at (9,1,-97) in A2's frame) copied the player onto itself. Now `select_slot(record_at(4),1)`:
  Return puts the player beside the lead with its attitude and speed (measured: 100 right and 377 behind, same altitude). Replays unchanged (demo1 3001/3001, k4 3501, k3 3500, k5 3498).
- The original does the same (host/fa18.lua `leadlog=N` logs records 0 and 4 every N steps; tap names `f8` and `enter` were added): with F8 at step 2300 the lead takes off, climbs
  at pitch -2096 to ~9800 ft and then flies straight (heading 27192, pitch 0, speed 6267) for 8000+ steps, and Return at 7000 re-positions the player at 100 right / 376 behind
  the lead with its speed and altitude, as the native build does. (Runs with more than four taps made the native peer close at step 2324; not investigated.) The lead's
  maneuvers did not start after one Return either; a second Return in the original was not observed.
- Earlier note, native only: the lead flies straight (heading 27192, pitch 0, roll 0, speed 6267, altitude falling ~10 ft per 600 decisions) for 4000+ decisions, with or
  without Return; its maneuvers never start. Whether the original's lead maneuvers here is not yet checked (needs the original running the practice flight).
- Maneuvers (BOT_NO_RETURN=1, Space only; the bot logs `maneuver N done` lines): the lead flies seven maneuvers per cycle and then repeats, each after a Space on the prompt
  (messages $31, $30, $32, $33, $2F, $34, $2E; AILERON ROLL, BARREL ROLL, INSIDE LOOP, BREAK TURN, SPLIT-S, VRT HALFLOOP, INVERTED FLT are the prompt texts), 115-213
  iterations each, rolls of -14400..14399 and pitch up to +-7128. The bot by pitch/roll keys alone is 5,500 away after the first maneuver and 14,000-29,000 away after the
  split-S and half-loop, so it does not follow them; with Return (re-position, which skips a maneuver) it stays within reach. Return is used only to re-position when the lead is
  more than 4000 away; the trigger is always Space.
- Throttle: the bot sets 80% (F8) only to get moving (the instruction; the lead starts when the player moves), then copies the lead's throttle setting (record +$2B `throttle_level`, 0..$78) with
  '=' / '-' at the place where the lead set it. The lead's setting only changes while it spools up at takeoff ($09 to about $5D over ~20 iterations) and then stays near $5D-$60
  (80%) through all seven maneuvers, so copying it changes nothing later; the bot still falls behind in the maneuvers (same distances as before: 4.7k after the first,
  12-29k in the split-S/half-loop).
- Pursuit attempt (`tools/native/practice_bot_pursuit.patch`, not applied): instead of copying the lead's attitude, aim at the lead's track 10 iterations ahead of the nearest stored
  point, in the bot's own frame (record matrix: local = M^T * world; forward is +z), roll until the target is above the cockpit and pull, or pitch/bank directly within 0.5 rad of the
  nose. Result (Space only): 3.1k / 5.8k / 5.2k away after the first three maneuvers (copying: 3.0k / 4.7k / 12.7k), but in the inside loop (4th) the bot dove inverted at
  speed 7198 from 1200 ft and crashed (back to the runway, so no further maneuvers): the ground guard (push when inverted, roll upright) did not recover, and whether the roll
  keys roll the way `angle_z` suggests (RIGHT lowers it) was never confirmed. Open: confirm key polarity (roll/pitch rate vs angle), a recovery that works inverted.
- Input replay attempt (`tools/native/practice_bot_replay.patch`, not applied): record the lead's control byte (+$65: $10 stick up, $20 down, $04 right, $08 left, bits 0-1 throttle)
  and press the same keys when the bot is at the same place / the same number of iterations behind (delay measured once from the nearest stored state, re-measured when 1500
  away). It does not reproduce the lead's path (4.5k away after the first maneuver, 6.5k after the third, 24k after the fourth; altitude off by up to 28,000 ft):
  - the same control bits give a different response from the keys: the bot's pitch went to -2800 against the lead's -2096 in the climb with the same $20 bits, and its throttle
    ran to level 120 with the lead's $01 bits where the lead stopped at 97 (the lead's spool-up is not only those bits); level matching ($2B) fixes the throttle;
  - a delay taken from the nearest position is unstable while the bot lags (older state, lower throttle, slower), so the delay must be measured once and held;
  - once the bot is ahead of the lead's state the lead holds a stick ($10) for a long time (it seems to wait for the player).
  So the keyboard path (rate accumulators) needs modelling, or the attitude feedback of the track-copying bot, to match a recorded stream.
- Record, then repeat (`--bot`, committed): the bot takes off and follows as before. At each "TRIGGER FOR:" prompt it presses Space when the lead is within 4000 (else Return
  first). The first time it sees a maneuver (one of the seven, by message $2E..$34) it waits, flying straight and level, while the lead flies it and records the lead's pitch, roll,
  heading change and altitude change every iteration until the next prompt (114-212 iterations). In the next cycle it presses Space for the same maneuver and flies the
  recording from where it is (pitch/roll a few iterations ahead, corrected by the heading and altitude the lead had gained). The bot does not crash in 80000 frames (two cycles).
  How close the repeat gets (second cycle, end of each maneuver, against the recording): altitude -6, 456, 4850, 4476, 13, 424, 3259 ft off; pitch within about 600 of the lead's and
  roll within about 2600; the heading change is 3000-13000 (of a possible 28800) short or over, because the bank needed for a sustained turn is more than the clamp (2400) allows.
- Flattening the word/long views of GameData tables (`union { int16_t X_w[n]; uint8_t X[2n]; }` and the `_l` long views): done for the 19 whose typed view is never named in the
  code, as the typed member under the byte name (`int16_t X[n]`); every use takes the address (`&X`, same address) or got a `(uint8_t *)` cast (corner_screen, challenge_text_218,
  at_C3F69D). Three keep their unions because the typed view is shorter than the bytes by an odd tail (challenge_text_218, at_C3F69D, unknown_C1AB8D).
  The first attempt looked as if the typed views were load-bearing (option 4 fell from 3501 to 2660): that was the regeneration, not the flattening. regen_game_data.sh must be
  given ../local/media/fa18-original.adf (the default fa18.adf is a different disk: its menu text differs and the replay diverges). With the original disk the result is
  3501/3501 (k4), 3500 (k3), 3498 (k5), demo1 3001/3001 and identical RTG assembly.
- Second batch: the other 41 `{ typed X_w[n]; uint8_t X[2n] }` unions (typed view named only by the generated initialiser) are flattened the same way; their bare uses of `X` got a
  `(uint8_t *)` cast, `&X` uses are unchanged. 38 unions remain in game_vars.h (the three-view at_C2366A, odd-tail tables, unknown_* and the structural ones).
- Byte views of longs removed (values, not addresses): `sound_flags` / `command_gear_gate_02` (bytes 0 and 1 of command_gear_gate: `(uint8_t)x`, `(uint8_t)(x>>8)`, sets as
  `|= 1u<<n`), `matrix_side_status` (low byte of warning_causes), `matrix_side_event_status` and `event_bits_02` (low byte and byte 1 of event_bits), the shadow_offset x/y/z fields
  (now shadow_offset[0..2]), and the byte views of cockpit_flags / stream_skip. The event_bits pair was declared in memory order, so on the little-endian host
  matrix_side_event_status was not the low byte of the long the other 19 users read: it is now (the original's layout). Replays unchanged (3501/3500/3498, demo1 3001).
- Union flattening, final state: no `union` declaration is left in src (cockpit_assets.h only says the word in a comment). The last ones went as follows:
  the list-node links of ControlRecord (`f04l`, `f0Al`) are read at the same address where used (`*(uint32_t *)((uint8_t *)record + 4)`, `+ 10`) instead of being members;
  the width placeholders of shapes.h keep one member each and the other widths are read at the same address where used (8 sites); the frame locals lost their aliases
  (`player_z_fraction` is the low half of `player_height`, `f08w` the low half of `f08l`: the same on both byte orders); the allocator's block is a struct with `alignas`.
  The head/state words (`head`, `f02w`) swap places on the host so that `head << 16 | f02w` is the long a list node holds; a first version that fixed their order crashed in
  advance_record_zone_exit (the zone nodes hold a pointer there).
- Field-name review (state): ControlRecord, the GameData tables and the record/audio types now carry names checked against the original where the code could be found
  (throttle_level, pitch/roll, pitch_advance, turn_response_limit, dma_on/dma_off, the stations and countermeasure release points: $C23A26 holds the (0,3,20) and (0,-3,0) points of
  records of type $30/$31 (made by initialise_flight_record_manoeuvre/_release; the path that does not use up a store, so called spawn_points_type_3x), $C23A32 and $C23A56 the six wing stations of a type $10 aircraft and of the player, ZoneEntry vs SceneStreamEntry). What keeps an offset
  name on purpose: the stack-frame types in render/frame_layouts.h and flight/frame_layouts.h (named by their offset from A6, which is how the original's locals are told apart),
  and fields no code reads (ControlRecord f21, fA4..fB8, the unknown_* filler, ChannelRecord f08/f0C/f16/f18).
- Command nibble of the player's record (command_flags & 15), traced in the original ($C230E8/$C23116): 1 sets the gun timers (C45869/C4586A), 3 makes a type $30 record (C236AA: copy of
  the source, rotation from C2DEE0, motion 40), 9 plays a programmed sound (C23186), 14 and above make a type $31 record (C23716: copy of the source, motion $DC). The eject
  toggle sets the nibble to $0A, the modified FLARE key to $0F (so it ends in the $31 path). The two spawn points are in spawn_points_type_3x ($C23A26). Whether $30 and $31 are
  what the game calls a flare or a missile is not settled by this; the fields are named by what the code does.
- Type $30, further evidence (no flare/missile claim): the view code follows a "kind-$30 context record" (render/view.c followed_record, camera 4 units behind it), the matrix update runs a
  class-$30 path (velocity tracking with the maneuver timer), its engine sound is the noise step (control_actions.c), the HUD cue and bound tests treat it apart. Type $31 only
  appears as the product of command 14 and above. The alert frame's `loop_count` is the voice's loop counters (VOICE_LOOP_COUNTERS +24), set to 6 for both alerts.
- Type $30/$31 launch trace, attempted: the native demo (22,201 flight-trace iterations, whole demo) never spawns a $30 or $31 record, and the practice (key 4), free flight (key 2)
  and mission (F1) entries driven through the lockstep peer with the FLARE (Shift+F), CHAFF, Space and Return keys also spawned none within 5,600 steps (the missions need the
  briefing and take-off first). The names stay `spawn_points_type_3x` and `command_flags` with the nibble map above, which comes from the original's code, not from a game
  observation. Field-name review: finished for what the code determines (see the state entry above).

## Which filler bytes does a run touch (2026-10-26)

`FA18_READ_TRAP=LOG` makes the peer log every access to untyped image bytes; `lockstep_replay.py` now lets the peer exit normally
when the variable is set (it used to kill it, so no log was written). `tools/native/gap_report.py LOG` lists the `unknown_*`
arrays of GameData those accesses overlap. Over demo1, 11 of the 197 image-level gaps were touched, and the code (not the names)
reaches them through byte-wise access to neighbouring arrays: `unknown_C1AB8D` is the middle of the +AB84..+ABA0 request record
(`menu_time_request_09`), `clip_flags` is eight bytes (the three gap bytes and `clip_flags_04` were its elements), and the byte
at +5841 sits between the bar counters (`bar_redraws_41`). The remaining touched gaps (E71E/E746 tables, E98C, 25560, 3494A,
40E6E) are parts of tables whose element types are still open. Menu and practice runs have not been traced.

### The control record's tail is used (correction, same day)

An earlier note called the ControlRecord filler unread. The read trap shows otherwise (demo1 and the practice run): the 324-byte
tail from +BC is read and written with words and longs, and so are the single bytes `unknown_3B` (+3B, byte read/write) and
`unknown_5C`/+5D. Record 0 (the player) reads +BC..+FA (about 20 words) and writes +122..+192 once per update (354 times in demo1;
a transform from the record's orientation to view-space values), and record 14 uses +BC.. as a scratch area of point words
(12,549 writes at +BC/+BE/+C0 from one routine, reads at +CA, +DA, +1EA, +1FE). Records 4 and 10 touch +11A..+152 and +62..+7D. So
the tail is a working area that differs by record index: it needs one named layout per use before it can be named, and the
unknown_* filler there must not be treated as dead. Trap hits per routine: the log's `HIT` lines list the code addresses
(first column) with their widths; map them with the image disassembly in `tools/native`.

Resolved in part: from +A4 the record holds a bank of 58 model vertices (`ControlRecord.points`, three words each, 0x15C bytes to
the end of the record). `render/vertex_tail.c` addresses it as `record + $A4` and derives the extra vertices from the first
ones; the old `part_offsets` were its first four entries, and the trap hits at +BC.. in record 14 and the player record
are vertex words. The remaining bytes (+3B, +5D, +62..+7D, +11A..) are still the open items above.

### The table at $C2554E (the "+25560" gap bytes)

$C2554E..$C25571 holds eight short byte streams: `04 00` at 4E, `ff 01 00 00 00 00 00` at 50, `04 00` at 57, `01 ff 00 00 00 00 00`
at 59, then the same pair of shapes with the signs swapped at 60/62 and 69/6B. A list of eight longs pointing at exactly these
addresses (4E, 50, 57, 59, 60, 62, 69, 6B) follows at $C25576, inside `slide_table`. The trap reads bytes at 25560 and 25562 (the

pointer list is found (search the image for $C25576 as a base).

Resolved: the eight longs at $C25576 are not a list of their own. `slide_table` starts at $C25572 and its entries are
`SlideEntry {limit, rows}`: the first four are (4E, 50), (57, 59), (60, 62), (69, 6B), so the streams are the slide steps' limit
and row-offset bytes. They are now `slide_step_bytes` (+554E, 36 bytes).

## Marking unused fillers (2026-10-26)

`imgdump=DIR:EVERY` (host/fa18.lua) saves the original's 512 KB game image every EVERY steps; `tools/native/gap_writes.py DIR`
lists which `unknown_*` bytes ever change. Over the 3000-step demo1 (Amiberry, RTG build, every 10th step) 244 of 245 fillers
(GameData gaps, the 16 ControlRecord and 20 RecordSlot fillers) never changed; only `unknown_C4591C` (3 of 12 bytes: pairs
of words, +0/+4 constant, +8/+A varying) did. Fillers that the original never writes AND the native read trap never touched
(demo1 and the practice flight) are renamed `unused_*` (183 GameData gaps, `ControlRecord.unused_5C`, `RecordSlot.unused_2A` and
`unused_34`). "Unused" means unwritten and unread in those runs, not proven dead: a table initialised from the original image
that a mission path reads would show as touched only if that path is run. The generator (`emit_game_data.py`) treats
`.unused_` like `.unknown_`. This is a write sample every 10 steps, not a write trap; a real trap (Engine9000's `watch`) would
also catch repeated and undone writes.

## Zeroing the unused blobs as a test (2026-10-27)

`tools/native/data_unused.txt` now lists every `unused_*` blob (and the nested `scene_data.unused_*` ones); the generator leaves
their bytes out of `src/data/game_data.c`, so the native image holds zeros there. If a recording still replays, the native does not
read them in that run. First attempt: demo1 fell to 2793/3001 with `scene_data.unused_code_12CA` zeroed; the read trap showed a
336-byte table at $C2ACA8 (`map_packet_low_filter_rows`) and a 36-byte table at $C2ADF8 (`map_packet_visibility_limits`) inside
it, which are now carved out and keep their bytes. The 24,000-step recording then showed two single bytes at $C4578B and
$C4578D that the native reads and writes (back to `unknown_*`, kept). With these, the zeroed build replays demo1 3001/3001,
demo1_12000 12001/12001, demo1_24000 23072/24001 (it was 23064), menu_k3/k4/k5 at their usual counts, and game_data.c shrank from
1.14 MB to 0.61 MB. Method for a new batch: add the names to the list, rebuild, replay every recording, run the trap with
`FA18_READ_TRAP` and carve what it touches.

The other recordings (run with `--menu`, zeroed build against the same build with the blobs kept): `menu_demo1` 3495/3501 both,
`menu_f2`..`menu_f4` 154/2501 both, `menu_f1` and `menu_f1L` differed (1193 vs 2353, 2492 vs 3652) until the read trap showed the
info-page path reading and writing all 594 bytes at $C3FDAE (the date line's ", 1994" tail and the first message strings); that
blob is now `message_strings_early` and keeps its bytes (2353 and 3652 again). `menu_k3m` (a dump-range recording) does not replay
with these arguments in either build.

## The message text stream is typed (2026-10-28)

`menu_selector_texts`, `challenge_text` and `challenge_text_218` were three pieces of one stream of message texts
($C3EE30..$C3F558, with the flight log message continuing in the `log_text_*` fields). The format, read off the sequencer
(`advance_main_loop_message_sequence`): a message is a row byte and a signed column byte (the origin is row * 40 + column), then
lines of (flags, colour, characters, NUL, wait), then a byte with bit 7 set ends it. $FF is the usual end; a message followed
directly by one whose row is >= $80 (the "8 ... FLIGHT LOG STATISTICS" menu entry before "ESC ... RESTARTS") has none. Bit 0 of
flags selects the typed-code mode, the low nibble of the colour byte is the pace. The stream parses to 35 messages and one stray
$FF (before the "select your free flight" message, which the directory also addresses at +1), and rebuilding the bytes from the parse
reproduces them exactly, so the types are `struct { row; column; MSG_LINE(n) line0..; end; } message_<first words>` with the text
length per line in the type. Callers: `frontend.c` writes the callsign into `message_welcome_continuing.line0.text[8..]`, `countercode.c`
the four code digits into `message_cracked_by_a_ha.line0.text[29..32]`.

The typed stream now runs from $C3EE30 to $C41065 (96 members: 91 messages and 5 stray $FF bytes, plus `message_stream_pad`),
covering what used to be `menu_selector_texts`, `challenge_text*`, the `log_text_*` lines (lines 2 to 12 of
`message_flight_log_statistics`), `date_text` (two bytes before `message_norad_strategic_command.line3.text`, which `DATE_LINE`
still names), `message_strings_early`, `message_strings`, `heading_message_prefix` and `heading_text_bytes` (the "XXX" of
`message_your_vector_xxx_for.line0.text`, offset 13). Every message the directory addresses starts a member; the
reconstruction from the parse equals the original bytes.
