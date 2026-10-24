# Gamepads and USB flight sticks

## Browser flight sticks and HOTAS

Click the **joystick button at the top right**, beside Discord, then use
**Controller setup**. It is available before starting and during play, including
fullscreen. **Control diagrams** contains the gamepad drawing and stick/HOTAS
SVG and PNG links. The device-family choices
cover Logitech Extreme 3D Pro, X52/Pro and X56; Thrustmaster T.16000M/TWCS and
T.Flight HOTAS X/4/One/Neo; VKB Gladiator NXT/EVO with optional STECS; Winwing /
WinCtrl Ursa Minor and Orion; and Turtle Beach VelocityOne Flightstick/Flightdeck.
Other browser-visible USB sticks/throttles can use the same setup. These are
device-family setup slots, not claims that every firmware variant shares a
factory axis order or has been physically tested.

Keep this tab focused and press a physical controller button or move a stick
fully, then release it. **Detect controllers** and the live device list are
available in Controller setup, including Gamepad / keyboard mode. The page
listens for connection, disconnection and focus events as well as polling.
The [Gamepad specification](https://w3c.github.io/gamepad/#dfn-gamepad-user-gesture)
requires a physical controller gesture before a browser exposes a device;
clicking a web button cannot grant that access by itself.

There is no universal browser flight-stick mapping. SDL likewise makes no
promise about which physical control a joystick axis represents. The setup
learns the controls exposed by the user's driver instead of guessing model
axis numbers. Use the hardware's PC/USB mode and manufacturer calibration.
Then:

1. Choose the stick and throttle devices. The throttle can be part of the stick
   or a separate USB device, including a different manufacturer.
2. Centre the stick, choose **Learn** for roll/pitch/rudder, and follow the
   displayed sweep direction. The active Learn button turns amber and reads
   **Listening…**. Finish after moving through both endpoints, or choose
   **Cancel learning** to keep existing assignments.
   Rudder is optional and can come from a twist grip or a pedal device selected
   in **Stick device** while learning that axis. Each binding keeps its own
   device identity, so this does not replace previously learned roll/pitch.
3. For throttle, start at idle, choose **Learn**, sweep to full and back, then
   finish. Its learned endpoints and direction map to idle through maximum
   normal thrust. Afterburner remains a separate command.
4. Choose **Use numbered button preset**, or learn individual actions from the
   selected button device. Learn the four cardinal hat directions for cockpit
   look. Drivers can expose hats as buttons or an encoded axis; both work.
5. Open **Direct actions — no modifier** to assign spare buttons or hat
   directions for external view, HUD, max normal thrust, afterburner, idle,
   zoom in/out, rescue pod and eject. Choose either the stick or throttle in
   **Device for learning buttons / hat**, then learn each desired action.
   Each works with one press; button 7 is not required. These optional bindings
   start unassigned and are saved alongside existing controls without resetting
   older setups. Zoom repeats while held; other direct actions trigger once
   per press. Analog throttle continues to work, and moving the lever selects
   its new position through the original thrust ramp.
6. Choose **Apply** (or **Apply and resume** during play) to activate the setup.
   Incomplete axes stay in the editor with a message explaining what to learn.
   **Cancel**, the close button and Escape restore the settings from when the
   editor opened, including the previously saved assignments.

Opening the editor suspends simulation and audio together. Closing it resumes
the game with no catch-up ticks; an existing in-game pause remains in effect.
Keyboard/mouse events in the editor do not reach the game. Buttons or look hats
held on resume must be released before they can activate a command. Analog
flight axes and throttle resume at their current positions. Apply can switch
between standard gamepad and learned flight controls without restarting.

Button learning also accepts a control that was held when Learn was clicked,
after release and a new press. Earlier code retained the initial held state
indefinitely and could never learn that button. Pending button learning now
reports a button-specific instruction rather than asking for an axis sweep.
Controller access errors stay visible and no longer stop the setup polling loop.

The 2026-10-24 browser report's held-button case reproduces on the preceding
deployed UI and passes after this correction. `check_web_browser_compat.py`
checks that case, amber/cancel/assignment state, device exposure, disconnect,
permission-error recovery and automatic widescreen in actual Brave and Edge.
Its controllers are synthetic; physical VelocityOne/CH HOTAS hardware was not
newly qualified. The existing flight-stick setup check passes in Brave, and
the live controller overlay check passes in Edge.

The reported Brave crackles and Edge freeze remain unreproduced. Baseline
headless AudioWorklet checks in both installed browsers reproduce the exact
device-thread PCM with zero missed/late frames during their startup, flight,
20 ms render-load, menu and post-stall recovery windows. Peak measured PCM
lead is 72.0 ms in Brave and 70.7 ms in Edge. The deliberate 1.8-second stall
itself exceeds the finite audio cushion and is excluded from those continuity
windows. These checks do not establish RTX 3070 or reporter-machine behavior;
browser versions and precise freeze steps were not supplied. After Opera was
installed, its controller-learning and discovery checks also passed using
synthetic devices. Physical sticks and Vivaldi remain unqualified here. See
[the Opera check](pixel-scaling.md#opera-verification-2026-10-24) for display
coverage and the separate automation audio limitation.

The [stick diagram](../web/flightstick-controls.svg) and
[HOTAS diagram](../web/hotas-controls.svg) illustrate the physical control roles
and the numbered preset. They are generic layout drawings, not exact drawings
of every product. Custom assignments are listed beside each action in setup.
Bitmap exports are available as 3200x2900 PNGs:
[stick + throttle](../web/flightstick-controls.png) and [HOTAS](../web/hotas-controls.png).
Button 1 is fire, 2 flare, 3 target, 4 weapon, 5/6 throttle down/up, 7 map/modifier,
8 pause/resume, 9 gear, 10 hook, 11 radar, 12 brake, 13 chaff and 14 ECM.
Only buttons present on the selected device are assigned by the preset.
VelocityOne uses individual button learning instead: its lever end-stops also
report as buttons, so the generic preset is disabled for that family.
The modifier combinations match the gamepad profile below. Button learning
reassigns a duplicate binding rather than firing two unrelated actions.
Direct actions also work while the modifier is held and do not produce an
incidental map tap. The numbered preset assigns the original 14 functions;
spare direct bindings remain available unless their physical control is reassigned.

Direct bindings are transported separately from ordinary pad buttons, through
`NativeDirectButton` and `PhysicalGamepadState.direct_buttons`; they never
synthesize a modifier chord. The shared `native_gamepad_update` merges action
edges and repeat deadlines, and `native_gamepad_apply` uses the existing
`native_actions_controller` / C1B35A throttle owners. Simultaneous direct and
modifier bindings for the same action produce one command. Reassigning a
control also resolves its current device identity after browser indices change.

Focused qualification (2026-10-21): native gamepad/SDL tests pass all nine
direct action edges, held-toggle suppression, zoom repeats, overlapping chords,
modifier/map safety and disconnect cleanup. Actual source throttle consumers
pass idle, afterburner, normal maximum and resumed lever ownership. Chromium
checks learning from either USB device, extra encoded hats, numbered-preset
overlap, profile switching and reloads of older setups without direct bindings.
Ordinary WASM Free Flight reaches thrust 0 for direct idle and 120 for both
direct afterburner and normal maximum; the original burner flag is respectively
on and off, pause stays clear, and heap violations/SDL failures remain zero.
One-shot test presses occur after the opening flight sequence and initial lever
ownership. Existing browser gamepad regression checks also pass. These are
synthetic-device tests; physical hardware has not been newly qualified.
Reports are retained under ignored `build/hotas-direct-*-final`,
`build/direct-hotas-setup-final` and `build/direct-hotas-gamepad-regression`.

Assignments are saved per device family in this browser. Device identity and
an index hint survive ordinary disconnect/reconnect and changed browser indices.
If multiple identical devices make a binding ambiguous, it stays neutral until
the intended device is learned explicitly. Disconnecting the main stick clears
all flight input; disconnecting only the throttle removes throttle ownership
while the stick and keyboard continue to work. Focus loss also releases input.
The active setup stays unchanged until Apply. Assignments persist in
`localStorage` under `fa18-interceptor:flight-controls:v1`, for this browser and
site origin; Cancel restores the previous stored value. The editor closes
completely when play resumes.

The browser transport in `platform/browser_flightstick.c` supplies the same
`PhysicalGamepadState` contract as SDL. The shared input layer still owns
deadzone/curves, Q15 demand, hold/edge/modifier safety and the original
C1B27E/C1B35A/C13D84 consumers. The lever suppresses one source-count of noise
on the original 0..120 scale, with exact endpoints. Moving it during pause is
applied on resume. Selecting normal maximum while afterburning first takes
the original throttle-down path to release the burner. No thrust, aerodynamic,
flight-response or simulation constants are changed.

Qualification: `check_web_flightstick.py` learns deliberately unusual axes and
buttons above 14 from synthetic stick and separate throttle devices. It covers
axis endpoints/direction, POV encoding, cross-device modifier chords, device
removal, reordered reconnection, ambiguous identical devices, saved family
slots, mobile layout, and incomplete-setup validation. Its full/idle/resume
cases enter actual WASM Free Flight and check source thrust/pause RAM plus
allocation reports. Native controller tests cover the source slider ramps,
pause/resume, jitter, afterburner/normal maximum and idle. This does not claim
hands-on qualification of the listed physical devices.
On 2026-10-21 the focused native tests, browser setup checks, all three WASM
Free Flight cases and the existing gamepad/RB regressions passed. Source thrust
ended at 120 (full), 0 (idle) and 60 (changed while paused, then resumed), with
zero project heap violations and SDL allocation failures in the flight cases.

`check_web_controller_overlay.py` checks mobile/fullscreen layout, frozen audio
and rendering, keyboard isolation, Cancel rollback, invalid Apply, live adapter
switching, hidden-tab overlap and rapid reopening. The `overlay`,
`overlay-held` and `overlay-paused` Free Flight cases reassign a direct idle
button during play and verify the original source thrust/pause state: a fresh
press works, a held button waits for release, and a previous pause is preserved.

Sources for layout/setup decisions:

- [SDL joystick-axis contract](https://wiki.libsdl.org/SDL3/SDL_GetJoystickAxis).
- [Thrustmaster T.Flight HOTAS X manual](https://ts.thrustmaster.com/faqs/eng/thr_eng_00124.pdf)
  and [T.16000M/TWCS](https://www.thrustmaster.com/en-gb/products/t-16000m-fcs-hotas/).
- [Logitech Extreme 3D Pro](https://www.logitechg.com/en-us/shop/p/extreme-3d-pro-joystick)
  and [X56](https://www.logitechg.com/en-gb/shop/p/x56-space-flight-vr-simulator-controller.945-000059).
- [VKB Gladiator initialization/calibration](https://www.youtube.com/watch?v=HRC5uPpFPzk),
  [Winwing device families](https://pay.winwingsim.com/view/), and
  [VelocityOne PC mode](https://support.turtlebeach.com/s/article/VelocityOne-Flightstick-PC-Setup?co=en_EU&language=en_US).
  The [VelocityOne controls guide](https://cdn.turtlebeach.com/device/qig/velocityone--flightstick/velocityone--flightstick_367-0148-v1.pdf)
  documents the lever detent buttons.

## SDL gamepads and desktop stick configuration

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

[Open the controller diagram](../web/gamepad-controls.svg). The browser's
top-right joystick button opens the overlay; **Control diagrams** includes the
drawing and a link to its full-size SVG.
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
