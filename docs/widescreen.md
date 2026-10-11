# Native widescreen presentation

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

The logical height remains 256. Width is the nearest even integer to
`256 * W/H`, so the centre stays on the original pixel pair. For example,
16:9 uses 456x256 and 32:9 uses 910x256. Physical SDL output keeps that logical
ratio to within one original pixel of rounding. Screens/windows narrower than
5:4 retain the original view; those wider than 4:1 use the reserved 4:1 maximum.

## Original owners and added view

The source's viewport is 320x180 within a 320x200 bitmap, presented on a
320x256 PAL surface. The cockpit scene limit can be 144 rows. Its projection
mirrors screen X as `159 - 160*x/z`. Original projection, clipping, row strides,
bitplanes, draw streams and data addresses remain in the native renderer.

The centre image comes from the original isolated presentation body,
`native_flight_draw_presentation`: view/context setup, world drawing, message/control
publication, HUD and markers. Widescreen copies all 320 centre columns without
rescaling them. Menus, instruments and original UI stay centred at their original
scale. Blank PAL rows and space beside the cockpit panel remain blank.

Additional world tiles use the same interpolated aircraft/camera snapshot,
eye position, depth, zoom and vertical field of view. For a tile centred
`offset` pixels to the right, transform `x' = x + offset*z/160`. Apply this shear
to the first rows of the view, alternate horizon and attached-camera matrices,
after original view/context setup. Offsets are multiples of 320, so the matrix
coefficient adjustment is integral. Each original 320-pixel raster/clipping
submission then covers its own part of the same image plane. The resulting
side columns contain extra scenery at the original pixel scale.

Side tiles use a presentation-only background selector. The original C0D752
corner/edge construction assumes a centred view; its whole-viewport decision
uses the centre camera's pitch. With an off-axis view and a banked aircraft,
one side can contain only sky while that pitch decision still selects ground.
This caused coloured blocks and abrupt background changes in the added columns.
The tile selector derives the world-up half-space from its actual view matrix
(the inverse matrix's Y row, using integer cofactors). It classifies all four
tile corner rays, handles whole-sky/whole-ground tiles directly, and retains
the original corner clipping where the horizon crosses. Its no-crossing
selection also uses the tile's forward ray. The live and centre selectors keep
the original C0D752/C0DA38 decisions.

The source's signed division truncates towards zero; changing the horizontal
sign boundary between tiles can produce a one-pixel quantization difference.
Original 16-bit geometry, range/LOD decisions and map packet selection remain
in use. This enhancement does not create higher-resolution geometry or claim
exhaustive artifact-free coverage of every possible attitude/position.

Side tiles call only the scene body, omitting instruments and frame markers.
They expose rows 1 through the original scene limit, capped at 179; they never
show stale panel pixels from a copied page. Camera cuts, menus and renderer
owner exits retain the original centre with blank side columns.

## Allocation and state isolation

Two pose snapshots and the renderer work frontend are allocated before the
gameplay guard, as with fixed timing. Every tile resets that work frontend from
the same snapshot, reapplies interpolation, disables observers and restores
live storage/audio bindings and the retained model word afterward. Renderer
state changes, scene/control side effects and audio requests stay in the work
copy. No additional physics, input, PAL callback or PCM tick runs for a tile.

Widescreen reserves a single `NativeWidescreen` buffer up front: 1024x256 palette
indices, 1024x256 ARGB conversion pixels and a palette. The maximum 1024x256 SDL
texture is also created and warmed before the guard. Changing ratio, resizing
or moving displays changes the active rectangle and logical size, reusing that
capacity. The SDL fixed arena and project heap/file guards remain enabled.
`--memory-report` records snapshot and widescreen storage separately.

Wider views cost additional scene submissions: two side tiles for ordinary
widescreen through 32:9, four at the 4:1 maximum. The fixed scheduler retains its original bounded
catch-up and PCM backpressure policy when presentation takes longer.

`--ppm` and frame captures still describe original game state. Use
`--presentation-ppm` for the composed display image. Diagnostic files open only
after gameplay unlocks, following the existing capture policy.

## Qualification

The native tests cover:

- Known rays outside the original centre frustum: side views retain focal length,
  depth and Y, within source division's one-pixel horizontal quantization.
- Both 90-degree bank directions with the original C0D720 corner pairs and
  unequal X/Y/depth scales: side tiles correctly select whole sky or ground,
  including offsets of 320 and 640 pixels.
- A consecutive-frame banked demo regression at all eight supported width
  cases: the formerly incorrect right-side ground strip stays sky; the centre
  remains exact and complete live state/clock/retained-model and heap checks pass.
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
