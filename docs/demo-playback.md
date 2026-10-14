# Assisted playback of the original demonstration

The user's target is close variable-rate gameplay, with small demo corrections
allowed instead of a second original-rate simulation. Desktop flight retains
60 Hz physics and presentation interpolation by default. `--simulation-hz 50`
selects 50 Hz; `--simulation-hz x7` selects exactly seven updates per calibrated
original quantum, **50.40925439875571 Hz**. PAL menu, display and audio owners
remain at 50 Hz. Neither selection changes the distance/speed/time calibration.
The rational desktop scheduler retains debt under host stalls.

The [roll response](roll-retiming.md) is retimed from the source's joint
filter/rotation map. Normal flight uses the fine simulation alone. The optional
parallel reference implementation has been removed from the diagnostic runner.
Original-timing runs remain separate offline measurements.

## Demo corrections

`demo_corrections.c` assists only MODE_SELECT=3, RECORDER_MODE=3: the original
demonstration. An offline pose table contains player/enemy checkpoints every
three original inputs (approximately 0.417 seconds), plus missile checkpoints
every input while the real missile is active. It contains no control program
or simulator. Its source matches all 2,051 pinned pre-adapter reference
boundaries. A fingerprint of the actual recorded bytes/words guards its
identity; other recordings receive ordinary physics.

Aircraft corrections retain their qualified sixteen-update linear schedule.
Missile position errors use a seven/eight-update cubic Hermite schedule that
retains corrective velocity across checkpoints. Attitude corrections ease
toward the shortest-angle interpolation of adjacent offline orientations.
Corrections precede live physics, so movement, collision, region, projection
and presentation owners see the result. Actor kind/life/damage changes cancel
unsuitable pending corrections.

The correction runs before C1B27E consumes the next recorded input, but after
the fine clock advances. Its reference phase therefore wraps back into the
ending interval on a source-due frame. Previously it clamped to zero, chasing
the start of that same interval for one frame and causing repeated attitude
reversals. This fix changes only the demo assistance; ordinary physics and
the recorded input stream retain their owners.

The separate [missile speed ramp fix](missile-retiming.md) reduces unassisted
60 Hz local speed RMS error from 160.241 to 0.0412 knots. Dense checkpoints
are not a substitute for that ordinary simulation fix. Remaining nonlinear
attitude/controller drift is measured separately.

At the known held-input endpoints, the assisted missile's 60 Hz position RMS
is 8.806 metres (peak 15.456), compared with 58.085 (peak 123.423) before the
missile speed/correction work. Pitch/yaw/roll peaks are 2.275/3.863/3.925
degrees. Directly observed corrective movement peaks at 2.387 metres per fine
step; successive corrective steps differ by at most 0.777 metres. Across
50/60/x7, the trajectory peak stays below 15.457 metres and the corrective-step
change below 1.006 metres. These
are assisted playback measurements, not ordinary flight trajectory parity.

Whole-motion angular step-change RMS (largest pitch/yaw/roll change per frame)
falls from 0.647 to 0.336 degrees at 60 Hz, from 0.735 to 0.469 at 50 Hz,
and from 0.656 to 0.432 at x7. The 60 Hz peak falls from 3.000 to 2.175
degrees. This measures total missile motion, including the live steering,
rather than assistance writes alone. Residual steering changes remain; these
results do not establish constant angular acceleration or eliminate all jerk.

Only position and attitude, their derived fractional coordinates and orientation
matrices are written. Input, velocities, response fields, AI state, hit/damage,
contact flags and object lifetimes retain live ownership. The missile hits and
the landing succeeds through the normal collision code. Guidance stops at the
recording wrap; a fresh demo resets its small state. Ordinary flight modes
reject even pending corrections.

The table occupies 56,560 bytes and correction state 328 bytes on this desktop
build. There are no per-frame RAM copies or allocations. Correction arithmetic
uses 32-bit adds and shifts, without floating point, division or 64-bit math.
The assisted playback is currently wired into the desktop/browser source owner;
this batch builds and tests **desktop only**. Amiga assistance is not enabled.

## Complete desktop checks

At 50, 60 and x7 the entire demonstration takes off, launches and hits the enemy,
removes it, returns, lands without damage, stops and reaches sample 2045. Each
capture observes ten further seconds. Events are within two original input
samples of the reference, and recording completion is approximately 0.18 seconds
later. The player survives at all rates, with no invalid angles or gameplay
allocations. The position/attitude adjustments do not fabricate outcomes.

The freshly linked standalone executable matches all sixteen actor cores at
14,642 / 17,496 / 14,759 pre-completion boundaries for 50 / 60 / x7, with
interpolation enabled. The earlier 30-second windowed widescreen pacing check
took 30.016 seconds and performed 1,352 active 60 Hz physics updates after startup.
Focused checks cover normal-mode isolation, pose-only writes, recording-wrap
cancellation, new-demo reset, exact rational clocks and retained catch-up debt.

The full-demo observer also renders genuine halfway frames during the missile
lifetime. All six position/attitude fields match the expected interpolation
within one fixed-point unit at 250 / 303 / 253 non-cut intervals for
50 / 60 / x7. Spawn/camera cuts start new histories and are reported separately.
No skipped missile interpolation was found between those cuts. These rendering
checks leave live actor cores unchanged, as verified against the actual desktop
executable at every physics boundary.

[demo-playback.json](demo-playback.json) retains events, hashes and executable
identity. `check_assisted_demo.py` accepts a maximum shift of one checkpoint
interval (three original inputs) and still requires every outcome and healthy
player survival. The old strict unassisted comparator remains unchanged in
its acceptance logic and is retained as a numerical diagnostic. Assisted demo
results are reported separately from it. The regression also requires missile
endpoint position errors <=20 metres, orientation errors <=6 degrees,
corrective steps <=3 metres and changes between corrective steps <=1.25 metres
at every tested rate. These bounds protect the measured improvement; they do
not alter physics or supply an outcome.
It additionally requires whole-motion angular step-change RMS <=0.55 degrees
and at least 200 correct rendered midpoint intervals. The prior phase-clamp
implementation fails the new motion bound at all three rates.

```powershell
build/native/fa18_native.exe --adf local/media/fa18.adf --demo
build/native/fa18_native.exe --adf local/media/fa18.adf --demo --simulation-hz x7
# Unassisted diagnostic, using the same fine-rate physics:
build/native/fa18_native.exe --adf local/media/fa18.adf --demo --demo-corrections off
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_assisted_demo_gameplay$' --output-on-failure
```

The earlier full-kinematic correction experiment is discarded: writing velocity
and response fields caused collisions and repeated ground transitions. Its
patch/captures remain in ignored evidence storage. This implementation keeps
those fields under the live model's control.
