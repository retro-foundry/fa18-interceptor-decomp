# Desktop timestep error measurement — 2026-10-13

The 60 Hz model at `ecb0183` is **not gameplay-qualified**. The full desktop
demo reaches its recording sentinel, but the player crashes during the return
flight. The independent reference takes off, shoots down the enemy, returns,
lands and stops without damage. [The measurements](desktop-timing-error.json)
record events, all three actors' telemetry, artifact hashes and failed trials.

This report supersedes the oracle selection in the earlier
[whole-demo report](demo-gameplay-qualification.md). That report compared the
uncalibrated `--timing original` diagnostic path. The user requested the
**calibrated pre-change ~7.2 Hz model** instead.

## Authority and isolation

The reference executable is built from native commit `b6dfcdc`, before the
desktop 60 Hz time adapter. It uses `--timing fixed --clock pal --aspect original`
and its original whole-flight cadence. This is a pinned native behavior oracle,
not a claim of original Amiga CPU execution parity.

The current observer's `legacy` mode reproduces all sixteen actors' complete
164-byte cores and PAL timestamps at **all 2,051 sampled pre-input boundaries**
from that executable. An independent reference frontend can also run beside
the fast model in the desktop diagnostic tool. Its 2,051 boundaries remain
identical, and the fast model's **17,563 pre-completion boundaries remain
identical with and without that reference**. A freshly linked, fully rendered
desktop executable matches the same 17,563 fast boundaries, with its 60 Hz
simulation and presentation interpolation enabled. No gameplay allocation
violations occur.

The parallel observer owns separate game RAM, clock, audio and retained model
state. It reads the same recorded commands and never corrects either model.
Its additional Windows frontend structure is 1,288,200 bytes, allocated once;
this excludes loader-owned disk/image allocations. There is no new per-frame
copy of that structure. It is desktop diagnostics, not an Amiga runtime feature.

## Measured divergence

| Event | Pre-change sample / seconds | Unguided 60 Hz sample / seconds |
| --- | --- | --- |
| Takeoff | 118 / 25.080 | 117 / 25.017 |
| Missile launch | 600 / 92.000 | 599 / 91.933 |
| Enemy hit / missile removal | 637 / 97.140 | 645 / 98.383 |
| Enemy removal | 739 / 111.320 | 764 / 114.850 |
| Touchdown | 1922 / 275.580 | 1632 / 235.383, collision damage |
| Landing stop | 2033 / 291.000 | 1632 / 235.650, during crash |
| Recording sentinel | 2045 / 292.660 | 2045 / 293.950 |

Error begins well before combat. At sample 150 the player is 100.5 feet too
high and its pitch differs by -1.225 degrees. At sample 599, just before the
source's missile launch, altitude differs by 1,645.5 feet, pitch by +0.813
degrees, yaw by +2.0 degrees, roll by +0.787 degrees and indicated speed by
+13.25 knots. Thus matching takeoff or getting a missile hit is insufficient.
Player stick ramps, throttle phase and hold history match through sample 1631;
their first mismatch coincides with the collision at sample 1632. Those late
control differences must not be mistaken for the earlier trajectory cause.

`compare_demo_telemetry.py` exports altitude, pitch, yaw, roll, all three world
velocity components and indicated speed for the player, enemy and missile.
The fields retain the game's Euler convention, 28,800-unit turn, C3201A height
scale, C31F4C knots readout and C149BE/C14B16 motion scale. Velocity conversion
is the exact derived ratio `463/43200` metres/sec per stored motion unit.
These are original model quantities, not an independent aerodynamic model.

Numeric comparisons use the last fine pre-input boundary before consuming
the next recorded command. Comparing the first fine frame after a command to
the coarse interval endpoint was misleading. A fine checkpoint still has up
to one 1/60-second phase uncertainty; the error report records that limit.
Events are checked at **every** fine boundary. No time offset is fitted.
Telemetry separately reports maxima before player damage, so the subsequent
crash/reset cannot be mistaken for the initial cause.

## Damping and rejected trials

For a source relaxation `v' = v + alpha*(target-v)`, scaling the increment by
`rho = 74080/(60*10287)` gives retention `(1-alpha*rho)^(1/rho)` over a source
quantum. That does not equal the source retention `1-alpha`. For the original
half-response filter, the current fine mapping retains about **0.5971** of an
initial error instead of **0.5**. The corresponding fractional retention is
`(1-alpha)^rho`; its coefficients can be generated on the build host.

This establishes a filter mismatch, not a complete flight fix. The source
updates the response before moving/rotating, uses integer rounding and dead
zones, and combines bank filtering, matrix extraction and speed-dependent
branches. Treating these operations independently changes their joint map.
An experimental fractional retention plus joint response/motion mapping
reduced the sample-300 roll error from 3.125 to 0.938 degrees. However, it hit
the enemy early at sample 634 and lost the player at sample 1505; playback did
not complete. The trial was discarded and its patch/trace retained locally.

C149BE's movement path also retains velocity through `attenuate_offset`,
using quarter/half response branches independently of position integration.
That retention still runs as a full source update on each fine tick. A plain
time scale on the published velocity reduced sample-150 altitude error from
100.5 to 10.6 feet, but crashed at sample 759. This also incorrectly treated
the grounded X/Z projection as damping: those axes bypass the attenuator.
A second trial preserved those algebraic axes and used fractional retention
plus the joint velocity/movement map for the actual filter branches. It
preserved all 2,051 legacy checkpoints, but the high-rate pitch/yaw errors
remained and the return still crashed at sample 1631. Both trials were
discarded. Improving an early altitude sample cannot establish a flight fix;
angular/control response and motion must be qualified together.

A separate reference-guidance feasibility trial completed the demo without
player damage. It corrected only poses/velocities, leaving hits, damage,
lifetimes and AI flags independent. Nevertheless, strict event/state checks
still failed. Its worst per-step corrections reached about 14.2 feet on one
position axis and 0.938 degrees on one rotation axis. Visual invisibility was
not established. Following the user's subsequent direction, this correction
code was removed; only the independent measurement mode remains.

Further changes must reduce measured errors in the actual fast model while
preserving the full demo's combat, return, landing and post-recording behavior.
Passing a local filter or takeoff check cannot waive those failures. Guidance,
synthetic recorded controls and altered hit/AI rules are not qualification.

The subsequent [complete-update measurements](local-flight-errors.md) verify
2,087 complete source updates from identical live starting states. They isolate
a correction to C2D4B2's rotation response: the missile's cumulative roll RMS
error falls from 11.975 to 5.378 degrees. The player's numeric trajectory is
unchanged and still fails the return. This is an incremental filter correction;
the entire timing change remains unqualified.

## Reproduce the focused desktop check

With the disk in `local/media/fa18.adf` and the pinned executable available:

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_demo_trace --parallel 8
python tools/native/check_demo_gameplay.py --runner build/native-cmake/native/Release/fa18_native_demo_trace.exe --desktop build/native-cmake/native/Release/fa18_native_timing.exe --legacy-desktop build/timing-legacy-cmake/native/Release/fa18_native.exe --output build/desktop-demo-gameplay
```

`fa18_native_timing.exe` is the alternate desktop link name used while the
user's normal executable was open. An unlocked normal `fa18_native.exe` works
with the same command. Build the pinned native checkout at `b6dfcdc` separately;
do not substitute the current executable for `--legacy-desktop`.

The checker exits **1** for the current gameplay failures. It uses `legacy`
as its oracle and verifies each supplied actual executable independently.
CSV telemetry and standalone player/enemy/missile plots are generated with:

```powershell
python tools/native/compare_demo_telemetry.py --legacy build/desktop-demo-gameplay/original.jsonl.gz --current build/desktop-demo-gameplay/current.jsonl.gz --output build/desktop-demo-gameplay/telemetry
```

The read-only parallel observer uses:

```powershell
build/native-cmake/native/Release/fa18_native_demo_trace.exe local/media/fa18.adf build/desktop-demo-gameplay/shadow-saves 60 320 build/desktop-demo-gameplay/shadow.jsonl shadow build/desktop-demo-gameplay/reference.jsonl
```

`qualify_demo_reference.py --help` describes the pinned-executable, independent
reference and fast-state identity checks. Captures are bounded at 600 simulated
seconds and 512 MiB per trace, then compressed. Tests here were desktop only;
no Amiga or browser build, test or deployment was performed.
