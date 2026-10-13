# Simulation and presentation timing

The playable builds use time-scaled physics at these fixed rates:

| Platform | Flight simulation | Presentation interpolation |
| --- | ---: | --- |
| Desktop and browser | 60 Hz | Enabled |
| PAL Amiga AGA | 50 Hz | Disabled |
| NTSC Amiga AGA and Amiga RTG | 60 Hz | Disabled |

`native_frontend_step()` consumes every selected service step. It separates
flight physics from the original 50 Hz menu, viewport and audio owners.
Desktop/browser initialize the same integer time adapter as Amiga, rather
than gating the whole flight update inside the service loop. The diagnostic
`--timing original` path retains its original evidence behavior.

## Distance, speed and elapsed time

At constant speed, `seconds = 3600 * nautical_miles / knots`. For example,
600 knots covers one nautical mile in six seconds. With changing speed,
travel follows the integral of speed over elapsed time.

The recovered units establish this calibration: C31F4C displays record
+0x6E divided by 12 as knots; C149BE/C14B16 rotate that speed into a movement
vector and multiply its components by four; C3201A displays five feet per
1024 position units. One unscaled source increment therefore represents
`4 * 5 * 12 * 3600 * 0.3048 / (1024 * 1852)`, or `10287/74080` seconds.

`flight/simulation_time.c` applies `74080/(Hz*10287)` of that increment on
each 50/60 Hz step, retaining fractional remainders in fixed startup storage.
Movement, angular responses, control ramps, fuel and countdowns use this
adapter. Pointers, flags, initialization, teleports and event counts retain
source semantics. Recorded input keeps its original file format and sampling
cadence, with held input applied on every physics step. Increasing update
frequency increases temporal resolution without multiplying travel speed.
This calibrates the original game's units; it does not replace its aircraft
model with a new aerodynamic model.

## Interpolation and independent clocks

Desktop/browser snapshot timestamps use absolute simulation microseconds,
including the menu/startup phase. Consecutive 60 Hz snapshots are 16,666 or
16,667 microseconds apart; PAL callback timestamps must not alias two physics
steps to the same time. Interpolation blends the preceding and current poses
at the render fraction. Camera cuts and entity births reset the relevant
history. Isolated rendering advances neither live physics nor audio.

Desktop automatically selects its monitor's presentation refresh. Explicit
`--render-hz N` changes image pacing alone. Browser uses the same native loop
and retains its fixed canvas dimensions and aspect-preserving CSS scaling.
Amiga displays live indexed pages without allocating presentation snapshots.
See [Amiga timing](amiga-timing.md) for hardware audio, catch-up, cockpit and
memory qualification.

Clocks retain simulation debt under load; they do not drop physics or change
the speed scale to disguise missed deadlines. Real-time travel consequently
requires enough CPU time to service the requested 50/60 steps per second.
An overloaded machine can lag wall time until it catches up. The window
summary reports both `simulation_us` and `wall_elapsed_us` so that this is
measurable. Physical Amiga throughput is still unqualified.

## Focused validation

- `native_simulation_time_test.c`: ten minutes at 50 and 60 Hz produce identical
  distance, turns and countdowns, including signed long-motion precision.
- `native_simulation_game_test.c`: actual demo aircraft move on every measured
  physics step, with distance within 0.1% of the displayed-knots integral.
  It checks both Amiga rates, fog states, catch-up and persistent cockpit art.
  Desktop/browser checks blend 1,335 intermediate poses at 16.667 ms snapshot
  boundaries without changing live game RAM, physics counts or audio.
- `check_flight_cadence.py`: the desktop executable has byte-identical game
  state, live endpoint images, PCM and flight traces at 60/120/144 Hz image
  rates. The travel/speed-integral ratio is 0.999316 over 1,078 samples.
- Real-time desktop and browser checks run a 30-second demo, reporting the
  simulation rate, actual physics count, interpolation and elapsed wall time.
  Desktop measures 30.008911 seconds and Chromium/Wasm 30.015 seconds for
  30 seconds of simulation, with 1,352 active flight steps after startup.
  Their demo travel agrees with the displayed-speed integral within 0.1%.

Earlier service-loop and full-update-gate measurements are preserved in
[timing history](timing.history.md); they do not describe the current playable
simulation policy.
