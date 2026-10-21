# Gamepads and USB flight sticks

Desktop and browser builds detect SDL gamepads and unmapped USB flight sticks.
The first supported connected controller is primary. Connecting another device
keeps the current primary; disconnecting publishes neutral input before selecting
another. Keyboard and mouse remain available. Browsers may require pressing a
controller button before exposing it to the Gamepad API.

Xbox-compatible gamepads use the flight profile below.

Windows browsers also recognize the raw USB 8BitDo SN30 Pro layout
(VID/PID `2dc8:6001`). Its RB is raw button 7 and its Menu/Start is button 11.
The browser adapter installs the SDL Windows USB mapping for this device;
browser-standard reports retain their normalized mapping. This corrects the
generic browser profile incorrectly interpreting this controller's RB as Pause.

[Open the controller diagram](../web/gamepad-controls.svg). The browser launcher
includes it in the expandable controls guide, with a link to the full-size SVG.
The top view separates the rear triggers from the front shoulder bumpers,
including 8BitDo L/R and L2/R2 names. The front view identifies Select/View
and Start/Menu with short, visible leaders to the two centre buttons.

| Control | Action |
| --- | --- |
| Left stick | Analog roll/pitch; push forward to lower the nose |
| LT / RT | Analog rudder left/right; equal trigger pressure cancels |
| LB / RB | Throttle down/up one normal-thrust level |
| A / X / Y / B | Fire / next target / next weapon / flare |
| D-pad up / down / left / right | Radar range / brake / chaff / ECM |
| L3 / R3 | Gear / arrestor hook |
| Right stick | Keypad cockpit look left/right/forward/rear |
| View tap / Menu | Map / pause |

Hold View and press A for external view, X for HUD, Y for maximum normal
thrust, RB for afterburner, LB for idle, D-pad up/down for zoom in/out, B for
the original rescue-pod command, or R3 for eject. Original mission/state gates
decide whether each command is legal. Using a combination suppresses the map
tap. Press View before the other button: a button already held cannot become
an eject or another modified command. Releasing View also cannot turn a held
combination into an unmodified fire or countermeasure command.

Fire is held like Space. Other discrete commands act once per press. Throttle
and zoom repeat after 350 ms, then at 100 ms intervals using elapsed host time.
A long stall produces at most one repeat per poll, skipping missed deadlines
instead of queueing a burst. Right-stick camera activation is 0.65; both axes
must return below 0.35 before another direction is accepted.

Unmapped flight sticks default to roll axis 0, pitch axis 1 and rudder axis 2.
The first hat controls cockpit look; buttons 0..13 follow the configurable
profile in [gamepad.cfg.example](../gamepad.cfg.example). Optional axes/buttons
absent from the device are inactive. A throttle slider is opt-in because USB
devices assign sliders differently. Set `stick_throttle_axis` to its axis;
its endpoints request idle and maximum normal thrust, retaining the afterburner
shortcut separately. Set `stick_hat_camera=false` to use the hat for the
gamepad D-pad combat actions instead. SDL-mapped gamepads use SDL's mappings;
the `stick_*` settings apply only to unmapped joysticks.
The configured stick deadzone also removes twist-axis drift before rudder
ownership can override a keyboard input.

Copy the example to `gamepad.cfg` inside the selected save directory (normally
`saves-native`), or pass `--gamepad-config PATH`. `--no-gamepad` disables the
backend; recorded-input diagnostics disable it automatically. `--input-debug`
shows controller identity, physical axes, deadzone output, shaped demand, Q15
input and the original signed response bytes in an overlay. Invalid config
keys, ranges and non-finite values fail with the filename and line number.
The debug overlay also works in WASM; browser launch arguments can enable it.

The default radial deadzone is 0.15, with pitch/roll exponents 1.6/1.4 and
rudder exponent 1.0. Pitch inversion is configurable. No additional smoothing
or rumble is applied. Device identity and raw button layout stay in the SDL
backend; the action layer and flight demand contain no SDL/Xbox dependencies.

## Original control boundary

`flight/flight_recorder.c:update_flight_input` reconstructs C1B27E. The original
record byte +$65 contains direction bits. Once per original source quantum,
they advance signed response bytes +$28 (pitch), +$29 (rudder), +$2A (roll).
The respective increments are 1/1/3 and limits are 20/20/60. Neutral clears
immediately and changing sign starts at the first opposite increment.
`control_records.c:update_matrix_side_record` consumes those bytes through the
original response tables and aircraft gates, then the existing matrix and
flight dynamics integrate the result.

`input/analog_flight.c` supplies intermediate response targets at this boundary.
It preserves the source slew, neutral/sign rules, source cadence and limits.
Full deflection follows exactly the original digital ramp. Normalized demand
is Q15 at the adapter boundary; converting to the original signed byte retains
41 pitch/rudder and 121 roll levels, not three digital directions. Analog input
never synthesizes cursor directions or writes attitude, velocity or aerodynamic
constants. Pitch/roll take precedence together only outside the deadzone;
otherwise the original keyboard/joystick path runs. Rudder ownership is
independent. Disk demo playback and other records keep their original input.

`input/actions.c` translates buttons into the original key-command consumers.
It merges keyboard and controller holds so releasing one source cannot release
the other's fire button. Queued controller commands carry an explicit Shift
value: rescue/eject cannot borrow or consume a keyboard user's latched Shift.
For throttle, the adapter requests the existing `FUNCTION_KEY_LEVEL` consumer
at C1B35A instead of directly setting thrust. Normal steps are 12, maximum is
120, idle uses $FF, and afterburner requests 121 through the two original
maximum/burner phases. Requesting normal maximum while burning first releases
the burner through the source decrement path. Focus loss releases input;
device removal zeros analog demand, held buttons and pending shortcut state.

## Focused qualification

`fa18_native_gamepad` checks the complete default action/modifier tables,
single edges, 350/100 ms repeats, camera hysteresis, radial deadzone, inversion,
intermediate demand and trigger cancellation. In an actual asset-loaded Free
Flight state, all six full-deflection ramp directions match C1B27E's original
digital response at every tick. C13D84's original throttle owner reaches
afterburner from one shortcut, returns to maximum normal thrust and reaches
idle. Config parsing, fire ownership and Shift-tagged commands are covered.

`fa18_native_sdl_gamepad` uses SDL virtual devices to exercise the real SDL
backend: startup, analog axes, hats, fire, a stable primary among two devices,
hot-plug, disconnect neutralization, keyboard coexistence, focus loss and
reconnection. Source ramps and ordinary polling incur no project heap
allocation. Hot-plugging uses SDL's existing fixed arena.

`check_web_gamepad_buttons.py` enters actual Free Flight in Chromium for raw
SN30 Pro and browser-standard reports. Each layout separately checks that RB
increases source thrust without pausing, and Menu sets the original pause
byte without increasing thrust. Native SDL virtual-device checks also cover
RB versus Menu. Synthetic tests isolate physical controller connection events
so attached hardware cannot silently replace a test device. `--input-debug`
additionally logs the selected SDL GUID and mapping to the developer console.
On 2026-10-21 all four browser button cases, the existing browser hot-plug/axis
check and both focused native controller checks passed. The raw RB case
reproduced the reported pause before the mapping fix. Reports are retained
under `build/web-gamepad-buttons-*` and `build/rb-*`.

On 2026-10-20 the Release build passed these checks, fixed stepping and focused
Free Flight location/camera regressions. The previous executable and the new
`--no-gamepad` executable produced identical full RAM, original pixels, PCM
and counters over 1500 PAL ticks. The WASM build passed the existing browser
regression and `check_web_gamepad.py` with a synthetic browser Gamepad API
device. It exercised analog polling, button commands, hot-plug/reconnect and
the debug overlay, with zero page errors, arena failures or project heap
violations. Browser screenshots/reports are retained under ignored
`build/web-gamepad-check`; native reports are under `build/gamepad-*`.

Physical-controller feel, a hands-on carrier approach and combat usability
still require hardware testing. The synthetic checks establish input routing
and source authority; they do not claim a new original-emulator campaign or
audio-parity qualification. No full test suite was run.

The separate older `fa18_native_gun_timing` fixture was attempted but produced
zero gun rounds (4070 source-owner cases, zero source-replay errors). Its timed
menu/firing route did not qualify weapon timing in this run. That failure is
retained under `build/gun-timing-sr_cqasf`; it is not counted as a passed check.
