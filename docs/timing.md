# Simulation and presentation timing

Current profiles and typed-state validation are documented in
[the enhancement layer](enhancement-layer.md). The earlier qualifications below
apply to their retained revisions. Enhanced play again defaults to 60 Hz with
interpolation; vanilla retains the original cadence and does not bind the fine
time adapter.

**Current target, 2026-10-14:** close variable-rate gameplay, with small demo
corrections permitted instead of exact replay of the original ~7.2 Hz inputs.
All flight calculations run at the selected fine rate. There is no second live
simulation. The [retimed roll response](roll-retiming.md) reduces local roll
error, and [assisted desktop playback](demo-playback.md) now completes the shot,
healthy landing and recording at 50, 60 and the exact x7 source multiple.

The strict unassisted old-recording comparison is retained as a numerical
diagnostic; its trajectory still diverges. The
[earlier desktop measurements](desktop-timing-error.md) explain that history.
Assisted playback and ordinary physics are checked and reported separately.

The [missile speed ramps](missile-retiming.md) now scale their original constant
increments before the speed clamps. These previously accelerated on every fine
step at the full original rate. Fresh unassisted source-entry comparisons
reduce 60 Hz missile speed RMS error from 160.241 to 0.0412 knots.

[Complete ordinary desktop mission checks](desktop-missions.md) now pass for
all six missions at the default 60 Hz, with presentation interpolation enabled
and demo guidance disabled. Each successful route has been repeated in the
playable executable with exact final game RAM and pilot-save equality, followed
by cold Next Mission selection. Additional 50 Hz and x7 mission checks are
partially successful and remain unqualified; their failures are retained.

The [ordered desktop stage trace](desktop-flight-stages.md) separates contact
and support-query errors from stable-mode numerical drift. The
[damaged-aircraft speed slew](desktop-damage-speed.md) is corrected; its isolated
batch preserved the then-current player trajectory.

The requested [seven-step source-multiple experiment](source-x7-timing.md)
runs at exactly 50.409254 Hz. Its unassisted original recording still diverges;
assisted playback completes. The default simulation remains 60 Hz.

The configured simulation and presentation rates are:

| Platform | Flight simulation | Presentation interpolation |
| --- | ---: | --- |
| Desktop and browser | 60 Hz | Enabled |
| PAL Amiga AGA 040 | 25 Hz | Disabled |
| 60 Hz Amiga RTG / NTSC AGA 040 | 30 Hz | Disabled |
| PAL Amiga RTG/AGA 060 | 50 Hz | Disabled |
| NTSC Amiga RTG/AGA 060 and legacy RTG 020 | 60 Hz | Disabled |

`native_frontend_step()` consumes every selected service step. It separates
flight physics from the original 50 Hz menu, viewport and audio owners.
The Amiga loop uses `native_frontend_service()` to select 25/30 Hz physics from
its 50/60 Hz services; a PAL service between flight steps still advances the
original menu, viewport and audio clocks.
Desktop/browser initialize the same integer time adapter as Amiga, rather
than gating the whole flight update inside the service loop. The diagnostic
`--timing original` path retains its original evidence behavior.

## Free Flight initialization and secret location 0

Location `0` intentionally retains the original unlisted scene selection, index
9. C1BC72 maps its raw key to index 9 and C1BE60's source scan accepts it. The
listed locations 1 through 4 and the aircraft-choice prompt keep their original
input paths; no new menu row or location restriction is introduced.

After choosing the aircraft, C10B1E calls C10B90: C09266 places the player from
the selected disk entry, then C22C80 runs one original record update. This is
initialization, not elapsed flight motion. C10B1E was missing from the native
setup-stage classification, allowing that update to inherit the fine simulation
clock. The secret entry's raw heading `$E800` then reached the canonical-angle
integrator and aborted (`C461EC`, old 59392, target 30592).

C10B1E now runs with the other original-paced setup stages. The existing source
matrix update processes the raw template before ordinary fine flight resumes.
The location, disk coordinates, original orientation calculation and 60 Hz
flight policy remain owned by their existing routines. The angle guard still
rejects invalid motion intervals and now reports its address and endpoints.

`fa18_native_free_flight_input_test` follows the menu, location and aircraft
keys through the real setup stages while rendering every service interval.
Its focused cases cover secret location 0 with both aircraft at 50/60 Hz and
all four listed locations at 60 Hz, including the carrier's direct initialization
route. They assert that C10B1E is unscaled, the selected scene survives startup,
final angles are canonical and gameplay heap guards remain clear. The browser
check accepts `--mode free-flight --location 0 --aircraft 1`, using actual SDL
keys and recording the location/aircraft prompts and final execution report.
The original abort stack and browser reproduction remain in ignored
`build/free-flight-*` and `build/menu-demo-repro.json`.

## Distance, speed and elapsed time

At constant speed, `seconds = 3600 * nautical_miles / knots`. For example,
600 knots covers one nautical mile in six seconds. With changing speed,
travel follows the integral of speed over elapsed time.

The recovered units establish this calibration: C31F4C displays record
+0x6E divided by 12 as knots; C149BE/C14B16 rotate that speed into a movement
vector and multiply its components by four; C3201A displays five feet per
1024 position units. One unscaled source increment therefore represents
`4 * 5 * 12 * 3600 * 0.3048 / (1024 * 1852)`, or `10287/74080` seconds.

`flight/simulation_time.c` applies `74080/(Hz*10287)` of that increment on
each 25/30/50/60 Hz step, retaining fractional remainders in fixed startup storage.
Four byte-contribution tables per rate perform the exact scale with 32-bit
adds and a bounded remainder carry. The four rates together use 24 KiB; the scaler
performs no multiplication, division or 64-bit arithmetic during gameplay.
`tools/native/gen_simulation_scale.py --check` verifies the generated tables.
Movement, angular responses, fuel and countdowns use this adapter.
Pointers, flags, initialization, teleports and event counts retain
source semantics. Recorded input keeps its original file format and sampling
cadence. The integer throttle hold counter, throttle phase and stick ramps
advance once per input sample, preserving brief recorded pulses and their
afterburner transitions. Their held response feeds physics on every step.
Scaling both the hold counter and the response lost these pulses and delayed
the demo's throttle at 60 Hz until its takeoff inputs were no longer safe.
Angular control damping now uses the same time scale as angular displacement.
The matrix integrator subtracts the identity extraction error before measuring
a rotation, so a fractional angle does not drift when angular velocity is zero.
Increasing update
frequency increases temporal resolution without multiplying travel speed.
This calibrates the original game's units; it does not replace its aircraft
model with a new aerodynamic model.

## Interpolation and independent clocks

Desktop/browser snapshot timestamps use absolute simulation microseconds,
including the menu/startup phase. Consecutive 60 Hz snapshots are 16,666 or
16,667 microseconds apart; PAL callback timestamps must not alias two physics
steps to the same time. Interpolation blends the preceding and current poses
at the render fraction. Camera cuts and entity births reset the relevant
history. Isolated rendering advances neither live physics nor audio.

`--interpolation off` renders the latest captured simulation pose on every
image, including widescreen terrain and camera views. It keeps the selected
simulation rate, audio clock, demo correction setting and render pacing.
Snapshots still isolate renderer writes and retain the widescreen HUD; only
pose blending is disabled. `--interpolation on` is the default.

Desktop automatically selects its monitor's presentation refresh. Explicit
`--render-hz N` changes image pacing alone. Browser uses the same native loop
and retains its fixed canvas dimensions and aspect-preserving CSS scaling.
Amiga displays live indexed pages without allocating presentation snapshots.
See [Amiga timing](amiga-timing.md) for hardware audio, catch-up, cockpit and
memory qualification.

Clocks retain simulation debt under load; they do not drop physics or change
the speed scale to disguise missed deadlines. Real-time travel consequently
requires enough CPU time to service the requested 50/60 steps per second.
An overloaded machine can lag wall time until it catches up. The window
summary reports both `simulation_us` and `wall_elapsed_us` so that this is
measurable. Physical Amiga throughput is still unqualified.

## Focused validation

- `fa18_native_demo_gameplay`: desktop-only full recording against
  `--timing original`, comparing C0EFD4/pre-input cores at the same recorded
  byte positions. This is currently a **failing regression**, including enemy
  hit/removal, player survival, AI, camera and actor lifetime transitions,
  touchdown, stopping and recording completion. Both observers are checked
  against a freshly linked desktop executable. The passing short tests below
  do not override this failure.
- `native_simulation_flight_test.c`: compare the player aircraft's throttle
  phase, hold counter and all three stick ramps against the pre-adapter source
  path at the same recorded byte cursor. Both rates match 586 samples exactly
  over 90 seconds, taking off, climbing and turning without collision damage.
  The player moves on all 3,030/3,636 measured airborne steps at 50/60 Hz.
  Fractional orientation words remain stable during two seconds of zero
  angular velocity. The test runs with desktop and compact Amiga rendering.
  This adds trajectory coverage absent from the earlier distance-only test;
  it does not establish bit-identical high-frequency trajectories or campaign
  completion against original hardware.
  The same regression passes as a native 68040 Amiga executable in WinUAE
  with JIT disabled, using the RTG build's objects and an isolated OS disk.
  A fresh Chromium/Wasm demo completes 90 seconds in 90.45 seconds, with
  4,952 active 60 Hz flight steps and interpolation enabled. Its 3,601
  post-takeoff trace samples remain above the runway with no collision damage,
  browser errors or gameplay allocation violations.
- `native_simulation_time_test.c`: ten minutes at 50 and 60 Hz produce identical
  distance, turns and countdowns, including signed long-motion precision.
- `native_simulation_game_test.c`: actual demo aircraft move on every measured
  physics step, with distance within 0.1% of the displayed-knots integral.
  It checks both Amiga rates, fog states, catch-up and persistent cockpit art.
  Desktop/browser checks blend 1,335 intermediate poses at 16.667 ms snapshot
  boundaries without changing live game RAM, physics counts or audio.
- `check_flight_cadence.py`: the desktop executable has byte-identical game
  state, live endpoint images, PCM and flight traces at 60/120/144 Hz image
  rates. The travel/speed-integral ratio is 0.999309 over 1,078 samples,
  with demo position corrections disabled for the distance measurement.
  Explicit interpolation on/off and unblended 16:9 rendering preserve those
  same outputs, physics counts and travel. Unblended frame logs report zero
  interpolated images, and invalid/incomplete interpolation options fail.
- `native_presentation_temporal_test.c`: unblended images at the start and
  middle of a snapshot interval match its latest endpoint at four widescreen
  widths, including a coarse terrain-cell crossing. Live RAM, clocks and
  renderer state remain unchanged, with zero gameplay allocation violations.
- Real-time desktop and browser checks run a 30-second demo, reporting the
  simulation rate, actual physics count, interpolation and elapsed wall time.
  Desktop measures 30.008911 seconds and Chromium/Wasm 30.015 seconds for
  30 seconds of simulation, with 1,352 active flight steps after startup.
  Their demo travel agrees with the displayed-speed integral within 0.1%.

Earlier service-loop and full-update-gate measurements are preserved in
[timing history](timing.history.md); they do not describe the current playable
simulation policy.

The separate [gun-round timestep audit](gun-retiming.md) corrects travel, gravity,
lifetime and burst accounting while retaining fine-rate collision checks.
