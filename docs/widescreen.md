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
16:9, 21:9, 43:18 (3440:1440), 64:27 (2560:1080), 32:10, 32:9 and 48:9. Other ratios
at least as wide as the original 5:4 PAL surface are accepted, including ratios
beyond 48:9 such as 6:1 and 64:9. No preset whitelist or upper ratio clamp is used.
`--aspect original`
retains the original 320x256 output. Headless diagnostics default to original;
screen/auto require an actual window.

Extended flight views use all 256 rows for scenery and the bottom-anchored
cockpit. The original ADF-loaded `pix/inst5` and `pix/frnt5` BMHD headers both
specify pixel width:height **10:11**. SDL applies that aspect when displaying
the composed texture. This changes pixel shape, without stretching the original
image to stand in for newly visible scenery.

Width is the nearest even integer to `256 * W/H * 11/10`. For example,
16:9 uses 500x256, 32:9 uses 1002x256, 4:1 uses 1126x256 and 48:9
uses 1502x256 source pixels (5760x1080 triple-1080p displays).
The exact requested physical ratio controls SDL logical presentation and the
browser canvas. Even source-width rounding therefore does not produce thin
fullscreen bars. Width has a 320-pixel minimum. Narrow/portrait displays retain
that minimum image and fit it without cropping. For example, 6:1 uses 1690x256,
64:9 uses 2002x256, and a 6016x1080 display uses 1568x256.
The host reserves 16,384 source columns (about 58:1 with the original pixels);
renderer texture/storage limits can be lower. Unsupported capacity fails with
an explicit error instead of substituting a narrower view or stretching one.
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

The extended compositor submits one canonical world scene from the same
interpolated aircraft/camera snapshot. It applies no off-axis matrix shears
and composes no world tiles. `render/canvas.c` receives the original draw
streams' polygons, segments, points and circles; `render/terrain.c` supplies
the canonical horizon and terrain base. Original word-space transforms,
geometry, range/detail gates, map packets and drawing order remain in use.
Host projection retains the source's 160/90 focal scales and original image
plane, with the 56-row vertical translation. Positive-depth polygon/segment
clipping uses wide integer coordinates; rasterization clips to the final
viewport. Lines retain their raster phase across that viewport. The source's
collapsed-face line/dot/pair policy and circle span table remain in use.
There are no internal clipping boundaries at the old 320-column or 90-row joins.

The scene first executes the source background and map owners in isolated
original bitmaps, preserving their state changes, clipping results and carried
model word. It also draws terrain into the startup-owned host base. Before
the matrix-mark/model owners, it copies that base to the final image and binds
the canvas for the remaining scene. Models and grid scenery draw directly
there. The original model gate tied to the centre frustum no longer culls
positive-depth records before their actual primitives reach the wider viewport.
Grid triangles use their original transformed vertices with shared near clipping.
Source segment returns, including the stride consumed by C20656, endpoint
exchange and polygon carry remain intact. C2CD14/C2CD1E's point-address tail
still uses original visibility and the original page-plane address.

Placement visibility caches are also specific to the original camera/frustum.
C1CB14/C1CB26 and C1CCBC store a rejected draw at placement offset +20 and
defer its next attempt with the signed countdown at +18. Extended images
reevaluate those rejected primary/alternate placements and followup placements
each time, through an explicit `PlacementVisibility` policy. The original live
renderer and horizontal diagnostic compositor retain cached behavior. Distance
refresh, range/LOD, descriptor selection and ordering remain source-controlled;
the extended policy changes only the skip after a cached negative draw result.
All writes remain in the existing isolated work frontend. This adds no storage
or allocation and does not advance the live countdown or game clock.

Interpolation must also republish C1C63E's grid origin and quarter-cell template
selectors from the rendered record/observer. A snapshot's keys qualify its
simulation endpoint; using them with a pose across a cell boundary translates
scenery by an entire cell. Presentation now reuses the original key-publication
suffix without running motion or camera tracking, requests all three source
template packs ($0B), and sorts every placement list for that image. Rebuilding
the packs also prevents endpoint distance/visibility caches and refresh phases
from selecting different scenery for the same pose. This applies to isolated
centre/HUD, terrain and canvas draws, with original projection/raster owners
retained for original-resolution images. Live updates remain unchanged.

The extended canvas also includes the retained prefix of each placement pack.
C1D10C advances C459AC/C459AE/C459B0 in 24-byte increments according to
C1E11E's height-dependent thresholds. A wider frustum can see entries in that
skipped prefix. After rebuilding, the canvas alone resets those offsets before
source sorting and placement-cache ordering. It does not change group addresses,
entry order, the 70-entry storage limit, model streams or range/detail selection.
Original live, isolated centre/HUD and terrain-only paths retain source offsets.
All writes use the already allocated isolated frontend.

`fa18_native_presentation_temporal` covers the recorded return flight at PAL
ticks 7225/7232. Before this correction, reusing the previous endpoint from the
next snapshot changed 33,400 world pixels at 16:9, substituting nearby city
geometry for the bridge. The same endpoint now produces identical world images
at widths 500, 658, 1002 and 1126. Another 576 actual 120 Hz image/aspect cases
check that grid keys follow the interpolated records and that live state,
clock, audio and retained model output remain unchanged. All storage is upfront.

The continuous horizon uses the canonical matrix's inverse world-up row,
original sky/ground palette indices and condition flag. The previous
horizontal-only compositor and its matrix shear helpers remain available for
historical checks. Live and original-resolution drawing retain the original
projection, clipping, bitmaps, row strides and raster owners. The host raster
deliberately changes extended presentation pixels, including central columns;
it does not claim pixel-exact original Amiga rasterization or higher-resolution
geometry. Source quantization, LOD and outer-edge visibility policies remain.

The shared world pass omits instruments and frame markers. Its isolated
original scene limit is 179, independent of the cockpit slide; the live scene
limit remains unchanged. The separately drawn panel masks scenery where appropriate.
Menus and renderer owner exits use the original bitmap in the composed layout.
Camera cuts refresh interpolation through the existing presentation policy.

## Shifted cockpit and HUD

The original view table C1BAD4 moves the cockpit in 16-pixel words. Ordinary
side views translate it by 112 or 224 pixels. C30764/C309B6 panel drawing,
instrument blits and HUD marks then clip against the original 320 columns.
Copying that already clipped image into a wider view loses the panel and HUD
parts which should now be visible beside it.

Presentation retains its resolved centre state just before C0F138's HUD body,
including the retained model word. The shared world pass cannot overwrite that owner.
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
Their original 3x5 cell clears belong to the source's dark readout strip.
Extended composition records the actual glyph and cell footprints while
drawing its isolated HUD, then paints only the source glyph ink onto scenery.
Blank padding and empty portions of digit cells retain the complete world
pixel, including atmosphere indices. This prevents gray blocks around text
over blue water and sky. The original bitmap and its drawing operations retain
their existing behavior.
No cockpit artwork is stretched, mirrored or synthesized.

The layers are rebuilt from the current centre each time. Forward views omit
the extra side layer; external views omit panel artwork. Menus and failed
centre renders retain their original bitmap.
All HUD counters, caches, control effects and sound requests stay isolated.

## Allocation and state isolation

Two pose snapshots, the renderer work frontend and a pre-HUD frontend are allocated before the
gameplay guard, as with fixed timing. Every extra pass resets that work frontend from
the same snapshot, reapplies interpolation, disables observers and restores
live storage/audio bindings and the retained model word afterward. Renderer
state changes, scene/control side effects and audio requests stay in the work
copy. No additional physics, input, PAL callback or PCM tick runs for an extra image.

Widescreen reserves a single `NativeWidescreen` buffer up front: 16384x256 output
indices, a separate 16384x256 immutable terrain base, 16384x256 ARGB conversion
pixels, a palette, four 320x200 HUD operation buffers and bounded polygon
scratch derived from the original `POLY_VERTICES` workspace. Near clipping
reserves up to two vertices per original edge. No per-primitive or per-frame
heap allocation occurs. The SDL texture and resampler are also created and
warmed before the guard. Explicit/browser ratios reserve at least their selected
width or 1536 columns; native monitor mode reserves all connected desktop widths.
Native `--aspect auto` reserves 16384 columns on GPU renderers or 8192 for the
software renderer's fixed arena. Changing ratio, resizing or moving between the
reserved displays reuses that capacity. A display-mode change beyond reserved
texture width reports an error requesting a restart on that display.
The SDL fixed arena and project heap/file guards remain enabled.
`--memory-report` records snapshot and widescreen storage separately.

Full-height views use one shared world submission at every supported width,
in addition to the original isolated centre body that establishes HUD state.
HUD composition adds two passes, or four for a visible shifted cockpit,
without scene or physics updates. World indices are written directly into
the reserved output; no model tile decoding or overlap composition occurs.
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

### Canonical model and grid scene

The subsequent correction removes model tiles from extended presentation as
well. The user still observed flickering models and seams after terrain was
unified. Repeated off-axis world submissions rounded and clipped model/grid
geometry independently. The active compositor now uses one unsheared world
pass, with shared host primitive projection/rasterization, followed by the
original isolated HUD operations. Legacy horizontal tile helpers remain for
historical checks; no active extended model tile is submitted.

The recovered model streams, world tables, range/LOD gates, ordering, circle
span tables, collapsed-face policy and palette operations remain the authority.
Source polygon clipping still supplies its original scratch/carry. Segment
endpoint exchange and C20656's returned stride remain exact. C2ECA8's point
return remains an original plane-word address; C2CD14/C2CD1E's control tail
uses original visibility even when a host point is visible in added columns.
These contracts are separate from the host primitive's extended coverage.

Focused qualification only, as requested:

- Release and Debug passed geometry/bounded decoding, continuous-world seams,
  vertical cockpit, vertical demo and banked vertical artifacts, plus cleanup.
  The seam regression checks 324 compositions across 81 demo poses at four
  widths. The complete shared 500x256 image, including added side scenery,
  matches across 16:9, 21:9, 32:9 and 4:1. Every composition has one world pass,
  zero model tiles and no lingering canvas binding. Synthetic checks cover
  broad model faces, near clipping, collapsed faces, line phase and original
  segment/point return contracts. Live frontend, clock, audio, retained model
  word and gameplay heap remain unchanged.
- Both configurations passed the new extended Free Flight regression with
  throttle, pause and view input. Release also passed isolated extended drawing
  through all six mission setups while rotating eight typical ratios.
  These are bounded individual setup checks, not campaign qualification.
- Before/after fixed-timing demo captures at PAL ticks 951, 1001 and 3360 retain
  full RAM, original pixels, PCM and gameplay counters at 16:9 and 32:9.
  External and side-cockpit presentation images were inspected at both widths.
  Original mode preserves every output, including presentation pixels, over
  1400 PAL ticks. Evidence is retained in `build/canvas-evidence/`, compared
  with the preceding `e5d1389` executable; older failing probes remain intact.
- The final real hidden SDL/Direct3D window ran 3400 PAL ticks in 68.33 seconds
  with automatic monitor aspect and 120 Hz presentation, producing 8161
  images. Its 116 side-cockpit renders took a median 3.79 ms and 95th percentile
  5.02 ms. SDL gameplay pool requests, failures and project heap violations
  were zero. The preceding tiled model build's recorded median was 6.41 ms.

Presentation storage remains 5,073,696 bytes. Widescreen storage is 2,048,540
bytes on MSVC, including 22,980 bytes of polygon/near-clip/intersection scratch
reserved before gameplay. Ratio and refresh changes reuse existing capacity.
Both VS configurations and the Release launch copy were rebuilt. No full suite,
original emulator capture or shared runtime change was run. Original bitmap
compatibility and calibrated flight cadence remain intact. Source quantization,
LOD changes and outer-edge primitive policies still apply; this does not assert
exhaustive artifact-free coverage of every possible flight attitude or position.

### Rejected placement visibility in added columns

The next focused correction addresses models/scenery disappearing in the flight
demo's added side area. At direct-demo PAL tick 801, the original countdowns
hid 121 world pixels, all outside the central 320 columns. Expiring only those
countdowns in a copy of the same interpolated pose restored the pixels. The
original frustum's cached rejection was incorrectly inherited by extended
presentation. The failing regression log remains in
`build/visibility-regression-before.log`.

The explicit current-image policy now bypasses that rejection/countdown skip
in both source placement owners. Original mode and live drawing retain the
original cached policy; source range/LOD and distance refresh remain intact.
The regression compares the entire 500x256 world at 81 real demo poses with
original versus expired rejected-placement countdowns. Every image now matches,
alongside the existing 324 aspect compositions and complete live state, clock,
audio, retained model and allocation checks.

Release and Debug passed this regression, vertical cockpit, vertical demo and
banked artifacts. Release also passed all six extended mission setup checks.
Both configurations' fixed-timing captures at PAL ticks 801, 1001 and 3360
retain the preceding `9d22593` build's full RAM, original pixels, PCM and
gameplay counters. The tick-801 presentation restores exactly the reproduced
121 side pixels; the two other presentation images remain unchanged. Images
were inspected and evidence is retained in `build/visibility-evidence/`.
Explicit original mode retains every output, including presentation pixels,
over 1400 PAL ticks. Both VS executables and the Release launch copy were
rebuilt. Storage remains 5,073,696 bytes for presentation and 2,048,540 bytes
for widescreen, reserved before gameplay. No full suite, original emulator
capture or shared runtime change was run for this correction.

The final real hidden SDL/Direct3D run completed 3400 PAL ticks in 68.31 seconds
with automatic monitor aspect and 120 Hz output, producing 8162 images. Its
118 side-cockpit renders had a median 3.61 ms and 95th percentile 3.83 ms.
SDL gameplay pool requests, failures and project heap violations remained zero.
The memory report, timings and summary remain in that evidence directory.

Record birth synchronization is shared by original, horizontal and canonical
presentation. Source initialization events seed complete per-slot history and
defer model visibility to the creation endpoint, so a newly released missile
cannot blend from a previous occupant or appear ahead of its delayed camera.
The focused launch/reuse regression covers the original image and extended
widths 500, 658, 1002 and 1126; see [timing policy](timing.md) for qualification.
Presentation storage is now 5,073,736 bytes on MSVC, reserved at startup;
widescreen storage remains 2,048,540 bytes. No full suite was run.

### User-requested cockpit silhouette

Extended presentation now reveals scenery through the exterior upper corners
of `pix/inst5` and adds panel sides following the user's marked diagonals.
The sides slope four source pixels outward per five rows downward, beginning
where each rounded edge meets its original bitmap boundary. They reuse the
original edge bevel and adjacent panel texture. Instruments retain their size
and placement. This artwork extension is a deliberate presentation change;
`--aspect original` retains the original bitmap and drawing behavior.

At startup, `native_cockpit_outline` scans only contiguous backing pixels from
each row's exterior and caches the outline and texture in existing widescreen
storage. The C30752 image-pointer table reverses the ILBM planes before their
physical display mapping, so cached indices retain original ILBM order.
`native_panel_clear_corners` changes exterior opaque backing into identity HUD
operations. Extended HUD omits `draw_panel_frame`'s vacated backing strips at
their source owner. Interior dark material, black instruments and XOR cues remain opaque
or retain their original operations. `native_panel_extend` follows the same
horizontal offset and vertical slide, clips to the output and respects the
source HUD's panel visibility gates. Original game RAM and source assets are
never changed by these presentation operations.

Release and Debug passed five focused checks plus artifact cleanup: the new
60-case outline/pan/slide regression, 216 keypad cockpit/aspect compositions,
24 demo cockpit/aspect compositions, 324 continuous-scene compositions and
preallocation. Before/after production captures at demo PAL ticks 3360 and
4594 in 16:9 and 32:9 preserve full RAM, original pixels, PCM and counters.
The cockpit images at 3360 show the requested silhouette; external images at
4594 remain identical. At tick 4610 with original aspect, presentation pixels
also match. Cockpit images were visually inspected at both extended widths.
Evidence remains in `build/panel-evidence/`. No full suite or original emulator
capture was run.

Presentation storage remains 5,073,736 bytes. Widescreen storage is now
2,049,536 bytes on MSVC, an increase of 996 startup bytes for the derived panel
cache including alignment. Gameplay heap violations, SDL pool requests and
SDL failures remain zero in the captures. Both VS configurations and the
Release launch copy were rebuilt. The calibrated flight cadence and original
Amiga resolution remain compatible.

### Rectangular side filler removed at its drawing owner

The user no longer wants the rectangular dark side areas beside a shifted
cockpit. `NATIVE_HUD_EXTENDED` now invokes the shared panel bitmap copy without
its vacated-column fill. Original HUD, original-aspect output and the legacy
horizontal compositor retain that fill. Transparent rounded corners and the
requested sloping cockpit edges remain part of extended presentation.

The source fill can extend below a raised panel: its height also includes
`LINE_LAST_ROW`, whereas the panel copy retains its 55-row asset height.
Masking just the asset outline therefore did not cover the entire strip.
Omitting the fill before compositing removes this dependency on its colour,
height or overlap with the panel. The copy and redraw countdown are shared
unchanged between the two entry points.

Release and Debug pass the focused cockpit outline, vertical keypad and
vertical demo checks, plus artifact cleanup. The outline regression adds 18
pan/slide cases comparing original and extended source panel owners, preserving
every bitmap pixel and the countdown while exposing 186,048 vacated pixels
across those cases. Twelve complete lifted/panned demo HUD overlays confirm
identity operations in those side areas before masking, while original HUD
retains its opaque backing. Complete live state, clock and allocations remain
unchanged during overlay drawing. The existing 60 outline cases, 216 keypad
compositions and 24 demo compositions also pass.

Production captures at PAL ticks 3360 and 3550 (43:18) and 4610 (original)
match the preceding `61f5d44` executable's full RAM, original pixels, PCM,
counters and presentation pixels. The earlier corner mask already covered
those exact normal demo poses; they qualify preservation rather than the
raised-panel failure. The new source-owner/HUD regression qualifies that case.
The banked cockpit capture was visually inspected. Evidence remains in
`build/backing-evidence/`. Both VS configurations and the Release launch copy
are rebuilt. Storage remains 5,073,736 presentation bytes and 2,049,536
widescreen bytes on MSVC, allocated upfront; all three gameplay allocation
counters remain zero. No full suite or original emulator capture was run.

### Desktop fullscreen shortcut

F12 and F11 toggle desktop fullscreen once per press, following the native
Alien Breed 3D example. The host window owner consumes key-down, auto-repeat and
key-up events before game input. The keys also remain excluded from direct
host-keyboard delivery. Display shortcuts work independently of recorded-game
input filtering. `SDL_SetWindowFullscreen` uses only
`SDL_WINDOW_FULLSCREEN_DESKTOP` or zero; no exclusive resolution is selected.
Returning to windowed mode restores the preceding window placement and size.
Automatic monitor aspect and refresh selection remain active.

Before gameplay, the window owner reserves 32 reusable SDL event entries while
preserving real queued input. The renderer warm-up also reserves an extra copy
command for viewport changes during resizing, then flushes without presenting
a startup frame. The original single-copy warm-up allowed one additional SDL
allocation on a subsequent fullscreen resize; its failing allocation log remains
in `build/fullscreen-allocation.log`. No texture or game storage is recreated
by the new window owner. Presentation and widescreen capacity remain unchanged.

Release and Debug pass the focused fullscreen and host-key checks, plus artifact
cleanup. The fullscreen regression verifies eight round trips, held-key repeat,
key-up consumption, unrelated-window filtering, unchanged complete game state,
desktop mode and restored window size/position. It preserves queued input during
reservation and reports zero gameplay allocations. Dummy video exercises the
policy; actual Windows/Direct3D runs in both configurations additionally verify
streaming-texture reuse during real full-window transitions at 2560x1440, 120 Hz.

A bounded production hidden-window demo compares runs with and without F11/F12
key messages and repeats through SDL over 120 PAL ticks. Full RAM, original
pixels, PCM and gameplay counters match; SDL pool requests, failures and project
heap violations are zero. The report remains in `build/fullscreen-evidence/`.
Both VS executables and the Release launch copy are rebuilt. Allocations remain
upfront; no full suite, original emulator capture or shared runtime change was
run for this host-window feature.

### Clean material in the sloping cockpit sides

The side extension previously repeated four pixels immediately inside each
row's bevel. On the right, those pixels include the radio frame and bright
artwork near the bottom, producing diagonal streaks as the repeated strip
followed the slope. The bevel profile and fill now have separate startup caches.
The fill uses the inspected 4x4 stippled material at `pix/inst5` coordinates
(1,25)..(4,28), clear of instruments and the rounded border. This explicitly
requested presentation artwork retains the original bitmap and palette.

Only the outer three-pixel bevel follows the slope. The fill repeats in panel
coordinates, so its phase stays attached to the cockpit when panning or sliding;
it is no longer sheared along the new edge. The original HUD, instrument copies
and original-aspect output retain their source owners.

Release and Debug pass the focused cockpit outline, vertical keypad and vertical
demo regressions plus artifact cleanup. The 60 outline/aspect/pan/slide cases
independently check the inspected material pixels throughout both fills; 216
keypad and 24 demo compositions verify complete overlay operations with unchanged
live state, clock and gameplay allocations. No full suite was run.

Before/after production demo captures at PAL tick 3360 change 309 presentation
pixels in 16:9 and 560 in 32:9, removing the repeated bright material. The cockpit
capture was visually inspected. Full RAM, original pixels, PCM and counters
match the preceding executable in every capture. Presentation pixels also match
in the external view at tick 4594 (16:9) and at tick 4610 with original aspect.
Evidence is retained in `build/panel-smear-evidence/`.

Both VS executables and the Release launch copy are rebuilt. All three gameplay
allocation counters remain zero. Presentation storage remains 5,073,736 bytes;
widescreen storage is 2,049,112 bytes, 424 bytes smaller after replacing repeated
row-fill samples with the material patch, still allocated upfront. The pruned
native cache is 2.67 GiB. No original emulator capture or shared runtime change
was made; original cadence and Amiga-resolution compatibility remain intact.

### Flight messages retain the extended scene

C10CFE disables `POST_INPUT_AUX` while C32CEE types the initial vector and launch
messages. Presentation previously treated that simulation pause as an unavailable
scene, centring only the original bitmap and leaving black around it. Extended
presentation now explicitly draws the captured scene's exact endpoint during
the hold. Motion does not interpolate forward, the live stage/message sequence
is not rerun, and resuming flight seeds fresh interpolation history. Palette
changes still follow the live display. Original-aspect holds retain their bitmap.

The original C330FE glyph calls report their actual seven-row footprints into
two startup-owned bit masks, one for each source page. The compositor copies
only those text pixels from the currently displayed live bitmap over the scene.
Original font shape, colour, partial typing and page-publication cadence retain
their original owners. Page redraws clear that page's mask; selecting a new
screen clears both. No text layout or message timing is reimplemented.

Release and Debug pass the focused message, cockpit outline, vertical keypad,
vertical demo and calibrated camera-transition checks plus artifact cleanup.
The message regression checks 272 frozen aspect draws at four extended widths,
each at two presentation times, and 93,660 original text pixels on both pages.
It independently decodes the first source-font Y at observed bitmap (71,26),
checks scenery in the added upper corners, unchanged record positions, live
state/clock/retained output, and cleared text/fresh history when flight resumes.
No full suite was run. The preceding executable's failing border probe remains
in `build/message-border-negative.log`.

Before/after production demo captures at PAL ticks 235 (16:9) and 430 (32:9)
show the original messages over a complete extended scene; both were visually
inspected. Full RAM, original pixels, PCM and gameplay counters match the
preceding executable. Original-aspect presentation at tick 350 and the resumed
16:9 flight image at tick 3360 also match. Evidence is retained in
`build/message-border-evidence/`.

Debug, Release and the Release launch copy are rebuilt. All three gameplay
allocation counters remain zero. Presentation storage is now 5,089,736 bytes,
an increase of 16,000 startup bytes for the page masks; widescreen storage stays
2,049,112 bytes. The pruned native cache is 2.74 GiB. No original emulator capture
or shared runtime change was made. Original flight cadence and Amiga-resolution
drawing remain intact.

### Missile visibility through direct templates

The first recorded launch at PAL tick 4594 also reaches C1ED4C directly through
the scene template list. The initial birth filter covered C22AC0/C22B1A/C22BBA
only, so this direct descriptor exposed the current-time missile near the tail
of the older interpolated aircraft. C1ED4C now shares the image-only visibility
filter. The first visible missile retains the original wing launch position;
neither launch offsets nor flight dynamics changed.

The disk-backed spawn check independently transforms the C23A32/C23A56
hardpoint through the aircraft's matrix and verifies the first visible position.
It compares 25 rendered scene pairs at five interval fractions and widths
320/500/658/1002/1126 against the same scene with the newborn inactive. All
pre-birth images match, while every creation endpoint reveals the missile.
The preceding renderer fails this pixel assertion even with correct position
history. Four descriptor routes, following movement, slot reuse and camera
cuts remain covered. The prior below-cockpit interpretation was incorrect:
the real demo launch is visible in its external view.

Debug and Release pass the focused spawn, temporal scenery, presentation and
camera-transition checks, plus artifact cleanup. No full suite was run.
Production comparisons at 120 Hz remove 5/10/11 misplaced pixels at ticks
4594 (16:9) and 4595 (32:9/original); presentation at ticks 4600 and 4622 (16:9)
is unchanged. Every comparison preserves complete RAM, original bitmap, PCM
and counters. Reports, crops and the failing regression remain in
`build/missile-wing-evidence/` and `build/missile-wing-negative.log`.
Both VS executables and the Release launch copy are rebuilt. Runtime storage
stays 5,089,736 bytes for presentation and 2,049,112 bytes for widescreen;
all three gameplay allocation counters remain zero. No original emulator
capture or shared runtime change was made.

## Free Flight location labels and camera approach

The isolated centre and HUD layers now include the original C2B3C2 scene-position
labels, using C42A02's location stream and C32A44's existing font/layout owner.
These labels normally follow the live frame's timer owner, so the earlier
presentation redraw omitted them. Drawing them in isolated storage restores
the numbered locations without running that timer or changing input selection.

C32CEE's bottom-row location and aircraft prompts also survive viewport redraws.
The page's glyph mask now clears only the 180 scene rows; its retained twenty
bottom rows follow the live bitmap's typing/erasure until a new screen clears
the history. C330FE's all-plane clear also removes that glyph's footprint,
revealing scenery instead of retaining black erased letters. Only glyph
footprints are composed over the extended scenery. A live HUD redraw also
discards retained glyph bits where any original bitplane changed since the
pre-draw snapshot, before C32CEE types new text. Thus a panel/background redraw
can remove a prompt without leaving an obsolete glyph mask behind.

The camera approach after selecting a location/aircraft follows the original
C29042 adjustment route and C29548-C295D0 velocity publication. Presentation
accepts a continuous observer step when all three displacements exactly match
the current C45C4A smoothed delta and the source adjustment gates permit it.
Aircraft speed alone cannot bound this independent camera. Presets, unmatched
displacements and existing discrete scene/view changes still reset history.
The original step rate, source smoothing and approach duration are unchanged.

Desktop/browser interpolation remains enabled by default. With fine flight
configured, Free Flight setup still moves this camera at its original cadence.
The continuity check now uses the timing owner active at the actual capture:
source-paced updates match C45C4A directly; timed updates match the completed
fine displacement. The configured flight rate alone does not identify that
owner. Previously the source-paced case read an absent/stale fine accumulator,
resetting history on every approach step despite interpolation being enabled.

`fa18_native_free_flight_camera_50` and `_60` run the actual location/aircraft
selection under the desktop/browser service policy. The 60 Hz failing case had
87 moving camera steps and zero interpolation intervals. The corrected case
retains 85 intervals and verifies 32 exact intermediate observer poses and 32
changing rendered images. These checks also preserve the complete live game,
clock, retained renderer result and gameplay heap guard. The existing source-
cadence location and camera-cut checks remain separate.

The focused batch passes twelve checks. The older `presentation_location` and
`presentation_spawn` fixtures fail at their initial menu/missile-state assertions
on both this change and the unchanged `4dbfec6` release. A baseline rebuild
reproduced the identical failures; their logs and report are retained under
`build/camera-baseline-*`. The new service-clock camera cases reach the actual
Free Flight approach through current menu input.

`native_presentation_location_test.c` exercises the actual Free Flight keys with
calibrated cadence enabled from startup. It checks 180 source label pixels and
3,330 prompt pixels across five widths (320, 500, 658, 1002 and 1126), then 32
camera intervals at five fractions, producing 128 changing intermediate images.
It also checks all 6,400 bottom-row positions after the location prompt is erased,
including removal of the obsolete glyph mask.
The selected location/aircraft remain 2/1; an injected displacement inconsistent
with the retained velocity resets history. Every presentation comparison keeps
complete live state, clock, retained model output and heap guards unchanged.
The pre-fix executable failed this regression on a missing location glyph.

Debug and Release pass the focused location, held-message, missile-spawn,
temporal-scenery, calibrated demo-camera and Free Flight start checks. Production
before/after captures at PAL ticks 5000 and 5050 retain byte-identical original
bitmaps, complete RAM and reported game counters while restoring the wide-view
labels/prompts. Their memory reports show no gameplay allocation violations;
presentation/widescreen storage stays at 5,089,736/2,049,112 bytes on MSVC.
Both Visual Studio executables and the Release launch copy are updated. No full
suite or new original-emulator capture was run for this correction.
Captures and the failing cases (missing labels and an erased prompt's retained
glyphs) are kept in `build/location-evidence/`.

## Retained placement prefixes in the demo flyby

The reported city/airfield side-area flicker prompted a bounded check of PAL
ticks 6000-11500. The earlier grid-origin fix holds: all 739 uninterrupted
endpoints are identical when rendered from either adjacent presentation snapshot.
Removing the static model's first-vertex depth rejection changed no pixels in
this window, so that candidate was discarded.

C1D10C's height-dependent placement-prefix offsets do omit visible side scenery.
Including every already retained entry changes 712 of 1478 sampled half-step/
endpoint images; 93,112 of 127,064 changed pixels lie outside the original
320 columns. This is an extended-view presentation policy, not a claim that the
original prefix thresholds were incorrect for the original viewport.

The new building-visibility regression checks two restored grey structure pixels
at the recorded return flyby endpoint (220,460,000 microseconds), outside the
original view at widths 500, 658, 1002 and 1126. Disabling the prefix correction
fails the first pixel assertion. It also checks the 739 identical endpoints,
complete live frontend, clock and retained model word, and prohibits allocation
throughout gameplay. This qualifies the identified omission and snapshot
consistency; source detail transitions and the remaining visible structures
are not exhaustively qualified by these two pixels.

Debug and Release pass the focused building-visibility, temporal-scenery, missile-
spawn, widescreen-seam, Free Flight location and canonical-canvas checks, plus
artifact cleanup. No full test suite or new original-emulator capture was run.
Both Visual Studio game executables and the Release launch copy are rebuilt.
The bounded probes, compressed image sequences, comparison crops and failing
pixel regression are retained under `build/building-evidence/`.

Production 120 Hz comparisons at PAL ticks 8830 and 11030 keep complete live RAM,
original bitmaps and reported game counters byte-identical while changing the
extended image. All gameplay heap violations, SDL pool requests and SDL failures
remain zero. Presentation/widescreen storage stays at 5,089,736/2,049,112 bytes.
The reports, original bitmap comparisons and compressed RAM remain in
`build/building-evidence/production/`.

## Takeoff terrain edges and line coverage

The 2026-10-12 desktop investigation reproduced a brief grass-coloured band at
the sea/horizon during the demo takeoff. Map vertices were rounded to integer
rows before the raster's exclusive-top scan conversion, leaving uncovered
background pixels. Terrain packets now retain eight fractional projection bits
and sample pixel centres. Model faces and grid primitives keep their existing
integer and collapsed-face rules. Projection still uses bounded 32-bit integer
numerators, existing scratch storage and no gameplay allocation.

Positive-depth projected segments also used to reject the whole edge when an
endpoint was outside the canvas. They now let the bounded line raster select
visible coverage. Segments behind the camera still reject. This corrects line
coverage at viewport edges; it is not proof that whole-building popping is fixed.

The seam regression checks a water edge above and below a pixel centre, a line
crossing the viewport with both endpoints outside, and behind-camera rejection.
The preceding renderer fails the new first-sea-row assertion. Focused desktop
Release checks cover seams, building visibility, temporal scenery and missile
births; Debug also checks seams. Shared-image comparisons across four widths and
live-state/clock/heap isolation remain part of those checks.

The city-flyby investigation separately compared 3,168 images at fixed camera
poses under four source clock phases. Only the outer columns of the 500-pixel
canvas were checked for phase differences. This is a self-consistency check,
not an original widescreen reference or acceptance of moving scenery.
Tracing the disk model streams at width 1002 also found actual distance-cutoff
transitions: the entry at `C3623E`, placement key `003A4345`, produces no pixels
at range 513 and a 16-pixel edge at range 511 during PAL tick 6947's interpolation
interval. Its selected stream word changes from `FFFF` to `21C8`. The source
cutoff is retained. This identifies one appearance transition, not every reported
building or the cause of an entire land frame. Whole-building pop-in and the
reported full-frame takeoff flash remain unqualified. Diagnostic probes, traces,
compressed takeoff images and the failing raster assertion are kept in ignored
`build/render-investigation/`.

The subsequent production desktop comparison runs the calibrated demo through
PAL tick 11500 at 60 Hz and 16:9. Before/after complete game RAM, original bitmap
and all reported counters agree; the extended image changes. Both memory reports
record zero gameplay heap violations. The desktop launch executable is rebuilt.
This comparison checks preservation of the existing native baseline, not new
original-emulator parity. No full suite or new original-emulator capture was run.

## Square-command view rejection in the city flyby

C203D0 and C20592 rejected their whole command when the second workspace
point lay outside the original `+/-z` view boundary. Returning -1 also ended
the current model sequence. Those point tests were still active in the
expanded canvas, so structures disappeared inside its added columns or rows.
Both commands now share their source gate; expanded drawing instead submits
the actual faces to the existing near-plane and canvas clipper. The original
bitmap and compact 320x200 canvas retain the source gate and operand consumption.
Model streams, distance/detail thresholds, face construction and colours keep
their original owners.

A bounded comparison at 792 recorded city-flyby poses (PAL ticks 6000-11500,
1002 columns) changed 152 images when just these two gates were bypassed.
26,495 of 27,855 changed pixels were outside the original 320 columns. At
tick 8412 the old gate removed structures on the right side despite their
faces projecting into the displayed image; before/after captures were inspected.
This is a measured viewport omission, separate from the earlier source
distance-cutoff transition at tick 6947.

The seam regression checks 240 square-command cases crossing all four old
view edges and the near plane at widths 500, 658, 1002 and 1126, plus the
compact canvas's retained source rejection. The building regression checks
six height/base pixels of the real tick-8412 structure at those four widths,
in addition to its existing 739 adjacent-snapshot endpoint comparisons.
The preceding renderer fails both new regressions. These checks qualify the
identified omission and clipping cases, not every possible scenery transition.

Focused Release checks pass seams, building visibility, temporal scenery and
missile births; Debug passes seams and building visibility. Production desktop
captures at tick 8412 (16:9 and 32:9) restore the side structures while preserving
complete RAM, the original bitmap and all reported game counters. A 60 Hz
calibrated demo through tick 11500 (16:9) also preserves PCM byte for byte.
All gameplay allocation guards remain zero; presentation/widescreen storage
stays at 5,122,168/2,375,960 bytes on MSVC. Evidence and failing regressions are
retained in ignored `build/building-boundary/`. No full suite or original
emulator capture was run for this explicitly extended-view correction.

## Original cockpit edges (2026-10-19)

At the user's request, extended presentation no longer draws the sloping
cockpit side pieces. `native_extended_draw` now composes the original panel
and HUD directly over the world, retaining rounded-corner transparency,
original instrument size, panning and vertical movement. The side-material
renderer and its startup bevel/material samples have been removed. The
silhouette additions described earlier in this document are historical.
Original-aspect and compact Amiga presentation keep their existing paths.

Five focused Release checks pass: cockpit outline, horizontal cockpit and demo,
and full-height cockpit and demo. They cover the source bitmap, rounded corners,
panned views, original HUD composition, and live state/clock/allocation isolation.
The ordinary-flight fixture now enters a callsign when needed and follows the
current automatic clearance flow instead of assuming a pre-existing pilot and
fixed menu timings. A muted headless desktop capture at demo tick 3360 shows the
original edge without the added material. No full gameplay suite was run.

The rebuilt browser also passes a muted 650-tick Chromium demo with 545 scene
frames, no runtime errors and zero gameplay heap violations. Browser and desktop
captures are retained under the framework's ignored `build/fa18-cockpit-sides/`.

## Fuel tape at a panned viewport edge

The fuel tape's four pixels span `x-1` through `x+2`, with
`x=112+SPAN_ORIGIN_Y`. The C30918-derived whole-bar visibility guard skipped
the tape at x=0 or x=320, although the panel artwork still exposed part of its
painted full bar. In an extended view this also made the gauge disagree across
the original viewport boundary. This was a display error; fuel quantity and
the original tape scale were unchanged.

The native renderer now clips individual tape pixels at these edges, keeping
the existing paired writes for an interior gauge. This intentionally corrects
the original edge guard rather than changing fuel consumption or calibration.

`fa18_native_fuel_pan` checks six fuel quantities, including 11510, over 23 pan
offsets. It covers both Boolean backgrounds, original and extended HUD modes,
and complete 500- and 1000-column images: 66,528 pixel checks, with live state,
clock and retained render state unchanged and no gameplay heap violations.
Before the fix, the narrower edge regression reported 560 incorrect pixels.
The keypad and recorded-demo cockpit checks also verify the composed fuel
tape across their eight aspect ratios.
Desktop and WASM builds pass, along with the focused cockpit tests and Chrome
checks for disk import, display scaling, keyboard input, audible PCM and saves.

## Radar contact persistence

The original C31612 target test flashes only the record matching
`SELECTED_RECORD`, using C45883 bit 0. C1CCBC separately schedules radar-vector
preparation with `STREAM_SKIP` and C45838; the original panel retains its last
scope image between those updates. A full redraw bypasses that scheduling
through the existing positive instrument-activity flag.

Presentation requested its full panel redraw after preparing the scene.
Consequently the scope was repainted on frames whose radar vectors had been
skipped, making every contact appear to flash. `native_flight_draw_presentation`
now requests the redraw before scene preparation, so C1CCBC supplies the inputs
required by that redraw. Live simulation scheduling and the original selected
record blink test are unchanged.

`fa18_native_hud_tracking` uses an actual demo target and two isolated fixture
companions. It checks 16 refresh phases and both blink parities, selects either
of two contacts and then clears selection. All 288 contact states pass in the
original bitmap and full-height composition; ordinary contacts stay visible
and only the selected contact alternates. Live state, clock and retained render
state remain unchanged, with no gameplay heap violations. The initial narrower
regression reported 48 missing ordinary contacts in 96 contact checks.

The cockpit, recorded-demo and fuel checks also pass. Three older presentation
tests (`presentation_temporal`, `presentation`, `presentation_demo`) fail
identically at unchanged commit `e213813` and with this fix: their fixed flight
setup/timing assumptions do not reach the asserted motion or cell crossing.
Those failures are recorded in ignored `build/radar-baseline-tests.log` and
`build/radar-tests.log`; they are not changes to the radar behavior.
Desktop and WASM builds pass. Chrome's disk import, resizing, input, audio,
allocation and save checks pass on the rebuilt browser game.

## Fog during opening demo messages

During C32CEE typing, the original display owner can advance `DRAW_PAGE` to
the next buffer while `PAGE_PLANE_TABLE` still selects the completed buffer.
Isolated presentation drew and cleared the plane-table destination but decoded
`DRAW_PAGE`. Its two HUD basis images therefore both contained the other page's
old world bitmap, which the fog compositor correctly interpreted as an opaque
overlay. This produced a rectangular patch of original sky over the fog.

Presentation now decodes the destination selected by `PAGE_PLANE_TABLE`, both
for the completed scene image and the HUD basis images. Original page swaps,
typing, glyph colours and live simulation state are unchanged.

The first scene entered through the ordinary menu can still use the startup
table at `$1000`, initialized by `native_frontend_open` with the same four
plane pointers as page 0. Subtracting `PAGE0_PLANE_TABLE` from that table address
produced an invalid page number and an unaligned plane read at `$1002`, aborting
with `native data range invalid: 9DC00003 + 8000`. Presentation now identifies
the destination by matching all four plane pointers to a display page, accepting
the startup alias as well as both ordinary page tables. An unmatched destination
still fails explicitly. No live table, page swap or startup stage is changed.

`fa18_native_demo_entry` uses the ordinary menu's 1 key, preserving the complete
startup transition that `--demo` bypasses. Before the fix it reproduces the exact
invalid address; afterward it checks 4,048 original-bitmap/extended, fog on/off
frames, including 364 startup aliases and both display pages, with live state,
clock, retained output and gameplay heap guards unchanged. The focused browser
check `tools/native/check_web_demo_entry.py` follows title, credits, menu and key
1 through actual SDL events, verifies the recorded flight and allocation report,
and rejects page errors. It also reproduces the original WASM abort.

The message regression explicitly tests both destination banks with the next
draw flag selected. Its new fog variant compares 19 rows above the first glyph
against an independently drawn fogged world, including the curved sky gradient.
Each fog/clear run checks 220 frozen aspect draws and 66,916 original text pixels.
The fixture waits for both actual pages to be redrawn before checking retirement
of viewport text, and preserves the documented bottom-row prompt lifetime.
The unchanged renderer fails the new bank test with sky colour 5 instead of
the transparent basis value. The focused message, original-aspect atmosphere,
radar, fuel and cockpit checks all pass (eight tests including cleanup).

Production before/after captures at demo PAL tick 110 show the patch disappearing
while the partially typed vector message remains. The rebuilt Chrome WASM image
matches the desktop render at all 6,042 checked sky pixels during that same
message, with no page errors or gameplay heap violations. Ignored evidence is
under `build/message-fog-*`.


## 48:9 triple-1080p displays (2026-10-20)

The desktop/browser aspect interval now reaches 48:9 (16:3). A combined
5760x1080 display selects this automatically; explicit native diagnostics can
use `--aspect 48:9`. `native_extended_width` produces 1502x256 from the original
10:11 BMHD pixel aspect. Host canvas, texture and atmosphere capacities share
1536 columns, all reserved at startup. Amiga atmosphere capacity remains
1152 columns and compact video retains its original 320x200 canvas.
The existing `native_extended_draw`, canonical world projection and original
cockpit/HUD owners provide the added view; game state and original assets keep
their existing owners.

The shell accepts the same upper ratio. Its canvas already fits the visible
viewport, so the browser's SDL logical presentation fills that canvas rather
than letterboxing it again. This removes the one-device-pixel internal border
caused by rounding the source width. Narrow/portrait tabs still fit the selected
screen view. Ratios above 48:9 retain the existing upper-limit clamp policy.

Focused Release validation passed atmosphere boundary/raster checks through
1536 columns, widescreen geometry/resizing, vertical cockpit and recorded-demo
cockpit, and 45 banked-frame/aspect compositions. The widescreen parity check
now starts in the existing recorded demo instead of relying on obsolete menu
keystroke timing. It passed complete RAM, original pixels, PCM and counters
through 7000 PAL ticks at every typical ratio including 48:9, plus 144 Hz
16:9/32:9/48:9 runs and hidden SDL screen/auto modes. Gameplay heap violations
and arena failures remained zero. No full suite was run.

The real Chromium browser check passed ADF validation, saves, audio, zoom,
resizing, fullscreen and every existing display case. Independent checks served
the deployment folder's index at 5760x1080 with device scale factors 1 and 2,
with fog enabled. All four window/fullscreen cases uploaded 1502x256 scenes;
the CSS rectangle and GPU viewport filled every pixel with no page errors.
The fullscreen screenshot was inspected. Reports and screenshot are retained
under ignored `build/web-48-9-final-check` and `build/web-48-9-deployed-check`.

The older generic `fa18_native_canvas` fixture was also attempted: its live
Free Flight pose stayed stationary and its `pose_changed > 0` assertion failed.
That menu-driven fixture is outside this presentation change; the passing
recorded-demo parity and dedicated cockpit/geometry checks qualify this work.

## Arbitrary widescreen ratios (2026-10-21)

The previous 48:9 clamp is removed from `native_extended_width`, ratio parsing
and the browser shell. Ratios are validated against source-raster and renderer
capacity. The browser fits the exact selected monitor ratio; desktop SDL uses
`native_extended_logical_size` independently of even raster-width rounding.
Normal browser/explicit ratios retain the existing 1536-column minimum texture
reservation, growing at startup for wider views. The host atmosphere uses wide
integer column-ray products when a view exceeds the safe 32-bit range. Amiga
capacities and arithmetic remain unchanged.
Initial desktop windows fit within the current desktop before SDL allocates
their display surfaces, including when an explicit view needs fractional scaling.

The existing `native_extended_draw`, canonical world, original cockpit/HUD and
BMHD pixel-aspect owners remain responsible for the image. No original gameplay
routine, physics or asset was changed. Native checks cover atmosphere rays and
bounded writes through 16384 columns, exact logical ratios and repeated geometry
resizing through 10:1, and the vertical cockpit/recorded-demo fixtures.

Chromium passed 90 display checks including source texture uploads, small and
portrait tabs, zoom, high DPI, fullscreen, audio, saves and allocation guards.
Matching 5760x1080, 5880x1080, 6480x1080, 7680x1080 and 6016x1080 desktops at
device scale 2 filled the CSS rectangle and GPU viewport exactly, with no bars.
Separate fog-enabled runs passed combined displays through 10800x1080 (10:1)
and a 50:1 source view in a small tab; gameplay heap violations and SDL failures
were zero. Reports and the inspected fullscreen image are retained under ignored
`build/web-arbitrary-aspect*`.

The focused 7000-PAL-tick parity cases cover 13 typical/arbitrary ratios through
10:1. Full live RAM, original bitmap, PCM, counters and centre pixels match the
original-aspect reference. The check also retains 144 Hz and hidden SDL modes.
All 16 hidden SDL modes/ratios passed again on the final desktop build after
the initial-window fix; results are in `build/arbitrary-aspect-window-final`.
No full suite was run. The launcher links the separately published
`gamepad-controls.svg` explicitly alongside the stick and HOTAS diagrams.

## Hidden cockpit at triple-monitor widths (2026-10-21)

The screenshots at 5826x1079 exposed a source-coordinate assumption in the
added HUD layer. `finish_mode` in `input/view_commands.c` uses span +50 words
(+800 pixels) to put the panel outside the original viewport in rear/external
views. At a 1502-column triple-1080p raster or the screenshots' 1520 columns,
that hidden position becomes visible near the right edge. The extra canonical
cockpit pass also replaces the coverage used to compose fixed external text,
leaving instrument fragments and broken readouts in the centre.

External camera changes also briefly set `UPDATE_HUD_MODE`, which aliases the
`REDRAW_FIRST` refresh counter. It cannot determine external text ownership:
the fixed presentation layer clears this counter before drawing. That layer's
glyph-only composition now follows `ORIGIN_ENABLE` throughout those changes.

Both widescreen compositors now recognize that source sentinel as a hidden
panel. Extended external views use only the fixed readout layer and its own
glyph coverage. Real side-cockpit pans retain the original artwork. This changes
only isolated presentation; the original view commands and bitmap stay intact.

The external-readout regression failed on the pre-fix build, then passed at
450, 500, 658, 1502, 1520 and 2816 columns with fog both off and on. It decodes
the actual source 3x5 font, checks transparent character padding, and compares
every outer pixel with the independent world render. Keypad/rear and recorded
cockpit checks also include 5826:1079 and 10:1. Held messages cover the added
widths with and without fog. Live RAM, clock, retained renderer state and
allocation guards remain unchanged in these checks. No full suite was run.
An additional Free Flight regression checks all 52 captured frames across
external camera changes after the location prompts. It failed with the old
refresh-counter gate and passes with the external text owner retained.

Rear views also exposed a few retained prompt pixels over the aircraft. The
old mask retirement compared bitmap values before and after the HUD redraw;
same-colour writes left stale ownership behind. Live HUD bitmap/fill and glyph
writes now record their exact footprints in the existing coverage scratch.
Retirement removes those footprints before C32CEE draws new messages. This
also covers a panel self-copy whose pixels do not change, checked explicitly
in the held-message regression. Original plane writes remain unchanged.

The final Chromium WASM run at 5826x1079 includes clearance, forward, external,
external camera changes and left/right rear captures. The inspected images have
clean readouts and scenery/aircraft at the former cockpit fragment positions;
rear prompt remnants are gone. Browser errors, gameplay heap violations and
SDL failures are zero. Evidence is retained under ignored
`build/wide-text-owner-browser`, `build/wide-text-owner-tests.log` and
`build/wide-retired-prompts-tests.log`.
