# Complete flight update errors — 2026-10-13

The original calibrated model is a read-only measurement oracle. There is no
reference feedback or trajectory correction in playable code. Desktop testing
is the only runtime qualification in this batch. The complete timing change
**still fails gameplay qualification**: the player crashes on return at input
sample 1632 instead of landing at 1922 and stopping at 2033.

`fa18_native_records_error` replays C1C63E/C22C80 from each actual original
demo entry. One unchanged source update is compared with enough 60 Hz updates
to bracket the same elapsed interval. All **2,087** source replays reproduce
the complete live game RAM. All **2,051** calibrated reference checkpoints
match the probe's live trajectory, at identical ticks and recording cursors.
No gameplay allocation violations occur. The pinned native reference is
`b6dfcdc`; this is not a new original-CPU execution claim.

`analyze_records_error.py` exports altitude, pitch/yaw/roll, world velocity,
speed and response errors. Its endpoint estimate uses the known timestep
fraction, with no fitted time offset. It also reports minimum error over the
fine time bracket. Birth, death, damage, hit, contact and AI-state transitions
are reported separately; it does not blend them into numerical comparisons.
C2D70C's bank-filter coordinate sign changes are normalized before comparison.
Fine accumulators start fresh for each case, so this measures local numerical
error rather than cumulative trajectory fidelity. Both checks are required.

## Isolated rotation-response correction

C2D4B2–C2D5F6 computes two successive half sums. Without word overflow this
retains one quarter of the previous response and three quarters of the target.
The source uses the updated response to rotate. Applying a linear timestep
scale separately to the response and displacement changes that joint map.

For `rho = 74080/(Hz*10287)` and `alpha = 3/4`, the generated response
coefficient is `R = (1-(1-alpha)^rho)/alpha`. The jointly retimed motion input
uses `M = (rho-(1-alpha)*R)/(alpha*rho)`. The helper applies both coefficients
to the actual source response increment, retaining integer remainders.
Two Q16 coefficient pairs occupy **eight bytes**. Gameplay uses signed 16×16
products and shifts, with no division, floating point or 64-bit arithmetic.
The maximum product plus carried remainder fits a signed 32-bit value.
The two extra carries increase fixed accumulator storage by **8 KiB**;
there are no new gameplay snapshots or per-frame copies.

Only `smooth_record_velocity` uses this correction. The class-10 player and
enemy path retains its previous response. The inactive adapter still returns
the original source result exactly. The source's word operations and two
half-sum ordering remain authoritative; this change does not establish exact
fine-step behavior across every possible word-overflow transition.

| Local RMS error, identical starting state | Before | Corrected |
| --- | ---: | ---: |
| Missile altitude | 7.035 ft | 5.589 ft |
| Missile pitch | 1.648° | 1.258° |
| Missile yaw | 0.825° | 0.732° |
| Missile roll | 3.615° | 2.984° |
| Player pitch / yaw / roll | 0.085° / 0.089° / 0.281° | Identical |
| Enemy pitch / yaw / roll | 0.108° / 0.029° / 0.091° | Identical |

In the cumulative demo the missile roll RMS error falls from **11.975° to
5.378°**, pitch from 3.748° to 3.561°, and yaw from 57.383° to 57.138°.
Altitude RMS increases slightly, from 1,332.286 to 1,351.197 feet; the missile
starts from the already divergent player trajectory. This is why an isolated
filter improvement cannot qualify the combat or the complete flight.

The hit moves 0.067 seconds earlier, but remains at sample **645**, versus
the reference's 637. Enemy removal remains at 764, versus 739. Every measured
player position, attitude, velocity and speed is unchanged at all **17,563**
pre-completion fine boundaries. The enemy's numeric trajectory first differs
at the slightly earlier hit. Playback completes at sample 2045, and the same
return crash remains. Fresh standalone desktop executables reproduce both
the reference and current diagnostic traces; strict gameplay qualification
correctly exits 1. Its failure gates have not been weakened.

## Validation and rejected coupled trials

The desktop arithmetic test checks each signed response and joint displacement
against an independent analytical quarter-retention map at 50 and 60 Hz, then
checks reset and inactive-adapter behavior. Existing exact timestep scaling,
distance, turn and countdown checks also pass. Generator `--check` verifies
the tracked table. Negative capture checks reject source replay mismatches,
missing actor cases, a missing middle reference checkpoint and truncation.

Restoring the full source carrier query offset, converting all response
filters together, extending the angle-grid map, and a whole-update fractional
operator experiment were tested separately. Some improved early flight or
local errors, but none preserved combat, return and landing together. Their
patches and compressed captures remain in ignored diagnostic storage. They
are absent from playable code. The original reference never takes corrections
from these trials.

Further isolated checks show the same coupling problem. Retiming the roll
response alone reduces player local roll RMS from 0.281° to 0.079° and enemy
roll RMS from 0.091° to 0.026°. It restores the missile hit to sample 637,
but advances the return crash to **1013**; it is discarded. A bank-filter
conversion slightly reduces local yaw error but worsens the accumulated
trajectory. A bank-input-lag experiment survives a landing, but misses the
enemy and lands with a heading almost opposite the reference. That also fails
and is discarded. Survival alone cannot waive the trajectory or combat checks.

These tests narrow the remaining issue to coupled update order as well as
retention: C2D4B2's bank target uses the preceding roll before updating the
pose, and C149BE's gravity term uses the preceding airspeed. Increasing the
update rate changes the duration of those dependencies. Future work must
qualify their complete joint map; independently fixing each scalar decay
does not establish gameplay equivalence.

Machine-readable summaries and artifact hashes are in
[local-flight-errors.json](local-flight-errors.json). Reproduce the local check:

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_records_error --parallel 8
build/native-cmake/native/Release/fa18_native_records_error.exe local/media/fa18.adf build/local-errors-saves 60 305 build/local-errors.jsonl
python tools/native/analyze_records_error.py build/local-errors.jsonl --authority build/desktop-demo-original-oracle/legacy.jsonl --output build/local-errors
```

Run the full desktop comparison in [desktop-timing-error.md](desktop-timing-error.md)
separately. A zero source-replay mismatch count is diagnostic integrity, not a
passing gameplay result. Player flight, AI, carrier contact and their coupled
timestep behavior still require correction and whole-demo qualification.
