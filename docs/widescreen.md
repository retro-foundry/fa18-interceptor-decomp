# Native widescreen and vertical presentation

Window play defaults to `--aspect screen`: query the desktop mode of the
display returned by `SDL_GetWindowDisplayIndex`. The initial window fits that
display, and its presentation ratio follows the monitor when the window moves.
This uses the screen's aspect independently of the window dimensions. SDL
letterboxes when the window has a different shape.
Presentation also defaults to that monitor's current refresh rate; see the
[timing policy](timing.md). Aspect and refresh both follow the window's monitor
without command-line configuration.

`--aspect auto` follows the renderer output dimensions instead. An explicit
`--aspect W:H` pins the selected ratio. Supported typical ratios include 16:10,
16:9, 21:9, 43:18 (3440:1440), 64:27 (2560:1080), 32:10 and 32:9. Other ratios
between the original 5:4 PAL surface and 4:1 are accepted. `--aspect original`
retains the original 320x256 output. Headless diagnostics default to original;
screen/auto require an actual window.

Extended flight views use all 256 rows for scenery and the bottom-anchored
cockpit. The original ADF-loaded `pix/inst5` and `pix/frnt5` BMHD headers both
specify pixel width:height **10:11**. SDL applies that aspect when displaying
the composed texture. This changes pixel shape, without stretching the original
image to stand in for newly visible scenery.

Width is the nearest even integer to `256 * W/H * 11/10`. For example,
16:9 uses 500x256, 32:9 uses 1002x256 and 4:1 uses 1126x256 source pixels.
SDL's logical size is `width * 10` by `256 * 11`; the physical ratio agrees
with the selected screen within source-pixel rounding. Width has a 320-pixel
minimum. Screens/windows wider than 4:1 use the reserved 4:1 maximum.
`--aspect original` retains the previous square-pixel 320x256 diagnostic surface.

## Original owners and added view

The source's viewport is 320x180 within a 320x200 bitmap, presented on a
320x256 PAL surface. The cockpit scene limit can be 144 rows. Its projection
mirrors screen X as `159 - 160*x/z`. Original projection, clipping, row strides,
bitplanes, draw streams and data addresses remain in the native renderer.

The centre state comes from the original isolated presentation body,
`native_flight_draw_presentation`: view/context setup, world drawing, message/control
publication, HUD and markers. The full-height compositor translates the original
image plane down 56 pixels. This reveals world above and anchors the original
200-row cockpit/HUD layout at row 255. External views also expose world below
the old 180-row scene. Menus retain their original 320x200 content centred
vertically. Cockpit panels
and HUD retain the source's horizontal view translation and vertical slide;
their visible parts continue into the added columns. Space outside the panel
artwork shows world; the original owners still control opaque panel backgrounds.

Scenery/model tiles use the same interpolated aircraft/camera snapshot,
eye position, depth and projection scale. For a tile centred `offset_x` pixels
to the right and `offset_y` pixels down, transform
`x' = x + offset_x*z/160`, `y' = y + offset_y*z/90`. Apply these shears
to the first two rows of the view, alternate horizon and attached-camera matrices,
after original view/context setup. Offsets are multiples of 320, so the matrix
coefficient adjustment is integral. Vertical offsets are -90, 0 and +90.
The overlapping tiles avoid the original reserved row zero at band boundaries.
Each original 320-pixel raster/clipping
submission then covers its own part of the same image plane. The lower band
also supplies the centre tile's last row, which source polygon edges omit.
The resulting
side columns and additional rows contain extra scenery at the original pixel scale.

Terrain and horizon now draw once across the complete host image plane in
`render/terrain.c`. Independently clipping and rasterizing them in each tile
produced different rounded intersections at the old viewport edges, including
an intermittent strip at the lower vertical join. The shared terrain pass
uses the unsheared interpolated view matrix and original map packet walker,
tables, order, depth/detail gates and word-space transforms. It clips at the
first positive depth, projects with the source's 160/90 focal scales into
wide integer screen coordinates, then rasterizes within the final viewport.
There is no terrain clipping boundary at the former 320-column or 90-row joins.
The continuous horizon uses the canonical matrix's inverse world-up row,
original sky/ground palette indices and condition flag.

Each scenery tile still runs its original background and map owners to retain
their state changes, clipping results and carried model word. Immediately
before the matrix-mark/model owners it seeds its original page planes from
the shared terrain image. Models, grid scenery and cockpit/HUD then draw over
that image through their existing owners. The tile background selector remains
available for the horizontal-only compositor; the live and original-resolution
selectors retain C0D752/C0DA38. The enhanced terrain raster is host presentation,
not a claim of pixel-exact original Amiga rasterization.

The source's signed division truncates towards zero; changing the horizontal
sign boundary between tiles can produce a one-pixel quantization difference.
Original 16-bit geometry, range/LOD decisions and map packet selection remain
in use. Models/grid scenery still use tile clipping and source quantization;
the shared-terrain change does not remove every possible model edge artifact.
This enhancement does not create higher-resolution geometry or claim
exhaustive artifact-free coverage of every possible attitude/position.

World tiles call only the scene body, omitting instruments and frame markers.
On isolated work storage their scene limit is 179, independent of the cockpit
slide; the original bitmap height, plane size, row stride and live scene limit
remain unchanged. The separately drawn panel masks scenery where appropriate.
Menus and renderer owner exits use the original bitmap in the composed layout.
Camera cuts refresh interpolation through the existing presentation policy.

## Shifted cockpit and HUD

The original view table C1BAD4 moves the cockpit in 16-pixel words. Ordinary
side views translate it by 112 or 224 pixels. C30764/C309B6 panel drawing,
instrument blits and HUD marks then clip against the original 320 columns.
Copying that already clipped image into a wider view loses the panel and HUD
parts which should now be visible beside it.

Presentation retains its resolved centre state just before C0F138's HUD body,
including the retained model word. Side tiles cannot overwrite that owner.
Two isolated copies preserve the original clipped central HUD, including
target cues that would lie outside the canonical view before its translation.
They also run the original selection cleanup and grid/aircraft marker owners.
For a visible shifted cockpit, two further isolated copies run the original complete
panel/instrument/HUD redraw at horizontal origin zero. They keep the original
vertical slide and active lamp flash phase. Constant backgrounds 0 and 15
encode the original per-bitplane operation as
`f(D) = (D & (f(0) ^ f(15))) ^ f(0)`.
This preserves opaque black instrument windows, masked artwork, individual
plane clears/sets and XOR marks. The compositor translates those source pixels
by the original view offset, writing only added columns within the actual wide
screen bounds. The central HUD keeps its original projection while the world
extends vertically. External readouts omit the panel background clear so the
newly exposed lower scenery remains visible.
No cockpit artwork is stretched, mirrored or synthesized.

The layers are rebuilt from the current centre each time. Forward views omit
the extra side layer; external views omit panel artwork. Menus and failed
centre renders retain their original bitmap.
All HUD counters, caches, control effects and sound requests stay isolated.

## Allocation and state isolation

Two pose snapshots, the renderer work frontend and a pre-HUD frontend are allocated before the
gameplay guard, as with fixed timing. Every tile resets that work frontend from
the same snapshot, reapplies interpolation, disables observers and restores
live storage/audio bindings and the retained model word afterward. Renderer
state changes, scene/control side effects and audio requests stay in the work
copy. No additional physics, input, PAL callback or PCM tick runs for a tile.

Widescreen reserves a single `NativeWidescreen` buffer up front: 1152x256 output
indices, a separate 1152x256 immutable terrain base, 1152x256 ARGB conversion
pixels, a palette and four 320x200 HUD operation
buffers. The maximum 1152x256 SDL
texture is also created and warmed before the guard. Changing ratio, resizing
or moving displays changes the active rectangle and logical size, reusing that
capacity. The SDL fixed arena and project heap/file guards remain enabled.
`--memory-report` records snapshot and widescreen storage separately.

Full-height views cost up to nine world submissions for ordinary widescreen,
fifteen at the largest supported widths, plus one terrain-only submission.
A scene is skipped only when the
actual HUD bitplane operations make every covered output bit opaque; this
cannot change the image. HUD composition adds two passes, or four for a
visible shifted cockpit, without scene or physics updates.
World pixel conversion reads only the source rectangle consumed by each tile;
geometry still goes through the original raster and clipping owners.
The fixed scheduler retains its original bounded
catch-up and PCM backpressure policy when presentation takes longer.

`--ppm` and frame captures still describe original game state. Use
`--presentation-ppm` for the composed display image. Diagnostic files open only
after gameplay unlocks, following the existing capture policy.

## Qualification

The earlier horizontal-only checks below remain available. Their exact centre
image and old width assertions refer to that compositor; current extended
presentation deliberately changes the visible layout. The new focused checks
and evidence are recorded after the historical qualifications.

The native tests cover:

- Known rays outside the original centre frustum: side views retain focal length,
  depth and Y, within source division's one-pixel horizontal quantization.
- Both 90-degree bank directions with the original C0D720 corner pairs and
  unequal X/Y/depth scales: side tiles correctly select whole sky or ground,
  including offsets of 320 and 640 pixels.
- A consecutive-frame banked demo regression at all eight supported width
  cases: the formerly incorrect right-side ground strip stays sky; the centre
  remains exact and complete live state/clock/retained-model and heap checks pass.
- Shifted cockpit artwork in both keypad directions, forward/external view
  changes and the recorded demo's side cockpit: compare newly visible panel
  pixels directly with the original ADF-loaded image planes at all eight widths.
- Repeated SDL window resizes through every typical ratio under the heap guard,
  using a single startup texture and output buffer.
- Free Flight and every mission setup: rotating typical ratios while comparing
  the complete live frontend, retained model word and clock before/after extra
  drawing; the centre stays byte-exact and side columns contain scene detail.
- Full RAM, original final pixels, PCM and gameplay counters across every
  typical ratio through 7000 PAL ticks with throttle, pause and keypad view
  changes. 16:9/32:9 also run at 144 Hz; all centre presentation images match.
- Hidden SDL windows for every ratio, window-auto and screen-default selection.
  The dummy display verifies default-screen selection independently of the
  old 320:256 aspect. Real movement between physical monitors is not automated.
- Existing output-baseline, mission, menu, audio, input, timing and allocation
  regressions. Build/test cleanup retains the existing artifact budget.

This is a requested native presentation enhancement. Original bytes and prior
observed execution still govern gameplay; extra horizontal pixels have no
original widescreen oracle. The tests establish native gameplay/output
preservation and isolated presentation, without broadening earlier original
emulator, physical distance calibration or complete sound acceptance claims.

On 2026-10-11 the MSVC Release build passed all 38 tests (240.28 seconds).
The GCC Release build under WSL passed the five selected fixed-step,
preallocation, widescreen geometry, widescreen flight and artifact checks.
The 32:9 runway image was also inspected. No direct emulator capture was
needed, and the native artifact pruner ran on both platforms.

The later side-background correction was checked with focused tests only,
following the user's direction. Release passed widescreen geometry, Free Flight
widescreen, menu-started widescreen demo, camera transitions, the new widescreen
artifact regression and cleanup. Debug passed geometry and artifact regressions.
The artifact regression checks five consecutive PAL frames around demo tick
1000 at eight aspect ratios (40 compositions). A 32:9 capture of the reproduced
banked view was inspected before and after; the incorrect ground block became
sky, and both inspected centre crops stayed identical. Complete RAM, original
pixels, PCM and counters matched the previous executable over 3000 original
PAL ticks. The focused demo-start check passed, both Windows builds were updated,
and no new allocation was added. No full suite was run for this correction.
This qualifies the reproduced background fault, not every possible visual
artifact in the added view.

The later cockpit clipping correction used focused checks only. Release passed
preallocation, calibrated demo camera transitions, banked-side artifacts and
both new cockpit regressions, plus artifact cleanup. Debug passed both cockpit
regressions and cleanup. Each configuration checks 216 keypad view/aspect
compositions and 24 recorded-demo compositions; 14,343 newly exposed static
panel pixels match the original asset planes. Forward/external changes also
check for a stale side panel. Complete live state, clock and retained model
remain unchanged, with zero heap violations.

Before/after direct-demo captures at PAL tick 3360, fixed timing and 120 Hz
presentation reproduce the lost left fuel gauge/HUD edge at 16:9 and 32:9.
The old executable fails all 68/112 exposed panel-row pixels respectively;
the corrected image matches the source artwork. Inspected images restore the
missing instrument and frame portions. Complete RAM, original final pixels,
PCM and gameplay counters match the previous executable exactly, and the
centre crops are identical. Both Windows configurations and the Release launch
copy were updated. The extra frontend and 128,000 HUD bytes are reserved at
startup; no full suite was run for this correction.

A real hidden SDL/Direct3D window ran 3400 PAL ticks (68 seconds) at 32:9,
through the recorded side-cockpit transition. Automatic monitor pacing produced
8161 presentations at the desktop's 120 Hz. SDL gameplay pool requests,
failures and project heap violations were all zero. Presentation storage is
5,073,696 bytes and widescreen storage is 1,438,792 bytes on this MSVC build;
the texture and PCM capacities remain unchanged.

The later vertical extension uses focused qualification only. MSVC Release
passed geometry/bounded decoding, calibrated camera transitions, vertical
cockpit, vertical demo, vertical artifact and original output/preallocation
checks, plus cleanup (25.89 seconds). Debug passed geometry and the three
vertical regressions plus cleanup (12.32 seconds). The horizontal-only cockpit
regressions also passed during implementation.

Each configuration checks 216 keypad view/aspect compositions and 24 recorded
demo compositions across eight widths. Their 35,103 static panel pixels match
the original ADF-loaded artwork at the new bottom-anchored position. Original
central HUD colour-10 cues remain visible after panning. Top scenery and lower
external-view scenery are checked, as are complete live state, clock, retained
model word and heap isolation. The extended banked artifact regression checks
five consecutive PAL frames at eight widths (40 compositions).

Fixed-timing direct-demo captures at PAL tick 3360 and 30 Hz presentation
preserve full RAM, original pixels, PCM and gameplay counters from the prior
executable. The 16:9 and 32:9 full-height centre crops match each other exactly;
both images were inspected. Bounded pixel decoding and opaque-tile omission
leave the inspected image byte-identical. An explicit original-mode comparison
against the previous executable over 1400 PAL ticks preserves all outputs,
including presentation pixels. Ignored evidence is in `build/vertical-evidence/`.

Presentation storage remains 5,073,696 bytes. Widescreen storage is now
1,730,632 bytes on MSVC, including four upfront HUD operation buffers and
1152x256 output capacity. The SDL arena and PCM ring capacities are unchanged.
No full suite or original emulator capture was run for this extension.
Amiga bitmap compatibility is preserved in the renderer; a hardware build of
the future Amiga port has not been qualified here.

A final real hidden SDL/Direct3D window ran 3400 PAL ticks over 68 seconds
with default monitor aspect and refresh selection. It produced 8161
presentations at the desktop's 120 Hz. The 116 side-cockpit renders took a
median 5.86 ms and 95th percentile 6.72 ms. SDL gameplay pool requests, failures
and project heap violations were zero. The frame timings and memory report
are retained in the same ignored evidence directory. Wider views still cost
more drawing; this run measures the attached monitor's default 16:9 view.

The subsequent terrain/horizon seam correction uses one continuous terrain
image instead of independently clipped tile terrain. A bounded demo probe
found different raster results in overlapping views of the same terrain;
the reproduced external frame also exposed a green strip at the lower tile
boundary. Both cockpit and external terrain now share canonical projection,
horizon classification and viewport rasterization. The lower scenery band
supplies the source polygon renderer's omitted final row.

Focused Release and Debug checks passed: geometry/bounded decoding, the new
continuous-terrain regression, vertical cockpit, vertical demo and vertical
banked artifacts, with artifact cleanup. The new regression covers 324
demo/aspect compositions across 81 poses (62 cockpit and 19 independent-camera
poses) at 16:9, 21:9, 32:9 and 4:1. Shared terrain and complete composed centre
crops match across widths; all original tile plane seeds decode exactly.
Synthetic checks cover level/banked horizons, polygons spanning every old join,
near-plane crossings and set/clear/complement operations. Live frontend, clock,
audio, retained model result and heap guards remain unchanged.

Before/after captures at demo PAL ticks 951, 1001 and 3360 preserve complete
RAM, original final pixels, PCM and gameplay counters at 16:9 and 32:9. The
external and side-cockpit images were inspected. Explicit original mode retains
every output, including presentation pixels, over 1400 PAL ticks. Ignored
evidence and failing probe results are retained under `build/seam-evidence/`
and `build/seam-probe.*`. The enhanced terrain raster deliberately replaces
terrain pixels in extended presentation, including its central columns.

A real hidden Direct3D window ran 3400 PAL ticks over 68 seconds with automatic
monitor aspect/refresh, producing 8161 presentations at 120 Hz. Its 116
side-cockpit renders took a median 6.41 ms and 95th percentile 8.44 ms.
SDL gameplay pool requests, failures and project heap violations were zero.
Presentation storage remains 5,073,696 bytes; widescreen storage is 2,025,544
bytes, including the extra 294,912-byte terrain image reserved at startup.
Both VS configurations and the Release launch copy were rebuilt. No full suite
or original emulator capture was run for this correction. Model/grid geometry
still has the original tile clipping and quantization limits.
