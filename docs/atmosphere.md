# Indexed atmosphere and AGA compatibility

Extended window views now use a daytime sky and distance fog automatically.
The sky follows the actual camera matrix, including bank, pitch and zoom.
Its zenith darkens smoothly with ASL altitude while the horizon stays bright.
Static 4×4 ordered dithering softens the sky and fog transitions.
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
| 96–239 | 16 world colour families with nine fixed fog candidates each |
| 240 | Fixed horizon haze endpoint |
| 241–255 | Reserved; fog lookup leaves these unchanged |

Sky slot 0 and world haze have exactly the same RGB8 value. Only sky entries
change with altitude. Fog level 0 preserves the original index; level 31 maps
foggable world colours exactly to 240. Intermediate levels search the fixed
fog candidates and the unchanged source colour offline. All other indices are
identity mappings in the retained discrete reference table. The live dithered
renderer mixes neighbouring colours within each material's authored fog
family, retaining the original colour at zero fog and exact haze at full fog.
Applying fog is explicitly a world-renderer operation;
the HUD uses the same original colours without passing through the fog map.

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
renderer remains flat shaded; the dithered fog lookup retains fractional
extinction in Q12 rather than rounding it to one of the 32 reference levels.
The ground-plane assumption follows the existing flat map, not a new terrain
height model. Dithering chooses between neighbouring palette colours; it does
not add colours, apply a post-process to the instruments or require RGB blending.

Sky lookup entries retain fractional nonuniform palette positions in Q8.
A fixed 4×4 Bayer threshold rounds each pixel to its lower or upper sky slot.
Fog keeps Q12 extinction, interpolates between distance samples and mixes
adjacent authored 10%-spaced world colours within the same material family.
This avoids dithering between duplicate results of the old nearest-colour map,
which would leave much of each fog band unchanged. The existing byte ground
buffer stores the selected family step, so its capacity does not increase.

The pattern's phase is relative to the camera's projection centre, shared by
sky, terrain and models. It is independent of frame number, object identity,
polygon boundaries and the old 320-column edges. Holding a pose produces
identical pixels; changing aspect preserves the shared centre's pattern.
The indexed result goes through the same AGA C2P adapter unchanged.

Original four-plane drawing operations first update an isolated logical
material image. Their displayed result then passes through the fog lookup.
The cockpit compositor recognises transparent four-plane operations and
preserves all eight bits of the underlying atmosphere index. Instruments,
text and the fixed directional matrix mark retain original colours.
There is one world canvas, including the extended sides; no new tile passes.

## Future Amiga display backend

No Amiga application, screen takeover, copper list or OS display backend is
built yet. `render/atmosphere.c` and `platform/aga_video.c` have no SDL, host
window, VGA, floating-point or heap dependency. They compile with vbcc for
68020, as do the generated tables. Their eight-bit output supports 320×200
and 320×256 as well as the existing extended widths. The original rendering
and source bitmaps remain available for the later port.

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

All generated tables are linked constants (48,083 bytes), never regenerated in
the loop. The fixed Bayer matrix adds 16 constant bytes.
On this x64 build the startup-owned atmosphere state is 26,264 bytes. Ground
fog adds 294,912 bytes to the maximum-width native output owner, which now
occupies 2,370,288 bytes. No buffers grow during view changes or window resizing.
A later 320×200 backend needs 64,000 bytes for each chunky/material/fog image
and 64,000 bytes for one set of eight planar buffers. It can reserve its exact
display dimensions rather than the native maximum canvas. These figures are
for rendering resources, not a complete Amiga game memory budget.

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

Repeated generation of the fractional tables produced the same SHA-256:
`381B3D8533BAE7D80664ECAA7D25BAA233C77B17F4DE9B24E5E7E588CDD3FBD0`.
Build evidence lives in ignored `build/atmosphere-previews` and
`build/native-cmake/native/atmosphere-scene-Release`.

Generate the twelve required low-resolution PPM previews and the sky benchmark:

```powershell
cmake --build build/native-cmake --config Release --target fa18_preview_atmosphere
New-Item -ItemType Directory -Force build/atmosphere-previews
build/native-cmake/native/Release/fa18_preview_atmosphere.exe build/atmosphere-previews
```

The preview set covers level flight from sea level to 100,000 ft, 45° bank,
up/down pitch and low/high-altitude sightlines to ground targets. The live
scene check also writes six ultrawide demo frames for visual inspection.
