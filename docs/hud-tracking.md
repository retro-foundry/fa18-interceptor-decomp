# HUD tracking at the fine simulation rate

C342D0 advances the seeker up to four times while drawing the target box.
Previously each call used a whole original-update pixel increment, even when
flight ran at 50/60 Hz. Its original nonlinear seek, capped speed and signed
rounding remain intact; `native_simulation_word` now integrates those increments
using the fine timestep and retained subpixel carry. Target loss/reinitialization
clears that carry. The inactive adapter retains the original behavior.

C33B38 computes RANGE_RATE from changes in the selected target's range. Its
readout and C33DC8 SHOOT thresholds use range per original time quantum. Sampling
every fine update reduced that value by about seven/eight times. It now samples
at the original elapsed cadence while projection, seeker motion and lock checks
continue at the fine rate. A small Q14 coefficient table normalizes consecutive
samples for their actual seven/eight/nine-update interval. This prevents a steady
closing speed from alternating across the SHOOT threshold as the sample interval
length changes. First/discontinuous samples retain the original accumulated
difference. There is no second flight simulation, runtime division, float,
64-bit correction arithmetic or per-frame allocation.

Presentation used to run these HUD owners with no fine-time binding, advancing
the visible seeker a full source step beyond its live state. Centre and overlay
redraws now bind the isolated snapshot's timestep/carries for their HUD pass and
restore the prior binding. Repeated Boolean basis draws leave live RAM, audio
and simulation carries untouched.

`fa18_native_hud_tracking` obtains a real selected, projected missile target from
the calibrated native original-rate demo, then applies controlled tracking/range
inputs to that captured HUD state. Eight signed fast/slow tracking cases at
50/60 Hz differ from the original within one pixel after five source quanta.
Fourteen consecutive normalized range samples stay within one source unit of a
-690-unit closing rate, with a stable SHOOT=2 cue at every subsequent fine
update. The first sample separately preserves source warmup behavior. The test
also checks 360 isolated overlay redraws and at least ten half-frame target-box
positions against the widescreen world projection; live state remains identical
and gameplay allocation violations stay zero.

These are native subsystem and desktop rendering checks, not fresh original
Amiga execution or universal trajectory parity. Desktop is the only platform
built/tested in this batch.

```powershell
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_hud_tracking$' --output-on-failure
```
