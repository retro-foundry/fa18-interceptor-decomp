# Current-time playback of the original demonstration

Desktop flight retains 60 Hz physics with presentation interpolation by default.
`--simulation-hz 50` selects 50 Hz; `--simulation-hz x7` selects seven fine
updates per calibrated original quantum, 50.40925439875571 Hz. Ordinary missions
use the fine simulation alone. The shipped demo additionally uses an offline
pose track; it never runs a second original-rate simulation.

## One reference time for every corrected actor

The old correction schedules measured an error against an original checkpoint,
then distributed it over subsequent updates. Aircraft used sixteen-update
corrections to three-input checkpoints; missile position used separate cubic
error intervals. Even eased corrections could pull actors toward past poses.
The phase-wrap fix reduced one angular jolt without removing that architecture.

The replacement interpolates position and shortest-turn pitch/yaw/roll between
adjacent original ticks at the **current fine simulation time**, uniformly for
the player, missile and enemy. It publishes that pose after the live C1C63E /
C22C80 dynamics and collision pass, before the camera origin consumes records.
There is no queued endpoint error or separate missile easing controller. The
camera therefore resolves from the same corrected scene, rather than from a
raw dynamics result that is overwritten afterward.

C1B27E has already consumed the next recorded input when a fine update crosses
an original boundary. The resulting recorder index and rational source phase
select the two bracketing original ticks. The fine clock supplies the fraction;
no wall-clock offset is fitted. All 2,045 original tick poses are available for
every actor. The table is generated from the calibrated native pre-adapter
trace, whose actor boundaries match the retained original-timing qualification.
This is native evidence, not a new original Amiga hardware capture.

Fine simulation continues to calculate velocities, flight responses, AI,
weapons and collisions. Assistance writes only pose, orientation matrices and
coordinate/cache companions. It never writes controls, velocity, AI, damage,
contact, activation or object lifetimes. Reference intervals require matching
active/type/damage/ground states. Ground-transition guards prevent a reference
pose from lifting an aircraft after actual touchdown. Real collisions still
supply the missile hit and landing outcomes.

The launch interval has an inactive missile at its left endpoint. Leaving that
interval unguided caused several raw flight frames followed by a handoff to the
recorded path. It now derives the launch origin from the two recorded aircraft
poses and the first missile attachment offset (C2377E's parent-pose copy), then
interpolates to the first active missile endpoint. Activation and first-frame
render cuts still come from the live game. The independent time/pose check
also covers those launch frames at 50, 60 and x7.

The source recording fingerprint, MODE_SELECT=3 and RECORDER_MODE=3 confine this
to the shipped demonstration. Other recordings/modes reject assistance. A
recording wrap stops it; a new demo resets it. Ordinary mission flights are
separately checked without assistance.

## Render continuity

Presentation still blends neighboring fine simulation states. Consecutive
validated demo poses are recognized as continuous even when their untouched
live velocity fields cannot explain the corrected trajectory. Spawn, type and
camera-cut checks remain in place. Ordinary records keep their velocity bounds.
This removes a separate one-frame interpolation skip observed at 50 Hz and x7.

The reference table occupies 155,420 bytes and its desktop state 144 bytes.
Arithmetic uses 32-bit products, adds and shifts, without runtime division,
floating point or 64-bit correction math. There are no correction-time RAM
copies or allocations. This batch builds/tests desktop only; Amiga assistance
remains disabled.

`native_demo_trace ... natural-missile 1` is a desktop diagnostic that guides
only the aircraft poses. The missile keeps all its own simulated state. Its
trace declares actor mask 5 and emits no missile correction writes; this
separates missile error from the aircraft's cumulative trajectory drift.

## Qualification

The primary numerical check independently interpolates the actual original-tick
poses using the recorder index and exact rational phase, and checks every
published player/missile/enemy pose. It rejects reference-time reversal,
incorrect clock phase, and poses overwritten before the next input boundary.
It also renders halfway frames throughout the demo and checks all eligible
actors against neighboring fine endpoints, rather than measuring only the
size of correction writes. [demo-playback.json](demo-playback.json) records
current counts, fixed-point errors, outcomes and executable identity.

The older held-input endpoint measurements remain secondary diagnostics: their
pre-input fine sample precedes the original endpoint by part of a fine update.
They are not same-time pose errors. Correction-write changes are also reported;
a larger compensation change need not produce a visible movement when the
published pose follows the independently validated current-time trajectory.

Every complete run still requires takeoff, missile launch, actual enemy hit and
removal, healthy touchdown and stop, sample 2045 completion, and ten further
seconds of observation. Isolated checks cover ordinary-mode/recorder rejection,
pose-only writes, same-time idempotence, recording-wrap cancellation, clock
arithmetic, HUD consistency and retained render cuts. Normal mission regression
uses new immutable missile-damping keyboard routes, without demo assistance.
All six missions complete at 50 and 60 Hz and reproduce their full final RAM
and saves; each cold Next Mission check passes. Two 50 Hz routes use preserved
cannon inputs independently reverified on this executable. Historical route
fixtures remain unchanged. See [the mission report](desktop-missions.md).

```powershell
build/native/fa18_native.exe --adf local/media/fa18.adf --demo
build/native/fa18_native.exe --adf local/media/fa18.adf --demo --interpolation off
# Compare the ordinary fine simulation without demo pose assistance:
build/native/fa18_native.exe --adf local/media/fa18.adf --demo --demo-corrections off
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_assisted_demo_gameplay$' --output-on-failure
```
