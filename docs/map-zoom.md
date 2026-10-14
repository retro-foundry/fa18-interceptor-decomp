# Free-flight map zoom timing

C29042/C29548-C295D0's camera adjustment applied an entire scripted movement
and settling tick on every fine update. Mode-one selection now retains the
original waypoint/filter cadence and integrates its published camera velocity
at each 50/60 Hz step through the existing integer timestep tables. Aircraft
flight calculations retain their selected rate. No second game simulation,
new allocation, floating-point, division or 64-bit gameplay math is added.

Location selection could also set its camera gates before C10A24 consumed them.
On an intervening fine frame, state five took the direct-view arm and snapped
the map onto the aircraft. C10A24 and C10AE6's free-flight handoffs now poll in
the same frame as selection, without advancing the shared countdown early.

Desktop presentation accepts a fine camera movement only when it equals the
actual completed timestep accumulator. Held poses also qualify; unexplained
presets and teleports still reset interpolation history.

The complete normal-key path covers title/menu, Free Flight, code acknowledgement,
location two, aircraft one, the entire zoom and active flight. Separate original
and fine runs require a stable overview pose throughout selection, correctly
scaled motion, visible midpoint interpolation without live RAM writes, and
exact full final RAM agreement with the desktop executable.

| Clock | Zoom seconds |
| --- | ---: |
| Original calibrated owner | 12.640 |
| 50 Hz | 13.200 |
| 60 Hz | 12.500 |
| Exact x7 | 13.331 |

These are native source-owner comparisons, not fresh original Amiga execution.
The fix is scoped to free-flight mode one. A broader scripted-camera trial
changed normal mission timing and was rejected; its failing evidence remains
under `build/map-zoom-mission-regression`. All six sealed ordinary mission inputs repeat with identical final RAM, saves,
physics counts and cold Next Mission selection. Their expected hashes are preserved. Measurements are in [map-zoom.json](map-zoom.json).

```powershell
cmake --build build/native-cmake --config Release --target fa18_native fa18_native_map_zoom_test --parallel 8
ctest --test-dir build/native-cmake -C Release -R '^fa18_native_map_zoom$' --output-on-failure
```
