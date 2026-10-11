# Fixed service timing and independent presentation

Window play defaults to `--timing fixed --clock pal` and chooses presentation
rate from the current mode of the monitor containing the window. No render-rate
option is needed: a reported 120 Hz display targets 120 interpolated images per
second. `SDL_GetWindowDisplayIndex` and `SDL_GetCurrentDisplayMode` select the
actual window's monitor, independently of an aspect override. Querying after
presentation also follows moves between monitors and refresh-mode changes.
SDL can report zero for unspecified refresh; that case uses 60 Hz.

An explicit `--render-hz N` overrides automatic monitor selection; zero removes
the window presentation deadline. The timing CSV records the selected rate in
`render_hz`. Headless fixed runs default to 60 Hz presentation, require a nonzero
rate and use a deterministic counter. Ordinary headless diagnostics default
to the original tick path. `--timing original --clock host` retains the prior
microsecond host-acquisition diagnostic and original 50 Hz presentation pacing.

Changing monitor rate resets only the presentation deadline and its fractional
remainder. Repeated queries of an unchanged rate preserve both. The fixed
service clock, original PAL/game timers and PCM owners are never reset or
advanced by that selection. All existing snapshot, widescreen and texture
capacity is reused; querying a display and retiming the pacer adds no project
allocation during gameplay.

## Cadence and authority

`platform/fixed_step.h` consumes fixed 1/60-second service steps. An integer
50/60 phase accumulator delivers exactly fifty original PAL callbacks per
second. `frontend.c` still performs viewport, audio, menu continuations and
the C0EFD4 owner at those callbacks. C25312's original threshold/divisor
comparison and C2548A's periodic latch determine completed game updates. Fixed
play also budgets when the next complete flight update may start, using
`flight/cadence.h`. This gate precedes input/recorder processing, so physics,
controls, AI, weapons and recorded input share the same update cadence.
Neither an additional image nor its render rate advances those owners.

Each isolated image republishes the original record/observer grid origin and
template selectors through C1C63E's key-publication suffix, then rebuilds the
three source scenery packs and sorts all lists for its camera. The snapshot's
endpoint keys and placement caches cannot qualify a delayed, interpolated pose
on the other side of a grid boundary. This regeneration uses existing work
storage and does not execute record motion, recorder/input or camera tracking.
The return-flight regression at PAL tick 7232 checks exact endpoint image
continuity and intermediate 120 Hz images at four aspect widths.

The disk table at C2502E has a 67 ms entry at index 15. The original timer
also uses the UPDATE_TICK phase divisor and its eight-update clock latch;
it is not a single constant frame delay to remove. The PAL diagnostic
samples quantize actual update intervals, including 60 and 80 ms intervals.
That limiter is a maximum rate, not the physical duration of a flight update.
Native execution reached it and made aircraft travel roughly twice as far per
wall second as their displayed speed implies. The diagnostic original path
retains its historical trajectory; normal fixed play now uses the calibrated
flight budget. Neither path rescales aircraft dynamics, AI or weapon rules to
sixty original updates per second.

Authority for the unchanged update path is the recovered C1C63E record owner,
C0F020-C0F2F0 scene/control/HUD body, C25312/C2548A timer owners and C1612C
display continuation. Their source ordering and original return ownership
remain intact. The existing golden fixture in
`tools/native/fixtures/native-output-baseline.json` records prior native
output and its original evidence provenance.

Physical travel time is `seconds = 3600 * nautical_miles / knots`, or the
integral of speed for changing flight conditions. C31F4C displays record +0x6E
divided by 12 with an explicit KTS suffix. C149BE normalizes that speed through
the record's orthonormal matrix; C14B16 multiplies its components by four for
displacement. C3201A displays five feet per 1024 position units. The rotation
mixes the same X/Y/Z components without axis scale factors, establishing a
common metric for the motion vector. The unequal geographic grid formatters
(C321D2/C32260) convert map coordinates, not that rotation's distance units.

Consequently an ordinary update represents
`4 * 5 * 12 * 3600 * 0.3048 / (1024 * 1852)` seconds:
exactly `10287/74080`, about 138.863 ms (7.2013 updates/second). Fixed play
uses that constant rational budget, sampled on the existing PAL callbacks.
Intervals are six or seven PAL ticks with the fractional phase retained.
It does not feed measured aircraft travel back into the scheduler, so stopping,
turning, crashing or the source's explicit accelerated-motion mode cannot
change the update clock. The source timer/display continuations still run;
their slower boundaries remain authoritative. Scene inactivity and extended
source waits reset flight debt to prevent a burst after resume. Audio, viewport
fades and wall-second countdown sampling keep their original clocks.

This is a physical calibration derived from original source scales, not an
emulation of variable A500 rendering cost or a claim of exact frame timestamps
on every Amiga. The bounded disk-demo measurement previously traveled at
2.05625 times its speed integral; calibrated fixed play measures 1.00106.
Complete RAM, original pixels, PCM, counters and flight traces are compared
between calibrated render rates. The legacy diagnostic trajectory remains
available with `--timing original` for historical output fixtures.

## Rendering without committing side effects

The original scene renderer also advances control effects, HUD caches,
messages and model expiry. The scene/control/HUD body is therefore shared
as `native_flight_draw_body`, with its original call order retained. The live
owner still calls it once per original update. `render/presentation.c`
invokes it on a separate complete state copy for each intermediate image.

Startup allocates one `NativePresentation`: two complete pose snapshots and
one complete renderer work frontend, with embedded plane pages and scratch.
It also reserves a complete pre-HUD frontend for [shifted cockpit composition](widescreen.md),
retaining the resolved centre independently of subsequent side tiles.
The flight owner captures after its original projection/camera tracking step
and before scene/HUD rendering. This records the angles actually used by the
original frame. No gameplay allocation, file opening, storage growth
or lazy initialization is added. The existing heap guard remains enabled.
`--memory-report` records `presentation_storage_bytes` separately from SDL
and the fixed PCM ring.

Aircraft positions and angles interpolate between the two observed poses.
Angles follow the shortest path through the original 28800-unit turn;
orientation and inverse matrices are rebuilt with the existing source math.
The presentation copy also republishes C22C80's packed cell words, quarter-cell
key, local X/Z words and scaled Y long from that same interpolated position.
The model renderer reads these packed fields, while view aiming reads the full
position longs; retaining current packed fields beside an older interpolated
view made the demo aircraft judder.
Independent camera positions and pan/rotation have a separate interpolation
path. Camera publication uses `set_observer_position` to update both its full
position and masked negative companions, which `seed_projection` consumes.
Presentation builds the camera matrices from the captured/interpolated angles;
it does not rerun the original limited tracking or key-panning step. Rerunning
that step from a stale pre-projection angle made transitions inconsistent.
Camera jumps refresh both complete snapshots and their timestamps together;
the renderer never pairs a current camera with an older interpolated aircraft.
The first continuous update after a cut starts from that new endpoint. If a
live view changes between captures, presentation requests a history refresh at
the next capture and suspends interpolation in the meantime. These flags and
counters use the existing startup allocation. Pose preset, origin mode,
camera smoothing, target-point selection and matrix-route changes also cut
history. Alpha uses fixed simulation time and the observed update interval,
giving the usual one-update presentation delay. Discrete stage, view, mode,
pause and camera changes cut the history. Record type/destruction changes
and position changes beyond both endpoint velocities also cut interpolation.

Rendering clears observer/update callbacks on the work copy and binds its
audio/storage locally. It restores the live bindings and retained model word
before returning. Its page is read synchronously; it does not publish an
original display continuation. Live state, input-return ownership, clock,
audio requests and save files receive no presentation writes.

Catch-up handles at most eight service steps before polling/presenting again.
It retains all pending steps. If the next PAL audio block cannot fit in the
startup PCM ring, it waits for capacity while continuing to poll and draw.
Neither queued PCM nor simulation steps are dropped. Simulation can remain
behind wall time during an extended stall or sustained overload.

## Validation

- `native_fixed_step_test.c`: exact 600 service/500 PAL ticks over ten seconds
  at seven render rates, fractional host frequencies and retained stall debt;
  changing display rates preserves 180 service/150 PAL ticks over three seconds.
- `frame_pacer_test.c`: automatic 120/144 Hz selection, unspecified-refresh
  handling, fractional deadlines and reset/preservation across monitor changes.
- `native_presentation_test.c`: distinct intermediate aircraft poses/images;
  entire live frontend, clock and retained model state unchanged across
  repeated draws; shortest-turn angle boundaries; zero heap violations.
- Its `--demo` path selects the disk's flight demonstration through normal
  menu input, including its automatic external views and camera jumps. Original
  and widescreen CTests check packed/full aircraft position agreement, observer
  companion agreement, moving camera poses and atomic cuts at both quarter and
  three-quarter interpolation. Every draw still checks complete live-state,
  clock and retained-model isolation under the gameplay heap guard.
- `fa18_native_camera_transitions` uses `--demo` startup for 3000 PAL ticks.
  At each captured update it checks camera endpoints against the live frame,
  exact interpolated angles at five fractions, whole-pose cuts and the first
  endpoint after a cut, without advancing the camera tracker during rendering.
  It also checks complete live state, clock, retained-model and heap isolation.
- `check_presentation_missions.py`: render isolation through all six admitted
  mission setup paths using the existing earned pilot save, without seeding
  flight state.
- `check_flight_cadence.py`: 1500 PAL ticks of the disk-recorded demo, measuring
  actual travel against integrated knots and comparing complete state/PCM/trace
  at 60/120/144 Hz, with original-rate audio and zero gameplay heap violations.
- `native_flight_cadence_test.c`: ten minutes of independently calculated
  level-flight travel, fractional PAL intervals and scene/wait debt resets.
- `fa18_native_cadence_camera_transitions`: the existing camera endpoint/cut
  regression with the calibrated flight cadence enabled.
- `check_fixed_timing.py`: 9000 PAL ticks with normal menu, throttle,
  pause, view, weapon/countermeasure and exit inputs. Complete RAM, final
  original pixels, PCM, gameplay counters and pre-input flight traces agree
between 30/60/144 Hz calibrated fixed presentation. SDL dummy
  windows also exercise automatic/60/120/144/uncapped presentation with audio
  enabled and assert the selected rate recorded in the timing CSV.
- Existing golden output, mission, menu, replay, audio, clock, allocation and
  artifact checks retain their existing assertions.

Timing CSVs keep `frame` as the PAL tick and add `presentation`, `fixed_steps`,
`scene_updates`, `interpolated` and the selected `render_hz`. PAL ticks may repeat
or advance in a batch.
`render_us` measures the isolated renderer separately from simulation, audio,
pixel conversion, SDL presentation and waiting. The timing reader accepts
both recorded schemas without changing old evidence.

These are native output-preservation and render-isolation checks. They do
not establish new independent original-emulator flight or full sound parity,
and mission setup isolation is distinct from a completed mission outcome.
The playable path uses readable C and SDL; it has no development interpreter,
translated CPU execution, ROM or chipset runtime dependency.

On 2026-10-11 the seven affected Windows checks passed. A hidden window on
the actual desktop selected 120 Hz automatically with the Direct3D renderer,
with zero project heap violations, SDL gameplay pool requests or arena failures.
The GCC Release build passed four selected pacing, fixed-step, widescreen
geometry and cleanup checks under WSL.
Real movement between multiple physical monitors remains outside that desktop
smoke check; changing-rate schedule tests exercise its timing transition.

The subsequent camera transition correction was validated with focused checks
only, as requested. MSVC Release passed presentation, menu-started demo,
widescreen demo, direct-start camera transitions and artifact cleanup. Debug
passed direct-start camera transitions. That regression failed on the previous
build's stale VIEW_PAN endpoint and now checks 778 captures, 1010 camera frames,
680 intermediate angles, 30 history resets and 14 camera position jumps.
The focused demo-start CLI check also passed. Comparing the pre-change and
rebuilt executables over 3000 original PAL ticks preserved complete RAM,
original pixels, PCM and counters byte for byte. Both Windows configurations
were rebuilt. No full suite was run for this correction, and these checks do
not replace visual confirmation on the user's display.

The subsequent flight-speed correction passed seven focused Release checks
(plus artifact cleanup): fixed service scheduling, physical cadence scheduling,
calibrated camera transitions, the banked widescreen regression, input/pause/
control render-rate independence, direct demo startup and demo travel speed.
Debug passed cadence scheduling and calibrated camera transitions (379 captures,
535 camera frames, 156 intermediate angles, 18 history resets, 10 camera jumps),
plus cleanup. The new travel regression fails on the previous executable at
2.05625 times the speed integral. No full suite was run.

A hidden Release window on the actual desktop automatically selected 120 Hz
with Direct3D. It produced 3601 presentations, 1800 fixed service steps and
1500 PAL ticks in 30.327 seconds including startup. Its measured travel ratio
was 1.00106, with zero project gameplay heap violations, SDL gameplay pool
requests or arena failures. The pre/post legacy original diagnostic comparison
preserved complete RAM, pixels, PCM and every counter over 1500 PAL ticks.
Release and Debug were rebuilt; all extra cadence state is embedded in the
startup frontend/snapshots, with no new gameplay allocation or file access.

Record creation also defines an interpolation boundary. The source action
and region initialization owners notify the native composition explicitly,
including replacement with identical type/activation flags. Capture seeds the
complete new 512-byte record into both endpoints, including packed position,
orientation and matrices. Activation/type transitions cover other setup paths.
Intermediate images hide the new record's model until presentation reaches its
creation endpoint; otherwise a current-time missile can appear ahead of its
interpolated aircraft/camera. Subsequent intervals interpolate that lifetime's
movement normally. Camera cuts discard pending birth intervals, and recreation
of the viewed record resets the whole camera pair. Inactive records never blend.

The model filter lives only in the image frontend and retains each skipped
descriptor's caller result. It does not clear source flags, expire records,
alter gameplay, or execute the inactive model arm that can reactivate a slot.
Two embedded 16-bit birth masks and the image visibility field use startup
capacity: presentation storage is now 5,073,736 bytes on MSVC (40 bytes more).

Focused Release/Debug checks cover the actual direct-demo missile launch at PAL
tick 4594, 57 original/extended images at widths 320/500/658/1002/1126, the next
movement interval, all three record-model routes, matching-identity reuse through
the original fire initializer, and camera cuts/recreation. The preceding
presentation owner fails the launch-history assertion in a bounded negative
control. Existing calibrated camera, temporal scenery and preallocation checks
also pass. Production before/after captures at ticks 4594/4601 (120 Hz, 16:9)
and 4610 (original aspect, 30 Hz) preserve full RAM, original pixels, PCM and
counters, with zero gameplay allocation violations. Their final presentation
pixels also agree at those sampled times. The subsequent direct-template
regression below corrects the earlier interpretation that the launch was below
the cockpit. This qualifies lifetime/history contracts, not exhaustive visual
acceptance. No full suite was run. Evidence is in `build/spawn-evidence/`.

The demo also draws its new missile through C1ED4C directly, bypassing the
three C22xxx dispatchers covered by the initial visibility filter. That path
revealed the current missile beside the older interpolated aircraft's tail.
C1ED4C now observes the same image-only birth mask. The correctly seeded missile
becomes visible under the wing when the aircraft/camera reach the launch pose.
The launch regression independently transforms the original C23A32/C23A56
hardpoint through the parent matrix, checking the first visible world position.
It also compares 25 actual scene image pairs, with and without the new missile,
at five interval fractions and five original/extended widths. All pre-birth
images match; all creation-endpoint images reveal the missile. The preceding
renderer fails this pixel assertion despite passing the wing-position check.
Four record-model routes, subsequent movement, reuse and camera cuts pass in
Debug and Release. No runtime storage or allocation was added.

## Continuous setup camera motion

Free Flight's camera approach has its own source velocity at C45C4A, published
by C29548-C295D0. Its complete three-axis displacement can establish continuous
motion independently of the viewed aircraft's velocity while C29042's adjustment
gates are active. This avoids treating every setup-camera step as a cut. The
existing stage/view reset rules remain, and a displacement that matches neither
source camera motion nor the aircraft bounds still cuts the complete history.
Only presentation changes: original smoothing, fixed scheduling and game time
are retained. See [the focused location/approach qualification](widescreen.md#free-flight-location-labels-and-camera-approach).
