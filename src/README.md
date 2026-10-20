# Source ownership

This layout groups the recovered routines by their responsibilities. It is an
inferred organization, not a recovered original source tree. Composition and
reconstructed routines live together; there is no separate `native` directory.

| Directory | Responsibility |
| --- | --- |
| `game/` | Main loop, startup, clock, state storage, stages and notifications |
| `flight/` | Flight dynamics, aircraft records, steering, targeting and weapons |
| `world/` | Terrain packets, scenery placements, scene setup and drawing order |
| `render/` | Models, projection, camera views, clipping, rasterization and display |
| `cockpit/` | Cockpit assets/scripts, HUD, instruments, labels, text and stores |
| `menu/` | Title/menu flow, enlistment, pilot files and postflight results |
| `input/` | Key/event consumers, command selection, dispatch and control actions |
| `audio/` | Sound sequences/resources, PCM mixing and original audio filtering |
| `math/` | Fixed-point arithmetic, matrices and matrix routes |
| `assets/` | Disk/media identity, OFS, hunks, ILBM, hashing and placement contracts |
| `platform/` | SDL/host input, presentation pacing, file overlay, memory and PCM output |
| `diagnostics/` | Replay, frame capture, flight/audio traces and frame comparison |

`main.c` owns the executable entry. It opens `game/frontend.c`, polls host input,
ticks the game and presents the result. That frontend enters `menu/menu.c` or
`flight/flight.c`; flight connects `flight/records.c`, `world/scene.c`,
`render/model.c` and `cockpit/hud.c`. Audio enters `audio/mixer.c` through the
frontend and the existing `audio/sound.c` sequence routines.

`platform/sdl_gamepad.c` samples mapped gamepads and USB flight sticks.
`input/gamepad.c` shapes axes and resolves action edges, repeats and View
combinations; `input/actions.c` merges keyboard and controller button ownership.
`input/analog_flight.c` supplies Q15 demand at C1B27E's response ramp while
retaining the original response tables and aircraft dynamics. See
[controller policy](../docs/controllers.md).

`platform/window.c` handles F12/F11 desktop-fullscreen shortcuts before game
input, using SDL3 borderless desktop fullscreen (no exclusive mode) and preserving display resolution.
It reserves SDL resize-event entries and reusable render commands at startup.
`platform/host_input.c` also excludes these keys from direct game keyboard
delivery. Window transitions reuse the existing texture and canvas capacity;
the main loop's monitor-aspect and refresh selection continue normally.

Window play schedules the original PAL owners through `platform/fixed_step.h`
and draws independent interpolated images through `render/presentation.c`.
Its four complete state buffers are allocated at startup. The original
scene/control/HUD body also writes game state, so extra presentation calls
operate entirely on the renderer work copy. See [timing policy](../docs/timing.md).
Original action/region initializers notify presentation when a record starts a
new lifetime. Capture seeds that slot's complete history; its model becomes
visible when the delayed image reaches the creation endpoint. Recreating the
viewed record resets camera history too. Birth masks live in upfront storage,
and only the isolated image uses the model visibility filter. It covers direct
C1ED4C template draws as well as the three C22xxx record-model dispatchers;
the recorded launch reaches the direct path before its presentation time.
During C10CFE's flight-message pause, extended drawing retains the last complete
scene at its exact pose. C32CEE/C330FE glyph footprints are cached separately
for both original pages; visible text colours come from the live bitmap, without
advancing the message sequence. Redrawing a page or selecting a new screen clears
its text history. The original-aspect held bitmap remains available.
`render/extended.c` composes one canonical world scene and the original cockpit/HUD
from that same isolated pose, exposing horizontal and vertical scenery.
`render/terrain.c` draws the original map packets and canonical horizon across
one continuous host image plane. `render/canvas.c` shares its projection and
bounded raster with original model/grid polygons, lines, points and circles.
The isolated source map owner still runs for its state and carried results;
subsequent scenery writes directly to the final canvas without world tiles.
Isolated draws republish the original grid/template keys for their interpolated
pose, rebuild source scenery packs and sort all lists for the same camera;
simulation-endpoint placement caches cannot qualify an earlier image pose.
Scratch, terrain, output and overlay storage are reserved before gameplay.
`render/widescreen.c` retains the previous horizontal-only compositor and
matrix shear helpers. Pixel aspect comes from the loaded cockpit BMHD header.
Their fixed output/conversion buffer and the
maximum SDL texture are reserved at startup; monitor/window aspect changes
reuse them. See [widescreen policy](../docs/widescreen.md).

`cockpit/panel_extension.c` reveals scenery outside the original cockpit's
rounded corners. `cockpit_assets.c` derives that outline from the loaded
`pix/inst5` during startup. `render/extended.c` applies the exterior mask to the
HUD operations and retains the original bitmap without drawing added side
material. The source panel, instrument windows and original-resolution output
retain their owners; `cockpit/hud.c` shares its existing visibility gate with
the extended compositor.
`hud_bars.c` shares the original panel bitmap copy between original and extended
HUD entry points. Extended HUD omits the vacated-side fill at that source owner;
the original path retains it, including its redraw countdown and slide bounds.

Use quoted includes rooted at `src/`, for example:

```c
#include "input/pending_input.h"
#include "input/input_events.h"
#include "input/player_input.h"
#include "game/globals.h"
```

The build explicitly lists its connected sources in `CMakeLists.txt`; do not
glob every C file into the runtime. Some reconstructed helpers, including the
historical hardware/interrupt helpers, remain unlinked source evidence. Moving
them does not establish new runtime integration or original-game parity.

`assets/hunk.c` implements game loading; `assets/hunk_format.h` describes the
disk format. `audio/sound.c` implements game voice sequencing; `audio/mixer.c`
owns PCM processing. Their separate names avoid ambiguous same-name headers.
Original routine addresses and symbol names remain in the code.

Build from the repository root with `python scripts/build_native.py` or CMake.
The playable output remains `build/native/fa18_native.exe` on Windows. Existing
diagnostic options, preallocation guards and capture cleanup hooks are retained.
The binary build subdirectory still uses the executable's `native` name; it is
not a second source tree.

Complete original/native sound acceptance remains open. Named-state cleanup is
a separate step, and the
user waived uninterrupted campaign qualification in favor of sufficient
individual mission testing. Preserve original Escape/menu selection behavior.

The output-preservation test uses
[`native-output-baseline.json`](../tools/native/fixtures/native-output-baseline.json).
Its complete hashes and counters were extracted unchanged from the previously
accepted recording; the fixture records the source commit and file identity.
Original pilot/input fixtures retain their existing provenance.
