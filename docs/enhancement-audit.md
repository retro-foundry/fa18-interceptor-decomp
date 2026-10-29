# Enhancement regression audit, 2026-10-28

The [2026-10-29 follow-up](mission-regression.md) resolves the mission gaps
described below: all six complete missions pass at both 50 and 60 Hz. It also
records the additional runtime fixes, target checks and current receipts.
The following audit and its JSON retain their historical scope.

PR #6 is merged beneath the enhancement layer. This audit starts from `967a0a0`
and checks its integration with the typed reconstruction. It found and fixes
five defects; it **does not qualify all six complete missions**. Patrol, escort,
rescue and cruise complete at both 50 and 60 Hz. Stolen-aircraft and final-mission
automated flights remain unsuccessful. The retained historical six-mission
reports describe their earlier binaries.

The [machine-readable record](enhancement-audit.json) binds the checks to binary,
source and retained-report hashes. Local captures are under
`build/enhancement-audit/`; reports and failed runs are preserved. No sealed
fixture was rewritten, and no flight state, hit, objective or result was supplied
to the playable game.

## Integration fixes

* `indexed_commands.c` used an uninitialized pilot-table pointer for mission
  availability and Next Mission. It now reads the actual typed pilot log.
* C10DAE cleared bit nine through a cast of the record's address. On little-endian
  hosts that word is F02, whereas the original instruction addresses HEAD. Both
  branches now name `record->head`, leaving F02 intact.
* The pilot-log word at original offset `$10`, incremented by C10DAE, was omitted
  from disk byte-order conversion. Its original big-endian representation now
  survives save/load, including a carry from `$12FF` to `$1300`.
* C23E88/C23E94's live record dispatcher omitted C1BEE8 and C1B7A6. It now invokes
  the existing selected-view owner, clears readouts in the caller, and executes
  the original detail-four/publication tail. The isolated record-loop regression
  reaches both real children. It is a controlled child-contract test, not a
  completed mission.
* Map-packet selectors and relative directory offsets already contain original
  numeric addresses. Converting them as native pointers a second time could
  redirect table lookups when the address domains overlap. Both conversions
  are removed. A first-tick map-pass failure is retained; the failing binary's
  load address was not captured, so an ASLR trigger is not independently proven.

The diagnostic observer also needed adaptation. A native `ControlRecord` prefix
is reordered as well as byte-swapped. Its original-format serialization now
encodes the actual fields explicitly; a known-vector test checks the prefix,
signed position, angle and normalized recorder pointer. Flight traces use that
read-only representation. The restored demo observer and keyboard pilot remain
test tools; they do not restore an address-based gameplay runtime.

## Passing checks

| Area | Evidence and scope |
| --- | --- |
| Mission entry/return | 24 cases: six missions, direct and Next Mission selection, at 50/60 Hz; real briefing consumers, flight entry and Shift+Escape menu return |
| Complete earned flights | Modes 3, 4, 6 and 7 at both rates: takeoff, gear operations, objective, healthy landing/stop, carrier wire where required, result/save and cold progression |
| Playable replay | Each successful flight's ordinary keyboard recording reproduces every byte of all sixteen 164-byte record cores, the earned save, simulation counts and time |
| Release WASM | Those four 60 Hz flights reproduce the desktop record cores and saves, return to the menu, persist through page reload and select the next mission |
| Assisted disk demo | Complete bounded recording at 50, 60 and exact x7 rates: takeoff, launch, hit/removal, touchdown/stop, sample 2045 wrap and ten seconds afterward |
| Demo pose timing | Independent current-time checkpoint arithmetic for all three actors; 251/302/254 rendered missile midpoint cases at 50/60/x7, with no midpoint failures |
| Missile motion | Aircraft-guided demo with missile pose corrections disabled: real hit at sample 636 versus reference 637 at both rates; 250 comparison samples each |
| Display cadence | Eight actual-executable cases: 50/60 Hz physics with 30/60/144 Hz displays, 16:9/21:9, interpolation on/off; exact numeric flight traces, original pictures and PCM |
| State isolation | Repeated endpoint, fractional and clamped draws during 35 seconds at each physics rate, alternating 16:9/21:9 and enabling fog; every live frontend/image byte, buffers, clocks and model continuation preserved |
| Input | Native analog/digital response, actions and throttle ownership; virtual SDL disconnect/reconnect; browser mapped/unmapped gamepad buttons, learned separate USB throttle, direct afterburner and held overlay |
| Browser presentation | Original/enhanced profiles and allocations, audio clocks, fullscreen/resize, automatic/fixed aspect, ultrawide and portrait transitions |
| Focused CTests | Fourteen selected tests pass, including cleanup; the separately registered enhanced display-rate test also passes |
| Vanilla pictures | Rebuilt planar and indexed executables each match all 1,000 sampled original-game recording pictures |

Assisted-demo missile endpoint peaks are 14.01/8.50/14.34 metres at 50/60/x7,
with attitude-change RMS 0.271/0.211/0.333 degrees. The missile without pose
assistance stays within the existing 100-metre acceptance bound. These retain
the earlier thresholds; they are bounded enhancement checks, not proof of an
exact original trajectory. The pre-merge observer is pinned separately from
the candidate and supplies comparison evidence only.

Measured travel/speed ratios are 1.01588 at 50 Hz and 1.01469 at 60 Hz, inside
the existing 0.98–1.02 bound. Tested gameplay paths report zero gameplay heap
violations. Synthetic controller checks qualify routing, not physical hardware.

## Remaining qualification gaps

* Mode 5 fails before completion at both rates: its formation gate is reached,
  but the recorded expiry count is one against an admitted quota of two. The
  50 Hz route reaches the original failure phase; the 60 Hz route enters the
  crash/reset sequence. No successful result or next-mission claim is made.
* Mode 8 reaches the bounded 3,600-second limit with no completion. Its expiry
  counts are two at 50 Hz and three at 60 Hz, against four admitted aircraft.
  The original completion gate therefore remains closed. Cannon variants and
  derived historical routes with rebased flight inputs also failed. This does
  not establish whether the remaining difference is pilot strategy, original
  reconstruction behavior or another enhancement regression.
* Historical whole-RAM mission seals fail against the new typed runtime.
  The old cadence check, now explicitly requesting interpolation off, also
  still fails its full-state comparison at 120 Hz: its original-picture, PCM
  and numeric-trace hashes agree, but raw RAM differs between processes.
  That assertion remains strict. The new checks report raw RAM separately;
  the same-process presentation test checks all live bytes without exclusions.
* All 1,000 original-recording comparisons still report RAM differences in both
  renderer paths, despite exact sampled pictures. Diagnostic serialization
  improvements do not establish full state parity or qualify arbitrary state
  injection. The longer original-comparison gaps remain open.
* Linux, original Amiga hardware, uninterrupted campaigns and physical HOTAS
  hardware were not newly qualified in this Windows/browser audit.

The old pilot's fixed acknowledgements can now arrive during live flight and
cycle weapons. The test pilot stops sending briefing Enter keys once flight
has started. Cold progression is observed at PAL tick 3020, after the existing
five-tick keyboard scheduling delay, rather than the old tick 3004. These are
test-input timing corrections, not changes to gameplay or sealed recordings.

## Reproduce

Build the 32-bit desktop and indexed peer using `scripts/build_native.py`
(`--lockstep` for the latter). In a native CMake cache with `BUILD_TESTING=ON`,
build `fa18_native_demo_trace`, `fa18_native_mission_flight_check_test`,
`fa18_native_mission_callbacks_test` and the named focused test targets.
Use fresh output directories; longer checks retain their failures.

```console
python tools/native/check_mission_callbacks.py --probe <callback-test> --output build/callback-audit
python tools/native/check_enhanced_missions.py --probe <mission-test> --runner <game> --rate 50 --output build/mission-audit-50
python tools/native/check_enhanced_missions.py --probe <mission-test> --runner <game> --rate 60 --output build/mission-audit-60
python tools/native/check_enhanced_render_rates.py --runner <game> --output build/render-audit
python tools/native/check_assisted_demo.py --runner <demo-trace> --desktop <game> --reference-runner <pinned-pre-merge-observer> --output build/demo-audit
python tools/native/check_web_enhanced_missions.py --reference build/mission-audit-60/report.json --browser <Chromium> --output build/browser-mission-audit
```

`check_natural_missile.py` consumes the same original reference and a
`native_demo_trace` capture made with `natural-missile 1`. Browser profile,
aspect and controller commands remain in [the integration record](enhancement-layer.md).
The current complete-mission command passes all six modes; the failures above
describe this archived audit. Historical fixture hashes remain unchanged.
