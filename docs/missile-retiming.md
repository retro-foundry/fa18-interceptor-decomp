# Missile physics at 50 and 60 Hz

## Speed ramps

C23A7E's unclassified-record arms add 480 speed units while accelerating and
slew by 576 units while approaching a speed target. Those source increments
were still applied whole on every fine update, unlike the aircraft ramps.
At 60 Hz the missile therefore accelerated about 8.33 times too quickly.
This was a simulation defect, independent of demo checkpoint corrections.

The constant increment now passes through the existing integer timestep table
before the original speed clamp. The inactive adapter still executes the
unchanged original increment. The speed targets, missile guidance, lifetime
and collision rules are retained; no demo data supplies a speed or outcome.
There is no new division, floating-point or 64-bit gameplay arithmetic.

The desktop whole-update probe reproduces 2,087 original updates at each rate
with exact full-RAM replay and zero allocation violations. Its live original
states also match all 2,051 boundaries of the retained calibrated pre-adapter
demo. Each fine comparison begins at that same actual original state, with
corrections disabled.

| Fine rate | Missile speed RMS before | RMS after | Maximum after |
| --- | ---: | ---: | ---: |
| 50 Hz | 135.659 knots | 0.0503 knots | 0.0768 knots |
| 60 Hz | 160.241 knots | 0.0412 knots | 0.0630 knots |

Both rates remain within one original speed unit (1/12 knot). The captured
cases cover acceleration, the final clamped increment and the speed plateau.
`check_missile_slew.py` qualifies those conditions from fresh source entries.
The local attitude errors remain separate: at 60 Hz their pitch/yaw/roll RMS
are 1.258/0.732/2.984 degrees, so the speed fix alone does not solve that drift.

```powershell
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_missile_slew$' --output-on-failure
```

This evidence is desktop-only and uses the retained native original model;
it is not a fresh original-Amiga execution or a hardware performance result.

## Velocity damping and movement

C149BE's `attenuate_offset` retains three quarters of world velocity in its
normal airborne branch. The missile still applied that whole source response
on every fine update. Retiming its speed ramp alone left velocity damping
roughly seven/eight times too fast.

The missile now uses the fractional retention and joint response/movement map
derived from that original update. The existing generated coefficients for
retention 3/4 supply the fine state and its corresponding displacement input.
Grounded X/Z and the source's small-value half/full branches keep their original
operations. The collision query receives the same integrated motion, including
an airborne velocity crossing zero; an actual ground clear still cancels Y.
No aircraft velocity filter is changed.

| Rate | Local velocity RMS before, X/Y/Z (m/s) | After (m/s) |
| --- | --- | --- |
| 50 Hz | 29.84 / 16.17 / 27.87 | 2.76 / 4.36 / 1.70 |
| 60 Hz | 32.19 / 17.49 / 30.15 | 2.84 / 4.39 / 1.72 |

C2D496's launch response also divides by a decreasing integer countdown.
Its stored fine word truncates the carried fraction. Selecting the lower
integer bound for that response divisor brings it closer to the original
post-decrement calculation; the stored timer and lifetime events are retained.
Local yaw RMS becomes 0.507 degrees at 50 Hz and 0.583 at 60 Hz. Local
pitch/roll RMS remains about 1.24/2.90 and 1.26/2.99 degrees respectively.
Original threshold switching and coarse overshoots prevent exact attitude
agreement when every guidance calculation continues at the finer rate.

The state accumulator and coefficient tables already exist. Signed long
products are split into 16-bit lanes with 32-bit carries. Tests check both
signs, zero crossings, reset/startup, and 20,000 extreme/random values against
a wide host oracle. Gameplay adds no floating point, 64-bit arithmetic,
division, per-frame copies or allocation.

## Whole missile trajectory

The `natural-missile` desktop diagnostic holds only aircraft poses to the
offline original track. Every missile field remains simulated, including its
inherited live launch speed. No missile correction is emitted. Comparing its
position with original endpoints interpolated to each completed fine time:

| Rate | Position RMS before | After | Peak before | After |
| --- | ---: | ---: | ---: | ---: |
| 50 Hz | 95.53 m | 26.56 m | 128.72 m | 46.18 m |
| 60 Hz | 101.37 m | 26.03 m | 136.26 m | 45.74 m |

Both missiles make real hits at input sample 635, versus 637 in the original
model. The controlled before trial disables only the new velocity filter;
the countdown lookup and aircraft pose inputs are the same. This separates
missile drift from aircraft trajectory drift. It is not a claim of an identical
launch velocity or of complete ordinary-flight trajectory parity.

`check_natural_missile.py` rejects missile correction writes, compares at the
current reference time, bounds positional drift and requires a genuine hit within
three original input samples. The local whole-update probes independently
retain 2,087 exact original full-RAM replays and all 2,051 authority boundaries
at both rates. Measurements and capture hashes are in
[missile-retiming.json](missile-retiming.json).

## Exact small division lookup

C2D496's three response divisions have word numerators and guarded positive
divisors 1..15. A 32-byte reciprocal table and one quotient correction replace
those divisions exactly. All 983,040 signed-word/divisor combinations reproduce
the original packed quotient and remainder, including -32768. The generic
DIVS helper retains its wider-domain behavior.

## Gameplay qualification

All six ordinary missions complete at both 50 and 60 Hz, with actual executable
RAM/save reproduction and cold Next Mission checks. The 50 Hz qualification
uses four fresh adaptive routes and two preserved cannon routes independently
reverified on this build. Some other automated pilot attempts fail; their
captures are retained rather than accepted or overwritten. The diagnostic
pilot's turn, aiming and carrier-approach changes emit keyboard input only.
See [the full mission report](desktop-missions.md).

The complete assisted demo also passes at 50, 60 and x7, including the first
launch interval and rendered halfway poses. Those demo corrections are
separate from the uncorrected missile measurements above. An aircraft-wide
velocity trial reduced local error but failed the recorded throttle-control
regression at cursor 131635; it was rejected and is retained under
`build/missile-physics/all-velocity`. Original mission rules, damage, stock,
collision ownership and outcome gates are unchanged.
