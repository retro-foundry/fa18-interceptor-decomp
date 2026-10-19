# Indexed atmosphere and AGA compatibility

Extended window views now use a daytime sky and distance fog automatically.
The sky follows the actual camera matrix, including bank, pitch and zoom.
Its zenith darkens smoothly with ASL altitude while the horizon stays bright.
Ordered dithering and sun-direction colouring are temporarily disabled.
Sky and fog use the nearest palette colour, with no pixel pattern or warming
towards the fixed yellow sky marker. Their implementation and generated tables
remain available for later work through the source switches
`ATM_ORDERED_DITHER` and `ATM_DIRECTIONAL_FOG`, both currently zero.
World fog depends on slant distance and the density along the path between
observer and target; it does not change flight speed or simulation timing.

`--atmosphere off` selects the previous extended colours. `--aspect original`
retains the original Amiga bitmap. Headless diagnostics default to the original
colours; add `--atmosphere on --aspect 32:9` to capture the new presentation.
`--ppm` still captures the original bitmap; `--presentation-ppm` captures the
displayed indexed image expanded through its complete palette.

## Implementation and palette ownership

The requested `atmosphere_codex_386_486.md` is the visual design. Its VGA output
assumptions are adapted to AGA; this is an intentional presentation enhancement,
not a claim that the original game rendered this atmosphere.

The original disk's first 32 palette entries are preserved. Original cockpit,
HUD, menus and messages continue to use their original colour indices.
The normal flight world's first 16 colours are verified against the loaded
palette from C084D0. The new 256-entry presentation palette reserves:

| Indices | Owner |
| --- | --- |
| 0–31 | Original colours, updated from the original display palette |
| 32–95 | 64 altitude-dependent sky colours |
| 96–165 | Fourteen distinct world materials, five cool fog candidates each |
| 166–235 | Inactive warm fog candidates, retained for later work |
| 236–239 | Reserved |
| 240 | Fixed cool horizon haze endpoint (RGB8 194,210,219) |
| 241 | Inactive sun haze endpoint (RGB8 255,230,179) |
| 242–255 | Reserved |

Sky slot 0 and cool world haze have exactly the same RGB8 value. Only sky entries
change with altitude. Fog level 0 preserves the original index; level 31 maps
foggable world colours exactly to 240. Intermediate levels search the fixed
cool fog candidates within the source material's family offline. All other indices are
identity mappings in the retained discrete reference table. The live renderer
rounds fractional extinction to the nearest authored cool fog colour within
each material's family, retaining the original colour at zero fog and cool
haze at full fog. Materials 13/14 and 12/15 share their identical authored RGB
families; their original indices remain distinct at zero fog.
Applying fog is explicitly a world-renderer operation;
the HUD uses the same original colours without passing through the fog map.

### Original palette fades

The SDL desktop/browser colour conversion applies the current `VIEWPORT_MODE`
to the added atmosphere entries (32 through 255). C1718E selects the original
RGB4 fade bank at `C08510+(15-mode)*32`: each step subtracts one channel unit,
clamped at zero. The RGB8 sky/fog colours therefore subtract 17 per channel per
step. Mode 15 retains the authored colours; mode 0 makes them completely black.
Indices 0 through 31 already contain the original display owner's fade and are
passed through without a second reduction. Presentation always takes their
palette from the live PAL owner, including active/interpolated snapshots and
held scenes. Fade timing remains with the original callback.

The reduction occurs at final RGB conversion, including `--presentation-ppm`.
The atmosphere's authored palette/cache and the image's indices stay unchanged,
so repeated frames cannot accumulate dimming or leave a faded cached palette.

`fa18_native_atmosphere_fade` runs the actual original palette callback through
both directions and checks its channel rule against all sixteen ADF colours at
every level. It verifies 300 held/active, original-bitmap/extended frames and
76,800 palette results, unchanged indexed pixels and live state/clock/retained
output, and no gameplay heap violations. The previous renderer failed on the
first fade-out step: haze stayed `C2D2DB` instead of becoming `B1C1CA`.
Nine focused rendering tests pass, including the message, radar, fuel and
cockpit regressions. Chrome's actual opening-demo outputs at PAL ticks 15, 30,
45 and 110 match the desktop at all 24,168 sampled sky pixels; these include
fade levels 5, 10 and 15 and partially typed text. Browser page errors, gameplay
heap violations and SDL gameplay growth are zero. Ignored reports and captures
are under `build/fog-fade-*`.

`tools/native/gen_atmosphere.c` generates linked constant tables into ignored
CMake build storage. The defaults follow the proposal: 101 altitude rows,
64 nonuniform elevation samples, smoothstep gradients, six altitude keyframes,
32 fog levels, 64-metre distance bins, a 15-km half-visibility distance and
8-km density scale height. Generation uses floating point; runtime rendering
uses integer arithmetic and lookups. The generator accepts an optional
half-visibility distance for comparing the suggested 8/15/25/40-km profiles.
The build uses one daytime profile.

The camera adapter takes PROJECTION_ORIGIN's actual interpolated ASL position.
C3201A displays altitude as `(position >> 10) * 5 feet`, so a full world unit
is 381/256000 metres. PROJECTION_Y is already shifted by eight and must not be
used as an unscaled altitude. Fog reconstructs model-face centroids through
the inverse Q8 camera matrix and the descriptor's original coordinate scale
(`BOUND_SHIFT + 8 - difference`). CLIP_INPUT's raster-precision shift is not
physical motion. Attached-view hulls use their placement distance because
their vertices are transformed in local CAMERA_MATRIX coordinates.

Sky pixels use projected 3D rays and a precomputed inverse-length/angle lookup,
rather than a screen-vertical gradient. Terrain, map polygons, ground
descriptors and grid triangles sample fog per pixel against the sea-level
ground plane, so a large ocean polygon does not receive one flat fog colour.
Other world primitives use their centroid or projected position. The existing
renderer remains flat shaded; the fog lookup retains fractional extinction
in Q12 until choosing the nearest of the six authored colour intervals.
The ground-plane assumption follows the existing flat map, not a new terrain
height model. Sky palette positions are rounded to the nearest slot. Directional
dot-product caches and sun-strength evaluation are skipped, and any stale warm
bank bit is ignored when selecting world colours. No allocation or palette
capacity changes are needed.

## Retained dithering and directional colour implementation (disabled)

The following describes the inactive implementation. Its tables and reserved
storage are retained, but it contributes no dithering or warm pixels with the
current source switches.

Sky lookup entries retain fractional nonuniform palette positions in Q8.
A fixed 4×4 Bayer threshold rounds each pixel to its lower or upper sky slot.
Fog keeps Q12 extinction, interpolates between distance samples and mixes
adjacent authored 1/6-spaced world colours within the same material family.
This avoids dithering between duplicate results of the old nearest-colour map,
which would leave much of each fog band unchanged. The existing byte ground
buffer packs the selected step (bits 0–2, 0–6) and sun bank (bit 3), so its
capacity does not increase. Models reuse the sun bank from this same pixel,
while retaining their own distance/altitude extinction.

The directional colour follows the positive view-ray/sun dot product raised
to the eighth power from [Inigo Quilez's Better fog](https://iquilezles.org/articles/fog).
The host generator bakes that curve into 257 Q8 entries. The existing fixed
yellow circle in `draw_fixed_matrix_mark` (C2EC90) supplies the world direction
(-8192,14336,-8192), normalised to Q8 (-114,199,-114). Using that mark as the
atmosphere's sun is part of the requested visual enhancement, not recovered
original fog behaviour. Its high elevation means level ground views have a
subtle tint; rays towards the marker have a stronger warm lobe.

View setup caches the sun dot product separately for each column and row.
Pixels reuse the existing inverse-length lookup, followed by one bounded
32-bit multiply and the sun-strength lookup; there is no additional square
root, division, power, floating point or RGB blend in the pixel path. Rays
facing away skip the new multiply. All tables are linked constants.

A generated 32×32 threshold tile gives every one of its 64 sun thresholds
exactly once for each of the sixteen density thresholds. Independent ranks
keep the dithered mean colour and extinction unbiased. This also avoids a
second sun evaluation for each overlapping model or polygon. At the horizon,
sky and fully fogged terrain select the very same haze index at each pixel.
A generated eight-degree quadratic falloff fades the sky's warm contribution
above the horizon, preserving the altitude-dependent upper sky.

The pattern's phase is relative to the camera's projection centre, shared by
sky, terrain and models. It is independent of frame number, object identity,
polygon boundaries and the old 320-column edges. Holding a pose produces
identical pixels; changing aspect preserves the shared centre's pattern.
The indexed result goes through the same AGA C2P adapter unchanged.

## World and cockpit composition

Original four-plane drawing operations first update an isolated logical
material image. Their displayed result then passes through the fog lookup.
The cockpit compositor recognises transparent four-plane operations and
preserves all eight bits of the underlying atmosphere index. Instruments,
text and the fixed directional matrix mark retain original colours.
There is one world canvas, including the extended sides; no new tile passes.

## Amiga RTG display backend

The native AmigaOS backend opens an exact 320x200, 8-bit RTG screen through
Picasso96/CyberGraphX. `render/chunky.c` owns indexed live and presentation
pages. World geometry writes fogged indices as it rasterizes, then original
HUD glyphs and cached indexed panel sprites draw into the same page. Each
presentation draws the world once. There are no screen bitplanes, framebuffer
conversion or black/white HUD composition passes in this backend. Original
one-bit font/mask assets remain read-only inputs to direct pixel drawing.
`LoadRGB32` publishes all 256 palette entries before `WritePixelArray` transfers
the indexed rows. The saved Graphics Options choice enables fog; menus and
overhead maps retain their original colours. Presentation still
targets 60 Hz, with ordinary Paula audio and no hardware FPU requirement.

`FA18_COMPACT_VIDEO` reserves only 320x200 indexed buffers and omits the
desktop RGB conversion buffer. Canvas projection and clipping use the declared
height and vertical origin, so the original projection centre stays at
(159,89). Resources are reserved before gameplay; toggling fog never allocates.
`render/atmosphere.c` and `platform/aga_video.c` have no SDL, host window, VGA,
floating-point or heap dependency. They and the generated tables compile with
vbcc for 68020. An AGA screen takeover/copper backend remains unimplemented.

The direct indexed check compares 18 complete world/HUD images at six recorded
demo poses and three interpolation fractions against `native_bitmap_draw`,
the original-viewport reference compositor. It also compares 11 title, callsign
editing, graphics, mission-list and pilot-log images against the bitmap backend.
Positions, velocities, range scheduler counters and orientations match across
all 16 aircraft records at each pose. Isolated drawing leaves live game RAM,
clock and retained renderer state unchanged. Screen-bitplane access guards and
gameplay heap guards report zero violations. The focused atmosphere, live-scene,
readout and partial-bitmap checks continue to cover the desktop/reference path.
Presentation snapshots use Exec `CopyMem` on Amiga. Live rendering preserves
the original cached cockpit row limit and HUD update phase; isolated images
redraw their complete HUD without committing those changes to the live game.

A bounded 1000-tick WinUAE demo with the supplied A1200/RTG profile, 16 MiB
Fast RAM and no FPU measured 56.03 fps with fog and 59.79 fps without fog.
Both runs retain the 60 Hz target, original PAL/flight cadence and Paula audio;
their complete live RAM hashes agree, with zero heap or screen-bitplane access
violations. Indexed image hashes differ as expected with fog. Mean indexed
scene/HUD cost was 15.64 ms with fog and 5.17 ms without; RTG transfer was about
0.08 ms. World counts equal live scene captures plus isolated images.
The compact canvas occupies 503,542 bytes of Fast RAM, indexed owners reserve
1,024,280 bytes, and the run retains about 6 MB free. These are emulator measurements, not physical
accelerator performance guarantees; fog remains CPU-limited in this profile.

`native_aga_c2p` converts to eight caller-supplied planar buffers, with the
index's least significant bit in plane 0 and the leftmost pixel in the byte's
most significant bit. It handles partial bytes, clears row padding and checks
source/destination capacities and even planar strides before writing. It
performs byte-safe writes with no host-endian or CPU-alignment assumption.
Source and destination buffers must not overlap. The eventual display owner
must allocate and align DMA-visible planes in Chip RAM before gameplay;
chunky pixels, tables and CPU-only scratch can use Fast RAM. Double buffering,
DMA pointer publication and vblank switching belong to that future owner.

`native_aga_palette_packet` prepares numeric uint32_t packets for
graphics.library `LoadRGB32`: count/start header, three 32-bit channel values
per colour, and a zero terminator. Eight-bit channels are replicated into all
four bytes. A full packet uses 770 words; updating the 64 sky slots uses 194.
The sky palette cache reports changes only when its actual RGB entries change.
The eventual display owner can upload this dirty range at its chosen display
boundary. The converter and packet builder perform no OS or chipset writes.

## Allocation and verification

All generated tables are linked constants (58,077 bytes), never regenerated in
the loop. The fixed Bayer matrix adds 16 constant bytes.
On this x64 build the startup-owned atmosphere state is 31,896 bytes. Ground
fog adds 294,912 bytes to the maximum-width native output owner, which now
occupies 2,375,920 bytes. No buffers grow during view changes or window resizing.
Directional colouring adds 9,994 constant bytes and 5,632 bytes of cached
column/row sun products; it adds no pixel buffers. This storage remains reserved
while the effect is disabled, but its caches are not evaluated.
A later 320×200 backend needs 64,000 bytes for each chunky/material/fog image
and 64,000 bytes for one set of eight planar buffers. It can reserve its exact
display dimensions rather than the native maximum canvas. These figures are
for rendering resources, not a complete Amiga game memory budget.

With dithering and directional colour disabled, the focused atmosphere and
live-scene checks pass in Debug and Release. They verify phase-independent
colour selection, no warm-bank output (including stale warm bits), unchanged
live game state and instruments, deterministic composition, zero gameplay heap
violations and eight-plane round trips. The portable core also passes a strict
Clang C11 compile, and the core and generated tables compile for 68020 with
vbcc. No full suite was run. The undithered carrier preview is retained in
ignored `build/atmosphere-disabled`.

## Historical validation

The following records earlier atmosphere versions, including effects that are
now disabled. Their timings are not measurements of the current build.

Focused Release checks passed for atmosphere, live atmosphere composition,
building visibility, widescreen geometry/seams, cockpit outline, presentation
timing and spawning. The two new atmosphere checks also passed in Debug.
The full suite was not run, as requested.

The live check covers six demo poses through the city/airfield flyby at five
widths, including 320 columns. It verifies unchanged live RAM, clock, retained
renderer result, original material raster and instrument colours; repeated
images agree exactly. Actual scene images round-trip through the eight-plane
converter. Both numerical and live checks enforce allocation/buffer bounds.
The live check reports zero gameplay heap violations.

Two production runs through PAL tick 8830, with fixed timing, 30-Hz output and
32:9 aspect, produced identical complete original storage, original bitmap,
clock report, simulation counters and audio counters with atmosphere on/off.
Both emitted 5,298 presentations and reported zero gameplay allocations.
Concurrent host measurements put median render time at 3.69 ms with atmosphere
and 2.84 ms without it; these are desktop measurements, not Amiga timings.
The portable 320×200 sky benchmark measured about 0.16–0.17 ms per image on
this host. Reference and run-filled implementations produce identical pixels;
the live renderer uses the reference path because the measured difference
was negligible. Actual AGA/C2P throughput is still unmeasured.

The dithered update passed the focused core and live-scene checks in Debug and
Release, and the portable core/tables compile for 68020. A production 120-Hz
demo run through PAL tick 700 reported zero gameplay heap allocations.
Core checks
include exact 50% Bayer coverage, negative phase coordinates, fog endpoints
and protected colours, neighbouring palette bounds, shared-centre phase across
aspect ratios, identical reference/run rasters and planar round trips.
The dithered 320×200 sky benchmark measured 0.234 ms/image for the reference
loop and 0.252 ms/image for the run loop on this host. The earlier production
timings above describe the undithered version. Real Amiga throughput is still
unmeasured. Dithered previews are retained in `build/atmosphere-dither`.

The directional update passed the focused atmosphere and live-scene checks in
Debug and Release, including turn/bank/zoom cache refresh, towards/away/perpendicular
sun rays, independent dither coverage, exact horizon joins, protected colours,
deterministic widescreen output and eight-plane round trips. The core and
generated assets compile with vbcc for 68020. No full suite was run.

A paired seven-run desktop comparison used clang `-O2` and an identical
320×200 camera pose for the previous and directional renderers. Median
reference sky cost was 0.234 ms before and 0.252 ms after (+0.018 ms, about 8%).
Five paired runs of additional 320×200 poses measured:

| Camera pose | Previous sky, ms | Directional sky, ms | Added cost, ms |
| --- | ---: | ---: | ---: |
| Level | 0.226 | 0.251 | 0.025 |
| Towards sun | 0.216 | 0.297 | 0.081 |
| Away from sun | 0.241 | 0.256 | 0.015 |
| Towards sun, banked 90° | 0.214 | 0.296 | 0.082 |

The cost grows towards the sun, where the tint actually contributes. These
are desktop sky-pass measurements, not a worst-case or real Amiga timing guarantee. A
production 120-Hz demo through PAL tick 700 produced identical original storage,
original bitmap and clock reports with atmosphere on/off, with zero gameplay
heap or SDL pool requests. Proof, previews and measurements live in ignored
`build/atmosphere-sun`; actual Amiga throughput remains unmeasured.

Repeated generation of the directional tables produced the same SHA-256:
`71153EE0D2F9DEB8E58CBDBDC8CA9C8E380AC260ADCB4BF60C8516968B903B6B`.
Build evidence lives in ignored `build/atmosphere-previews` and
`build/native-cmake/native/atmosphere-scene-Release`.

Generate the sixteen low-resolution PPM previews and the sky benchmark:

```powershell
cmake --build build/native-cmake --config Release --target fa18_preview_atmosphere
New-Item -ItemType Directory -Force build/atmosphere-previews
build/native-cmake/native/Release/fa18_preview_atmosphere.exe build/atmosphere-previews
```

The preview set covers level flight from sea level to 100,000 ft, 45° bank,
up/down pitch and low/high-altitude sightlines to ground targets. The live
scene check also writes six ultrawide demo frames for visual inspection.
Four additional material/sky views cover directions towards, sideways to and
away from the sun, and towards it with a 45° bank. Their sun tint and ordered
patterns are absent while the source switches are disabled.
