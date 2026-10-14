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
demonstration. A small table contains offline player, enemy and missile poses
every three original inputs, approximately 0.417 seconds. It contains no
control program or simulator. Its source matches all 2,051 pinned pre-adapter
reference boundaries. A fingerprint of the actual recorded bytes/words guards
the table's identity; other recordings receive ordinary physics.

At each checkpoint, the measured position/attitude error is distributed across
sixteen fine updates, approximately 0.27–0.32 seconds. Shortest-angle wrapping
handles heading/roll crossings. Corrections precede live physics, so the usual
movement, collision, region, projection and presentation owners see the result.
Actor kind/life/damage changes cancel unsuitable pending corrections.

Only position and attitude, their derived fractional coordinates and orientation
matrices are written. Input, velocities, response fields, AI state, hit/damage,
contact flags and object lifetimes retain live ownership. The missile hits and
the landing succeeds through the normal collision code. Guidance stops at the
recording wrap; a fresh demo resets its small state. Ordinary flight modes
reject even pending corrections.

The table occupies 51,908 bytes and correction state 216 bytes on this desktop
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
interpolation enabled. A 30-second windowed widescreen replay takes 30.016
seconds and performs 1,352 active 60 Hz physics updates after startup.
Focused checks cover normal-mode isolation, pose-only writes, recording-wrap
cancellation, new-demo reset, exact rational clocks and retained catch-up debt.

[demo-playback.json](demo-playback.json) retains events, hashes and executable
identity. `check_assisted_demo.py` accepts a maximum shift of one checkpoint
interval (three original inputs) and still requires every outcome and healthy
player survival. The old strict unassisted comparator remains unchanged in
its acceptance logic and is retained as a numerical diagnostic. Assisted demo
results are reported separately from it.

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
