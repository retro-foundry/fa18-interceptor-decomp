# Whole-demo timing regression — 2026-10-13

This is the historical `5978f46` result against the uncalibrated source-wait
path. The user subsequently specified the calibrated pre-change ~7.2 Hz model
as the oracle. See [the current desktop measurements](desktop-timing-error.md)
for that pinned baseline, the independent observer checks and remaining failures.

The current 60 Hz time adapter at `5978f46` fails the desktop demo. The
[machine-readable result](demo-gameplay-qualification.json) retains event,
field, media and executable evidence. Do not treat
the earlier 90-second takeoff or 30-second distance checks as gameplay
qualification. This check changes diagnostics and documents the failure; it
does not change flight physics, AI, collision rules, simulation rate or
interpolation.

## Oracle and comparison

`fa18_native_demo_trace` links the same desktop runtime objects as
`fa18_native`. Its rate-zero replay uses the unchanged original timer/display
waits, with no time adapter, flight-cadence gate or presentation history. This
matches the executable's `--timing original --clock pal --aspect original`.
The comparison is between native source-timing behavior and the changed native
simulation, rather than an original CPU/emulator execution claim.

Both runs load the same local ADF and disk recording into fresh save directories,
with fog off. The observer records all 164 core bytes of all sixteen actors at
C0EFD4/pre-input whenever the input cursor, an actor's state or a camera changes.
The byte cursor identifies the same recorded input, independently of elapsed
time. No clock offset, fitted combat time, HUD masking or inferred reference
trajectory is used. Full desktop traces verify those sampled cores and PAL
timestamps against the actual freshly linked executable, with desktop
interpolation enabled on the 60 Hz run.

The original recording reaches its sentinel at sample 2045. It takes off,
shoots down the enemy, returns, lands, stops and remains alive. The current run
stalls at sample 757 and is observed through a bounded 600 simulated seconds.
The oracle continues for ten seconds after the sentinel to record subsequent
state. A recording wrap is explicitly reported separately from reaching a
menu; the oracle's final screen is still `scene-setup`.

## Observed failures

| Event | Original input sample | Current input sample |
| --- | ---: | ---: |
| Takeoff | 118 | 118 |
| Missile launch | 600 | 599 |
| Enemy hit / missile removal | 637 | 696 |
| Enemy removal | 739 | Not reached |
| Player collision damage | None | 757 |
| Player removal | None | 757 |
| Touchdown | 1922 | 757, during the crash |
| Stop after landing | 2033 | Not reached |
| Recording completion | 2045 | Not reached |

All 757 common input samples have identical player stick ramps, throttle phase
and throttle hold history. Nevertheless, the player trajectory already differs
at sample 84. By sample 757 the two player positions are approximately 22,636
feet apart. Enemy positions first differ at sample 2; its AI state transitions
also diverge before combat. The original enters state 9 at sample 559; the
current run does not enter that state before the crash. Actor lifetimes and
camera transitions differ too.

The observer interprets original byte operations explicitly: the enemy-hit
marker is bit 4 of byte `record+2`, which is mask `0x1000` of the header word.
Ground contact is bit 7 of byte `record+3`, or header-word mask `0x0080`.
Checking word mask `0x0010` for the hit would incorrectly miss this event.
Expiry timers, fuel, hit counters, speed and bank-filter values are reported at
matching input samples to help locate divergence. Fractional numerical
differences are reported separately from asserted gameplay outcomes.

Both runs have zero gameplay allocation violations. The full desktop
executable reproduces the retained original and current cores exactly. This
also verifies that the failure is present with desktop presentation enabled.
The oracle compared with itself passes every acceptance check; comparison to
the changed simulation fails.

## Reproduction

Use the freshly linked CMake executable, or run `scripts/build_native.py` to
refresh the convenience copy. Building a CMake target alone does not copy it
into `build/native/`.

```powershell
cmake -S . -B build/native-cmake -DBUILD_TESTING=ON
cmake --build build/native-cmake --config Release --target fa18_native fa18_native_demo_trace --parallel 8
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_demo_gameplay$' --output-on-failure
```

The test currently exits unsuccessfully because the gameplay regression is
real. It is not marked `WILL_FAIL` and is not waived by the short takeoff test.
Results, executable/media/trace hashes and compressed captures are retained
under `build/desktop-demo-original-oracle/`. Captures stay below the 512 MiB
diagnostic limit. No Amiga or browser tests are run by this check.

## Remaining investigation

The failure is broader than missing input pulses. Inspect the original owners
before changing their numerical or event semantics:

- `record_matrix_update.c`, C2D408–C2D99A: source rotation, quantized Euler
  extraction and angular response feeding later turns and manoeuvres.
- `matrix.c::adjust_matrix_record_depth`: the bank filter at `record+0x54`
  advances each fine step without the time scaling used by other filters.
- `main_loop_flight_controls.c`: sight/range phase byte `record+0x39` and its
  consumers; updating one counter changes the cadence of dependent decisions.
- `flight_dynamics.c`, C25B66/C266AE: the generic `sub_long` uses a saved
  time-scaled displacement even for scene scratch coordinates whose additions
  are unscaled. Motion-candidate probes also subtract source rates from fine-step
  positions. Spatial collision retries must preserve their original meaning.
- C2C392 and the record action/expiry owners: AI feedback, damage and discrete
  transitions need the complete combat and landing oracle, not just takeoff.

This recorded demonstration cannot establish safety for every mission, weapon
or player action. Further changes need this whole-demo test to pass and the
relevant individual mission/weapon scenarios to be checked. No claim of
whole-game safety or physical aircraft accuracy follows from a passing
distance integral alone.
