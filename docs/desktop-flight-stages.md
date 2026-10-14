# Ordered flight-stage evidence — 2026-10-14

The optional `stages` argument to `fa18_native_records_error` captures the
actual controls, speed selector, matrix, root movement and candidate-query
calls. Each snapshot contains the actor core immediately before and after
that call. Query snapshots also retain the actual point passed to C26EBE.
The source replay remains read-only authority; no measured error feeds back
into either live gameplay or the original model.

Both desktop 50 and 60 Hz probes reproduce all 2,087 complete original RAM
updates and all 2,051 pinned-reference boundaries. Adding the observer leaves
all 6,261 source/fine actor cases unchanged at 60 Hz. Six negative checks reject
missing or duplicate stages, shortened actor cores, invalid steps, missing
query arguments and a source-replay mismatch. Captures are compressed and each
remains below the 512 MiB budget. Amiga builds exclude these hooks and copies.

The original source order is controls, C13 speed selection, C2D408 rotation,
C149BE root movement, then C26EBE support/collision query. Velocity direction
uses the newly rotated pose. The bank target uses preceding roll; the gravity
lookup uses preceding airspeed. These dependencies have different owners.

The takeoff transition exposes an error hidden by stable-mode RMS:

| Same original entry, sample 118 | Pitch response before matrix | After matrix | Ground contact after root |
| --- | ---: | ---: | --- |
| One original update | −63 | +1 | Cleared |
| First 60 Hz update | −63 | −56 | Cleared |
| First 50 Hz update | −63 | −54 | Cleared |

The original grounded response runs before contact is cleared. Fine updates
clear contact while that response is still negative and then select the
airborne response path. This is an observed mode-transition difference,
not a proposed impulse or a justification for delaying all physics.

The query also exposes a stale vertical increment. At sample 117, the original
query Y is 30,472, equal to the carrier-clamped actor Y, with zero stored vertical
velocity. The first fine query uses Y 30,490 at 60 Hz, or 30,493 at 50 Hz,
although the actor is still at 30,472 and its stored vertical velocity is zero.
`native_simulation_applied` retained the attempted vertical displacement before
the carrier clamp. Subtracting it from the clamped position moves the probe
above the actor. C26EBE consumes a point and face query; it has no two-endpoint
swept-segment argument. The prior segment interpretation requires correction.

These measurements identify a concrete support-query error and a separate
controller/contact ordering error. They do not qualify a correction or the
full demo. The accepted 60 Hz model still hits at sample 645 and crashes at
1632. Failed coupled experiments remain outside playable code.

The [zero-rate ground query correction](desktop-ground-query.md) subsequently
fixes the stale Y offset, with an explicit contract check at both rates. It
leaves this demo's actor trajectory unchanged; the contact response difference
in the table above still requires correction.

[desktop-flight-stages.json](desktop-flight-stages.json) retains transition
states, source identity and capture hashes. Reproduce the desktop-only evidence:

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_records_error --parallel 8
build/native-cmake/native/Release/fa18_native_records_error.exe local/media/fa18.adf build/stages-saves 60 305 build/stages.jsonl stages
python tools/native/analyze_flight_stages.py build/stages.jsonl --output build/stages-analysis
python tools/native/analyze_records_error.py build/stages.jsonl --authority build/desktop-demo-legacy-oracle/damage-slew-qualification/original.jsonl.gz --output build/stages-analysis
```
