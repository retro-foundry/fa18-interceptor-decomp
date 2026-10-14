# Missile timestep defects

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
