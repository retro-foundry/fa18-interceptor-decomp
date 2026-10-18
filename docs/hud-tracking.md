# HUD tracking at the fine simulation rate

## Seeker presentation interval, 2026-10-18

The isolated renderer captured C342D0's pre-HUD seeker, then advanced it again
when drawing an interpolated image. At the left endpoint of a real tracking
interval, the previous visible position was `(208,92)` but presentation already
showed `(208,91)`. The world still used the previous pose. The old HUD test
compared centre and overlay redraws with one another and missed this phase error.

Presentation now resolves the seeker between its previous completed position
(the pre-HUD capture) and the live completed position, using the same fraction
as the world. An isolated HUD binding draws that resolved position without
running another seeker step. Both Boolean overlay passes reuse it. Invalid
coordinates never participate in interpolation: acquisition publishes the
initialized position, loss retains the source sentinel, and camera/history cuts
or interpolation disabled show the current endpoint immediately. Projection
rejection still hides a seeker whose target is outside the image.

The focused HUD check passes live acquisition/loss/reacquisition with stale
fractional carries at 30/50/60 Hz, 12 signed source/fine seek cases and 24 range
samples at 30/50/60 Hz; six acquisition/loss/motion/cut/unblended transitions
cover 30 resolved positions and 60 overlay redraws. A real demo segment also
checks the left, half and right endpoints, 360 isolated overlays and 14 target
box/world projections. Live frontend state, audio and simulation carries remain
unchanged, with zero allocation violations. The first range sample is checked
against its actual elapsed source fraction, including 30 Hz warmup.

The rebuilt MSVC playable also completes a 4,500-PAL-tick headless demo at 60 Hz
simulation and 120 Hz widescreen presentation: 90 simulated seconds, 5,155
flight steps and zero gameplay-heap/SDL allocation failures. Normal PCM state
advances without opening a host audio device.

This is a shared desktop/browser presentation fix, tested on desktop. Amiga uses its existing direct HUD
and no presentation interpolation. Evidence and failing cases are retained in
`build/hud-tracking/`. The older general presentation, spawn and temporal checks
have scene-setup/absolute-tick failures; unchanged-commit comparisons are recorded
separately rather than weakening their assertions. No fresh full-mission or
physical Amiga qualification is claimed for this batch.

## Earlier tracking and gameplay qualification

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

The full assisted demo passes at 50, 60 and x7, including the enemy hit, healthy
landing and recording completion. Ordinary gameplay is separately qualified:
all six missions at 60 Hz reach their objectives, land, save earned progress and
return to the menu. Their normal-key replays in the actual desktop executable
match all 1 MiB of final RAM and the saves. All six saved pilots also admit the
expected Next Mission through normal keys after a cold restart. There are no
gameplay allocation violations or demo corrections in these mission flights.

[hud-tracking.json](hud-tracking.json) records the executable hash and outcomes.
The new immutable `desktop-missions-60-hud-tracking` fixtures retain these
qualified keyboard routes for regression. Historical fixture sets stay intact.
Subsequent demo pose interpolation is qualified separately in
[demo-playback.json](demo-playback.json). The HUD qualification above records
the executable and outcomes of this HUD batch.

```powershell
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_hud_tracking$' --output-on-failure
```
