# Seven physics steps per original interval

The desktop-only `x7` experiment uses exactly seven fine updates for each
calibrated source quantum, `10287/74080` seconds. Its rate is
`518560/10287 = 50.40925439875571 Hz`, rather than rounded 50 Hz. All flight
calculations run at this fine rate. No original model runs alongside it, and
no reference state corrects this experiment.

This is a diagnostic option in `fa18_native_demo_trace` and
`fa18_native_records_error`, not a change to the default executable or Amiga
timing. The diagnostic wall clock uses host arithmetic; the flight scaler
uses exact 32-bit byte lookup contributions for `1/7`, with no runtime
division, floating point or 64-bit arithmetic. The 6 KiB scale table and
four-byte missile response pair are excluded from Amiga builds. The source
units come from C149BE/C14B16, C31F4C and C3201A; the response pair preserves
the existing C2D4B2 quarter-retention joint map at the new step fraction.

## Whole-demo result

The experiment still fails against the calibrated pre-adapter native oracle
`b6dfcdc`. The capture runs for 305 seconds, rather than stopping after the
early takeoff or shot. It records player, enemy and missile altitude,
pitch/yaw/roll, world velocity and speed at the same recorded input cursors.
No clock offset is fitted and no acceptance gate is weakened.

| Event | Original input sample | Seven-step experiment |
| --- | ---: | ---: |
| Takeoff | 118 | 117 |
| Missile launch | 600 | 599 |
| Enemy hit | 637 | 681 |
| Enemy removal | 739 | 1008 |
| Healthy touchdown | 1922 | Absent; collision damage at 1796 |
| Landing stop | 2033 | Absent |
| Recording completion | 2045 | Absent; stalls at 1796 |

The player is removed after the return collision. At launch, its altitude
differs by 1,693 feet and yaw by 15.04 degrees. Exact step grouping removes
the alternating subdivision counts, but does not correct the coupled flight
response, update-order and contact errors. It must not be accepted as a
gameplay fix.

## Diagnostic qualification

All 14,997 observed physics steps have the exact expected source counter and
source-due flag: one source interval per seven steps, for 2,142 complete
intervals. The identical-entry probe reproduces all 2,087 original RAM updates
and all 2,051 retained original boundaries. Every local case has exactly seven
fine steps, with no endpoint interpolation needed. These are diagnostic
integrity checks, separate from the failing cumulative result.

The ordinary 60 Hz path retains all sixteen actor cores, timestamps and
cursors at all 17,563 pre-completion boundaries. Adding optional live child
tracing leaves all 1,509 boundaries in a 30-second x7 replay unchanged; its
21,684 before/after snapshots have ordered, paired stages and complete query
points. No gameplay allocations occur. The arithmetic test covers signed
32-bit extrema, exact source deadlines, constant-speed displacement and the
joint missile response. Generated-table checks pass.

Hashes, local errors and telemetry summaries are in
[source-x7-timing.json](source-x7-timing.json). Raw captures and plots remain
compressed or bounded in ignored desktop diagnostic storage.

```powershell
cmake --build build/native-cmake --config Release --target fa18_native_demo_trace fa18_native_records_error fa18_native_simulation_time_test --parallel 8
build/native-cmake/native/Release/fa18_native_demo_trace.exe local/media/fa18.adf build/x7-saves x7 305 build/x7.jsonl
build/native-cmake/native/Release/fa18_native_records_error.exe local/media/fa18.adf build/x7-probe-saves x7 305 build/x7-probe.jsonl
```

The subsequently authorized demo checkpoint corrections are a separate
experiment. A corrected demonstration cannot replace these uncorrected
flight and gameplay checks.
