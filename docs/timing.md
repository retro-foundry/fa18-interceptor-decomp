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
comparison and C2548A's periodic latch determine completed game updates.
Neither an additional image nor its render rate advances those owners.

The disk table at C2502E has a 67 ms entry at index 15. The original timer
also uses the UPDATE_TICK phase divisor and its eight-update clock latch;
it is not a single constant frame delay to remove. The PAL diagnostic
samples quantize actual update intervals, including 60 and 80 ms intervals.
This change preserves that qualified native PAL trajectory. It does not
rescale all aircraft dynamics, AI, countdowns or weapon rules to sixty
original updates per second.

Authority for the unchanged update path is the recovered C1C63E record owner,
C0F020-C0F2F0 scene/control/HUD body, C25312/C2548A timer owners and C1612C
display continuation. Their source ordering and original return ownership
remain intact. The existing golden fixture in
`tools/native/fixtures/native-output-baseline.json` records prior native
output and its original evidence provenance.

Physical travel time can be calculated as
`seconds = 3600 * distance_in_nautical_miles / speed_in_knots` for a constant
speed, or by integrating speed over time. The recovered speed display uses
record +0x6E divided by 12; the altitude formatter uses `(record[+0x18] >> 10)
* 5` feet. The horizontal grid uses different axis divisors. An altitude
formatter alone does not establish the horizontal distance conversion.
No guessed physical scale or velocity-based feedback clock is introduced.
Instead, render-rate comparisons preserve every recorded position, speed,
timer sample and state boundary, so presentation cannot change travel time.
Absolute physical calibration and changing the dynamics integration period
would require their own original distance/velocity evidence and qualification.

## Rendering without committing side effects

The original scene renderer also advances control effects, HUD caches,
messages and model expiry. The scene/control/HUD body is therefore shared
as `native_flight_draw_body`, with its original call order retained. The live
owner still calls it once per original update. `render/presentation.c`
invokes it on a separate complete state copy for each intermediate image.

Startup allocates one `NativePresentation`: two complete pose snapshots and
one complete renderer work frontend, with embedded plane pages and scratch.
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
- `check_fixed_timing.py`: 9000 original PAL ticks with normal menu, throttle,
  pause, view, weapon/countermeasure and exit inputs. Complete RAM, final
  original pixels, PCM, gameplay counters and pre-input flight traces agree
  between original stepping and 30/60/144 Hz fixed presentation. SDL dummy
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
