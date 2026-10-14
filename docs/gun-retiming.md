# Gun rounds at the selected timestep

The bullet slots use C1518C/C15688/C159AE/C266AE, separately from the missile
records. Their travel, gravity, lifetime and burst admission had retained a
whole source update on every fine frame. At 60 Hz this made rounds move about
8.33 times too quickly, expire too soon and consume ammunition too quickly.

Motion, gravity and collision sweeps now use the existing integer timestep
table on every fine update. Cannon free flight preserves C266AE's affine map:
`v' = v - g; p' = p + v'`. Fractional displacement uses
`rho * (v_fine - g * (1-rho)/2)` rather than repeatedly applying the source's
whole gravity or substituting a different Euler trajectory. The source gravity
is 256 units; its half-step term is obtained from the existing byte tables.
Collision retries reverse scaled travel and its fractional carry. Cell wrapping,
launch data, collision meshes and damage rules retain their original owners.

Burst admission, cooldown and integer lifetime ticks remain discrete events at
their original elapsed-time cadence. Movement and collision continue at 50/60
Hz. Reusing a slot clears its numerical carries. There is no new floating point,
division, 64-bit gameplay math, frame allocation or second live simulation.

## Desktop owner comparisons

`native_gun_timing` observes actual unadapted control-effect entries reached
through normal keys and an earned pilot log. It separately replays the original
owner and fine steps from that same entry. The original full-RAM replay matches
at all 3,051 observed entries per rate, with zero gameplay allocation violations.
All 60 firing intervals, ammunition/shot counters and 60 expiry transitions
agree. Numerical comparisons cover 1,140 real free-flight round entries:

| Rate | Position RMS / maximum (source units) | Velocity RMS / maximum (source units) | Lifetime error |
| --- | ---: | ---: | ---: |
| 50 Hz | 0.4632 / 0.8807 | 0.1027 / 0.1027 | 0 |
| 60 Hz | 0.7374 / 1.1348 | 0.7141 / 0.7141 | 0 |
| Exact x7 | 0 / 0 | 0 / 0 | 0 |

The largest position error is approximately 1.69 mm under the original position
scale. Diagnostic interpolation only estimates the known source-time endpoint
between two fine states; it never changes the game. Birth/impact transitions
are kept separate from these numerical comparisons. This local free-flight
scenario does not hit an aircraft; live damage is checked separately through
ordinary [desktop mission routes](desktop-missions.md). This is retained native
source-owner evidence, not a fresh original-Amiga execution or hardware-speed
claim. [gun-retiming.json](gun-retiming.json) retains the measurements.

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_gun_timing --parallel 8
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_gun_timing$' --output-on-failure
```

## Live cannon damage and complete escort

A separate read-only diagnostic pilot selects the cannon through ordinary
weapon keys and forbids missile fire. At 60 Hz, the escort earns six gun hits,
spends 189 ammunition units and earns zero infrared/radar missile hits. Enemy
record eight advances damage 0 -> 1 -> 2; its destruction flag first appears
on the third hit. Further in-flight rounds can still strike the wreck through
the unchanged collision code. No hit, damage, lifetime or objective is seeded.

The route completes takeoff, combat, carrier arrest, saved result and menu
return. The actual desktop executable matches the diagnostic's complete final
RAM and saved pilot log, then cold-loads mode five. Its normal-key sequence is
sealed in [desktop-gun-escort-60](../tools/native/fixtures/desktop-gun-escort-60/qualification.json).
`fa18_native_gun_escort` replays it and checks the complete RAM/save/clock
hashes. All six ordinary missile-based routes also complete after the gun fix;
they are not used as a substitute for this cannon damage check.

```powershell
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_gun_escort$' --output-on-failure
# Generate a new ordinary-key cannon-only diagnostic route:
python tools/native/check_full_missions.py --runner build/native/fa18_native.exe --out build/gun-escort-new --rates 60 --modes 4 --seconds 1800 --gun-only --verify-playable
```

The first attempted cannon route still allowed the diagnostic pilot's automatic
weapon choice to switch back to radar missiles. That run is retained as a
failed cannon qualification. The current check requires at least three gun
hits, consumed ammunition and zero missile-hit increments as well as a complete
mission. No gameplay rule was changed to make the test pass.
