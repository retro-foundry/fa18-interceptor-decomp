# Mission regression repair, 2026-10-29

The stolen-aircraft and final-mission failures reported after PR #6 included
real regressions. **All six complete missions now pass at both 50 and 60 Hz**,
including normal-game replay, earned saves and cold Next Mission selection.
The six 60 Hz routes also pass in release WASM. The current source is
`cfbf0c4`, following integration of upstream model-viewer work through
`ca34ba4`. The [receipt](mission-regression.json) records source, executable,
configuration and report hashes. Evidence is retained in ignored
`build/mission-regression-20261029/`.

## Game fixes

- C28996 must read the player's coarse X and Z fields explicitly. Their
  native prefix order differs from the original; reading the word after X
  read fractional X instead of Z. Regional aircraft could consequently
  appear much later or never appear. C28B34 also tested a raw prefix byte
  instead of HEAD's active bit.
- Motion collision and candidate-level settling still treated packed
  placement descriptors as native pointers. Both now decode the stored
  original-numbered address and sorting flags through the existing owner.
  Model headers are model data, rather than reordered control prefixes.
  C266AE's nonnegative header always selects word +4; C28B34 has the
  distinct original +2/+4 selection.
- Descriptor packets use their actual cell bytes and volume bounds. The
  pointer high word retained by the original displacement calculation uses
  original numbering, so native load addresses cannot change geometry.
  Motion damping tests the original flags word's high-byte bits.
- Restore the existing SECURITY CLEARANCE GRANTED message script, including
  its wait and terminator. Setting only the request latch retained the
  code-wheel text and added 12 PAL ticks before flight. After restoration,
  a bounded comparison with the pre-merge core matches all sixteen complete
  164-byte aircraft cores at 1,748 shared observations, physics steps 34–4420.
  This is a bounded comparison, not a complete original-game RAM seal.
- Sound 11's program field must hold a native pointer, matching the other
  sound owners. Its numeric `$C50C00` writer could select unrelated data when
  the executable's image overlaps original addresses. The failing pointer
  contract is retained. The corrected sequencer passes with its image in
  that address range, and a complete final-mission replay with the game image
  at `$C0A028` reproduces every aircraft core and the earned save.

The focused region/collision test covers six cell transitions, eight
HEAD/state combinations, eight packed-descriptor paths, three model-header
formats, packet bounds and eight damping vectors. Negative controls are
indexed separately from setup failures. The voice test checks the real
writer and sequencer's pitch, slide, waits and channel ownership.

## Automation corrections

The remaining 50 Hz final-patrol failure also reproduced on the pre-merge
core. Its fourth admission was a type `$15` cruise missile, leaving three
counted aircraft expiries against a quota of four. The test pilot had entered
the cruise-missile rectangle while pursuing a fighter. Its 50 Hz route now
turns outside that rectangle until fighter admission is complete, using the
live region bounds and ordinary keyboard controls. The game still decides
spawns, damage, expiry callbacks, the objective, landing and the award.

The checker selects each rate's existing qualification manifest and weapon
strategy. No game pose, hit, objective, expiry count or result is supplied.
Historical recordings and hashes remain unchanged; unsuccessful old,
rebased and alternative-pilot attempts are retained.

The browser flight-stick check previously allowed 35 seconds to await export
from a 3,200-PAL-tick live run, which lasts 64 seconds. Its wait now covers
that duration. Input, thrust, persistence, memory and page-error assertions
remain intact.

## Validation

| Check | Result and scope |
| --- | --- |
| Complete missions | Twelve fresh flights: modes 3–8 at 50/60 Hz; objectives, healthy landing/stop, gear operations, carrier wire where required, one earned completion/grade increment, result/save and cold progression |
| Normal executable | Every flight's keyboard recording reproduces all sixteen aircraft cores, the earned save, physics steps and simulation time; interpolation enabled, no resets, queued input or gameplay allocation violations |
| Release browser game | All six 60 Hz recordings reproduce those cores and saves; menu return, persistence through page reload and next-mission selection |
| Mission callbacks | Twenty-four desktop and twenty-four Amiga entry/return routes, including direct/Next selection and the clearance-script contract |
| Presentation | Eight display-rate cases at 50/60 Hz physics, 30/60/144 Hz display, 16:9/21:9 and interpolation on/off; numeric traces, original pixels and PCM agree within each physics rate |
| State isolation | Repeated interpolated/world/HUD draws at both physics rates preserve every live frontend/image byte and clocks, including fog |
| Enhanced disk demo | Complete assisted playback at 50/60/x7, including launch, hit/removal, landing/stop, recording wrap and the following ten seconds; current-time pose and rendered midpoint checks pass |
| Controls | Browser learned stick and separate throttle, POV/high buttons, persistence and reconnect; mapped gamepad routing; both launch profiles, allocation guards and audio clocks |
| Original recording pictures | The current planar executable matches all 1,000 sampled pictures; all 1,000 steps still report RAM differences |
| Amiga builds | All five RTG/AGA targets build with vbcc and unprofiled GCC/LTO; integer arithmetic and Fast-Hunk audits pass |
| Amiga execution | Forty GCC component checks, all five vbcc game entry points, vbcc region/voice/clock/sort/video checks, eight complete full-draw/catch-up demos and the mission callback routes |

The model viewer is excluded from every Amiga target, including its SDL and
floating-point dependencies. The region fixture uses the core's compiler
when passing `DynamicsState` values through hooks. A vbcc optimizer workaround
is confined to that test fixture; the game retains its usual optimization.

Current WinUAE measurements retain approximately 29.5 fresh world images/s
for RTG-040, 36.2 for RTG-060 and 22–23 for AGA. The 060 targets therefore do
not achieve 50/60 images/s in these configurations. See the
[Amiga qualification](amiga-qualification.md) for profiles and exact results.
These are accelerator configurations, not A500 or physical-board benchmarks.

Whole-RAM original parity, the longer original-comparison gaps and physical
HOTAS/board qualification remain separate. No unfiltered suite or CI workflow
was run. Completed binaries, failures and reports are retained; reproducible
compiler caches were retired to satisfy the 4 GiB push gate.

## Reproduce

Build the desktop targets `fa18_native`,
`fa18_native_mission_flight_check_test`, `fa18_native_mission_callbacks_test`,
`fa18_native_region_dispatch_test` and `fa18_native_voice_program_test`.
Use fresh result directories:

```console
python tools/native/check_enhanced_missions.py --probe <mission-test> --runner <game> --rate 50 --output build/missions-50
python tools/native/check_enhanced_missions.py --probe <mission-test> --runner <game> --rate 60 --output build/missions-60
python tools/native/check_mission_callbacks.py --probe <callback-test> --output build/callbacks
python tools/native/check_web_enhanced_missions.py --reference build/missions-60/report.json --modes 3 4 5 6 7 8 --browser <Chromium> --output build/browser-missions
```

The Amiga `--platform-check` builder now also emits RegionCheck and VoiceCheck.
Run those checks without arguments on the corresponding target.
