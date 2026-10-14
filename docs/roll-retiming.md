# Roll response at variable simulation rates

`steer_record_5a`, `ease_field` and `decay_toward_zero` feed the C2D496
matrix path's roll displacement. The source filter retains either one half
or three quarters of the previous response, then rotates using its new
value. Linear scaling of both operations independently changes that joint
response/displacement map.

For a fine step fraction `rho` and source retention `q`, the generated
coefficients are `R=(1-q^rho)/(1-q)` and
`M=(rho-q*R)/((1-q)*rho)`. The response uses R and its following rotation
uses M. They are derived from the source arithmetic, with no demo fitting
or second model. Near zero, the original decay is a constant one-word slew;
that branch retains linear timestep scaling instead of being treated as
exponential decay. Explicit clears cancel the response history.

Gameplay uses signed 16-bit products and 32-bit carries/shifts, with no new
division, floating point or 64-bit arithmetic. The added coefficient pairs
occupy 16 bytes for 50/60 Hz. The fixed accumulator grows by 8 KiB at startup;
there are no gameplay snapshots or per-frame allocations. The desktop x7
trial has its own generated pairs, excluded from Amiga builds.

At identical actual original entries, the 60 Hz player roll RMS error falls
from 0.281 degrees to **0.081 degrees**, and enemy roll from 0.091 to
**0.026 degrees**. At 50 Hz the corresponding errors are 0.080 and 0.026
degrees. Pitch, yaw and position local errors retain their previous values.
All 2,087 unchanged source RAM replays and 2,051 reference boundaries match
at each rate. Analytical tests check positive/negative response and joint
motion, both retentions, reset and inactive behavior at 50, 60 and x7.
Exact signed scaling, ten-minute travel, turn/countdown, real damaged-aircraft
speed and 90-second recorded-control checks also pass.

The unassisted fixed-input demo still diverges cumulatively: with this change
its hit is at sample 650 and its return collides at 1855. This is retained as
a numerical diagnostic, rather than accepted as a passing original recording.
The user's revised target permits an approximate retimed model and separate
demo assistance. The [assisted playback](demo-playback.md) completes the shot
and healthy landing at all three tested desktop rates. That assistance writes
only position and attitude; this roll correction applies to ordinary physics
as well. Testing here is desktop only.

Measurements and capture hashes are in [roll-retiming.json](roll-retiming.json).
