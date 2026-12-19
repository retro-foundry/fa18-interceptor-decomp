# RTG performance checks

## Prepared map packets, cockpit strokes and terrain coverage, 2026-12-19

The RTG-060 live map pass retains its stable camera inputs, visibility
limit and original packet directory across control bytes. The original
signed coordinate pairs are transformed directly into the clipping
workspace. Strictly interior segment endpoints share the original
word-sized projected coordinates with the indexed canvas while
retaining the canonical line return. The sea horizon repair uses a
short-circuit for offscreen horizons and a stepped vertical boundary
for steep slopes.

The terrain coverage stage accounts for background pixels that already
have the map bit set, compacts masked rows into intervals where possible
and publishes uniform mask words together. The cockpit reuses complete
three-character stroke positions after checking the live layout and
glyph data. Panned side fills preserve high nibbles and update changed
indexed longwords in a register-resident 68060 loop.

The native focused checks cover 60 normal/wide live map passes with
complete source-state and polygon streams, 128 interior segments with
complete source-state and line returns, 512 panned side-fill cases, 26
fresh text and numeric-reuse cases, material coverage and sea horizon
comparisons. The test executables also retain the previous storage,
raster, HUD, target and missile checks.

The following full-flight comparisons use the hash-verified patched
WinUAE executable `7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`,
320x200 indexed RTG, cycle-exact 50 MHz 68060, 16 MiB Fast RAM, 2 MiB
Chip RAM, disabled JIT and exact Paula emulation with muted host output.

| Build | Fresh world images/s | Slowest second | Longest fresh-image gap |
| --- | ---: | ---: | ---: |
| Previous qualified horizon repair | 47.08 | 23 | 61.502 ms |
| Previous unprofiled horizon repair | 42.91 | 22 | 68.031 ms |
| Combined unprofiled renderer | 44.67 | 23 | 59.775 ms |
| Combined without material coverage changes, unprofiled | 45.15 | 23 | 62.759 ms |
| Drawn-step feedback | 48.71 | 24 | 60.549 ms |
| Combined feedback, selected | **48.86** | **25** | **55.507 ms** |

The selected actual flight transfers 4,355 fresh flight images in
89.117 seconds, completes all 5,347 physics steps and retains the
corrected bitmap SHA-256
`7a738858a54fe619e18406f7415825e9a7d2e994405b3d4b10ffce1e272d32c7`
and the original missile-impact record. The lower-throughput unprofiled
material coverage variant retained the shorter worst gap, consistent
with the focus on reducing the largest flight hitches. Both full and
interval-eight 4,660-PAL-tick raw and instrumented schedules retain the
complete canonical game state with 956 equivalent relocated pointers
and their respective indexed pages.

The selected profile SHA-256 is
`66cc6b13dd6bd81760b4acd46de616c374f2ce5bbfcd4166187897460d0e302b`.
The selected executable SHA-256 is
`2423c26a49f67afda1a05e9d1d64ea9c5eda1d90a7e03b8aaf184219cb9aa58b`.
The selected full-draw workload matches the canonical state and pages
in 87.251 seconds, with a 16.276 ms mean and 35.035 ms maximum step.
The interval-eight workload matches in 48.791 seconds, with an
8.045 ms intermediate-step mean and 33.073 ms maximum step.
All five Amiga CPU/display targets cross-compile. The selected 68060
storage, indexed renderer, 192,000 RTG pixel readbacks, Paula voice
and division checks pass. Five relevant Win32 CTest checks, the
artifact-cleanup fixture and nine Python profile-tool tests pass.
The flight with 8 MiB Fast RAM reaches 48.85 fresh images/s, a low of
25 images in one second and a maximum gap of 55.435 ms. It retains
the exact corrected bitmap and missile-impact record, completes all
5,347 physics steps, reports 635,264 Fast bytes remaining and has
zero allocation violations. The 60-fresh-image target remains open.

## Rear-view sea horizon correction, 2026-12-19

The finite sea-surface packets can stop one or two original pixels before
the analytic sky boundary, leaving a thin grass-coloured fringe. The
ordinary and optimized raster paths both reproduced the artifact when
the rear view was selected after takeoff. The Amiga renderer now uses the
background's integer horizon and extends only continuous water through
one- and two-pixel gaps. The repair runs before any models or cockpit
graphics, and both indexed owners receive the same colour change.

A rear-view capture at PAL ticks 1193-1283 compared 24 identical camera,
simulation and page selections. The only material changes were 4,372
grass-to-sea pixels across horizon rows 43 and 44. The shorter
horizon scan produced byte-identical captures to the
initial repair. Fourteen level, banked and inverted synthetic material
and display comparisons also pass, including wider land gaps and
short water runs. The unfogged rear-view fringe is gone.

The measured emulator is the locally patched WinUAE executable with
SHA-256 `7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`,
using the same 320x200 indexed RTG, cycle-exact 50 MHz 68060, disabled
JIT, 16 MiB Fast RAM, 2 MiB Chip RAM and exact muted Paula configuration.

| Build | Fresh world images/s | Slowest second | Longest fresh-image gap |
| --- | ---: | ---: | ---: |
| Previous qualified build | 48.09 | 25 | 56.413 ms |
| Initial unprofiled repair | 41.65 | 22 | 64.538 ms |
| Short-span unprofiled repair | 42.91 | 22 | 68.031 ms |
| Drawn-step feedback | 47.03 | 23 | 61.523 ms |
| Combined feedback, selected | **47.08** | **23** | **61.502 ms** |
| Experimental coverage-phase repair, unprofiled | 42.68 | 22 | 63.616 ms |

The selected build transfers 4,225 fresh flight images and completes
all 5,347 physics steps. Both full 4,660-PAL-tick training schedules and
the selected full/interval-eight benchmarks match the original game
state, including 956 equivalent relocated pointer words, and their
respective corrected indexed pages. The missile-impact record is
unchanged. The all-draw benchmark takes 89.399 seconds with a
16.676 ms mean and 35.815 ms maximum. The interval-eight benchmark
takes 51.600 seconds, with an 8.588 ms intermediate-step mean
and 33.438 ms maximum.

The selected profile SHA-256 is
`ec76101ab768915c0afbd5ab809bb755ff00e35f1bba69bc2526e4c28e8a2885`.
The selected executable SHA-256 is
`6347fadf47d3bd584a64a0c3f68d199d12748514d17e8282cc13df9bb437bfff`.
All five Amiga targets cross-compile. The native storage, indexed, RTG
video, voice and division checks pass. All five relevant Win32 CTest
checks, the artifact-cleanup fixture and nine profile-tool tests pass.
The 8 MiB Fast RAM flight reaches 47.07 fresh images/s, 23 images in
its slowest second and the same 61.502 ms maximum gap. It completes all
5,347 physics steps with the corrected bitmap, unchanged missile-impact
record, 663,264 Fast bytes remaining and zero allocation violations.
The correction incurs some frame time and the 60-fresh-image target
remains open.

## Complete-flight 68060 feedback and compact geometry, 2026-12-19

The live RTG-060 canvas retains twice as many geometry preparations while
leaving the unused clipped tuples and edge DDAs out of its private cache.
Front-facing polygons project directly from their shifted inputs. The
source clipper keeps its non-crossing stages and root count in registers
and publishes the original uniform-stage tuples without touching their
padding. Canonical suppressed polygons retain the source bounds and
plane fields without entering the redundant raster preparation. Record
models reuse their local rotation when the hull, bound and input are
unchanged and the camera moves.

The instrumented GCC countdown loop previously stored the correct
missile maneuver timer but tested a different register when deciding
whether to clear the record. A single signed remaining value now supplies
both the stored word and the comparison. The unassisted 3,500-tick
diagnostic retains the active missile and matches the complete reference
state and indexed pages through the previously divergent event.

Both full 4,660-PAL-tick unassisted training schedules now match their
respective complete game states and indexed pages, including all 5,347
physics steps and 956 equivalent relocated pointer words. This permits
feedback from the late-flight terrain and missile workloads.

The locally patched WinUAE executable has SHA-256
`7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`.
The test uses the 320x200 indexed display, 50 MHz 68060, cycle-exact CPU
and memory, disabled JIT, 16 MiB Fast RAM and 2 MiB Chip RAM, with exact
Paula emulation and muted host output.

| Build | Fresh world images/s | Slowest second | Longest fresh-image gap |
| --- | ---: | ---: | ---: |
| Previous qualified feedback | 46.82 | 24 | 57.982 ms |
| New unprofiled core | 44.04 | 22 | 62.804 ms |
| Full-route drawn-step feedback | 48.02 | 24 | 60.700 ms |
| Full-route combined feedback | **48.09** | **25** | **56.413 ms** |

The selected combined feedback transfers 4,298 fresh images, completes
every simulation step and retains the final indexed bitmap and
missile-impact record. The all-draw fixed workload takes 86.971 seconds
with a 16.223 ms mean and 34.627 ms maximum drawn step. The interval-eight
workload takes 51.277 seconds with an 8.583 ms mean intermediate step and
32.399 ms maximum. Both preserve the full reference game state and
indexed pages.

The new target checks pass 1,024 uniform source-state and padding
comparisons, 256 retained local-rotation/invalidation comparisons, and
48 complete canonical polygon state and indexed-page comparisons. The
earlier 8,098 clipping streams, projection/classification checks, HUD,
RTG video, voice and division checks also pass. All five Amiga targets
cross-compile. The five relevant Win32 CTest checks, their cleanup
fixture and all nine profile-tool unit tests pass.

Selected feedback SHA-256
`ca874c5dae0885ac030c48ccc69cab776e273291edaea09defa98ab1942ca18d`.
Selected RTG-060 executable SHA-256
`dd5ed8bb81c4dc4bd2c190fe4d55edb33b5c01beb662a8bbf05d1d342f8eec25`.

The 8 MiB Fast RAM run reaches 48.07 fresh images/s, 25 in its slowest
second and a 56.175 ms maximum gap. The final indexed bitmap and impact
record match, with all 5,347 simulation steps complete, 670,416 Fast bytes
remaining and zero allocation violations.

The sustained 60-fresh-image target and approximately 1 ms typical HUD
target remain open.

## Streamed 68060 clipping and cockpit updates, 2026-12-19

The RTG-060 core uses register-resident assembly for bounded four-plane
source clipping, compact projection publication, general map row
crossings and large uniform dual-page fills. The source clipping oracle
compares 8,098 non-faulting streams, including wrapped signed words and
left shifts through 63. The unshifted classification and whole/fractional
projection checks each cover 4,096 cases.

The cockpit uses word-sized division for the original tape arithmetic,
six-digit packed BCD updates, cached sweep and range-point positions,
batched fresh text and dirty threat-light squares. The target checks
cover 32,768 BCD add/subtract operations, 20 signed-pan threat-light
cases, 12 fresh text cases, and the original range-point boundaries and
terminator. The earlier indexed glyph, line and signed-pan checks pass.

The dedicated Paula timer port permits an inexpensive cooperative poll
while its request is armed and its reply list is empty. The target
oracle covers empty, ready, overdue and rebinding cases. RTG presentation
retains the loaded palette when its colours are unchanged, and the
driver test verifies 192,000 pixels and a retained-palette call. The
scripted voice and native arithmetic checks also pass.

The full 4,660-PAL-tick flight uses 320x200 indexed RTG with a 50 MHz
68060, cycle-exact CPU and memory, JIT disabled, 16 MiB motherboard Fast
RAM, 2 MiB Chip RAM and exact Paula emulation with host sound muted.
The locally patched WinUAE executable has SHA-256
`7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`.

| Build | Fresh world images/s | Slowest second | Longest fresh-image gap |
| --- | ---: | ---: | ---: |
| Previous qualified feedback | 43.60 | 23 | 63.158 ms |
| New unprofiled core | 42.39 | 22 | 63.536 ms |
| New full-schedule feedback | 46.65 | 23 | 61.568 ms |
| New combined feedback | **46.82** | **24** | **57.982 ms** |

The combined feedback build transfers 4,215 fresh images and completes
all 5,347 simulation steps. Both feedback builds retain the final
indexed bitmap and the exact missile-impact record. The full and
interval-eight fixed workloads retain their complete indexed pages and
game state (956 equivalent relocated pointer words). The selected full
schedule takes 89.287 seconds, with a 16.655 ms mean and 35.902 ms maximum
drawn step. The interval-eight workload takes 52.971 seconds, with
8.884 ms mean intermediate-step time and 33.572 ms maximum.

The two 3,500-PAL-tick assisted training captures match their respective
reference states and pixels, with 948 relocated pointer words and 3,955
physics steps. The earlier 4,660-tick instrumented assisted capture
diverged in late record state and pixels. Its counters were discarded.

The selected profile SHA-256 is
`05f00a4c42b451c0ff32f48fabc082067dbda3e454115236b20ee64124bf03c2`.
The selected executable SHA-256 is
`287c06245c887da0de0f32fef69fb7c4bd845ccd78efb846c243f0654aba0238`.

In the unprofiled diagnostic cockpit runs, the phase covering PAL ticks
4,000 through 4,499 has a mean visible-panel update of 2.181 ms
(previous 2.281 ms), with threat-light time reduced from 0.151 to
0.072 ms. Both runs retain the full reference state and indexed pages.
The maximum panel update in that interval is 8.815 ms. Further work
remains on panel redraw peaks and the 1 ms typical cockpit target.

An experimental indexed representation combined the source material and
visible colour in the two nibbles of each pixel. It completed the same
flight at 39.38 fresh images/s, with a 22-image minimum second and
78.598 ms maximum gap, despite 3,628 packed publications and six early
unpackings. The production build retains the established independent
indexed and material pages.

With 8 MiB Fast RAM, the same executable reaches 46.83 fresh images/s,
24 in the slowest second and a 57.837 ms longest gap. It completes all
5,347 steps with the same final bitmap and missile-impact record,
484,832 free Fast bytes and zero allocation violations.

All five Amiga targets cross-compile. The native storage, indexed,
RTG video, voice and division checks pass. Five relevant Win32 CTest
checks, their artifact-cleanup fixture and nine profile-tool unit
tests pass. The sustained 60-fresh-image target remains open.

## General terrain scanning and signed cockpit pans, 2026-12-18

The deferred map renderer walks each directed edge once for nonmonotone
faces, then merges their sorted row crossings. Up to eight crossings fit
the private row list; larger sets retain the original row walker with its
edge state intact. The 68060 assembly kernel handles empty, full and
overlapping single-interval rows in registers. Disjoint and complex rows
retain the shared merge code. The native storage check covers 1,024
directed row sets, overflow fallbacks and clipped/overlapping material spans.

Fresh complete-colour HUD strokes use a bounded register-resident
Bresenham walk for diagonal as well as horizontal and vertical lines.
The indexed checks cover 1,024 line walks, 2,048 fresh/retained glyph
cases, and 123 panned message-cell cases.

The cockpit mark now interprets its horizontal pan as a signed word.
In the final 600-step HUD sampling interval the old cache rejected 457
panned draws for its origin check. The corrected draw reuses the mark
544 times, with 50 picture updates and six redraw-gate declines. Its ten
signed-pan tests compare the complete source banks and indexed/material
pages for initial and retained empty/filled marks. The sampled mark mean
falls from 0.744 to 0.221 ms. The full HUD mean falls from 2.519 to
2.022 ms in that interval, and the interval-eight HUD mean is 1.392 ms.

The unprofiled 4,660-PAL-tick all-draw core takes 103.784 seconds,
19.362 ms per world (previous 20.716 ms), with maximum 39.856 ms.
The interval-eight core takes 60.374 seconds with mean intermediate
step 10.079 ms and maximum 37.552 ms. Both states and indexed pages
match their original references after 956 address relocations.
The actual unprofiled 60 Hz flight achieves 38.48 fresh images/s, a
21-image minimum second and a 66.705 ms maximum gap.

Both checked 3,500-PAL-tick assisted training runs preserve their
complete game state (948 address relocations), 3,955 physics steps
and their respective indexed pages. The full-only feedback produces
43.60 fresh images/s, a 22-image minimum second and a 63.281 ms
maximum gap. The selected combined feedback produces **43.60 fresh
images/s**, **23 fresh images in the slowest second**, and a
**63.158 ms maximum gap**. Both complete all 5,347 flight steps,
retain the exact final indexed image and missile-impact record,
and have zero allocation violations.

The selected profile SHA-256 is
`5a82afdc4d11bc3a8bc36384fb070b76ddd2b17ecf99341ae34191e2ecef8c58`.
The selected executable SHA-256 is
`97703a71e4b78d8dbd46dbb91058aa0dff35b7e816d89dc61d0b5719500ee5eb`.

The selected all-draw core takes 94.972 seconds, 17.717 ms per
world and a maximum of 37.459 ms. The interval-eight core takes
54.478 seconds, with mean intermediate-step time 9.056 ms and
maximum 35.109 ms. Both states and complete indexed pages match.
The selected build passes the native storage and indexed rendering
checks. All five Amiga targets compile from this source.

With 8 MiB Fast RAM, the selected executable completes the same
4,660-PAL-tick flight at 43.62 fresh images/s, with a 22-image minimum
second and a 63.045 ms maximum gap. It retains all 5,347 simulation
steps and the final bitmap, with 498,440 free Fast bytes and zero
allocation violations. The preceding combined-profile build also
completed the entire 8 MiB flight at 40.17 fresh images/s with 501,888
free Fast bytes.

Two instruction-cache compaction experiments gave 34.81 and 33.77
fresh images/s on the same unprofiled route. A precoloured mask
expansion table gave 38.18 images/s with approximately 14 KiB of
additional static data. These experiments retain their diagnostic
captures; the production source uses the measured faster paths.

The sustained 60-fresh-image target remains open.

## One-dot mask edges and mixed-schedule feedback, 2026-12-18

The 68k one-dot CPU mask kernel uses a byte bit-toggle and a register-resident
word Bresenham walk. Both directions, clipped rows and horizontal edges
retain the original exact coverage. The map can trim already covered leading
and trailing rows when its complete geometry is not being cached. It retains
the directed edge phase of every remaining row. The target storage oracles
pass 2,048 one-dot edge cases and the complex terrain coverage/trim checks.

The unprofiled 4,660-PAL-tick all-draw and interval-eight runs retain both
complete source banks and indexed pages. The all-draw mean is 20.716 ms
(previous 20.741 ms), the maximum is 42.177 ms (previous 41.803 ms), and
the interval-eight run takes 61.658 seconds. The matched actual flight
measures 35.24 fresh images/s, with 18 in the slowest second and a 70.445 ms
maximum gap. The prior unprofiled build measures 35.13 fresh images/s and
19 in the slowest second.

New target feedback uses two independently checked 3,500-PAL-tick assisted
captures: 3,965 full world draws and 505 interval-eight world draws, both
with 3,955 physics steps, matching complete state (948 relocated words)
and their corresponding indexed pages. A longer unassisted instrumented
capture diverged around an object release at PAL tick 3,476. Ordinary GCC
and LTO long-flight traces match, so the divergent training data is excluded.

The full-draw-only feedback measures 40.02 fresh images/s, a 19-image
minimum second and a 66.271 ms maximum gap. The selected combined feedback
measures **40.17 fresh images/s**, 3,725 complete transferred world images,
a **20-image minimum second** and a **65.958 ms maximum gap**. Both preserve
all 5,347 simulation steps, the final indexed bitmap and missile-impact
record. The previous qualified profiled build measured 37.93 fresh images/s,
a 17-image minimum second and a 73.598 ms maximum gap.

The selected 183-unit profile SHA-256 is
`25368bad77e02aa3444c2328f8d77b0fd85b1bd978ead7ec2472d2e11d1b9877`.
Its 4,660-PAL-tick all-draw core takes 101.989 seconds, 19.027 ms per
world, with maximum 39.646 ms. The interval-eight core takes 55.970 seconds
with mean intermediate-step time 9.185 ms and maximum 38.775 ms. Both
complete source banks (956 equivalent relocated words) and indexed pages
match the unprofiled reference. The selected executable SHA-256 is
`1d04abc21fcd57237d218a4a1340755820bf7599915d9b31c9932dfd37d1c0bf`.
The sustained 60-fresh-image target remains open.

## Word-wide complex terrain coverage, 2026-12-18

Complex map rows use ten aligned coverage longs. Repeated spans merge their
whole words directly, and a complete covered rectangle no longer requires a
new edge scan even when its rows have multiple disjoint intervals. At
publication the native 68k loop expands each coverage byte into two indexed
longwords and writes both scene owners together. Background transitions,
unusual destination alignment and single-owner synchronization retain their
exact pixel rules.

The storage oracle exercises all 256 coverage bytes with single and dual
owners, all background transition phases, odd destination alignment and
cross-word spans. Both complete fixed flights retain the source state and
indexed pages (956 equivalent relocated words). The all-draw time falls
from 118.033 to 111.169 seconds, its mean from 22.022 to 20.741 ms, and its
maximum from 52.724 to 41.803 ms. The interval-eight run takes 61.697
seconds versus 62.548 seconds, with a maximum of 40.788 ms.

The matched actual 60 Hz flight transfers 3,325 fresh images at 35.13 FPS
and completes all 5,347 simulation steps with the same final bitmap. The
slowest second rises from 16 to 19 fresh images, and the longest gap falls
from 77.595 to 70.391 ms. These are unprofiled builds. The previous checked
feedback build remains faster on average at 37.93 FPS.

The preceding message-cell and compact-row iteration also completes the
matched 3,500-PAL-tick HUD diagnostics with exact source state and pages.
The sampled HUD means for ticks 2,000 through 3,499 are 2.024, 2.010 and
2.528 ms in three 500-tick intervals, and 1.404, 1.372 and 1.901 ms in the
interval-eight workload. The full and interval-eight cores take 74.644 and
41.691 seconds respectively.

## Indexed message cells and compact map row coverage, 2026-12-18

The ordinary and whole-word-panned message line publishes its three colour
components in one cell pass while retaining its source text result. Discarded
model rasters retain the exact row-coverage decision without rebuilding an
unused edge mask. The terrain retains single and full row intervals in one
long and ignores polygons whose bounded rectangle is already covered. Signed
word clipping uses a native packed division with the original rounding rule.

The target checks pass 123 message colour/clipping cases, 8,192 signed
rounding cases, 4,096 discarded-model row cases and the preceding indexed
and material oracles. Both complete 4,660-PAL-tick fixed schedules match the
previous source state (956 equivalent relocated words) and indexed pages.
The all-draw core takes 118.033 seconds versus 118.822 seconds. The mean
falls from 22.169 to 22.022 ms, the maximum from 53.162 to 52.724 ms, and
the interval-eight workload from 63.495 to 62.548 seconds.

The actual unprofiled 60 Hz flight completes all 5,347 simulation steps,
transfers 3,260 fresh images at 33.68 FPS and retains the previous final
bitmap. The preceding unprofiled build measured 33.04 FPS. The slowest
complete second remains 16 fresh images and the longest gap is 77.595 ms.
The previously qualified profile remains the fastest tested playable build.

## Model transforms, map edge reuse and cockpit arithmetic, 2026-12-18

The shared native XYZ transform handles the explicit model-command points
and the remaining model hull work. Checked independent record ranges admit
bulk local and view transforms on a cache miss. The map's fractional
projection supplies the exact canonical whole quotients for wholly visible
faces. Adjacent terrain polygons retain their directed edge division; a
reversed edge derives its quotient and remainder from that exact result.
One-use map clipping keys no longer displace useful retained preparations.
Small accumulator resets use the existing hash table, while zero increments
retain their fractional remainder. Cockpit BCD conversion uses exact digit
pairs, including the original wrapping upper nibble. Sparse HUD strokes
and fresh artwork copies unroll their native indexed writes.

The target checks pass 512 ground/map/XYZ transform cases, 8,192 packed
and unpacked BCD values, 4,096 directed edge memo cases and the previous
material, clipping, DDA and horizon checks. The host simulation test
passes the small-range and zero-increment checks, including the existing
ten-minute travel, countdown and response cases. Both 4,660-PAL-tick
unassisted fixed schedules retain complete source state and indexed pages
(956 equivalent relocated words). The all-draw mean improves from
22.567 to 22.169 ms, with the maximum falling from 57.218 to 53.162 ms.
The interval-eight workload takes 63.495 seconds versus 64.454 seconds.

The matched unprofiled actual 60 Hz flight measures 33.04 fresh images/s
versus 32.70 for the preceding unprofiled terrain build, with the same
5,347 simulation steps and final bitmap. The minimum remains 16 and the
longest fresh gap falls from 80.049 to 75.754 ms. The previous profiled
renderer measures 37.93 fresh images/s. Longer target feedback will
include the late flight and discarded intermediate raster paths.

## Exact terrain spans and source clipping, 2026-12-18

The compact deferred material pass retains up to two disjoint row intervals
before falling back to bit coverage. Multi-crossing map polygons can retain
the same deferred coverage. At the complete material publication boundary
both indexed owners receive their final spans directly. Early observers,
different bindings, unusual alignment and fog keep their checked paths.

On an uncached moving map polygon, each monotone edge now has its own
register-resident 68k quotient/remainder walk. Its two clipped row lists
feed the original even-odd coverage rule. The compact horizon advances an
exact floor quotient and remainder down the screen, preserving the
height-zero ground boundary and the audio checkpoints. The canonical
source polygon keeps the original first/last vertex, flags, scratch,
carry and projection semantics. Uniform plane classifications omit the
streaming crossing walk, and an assembly projection retains DIVS.W's
original result and partial output on rejection. During an already
discarded intermediate raster, the scene's unused host terrain scan is
omitted while its complete canonical clipping and simulation still run.

The reviewed 50 MHz 68060 target differential checks pass 2,560 uniform
clipping cases, 4,096 projection cases, 4,096 varied directed DDA edges,
204,800 exact horizon boundaries and the material interval, alias and
synchronization oracle. The matched 3,500-PAL-tick all-draw workload falls
from 78.708 to 74.759 seconds. The interval-eight workload falls from
49.545 to 42.207 seconds. Both retain the same indexed pages and complete
game state, including 948 equivalent relocated pointer words.

The matched unprofiled 4,660-PAL-tick flight at 60 Hz improves from
28.68 to 32.70 fresh images/s, with 2,855 versus 3,199 transferred flight
images, all 5,347 simulation steps and the same final bitmap. The slowest
complete second improves from 15 to 16 images. The longest gap changes
from 77.327 to 80.049 ms.

The checked 183-unit GCC feedback has SHA-256
`8fc647af7c77512bb6b48ae667a5bba69f59c65f9e4be74084f409b5cb5765df`.
The profiled all-draw core completes in 68.035 seconds, 17.143 ms per
drawn world, versus the previous 73.017 seconds and 18.399 ms. Its
maximum falls from 43.173 to 41.138 ms. Complete source state and indexed
pages match. The 60 Hz actual flight improves from 32.81 to 37.93 fresh
images/s (3,610 transferred images), preserves all 5,347 steps and the
same final bitmap and missile-impact record. The slowest complete second
contains 17 fresh images and the longest gap is 73.598 ms.
The RTG pixel check passes all 192,000 readbacks. On 8 MiB Fast RAM the
600-tick, 50 Hz test completes all 396 flight steps with zero discarded
worlds, 49.97 fresh images/s, the previous bitmap and 528,904 free Fast bytes.

## Fused cockpit masks and panned HUD strokes, 2026-12-18

The moving instrument mark combines its original clear mask and polygon
coverage in one indexed pass. The bar renderer prepares its component
masks once for all rows. Batched tape ticks, neighbouring pixels and the
cached frame and instrument mark now support full-word cockpit panning.
The 3,500-tick matched reviewed WinUAE diagnostics retain both complete
indexed pages and the complete game state (948 equivalent relocated
words). The sampled HUD mean is 2.073, 2.056 and 2.579 ms over the three
cockpit-heavy 500-tick intervals from PAL tick 2,000 to 3,499.
With every eighth world drawn, those means are 1.444, 1.407 and
1.943 ms. The all-draw diagnostic takes 78.808 seconds and the
interval-eight diagnostic takes 49.088 seconds. The latter retains
1,837 of 2,004 eligible mark updates.

## Cached HUD strokes and fresh indexed artwork, 2026-12-18

This iteration uses the newer local reviewed WinUAE 6.1 executable, SHA-256
`7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`.
Its 68060 cache conflict, writeback, unaligned access and cache-flush probes
pass. The cache-only timing probe reports 28,496, 14,246 and 9,467 EClock
ticks at 25, 50 and 75 MHz respectively. The F/A-18 comparisons use the
same executable and cycle-exact 50 MHz 68060 configuration, 16 MiB Fast RAM,
2 MiB Chip RAM, exact Paula audio with muted host output, and no JIT.

The completed unfogged terrain background establishes four-bit material
indices in the fresh world area. Full-component HUD strokes may write their
covered pixels directly there, with the earlier checked material-preserving
path retained elsewhere. The original five-row glyph masks and targeting
ring offsets are cached, and the original fixed HUD frame's Bresenham
positions are batched by stroke. Assembly writes each covered indexed pixel
to the two Fast RAM owners. The front panel's original union mask contains
one contiguous interval on each of its twelve rows, so its covered artwork
can be copied directly after a new world draw. The moving mark retains only
the rows it actually touches, using an unrolled 68k equality loop.

| PAL tick interval | Reviewed baseline HUD mean | Reviewed candidate HUD mean | Candidate, draw every eighth step |
|---|---:|---:|---:|
| 1,000–1,499 | 0.889 ms | 0.651 ms | 0.535 ms |
| 1,500–1,999 | 3.018 ms | 1.737 ms | 1.286 ms |
| 2,000–2,499 | 4.262 ms | 2.282 ms | 1.629 ms |
| 2,500–2,999 | 4.411 ms | 2.257 ms | 1.582 ms |
| 3,000–3,499 | 4.369 ms | 2.948 ms | 2.158 ms |

In the 2,500–2,999 interval the sampled panel artwork drops from 0.802 to
0.268 ms, fixed HUD marks from 0.672 to 0.150 ms, flight tapes from 0.837
to 0.535 ms, and targeting variation from 0.543 to 0.140 ms. The small
instrument mark reuses 1,837 of 2,004 eligible updates. The instrumented
all-draw comparison improves from 83.624 to 79.409 seconds. The candidate's
ordinary uninstrumented 3,500-tick reference takes 78.708 seconds. Both the
all-draw and interval-eight comparisons retain the previous indexed pages
and complete state, including 948 equivalent relocated pointer words.
The focused indexed check adds 2,048 fresh/retained glyph cases and a
sparse shape, including shaded display bytes and nonzero retained material
high bits. The diagnostic also checks the fresh material invariant during
the flight sample.
The checked 183-unit GCC feedback from the reviewed executable has SHA-256
`9da1646b59673a7f628221713a2407dc1efdb83a2f03c6cb5491645aaececb2e`.

The optimized all-draw workload completes in 73.017 seconds, with the same
3,965 worlds, indexed pages and complete state. On the reviewed emulator
the 4,660-PAL-tick 60 Hz flight improves from 30.76 to 32.81 fresh images/s.
All 5,347 simulation steps and the final bitmap and impact record match.
The slowest complete second improves from 15 to 16 images; the longest gap
falls from 75.632 to 69.843 ms. At a 50 Hz simulation/presentation cadence,
the current build produces 37.49 fresh images/s, retains all 4,456 flight
steps and the previous missile-impact bitmap, and has a slowest complete
second of 16 images. The target indexed and RTG readback checks pass.
The 8 MiB Fast RAM, 600-tick check completes at 49.67 fresh images/s with
547,520 free Fast bytes, all 396 simulation steps and the previous bitmap.

## Cockpit raster costs, 2026-12-18

An instrumented 3,500-PAL-tick assisted 60 Hz benchmark on the cycle-exact
50 MHz 68060 measures the complete HUD on every flight step and individual
cockpit routines on every eighth eligible step. The reference and candidate
use the same unprofiled GCC/LTO core configuration. The timing instrumentation
adds timer reads and a small amount of bookkeeping to sampled steps.

| PAL tick interval | Previous HUD mean | Dirty HUD mean | Dirty HUD, draw every eighth step |
|---|---:|---:|---:|
| 1,000–1,499 | 1.514 ms | 0.891 ms | 0.599 ms |
| 1,500–1,999 | 4.138 ms | 3.015 ms | 1.602 ms |
| 2,000–2,499 | 6.543 ms | 4.260 ms | 2.101 ms |
| 2,500–2,999 | 6.769 ms | 4.410 ms | 2.176 ms |
| 3,000–3,499 | 6.625 ms | 4.374 ms | 2.423 ms |

The C30752 cockpit frame's side fills now combine four indexed components in
one pass. In the first 1,000 PAL ticks the slow cockpit transition's complete
HUD maximum falls from 52.490 to 4.827 ms. The stationary frame's vertical
lines use a constant-stride walk, and the C345A0 targeting ring batches its
original mirrored points into indexed offsets. The C309B6 panel overlay folds
opaque runs together and uses a 68k longword loop after a fresh world draw.
Stable discarded worlds omit pure text, line, ring and panel raster work
within the original 145-row viewport.

The C3003A moving instrument mark caches the scaled polygon and its small
per-page material and display region. A match requires the same geometry,
identical region bytes and a clear polygon scratch mask. Its source polygon
bounds and fixed mark's final state are still prepared. In the longer sample,
1,656 of 2,004 eligible marker updates reuse the existing pixels. The
2,500–2,999 tick interval's sampled mark time falls from 0.947 to 0.428 ms.

The normal unprofiled all-draw benchmark improves from 89.274 to 83.170 s.
The instrumented interval-eight candidate takes 50.647 s, compared with the
previous uninstrumented interval-eight workload's 59.357 s. Both fixed image
schedules retain identical indexed page hashes and equivalent complete game
state, with 948 relocated pointer words. The arithmetic and indexed checks
pass. The new checked 183-unit GCC feedback has SHA-256
`45ed3ae024a158b242eb6d38ce4820cb66cc414bbae7639b98dc811aeb6c1bf0`.

With that feedback, the all-draw benchmark takes 77.139 s versus 81.830 s
previously, with the same complete state and indexed pages. The focused
indexed, storage and RTG pixel-readback checks pass on the target.

In the matched ordinary-Paula, non-JIT 50 MHz 68060 flights, the first 1,000
PAL ticks at 60 Hz improve from 36.97 to 41.80 fresh world images/s. The
slowest complete second improves from 26 to 30 images and the longest
fresh-image gap falls from 109.824 to 41.358 ms. The 4,660-tick 50 Hz flight
improves from 31.32 to 35.70 fresh images/s with the same 4,456 complete
simulation steps and identical missile-impact bitmap and record. The
slowest complete second remains at 15 images (PAL tick 3973), while the
longest gap falls from 129.183 to 69.503 ms (PAL tick 3803).
The 600-tick 50 Hz check with 8 MiB Fast RAM completes with 49.51 fresh
images/s, a slowest complete second of 47, and 562,520 free Fast bytes.
It retains all 396 simulation steps and the previous bitmap without heap
violations.

## Cockpit-heavy flight and dirty indexed rendering, 2026-12-18

The first 1,000 PAL ticks include relatively little cockpit work. A longer
assisted demo sample exercises the instruments and terrain in subsequent
scenes. The active-flight profiler now reports the least number of fresh
images in a complete second and the longest gap between fresh images.

The terrain union accepts already-clipped row coordinates, admits recurring
fractional geometry to its cache, and saturates terrain edges wholly outside
the visible sample centres. Opposite constant edges can record complete
row bands. The indexed renderer uses a checked page-component lookup and
bounded line walks. Four-component cockpit glyphs compose in a single pass,
preserving uncovered display pixels and upper material bits. Clean pixel
groups and unchanged artwork blocks avoid writes to the indexed owners.

The matched 3,500-PAL-tick, 3,965-world all-draw benchmark improves from
92.070 to 88.849 seconds after the dirty cockpit changes. Its indexed pages
and complete state match after 948 address relocations. The focused 68060
indexed check passes all 64,000 component addresses, 65,535 nonempty masks,
512 line walks and 512 dirty colour-glyph cases.

The refreshed 3,500-tick target feedback has SHA-256
`00be2064011fa16a682c6f00dd0bc5b70a012d73f4a27427a18e340a878d3e00`.
The optimized all-draw workload takes 81.701 seconds with the same
complete state and indexed pages. The target arithmetic, storage and RTG
pixel-readback checks also pass.
The matched 50 MHz cycle-exact, Paula-active flight retains 45.59 fresh
images/s over 1,000 PAL ticks and improves from 26.62 to 30.78 over 4,660
ticks. The longer flight retains all 4,456 simulation steps and the previous
missile-impact bitmap. Its slowest complete second contains 15 images
(PAL tick 3864), and its longest fresh-image gap is 133.481 ms
(PAL tick 4324). At a 60 Hz service cadence the first 1,000 ticks measure
36.92 fresh images/s with all 955 simulation steps.

Timer reply polling now checks the dedicated port before entering Exec. The
matched longer flight improves to 30.93 fresh images/s, and the shorter 60 Hz
flight to 37.30. During suppressed world draws, the stable cockpit can also
omit HUD raster operations wholly inside the first 128 rows, which the next
fresh world repaints. The persistent panel and cockpit transitions retain
their existing update paths. The 68060 wide raster-product path uses two
normalized 16-bit quotient digits, avoiding the bit-serial wide division.

The 3,500-tick interval-eight benchmark takes 59.357 seconds compared with
60.630 before these changes. Both runs retain 3,955 simulation steps,
505 world draws and equivalent complete game state. Discarded HUD pixels
can differ between rasterizations. The all-draw reference retains identical
indexed pages and complete state. The new checked 183-unit GCC feedback
has SHA-256 `daf64ba707e77a96073e1ed8cb169fe681a84b5bc7d5d548b9e4c743f1e97c49`.
The optimized all-draw workload takes 81.830 seconds, compared with 81.701
previously. The arithmetic, indexed, storage and RTG readback checks pass.

On the same 50 MHz cycle-exact 68060 the longer 50 Hz flight now produces
31.32 fresh images/s with all 4,456 simulation steps, the same missile-impact
bitmap and the same impact record. The slowest complete second still has 15
fresh images (PAL tick 3901), with a longest gap of 129.183 ms (PAL tick 3511).
The early 60 Hz workload produces 36.97 fresh images/s, slightly below the
timer-only result of 37.30, with the same 955 simulation steps and bitmap.
The same executable also completes the 600-tick check with 8 MiB Fast RAM,
retaining 581,904 free Fast bytes and reporting no heap violations.

## Missile impacts and smoke, 2026-12-18

The corrected effect renderer fills unfogged smoke circles through contiguous
indexed spans and skips pixel work during suppressed drawing. The original
circle radius arithmetic, fragment clipping and source-cadence impact sound
are covered by the focused effects check.

The refreshed 183-unit GCC 15.2.0 RTG-060 profile has SHA-256
`14322d207e943bf1f2d12ab97440c525797c6aa055ee76ac5d2b44761d609af1`.
The reference, trainer and optimized benchmark have identical indexed pages
and equivalent complete 1 MiB states after the same 948 address relocations.
The optimized 965-world all-draw workload takes 16.672 seconds.

Using the same locally fixed WinUAE 6.1 profile described below, the
1,000-PAL-tick flight retains 45.63 fresh images/s, 728 presented flight images,
796 complete simulation steps and the previous final bitmap hash. The
4,660-tick flight reaches the first missile impact at source update 642,
with the original target expiry timer of 9 (previous build: 8), history
count 6, history length 4, type `0x12` and status
`0x42`. All 4,456 flight simulation steps complete with exact Paula
emulation and zero allocation violations. Its broader scene workload averages
26.62 fresh world images/s in both the previous and corrected builds.

The RTG-060 arithmetic, storage and driver pixel-readback checks pass.
All five Amiga targets build with the corrected renderer.

## Prepared renderer and checked RTG-060 feedback, 2026-12-18

The shared GCC fast core previously enabled deferred terrain material drawing
and whole-glyph cockpit rendering through RTG-040-only call sites. Using these
paths on the 020, 060 and AGA targets removes substantial redundant work.
Polygon geometry and canonical clipping caches now each retain 512 entries,
the record transform cache copies independent ranges in bulk, and suppressed
lines use the same exact visible-range calculation as drawn lines.

The matched 50 MHz 68060 RTG tests use 320x200 indexed rendering, 50 Hz PAL
simulation and presentation, CPU/memory cycle-exact emulation, caches enabled,
JIT disabled, 16 MiB Fast RAM, 2 MiB Chip RAM and exact Paula audio with muted
host output. The locally fixed WinUAE 6.1 executable has SHA-256
`e6df7263669932ba4a2fe7e37ac37ce50f93b88cd6eff7dd371e93511441f7c7`.
The previous assembly build measures 24.85 fresh images/s in the 600-tick
flight on this executable, compared with 24.86 on WinUAE 5.3.1.

| 1,000-tick flight | Fresh images/s | Fresh images | Complete flight steps |
| --- | ---: | ---: | ---: |
| Previous assembly build | 23.62 | 424 | 796 |
| Prepared renderer and expanded caches | 39.75 | 636 | 796 |
| Checked GCC target feedback | 45.63 | 728 | 796 |

The final flight bitmap remains
`8b2e3ebad80680f9016a9b19c0978f54c8bc36f6e00b7f2622625a2792d87df5`.
At 45.63 fresh images/s the profiled build is approximately 93% faster than
the preceding assembly build. It completes the simulation at 50 Hz and
reduces skipped intermediate flight rasters from 372 to 68.
The checked profile reduces the deterministic all-draw core from 18.310 to
16.686 seconds at 709,379 EClock ticks/s, with a mean drawn step of 17.224 ms.
The interval-eight test takes 12.578 seconds and retains the previous complete
indexed-page hash. The final profiled core's complete 1 MiB state dump matches
the training reference after the same 948 word relocations, yielding
`0fe30094bb62c162ff74b12de9fd4034d726f5629d3c90c588a9cba239d0af73`.

The new `tools/native/profiles/rtg060-demo-arcs.json.gz` contains GCC 15.2.0
target feedback for 183 source units. Training processes the 1,200-call,
1,000-PAL-tick deterministic demo, with 955 flight steps and 965 world draws.
The complete 1 MiB state dumps differ only at 948 address words pointing to
identical offsets in the relocated source or low buffer bank. Every other
byte matches, and the complete indexed page hash is unchanged. The profile
import reproduces the same dataset SHA-256
`00222867b0b3fda90affb646766649c257ce963ca23f998d20475e9575a0fd8d`.
The source and CFG checks remain mandatory when compiling with this profile.

The generic 020 RTG executable passes its arithmetic and storage checks and
completes the 600-tick demo at 49.87 fresh images/s in maximum-speed emulation,
JIT disabled, with 8 MiB Fast RAM. All five Amiga executables build and complete
focused demo checks at the unchanged indexed resolution. The RTG-040 and both
AGA targets retain the same final 300-tick bitmap and 96 flight steps.
The profiled 060 passes the target arithmetic and storage checks and completes
the 600-tick cycle-exact flight with 8 MiB Fast RAM at 45.37 fresh images/s.
It retains the final bitmap, all 396 active flight steps and 627,032 available
Fast RAM bytes. These results apply to the measured unfogged demo and emulator
settings. Physical accelerator throughput and other scenes may vary.

## Native 68k inner loops, 2026-12-18

The GCC/LTO build now uses native assembly for clipped lines, point unpacking
and projection, map and model transforms, cached word copies/comparisons and
wide raster products. The existing 128-entry polygon cache has two candidates
per index and reuses projection and edge setup during suppressed rasterization.
The renderer retains the original indexed resolution, materials and clipping.

The release v1.0.0 RTG-060 executable and the new build were run in WinUAE
5.3.1 with a 50 MHz 68060, CPU and memory cycle-exact modes, JIT disabled, 16 MiB
Fast RAM, 2 MiB Chip RAM, a 320x200 indexed screen at 50 Hz and exact Paula
audio. Host sound was muted during the tests. The old executable was retained
for the matched comparison. The new executable uses GCC 15.2 with `-O3` and LTO.

| Workload | Release baseline | Optimized |
| --- | ---: | ---: |
| 600 PAL ticks, fresh flight images/s | 23.28 | 24.86 |
| 1,000 PAL ticks, fresh flight images/s | 22.38 | 23.60 |
| 1,000 ticks, complete flight steps | 796 | 796 |
| 1,000 ticks, fresh flight images | 418 | 424 |
| Deterministic core, every draw | 24.639 s | 23.692 s |
| Mean drawn core step | 25.450 ms | 24.469 ms |
| Deterministic core, interval eight | 18.477 s | 17.668 s |

Fresh-image throughput improves by 6.8% in the 600-tick flight and 5.5% in
the longer flight.
Both flights retained matching final bitmap hashes and complete simulation
step counts. With one draw every eight simulation steps, core time fell by 4.4%.
The deterministic benchmark processes 1,200 simulation calls, 1,000 PAL ticks
and 955 active flight steps. All-draw and interval-eight runs retain the same
complete indexed-page hashes as their respective baseline runs:

- Every draw: `73fb80c7404c3f8fc13ed8d11aeb146ed3c219474f479abfda38c0eed4c4ab40`
- Interval eight: `b1c0c7809b2d7a1841d970629a029e330467336db5cd65bd5fa1eea7ecf1b39c`

The benchmark now uses the same EClock conversion as the game and reports
the raw frequency and tick count. The matched all-draw costs are 17,478,319
and 16,806,621 ticks at 709,379 Hz. The earlier diagnostic conversion could
report an incorrect elapsed duration on the target. Compiler experiments with
`-O2` (27.267 seconds) and `-Os` (33.368 seconds) were slower, so `-O3` remains
the production setting. There were zero heap or renderer bitplane violations.
All 4,096 added wide-product cases, 1,040 varied-length copy/equality cases and
512 ground/map transform cases passed on the 68060, along with the existing
arithmetic and storage checks. All five GCC/LTO Amiga targets build successfully
and complete their focused demo runs. The RTG-040, AGA-040 and AGA-060 each
complete 96 flight steps in 300 PAL ticks, with identical final indexed bitmaps
and zero heap or renderer bitplane violations.
The generic 68020 RTG target also passes both kernel checks and completes a
600-tick demo flight at 49.94 fresh images/s with 8 MiB Fast RAM, maximum CPU
speed and JIT disabled. Its final bitmap matches the 68060 flight. The focused
desktop arithmetic, model clipping, canvas span and 50/60 Hz enhanced-state
checks pass. The cycle-exact measurements continue to fall below 30 or 50 fresh
images/s on a 50 MHz 68060 in this flight workload.

## Earlier measurements

The [2026-10-29 matched before/after comparison](amiga-typed-comparison.md)
measures about 22% less core CPU time after the typed reconstruction/current
fixes, with matching update counts and indexed pages. It separates the 040's
30 Hz display policy from CPU headroom and records scene/records/HUD timings.

The [2026-10-28 typed-core qualification](amiga-qualification.md) records the
earlier build/runtime/performance checks. It recommends unprofiled GCC/LTO across all
five Amiga targets. The 040 RTG build measures 29.50 fresh frames/s; the 060
RTG build measures 36.20/36.80 and AGA about 22–23, under the recorded WinUAE
configurations. The 060's 50/60 Hz targets remain unmet. See
[Amiga timing](amiga-timing.md) for the selected scheduling policies.

The remainder is historical work, including the 2026-10-18 pause and earlier
50 FPS goal. Its profiles, workloads and results apply to their recorded
source/builds and do not qualify the typed binaries.

The paused performance target was **50 fresh world images/s on a nominal
68040/25 MHz**, with WinUAE JIT disabled and ordinary Paula audio enabled.
RTG is the runtime priority. The previous 30 FPS milestone was accepted and
completed before that experiment. The preceding GCC RTG-040 build
with the checked target profile, LTO, geometry/clipping reuse, checked frame access,
pending-world scheduling, word-based byte comparison and streamed materials
measures **40.22 fresh images/s in busy flight** and **54.95/s in the short
flight**. These use `--fps-profile`, which retains
fresh-image counts without detailed CPU timing reads. Normal play also omits
those diagnostics. An earlier renderer build measured 30.12/s, confirmed from a
fresh boot, versus 29.90/s with the detailed profiler enabled. Reaching 50 FPS
requires reducing the current busy-flight interval from about 24.86 ms to 20 ms
per fresh image; this remains unachieved. These are
nominal hardware-speed WinUAE results, not physical accelerator measurements.

## Frontend fix and refreshed production baseline, 2026-10-18

The merged copy-protection initializer changes the frontend source, so its old
checked feedback is correctly rejected. Fresh target collection now covers all
**173 units**. The other **172** retain identical source, headers, function CFGs
and complete counter arrays; the frontend has fresh checked feedback. The new
dataset is published at `tools/native/profiles/rtg040-demo-arcs.json.gz`.

Both the updated-source reference and trainer retain 1,000 PAL services, 752
physics/world updates, complete indexed pages and zero guards/bitplane accesses.
Their complete RAM hash is now
`a41a00d2ad7a2753057856f10a3a0301b510527c4bc2a4da1cc1781b7648eeef`.
A bounded debugger capture retains the entire 1 MiB storage. Restoring only the
two explicit initializer bytes in a host copy, `C25273: 01 -> FF` and
`C458AC: 01 -> 00`, reproduces the complete previous RAM hash
`58d23b7508915250fbd8540cc7d589b077d9d1ef6961a501a3d24995e5298e4f`.
The initial expectation that only one byte survived is rejected and retained;
the context-request byte also remains set. The debugger only reads guest state.
Counter-collection timings, including this run's slow JIT/real-speed combination,
are diagnostic only and supply no performance claim.

The optimized current-source core passes all twelve GCC/vbcc ABI values,
Fast-Hunk/arithmetic audits and **330 native material cases**. On the original
nominal 040/25 JIT0, 16 MiB motherboard Fast and exact sound configuration, its
fixed drawn mean remains **22.950 ms**, with complete updated RAM/pages/counts.

| Ordinary Paula flight | Previous package | Refreshed current source |
| --- | ---: | ---: |
| Short, all 150 fresh images | 2.728383 s / 54.98 FPS | 2.729725 s / 54.95 FPS |
| Busy, all 750 fresh images | 18.648269 s / 40.22 FPS | 18.648039 s / 40.22 FPS |

All four flights retain the expected final pixels, 152/752 scenes, 912/6,683
models, six Fast CPU owners and zero heap/bitplane violations. Host sessions are
muted while Paula remains enabled. This is baseline maintenance, not a measured
speed improvement; the remaining busy-flight gap is still about 4.86 ms/image.

The unmodified normal builder freshly recompiles all 173 core units with strict
feedback and reproduces the measured Game/Core **byte for byte**. A retention
hook packs listings and gcov metadata after each completed compilation without
changing compiler inputs/options. Division and memory checks match their prior
qualified executable bytes. The newly linked storage check separately passes
**4,096 native mixed-width cases and typed-alias probes**. Both normal RTG-040
packages are refreshed. The Game SHA-256 is
`495a77915fbc1b1689cf8c6944f09f9a9a2e83f02b1e9205fcbb93bec23e1cde`.

Evidence, exact identities, capture/normalization proof and reproduction reports
remain in `build/amiga-hardware-performance/frontend-profile-refresh/`. Owned
PIDs 36180, 22352 and 47096 are verified exited before further compilation.
Inactive diagnostics and preceding cache/package bytes remain losslessly
retained, with canonical aliases checked before replacing normal cache files.
**Current production remains 40.22 busy / 54.95 short; 50 FPS remains open.**

## Ordinary rendering helpers: matched native comparison, 2026-10-18

The retained cross-entry model-cache snapshot still shared eleven attributed
helpers between ordinary and recorded rendering. An isolated generator permits
only their `always_inline`/`noinline` code-generation attributes, preserving the
attributes on both copies. It also recognizes direct fill/map span calls and
supplies ordinary copies of the production span kernels. Fourteen additional
functions are selected across canvas, draw-stream and grid-projection units.
Recorded bodies, public callback identities and shared file-scope state retain
their existing routing. Other special attributes remain excluded. This is a
local experiment, not a change to the published generator or normal game.

Those three units compile with independent load/store and memory-operation
observation and link against the byte-retained prior host audit inputs. Ordinary,
differential and replay-only workloads retain complete RAM/page hashes, all
1,000 PAL services and 752 physics/world updates, with zero guards/bitplane
accesses. All **2,256** differential model calls match complete source, canvas,
indexed-owner and retained-result state. They retain **1,890 hits / 352 misses**,
482,585 source-role checks and 302,724 scratch-store checks. Audio state, events
and waveform hashes agree through the actual game service interleaving. Recorder
limits, cleanup/recovery, owner/audio guard negatives and 1,280 varied-byte
operation cases pass. Deliberate replay corruption fails at model call 14.

Sources, exact identities, logs and the retained executable remain under
`build/amiga-hardware-performance/plain-render-helpers/`. A matched native trial
compiles the three affected units without feedback in both control and
candidate, retaining the other **172** byte-verified profiled IR objects and
the same ordered LTO. Arithmetic and Fast-Hunk audits pass. The fixed-clock
benchmark's eligibility helper selects ordinary or cached rendering; no
cooperative audio callback is registered in this diagnostic workload.

| Nominal 040/25 JIT0 fixed workload | Control drawn mean | Candidate drawn mean |
| --- | ---: | ---: |
| Cache disabled | 26.675 ms | 26.189 ms |
| Cache enabled | 25.040 ms | 25.064 ms |

All four native workloads retain complete RAM/page hashes, 1,000 PAL services,
752 physics/world updates and zero guards/bitplane accesses. The ordinary path
saves 0.486 ms, but the cached path regresses by 0.024 ms. This comparison
therefore does not justify further cache promotion. There is no fresh profile
or candidate flight FPS claim. The separately linked 32-variant native fixture
was built but not run. The original 16 MiB Fast, exact sound configuration,
verified host muting and cache state remain unchanged; owned WinUAE PID 35972
is verified exited. The trial remains excluded. Production stays **40.22 busy /
54.95 short** fresh images/s, and sustained busy-flight 50 FPS remains open.

After these measurements, remote commit `be53de1` brings in the independent
copy-protection initialization fix. At that point the published 173-unit profile
correctly rejects the changed `src/game/frontend.c`; its other units and all
headers still match. The subsequent baseline refresh above resolves that source
mismatch. Frozen helper-trial executables retain their original identities;
their timings are not attributed to the new initialization.

The audit losslessly compresses 1,850 inactive generated C/header files, saving
10,975,441 bytes; its retention manifest records original paths and hashes and
the required rehydration for old builders. The initial link nevertheless exceeds
the 4 GiB cache limit by 4,650,197 bytes because its executable is larger than
estimated. The audit stops before workload execution, removes restored link
inputs and compresses generated outputs. The correction record retains that
failure. Resuming only the verified executable fits the limit and passes the
checks above; repeat links require an explicit input/output headroom check.
The native comparison similarly exhausts its estimated margin before restored
IR cleanup, observing 2,308,070 excess bytes after candidate archival. That
measurement does not bound transient LTO usage. Its correction record retains
the failure; reference IR is checked against the original profiled bytes before
removing redundant restored copies, and boundary/entry outputs are compressed
losslessly. All four native timing programs and their original identities remain
retained. No emulator was live during compilation. Larger measured headroom,
including retained outputs and transient LTO files, is required for future builds.

## Current machine profile and rejected geometry shortcuts, 2026-10-18

A fresh VBlank sampler freezes the published streamed-material core. All
**991 anchors** agree across three text sections. Its **874 samples** have no
overflow, stack, alignment, other-task or unmapped-core errors. The original
independent wrong-field calibration remains rejected. The paired fixed drawn
means are **22.950 ms without sampling / 22.957 ms with sampling**; complete
RAM/pages, 1,000 PAL services, 752 physics/world updates and zero guards match.

| Containing function | Samples | Share of all samples |
| --- | ---: | ---: |
| Canvas input, including inlined replay/pixel kernels | 116 | 13.27% |
| Polygon fill | 68 | 7.78% |
| Retained clipping | 61 | 6.98% |
| Grid projection packet | 53 | 6.06% |
| Canvas line | 34 | 3.89% |
| Paired-edge scanner | 29 | 3.32% |

These periodically sampled instruction locations are neither exclusive cycle
costs nor flight FPS. Thirty-one ROM samples resolve to the actual Kickstart
`CopyMem` implementation: 19 in its bulk MOVEM loop, five in its longword loop,
and one in its byte loop. Thus the current observation does not point to
unaligned byte copying as a major remaining cost. Frozen machine code, anchors,
native identities, calibration, raw samples and instruction bins remain in
`build/amiga-hardware-performance/pc-sampler-material/`.

An exact clipping prototype recognizes a uniformly rejected plane when every
earlier plane accepts every input. It retains the final source tuples, byte
flags, untouched gaps/scratch and conditional carried word, without crossings
or output writes. It applies to **7,223 of 12,927** retained-clip calls in the
full host workload, whose complete hashes/counts match. Frozen-owner tests pass
**2,880 host pairs including 68 aliases**, and **384 native pairs including
12 aliases**, with rebinding, shifts and word limits. Deliberately omitting a
flag reset fails variant 4 on both targets. Nevertheless it is slower:

| Same-boot fixed native workload | Mean drawn step |
| --- | ---: |
| Unchanged production | 22.950 ms |
| Matched clipping unit without feedback | 23.169 ms |
| Uniform-plane rejection, without feedback | 23.219 ms |

A separate prototype caches the canvas line's viewport clipping and DDA setup,
retaining fresh colour/mask reads and every pixel operation. This differs from
the earlier retained C2EE4A segment-preparation trial. Its 256-entry table occupies
**14,336 Fast bytes** and recognizes **23,872 of 28,355** eligible full-workload
calls. Complete workload hashes/counts match. Independent checks pass **32,768
host cold/warm line pairs**, **512 native cold/warm pairs**, and all **3,501
pinned rasters**, including changed masks/colours, external pages, suppression
and scratch/output aliases. A shifted cached offset fails immediately on both
targets. This prototype also regresses:

| Same-boot fixed native workload | Mean drawn step |
| --- | ---: |
| Unchanged production | 22.949 ms |
| Matched canvas unit without feedback | 23.291 ms |
| Cached line setup, without feedback | 23.361 ms |

Both changed-unit comparisons retain the other **172** source/header-checked
profiled units and current ordered LTO. No stale feedback is applied to either
changed unit. Native RAM/pages/counts, Fast Hunks, arithmetic audits and zero
guards/bitplane accesses pass. The 50/70 microsecond regressions against matched
controls exclude both prototypes; no candidate flight gain is claimed. Sources,
native positives/negatives, exact identities and verifiers remain in
`uniform-clip-reject/` and `line-recipe-cache/` under the performance directory.

Two count-only checks also retain complete workload hashes. The streamed
material phase survives to the matrix mark in **577 of 752** scenes; this does
not establish a useful dual-destination painter. A 512-slot secondary index into
the existing geometry records finds only **57** additional exact projected-key
matches among **13,642 model** lookups, and zero among **1,213 terrain** lookups.
Those checks remain in `material-publish-count/` and `projected-key-count/`.

The earlier `model-cache-inline-storage/flight/` logs also establish that its
actual busy run had **1,643 hits / 580 misses**, with 2,223 eligible calls and
33 declines. That historical candidate reached **31.42/s on / 30.93/s off**,
against its paired **39.83/s** production reference. Its poor rate therefore
cannot be explained simply by absent live hits. The source/profile/layout and
inactive recording-path costs still need isolation; these old timings are not
a new measurement of the current production core.

The original nominal 040/25 JIT0, 16 MiB motherboard Fast and exact sound settings
remain unchanged, host output sessions are muted, and each completed emulator is
verified exited before further C compilation. These diagnostics retain the
native baseline without extending original-execution parity. **Production stays
40.22 busy / 54.95 short fresh images/s; sustained busy-flight 50 FPS is open.**

## Live streamed materials and complete RTG presentation, 2026-10-18

The scene now owns the ordered background/map material phase between
`UPDATE_DISPLAY_PLANES` and `UPDATE_MATRIX_MARK`. It records background runs and
prepared bit-1 map coverage, then paints each final material run once. Geometry,
canonical clipping, scratch writes and cooperative checkpoints still execute.
Material reads, unsupported drawing and the existing display copy synchronize
the phase first. Storage aliases and callbacks without the required contract
retain the eager path. All phase storage is static Fast RAM; no graphics-memory
readback, Chip graphics allocation or new frame copy is introduced.

The audited Paula callback uses an additive nonrendering registration. The older
geometry-stable registration still permits pixel observations/writes and cannot
enable deferred materials. The new focused diagnostic passes **330 cases** on
the host and m68k, including partial backgrounds, capacity, disjoint spans,
aliases, unsupported operations and intermediate reads. Removing read
synchronization or incorrectly accepting the older callback contract fails its
corresponding negative. Host full-workload observation sees 752 complete phases
and 70,098 deferred map spans while retaining the full RAM/page hashes.

Fresh target counters cover all **173 GCC units**. Strict source/header/CFG
checks, twelve GCC/vbcc ABI values, complete-core LTO, arithmetic and Fast-Hunk
audits pass. With nominal 040/25 JIT0 and the original 16 MiB Fast configuration,
the fixed drawn-step mean improves from **23.232 to 22.950 ms**, saving 0.282 ms.
All 1,000 PAL services, 752 physics/world updates, complete RAM/pages and zero
guards/bitplane accesses match. The counter-capture boot used JIT only as a
diagnostic accelerator; none of its timing is performance evidence.

Two ordinary-audio flight batches retain correct final pixels and scene/model
counts but deliver only **149/749** counted fresh images. Both fail the unchanged
150/750 gates and remain retained. The faster core exposes the existing
deadline-based draw suppression at the full RTG service rate. That mode now
prepares every world, blocks replacement while one awaits presentation, excludes
blocked simulation work from its wake deadline, and drains a final pending world
before the frame-limited exit. PAL/audio and simulation debt remain retained.

| Ordinary Paula, nominal 040/25 JIT0 | Short, 150 fresh | Busy, 750 fresh |
| --- | ---: | ---: |
| Unchanged production reference | Prior paired 54.56/s | 39.83/s |
| Scheduling-only control | 54.51/s | 39.80/s |
| Streamed materials and scheduling | **54.95/s** | **40.22/s** |

The candidate transfers all 150 short images in **2.729934 s**, and all 750 busy
images in **18.648100 s**. Final indexed images, 152/752 scenes, 912/6,683 models,
all six Fast CPU owners, CACR `80008000` and zero guards/bitplane accesses pass.
The busy saving against the same-boot reference is **0.240 ms/image**. This is a
small improvement, not the remaining 4.86 ms/image needed for 50 FPS. The normal
build reproduces both the tested Game and fixed benchmark byte for byte. Its
native checks pass 262,140 arithmetic cases, 1,664 copies, 1,456 fills, Fast
allocation/overflow/reallocation/heap-lock/stack restoration and 4,096 storage
cases including typed-view alias probes.
The seven affected boundary/stub consumers also compile on all four classic
vbcc targets (28 object checks); this adds no AGA runtime performance claim.

Implementation, training identities, positive/negative native diagnostics,
failed count gates, schedule controls and normal-build evidence remain in
`build/amiga-hardware-performance/material-phase-live/`. Every owned completed
emulator is verified exited before further compilation; actual Windows output
sessions are muted while guest Paula remains unchanged. A transient training
cache overrun is retained in `budget-correction.json`; subsequent compression
and exact object deduplication restore headroom while preserving failed cases.
These checks qualify the existing native baseline, without extending original
execution parity. **Sustained busy-flight 50 FPS remains unachieved.**

## Streamed material coverage and input-view controls, 2026-10-18

A standalone CPU material collector now consumes the original **ordered
background span stream** directly. It records the commutative bit-1 map coverage
as a compact row interval; a disjoint span changes only that row to an exact
40-byte coverage bitmap. Consecutive fully covered or uncovered rows are grouped.
The final painter walks the original background stream once, preserves partial
coverage/gaps, and coalesces adjacent equal final colours into bulk CPU fills.
It avoids eager background/map overdraw without constructing RTG rectangles or
copying from graphics memory. The input validator checks the background's
complete contiguous order; all 752 actual programs and generated cases qualify.

Both host and actual m68k execution pass **1,632 full 64,000-byte comparisons**:
752 real cases with two initialized backgrounds plus 128 generated programs
covering all 16 base colours, overlaps, gaps and split boundaries. Omitting
finalization fails at the first real case on both targets. Deliberately filling
a gap instead of switching to a bitmap fails captured case **292** on the host.

| Native raster, all 752 programs | First round | Reverse-order round |
| --- | ---: | ---: |
| Existing eager background plus prepared OR | 1.148673 s | 1.148708 s |
| Ordered-background stream and final coverage paint | 0.787153 s | 0.786937 s |

The saving averages **0.481 ms per material pass**, about **31.5%** of this
isolated raster cost: **1.528 ms versus 1.047 ms**. Bookkeeping and final material
painting are included. Geometry, callbacks, input loading, correctness checks
and the final material/display copy are excluded. This is a candidate for live
integration, **not a flight FPS gain**. Four complete heap regions and the stack
are Fast; Hunk and integer-reference audits pass. No flight Paula session is
opened by the probe. Nominal 040/25, JIT0, original 16 MiB and exact sound remain
unchanged. This last probe has an actual owned Windows audio session muted;
earlier controls have no active host render endpoints.

The preceding collector reconstructed background row descriptors before final
painting. It passed the same full-buffer checks but measured **1.244500 s**
versus its paired eager mean **1.148783 s**, a **0.127 ms/pass regression**.
It is excluded. Those sources/results remain in `terrain-coverage-final-paint/`;
the positive stream implementation, native identities, logs, both negatives,
verifier and verified process exit remain in `terrain-coverage-stream/` under
`build/amiga-hardware-performance/`.

Live integration must explicitly own the material phase, preserve original
geometry/semantic clipping and finish before `UPDATE_MATRIX_MARK` consumes the
materials. The existing geometry-stable service permits pixel observations and
writes; it cannot be reinterpreted as permission to defer them. Unknown services,
aliases, unsupported operations and intermediate material reads must retain or
synchronize the eager owner. The ordinary-audio service needs a separately
reviewed non-pixel-observing contract before enabling this phase. No callback
contract, normal source, checked profile or package changes in this experiment.

A separate canvas trial holds a complete checked source view during input
conversion and copies the clipped prefix when all vertices are in front of the
near plane. Source/owner overlap retains the original scalar access order.
It passes **624 frozen-owner cases / 4,080 service snapshots**, all **3,501 pinned
rasters**, and **128 source/input-self-overlap cases** covering every six-bit
shift in both model/terrain modes. Wrong near-plane classification and an
omitted source-alias guard each fail immediately. Native fixed RAM/pages and
all workload/guard counts match for production, matched control and candidate.

| Same-boot native fixed workload | Mean drawn step |
| --- | ---: |
| Unchanged production | 23.232 ms |
| Matched unprofiled canvas control | 23.486 ms |
| Checked input view and homogeneous near-plane path | 23.330 ms |

The **0.156 ms** matched-control saving is insufficient under the substantial-gain
priority, and this isolated candidate remains **0.098 ms behind production**.
It is excluded without actual-flight or fresh-feedback qualification. Both use
the same 128-entry geometry cache and unchanged owner layouts. Frozen checks,
mutation negatives, builds, verifier and native exit remain in
`canvas-input-view/`; the changed canvas unit uses no stale feedback and the
other 171 units retain source-checked production IR.

**Production remains 39.80 busy / 54.51 short fresh images/s. Sustained busy
flight at 50 FPS remains unachieved.** Both artifact caches remain below 4 GiB.

## Known-base map fills and fixed-workload model counts, 2026-10-18

A new CPU raster probe keeps the eager background, records its two colour bands
per row, and paints each map span directly with its final `base | 2` colour.
The captured map phase only sets bit 1, so overlaps are idempotent. This avoids
read/modify/write destination operations but adds live band tracking and split
selection; those costs are included in the timing. Row lookup uses an exact
1 KiB address table. No driver or RTG material readback is involved.

Both host and actual m68k execution pass **1,632 full 64,000-byte comparisons**:
the 752 real programs with two initialized backgrounds plus 128 generated
programs covering all 16 base colours, split boundaries, gaps and overlaps.
The omitted-candidate negative fails on the first real case. The original OR
kernel remains the independent eager reference.

| Native raster, all 752 programs | First round | Reverse-order round |
| --- | ---: | ---: |
| Existing eager background plus prepared OR | 1.148940 s | 1.148792 s |
| Eager background, band tracking and final-colour fills | 1.699439 s | 1.699424 s |

The candidate **regresses by 0.732 ms per material pass**, averaging 2.260 ms
versus 1.528 ms. It is excluded. Geometry, callbacks and the final material to
display copy are outside this raster timing. No flight or Paula session is
opened; no live callback contract or game source is changed. Four complete
heap regions are checked Fast, the Fast-stack wrapper remains active, all
Hunks are Fast, and the integer-reference audit passes. Nominal 040/25, JIT0,
original 16 MiB and exact sound settings remain unchanged; host output
endpoints are absent.

The first owned emulator boot never reached the startup marker. Repeated
register captures retained an unchanged UAE support trap with data cache still
disabled. It was cancelled through its verified owned IPC connection; no test
or timing result was accepted. Offline inspection reads the derived filesystem
and confirms the startup file byte for byte. A separate retry boots and finishes
all checks/timings. The cause remains unresolved; failed-boot evidence and
verified exits are retained separately from the completed probe under
`build/amiga-hardware-performance/terrain-known-base-fill/`.

A separate diagnostic adds only a post-workload report to the normal benchmark
entry and links the unchanged production game core. It confirms **752 scenes,
6,683 model calls, 2,787 terrain polygons, 752 HUD frames and 1,126 control
frames**. Fixed game RAM/pages, 1,000 PAL services, 752 physics/world steps and
zero guards/plane accesses remain exact; the drawn-step mean is 23.231 ms.
The actual busy-flight gate also has 6,683 model calls. The earlier **2,256**
count describes selected model/control owner passes, not total model calls.
Thus an assumed model-count mismatch does not justify broader compiler
training. Source/program/config identities, unchanged link inputs, Fast/arithmetic
audits, host silence policy and process exit are retained in `workload-shape/`.

**Production remains 39.80 busy / 54.51 short fresh images/s. Sustained busy
flight at 50 FPS remains unachieved.**

## Dynamic RTG construction and Fast material readback, 2026-10-18

The precomputed rectangle result below does not include the work needed to use
it with the live CPU material owner. Two new native probes measure dynamic
construction from the actual span tape, driver execution with per-case
completion, and a locked copy of the completed material prefix back to Fast
RAM. Loading, geometry/source-span generation, callbacks, validation uploads
and full-buffer readbacks, and the final material/display copy remain excluded.
Neither probe opens a flight or Paula session or changes normal game code.

The first builder expands background spans into row bands, unions map
intervals, and vertically coalesces equal spans. The second preserves large
background bands directly and replaces address division by an exact **1 KiB
row lookup** indexed by `at >> 6`. An independent check verifies that lookup
against division for **all 65,536 unsigned-word addresses**. Both generate the
same 3,906 total rectangles across the 752 actual programs.

| Mean per material pass, two alternating rounds | Row-expanded builder | Preserved bands and lookup |
| --- | ---: | ---: |
| Paired eager CPU raster | 1.529 ms | 1.529 ms |
| Construction alone | 2.710 ms | 1.256 ms |
| Construction + driver + RTG-to-Fast prefix copy | 3.722 ms | 2.277 ms |

Preserving bands and removing division more than halves construction cost, but
the combined path still **regresses by 0.748 ms per pass**. The driver and prefix
copy account for approximately 1.02 ms; construction would need to fall below
about 0.51 ms merely to break even with CPU painting, before additional live
integration costs. Both implementations are excluded. The earlier **1.159 ms
precomputed fill-only saving is not a live-game improvement**.

Each probe passes **1,504 full 64,000-byte comparisons**: all 752 real cases with
two initialized backgrounds, including untouched suffixes. Each rejects an
omitted-first-background-rectangle negative at the first case/byte. CPU,
construction and combined timings run in both orders; driver completion is
included and no library calls occur during locked CPU copies. Source/program/
config identities, Fast Hunk and integer audits, clock conversions, exact
sound settings, absent host output endpoints and owned process exit are
verified. The existing startup allocator requires Fast RAM; seed/readback
buffers retain explicit full-range Fast checks and the Fast-stack wrapper.

Sources, programs, negative/positive logs, alternating timings, verifiers and
reports remain under `build/amiga-hardware-performance/terrain-rtg-pipeline/`
and `terrain-rtg-pipeline-bands/`. Original 16 MiB, nominal 040/25 and JIT0
settings are retained. **Production remains 39.80 busy / 54.51 short fresh
images/s. Sustained busy-flight 50 FPS remains unachieved.**

## Native RTG material rectangles, 2026-10-18

A native driver probe now executes the exact precomputed rectangle programs
from the complete material corpus. All **752 cases**, each initialized with
both `0xff` and `0x5a`, match the eager CPU renderer across **all 64,000 bytes**:
**1,504 full-buffer pairs** including untouched suffixes. Deliberately omitting
the first background rectangle fails at byte zero of the first case. The driver
uses `SetWriteMask`, `SetAPen` and `RectFill`; a `ReadPixel` after each program
completes the driver work before timing ends. Readback uses a short LUT8 bitmap
lock and CPU-only copy, then unlocks before comparing bytes. The SDK documents
`ReadPixelArray` for deep RGB modes, so it is not used for indexed readback.

| Raster only, 752 actual programs | First round | Reverse-order round |
| --- | ---: | ---: |
| Eager CPU background/material spans | 1.149642 s | 1.149915 s |
| Precomputed RTG rectangle programs, completion included | 0.281997 s | 0.274827 s |

The isolated saving averages **1.159 ms per material pass**: about **1.529 ms
CPU versus 0.370 ms driver**. This is a useful measured direction, but covers
only part of the approximately 5.12 ms/image busy-flight deficit to 50 FPS.
It excludes rectangle construction, geometry, callbacks, display ownership
changes, validation uploads/readbacks and the final material/display copy.
No flight or Paula session is opened by this probe. Existing service callbacks
can observe or write intermediate pixels, and the normal materials live in
CPU Fast RAM. Preserving that contract and arranging driver/CPU ownership must
be measured before this result can establish an actual game improvement.

All program Hunks are Fast; the existing Fast-stack wrapper and explicit Fast
checks for the two readback/seed buffers remain active. The integer-reference
audit passes. The nominal 040/25, JIT0, original 16 MiB and exact sound config
are retained. Host output endpoints are absent; no muted session is claimed.
The unsigned `ReadPixel` failure check was corrected before execution; the
unexecuted initial program is preserved. The result verifier initially inherited
a Fast-region log assertion belonging to the older probe; that assertion was
removed because this probe does not print it. No runtime failure was hidden.

Inputs, sources, identities, assembly, negative, native timing/readback logs,
verified process exit and `native-review.json` remain under
`build/amiga-hardware-performance/terrain-rtg-rectangles/`;
`verify_terrain_rtg_probe.py` checks identities, counts, clocks, config, host
silence policy and exit before archiving the completed programs. **Production
remains unchanged at 39.80 busy / 54.51 short fresh images/s. Sustained 50 FPS
remains unachieved.**

## Complete material programs and deferred initialization, 2026-10-18

The scene initializes material rows in `UPDATE_DISPLAY_PLANES`, applies map
operations, then copies the completed material prefix to the display page at
`UPDATE_MATRIX_MARK`. The existing geometry-stable service contract allows
pixel writes, so a general live deferred background would violate that contract.
No new callback contract is added here. A standalone raster probe measures the
possible saving before attempting live integration.

A bounded host capture records all **752 actual background/map paint programs**
before the display copy. Each material prefix is compared byte for byte against
independent ordered-operation replay, and the complete fixed game RAM/pages,
1,000 PAL services, 752 physics/world steps and zero guards/bitplane accesses
remain unchanged. The corpus is **753,780 bytes**, with at most **145 operations
per pass**: 17,550 background spans and 75,543 map spans. Background colours are
4/5 in this workload; every reached map operation sets bit 1. An independent
decoder also reconstructs every serialized program and verifies its captured
material-prefix hash. No service-end flush cases occur in the final capture.

The initial capture failure was a diagnostic file close attempted while the
game I/O guard was still active, after successful game hashes and paint oracles.
Moving that diagnostic close after unlocking fixes the observer. The initial
unclosed-rendering-pass interpretation was incorrect; failing sources/program
and the corrected explanation are retained.

The isolated candidate records the background's two colour bands per row, fills
first-painted regions directly with their final mapped colour, preserves live
operations over previously initialized intervals, and fills remaining background
regions at completion. Its functional checks pass **1,504 varied-background
full-buffer pairs** from the real programs plus **128 generated programs** covering
all 16 base colours, partial overlaps, gaps and row/split boundaries. Each compares
all 64,000 bytes, including untouched suffixes. Deliberately omitting completion
of the remaining background fails on the first real case. Both host and actual
m68k executions pass the positives and reject that negative.

| Isolated native raster, all 752 programs | First round | Reverse-order round |
| --- | ---: | ---: |
| Existing eager background plus material OR | 1.148621 s | 1.148793 s |
| Deferred row initialization | 2.301501 s | 2.301503 s |

The candidate is slower by about **1.533 ms per material pass** in this isolated
probe. Four heap regions and the stack are Fast; Hunk and integer-reference audits
pass. Timings exclude loading, correctness checks, geometry, callbacks and the
final image copy. This is neither a whole-game cost nor flight FPS. The probe
does not open a flight Paula session. The deferred CPU implementation is excluded
without changing normal runtime, callback contracts or packages.

A separate exact host transformation unions the commutative bit-1 map spans by
row and vertically joins identical intervals. Background colour rectangles retain
their separate stage. The resulting programs reproduce **every final material
prefix** in the corpus with an average **2.98 background plus 2.22 map rectangles**:
**5.19 total**, median 4 and maximum 12. Their serialized representation is
52,900 bytes. This ignores intermediate image/service observations and CPU
construction cost. It is evidence for a batched RTG rectangle probe, given the
earlier measured advantage of large driver rectangles; it proves neither live
eligibility nor a driver/ownership speed gain.

Corpus, independent decoder, sources, full host/native oracles, negative,
alternating timings and rectangle equivalence remain in `terrain-paint-program/`.
`verify_terrain_paint_probe.py` checks the native source/program/configuration,
Fast memory, clock conversions, counts, silence policy and verified
process exit. The nominal 040/25, JIT0, 16 MiB Fast and exact sound settings are
unchanged. Windows output endpoints are absent; no muted session is claimed.
Both artifact caches remain below 4 GiB. **Production is unchanged at 39.80 busy /
54.51 short fresh images/s. Sustained 50 FPS remains unachieved.**

## Fast fills, safe alias analysis and full-step span counts, 2026-10-18

The native fill experiment replaces the VBCC boundary's register broadcast and
32-byte `MOVEM` store with eight `MOVE.L` stores. Prefix/tail handling, return
values and all other code remain unchanged. Its unmodified control reproduces
the production benchmark byte for byte. On the actual native CPU the candidate
passes **1,456 comparisons against the original fill** and **2,048 independent
volatile-byte oracle cases**, including Fast ranges, all byte values, alignment,
return values and guards. A deliberate one-byte overrun fails before timing.

| Same-boot native fixed workload | Mean drawn step |
| --- | ---: |
| Unchanged production benchmark | 23.232 ms |
| Byte-identical rebuilt control | 23.231 ms |
| Eight-store fill candidate | 24.011 ms |

The candidate regresses by **0.780 ms** despite its simpler register setup. Full
fixed RAM/pages, 1,000 PAL services, 752 physics/world steps and zero guards or
bitplane accesses remain exact. It is excluded without a candidate flight claim.
Sources, native oracles, failure and verifiers remain in `fast-fill-trial/`.

A separate experiment rebuilds all **172 GCC units** into two matched plain LTO
cores without any profile feedback. Both use packed word/long storage views
marked with GCC's `may_alias` attribute; only one enables strict alias analysis.
The byte-storage access contract and layout stay intact. Twelve GCC/vbcc ABI
layout values agree, and arithmetic/Fast audits pass. Other native boundaries
and production source remain unchanged.

The storage fixture now tests overlapping typed word/long objects through
volatile indirect calls, preventing a particular caller's equal pointers from
hiding an unsafe alias assumption. Both annotated native builds pass those
probes and all **4,096 mixed-width, odd-address, bank-end and rebinding checks**.
A strict fixture using the unannotated original views fails the alias probe,
demonstrating why changing the compiler flag alone would be unsafe.
With the normal disabled-alias flag, the original header reproduces the tested
control fixture's machine payload exactly after its `HUNK_UNIT` filename; the
published test therefore requires no production header or compiler change.

| Same-boot native fixed workload | Mean drawn step |
| --- | ---: |
| Production with checked feedback | 23.232 ms |
| Complete plain LTO, alias analysis disabled | 26.605 ms |
| Complete plain LTO, alias analysis enabled | 26.622 ms |

Both plain cores retain the full fixed RAM/page hashes and counts. Enabling alias
analysis adds **0.017 ms**, offering no useful gain in this matched experiment.
It does not justify fresh target training or changing production compiler flags.
This does not measure every possible profiled alias configuration. Native
programs, flags, ABI values, successful checks, the failing unannotated fixture
and verifiers remain in `alias-analysis-trial/`. Only the stronger storage
regression test is retained in normal source.

A new count-only observer measures spans across complete logical steps, rather
than only the older eligible opaque batches. It observes header fill/map kernels
and the specialized material-bit OR path, on both owned page pairs and fallback
canvas arrays. All original work still executes and complete RAM/pages/counts
match. It resets observation state at each of the **1,200 service steps** and
finds zero unrecognized span destinations:

| Observed span owner | Pixel writes |
| --- | ---: |
| Canvas display spans | 22,154,784 |
| Canvas material spans | 22,961,610 |
| Background material spans | 39,014,400 |

Display spans visit 19,619,547 distinct step-local pixels; **2,535,237 writes
(11.44%)** repeat a pixel and are superseded by later observed opaque spans.
That is an upper bound on removable writes, ignoring callbacks and image reads.
Material spans later visit **22,569,997 background bytes (57.85%)**. They preserve
some old colour bits, so this does not establish that initialization can simply
be omitted. It identifies a possible lazy-background initialization experiment,
which must first preserve original base values and all reads/service observations.
The observer excludes scatter pixels, glyph/raster helpers and copies/publication;
it is not a complete raster-write trace or a speed measurement. Its broader
window differs from the earlier 3.94% eligible opaque-batch count. Sources and
limits remain in `current-span-overlap/`.

Both owned WinUAE processes are verified exited. Derived configurations preserve
the original nominal 040/25, JIT0, 16 MiB Fast and exact sound settings. Windows
has no active output endpoint; no muted session is claimed. Both artifact caches
remain below 4 GiB. **Production runtime, profile and packages remain unchanged
at 39.80 busy / 54.51 short fresh images/s. Sustained 50 FPS remains unachieved.**

## Partial geometry reuse and fresh production sampling, 2026-10-18

The next isolated 512-entry prototype also retains near-clipping rejection and
projected prefixes for collapsed, offscreen and general-scan polygons. Hits
restore only the written clipped/screen prefixes. Near rejection leaves screen
and edge scratch untouched; other partial hits run live fill/painting and service
callbacks. Complete positive span replay stays unchanged, and a new key
invalidates its entry before learning. The full fixed host workload exercises
**5,896 near-reject hits, 9,562 projected-prefix hits and 14,296 span hits** while
retaining complete RAM/pages and counts.

An omitted screen-prefix restore initially passes the existing geometry test.
That fixture often starts a warm comparison with scratch already produced by its
previous reference call. The retained test now changes old scratch before each
comparison and repeats the stable call to force warm replay. Both production and
the prototype pass **624 cases / 4,080 service snapshots** and all **3,501 pinned
rasters**. Deliberately omitting the partial screen restore now fails at variant
17, mode 0, warm pass 2. The original unrejected negative and the strengthened
failure are both retained; the initial test is not claimed as mutation coverage.

| Same-boot native fixed workload | Mean drawn step |
| --- | ---: |
| Unchanged production benchmark | 23.232 ms |
| Matched unprofiled canvas, production 128 entries | 23.485 ms |
| Matched unprofiled canvas, capacity-only 512 entries | 23.057 ms |
| Matched unprofiled canvas, partial-result 512 entries | 22.959 ms |

All four retain the full 1,000 PAL / 752 physics/world counts, complete fixed
RAM/pages, zero guards and zero bitplane accesses. Partial reuse adds only
**0.098 ms** beyond capacity alone, and the complete candidate is only 0.273 ms
ahead of the production benchmark. This does not justify promoting the extra
cache logic or another actual-flight qualification. No partial-cache flight FPS
or fresh-feedback public build is claimed. Evidence and verifiers remain in
`partial-geometry-cache/`; normal runtime source and packages are unchanged.

A fresh VBlank PC sample now freezes the actual current production machine core.
All **985 anchors** agree across three text sections; **884 samples** have no
overflow, stack, alignment, other-task or unmapped-core errors. Calibration again
selects stack offset 46, and the retained independent wrong-field calibration
remains rejected. Full fixed RAM/pages/counts match. The paired draw means are
**23.232 ms reference / 23.238 ms sampled**, a 6 microsecond difference.

| Containing function | Samples | Share of all samples |
| --- | ---: | ---: |
| Canvas input, including inlined replay and pixel kernels | 136 | 15.38% |
| Polygon fill | 67 | 7.58% |
| Retained clipping | 47 | 5.32% |
| Grid projection packet | 42 | 4.75% |
| Clipped segment | 30 | 3.39% |
| Paired-edge scanner | 25 | 2.83% |

Seventy-one samples lie outside the GCC core. A further linker map reproduces
the sampled executable byte for byte; every anchor agrees on the final CODE
relocation. It attributes **31 samples to `memset`**, six to storage range
resolution, two to `memcpy` and two to other support entries. Thirty ROM/device
samples remain unattributed. The initial manual linker command did not reproduce
the executable and is rejected; the verified map uses the original compiler
driver and linker configuration with map output added. This makes the Fast RAM
fill routine a concrete next measurement, alongside the canvas store/input
regions. Sample shares are periodically biased observations, not exclusive
cycle timings or additional FPS results.

Frozen core objects, raw samples, calibration identities, instruction bins,
verified map and support attribution remain in `pc-sampler-current/`. Both owned
WinUAE runs are verified exited. Host output endpoints are absent, guest sound
settings remain unchanged, and both artifact caches stay below 4 GiB. Only the
stronger geometry fixture and these results are published. No original-execution
parity coverage is added. **Production remains 39.80 busy / 54.51 short fresh
images/s; sustained 50 FPS remains unachieved.**

## Geometry-cache capacity and uncached shapes, 2026-10-18

A count-only observer of the current production renderer finds 29,037 eligible
model geometry lookups and 4,512 terrain lookups. Its 128-entry key shadow must
agree with every actual cache hit and with the final hit total. Larger shadows
are updated only when production successfully learns geometry; they predict
possible reuse, not elapsed time. The complete fixed RAM/pages and all
1,000 PAL / 752 physics/world counts remain exact.

| Direct-mapped entries | Model matches | Terrain matches |
| --- | ---: | ---: |
| 128, current | 9,991 | 2,141 |
| 256 | 11,132 | 2,270 |
| 512 | 12,406 | 2,386 |
| 1,024 | 12,593 | 2,386 |
| 2,048 | 12,595 | 2,386 |

The isolated 512-entry candidate adds **1,130,496 bytes** of Fast RAM table
storage. Both the 128-entry control and candidate compile only the changed
canvas unit without feedback; the other 171 ordered core units retain their
source/header-checked production IR and profile. No stale canvas feedback is
used. Complete host fixed workloads pass for both. Each also passes **416
geometry cases / 2,720 service snapshots** and all **3,501 pinned raster cases**,
including unusual clipping, collapsed shapes, mutable callbacks and source
aliases. Native fixed-workload RAM/pages/counts and arithmetic/Fast audits pass.

| Native fixed workload | Mean drawn step |
| --- | ---: |
| Unchanged production benchmark | 23.232 ms |
| Matched unprofiled canvas, 128 entries | 23.486 ms |
| Matched unprofiled canvas, 512 entries | 23.058 ms |

Capacity saves **0.428 ms** against its matched control, while the complete
candidate saves only 0.174 ms against production in this build. A separate
actual-flight run checks the original 16 MiB Fast configuration, nominal 040/25,
JIT0, ordinary Paula and unchanged fresh-image gates:

| Actual flight | Fresh images | Elapsed us | Images/s |
| --- | ---: | ---: | ---: |
| Paired production, busy | 750 | 18,827,749 | 39.83 |
| Larger cache, short | 150 | 2,771,948 | 54.11 |
| Larger cache, busy | 750 | 18,713,569 | 40.08 |

The candidate saves **0.152 ms per busy-flight image**, with the expected final
indexed images, scene/model counts, six Fast CPU owners and zero heap/bitplane
violations. This small gain does not justify pursuing capacity alone as the
route to 50 FPS. It is an isolated unprofiled-unit experiment, not a promoted
fresh-feedback public build. Normal source and packages remain unchanged.

A follow-up count-only observer classifies **16,998 eligible misses** as
collapsed faces, horizontal/vertical image rejection or fewer than three
near-clipped vertices. Independent 512-entry tables for those four categories
recognize **16,264 repeated complete geometry keys**. The observer executes all
original work and retains the complete fixed RAM/page hashes and counts.
These independent tables neither model a combined cache's evictions nor prove
that capturing/replaying partial geometry is cheaper. They identify a distinct
next experiment: reuse partial clipping/projection results while retaining
scratch prefixes, live painting and service observations.

Sources, controls, counters, full logs and verifiers remain in
`current-geometry-capacity/`, `geometry-capacity-trial/` and
`geometry-uncached-shapes/` under the hardware-performance build directory.
Both owned WinUAE processes are verified exited before further C compilation.
Host silence is verified through zero active render endpoints, not a claimed
muted session; guest audio emulation stays unchanged. The capacity-run setup's
initial incorrect Z3-memory assertion is corrected to the actual 16 MiB
motherboard Fast setting before disk mutation or launch. Both artifact caches
remain below 4 GiB. **Production remains 39.80 busy / 54.51 short fresh
images/s, and sustained 50 FPS remains unachieved.**

## Direct ordinary calls across source units, 2026-10-18

The entry-selection experiment now exports 560 eligible ordinary bodies and
redirects 738 AST-resolved direct calls, including 567 calls across source
units. A visible function declaration supplies each block-scope `__typeof__`
signature. Static functions remain private, and function-pointer variables and
callback addresses retain their bindings. The default transformation reproduces
the preceding 137 generated C files byte for byte; the optional export mode also
reproduces every newly tested file from its retained source/target AST.

The published `check_entry_calls.py` compiles separate C units containing global
direct calls, a same-name static function, a shadowing function-pointer argument
and a retained callback. It checks ordinary/recorded execution, exported symbols
and callback identities. Deliberately redirecting the indirect call to the
ordinary global body fails. The initial mutation targeted a different call and
did not fail; that test-development case is retained separately.

All 2,256 host complete-state pairs and their RAM/image/audio hashes pass, as do
the source/output/retained-state and corruption negatives. All 32 native variants
and the full native core retain their established hashes and counts. Fresh
strict feedback covers all 175 units. The full core takes **18.215396 seconds**,
versus 18.358894 for the preceding entry-selection snapshot: **0.143498 seconds**
saved, about 0.19 ms per drawn step. The corrected access header is included
before this new training and qualification; no old feedback crosses that change.

| Original 16 MiB, nominal 040/25, JIT0 flight | Fresh images | Elapsed us | Reported images/s |
| --- | ---: | ---: | ---: |
| Paired production, busy | 750 | 18,828,398 | 39.83 |
| Exported ordinary calls, cache off, busy | 750 | 21,596,664 | 34.73 |
| Exported ordinary calls, cache on, short | 143 | 2,959,069 | 48.33 |
| Exported ordinary calls, cache on, busy | 744 | 19,466,163 | 38.22 |

Cache-off saves only **0.225 ms per fresh image** against the preceding entry
trial and remains behind production. Cache-on matches the final indexed images,
152/752 simulation steps, 912/6,683 model calls and zero heap/bitplane violations,
but fails the unchanged **150/750 fresh-image gates**. Its strict verifier failure
is preserved. These reported rates do not qualify a production replacement or
50 FPS, and the small gain does not justify further wrapper work by itself.
The preceding same-core draw-decision diagnostic remains evidence for that
preceding snapshot; this batch does not claim a new per-step draw diagnosis.

Sources, AST archive identity, fresh counters, failures and verified process exits
remain under `model-cache-cross-entry-ast/`. `cross-review.json` records both
successful state checks and the failed flight qualification. The untimed
RAM-resident collector uses 64 MiB Fast RAM; actual flights retain the original
16 MiB, 040/25, JIT0 and ordinary Paula. Host output endpoints are absent, no C
compilation overlaps owned emulation, and both artifact caches remain under
4 GiB. Generated game C remains ignored; normal source and package are unchanged.
**Production remains 39.80 busy / 54.51 short. 50 FPS remains unachieved.**

## Capture selection at function entry, 2026-10-18

The next isolated experiment gives 1,177 functions in 137 source units separate
ordinary and recorded bodies behind their existing entry points. Both bodies
share file-scope state. Local static state, special attributes and recorder-state
writes decline transformation. Ordinary direct calls can use earlier ordinary
bodies within the same unit; callback addresses keep the original entry points.
Ordinary accesses retain production's range/owner checks without source capture.
The recorded path retains the previous recorder and callback checks.

`tools/native/model_cache/entry_capture.py` and `entry_capture_access.h` now
publish this experimental transformation and access header. Applying the module
to the retained source/target AST reproduces all 137 changed C files **byte for
byte**, including all 1,177 transformations. The published access header groups
the source offset before pointer addition, correcting an out-of-array
intermediate expression in the measured snapshot. Its separate full host/audio
comparison passes; a variable-address/length access fixture produces
byte-identical complete ELF objects with unprofiled 68040 GCC 15.2.0 before and
after regrouping. This is not a new Game profile or FPS qualification. An AST
audit resolves 2,996 active direct calls and checks 7,148 helper calls for address
escape. Four disabled target branches are reported separately. No generated
game C is added to normal source or enabled by the production build.

For the frozen measured snapshot, all 2,256 host complete-state pairs and the
established RAM/image/audio hashes
pass, as do capacity/recovery, source/output ownership, retained getter/setter
declines and deliberate input/output/replay corruption negatives. All 32 native
variants pass. The complete native core falls from **22.046640 to 18.358894
seconds**, retaining its full RAM/page hashes, 1,000 PAL / 752 physics/world
counts and zero guards/bitplane accesses. Fresh strict feedback for all 175 units
records execution of 588 ordinary and 74 recorded functions.

The actual-flight result is **not fully qualified**:

| Original 16 MiB, nominal 040/25, JIT0 flight | Fresh images | Elapsed us | Reported images/s |
| --- | ---: | ---: | ---: |
| Paired production, busy | 750 | 18,828,072 | 39.83 |
| Entry selection, cache off, busy | 750 | 21,765,411 | 34.46 |
| Entry selection, cache on, short | 145 | 2,986,774 | 48.55 |
| Entry selection, cache on, busy | 745 | 19,651,774 | 37.91 |

The cache-off path saves **4.306 ms per fresh image** against the previous
byte-role experiment, but still trails production. Cache-on final indexed
images, 152/752 simulation steps, 912/6,683 model calls, Fast RAM ownership and
zero heap/bitplane violations match. Its fresh counts fail the unchanged
**150/750 image gates**. The strict verifier's failure is retained; these timings
do not qualify a replacement or establish 50 FPS.

A separate diagnostic uses the identical profiled core and records each active
step's existing draw request and completed-world counters, without changing
decisions or adding clock reads. Cache-off has two transition steps with no new
world; cache-on has the same two plus **five steps where the main loop requested
no draw**. This reproduces the 150 versus 145 transfer counts and identifies
existing deadline-based draw suppression. The diagnostic's timings are not FPS
evidence. The drawing policy and strict fresh-count gates remain unchanged.

Actual combined ELF confirms that ordinary `record_vertices` shrinks from
12,132 to 6,034 bytes and `control_body` from 4,276 to 1,140 bytes; these ordinary
bodies have no relocations to either capture flag. Recorded bodies and entry
wrappers still contain checks. Static sizes and relocations do not attribute
dynamic costs to individual changes.

The untimed RAM-resident collector uses 64 MiB Fast RAM for its larger training
text and file copy; matching full reference/trainer hashes and counts precede
strict import. All actual flights and the decision diagnostic retain the
original **16 MiB, 040/25, JIT0**, ordinary-Paula configuration. Owned processes
are verified exited, host output endpoints are absent, and no C compilation
overlaps owned emulation. Exact sources, ASTs, counters, negatives, failed fresh
qualification and diagnostic remain under `model-cache-entry-capture-v2/`.

**Production remains 39.80 busy / 54.51 short fresh images/s. The entry-selected
cache is experimental; 50 FPS remains unachieved.**

## Separate input/output byte roles, 2026-10-18

An isolated recorder now distinguishes bytes read before their first write
from bytes written by C1EE14's model transaction. The former form the source
key; only the latter are restored during replay. The existing 256 KiB marker
array holds both four-bit masks. Conservative whole-view capture remains,
except for seven model-frame clients whose payload accesses all use recorded
scalar helpers. Retained-result getter/setter access rejects learning rather
than treating that mutable state as an unused key or replay output.

The complete host workload raises hits from 1,662 to **1,890**, with 352 misses,
14 eligibility declines and zero rejected recordings. All 2,256 complete-state
pairs, final RAM/pages and audio state/events/waveforms match. An independent
byte oracle passes 216,000 three-operation sequences, including mixed widths,
overlap, write-before-read and capacity decline. Deliberately broken read-role
tracking fails. Additional actual-cache tests verify changed-input misses,
write-only-byte reuse, exact replay outputs, untouched-byte preservation and
retained getter/setter declines. Removing either input checks or output replay
fails these tests. The complete host comparison still passes afterwards.

Fresh strict target feedback for all 175 units gives this actual-flight result:

| Paired nominal 68040/25, JIT0 flight | Fresh images/s |
| --- | ---: |
| Production, busy | 39.83 |
| Candidate, cache off, busy | 30.01 |
| Candidate, cache on, short | 41.55 |
| Candidate, cache on, busy | 32.33 |

Cache-on busy flight takes 23.195401 seconds for 750 fresh images and reports
1,869 hits / 352 misses / 35 declines. The same executable with caching off
takes 24.994833 seconds: reuse saves **2.399 ms per image**, but its off path
still costs **8.220 ms per image** more than production. This does not isolate
individual checks, register pressure, code layout or profile effects. The
candidate remains excluded. Removing recording overhead from ordinary execution
is the next substantial opportunity; more accurate keys alone are insufficient.

All 32 native variants pass. The complete native core takes 22.046640 seconds
with its established RAM/page hashes, 1,000 PAL / 752 physics/world counts and
zero guards/bitplane accesses. Actual flights retain their final indexed image
hashes, simulation/model counts, six Fast RAM owners and ordinary Paula audio.
Host render endpoints are absent; no mute session is claimed. All accepted
flight measurements use the original **16 MiB Fast RAM, 040/25, JIT0** setup.

The untimed collector initially stalls loading the trainer through both host
filesystem and native HDF routes. A preserved WinUAE dump identifies a host
access violation in the owned JIT diagnostic process. Complete Hunk parsing
and all 478,453 relocation bounds pass, with no duplicate relocation offsets.
Collection succeeds after copying the identical trainer into guest RAM and
increasing collection-only Fast RAM to 32 MiB; these two changes do not identify
the loader fault's unique cause. Reference/trainer full hashes and counts match
before the ordinary strict profile import. Collection timings are not FPS.

Source snapshots, counters, checks, failures, crash dump and verified process
exits remain under `model-cache-byte-roles/`; `verify_byte_roles_profile.py`
checks the source/profile identities and separates collector memory from the
actual-flight configuration. No C compilation overlaps owned emulation. Exact
reassembly of redundant retained listings reclaims 46,343,310 bytes this batch,
preserving their object bytes and identities. The normal package is unchanged.
**Production remains 39.80 busy / 54.51 short; sustained busy-flight 50 FPS is
still unachieved.**

## Indexed output access and miss classification, 2026-10-18

The experimental recorder now uses ordinary packed words for indexed
page/material loops and immutable indexed cockpit arrays. Source mask/pattern
reads still use the recorded accessors. Admission declines complete output
owners or 64,000-byte targets overlapping the one-megabyte source/buffer bank;
the 14 overlap negatives also check ordinary completion and admission recovery.
The published generator/cache exactly match the tested snapshot. The normal
game does not enable this experiment.

| Paired actual flight | Fresh images/s |
| --- | ---: |
| Production, busy | 39.83 |
| Candidate, cache off, busy | 31.75 |
| Candidate, cache on, short | 42.55 |
| Candidate, cache on, busy | 32.18 |

Busy time is 23.300132 seconds for 750 fresh images, versus the preceding
inline candidate's 23.869917 seconds: **0.760 ms saved per image**. The complete
core takes 22.159935 seconds and retains its RAM/page hashes, PAL/physics/world
counts and zero guards/plane accesses. All 32 native variants and 2,256 host
state pairs pass, with unchanged audio state/events/waveforms. The published
overlap tests pass in a separate complete host audit. Final machine code shows
ordinary word operations in the span loop, with recording checked at entry.

A host diagnostic classifies the first failed cache test while preserving the
complete state/audio audit:

| Parameters | Jobs | Hits | Cold | Metadata | Source word | Private prefix |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `C3B5A6` | 463 | 423 | 2 | 2 | 36 | 0 |
| `C39246` | 748 | 476 | 2 | 8 | 262 | 0 |
| `C34A58` | 748 | 512 | 2 | 194 | 40 | 0 |
| `C3B6A6` | 283 | 251 | 2 | 0 | 30 | 0 |

Private prefixes are tested after metadata/source words, so zero here means
no **first** private-prefix failure. Metadata probes find 200 retained-value
differences and six height differences (two overlap), with zero retained getter/setter calls
inside the recorded bodies in this workload. Keeping distinct complete
metadata versions raises hits only from 1,662 to 1,673. A separate guarded
retained-state omission leaves hits at 1,662: 175 failures instead reach the
frame's `-$7C` word at source offset `84184`. C1F712 explicitly resets that word
at `control` entry. The `C39246` group also has 125 first failures at source
word offset `458D8`, whose low half contains the clock tested by `model.c`.
Any narrower key must prove the consumed bits and read/write roles, and must
preserve the computed frame output and live retained state. Neither host
diagnostic is enabled in the target candidate or production.

Exact source/profile/program identities, owned process exits, disassembly,
flight logs, host negatives and diagnostics remain under
`model-cache-indexed-access/`. Both strict target imports and all final image
hashes pass. Guest Paula stays enabled; host output is unavailable, with no
established mute session. No C compilation overlaps either owned VM. Completed
programs remain losslessly compressed. Before building, 778 redundant LTO
listings were reassembled byte for byte against retained IR, reclaiming
83,914,765 bytes while preserving their identities and all original evidence.

**Production remains 39.80 busy / 54.51 short fresh images/s. 50 FPS is open.**

## Fresh cache profiles and inactive cost, 2026-10-18

The actual cache now has fresh target arc feedback. An isolated source tree
contains the exact previously tested wrappers, with equivalent local includes.
All source/header identities, compiler options, function CFGs and counter
extents use the existing strict profile format and checks. No old feedback is
applied to changed code. Each native trainer matches the complete reference
RAM/page hashes and 1,000 PAL / 752 physics/world counts before import. Training
time is not an FPS result.

| Actual flight candidate | Short fresh images/s | Busy fresh images/s |
| --- | --- | --- |
| Initial plain GCC/LTO cache | 29.65 | 22.88 |
| Same cache with fresh target PGO | 40.24 | 30.38 |
| Direct counter masks and caller-guarded hooks, fresh PGO | 40.64 | 30.95 |
| Scoped guards in three simulation modules, fresh PGO | 40.95 | 31.15 |
| Captured storage accessors forced inline, fresh PGO | 40.98 | 31.42 |
| Same inline source, trained with caching disabled | 39.85 | 29.55 |
| Production reference | 54.56 | 39.80 |

The direct mask replaces per-byte exclusion loops with comparisons against
the two possible frame-counter words and `LIST_COUNT`. It retains every other
bit and supports odd frame alignment. The actual function passes **5,242,370
independent byte-oracle cases**. Callers now avoid inactive prefix, pixel and
span recording calls. Both changes preserve 32 native complete-state variants,
the complete deterministic native core, all 2,256 host full-state model pairs,
audio state/events/waveform hashes, capacity/recovery and corruption negatives.
They are published in `tools/native/model_cache/`; the mask oracle is runnable
through its `check_counter_masks.py`.

A separate same-executable comparison measures **30.54 busy images/s with
caching disabled and 30.38 with it enabled**. The original production reference
again measures 39.80. Thus most of the deficit persists without learning,
lookup or replay. The compiler and LTO options match production; the fresh
profile was collected with caching enabled. This run does not separately
attribute the remaining cost to access checks, register pressure, profile
distribution or other source instrumentation.

Machine-code inspection rules out one proposed change: the portable byte
expression for source longwords already folds into native longword access.
Changing its spelling is not an established performance opportunity.

A further isolated snapshot uses ordinary accessors in `frontend.c`,
`flight.c` and `flight/records.c`. Clang AST locations identify all 76 function
definitions. Each receives an entry guard: if a recording calls one of these
functions, learning is rejected before its ordinary work continues. This keeps
an unobserved foreign call from admitting an incomplete key. A forced foreign
call proves rejection and ordinary execution; all 2,256 host state pairs and
audio events still match, with no additional workload rejections. The native
trainer and 32 native variants also match. Actual busy flight is **30.73/s
off / 31.15/s on**, versus the paired production reference's 39.83/s. The small
change is insufficient; these three modules do not account for most of the
remaining deficit. The scoped experiment remains in ignored build evidence
and is not enabled in production.

The collected access-arc ranking points especially to `render/chunky.c`:
its longword load/store helpers have arc magnitudes 898,366 / 802,772. These
are a ranking aid, not exclusive timings. Actual final-code inspection finds
out-of-line `native_storage_load/store16/32` helpers. Even the inactive
longword-load path allocates twelve stack bytes, saves a register, resolves its
argument and tests capture state before its one load, then restores the stack.
The plain storage accessor is a packed load expression. Restoring inexpensive
accessors is a more specific next target than guessing further simulation
modules. The evidence is retained as `access-arc-ranking.json`,
`storage-helper-symbols.txt` and `storage-load32-disassembly.txt` in the scoped
case. No additional speed gain is claimed from this inspection.

The follow-up forces the four captured word/longword accessors inline in
both packed and portable header branches. All source-touch and range checks
remain. The final linked ELF contains no separate generic storage accessors.
The deterministic core falls from 22.932253 to 22.729674 seconds; actual busy
flight improves from 31.15 to **31.42/s**, with **30.93/s off** and **39.83/s**
for the paired production reference. Short flight is 40.98/s. This is a small
experimental improvement, not a production gain or a solution to the deficit.
All 32 native variants, complete core RAM/pages and 2,256 host state pairs
still match, including ordinary audio state/events/waveforms and the deliberate
corruption negative. `instrument.py` now reproduces this exact header change
through `inline_storage_accessors`. The tested snapshot and complete evidence
are retained under `model-cache-inline-storage/`.

A controlled training comparison reuses the exact same 175 source units,
headers, CFGs and metadata identifier. Only the non-profiled benchmark entry
adds a runtime option to decline cache transactions. Target counters confirm
zero recording, lookup and replay activity during that training pass. Its
fresh, strictly imported profile gives **31.05 busy images/s off / 29.55 on**,
with 39.85/s in the short flight and 39.83/s for the paired production reference.
The deterministic cache-enabled core takes 24.196622 seconds. Native variants
and complete core state/images still match; the identical source retains the
inline snapshot's full host/audio audit. This does not recover the deficit;
the cache-enabled training profile remains better. Evidence and verification
are retained under `model-cache-profile-off/`.

The next specific access distinction is owned indexed output versus source
storage. `chunky.c`'s `load_four`/`store_four` and `canvas_span.h`'s span accessors
still use generic source-recording accessors for indexed pages/materials and
immutable indexed cockpit arrays. Their hot loops warrant separate ordinary
word accesses, with output/source ownership and overlap admission proved before
removing capture checks. Source mask/pattern reads must retain recording. No
performance gain is established for that change yet.

Snapshots, target metadata/counts, strict imports, native programs, final
machine-code inspection, configs and actual-flight logs remain under
`model-cache-target-profile/`, `model-cache-fast-mask/` and
`model-cache-scoped-guards/` in the hardware
performance directory. `verify_cache_profiles.py` checks the retained evidence.
Both actual flights retain their final image hashes, 152/752 scene frames,
912/6,683 model calls, zero allocation/plane guards and Fast-only CPU buffers.
Ordinary Paula remains enabled. Host output is unavailable through zero active
Windows endpoints, with no established mute session. Timing processes are
identity-checked and verified exited; no C compilation overlaps them.

Compiler storage briefly exceeded the artifact allowance during the first
training build; that was corrected. Completed programs/RAM and inactive tools,
compatibility checks, CFG files, maps and old telemetry retain verified lossless
copies. Duplicate successful LTO listings and ELF conversions were pruned
while retaining exact IR/Hunks, source snapshots, profiles, final programs,
RAM, logs and failures. The production package remains unchanged.
The inline build briefly exceeded the storage budget too; verified duplicate
compiler listings/conversions were pruned and completed programs compressed.
Inactive fetched SDL2 test assets are retained losslessly with a restore
manifest; restore them before using that dependency's tests.

**The best released busy-flight result is still 39.80 fresh images/s.
50 FPS remains unachieved.**

## Bounded live cache and first flight result, 2026-10-18

The components now form an actual bounded native cache. It learns source
words, ordered raster operations and explicit scratch prefixes, then checks
incoming state before replaying onto the current indexed buffers. It preserves
the three source counter deltas, canvas counters, semantic mode and retained
result. The fixed startup storage has 32 entries, each bounded to 2,048 source
words, 2,048 eight-byte spans and 4,096 incoming/output prefix bytes. There is
no gameplay allocation or captured packet/image asset in the flight cache.
The implementation and focused tests are in
[`tools/native/model_cache/`](../tools/native/model_cache/README.md).

Unlike the earlier four-bit recorder, this recorder retains all eight input
bits. It preserves nibble-clearing operations and material OR operations on
high-valued backgrounds. All 32 native ordinary/learned/replayed comparisons
match complete source, canvas, indexed-owner and retained state, using both
pages, counter wrap, scratch sentinels and full-byte pixel/material values.
Warm lookup plus complete replay measures:

| Native control case | Ordinary call | Warm cache call |
| --- | --- | --- |
| First fixture, 418 words / 94 spans / 372 prefix bytes | 5.709 ms | 1.678 ms |
| Second fixture, 529 words / 443 spans / 2,040 prefix bytes | 12.518 ms | 4.060 ms |

These alternate four sixteen-call rounds. They include lookup and replay;
their warm savings do not establish a flight improvement.

On the complete host workload, ordinary execution, full-state differential
execution and replay-only execution retain both normal hashes and all counts.
All 2,256 model calls match complete state. The page-specific bounded cache
has 1,671 hits / 585 misses, no capacity rejections, at most 533 source words,
629 ordered spans and 3,008 prefix bytes. Independent compiler observers check
source first-touch coverage, private inputs and scratch-write containment.

The explicit audio guard accepts only the known service's original channel
descriptors/slots, owned audio arena records and waveform extents, and zero
program delay throughout each reachable voice chain. Unknown or programmed
states keep ordinary rendering and sound. Source capture is suspended around
the owned audio callback. With one forced tick/advance at each model's first
checkpoint or boundary, ordinary/differential/replay-only runs retain complete
RAM, pixels, audio state and typed events with waveform hashes. Of 2,256 calls,
2,242 are eligible and 14 decline; the cache has 1,662 hits / 580 misses. The
deliberately extended workload has 3,256 logical audio ticks. The later guard
audit observes 1,385 events with identical event/state hashes in all three
runs; its observer also covers ordinary events outside model calls.

Focused tests exhaust source words, spans and prefix storage, check ordinary
completion, first-touch cleanup and subsequent cache recovery. Another 1,280
varied-byte cases cover nibble clearing, material OR, high-byte fills and
general cross-bit maps. Bad descriptor/output/slot/owner/buffer/program/sample/
link states decline admission. Deliberately corrupting a replayed scratch
result fails the complete-canvas check at model call 14.

**The first actual flight candidate regresses and is not selected.** It uses
plain GCC/LTO with recording hooks across the core; production has its checked
target PGO profile. The paired nominal 040/25 JIT0, ordinary-Paula run gives:

| Flight | Production | Live-cache candidate |
| --- | --- | --- |
| 150 short-flight fresh images | 54.56/s; 2.749208 s | 29.65/s; 5.058137 s |
| 750 busy-flight fresh images | 39.80/s; 18.842737 s | 22.88/s; 32.774339 s |

The candidate's busy flight has 1,652 hits / 580 misses, with 2,232 eligible
calls and 24 ordinary declines. Both final flight images, 152/752 simulation
steps, 912/6,683 model calls and zero heap/plane guards match. The fixed-clock
native core retains its known complete RAM/page hashes and 1,000 PAL / 752
physics/world counts, but takes 31.494044 s; this also fails to improve on
production. Actual-flight complete RAM hashes differ with elapsed audio time.
The run does not isolate profile, inactive-hook, learning and replay costs.
A fresh target profile and lower recording overhead remain required before
judging or promoting the optimization. No speed gain is inferred from warm
fixture calls.

Evidence remains under `model-native-live-cache/`, `model-live-cache-workload/`,
`model-live-cache-audio-guard/`, `model-live-cache-audio-guard-limits/` and
`model-live-cache-flight/` in the hardware performance directory.
`verify_live_model_cache.py` checks source/program identities, workload and
negative results, exact owned exits, config, hashes, counts and flight rates.
Both native programs pass Fast-only Hunk and integer-reference audits. Flight
code/state/stack/assets/heap/indexed buffers report Fast RAM; Paula retains its
separate Chip pool. Windows has zero active render endpoints, so output is
unavailable, with no established mute session. No C compilation overlaps either
owned timing process. Completed binaries and fixture RAM retain byte-checked
compressed copies; failed builder attempts remain preserved. Both artifact
caches remain bounded separately.

**Production Game remains unchanged at 39.80 busy / 54.51 short fresh images/s.
50 FPS remains unachieved.**

## Word-based byte comparison and scratch-copy cost, 2026-10-18

The normal Amiga memory runtime now supplies `memcmp` alongside its CPU
copy/fill routines. Complete big-endian longwords preserve unsigned-byte
ordering; a byte tail avoids reading beyond the supplied length. The 020+
packed storage accessor permits arbitrary byte alignment. No division,
allocation, game-state change or additional Chip RAM is introduced. This
replaces the CRT byte loop used by the RTG palette comparison; existing
geometry caches already use their own word comparisons.

One paired real-speed WinUAE 68040/25, JIT0 run gives:

| Flight | Baseline | New comparison | Time saved per fresh image |
| --- | --- | --- | --- |
| Short, 150 fresh images | 53.57/s | 54.51/s | 0.321 ms |
| Busy, 750 fresh images | 39.26/s | 39.80/s | 0.347 ms |

The baseline SHA-256 is
`181c3afef3ade25d67b600ae3068f0a2fbfb8142ae98bd66a975cc45806baf18`;
the new normal Game is
`0e126af74d94cba5eee94ec44748609b55fc7f65cbdf05ae553cee2b6428da2a`.
Both flights retain their final indexed image hashes, 152/752 simulation steps,
912/6,683 model calls and zero heap violations. The full core check retains
its known complete RAM/image hashes and 1,000 PAL / 752 physics/world counts,
with zero bitplane accesses. Actual-flight RAM hashes differ with wall-clock
audio service; this does not claim identical complete flight RAM.

The actual linked comparison passes **15,168 native cases**, including equal
and self comparisons, all eight byte alignments, zero length, tails,
first/middle/last differences and unsigned ordering. The same body passes the
independent host byte oracle:

```console
clang -std=c11 -O2 -fno-builtin-memcmp -Isrc tools/native/native_amiga_compare_test.c -o build/amiga-hardware-performance/compare-host.exe
build/amiga-hardware-performance/compare-host.exe
```

For the native test, compile that source with the normal vbcc target flags
and `-DCOMPARE_NATIVE`, then link the normal `platform/amiga_memory.o` and
`-lamiga` using the Fast RAM linker configuration. Its volatile function
pointer calls the linked runtime symbol. Native allocation/copy/fill,
storage and division checks also pass. The 020/060 memory bodies compile
and pass integer-reference audits; their runtime speed is not measured.

A separate native experiment rejects a whole-scratch key on cost. For the
complete **53,620-byte** private scratch buffer, two rounds of 32 calls give:

| Operation | Mean per call |
| --- | --- |
| Previous CRT `memcmp`, equal buffers | 26.624 ms |
| Dedicated word comparison, equal buffers | 4.297 ms |
| One Fast RAM copy | 0.570 ms |
| Word comparison plus copy | 4.851 ms |
| Two copies, miss-cost surrogate | 1.128 ms |

First/middle/last mutations are rejected and copied results are checked in
full. These are isolated costs, not FPS or a complete cache implementation.
The earlier host full-scratch key's 1,797 hits do not make its native scan
cheap enough. A smaller bounded key and output remain necessary.

Evidence is retained under `build/amiga-hardware-performance/compare-runtime/`
and `private-copy-cost/`; `verify_compare_runtime.py` checks program/source
identities, logs, state/image guards, config and exact owned process exits.
Ordinary guest Paula stays enabled. Windows has zero active output endpoints,
so host output is unavailable; no established mute session is claimed. Neither
run overlaps C compilation. Generated assembly is retained losslessly with
decoded hashes. Earlier dated sections below describe their historical builds.
**Busy flight still needs 5.123 ms per image removed; 50 FPS remains open.**

## Native prefix production and audio interleaving, 2026-10-18

The explicit array-prefix notifications now execute in the actual native
canvas. A plain GCC/LTO diagnostic rebuilds that unit and its collector while
reusing 171 verified core units. All **32 variants** preserve complete source,
canvas, indexed-owner and typed/retained results, as well as the existing source
end commits. Reconstructing each variant's entire incoming scratch buffer with
the produced final prefixes matches the complete ordinary native result.

| Native input | Scratch prefixes | Source words |
| --- | --- | --- |
| First control fixture | 372 bytes: 192/60/40/0/80 | 418 |
| Second control fixture | 2,040 bytes: 72/72/48/1,608/240 | 529 |

Parts are input/clipped/screen/intersections/edges. Tests include both pages,
counter wrap, varied current pixel/material values and nonzero scratch
sentinels. Omitting the first changed prefix fails at scratch byte zero;
independently omitting a source write still fails at `$C456E6`.

Four alternating sixteen-call rounds give disabled/recorded control means
**5.539/9.266 ms** and **11.988/18.031 ms**. These modified unprofiled cores
include source recording and prefix-count production. They are not production
flight costs and do not include live cache learning/lookup/replay. Native
source and program identities, complete state checks and timings remain in
`model-native-private-prefix/`, checked by its `verify.py`. The actual tested
worker/entry are published beside the diagnostic canvas patch.

A separate host audit measures actual hardware-path `native_audio_tick` and
`native_audio_advance` accesses through the existing native-inline adapter and
independent compiler observer. Declared waveform buffer spans are also reads.
Over 1,000 ticks/advances it observes **47,506 source bytes read / 124 written**,
versus **4,006 / 1,102 model bytes** and **1,164 conservative model key words**.
The audio domains do not intersect model writes or key words. Model execution
accesses no private frontend/audio state or audio binding and calls no audio
tick/advance directly. Both full-state replay checks retain the normal hashes.
Injecting an overlap into the diagnostic set is detected independently.

The next experiment delivers one real audio tick/advance at the first
cooperative checkpoint of every model pass, or its end if no checkpoint occurs.
Cached replay delivers that callback before its net writes. Ordinary execution,
full-state differential replay and replay-only runs all agree on:

- Complete RAM hash `8ffbbdc4cf274e306ea98fc95bdf80c91dd30fb62b1707567273913e19a6c108`
  and the unchanged normal workload pixel hash.
- 752 world/physics steps, 1,000 PAL services, zero guards and 3,256 logical
  audio ticks, including the deliberate per-model injections.
- All **1,813 typed audio state/event pairs**, including waveform-byte hashes,
  and matching final normalized audio state. Host pointer padding is excluded
  from this typed audio comparison; source/canvas/indexed bytes remain complete.
- The same 1,813 cache hits / 443 misses and varied-background comparisons.

The ordinary run delivers **1,312 callbacks inside render checkpoints**, plus
944 forced at model boundaries. Replay-only uses 374 render checkpoints and
1,882 boundaries, preserving the same audio results. A second diagnostic
corrects the initial counter labels, which had classified callbacks by active
capture rather than actual delivery site. The observed audio write domain grows
to 140 bytes; model/key intersections remain zero. Skipping replay's callback
fails complete source state at job six, offset `$918BF`.

Evidence and focused verification remain in `model-audio-domain/`,
`model-audio-interleave/` and `model-audio-interleave-sites/`. These are host
model/audio experiments, not a wall-clock `audio.device` flight or a runtime
eligibility guard for arbitrary voice programs/aliases. The real callback also
updates device state and copies waveform bytes into its separate Chip pool.
The cache still needs an explicit eligible-service contract and bounded native
integration before ordinary-Paula flight timing.

The owned native process is verified exited with Fast-only Hunks, integer
audits, CACR `80008000` and exact sound settings. Windows output was unavailable
through zero endpoints, with no established mute session; the native prefix
probe opens no Paula session. No C compilation overlaps it. Reused RAM,
completed programs and generated wrappers retain byte-checked compressed
copies; failed diagnostic builder attempts and prior programs remain preserved.
**Production Game is unchanged: 39.80 busy / 54.51 short fresh images/s.
50 FPS remains unachieved.**

## Conservative private scratch prefixes, 2026-10-18

The host model replay now tests complete prefix keys/restores for each of the
five `NativeCanvasScratch` arrays. Every restored prefix byte is an incoming
key byte, including unwritten gaps. Other private writes, real initial reads,
live counters and retained results keep their existing ownership. This avoids
assuming that temporary scratch is dead or that unchanged writes can be dropped.

Compiler-observed writes define prefixes of at most **3,000 total bytes**.
Adding explicit renderer stage counts gives a conservative **3,008-byte**
bound. The actual canvas unit is rebuilt through the native inline storage
adapter and independent compiler load/store observer; all observed private
writes fit those explicit bounds. Counts cover input, near clipping, projection,
geometry reuse, edge setup, and paired/general intersection paths. The reusable
diagnostic patch is in
[`tools/native/private_scratch_prefix/`](../tools/native/private_scratch_prefix/README.md).

Both versions preserve **1,813 hits / 443 misses**, complete workload RAM/page
hashes, 752 physics/world steps, 1,000 PAL services and zero guards. All 1,813
varied-background full-state comparisons and replay-only runs pass. They reject
**442,004 / 442,164** individual prefix-byte mutations. Up to 1,460 included gap
bytes remain protected by the key. Omitting a gap from that key is detected;
corrupting an otherwise unwritten restored gap fails the complete canvas at
job 591. Omitting the explicit screen-prefix notification also fails against
the independent observed writes. A Python bootstrap failure before canvas object
generation is retained; the corrected build imports the IR parser's dependency.

A separate nominal 040/25 JIT0 probe measures a real exported **3,000-byte**
prefix set across the five arrays:

| Operation | Mean per call |
| --- | --- |
| Packed-word key comparison | 0.498 ms |
| Linked runtime `memcmp` key comparison | 0.510 ms |
| Prefix restore | 0.071 ms |
| Word comparison plus restore | 0.552 ms |
| Complete incoming snapshot plus final prefix copy | 0.632 ms |

These include three 32-call rounds. All 3,000 prefix-byte mutations are
rejected by both comparators. Ten outside-prefix suffix changes remain live,
copy guards pass and the reconstructed **complete 53,620 bytes** match. The
exported fixture has 1,360 included gaps; the 1,460 figure above is the full
workload maximum. A deliberately changed outside-prefix expected byte fails
the native complete-state comparison at byte 192.

The native probe treats host snapshots as **opaque bytes**. It does not execute
native model control or the explicit native producer, and therefore does not
establish their ABI/behavior integration. The diagnostic patch also applies to
the current native canvas, but that marked native canvas remains uncompiled.
Native producer/control qualification, metadata/counter handling, live service/
audio eligibility and an ordinary-Paula flight measurement still remain.

Evidence, host adaptations, packet, native program/config and the focused
`verify.py` are retained under `model-private-prefix-key/` and
`model-private-prefix-tracked/`. The owned native process is verified exited,
with Fast-only Hunks, integer audits, CACR `80008000` and exact guest sound
settings. It opens no flight Paula session. Host output is unavailable through
zero active endpoints; no established mute session is claimed. No C compilation
overlaps the timing emulator. Current generated IR/CFG/counts, inactive Linux
objects and older completed programs retain lossless copies; decoded program
deltas preserve the prior physical basis and each target identity. Original
media, sealed recordings/configs, failing cases and settings are preserved.
**Production Game remains 39.80 busy / 54.51 short fresh images/s. 50 FPS is
unachieved.**

## Bounded raster learning, 2026-10-18

A bounded ordered span recorder now provides a native alternative to the
host prototype's full pixel-map clear/composition/scan. It retains actual
four-bit operations, skips identities and merges only consecutive adjacent
spans with identical plane/operation. Overlapping writes keep their order.
The reached workload uses solid writes; the implementation and its tests
also preserve all 384 canonical keep/XOR/cross-bit operations.

An initial linked row-run compositor passes the complete host/native oracles
but is rejected for learning cost: **19.311 / 13.495 ms** on the two larger
captured streams. Recording ordered spans is cheaper:

| Stream | Calls / ordered records | Learn ordered | Replay ordered | Replay composited |
| --- | --- | --- | --- | --- |
| `C39246 / 4200` | 959 / 329 | 4.598 ms | 1.861 ms | 2.006 ms |
| `C34A58 / 4200` | 528 / 484 | 2.689 ms | 1.655 ms | 1.209 ms |

These are isolated real-speed WinUAE 040/25 JIT0 costs, not complete model
calls or flight savings. Each measurement has three eight-call rounds.
Learning includes begin, append/adjacent merge and final output copy. Replay
uses the same native span kernels and varied current backgrounds. Complete
pixel expectations come from the independently checked composited operations
for the identical original input stream. The other two streams also pass.

Joining caller and recorder with forced capture inlining removes the per-span
function call but gives mixed results: learning becomes **4.329 / 2.766 ms**,
with essentially unchanged replay. This does not justify adopting that build
layout. The simpler separately compiled recorder is retained in
[`tools/native/raster_span_recorder/`](../tools/native/raster_span_recorder/README.md).

Both host full-workload runs retain complete RAM/image hashes, 752 physics/
world steps, 1,000 PAL services, zero guards and **1,813 hits / 443 misses**.
All 443 learned programs match the old pixel-by-pixel operation oracle; the
1,813 varied-background full-state comparisons and replay-only run pass.
The maximum is **629 ordered records**, or 5,032 output bytes, in a fixed
**65,552-byte** working recorder. No completed image is cached.

The host tests also pass 1,024 generated workloads. Both native recorder
builds pass all **2,359,296 operation compositions**, **46,080 byte-application
cases** with alignments/guards, 32 generated workloads, repeated resets,
invalid extents, capacity and recovery. Corrupting the first output operation
is detected by the host and both native runs. Native code/data Hunks require
Fast RAM and integer-reference audits pass.

Sources, independent host adapters, traces, exact native programs/configs,
timings and focused verifiers remain in `raster-learner/`,
`raster-span-recorder/` and `raster-span-recorder-inline/` under the hardware
performance evidence directory. The three owned processes are verified exited;
no C compilation overlaps them. Guest exact sound settings are preserved, but
these probes do not open a flight Paula session. Windows has zero active
output endpoints, so no established mute session is claimed. Inactive generated
objects and completed programs retain byte-checked gzip copies.

Source/private learning, bounded cache storage and actual service/audio
eligibility still require integration and ordinary-Paula flight measurement.
The next private-state experiment should key and restore conservative written
array prefixes, retaining incoming values for any extra restored bytes; the
full-scratch scan remains too expensive. **Production Game is unchanged at
39.80 busy / 54.51 short fresh images/s; 50 FPS remains unachieved.**

## Bounded capture and private-state keys, 2026-10-17

Three private native revisions reduce source-recording work without changing
the ordinary control result. A sixteen-entry containment cache skips a large
storage view only after its entire word range has been captured in the current
transaction. It resets at each recording start. Packed accesses inside proven
model/clip views then use their existing raw loads/stores; scalar and generic
copy paths retain capture. Finally, source-bank scalar accesses record their
validated logical offset directly, covering at most two words. Fallback
pointers retain the general range check. No arithmetic or drawing detail changes.

| Native revision | Input 0 disabled / recorded | Input 1 disabled / recorded | Recording extra, inputs 0 / 1 |
| --- | --- | --- | --- |
| Prior byte collector in LTO | 5.813 / 11.988 ms | 12.280 / 23.501 ms | 6.176 / 11.221 ms |
| Contained views | 5.785 / 11.030 ms | 12.260 / 22.231 ms | 5.246 / 9.971 ms |
| Raw accesses inside captured views | 5.338 / 10.090 ms | 11.152 / 19.737 ms | 4.753 / 8.586 ms |
| Validated scalar offsets | 5.504 / 9.225 ms | 11.938 / 17.947 ms | 3.721 / 6.009 ms |

Recording extra is about **53–57% below the first bitmap recorder**. Disabled
timings also vary, so use the complete recorded-call times when comparing
revisions. These remain modified unprofiled cores, not production flight
timings. The three completed nominal 040/25, JIT0, real-speed runs preserve
all **32 variants**, complete source/canvas/indexed owner, return state and
source end commits. The omitted-write negative still fails at `$C456E6`.
Program segments require Fast RAM and integer audits pass.

Independent host audits rebuild all 178 game units through each actual native
accessor revision, adapting endian leaf operations only. They pass respectively
**14,033,184 / 13,831,638 / 14,141,828** differential source-word checks and
retain **1,813 varied-background pairs**, both complete workload hashes and
zero guards. The range cache recognizes **160,414 of 172,660 large view calls**;
replay-only recognizes 43,519 of 46,323. Each missing-control-word negative is
detected at job one. Focused helper checks cover range overlap/eviction/reset,
invalid ranges, every scalar alignment and the source-bank end.

A separate compiler-observed private-state diagnostic identifies **68 initial
input bytes**, all renderer metadata: atmosphere activation, width, raster
height/suppression, component layout/envelope, disjointness, semantic mode and
presented page. **No initial scratch-array reads occur over the learned misses.**
This is reached-path evidence, not a general scratch-lifetime proof. Adding
the initial value of every written private byte to the existing key retains
**1,813 hits / 443 misses**. Adding the entire 53,620-byte scratch buffer retains
**1,797 / 459**. All modes pass full-state varied-background comparisons and
replay-only workload hashes. This permits testing coarse private snapshots
without assuming they are cheap; native comparison/copy costs remain unmeasured.

Evidence and focused verifiers are in `model-native-capture-range/`,
`model-native-capture-view-raw/`, `model-native-capture-scalar/`, their matching
`model-inline-*-audit/` folders, and `model-private-{output,full}-key/`.
All owned emulators are verified exited; no C compilation overlaps them.
Guest exact audio settings are unchanged. Windows output remains unavailable
through zero active endpoints, with no established mute session. Complete
old/new object and negative-program deltas, inactive Linux objects and reports
remain retained within the separate 4 GiB caches.

Native private comparison/copy timing, efficient raster learning, the live
audio/callback contract, bounded Fast storage and normal-Paula flight timing
still remain. **No production source or package changes: busy flight remains
39.26 fresh images/s; 50 FPS is unachieved.**

## Actual native source capture, 2026-10-17

The private recorder now runs through the actual native inline byte, word and
long accessors, bounded storage views and raw clip copies. All 172 core units
are rebuilt with plain GCC LTO. Each aligned source word is captured once,
with its incoming and final value; only previously touched markers are cleared.
The two native inputs collect **418 / 529 words**. All sixteen variants per
input preserve complete source, canvas, indexed owner and typed/retained return
state. Committing the collected words onto the incoming source reconstructs
the complete ordinary result. Omitting a changed word is detected at
**`$C456E6`**. This proves reached source writes, not input completeness by itself.

Native recording overhead includes marker clearing, first/final capture and
the actual control call, subtracting recording-disabled calls in the same
instrumented executable:

| Marker / collector | Input 0 extra | Input 1 extra |
| --- | ---: | ---: |
| 32 KiB bitmap | 7.853 ms | 13.863 ms |
| 256 KiB byte markers | 6.182 ms | 11.230 ms |
| Byte markers, collector included in LTO | 6.176 ms | 11.221 ms |

Byte markers reduce overhead by roughly **19–21%**. Making the collector visible
to LTO provides no material further saving. The latter executable's disabled
calls take **5.813 / 12.280 ms**. These are modified unprofiled cores, not a
paired release-build regression measurement. Private/raster learning and live
callback eligibility are still excluded. **These per-access recorders remain
too expensive to integrate on the strength of warm replay timings alone.**

An independent host audit rebuilds all **178 game units** through the native
inline address resolver and identical byte-marker hooks, adapting only the
endian leaf accesses. Compiler observers check source loads, stores and bulk
operations before they occur. The differential workload passes **14,033,184
word checks**, including native inline byte accesses; replay-only passes
3,953,141. All **1,813 varied-background pairs** preserve complete state and
both full workload hashes. Omitting the control-stream word fails at job one.
The existing differential owner/main/affine retain uninstrumented portable
scalar exports; they do not replace accessors in the observed game units.

Evidence and focused verifiers are in `model-native-capture/`,
`model-native-capture-byte/`, `model-native-capture-lto/` and
`model-inline-tap-audit/`. The three owned 040/25, real-speed, JIT0 runs are
completed and verified exited. All program segments require Fast RAM; integer
audits pass. Exact guest sound settings remain unchanged. Windows again has
zero active audio endpoints, with no established mute session. No C compilation
overlaps an owned timing emulator. Old diagnostic traces and duplicate runtime
files remain losslessly retained within the two separate 4 GiB caches.

The next recorder work should reduce checks at proven bounded operations,
using the independent input audit to catch omissions. Native private capture,
audio/callback qualification and complete flight timing still remain.
**Production source/packages are unchanged: busy flight remains 39.26 fresh
images/s and 50 FPS is unachieved.** No original-execution coverage is added.

## First-touch source transactions and C capture, 2026-10-17

A private transaction records each aligned source longword on its first read
or write, then records its final value. Live frame/list counters and draw-page
binding retain explicit masks and counter deltas. This replaces the ordered
source journal with a final commit, alongside the preceding raster operations.
It requires a service contract that permits no observation of intermediate
rendering state; that contract is not yet qualified for production.

The conservative word key recognizes **1,818 hits / 438 misses over 2,256 host
control passes**. All hits pass varied-background comparisons of complete
source, canvas, indexed owner and typed/retained results. Differential and
replay-only workloads retain the complete RAM/page hashes, 752 world/physics
steps, 1,000 PAL services and zero guards. The two exported transactions use
**336 / 468 words**, retaining 1,338/1,866 input bytes after masks.

The native test validates all sixteen page/counter/pixel/scratch variants per
input: eight replay and eight decline the conservative key and run ordinary
control. All variants preserve complete state. Every one of the **3,204 included
input bytes** rejects a mutation. A corrupted raster operation is rejected;
omitting one collected word fails at **335/336 words**. Positive and both
negative modes use the identical executable.

| Input | Ordinary control | Commit + raster | Word check + commit + raster | Warm saving with check |
| --- | ---: | ---: | ---: | ---: |
| `C39246 / 4200` | 2.900 ms | 1.284 ms | 1.487 ms | 1.413 ms |
| `C34A58 / 4200` | 6.380 ms | 1.317 ms | 1.635 ms | 4.745 ms |

A separate native collector uses a 32 KiB bitmap and `BSET` to collect exactly
the same incoming/final words and counter deltas from captured storage accesses.
Subtracting its unchanged trace executor gives **12.321 / 21.325 ms** overhead
for the original portable access streams, or **5.599 / 9.346 ms** for adjacent
accesses combined up to four bytes. The latter are optimistic synthetic streams,
not native compiler-access evidence. Collector timings exclude actual control,
native hook insertion and private/raster capture. Warm timings exclude learning,
pooling and full runtime eligibility. Neither table establishes a flight gain.

The next host experiment replaces compiler-based source collection with C
scalar accessors and bounded storage views. An independent compiler observer
checks that every actual source word was captured before access, including bulk
operations. It catches a missing raw clip-cache copy into `POLY_VERTICES` at
**job 1,055**. Adding a bounded tap to both sides of `clip_copy` corrects it.
The initial failing source, objects, executable and log remain retained.

The corrected C path passes **14,748,712 compiler word checks** in the
differential workload and 4,151,729 in replay-only execution. It uses at most
**532 words**, recognizes **1,813 hits / 443 misses**, and passes complete-state
comparisons with varied pixels plus both final workload hashes. Deliberately
omitting the control-stream word is detected at job one. This qualifies reached
host C paths; native inline byte accesses, private capture and arbitrary
path/alias/callback coverage still require qualification.

The callback audit also finds that `audio_service` reaches `native_audio_tick`
and the source voice sequencer. It reads/writes source audio records as well as
native Paula/voice state. It must remain live; a future cache must establish
disjoint rendering/audio accesses rather than declare it source-free.

Evidence remains in `model-first-touch/` and `model-c-tap/`, checked by their
`verify_model_first_touch_probe.py` and `verify_model_c_tap_probe.py` tools.
The completed owned nominal 040/25, JIT0, real-speed native run retains CACR
`80008000`, Fast-only Hunks, the arithmetic audit and exact sound settings, and
is verified exited. Host output was unavailable through zero active Windows
endpoints, without an established mute session, checked before test logs exist.
Complete historical negative executables remain reconstructible byte for byte
from their retained positive binaries and checked XOR deltas.

**No production source/package or actual-flight FPS change: busy flight remains
39.26 fresh images/s and 50 FPS remains unachieved.** No new original-execution
parity coverage is claimed.

## Retained model raster operations, 2026-10-17

A private prototype composes the existing unfogged four-bit pixel operations
into row runs. It retains fills, keep/XOR masks and the mask-blit's bit-3-to-bit-2
copy, applying them to the current destination pixels. It does not retain a
completed image. Ordered source writes/live counter additions, typed scratch
writes, canvas-counter deltas and retained results are kept separately.

All **2,359,296** operation-composition checks pass. A full host workload records
**2,006 hits / 250 misses over 2,256 control passes**, with no unsupported cases.
Every hit compares ordinary execution against replay using varied initial pixel
and material values. Complete source storage, canvas, indexed owner and typed/
retained results match. Restoring the real background and applying the same
operations retains the complete workload RAM/page hashes, 752 world/physics
steps, 1,000 PAL services and zero guards. A separate replay-only workload also
matches. Corrupting one retained operation fails at job eleven.

The observed private inputs add at most **68 bytes** to the existing source
dependencies; at most **2,196 private bytes** are written. The largest observed
raster result has **578 runs covering 31,984 pixels**. Two diagnostic exports
contain 181/219 runs and 93/145 typed scratch longwords, occupying 3,704/4,728
bytes. An initial exporter rejects the temporary indexed `semantic_only` field;
the corrected format retains that named scalar separately from scratch. The
rejected export and executable remain available.

The native oracle passes **sixteen variants per input**: both pages, source and
canvas counter wrap, varied pixel/material values, and scratch sentinels. It
compares complete source, canvas and indexed-owner state and typed/retained
results. Mutating all 1,932 observed source-key bytes rejects their keys, and
corrupting a composited operation fails on the target. Six alternating rounds
of sixteen calls per input measure:

| Input | Ordinary control | Composited replay | Source check + replay | Saving with source check |
| --- | ---: | ---: | ---: | ---: |
| `C39246 / 1C00` | 2.907 ms | 1.792 ms | 1.999 ms | 0.908 ms |
| `C34A58 / 0000` | 6.358 ms | 2.861 ms | 3.100 ms | 3.258 ms |

These fixed-input timings exclude learning, misses, pooling and complete
production private-state/alias/callback eligibility. They cannot establish a
flight saving. In particular, the existing geometry-stable callback contract
permits pixel writes: it is insufficient for moving pixel operations across
callbacks. Actual audio/service effects must remain qualified. The host still
uses diagnostic compiler hooks for recording; the preceding expensive generic
native recorder is not integrated.

Evidence remains in `model-affine/`, checked by `verify_model_affine_probe.py`.
Native Hunks are Fast-only and pass the arithmetic audit. The completed owned
nominal 040/25, JIT0, real-speed run retains CACR `80008000` and exact sound
settings and is verified exited. Host output is unavailable through zero active
Windows endpoints, without an established mute session, checked before logs
exist. Derived traces retain byte-compared XZ copies and original identities;
eight completed native program copies reuse their identical retained binaries.
Sealed recordings and public packages are unchanged.

This supplies a larger rendering opportunity, with native learning and actual
flight qualification still required. **Busy flight remains 39.26 fresh images/s;
50 FPS remains unachieved.** No original-execution parity coverage is added.

## Excluded generic model recorder cores, 2026-10-17

The recording cost is now tested on the target rather than inferred from the
host prototype. Two original control passes contain **6,609 / 11,805 portable
storage accesses**, with **348 / 848 ordered replay events**. Every captured read
value and the complete final source bytes agree with the preceding native
oracle. Combining adjacent accesses up to four bytes reduces those sequences to
**2,336 / 4,182 accesses**, without crossing paint or counter boundaries and
without changing read-before-write sets or final bytes. These combined sequences
are optimistic synthetic inputs, not evidence of native compiler lowering.

A bounded recorder learns external input bytes without copying the full source
bank, journals ordered literal writes/live counter additions and retains paint
boundaries. It uses at most sixteen lazily cleared storage pages. A second
design tracks sixteen-byte groups with word masks and captures fresh input words
together. Both reconstruct **900 / 1,032 key bytes, 316 / 690 distinct written
bytes and all 348 / 848 events**, using ten/twelve pages. Complete source hashes,
keys and normalized journals pass on host and m68k for both original/combined
sequences. Omitting one external input byte fails at **899/900** on both targets.

Four alternating eight-pass rounds subtract the same trace executor without
recording. The added recorder time per pass is:

| Recorder | Original accesses, first / second input | Combined accesses, first / second input |
| --- | ---: | ---: |
| Sparse byte masks | 32.602 / 61.651 ms | 20.078 / 35.748 ms |
| Grouped word masks and input copies | 35.716 / 68.377 ms | 13.848 / 26.424 ms |

This is a recorder-core experiment over captured access streams. It excludes
actual control/painting, native hook insertion, key packing and cache lookup;
the grouped design also validates/scans its key outside timing. These values
are neither integrated native miss costs nor flight predictions. The grouped
design improves the combined traces but still leaves substantial work compared
with the **0.500 / 0.671 ms** measured warm-replay savings. Neither implementation
justifies introducing generic full-control access tracing into production.
Further reuse needs a cheaper explicit input/output contract or a larger saving.

Sources, trace identities, independent read/value reconstruction, positive and
negative controls and target process identities remain in `model-recorder/` and
`model-recorder-word/`, checked by `verify_model_recorder_probe.py` with the
corresponding directory argument. All probe Hunks are Fast-only and pass the
arithmetic audit. Both owned nominal 040/25, real-speed JIT0 runs retain CACR
`80008000` and exact guest sound settings, and are verified exited. Windows has
no active render endpoints; output is unavailable without an established mute
session, checked before test logs exist. The probes do not open a flight audio
session and add no original-execution parity coverage. Two duplicate completed
desktop traces are retained through a byte-compared canonical wrapper and both
original path/hash identities; sealed recordings remain untouched.

**No production source/package or actual-flight FPS change: busy flight remains
39.26/s and 50 FPS remains unachieved.**

## Model-control input-check cost, 2026-10-17

The next private native probe includes comparison of every observed external
source input before replay. The two inputs contain **900 bytes in 48 spans** and
**1,032 bytes in 61 spans** after excluding the previously tested counter/page
binding fields. A host export retains the complete workload RAM/pages/counts.
The native comparator uses packed long/word reads and byte tails. Independently
flipping every one of the **1,932 input bytes** rejects its key; alternate-page
and counter-wrap variants still pass the complete source/canvas/indexed-owner
comparison. Corrupting a replay write remains detectable on the target.

Six alternating rounds, sixteen calls each, compare all three owners:

| Input | Ordinary control | Replay | Input check + replay | Remaining saving |
| --- | ---: | ---: | ---: | ---: |
| `C39246 / 1C00` | 2.904 ms | 2.199 ms | 2.403 ms | 0.500 ms |
| `C34A58 / 0000` | 6.364 ms | 5.464 ms | 5.693 ms | 0.671 ms |

Input checking costs **0.205 / 0.229 ms** in these cases. It consumes a material
part of the original saving, but does not eliminate it. These are fixed-input
diagnostics: recording, misses, pool management and a complete production
private-state/callback/alias contract remain excluded. The measured cases cannot
establish the net saving over a flight. The next decision requires measuring
native recording overhead rather than assuming the host hooks are free.

Sources, decoded-byte identities, keys and positive/negative logs remain in
`model-replay-key/`, checked by `verify_native_model_key_probe.py`. Native Hunks
remain Fast-only and pass the arithmetic audit. The completed owned 040/25,
JIT0, real-speed run retains CACR `80008000` and exact guest sound settings.
Windows output is unavailable through zero active endpoints, without an
established mute session; this is checked before test logs exist. The owned
process is verified exited. **No production source/package or actual-flight
FPS change: busy flight remains 39.26/s and 50 FPS remains open.** No additional
original-execution parity coverage is claimed.

## Model-control replay prototype, 2026-10-17

A private host prototype records ordered model-control source writes and canvas
calls. Three increment-only counter words execute as live additions and draw
calls resolve the current page; the history clock remains an input. Drawing
still executes. Adjacent literal writes coalesce without crossing a counter or
draw event, reducing the largest observed packet from 6,055 to 1,284 events.

The full workload records **174 misses and 2,082 hits across 2,256 passes**.
Every hit is checked against ordinary execution at draw boundaries and against
complete source storage, canvas state, indexed owner and typed/retained results.
A separate replay-only run retains the complete workload RAM/pages, 752 world
and physics steps, 1,000 PAL services and zero guards. Deliberately corrupting a
replayed source write fails at job four. These host compiler hooks do not imply
that native GCC provides a recorder or that arbitrary callback/alias/private
state has a complete production key.

Two captured diagnostic inputs then run through ordinary control and packet
replay on the native nominal 040/25 target. Both use matching unprofiled GCC
flags for control/replay and the existing profiled drawing backend. Complete
source, canvas and indexed-owner comparisons pass four variants per input,
including alternate pages and counter wrap. A corrupted packet fails on the
target. Four alternating rounds of sixteen calls give:

| Isolated model input | Ordinary control per call | Replay per call | Saving |
| --- | ---: | ---: | ---: |
| `C39246 / 1C00` | 2.911 ms | 2.197 ms | 0.714 ms |
| `C34A58 / 0000` | 6.374 ms | 5.465 ms | 0.909 ms |

**These timings exclude input seeding, key validation, misses and recording.**
They cannot be added directly to claim a full-game saving. The snapshots and
packets are diagnostic cases, absent from production; gameplay must learn live
inputs. A native runtime recorder, bounded storage, complete dependency contract
and actual-flight measurements are still required. The debug host entry reserves
over a megabyte and is unsuitable for production; the two serialized packets
occupy 22,400 and 54,400 bytes including their headers.

The native binaries pass Fast-only Hunk and arithmetic audits. The owned run
retains JIT0, real-speed 040/25, CACR `80008000` and exact guest sound settings.
Windows has zero active render endpoints: host output is unavailable, without
an established mute session. Test logs are absent when this is checked. The
completed owned process is verified exited. Sources, identities, positive and
negative logs and compressed cases remain in `model-control-replay/`, checked
by `verify_model_control_replay.py`.

This establishes functional replay and an isolated target saving, without
extending original-execution parity coverage. **The released game remains
39.26 busy / 53.52 short fresh images/s; 50 FPS remains unachieved.**

## Model-control input dependencies, 2026-10-17

A private host observer follows the control interpreter after bound/record
transformation. Compiler load/store hooks cover scalar and direct pointer
accesses, including sixteen-byte vectors; rewritten LLVM memory intrinsics and
comparisons cover bulk operations. It records storage bytes read before the job
writes them and compares each job with the preceding same parameter/frame/record
group. Every original operation still executes. Both full runs retain complete
workload RAM/pages, 752 world/physics steps, 1,000 PAL services and zero guards.

The **2,256 control passes** form four groups and read at most **1,221 external
storage bytes**, writing at most **698 distinct storage bytes**. These are
observed footprints, not complete production keys or an ordered write journal.
Exact previous-input comparison recognizes only 191 matches. Separating just
the model tested/failure counter words and `LIST_COUNT` recognizes 725; also
separating the four-byte draw-page table binding recognizes **2,082**. All 2,082
of those candidates retain the observed source outputs apart from counters,
control return and canvas primitive counts. In this dependency-only observer,
the original work still runs; the later replay prototype is described above.

| Parameters / record | Jobs | Candidates with counters and page binding separated |
| --- | ---: | ---: |
| `C3B5A6 / 1C00` | 469 | 453 |
| `C39246 / 1C00` | 752 | 636 |
| `C34A58 / 0000` | 752 | 723 |
| `C3B6A6 / 1C00` | 283 | 270 |

Omitting the two-byte history clock raises the input-match count to 2,158,
but **76 additional cases change source outputs or primitive counts**. That
omission is unsafe. Any future retained preparation must keep that dependency
or execute the clock-dependent work live, as well as preserving live counters,
destination binding, ordered source writes, draw calls and audio checkpoints.
Private state, source aliases and callbacks require separate completeness
proof; observed matching footprints alone do not justify skipping the owner.

An independent observer fixture checks exact read/write masks for widths
1/2/4/8/16, copy, overlapping move, set, comparison and reads after writes.
It expects 55 external read bytes and 64 written bytes. Deliberately omitting
bulk-copy read tracking fails at **39/55 read bytes**, with all 64 writes still
observed. The tracer therefore checks more than scalar `rd_*` accesses.
The native GCC 15.2.0 capability probe warns that address-sanitizer instrumentation
is unsupported for its target and emits no access hooks, despite a zero exit
status. Native recording cannot assume those compiler hooks are available.
Sources, LLVM/object identities, full logs and the negative control remain in
`model-control-dependencies/`, checked by
`verify_model_control_dependencies.py`. Duplicate completed desktop traces are
retained byte for byte in a self-contained archive with both original path/hash
identities, freeing diagnostic headroom without altering sealed recordings.

This supports investigating retained model-command preparation around the
dominant follow-up pass. **No game source, package or FPS change is claimed:
busy flight remains 39.26/s and 50 FPS remains open.**

## Current scene-stage profile, 2026-10-17

The retained 172-unit profiled IR reproduces the current normal benchmark
**byte for byte**. Its combined Hunk payload also matches; only the HUNK_UNIT
filename differs before linking. A private diagnostic rebuilds just the update
sequence router without profile feedback and samples one in eight actual child
calls. The other 171 units retain their current profiled IR. A separate plain
router control distinguishes that rebuild from timing instrumentation.

The normal benchmark, plain-router control and sampler measure **23.231 /
23.227 / 23.286 ms** per drawn step. All retain complete native RAM/page hashes,
752 world/physics steps, 1,000 PAL services and zero guards/bitplane accesses.
The clock interval calibration is 15.619 us, with a 32.008 us read pair.

| Sampled inclusive scene stage | Calls / samples | Estimated ms per world |
| --- | ---: | ---: |
| Follow-up placement pass, `UPDATE_FALSE_FOLLOWUP` | 752 / 94 | 10.715 |
| Map pass | 752 / 94 | 3.028 |
| Grid | 752 / 94 | 1.632 |
| Display-buffer selection, including its child | 752 / 94 | 1.093 |
| Display planes/background, nested in buffer selection | 752 / 94 | 1.054 |
| Alternate placements | 752 / 94 | 0.731 |
| Matrix mark, including material publication | 752 / 94 | 0.558 |

These estimates remove only their own calibrated interval delta. Nested timing,
periodic sampling and compiler/layout effects remain; rows must not be added or
subtracted as precise exclusive costs. They are native workload diagnostics,
not actual-flight FPS. The follow-up model pass is the largest measured stage,
keeping model-command preparation ahead of further pixel-loop variants.

A count-only host observer groups the follow-up descriptor dispatches while
executing all existing work and retaining the complete workload hashes:

| Routine / parameters / descriptor | Calls | Canvas polygons | Canvas segments | Points |
| --- | ---: | ---: | ---: | ---: |
| `C22AC0 / C39246 / C222A0` | 752 | 7,530 | 17,163 | 0 |
| `C1ED4C / C34A58 / C22188` | 752 | 11,783 | 8,609 | 1,275 |

Both groups use the transformed alternate-placement route. Counts are not
per-group target timings, pixel areas or complete reuse keys. Sources and
results remain in `current-stage-profile/` and `followup-draw-groups/`, checked
by `verify_current_stage_profile.py` and `count_followup_draw_groups.py`.

The first owned emulator boot reaches the previously recorded UAE wait-task
loop before any startup/test marker. Its two register observations, bounded
wait-task memory, screenshot and complete failed HDF bytes are retained, the
latter through a byte-compared compressed XOR delta. After verified exit, only
the owned derived HDF is refreshed from the unchanged hash-verified source disk.
The successful run retains nominal 040/25, JIT0, CACR `80008000`, exact sound
settings and verified absent host audio endpoints; its completed process is
verified exited. Failed-boot observations contribute no timing evidence.

**No game source or package changes: busy flight remains 39.26/s and 50 FPS
remains unachieved.** This preserves the existing native baseline without
extending original-execution parity coverage.

## Known terrain material rows, 2026-10-17

A new observer checks the current background and every prepared material span
without skipping any game work. All **70,671 spans / 21,483,872 pixel visits**
match the initialized background's two-band result after setting bit 2.
Of those spans, 70,514 have one resulting colour and 157 cross its boundary;
21,479,267 visits become colour 6 and 4,605 become colour 7. Complete workload
RAM/pages, 752 world/physics steps, 1,000 PAL services and zero guards match.
This is opportunity evidence, not proof that background provenance remains valid
under arbitrary callbacks or other material writes.

Two private native probes compare the original material OR loop with direct
two-band fills through the complete captured sequence. Both reconstruct the
same background before each captured frame; bit 2 is cleared in those seeds
equally for both variants. Their timings include that common reconstruction
and parsing. They are isolated raster probes, not complete game or flight costs.

| Variant | Reference mean | Candidate mean |
| --- | ---: | ---: |
| General two-band direct fill | 2,060.6755 ms | 2,197.4575 ms |
| Uniform full-width block stores, general fills elsewhere | 2,060.787 ms | 2,061.480 ms |

Each mean uses two alternating passes per owner. Both probes compare all
**70,671 complete affected rows**, including untouched pixels and every starting
alignment modulo sixteen. Final complete-image hashes agree in all four timed
passes. Deliberately changing the first band's colour is rejected at span zero,
row 89, on the actual m68k target. The captured sequence and native compilation
retain their source/corpus identities, Fast-only Hunks and arithmetic audits.
Owned runs use nominal 040/25, JIT0, CACR `80008000` and unchanged exact sound
settings. Host silence is verified through zero active render endpoints; both
completed processes are verified exited.

The general fill regresses and the full-width specialization offers no gain.
Neither justifies adding a production material-provenance table or callback
contract. Evidence remains in `material-row-values/` and
`material-row-fullwidth/`, checked by `verify_material_row_probe.py` and
`verify_material_fullwidth_probe.py`. No original-execution parity coverage is
added. **Game source/packages remain unchanged at 39.26 busy / 53.52 short
fresh images/s, with 50 FPS still unachieved.** Further work should measure
broader scene-stage costs rather than assume fewer pixel reads are faster.

## Retained segment preparation trial, 2026-10-17

A count-only observer over the current full workload finds **24,928 retained
segment calls**. A 256-entry table recognizes 21,343 identical raw inputs and
last-row values. Every original operation still executes and complete RAM/page
hashes match. Screen-line endpoint recurrence is also counted, but its raw
major-axis lengths include offscreen steps and are not actual pixel-work counts.
Evidence remains in `line-geometry-reuse/`.

A private **C2EE4A preparation** prototype uses a cheaper six-word input key.
It replays every clipping-crossing write, including failed crossings, in original
order; restores only written projected coordinates; and retains the endpoint
exchange, error writes and typed return. Last-row, colour, line setup and painting
remain live. The final hash recognizes **20,052 hits** and requires **29,696
bytes** of private table storage. Complete-storage comparisons pass **6,144 host
pairs** and **192 actual m68k pairs**, with varied initial storage and last-row
values across warm hits. Corrupting a cached projected coordinate fails on host
and target at the first warm case. The full host workload retains its complete
RAM/page hashes, 752 world/physics steps, 1,000 PAL services and zero guards.

Four alternating native passes through the original captured segment sequence
measure **864.460 / 841.585 / 864.694 / 841.252 ms**, reference/candidate in that
order. All four passes retain the same aggregate return checksum and final
complete-storage hash.
Both owners use matching unprofiled GCC flags and equally disabled painting;
these are isolated geometry timings, not a full-core mean or flight FPS. The
mean saving is **23.1585 ms per complete sequence**, equivalent to only about
**30.8 microseconds per world image in that 752-world workload**. This does not justify a
production table or a full profiled build under the focus on material gains.

Sources, corpus, negative control and native process/configuration identities
remain in `segment-preparation-probe/`, checked by `verify_segment_probe.py`.
The owned no-JIT nominal 040/25 run retains CACR `80008000`; host silence is
verified through zero active Windows render endpoints and guest sound settings
remain unchanged. The completed process is verified exited. This preserves the
existing native baseline without extending original-execution parity coverage.
**No game source or released binary changes: busy flight remains 39.26/s and
the 50 FPS goal remains open.**

## Live grid and draw-stream frame views, 2026-10-17

The GCC RTG-040 **C279D0 grid packet** now resolves its complete `-$22..-1`
low-buffer workspace once and refreshes after every setup, record, point,
triangle or pixel callback. The gate runs before resolution. Only complete,
ordinary CPU spans qualify; source-bank, indexed, partial and invalid ranges
retain their scalar owner and original access order. A malformed negative kind
which addresses outside the held span also retains its scalar read. Frame words
stay live rather than being snapshotted, including after callback rebinding.

The draw-stream `face_colour` owner groups its three eye-word reads and bound
pointer read through one checked low-buffer span. `tested_face_tail` groups its
two adjacent counters, preserving their conditions and write order. Shadow frame
word/long helpers directly resolve ordinary CPU fields. Source and unusual
addresses keep the existing scalar behavior. These changes add no cache, heap
allocation, framebuffer, division or gameplay copy, and skip no drawing or hooks.

The paired native mean falls from **24.024 to 23.232 ms**, saving **0.792 ms
(3.30%)** per drawn step. Fresh target feedback and all 172 LTO units rebuild.
The complete deterministic RAM/page hashes, 752 world/physics steps, 1,000 PAL
services and zero allocation/bitplane guards match. All Hunks require Fast RAM,
the arithmetic audit passes and all twelve shared GCC/vbcc layout values agree.

Frozen owners pass **96 grid and 128 draw-stream host cases**, and **24 grid
plus 32 draw-stream cases on the actual m68k target**. Each compares both
complete storage owners; grid callbacks also compare scratch/frame snapshots.
Coverage includes every callback kind replacing the active binding, odd and
bank-end frames, source/face aliases, and invalid frames behind an early gate.
A deliberately omitted refresh fails on host and target at the same setup
rebinding case. The public grid regression compares another 96 cases through
the actual source with checked views enabled/disabled. All four vbcc targets
compile both owners, but their machine layouts change and their performance was
not remeasured. These retain the existing native baseline without extending
original-execution parity coverage.

| Actual fresh world images/s | Paired clipping-reuse release | Frame views |
| --- | ---: | ---: |
| Short flight | 52.37 | 53.52 |
| Busy flight | 38.06 | 39.26 |

The candidate transfers **150 worlds in 2.802700 s** short and **750 in
19.103638 s** busy. Final indexed images, 152/752 scene frames and 912/6,683
model calls match. All six sampled CPU owners remain Fast, guards are zero and
CACR is `80008000`. Ordinary Paula stays enabled. Windows has no active render
endpoint during the batch, so silence is recorded as unavailable output rather
than a claimed muted session; paired controls use the same conditions. Both
CPU and actual-flight gains are verified in `frame-workspace-views/` by
`verify_frame_cpu.py` and `verify_frame_flights.py`.
The normal public Game reproduces the timed Game byte for byte. The rebuilt
benchmark differs from the earlier diagnostic entry in four reporting operand
bytes, all after the measured loop; its game code and timed loop are unchanged.
Both identities and the bounded instruction comparison are retained. A fresh
paired run of the actual normal benchmark measures **24.024 / 23.231 ms** and
retains the complete state/pages and counts. `verify_frame_normal_cpu.py`
qualifies that actual binary separately before publication.
**Busy-flight 50 FPS remains unachieved: about 5.47 ms per image remains to remove.**

## Fresh clipping-release profile and low-buffer callers, 2026-10-17

A new VBlank PC sampler uses the unchanged **f5a392f** machine core. Both
machine objects are frozen independently of future builds. All **985 runtime
anchors** agree on three relocated text sections; **914 samples** have zero
stack, alignment, overflow, other-task or unmapped-core errors. Fifty-three
samples lie outside the GCC core. Recalibration again identifies the interrupted
PC at stack offset 46; the earlier separate wrong-field control remains rejected.
Complete fixed RAM/page hashes and all workload/guard counts match. The paired
mean is **24.024 ms reference / 24.032 ms sampled**, an 8 microsecond difference.

| Containing function | Samples | Share of all samples |
| --- | ---: | ---: |
| Canvas input, including inlined geometry replay and pixel kernels | 143 | 15.65% |
| Polygon fill | 66 | 7.22% |
| Retained clipping | 48 | 5.25% |
| Grid projection packet | 47 | 5.14% |
| Scalar low-buffer fallback, grouped aliases | 37 | 4.05% |
| Canvas line | 35 | 3.83% |
| Clipped segment | 32 | 3.50% |
| Paired-edge scanner | 27 | 2.95% |
| Model drawing | 10 | 1.09% |

The former model hot region has substantially receded. Hot canvas regions
include material longword OR operations, opaque fill stores and input conversion;
fill samples also cover edge preparation. These periodic samples are guidance,
not exclusive cycle costs or an additional FPS result. Calibration, raw samples,
frozen code and instruction bins remain in `pc-sampler-clipping/`, checked by
`analyze_clipping_pc_sampler.py` and `inspect_clipping_pc_regions.py`. Settings
remain nominal 68040/25, JIT0 and CACR `80008000`. Windows still exposes no active
render endpoint; silence is verified before tests and guest Paula is unchanged.

A count-only grid observer compares every named triangle-transform output
against complete matrix/base/input keys. It sees **16,245 triangle points** over
752 jobs; 723 consecutive jobs share the prior matrix/base. Direct tables of
128/256/512/1,024 entries recognize 12,795/13,307/14,047/15,349 exact repeats.
Every original multiplication, hook and source write still executes and complete
RAM/pages match. This is only about 22 triangle points per frame: recurrence
alone does not justify a transform cache or prove that its lookup is cheaper.
The matrix/base recurrence is not a complete batch-cache key. Evidence remains
in `grid-transform-reuse/`.

A second observer rebuilds the current host workload and counts only complete
valid low-buffer CPU ranges outside indexed screen components. Scalar arguments
are evaluated once, initialization is excluded, and complete RAM/pages match.
There are **672,844 accesses from 56 source functions**. The largest callers are:

| Source function | Ordinary low-buffer accesses |
| --- | ---: |
| Grid packet | 161,808 |
| Draw-stream face colour | 96,540 |
| Draw-stream tested-face tail | 70,636 |
| Draw-stream frame word | 58,800 |

Those four callers account for **57.6%** of the counted accesses. Most addresses
are in the low workspace around `0x4000`. The next candidate should target
repeated frame resolution in these owners, retaining callback rebinding, source
aliases, invalid-range timing and original write order. Counts are not native
cycle costs and do not establish a saving. Host-specific media declarations and
allocator compilation follow the existing qualified cache; the initial missing
SDK/declaration build errors are retained. Source identities, counters and
rankings remain in `low-buffer-callers/`.

No new optimization ships from this diagnostic batch. Both packages remain
**38.09/s busy / 52.38/s light**, and **busy-flight 50 FPS remains unachieved**.

## Exact staged clipping preparation, 2026-10-17

The count-only observer finds 12,927 staged clipping calls after the existing
canvas projection shortcut. A 128-entry table recognizes 9,855 complete raw
input repeats, covering 72,204 original word divisions; ordinary geometry still
executes and complete RAM/pages match. This is opportunity evidence, not timing.
The implemented table uses a cheaper hash and observes **9,770 actual hits**
over the same workload. Evidence remains in `clip-prep-reuse/` and
`clip-prep-cache/`.

The GCC RTG-040 owner for **C2469E-C24DA6** separates pure staged clipping and
projection from drawing. Its key contains every raw shift/count/input word and
retained-word presence. Four planes can expand an input list; admission limits
inputs to fifteen points so even the conservative `16*n+15` output bound stays
below the input header. Results with at most 32 output points can populate the
128-entry table, adding **61.25 KiB of Fast BSS** without gameplay allocation.

Hits restore only written output prefixes, all eight flags, the twelve used
bytes of each started stage, scratch only when written, projected vertices only
after successful projection, and the retained high word only when written.
Stage gaps and untouched scratch/projected suffixes stay live. Source-memory
carry aliases, invalid/oversized inputs, faults and failed projection retain
the ordinary owner. Every accepted call still runs `draw_polygon` and increments
`LIST_COUNT`; colours, pixels, model commands, simulation and audio remain live.
The uncached preparation helper also serves the other targets; all four vbcc
owners compile, but their machine layout changes and their performance was not
remeasured.

Paired target means fall from **24.535 to 24.024 ms**, saving **0.511 ms
(2.08%)** per drawn step. Fresh native feedback and all 172 LTO units rebuild.
Complete deterministic RAM/page hashes, 752 world/physics steps, 1,000 PAL
services and zero guards match. Linked Hunks require Fast RAM and the arithmetic
audit passes. Frozen-owner checks compare **2,880 complete-storage pairs** on
host and **384** on the actual m68k target, covering aliases, storage rebinding,
signed shifts, word limits and untouched bytes. The target takes 162 real hits;
deliberately corrupting cached scratch data fails the comparison. The public
preparation fixture compares 2,880 pairs and poisons a warm entry to prove reuse.
These retain the existing native baseline without adding original-execution
parity coverage.

| Actual fresh world images/s | Paired record-reuse release | Clipping reuse |
| --- | ---: | ---: |
| Short flight | 51.11 | 52.38 |
| Busy flight | 37.32 | 38.09 |

The candidate transfers **150 worlds in 2.863898 s** short and **750 in
19.691139 s** busy. Final indexed images, 152/752 scene frames, 912/6,683 model
calls and all six Fast CPU owners match; guards remain zero and CACR is
`80008000`. Ordinary Paula remains enabled. During this batch Windows exposes
**no active render endpoint**, so no Windows output exists to mute; the evidence
records that distinction rather than claiming a muted audio session. Silence is
verified before timing, using paired controls. The reference mean agrees with
the previous muted run within one microsecond. See `verify_clip_cpu.py` and
`verify_clip_flights.py` under the ignored performance evidence directory.
**Busy-flight 50 FPS remains unachieved.**

## Exact remaining record-hull transformations, 2026-10-17

A fresh flat PC sample over the unchanged preceding release retains complete
native state/pages and measures **25.971 / 25.978 ms** without/with sampling.
All 987 samples resolve through 985 consistent relocation anchors, with no
stack/alignment/overflow failures. Canvas submission contains 14.3% of samples,
including inlined pixel kernels; retained clipping and model work each contain
about 7%. Hot model instructions rotate the same record hull through its local
and view matrices. These are periodic observations, not exclusive cycle costs.
Evidence remains in `pc-sampler-geometry/`.

The complete fixed workload observes **1,446 exact repeats out of 1,504**
eligible record jobs, covering 61,823 of 64,416 remaining local points. Every
reported hit has identical rotated-record and projected-workspace prefixes.
Per-record last-value entries perform as well as the larger tested tables.
The count-only observer retains both complete RAM/page hashes; it is not a
performance claim. Evidence remains in `record-transform-reuse/`.

The GCC RTG-040 owner for **C1F000-C1F2EA** now reuses those exact remaining
transformations. The first vertex, expiry/marker logic and rejection gates
always execute. Admission follows that first vertex; the key includes remaining
input words, actual local/view or camera matrices, shift, origins, counts and
attachment mode. Changed storage bindings and overlapping live inputs, matrices,
frame bytes or output regions keep the original calculation. Hits retain each
point's local-cache then projected-workspace writes, the 58-point source-cache
limit, the original extra point and all untouched suffix bytes. No callback,
simulation step, model command, drawing detail or audio service is skipped.
Sixteen entries add **30.5 KiB of Fast BSS**, with no gameplay allocation.

The paired native mean falls from **25.970 to 24.535 ms** per drawn step,
saving **1.435 ms (5.53%)**. Fresh target feedback and all 172 LTO units are
rebuilt. Full deterministic RAM/page hashes, 752 world/physics steps, 1,000 PAL
services and zero allocation/bitplane guards match. All linked Hunks require
Fast RAM; the arithmetic audit passes.

Two host fixture sets each compare 512 complete-storage pairs with the frozen
owner, including attached cameras, counts through 127, signed/large shifts,
changed inputs/origins and live aliases. Actual native frozen-owner checks pass
128 pairs; eight additional alias cases retain zero cache hits. Corrupted cached
output is rejected on host and target. The public regression fixture also proves
a warm hit by poisoning an admitted entry and requiring a storage mismatch.
All eight vbcc model object payloads remain identical across the four classic
targets. These retain the native baseline without extending original-execution
parity coverage.

| Actual fresh world images/s | Paired preceding release | Record reuse |
| --- | ---: | ---: |
| Short flight | 47.99 | 51.11 |
| Busy flight | 35.39 | 37.34 |

The candidate transfers **150 worlds in 2.934919 s** short and **750 in
20.083050 s** busy. Final indexed images, 152/752 scene frames and 912/6,683
model calls match. All six sampled CPU owners remain Fast, guards remain zero,
and CACR is `80008000`. Ordinary Paula stays enabled while Windows output is
verified muted before tests. The normal build reproduces the timed Game and
benchmark byte for byte. Evidence remains in `record-transform-cache/`, checked
by `verify_record_cpu.py` and `verify_record_flights.py`.
Normal-build native checks pass 262,140 arithmetic cases, 1,664 copies, 1,456
fills, allocation/overflow/reallocation/heap-lock/stack restoration and 4,096
storage cases. Both RTG packages contain the seven refreshed RTG-040 files
and current ReadMe; `publication.json` retains their source/build identities.
**Busy-flight 50 FPS remains unachieved.**

## Exact input geometry reuse and pending-world scheduling, 2026-10-17

The RTG-040 GCC renderer caches complete shifted input tuples,
viewport height and sampling mode for polygons with at most sixteen input
vertices. Only the existing accepted paired-edge path populates an entry;
offscreen misses retain useful old entries. Hits restore exactly the written
clipped/screen/edge prefixes, then repaint the current pixels using freshly
read colour masks and the original sixteen-row cooperative service points.
There is no completed-image reuse, frame allocation or extra image copy.
The 128-entry geometry store adds **368 KiB of Fast BSS**.

The ordinary cooperative setter retains the mutable-service scan. The new
explicit geometry-stable registration permits cache use for the audited Paula
service, which updates voice/audio state without changing renderer geometry.
Suppressed/fogged, oversized and source/owner-aliasing calls retain their
existing renderer; a busy guard excludes reentrant cache replacement.

The first implementation measures **27.122 ms**, against **27.115 ms** for
the release, and is excluded. Aligned short-prefix copies, word-wise exact
key comparisons, specialized span replay and admission after chain validation
improve the revised candidate to **25.970 ms**, saving **1.145 ms (4.22%)**.
Both use fresh complete target feedback and 172-unit LTO rebuilds. Full native
RAM/page hashes, 1,000 PAL services, 752 world/physics steps and zero guards
match. Every linked Hunk requires Fast RAM and the arithmetic audit passes.

Focused host checks compare 416 pairs of complete canvas/storage results and
2,720 service-checkpoint snapshots, including changed colours/pixels, near
clipping, collapsed/concave/crossing faces and source aliases. All 3,501 pinned
general-scanner raster cases match. A deliberately shifted cached span fails
the frozen-renderer comparison. These retain the existing native baseline;
they do not add original-execution parity coverage.

Cache-only ordinary flights improve busy rate to **35.35/s**, but reduce short
rate to **45.91/s**. The presentation phase can skip a simulation state just
before its image deadline. The shared application entry now prepares the final
pending state when no further simulation service precedes that image deadline.
It presents a waiting completed world before a further due step can overwrite
it. Simulation and PAL/audio rates, bounded catch-up and retained debt remain
unchanged. Focused wide and Amiga-32 clock checks pass.

| Actual fresh world images/s | Paired release control | Cache and scheduling |
| --- | ---: | ---: |
| Short flight | 46.47 | 47.94 |
| Busy flight | 33.95 | 35.40 |

The combined build transfers **150 worlds in 3.128777 s** short and **750 in
21.189393 s** busy. Final images, 152/752 scene frames and 912/6,683 model calls
match. Renderer bitplane accesses and guards remain zero; all six sampled CPU
owners are Fast and post-flight CACR is `80008000`. The normal build reproduces
the timed Game and benchmark byte for byte. Eight vbcc canvas payloads remain
identical across the four classic targets, and all four application entries
compile; actual performance qualification remains RTG-040 only.

The normal-build native checks pass 262,140 arithmetic cases, 1,664 copies,
1,456 fills, Fast allocation/overflow/reallocation/heap-lock/stack restoration
and 4,096 scalar storage cases. Both RTG packages contain the seven refreshed
RTG-040 files and current ReadMe. Publication identities and these final checks
remain in `gcc-geometry-paced/publication.json` and `public-checks/`.

Evidence remains in `gcc-geometry-cache/`, `gcc-geometry-cache-v2/` and
`gcc-geometry-paced/`, checked by `verify_geometry_cpu.py` and
`verify_geometry_paced_flights.py`. Nominal 68040/25 JIT0, verified host muting
and ordinary exact sound emulation are retained. Completed captures and build
details are retained losslessly with gzip/hash manifests. **50 FPS remains
unachieved.**

## Packed word semantics through long division, 2026-10-17

A native primitive probe compares actual `DIVS.W`/`DIVU.W` with GCC's
32-bit quotient/remainder instructions plus the original word-overflow test
and packing. **262,230 signed/unsigned paired cases** match, including every
nonzero word divisor, full-width dividends, signed extrema, overflow dividend
preservation and the signed zero/`INT32_MIN / -1` guards. Independent native
word instructions remain the oracle; emitted machine assembly verifies both
word and long forms. Every Hunk requires Fast RAM and the arithmetic audit passes.

With synthetic projection-like operands and identical indirect-call overhead,
65,536 calls per version measure **3.077 / 2.270 us signed** and
**2.503 / 1.708 us unsigned**, word versus long. Timed checksums match; this
is a 26.2%/31.7% primitive saving on the nominal 68040/25 JIT0 setup. It is
not a game speed or FPS result. A subsequent complete 172-unit rebuild with
fresh target feedback measures **27.115 / 26.968 ms** per drawn step: only
**0.147 ms (0.54%)** saved. Complete fixed-workload RAM/pages match; a broken
signed-overflow control is rejected and all four vbcc division-test bodies
remain unchanged. This small saving is excluded; the arithmetic header was
restored byte-for-byte and no flight FPS result is claimed. Evidence remains
in `gcc-packed-long-core/`, checked by `verify_packed_long_core.py`.
Host output is verified muted with exact sound emulation
retained. Evidence remains in `gcc-packed-long-probe/`, checked by
`verify_packed_long_probe.py`.

## RTG template masks on real terrain polygons, 2026-10-17

An isolated `BltTemplate` probe transfers a prebuilt full-screen one-bit mask
in **321.8 us**, against **1,421.9 us** for the current CPU material-bit kernel.
Its 384,000 driver readbacks cover full-byte starting colours, three write
masks, source bit offsets/stride, destination clipping and untouched pixels.
That primitive advantage does not include constructing the mask.

A fresh host capture retains the complete fixed-workload RAM/page hashes,
1,000 PAL services and 752 world/physics steps. It records **2,474 polygons**,
including 467 empty polygons, **70,671 spans** and **21,483,872 pixel visits**
from the current prepared terrain path. Native probes compare the existing
CPU kernel with cropped RTG templates for this complete captured sequence:

| Complete captured span sequence | Total cost |
| --- | ---: |
| CPU Fast RAM material-bit spans | 727.3 ms |
| Packed masks plus per-polygon driver readback fence | 897.0 ms |
| Endpoint/row lookup masks plus readback fence | 839.7 ms |
| Lookup masks with `WaitBlit` before source reuse | 794.2 ms |
| Distinct retained masks, construction and transfer, final fence | 788.3 ms |

The last variant keeps **2,834,840 bytes in Fast RAM** until the final fence,
removing per-polygon source-reuse waits. Its prebuilt transfer alone costs
242.6 ms; mask construction still erases the advantage. Idle `WaitBlit` costs
1.64 us and `ReadPixel` 19.96 us here. Source reuse follows the documented
[graphics-library lifetime contract](https://wiki.amigaos.net/wiki/Graphics_Primitives).
The first synthetic combined loop lacked an individual source-reuse fence
and is excluded from combined-cost claims; the real-corpus variants retain
their source until completion or fence each reuse.

The three real-corpus batches pass another **2,944,000 driver pixel readbacks**.
Both lookup builds also check every polygon's complete cropped mask bytes
through Adler-32 against an independent byte oracle. All code/data Hunks and
CPU mask/image allocations require Fast RAM; arithmetic audits pass. Nominal
68040/25 JIT0 settings, cache state, exact sound emulation and verified host
muting are retained. These are isolated raster costs, not flight FPS or a
physical-card prediction. The tested template paths are excluded, with no
renderer or package changes. Evidence remains in `rtg-template-probe/` and
`rtg-template-corpus/`, checked by `verify_template_acceleration.py`.

## Processor cost-model tuning, 2026-10-17

Two complete 172-unit recompilations retain the **68040 instruction set**
while selecting GCC's 68020 or 68060 tuning model. Options are active during
IR emission and final LTO, both actual machine text bodies change, and the
original source/header/CFG/target-feedback checks remain strict.

| Fixed native workload | Mean drawn step |
| --- | ---: |
| Published profile plus LTO | 27.115 ms |
| Tune for 68020, still build for 68040 | 27.162 ms |
| Tune for 68060, still build for 68040 | 27.153 ms |

Both variants are slightly slower and excluded. Full native RAM/page hashes,
workload counts and zero allocation/bitplane violations remain intact. Fast
Hunk/arithmetic audits, nominal emulation settings, cache state and verified
host muting pass. There is no candidate flight FPS claim or production change.
Evidence remains in `gcc-tuning-lto/`, checked by `verify_tuning_trial.py`.
**The release remains 33.98/s busy and 46.48/s short; 50 FPS remains open.**

## Register allocation and instruction scheduling, 2026-10-17

Two full 172-unit GCC recompilations test the register spills seen in the flat
PC profile. Their lowering options are active during both IR emission and final
LTO; source/header/CFG/target-feedback checks remain strict. Both emitted text
bodies differ from the published core.

| Fixed native workload | Mean drawn step |
| --- | ---: |
| Published profile plus LTO | 27.115 ms |
| Regional allocation and loop-pressure analysis | 27.174 ms |
| Instruction scheduling before/after allocation, with pressure analysis | 27.114 ms |

Regional allocation is slightly slower and explicit scheduling has no meaningful
saving. Both are excluded. All three runs retain complete RAM/page hashes,
752 world/physics steps, 1,000 PAL services and zero allocation/bitplane
violations. Fast Hunk and arithmetic audits pass. Nominal 68040/25 JIT0
settings, cache state and verified host muting are retained with exact sound
emulation enabled. There is no candidate flight FPS claim or production-source,
ABI-option or package change. Evidence remains in `gcc-register-allocation-lto/`,
checked by `verify_register_allocation_trial.py`. Completed native programs and
older host test executables are retained losslessly with gzip/hash manifests
to keep the build cache within 4 GiB. **The release remains 33.98/s busy and
46.48/s short; 50 FPS remains unachieved.**

## Grid observer specialization, 2026-10-17

A GCC RTG-040 declaration-only trial forces `draw_grid_projection_packet`
into its scene caller so LTO can see the ordinary triangle/pixel hook table.
The routine's algorithm and public observer API are unchanged. Final machine
relocations confirm that both calls from `scene_child` disappear; the exported
generic entry remains available. This is a real specialization, rather than an
unchanged-code compiler control.

Fresh native target training retains the complete fixed-workload RAM/page
hashes. The other 171 units have identical source, headers, CFGs and complete
counter arrays, qualifying their original profiled IR for the LTO combination.
All twelve GCC/vbcc layout values match, and Fast Hunk/arithmetic audits pass.

The paired drawn-step mean falls from **27.115 to 26.896 ms**, saving only
**0.219 ms (0.81%)**. Both retain 752 world/physics steps, 1,000 PAL services,
complete RAM/page hashes and zero allocation/bitplane violations. The trial
is excluded under the substantial-gain priority; production source is restored
byte for byte and both packages are unchanged. No candidate flight FPS result
is claimed. Training and timing retain nominal 68040/25 JIT0 settings, cache
state and verified host muting with exact sound emulation enabled. Evidence
remains in `gcc-grid-inline-lto/`, checked by `verify_grid_inline_trial.py`.

## Flat native PC samples across the published core, 2026-10-17

A new diagnostic samples the interrupted program counter from a VBlank
server while executing the unchanged published GCC core. This covers private
workers and inlined work within their containing machine functions, rather
than relying on public entry hooks. The ordinary game installs no new server.

Calibration scans only the bounded system/task stack containing the server's
entry SP. A known assembly loop and fixed input registers identify one PC
field at offset 46 in all eight observations on this CPU/OS setup. Active and
inactive runs retain fifteen registers, the expected CCR and Fast stack.
A separately linked control selecting offset zero is rejected with zero hits.
The workload binary repeats calibration successfully before sampling. This
offset is a case result, not a portable Exec stack-layout assumption. The
initial calibration build's unresolved service name is retained as a build
failure; it never ran. The accepted build uses the NDK's `RemIntServer` and
the project's existing AmigaOS header compatibility definitions.

The complete fixed workload produces **1,030 PC samples**, with zero capacity,
stack-bound or instruction-alignment errors. All **983 runtime function anchors**
agree on the relocation base of each of the three ELF text sections. The
symbol map contains 2,147 machine functions; shared aliases remain grouped.
Sixty samples are outside the GCC core and none fall in unmapped core gaps.

| Containing machine function | Samples | Share of all samples |
| --- | ---: | ---: |
| Paired-edge scanner | 126 | 12.23% |
| Polygon fill worker | 102 | 9.90% |
| Retained clip/project owner | 69 | 6.70% |
| Model drawing | 63 | 6.12% |
| Private canvas input worker | 48 | 4.66% |
| Grid projection packet | 48 | 4.66% |
| Scalar fallback, grouped aliases | 39 | 3.79% |
| Canvas line worker | 28 | 2.72% |

These are flat observations, not inclusive intervals, instruction cycle costs
or flight FPS. VBlank sampling can be periodically biased. The hottest sampled
16-byte regions include the prepared-material longword OR loop. Matrix multiply
instructions also appear inside `draw_model`; the earlier out-of-line
`transform_vertex` interval cannot bound all transform work. Grid projection
and the private fill/input workers now have direct evidence for further work.

The paired drawn-step mean is **27.115 ms control / 27.123 ms sampled**, only
**8 microseconds** apart. Both retain complete fixed-workload RAM/page hashes,
752 world/physics steps, 1,000 PAL services and zero guards or renderer bitplane
accesses. This diagnostic establishes no new flight FPS result. Code/data
Hunks require Fast RAM, and the arithmetic audit passes. Both calibration and
workload batches retain nominal 68040/25 JIT0 settings, CACR `80008000` and
verified host muting before tests, with exact sound emulation retained.

Sources, rejected calibration, negative control, raw samples and relocation
anchors remain in `pc-sampler-calibration/` and `pc-sampler-profile/`, checked
by `analyze_pc_sampler_profile.py`. These checks preserve the native baseline
without extending original-execution parity coverage. **The release remains
33.98/s busy and 46.48/s short; 50 FPS remains open.**

## Reused edge setup and fused canvas input, 2026-10-17

A private GCC RTG-040 trial derives an integer edge's first visible quotient
and remainder from its existing step division whenever the lower endpoint is
unclipped. Descending edges retain the original directed rounding through
`width - ceil(width/height)` and its exact remainder. Another guarded path
fuses input, positive-depth copy and projection for unfogged model polygons
whose source is disjoint from the complete canvas. Both preserve all existing
input, clipped and screen tuples, descriptors and checkpoint ordering.

The paired drawn-step mean falls from **27.115 to 27.011 ms**, saving only
**0.104 ms (0.38%)**. The trial is excluded under the substantial-gain priority;
production source is restored byte for byte and both packages are unchanged.
No candidate actual-flight FPS result is claimed.

Independent comparisons pass **4,096 host / 32 native scanner cases** and
**2,048 host / 32 native input cases**, plus live scratch/output and source/canvas
aliases. Complete source banks, every canvas byte, output/material pixels,
coverage, poll counts and sampled pixels at audio checkpoints match. The input
checks exercise fusion 635/11 times and edge reuse 12,411/126 times on host/native.
Wrong descending remainders fail the scanner reference at case 27; wrong copied
depth fails input case zero. Both complete 524-sample host replays and fixed
host/native RAM/page hashes match.

Fresh native branch collection retains 752 world/physics steps, 1,000 PAL
services and zero guards/bitplane accesses. Every other unit retains identical
source, headers, CFG and complete count arrays, qualifying reuse of 171 IR units
before whole-core LTO. All twelve GCC/vbcc ABI layout values match; Fast Hunk
and arithmetic audits pass. Training is excluded from speed claims. Both native
batches retain cache state, nominal emulation settings and verified host muting
with ordinary sound emulation retained. Evidence remains in
`gcc-canvas-setup-lto/`, checked by `verify_canvas_setup_trial.py`.

## Loop expansion, cloning and alignment checks, 2026-10-17

Further GCC trials retain the existing 172 C units and checked target feedback.
All fixed native workloads retain complete RAM/page hashes, 752 world/physics
steps, 1,000 PAL services and zero guards or renderer bitplane accesses.

| Fixed native workload | Mean drawn step |
| --- | ---: |
| Published profile plus LTO | 27.115 ms |
| Recompiled without loop unrolling, peeling or unswitching | 27.585 ms |
| Recompiled without interprocedural constant-propagation cloning | 27.116 ms |
| Sixteen-byte function/loop/jump/label alignment at final LTO | 27.115 ms |

Disabling loop expansion reduces code size but costs **0.470 ms**. Disabling
cloning is effectively unchanged. Alignment changes the combined object but
offers no measured gain on this nominal emulator profile; this does not predict
physical-board cache behavior. All are excluded, with no candidate flight FPS
claim and no production changes.

The initial final-link-only loop/cloning commands produce machine objects
identical to the control after removing only the `HUNK_UNIT` filename. Those
runs are retained as unchanged-code controls, not evidence about the intended
optimizations. The corrected trials recompile all 172 units with the options
applied during IR emission and final LTO. Both actual machine bodies then
change, with strict source/header/CFG/profile errors still fatal. The source
and ABI options remain unchanged.

Both completed batches retain Fast Hunk and linked-object arithmetic audits,
nominal 68040/25 JIT0 settings, CACR `80008000` and verified host muting before
tests, with ordinary exact sound emulation enabled. Evidence remains under
`gcc-compact-lto/` and `gcc-compact-lto-v2/`, checked by
`verify_compact_lto_trials.py` and `verify_compact_lto_v2.py`. Completed objects,
metadata and old Linux test executables are retained losslessly with gzip
round-trip/hash manifests to keep the build cache within 4 GiB. **The release
remains 33.98/s busy and 46.48/s short, and 50 FPS remains unachieved.**

## Explicit external roots with whole-program LTO, 2026-10-17

A private trial derives the GCC core's external entry points from the actual
vbcc boundaries and six game/check entry objects. Typed `externally_visible`
declarations preserve those **30 roots** while `-fwhole-program` internalizes
the other definitions. The 172 source units, target feedback and strict
source/header/CFG checks remain unchanged. All 30 required exports survive
the final machine-code Hunk, down from 983 external definitions.

The fixed drawn-step mean improves from **27.115 to 26.283 ms**, saving
**0.832 ms (3.1%)**, with identical complete RAM/page hashes, 752 world/physics
steps, 1,000 PAL services and zero guards or renderer bitplane accesses.
The candidate also passes 262,140 native arithmetic and 4,096 storage cases.

Ordinary Paula flight shows a mixed result:

| Actual fresh world images/s | Published build, paired control | Whole-program trial |
| --- | ---: | ---: |
| Short flight | 46.47 | 44.87 |
| Busy flight | 33.95 | 34.52 |

The candidate transfers 139 worlds in 3.097804 s short and 739 in 21.408662 s
busy, versus 149 in 3.206289 s and 749 in 22.059874 s for the controls. All four
flights retain the 152/752 simulation steps, 912/6,683 model calls and expected
final indexed image hashes. The unchanged main loop gates raster work by the
presentation deadline, so transferred-world counts are measured independently
of complete simulation/scene counts; they must not be replaced with the latter
when calculating FPS. Full-frame trajectory parity is not inferred from final
images or the deterministic fixed-workload check.

The small busy-flight gain and light-flight regression do not justify adopting
the trial under the substantial-gain priority. Production C, compiler/build
scripts and both RTG packages remain unchanged. An unfinished build-integration
prototype is retained privately as a patch, not exposed as a supported option.
The published result remains **33.98/s busy and 46.48/s short**; 50 FPS is open.

Both completed batches retain Fast Hunk and arithmetic audits, nominal
68040/25 JIT0 settings, CACR `80008000` and host output verified muted before
tests while ordinary exact sound emulation remains enabled. Flight memory
samples retain Fast code, globals, stack, assets, heap and indexed pages;
Paula retains its Chip pool. Evidence remains under `gcc-whole-lto-v2/`,
checked by `verify_whole_lto_trial.py` and `verify_whole_flights.py` in the ignored
hardware-performance directory. The initial export-parser attempt stopped
before compiling: the installed third-party Hunk reader does not accept the
existing object's `RELRELOC32` record. The corrected experiment uses the
project's bounded Hunk parser. The rejected attempt is retained separately.

## GCC clock/storage boundaries and points-to analysis, 2026-10-17

A private trial brings the existing storage and clock C into the GCC LTO
core, leaving all game algorithms and the 172 qualified profiled units
unchanged. The two added units use ordinary compilation; no missing profile
is ignored or invented. A further variant enables interprocedural points-to
analysis (`-fipa-pta`) at the final LTO stage.

| Fixed native workload | Mean drawn step |
| --- | ---: |
| Published profile plus LTO | 27.115 ms |
| GCC storage binding | 27.103 ms |
| GCC storage and clock, with statistics return bridge | 27.094 ms |
| Same bindings plus points-to analysis | 27.316 ms |

The largest saving is **21 microseconds (0.08%)**; points-to analysis instead
costs 201 microseconds. All three candidates are excluded under the substantial
gain priority. Neither RTG package nor production C changes, and no candidate
actual-flight FPS result is claimed. The busy-flight result remains **33.98/s**.

The initial unbridged clock candidate fails a native ABI check before timing.
Both compilers return the eight-byte clock callback sample in D0/D1, but their
12-byte statistics returns differ: vbcc uses D0/D1/A0, while GCC writes through
a hidden output pointer. The accepted experiment retains a typed vbcc public
return bridge and uses an explicit copy-out pointer into the GCC clock unit.
This is private experiment scaffolding, not a change to the public compiler
boundary. The rejected candidate and its task snapshots remain retained.

The control and both bridged clock candidates pass **576 native cases** in
total, covering callbacks, context cookies, owner rebinding, timestamp wrapping,
the null-clock source and both request paths. A deliberately swapped callback
fails case zero. The three storage candidates pass **12,288 native mixed-width,
odd-address, bank-endpoint and owner-rebinding checks**. All four fixed workloads
retain identical complete RAM/page hashes, 752 world/physics steps, 1,000 PAL
services and zero guards/renderer bitplane accesses. Fast Hunk and linked-object
arithmetic audits pass. The completed batch records CACR `80008000`, the nominal
68040/25 JIT0 settings and host output muted before tests, with ordinary exact
sound emulation retained. Evidence and `verify_binding_lto.py` remain under
`build/amiga-hardware-performance/`, in `gcc-binding-lto/` and its `variants-v3/run-case/`.
These checks preserve the native baseline without extending original-execution
parity coverage. **50 FPS remains unachieved.**

## Bounded face copies and Fast planar RTG transfers, 2026-10-17

A private GCC RTG-040 trial uses C2005C's signed-word workspace offsets to
prove each complete source tuple stays inside its bank. It removes repeated
tuple address checks and retains the existing native read/write order,
live descriptor/output/cursor aliases, behind test and flagged last offset.
The paired drawn-step mean falls from **27.115 to 26.993 ms**, saving only
**0.122 ms (0.45%)**. This is excluded under the substantial-gain priority;
production source is restored byte for byte and both RTG packages remain
unchanged. No candidate actual-flight FPS result is claimed.

Independent comparisons pass **4,096 host and 32 native complete-bank cases**.
These include 1,536/12 descriptor aliases, 512/4 cursors inside output storage,
signed offset limits, odd input streams, low-buffer streams and rejected faces.
Dropping the last offset's bit 14 fails case zero on both hosts. Both complete
524-sample host RAM/page replays and the fixed native workload hashes match.
All four classic vbcc draw-stream object bodies remain unchanged. Earlier
host attempts with a missing include or inactive target guard are unqualified
and retained; the accepted host build explicitly enables the target branch
and passes the failing negative control.

The changed C unit receives **fresh native branch training**. Training retains
the full RAM/page hashes and 752 world/physics steps. The other 171 units have
identical source, headers, compiler/tool identities, CFGs and every function's
complete counter array, allowing their qualified IR to be reused. The changed
unit is recompiled with strict missing/mismatched-feedback errors, and the
complete core is optimized together using the same LTO partition. All twelve
ABI values, Fast-only Hunks and actual linked-object arithmetic audits pass.
Training speed is excluded from performance measurements.

A separate RTG probe tests four standard **Fast RAM planes** with
`BltBitMapRastPort`. A bare four-plane copy retains upper destination colour
bits: a pixel expected to become index 5 remains 21. Two corrected routes pass
**384,000 full indexed driver readbacks**, including arbitrary initial byte
values, odd source/destination positions, partial rectangles and untouched
pixels outside them. Eight-plane mode shares one constant zero plane across
the upper four plane pointers; four-plane mode explicitly clears the upper
destination bits. Every source plane, including the shared zero plane, is Fast.
An independent C expansion also matches all 64,000 indices.

| Full 320x200 primitive, fixed input pattern | Mean time |
| --- | ---: |
| Current chunky presentation | 1.269 ms |
| Four-plane C lookup expansion to chunky | 21.576 ms |
| Standard eight-plane bitmap, four shared zero planes | 445.876 ms |
| Four-plane bitmap plus upper-destination-bit clear | 232.950 ms |

Driver intervals include the final `ReadPixel`. These are primitive
throughputs on the nominal WinUAE 68040/25, JIT0 configuration, not flight FPS
or physical graphics-card results. This general planar-transfer API is far
slower than the current chunky path here and does not justify changing the
renderer to planar storage. The earlier accelerated rectangle probe remains
a separate result. Initial probe setup errors and the uncorrected high-bit
readback failure are retained separately and excluded from timings.

Evidence remains under `gcc-face-copy-lto/` and `rtg-fast-planar-probe-v4/`,
checked by `verify_face_copy_trial.py` and `verify_rtg_planar_probe.py`.
Both completed timing batches retain CACR `80008000`, exact emulation settings,
Fast Hunk audits and host output verified muted before tests; ordinary sound
emulation remains enabled. The first training boot stalled before any test;
its waiting-task snapshots and reconstructable compressed test-disk delta
are retained. The owned disk alone was refreshed from the unchanged source
disk before the successful run. The face CPU results completed before a
separate probe startup error in that batch and are qualified on their own
complete logs; no completion of the failed probe is inferred.

**The current busy-flight result remains 33.98/s and the 50 FPS goal remains
open.** These checks preserve the existing native baseline without expanding
original-execution parity coverage.

## Post-LTO model and canvas cost profile, 2026-10-17

A new diagnostic instruments saved, optimized LTO machine assembly rather
than changing C control flow underneath existing branch feedback. Before
adding probes, its complete Hunk contents after the `HUNK_UNIT` filename
match the published combined object byte for byte, including machine code,
data, symbols and relocations. Production source and both RTG packages stay
unchanged. This diagnostic establishes no new flight FPS result.

Entry/return hooks preserve all fifteen integer/address registers, CCR and
the original return chain. Six native cases exercise inactive/active leaf,
nested and tail calls, comparing input/output registers, flags and stack.
An independently linked version omitting return-CCR restoration fails the
first active case. Both sampled workloads finish with zero outstanding
frames and peak depth six. Counters reset immediately before the fixed
workload; startup work is excluded.

The control repeats **27.115 ms** per drawn step. The first diagnostic
measures **28.483 ms**, and a classifier-only second version **28.514 ms**.
Both retain complete RAM/page hashes, 752 world/physics steps, 1,000 PAL
services and zero guards/renderer bitplane accesses. The second version
separates canonical entries from canvas submissions, avoiding a misleading
single bucket for the recursive retained clipper.

| Sampled inclusive estimate per world | Calls | Milliseconds |
| --- | ---: | ---: |
| Complete model drawing | 4,650 | 15.60 |
| Tested-face model command `0x00c` | 28,740 | 8.23 |
| Canvas submission, including retained followup | 23,622 | 6.88 |
| Paired-edge scan conversion | 16,551 | 3.98 |
| Segment-pair model command `0x034` | 5,956 | 2.71 |
| Canonical clipping/projection entry | 12,927 | 1.50 |
| Individual vertex transformation | 3,760 | 0.10 |

Each bucket samples one in sixteen calls. Estimates remove only their own
15.649 us clock delta; hook overhead and nested instrumentation remain, and
periodic sampling can bias the estimates. The rows overlap and must not be
added, subtracted as a precise exclusive profile, or reported as flight FPS.
The results keep model/canvas/scan work ahead of further matrix tuning; the
canonical pass alone cannot account for the remaining approximately 9.4 ms
busy-image gap.

Derived configs, source/binary identities, Fast-only Hunks, arithmetic audits,
ABI probes and negative controls remain in `gcc-lto-cost-profile/` and its
`phases/` case. `verify_lto_cost_profile.py` and its `--phases` mode check the
two runs and unchanged release packages. Both completed batches record CACR
`80008000` and verify owned Windows output muted before tests, retaining exact
sound emulation. Ordinary Paula flight timing remains the preceding **33.98/s
busy and 46.48/s short**; 50 FPS is still unachieved. These checks preserve the
native baseline without extending original-execution parity coverage.

## Checked profile with whole-core LTO, 2026-10-17

The optional `--gcc-lto`, used with the checked target profile, optimizes all
172 GCC core units together. A single LTO partition performs better than the
default partitioning in the paired native benchmark: **27.115 versus 27.389 ms**.
Both retain complete fixed-workload RAM/page hashes, 752 worlds/physics steps,
1,000 PAL services and zero guards/renderer bitplane accesses. The preceding
PGO build measures **28.283 ms** in the final paired run, so the selected mode
saves **1.168 ms (4.1%)** per drawn step. Its intermediate-step mean rises from
289 to 334 us; the maximum recorded step falls from 80.670 to 66.641 ms.

Actual ordinary-Paula flights confirm the gain:

| Actual fresh world images/s | Checked profile | Profile plus LTO |
| --- | ---: | ---: |
| Short flight | 44.88 | 46.48 |
| Busy flight | 32.63 | 33.98 |

The candidate transfers 149 fresh worlds in 3.205748 s short and 749 in
22.041823 s busy. References transfer 145 in 3.230494 s and 744 in 22.802609 s.
Final image hashes, 152/752 scene frames and 912/6,683 model calls match.
Guards and renderer bitplane accesses remain zero. All six sampled CPU memory
owners remain Fast; Paula retains its Chip pool. The completed batch records
CACR `80008000`. Owned Windows output is verified muted before tests while
ordinary Paula/audio.device and exact sound emulation remain enabled.

The public build produces the measured Game and benchmark byte for byte.
Intermediate ELF IR uses separate `.lto.o` paths and never enters the Amiga
linker or arithmetic audit. After optimization, the combined machine-code Hunk
joins the unchanged vbcc/generated boundaries. Compiler identities include
LTO tools, flags and source order; the combination cache also hashes ordered
IR contents. Missing/mismatched feedback and LTO type mismatches are fatal.
Auxiliary checks retain ordinary compilation. All twelve ABI layout values,
Fast-only final Hunks and actual linked-object arithmetic audits pass.
The only compiler warnings remain the legacy SDK's non-const `fwrite` calls.

Both RTG packages contain the seven refreshed RTG-040 executable/launcher
files and current ReadMe. Native checks pass 262,140 division cases, 1,664
copies, 1,456 fills, Fast allocation/overflow/reallocation/heap-lock/stack
restoration and 4,096 scalar storage cases. Focused profile, training,
arithmetic and Fast Hunk tests pass. Evidence remains in `gcc-pgo-lto/`, checked
by `verify_public_lto_validation.py --production`; earlier production
verifiers require their recorded checkout and package staging.

No C algorithm, game state layout, simulation cadence, detail or audio
scheduling changes. These checks preserve the existing native baseline without
expanding original-execution parity coverage. **50 FPS remains unachieved**:
the current busy interval needs another 32.0% reduction.

## Checked target profile, 2026-10-17

GCC 15.2.0 now accepts an optional portable target arc dataset through
`--gcc-profile tools/native/profiles/rtg040-demo-arcs.json.gz`. The source
algorithms, runtime data layouts, drawing detail, simulation and audio
scheduling remain unchanged. The twelve-module vbcc/generated-data boundary
retains its compiler partition. No counter, exporter or training helper is
linked into the installed Game.

Native training collects **45,233 counter pairs across 2,644 functions in
172 GCC units**; 10,695 pairs are nonzero. Complete deterministic RAM/page
hashes, 752 worlds/physics steps, 1,000 PAL services and zero guards match
the reference. Training counters use inline word-pair increments, with no
software 64-bit helpers or FPU. Export occurs after the workload. Its
instrumented timing is excluded from performance claims.

The build checks compiler version/options, source/header text, function names,
CFG checksums and counter extents before applying the counts. CRLF/LF source
differences are normalized; local paths are absent from the dataset. Current
function IDs, line checksums and filenames come from this build's compiler
metadata after those checks. Missing or CFG-mismatched GCC feedback is fatal.
A deliberately wrong CFG also fails GCC's own profile reader. See the
[recollection workflow](../tools/native/profiles/README.md).

The paired complete native drawn-step mean falls from **30.334 to 28.283 ms**,
saving **2.051 ms (6.8%)**, with identical complete RAM and indexed pages.
Ordinary Paula flights improve as follows:

| Actual fresh world images/s | Baseline | Checked profile |
| --- | ---: | ---: |
| Short flight | 41.90 | 44.59 |
| Busy flight | 30.64 | 32.70 |

The candidate transfers 144 worlds in 3.229389 s short and 746 in 22.808162 s
busy. Both versions retain final image hashes, 152/752 scene frames and
912/6,683 model calls, with zero heap/bitplane-access violations. Code, globals,
stack, assets, heap and indexed pages sample as Fast RAM. Completed batches
record CACR `80008000`; Windows output is verified muted before tests while
ordinary Paula/audio.device and emulation remain enabled. These count fresh
transferred worlds, rather than display deadlines or repeated images.

The normal build reproduces the measured Game and benchmark byte for byte.
Both `build/amiga-rtg/` and `build/amiga-rtg-gcc/` contain the refreshed seven
RTG-040 executable/launcher files and current ReadMe. Publication/source
identities are checked by `verify_profiled_core_trial.py --production`.
Its native checks pass 262,140 division cases, 1,664 CPU copies, 1,456 fills,
Fast allocation/overflow/reallocation/heap-lock/stack-restoration checks and
4,096 scalar storage cases. The public trainer builds and exports its own
metadata-fingerprinted capture; import retains the reference RAM/pages and
reproduces **every recorded function count array**. That directly imported
portable dataset is the release input. Auxiliary checks compile with their
ordinary flags; profiling applies to the game core only.

The build guards now recognize the PGO hot/unlikely and training metadata
sections as Fast, plus longword `RELRELOC32` and compact `RELOC32SHORT` object
records. Focused tests reject malformed/truncated relocation blocks and wide
references following them. Counter tests cover identities, extents, duplicates,
truncation, source/options/version drift and word order. All linked objects
retain their arithmetic audit. The only remaining ordinary compiler warning
is the legacy SDK's existing non-const `fwrite` prototype.

Evidence remains in `gcc-pgo-current-probe/`, `gcc-pgo-training/` and
`gcc-pgo-trained/`, checked by `verify_pgo_training.py` and
`verify_profiled_core_trial.py`. The public workflow roundtrip remains under
`gcc-pgo-trained/public-validation/`. These checks retain the existing native
baseline without expanding original-execution parity coverage. **50 FPS is
still unachieved**; at that stage the busy interval needed another 34.6% reduction.

## Source caches and full-row batching, 2026-10-17

Three further private trials preserve the complete deterministic RAM/page
hashes, 752 world/physics steps, 1,000 PAL services and zero guards. None
delivers a substantial core gain against the preceding 30.64/s busy build;
no candidate actual-flight FPS is claimed for these three experiments:

| Trial | Baseline / candidate drawn step | Time saved |
| --- | ---: | ---: |
| Local source pointer with refresh after possible binding calls | 30.333 / 30.360 ms | -0.027 ms |
| Pass that pointer through static tuple/stream helpers | 30.333 / 30.199 ms | 0.134 ms |
| Batch complete prepared terrain rows between existing audio polls | 30.333 / 30.162 ms | 0.171 ms |

Both source-cache variants retain both 524-sample host replays. Each passes
256 host and 32 native mixed-width, odd-address, low-buffer, callback-rebinding
and nested-argument cases, comparing both complete storage owners. Removing
the refresh deliberately fails. The helper variant reduces source-global
assembly references in the draw-stream module from 888 to 515, but that static
reduction does not predict a material timing gain. Private generated code
and reviews remain in `gcc-local-source-cache-v2/` and
`gcc-threaded-source-cache-v2/`, checked by `verify_source_cache_trials.py`.
The earlier empty transformation and failed helper-signature compilation are
retained separately and were never timed.

The terrain trial advances copies of the same exact integer edge DDAs and
combines only contiguous full-width prepared-material rows. Batches stop at
edge changes and the original sixteen-row cooperative audio checkpoints.
It passes 4,096 general and 4,096 prepared host scan cases, 32 prepared native
cases, live scratch/output aliases, complete canvas state, poll counts and
sampled pixels at every poll. The host/native checks exercise 253/13 batches.
A deliberately seventeen-row limit fails the poll comparison. Both full host
replays and native fixed hashes also match. Sources and the excluded review
remain in `gcc-full-row-batches/`, checked by
`verify_full_row_batch_trial.py`. No lookup, division, allocation, copy,
detail or timing concession is introduced by these experiments.

All three completed batches retain executable/source/config identities,
Fast-only Hunk and arithmetic audits, cache state and host muting verified
before tests. Ordinary Paula emulation remains enabled. These results redirect
work away from broad source-pointer caching and small row-setup reductions.

## Clipping and RTG driver probes, 2026-10-17

A new GCC-only canonical clipper processes complete planes in stack buffers.
Chronological keys preserve the original last shared scratch write and retained
model word, while unsafe crossings and aliases retain the preceding owner.
It passes 8,192 host comparisons (7,660 accepted, 532 declined unchanged),
64 native comparisons (61 accepted, three declined unchanged), both complete
host replays and native fixed RAM/page hashes. Reversing the scratch-key
comparison fails the reference. Nevertheless, its paired drawn-step mean
regresses from **30.334 to 30.836 ms**, adding **0.502 ms**. It is excluded;
no candidate flight FPS claim is made. Source/config/executable identities,
verified muting, cache state and checks remain in `gcc-batch-canonical/`,
checked by `verify_batch_canonical_trial.py`. This differs from the earlier
vbcc batch trial: it uses private stack buffers, retains canvas scratch and
supports the retained model word.

An isolated RTG probe compares the current Fast RAM fill/material kernels
with `graphics.library` `SetWriteMask`/`RectFill` operations. All **320,000
driver pixel readbacks** match for masks 255, 2, 242, 0 and 15, including
all full-byte input values and pixels outside the rectangle. Timings retain
the nominal 68040/25, JIT-disabled setup and muted host output. Driver intervals
include a final `ReadPixel`; CPU intervals use the production memory/material
implementation. These are primitive throughputs, not flight FPS:

| Operation | Fast RAM CPU | RTG driver |
| --- | ---: | ---: |
| Opaque 320x200 rectangle | 572.20 us | 63.23 us |
| Set material bit over 320x200 | 1,421.91 us | 119.05 us |
| Set material bit over a 320-pixel row | 9.35 us | 54.65 us |

The driver benefits large rectangles, but replacing each scanline with an OS
call is substantially slower. A useful accelerated renderer would need grouped
rectangles and different display ownership; this probe does not justify a
per-row replacement or change the production renderer. Sources, Fast Hunk and
arithmetic audits, derived configuration and readbacks remain in
`rtg-driver-fill/`, checked by `verify_rtg_fill_probe.py`. No physical graphics
card or expanded original-parity claim is made.

Current host path counts retain both workload hashes. Prepared OR spans visit
21,483,872 pixels, while general prepared spans visit 1,477,738 (6.44% of their
combined visits). General non-prepared spans visit another 8,490,333 pixels.
This bounds the remaining opportunity from extending the prepared-material
kernel; it does not establish a native saving. Counts and source identity
remain in `gcc-current-scan-paths/`.

Two further compiler trials retain the complete native workload hashes but
are excluded. Combining only the segment clipper and line backend in one GCC
translation unit changes the drawn-step mean from **30.333 to 30.242 ms**;
forcing their fixed child helpers inline reaches **30.214 ms**. Both variants
also retain the fixed host hashes and both 524-sample host replays. At best this
saves **0.119 ms**, insufficient to justify the build grouping change under the
current focus on larger gains. Sources and measurements remain in
`gcc-segment-fusion/`.

Reserving A4 for a biased source-bank pointer across both compilers produces
smaller code and removes many source-global loads, but the current complete
core regresses from **30.334 to 30.783 ms**, adding **0.449 ms**. Its 4,096
native mixed-width, odd-address, bank-endpoint and owner-rebinding checks pass.
Private entry and cleanup shims retain the CRT register convention; production
headers, calling conventions and packages are unchanged. This repeats the
direction of an older A4 trial against its different, slower baseline. Current
evidence remains in `gcc-register-source-current/`; do not infer speed from
smaller code or fewer global references. A separate local `restrict` inspection
produces identical scalar-helper assembly and remains in
`gcc-scalar-alias-check/`, without a runtime timing claim.

`verify_compiler_layout_trials.py` checks both current compiler trials,
including source/executable/config identities, Fast Hunk attributes, arithmetic
audits, native hashes, cache state and muting before tests. No candidate actual
flight rate is claimed for either trial. Their production baseline measured
**30.64/s busy**, requiring a **38.7%** reduction to reach 50/s at that stage.

## Renewed 50 FPS investigation, 2026-10-17

A new sampled model/command profile uses the committed 30 FPS build as its
baseline. The native drawn-step mean is **30.920 ms**, versus **31.638 ms**
with the diagnostic enabled. Both retain the complete fixed-workload RAM/page
hashes, 752 world/physics steps, 1,000 PAL services and zero guards. Source and
derived-config identities, Fast Hunk attributes, cache state and host muting
before tests are retained in `gcc-model-cost-profile/`. Production is unchanged
by this diagnostic.

Each bucket samples one in sixteen calls; its estimated inclusive cost removes
only its own calibrated 15.614 us clock delta. Tested-face commands estimate
8.44 ms per world, segment-pair commands 3.88 ms and prepared terrain canvas
drawing 3.81 ms. These estimates include child instrumentation, may be biased
by periodic call order, and must not be added or presented as flight FPS.
They keep raster/command work ahead of further matrix tuning. Earlier full-core
and renderer-only LTO trials regressed and remain excluded.

A current host line count retains both workload hashes and finds 21,522
eligible unfogged lines with 472,746 major-axis dots. Horizontal lines account
for 10,910 calls and 141,543 dots; lines with an endpoint outside the viewport
account for 2,784 calls and 227,547 dots. Counts and source identity remain
in `gcc-line-shape-count/`.

The GCC RTG-040 canvas now restricts the exact line DDA to its visible minor-axis
interval and uses packed spans for horizontal lines. Extreme, suppressed,
fogged and owner-aliased inputs retain the preceding walk. Its paired native
drawn-step mean falls from **30.920 to 30.333 ms**, saving **0.587 ms**.
Both complete native RAM/page hashes match. Independent comparisons pass
16,384 host and 256 native cases, retaining all canvas state, indexed pixels,
external sentinels, masks and scratch/output aliases. A deliberately omitted
endpoint fails the reference. Both 524-sample host replays and all 3,501 pinned
rasters match; all four classic vbcc canvas object bodies remain unchanged.
CPU evidence remains in `gcc-clipped-line-range/`, checked by
`verify_clipped_line_trial.py`.

Paired ordinary Paula flights improve from **41.33 to 41.87/s** short and
**30.20 to 30.64/s** busy. The candidate transfers 147 fresh worlds in
3.510712 s and 747 in 24.376515 s. The two versions retain the final images,
152/752 scene frames and 912/6,683 model calls. Guards and renderer bitplane
accesses remain zero, all sampled CPU memory remains Fast, and the completed
batch records CACR `80008000`. Windows output is verified muted before every
flight while ordinary Paula remains active. These are actual fresh-image
rates, rather than display deadlines or a skipped-detail workload.

The normal build's Game and benchmark match the timed executables byte for
byte. All seven RTG-040 files are refreshed in `build/amiga-rtg/` and
`build/amiga-rtg-gcc/`, with Fast-only Hunks and no software 64-bit or
double-precision arithmetic references. Flights and publication are checked
by `verify_clipped_line_flights.py --production`. Earlier production verifiers
require their recorded checkouts and staging. These checks preserve the
existing native baseline without expanding original-execution parity coverage.
The 50 FPS goal remains open.

## Span drawing, colour setup and FPS measurement, 2026-10-16

The current GCC RTG-040 renderer combines three previously measured changes:
computed-entry longword spans with exact word/byte prefixes and tails,
direct unfogged colour masks with deferred sixteen-entry maps, and forced
inlining of the existing clipping intersection helper. The public helper
symbol, all C arithmetic, directed edges, clipping state/carry, collapsed
faces, coverage and cooperative audio checkpoints retain their contracts.
Other compilers retain their existing shader bodies. There is no new lookup
table, framebuffer, frame copy, allocation, FPU requirement or detail change.

Their combined native drawn-step mean falls from **31.540 to 30.921 ms**,
saving **0.619 ms**. The initial detailed-profiler flight comparison improves
busy flight from 29.46 to 29.90/s, while its short rate changes from 41.20
to 40.82/s. Counts can change with startup/presentation phase; rates always
use actual fresh transferred worlds and active intervals.

The Amiga entry now collects detailed CPU costs only with `--profile`.
Normal play avoids unused outer-loop and transfer timing reads. The new
`--fps-profile` mode reuses the existing service timestamp for its active
interval and counts complete fresh world transfers. It keeps the normal
rendering, 60 Hz RTG service configuration, simulation work, Paula requests
and 50 Hz music owner. Its statistics add no per-service/audio cost timers.
The detailed mode retains those timers and their existing cost reports.

With the same FPS-only entry in both executables, the paired flights improve
from **41.44 to 42.02/s** short and **29.60 to 30.12/s** busy. The candidate
transfers 150 fresh worlds in 3.569371 s and 748 in 24.829307 s. A fresh-boot
repeat transfers 148 in 3.559917 s (41.57/s) and 748 in 24.828946 s
(30.12/s). A detailed-profiler control using the same candidate binary
transfers 746 in 24.946190 s (29.90/s), demonstrating the observer cost.
Both final images, 152/752 scene frames and 912/6,683 model calls match.
All runs have zero guards, code/state/stack/assets/heap/pages sample as Fast,
and both completed FPS batches record CACR `80008000`. Windows output is
muted before every run while Paula/audio.device remains enabled.

Independent checks pass 313,416 host and 5,832 native small span cases,
plus 120 large cases per target through 128,001 bytes; 4,096 host general
and prepared scan cases, plus 128/32 native cases with live scratch/output
aliases and sampled pixels at audio polls; 32,768 native colour-mask cases;
and 32,768 host/2,048 native clipping-stage cases with retained closing tags,
counter wrap, signed boundaries and output/carry aliases. Deliberately wrong
span endpoints, colour masks and pass counts fail their references. Complete
native fixed RAM/page hashes, both 524-sample host replays and all 3,501 pinned
rasters match. Eight classic canvas/clip object bodies remain unchanged across
the four vbcc targets, and the updated platform entry compiles for all four.
These checks preserve the existing native baseline; they do not expand
original-execution parity coverage.

The normal build's Game and benchmark match the timed executables byte for
byte. All seven RTG-040 files are refreshed in `build/amiga-rtg/` and
`build/amiga-rtg-gcc/`; every linked Hunk requires Fast RAM and arithmetic
audits find no software 64-bit or double-precision library references.
Evidence and publication identities remain in
`build/amiga-hardware-performance/gcc-renderer-fps/`, checked by
`verify_renderer_fps.py --production`. The combined renderer checks and
detailed comparison remain in `gcc-renderer-bundle/`, checked by
`verify_renderer_bundle.py`. Earlier production verifiers require their
recorded checkouts for current staging/package assertions.

A further closure-loop trial forces its plane dispatcher inline and unrolls
the four closing planes. It retains both host replays, pinned rasters and
native full RAM/page hashes, but saves only 0.028 ms (30.921 to 30.893 ms).
It is excluded; its sources and measurements remain in `gcc-closure-unroll/`.

Two other private trials are excluded. Compiling only `model.c` and
`draw_stream.c` with `-Os` shrinks their object files from 110,484 to 47,060
bytes, but regresses native cost from 31.540 to 35.333 ms. Both host replays,
pinned rasters and complete native hashes match. Evidence remains in
`gcc-small-model-code/`, checked by `verify_small_model_cpu.py`. A guarded,
aligned `MOVE16` RTG copier passes 5,376 native guarded comparisons and
192,000 driver pixel readbacks per version, but its 120-transfer mean
regresses from 1.269 to 1.413 ms. Production retains its existing `MOVEM`
copy. That isolated display probe makes no flight FPS claim; evidence remains
in `rtg-move16-copy/`, checked by `verify_rtg_move16_probe.py`.

## Uniform background bands, 2026-10-16

The GCC RTG-040 compact, unfogged background batches rows whose four corner
heights prove that the entire affine rectangle has one sky/ground colour.
Each batch stops at the next original sixteen-row cooperative audio poll.
The renderer reads eligibility after that poll, preserving callbacks that
change the canvas dimensions or material target. Storage overlapping the
canvas owner retains the previous row path, apart from its two complete
material arrays. Fogged and other target/compiler paths retain their owners.
No table, division, buffer, copy, allocation or drawing-detail change is added.

The paired native drawn-step mean falls from **32.477 to 31.539 ms**, saving
**0.938 ms**. Actual muted-host Paula flights improve from **39.73 to 41.16/s**
in the short case and **28.68 to 29.46/s** in the busy case. The candidate
transfers 149 fresh worlds in 3.619747 s and 749 in 25.428216 s. These rates
use transferred worlds and active intervals, rather than display deadlines.
Both final images and 152/752 scene frames with 912/6,683 model calls match.
There are zero guards, code/state/stack/assets/heap/pages sample as Fast RAM,
and the post-flight CACR is `80008000`. The busy-flight 30 FPS target remains
open. An initial comparison started with host sound unmuted; it is retained
as exploratory evidence. The published repeat verifies muting before the
independent check and all four flights, with Paula emulation unchanged.

Independent comparisons pass **2,048 host and 32 distributed native cases**,
retaining all game RAM, canvas state and external bytes, including material
aliases and poll-time width, height and target changes. The host cases retain
18,054 polls, with sampled pixels at each checkpoint. A deliberately wrong
seventeen-row batch preserves final pixels but fails the poll comparison.
Complete deterministic RAM/page hashes, both 524-sample host replays and all
3,501 pinned rasters match. All four classic vbcc terrain object bodies remain
unchanged against the production source. The normal Game and benchmark match
the timed trial byte-for-byte; linked Hunks require Fast RAM and the arithmetic
audit finds no software 64-bit or double-precision library references.

All seven RTG-040 package files are refreshed in `build/amiga-rtg/` and
`build/amiga-rtg-gcc/`. Sources, reports, config/executable hashes, audio policy
and publication identities remain in
`build/amiga-hardware-performance/gcc-background-bands/`, checked by
`verify_background_bands.py --production`. This qualifies the native change
without extending original-execution parity coverage. The preceding canvas
arithmetic verifier requires its recorded checkout for staging-file assertions.

A following host count finds 7,223 of 12,927 remaining staged clip calls
whose input is wholly outside one source plane and wholly inside every earlier
plane. They cover 29,289 input vertices. This identifies a possible exact
rejection path; it is a count, not a native saving or a shipped shortcut.
Full RAM/page hashes and zero guards remain intact. Evidence and source
identities are retained in `gcc-clip-reject-count/`.

A private trial implements that rejection while retaining every reached
stage's first/last tuples, flags, byte-sized pass count, scratch and retained
high word. Its paired drawn-step mean is **31.523 ms against 31.539 ms**,
saving only **0.016 ms**. It is excluded as negligible. The trial passes
1,920 host and 240 native independent stage-state cases, both 524-sample
host replays, all 3,501 pinned rasters and complete native RAM/page hashes
with zero guards. Hunks require Fast RAM and host output is muted before
tests, with Paula unchanged. Broader carry-alias qualification and actual
flight timing were not pursued after the CPU result. The production clipper
remains unchanged. Compressed executables and reports remain in
`gcc-clip-reject/`, checked by `verify_clip_reject_cpu.py`.

A separate private projection trial tries `DIVS.W`, tests its overflow flag
and retains the full native 32-bit divide when a quotient exceeds the signed
word range. It preserves **393,204 native quotient comparisons** against the
long divide, covering every positive signed-word depth, signed extremes,
quotient limits and randomized dividends. The host fixture also rejects a
deliberately truncated wide quotient. Both complete host replays, pinned
rasters and native full RAM/page hashes match, with zero guards. However,
the paired drawn-step mean regresses from **31.539 to 32.517 ms**. It is
excluded; the production canvas retains its native long divides. Host output
is muted before the tests and Paula is unchanged. No candidate flight FPS
claim is made. Sources, compressed executables, identities and reports remain
in `gcc-word-quotient/`, checked by `verify_word_quotient_cpu.py`.

A private prepared-material span trial replaces the existing memory OR loop
with four-register `MOVEM` loads/stores and register OR operations. Its
**16,592 native byte-oracle cases** pass for all material colours, sixteen
alignments, short tails, 64 KiB boundaries and sentinels. Complete native
RAM/page hashes, both host replays and pinned rasters also match. However,
the paired drawn-step mean regresses from **31.540 to 32.077 ms**, so it is
excluded. Production retains its ordinary memory OR loop. Host output is
muted before the tests with Paula unchanged; no flight FPS claim is made.
Source, identities and compressed executables remain in `gcc-material-movem/`,
checked by `verify_material_movem_cpu.py`.

## Current scene cost profile after background batching, 2026-10-16

A refreshed native profile pairs the **31.539 ms** production benchmark with
a **32.135 ms** diagnostic build. Both retain complete deterministic RAM/page
hashes, 752 world/physics steps, 1,000 PAL services and zero guards. Counters
reset after startup, immediately before the fixed workload. Source hashes,
effective nominal 68040/25 MHz settings, Fast Hunk attributes and host muting
before both runs are verified; Paula remains unchanged. The arithmetic audit
finds no software 64-bit or double-precision library references.

The inclusive intervals, after subtracting only each interval's own clock
delta, measure **15.51 ms per world for `UPDATE_FALSE_FOLLOWUP`** (follow-up
scenery/model drawing), **4.66 ms for `UPDATE_MAP`**, **3.01 ms for the HUD**,
**2.13 ms for the grid** and **0.82 ms for the terrain background**. The
matrix-mark phase, including its material-to-display copy, measures 0.56 ms.
The complete scene interval measures 25.50 ms. Parent intervals include child
instrumentation, so these nested values must not be added. They guide the
next model/command investigation and are not actual-flight FPS measurements.
The EClock calibration measures a 15.649 us interval delta and 31.985 us read
pair. Production source and packaged executables remain unchanged.

Evidence and scoped verification remain in
`build/amiga-hardware-performance/gcc-after-background-profile/`, checked by
`verify_after_background_profile.py`. Completed generated assembly, ELF
objects and duplicate executables are retained with verified gzip
reconstruction and hash manifests to respect the artifact budget.

## Native 32-bit canvas arithmetic, 2026-10-16

The GCC RTG-040 canvas selects native 32-bit quotient/remainder operations
for its word-valued divisors. Its previous reciprocal helper required full
long multiplies and correction code. On this measured 68040 profile, the
native operations are cheaper. The selector is local to the canvas translation
unit; other modules and compilers retain their existing arithmetic. Nonzero
divisors, complete signed/unsigned 32-bit quotients, exact remainders and the
wide-product fallback retain their semantics. No table, buffer, frame copy,
allocation, FPU requirement or drawing-detail change is added.

The paired native drawn-step mean falls from **33.344 to 32.478 ms**, saving
**0.866 ms**. A separate three-way comparison measures 32.477 ms for native
division, 32.709 ms when retaining the unsigned power-of-two shift dispatcher,
and 32.763 ms with both signed/unsigned shift dispatchers retained. All runs
retain complete deterministic RAM/page hashes and zero guards. A host count
finds 134,055 unsigned canvas calls outside the signed helper, of which
41,249 use power-of-two divisors; signed calls total 363,180, with 18,838
power-of-two divisors. Despite that frequency, retaining the dispatchers is
slower overall on this target. The ordinary reciprocal/shift helper remains
the default outside the selected canvas.

Actual Paula flights improve from **38.77 to 39.96/s** in the short case and
**27.87 to 28.69/s** in the busy case. The candidate transfers 150 fresh worlds
in 3.753639 s and 750 in 26.137707 s. Rates use actual transferred-world counts
and active intervals; phase changes can vary those counts. Both final images,
the 152/752 scene frames and 912/6,683 model calls match, with zero guards and
sampled code, state, stack, assets, heap and indexed pages in Fast RAM. Host
output is verified muted while Paula remains active. A register snapshot taken
after the completed flight batch records CACR `80008000`, with both guest
caches enabled. The 30 FPS busy-flight target remains open.

Independent checks compare the selected native instructions with the frozen
reciprocal implementation for **393,210 divisor/value cases** and **8,192 wide
multiply/divide cases**, on both host and Amiga. They cover every nonzero word
divisor, signed extremes, full unsigned dividends, quotient/remainder pairs
and the low 32 bits of wide quotients. A deliberately wrong quotient fails the reference.
Both 524-sample complete RAM/page host replays and all 3,501 pinned rasters
match. Four classic vbcc canvas object bodies remain unchanged against the
final production headers. The normal production Game and benchmark match the
timed executables byte-for-byte, all Hunks require Fast RAM, and the arithmetic
audit finds no software 64-bit or double-precision library references. The Game
shrinks by 4,668 bytes.

All seven RTG-040 package files are refreshed in `build/amiga-rtg/` and
`build/amiga-rtg-gcc/`. Evidence, independent reference sources, effective
config checks, audio policy and publication identities remain in
`build/amiga-hardware-performance/gcc-canvas-native-divide/`, checked by
`verify_canvas_native_divide.py --production`. The initial CPU-only comparison
remains in `gcc-native-division-cost/`, and divisor counts remain in
`gcc-canvas-divisor-count/`. Qualification covers this native optimization
without extending original-execution parity coverage.

A separate word-product projection trial derives axis coefficients from the
existing reciprocal table, then applies word products and one correction.
It passes **10,223,592 host and 16,384 native coordinate quotient checks**, both
complete host replays, a missing-correction negative control and four unchanged
classic canvas bodies. Its paired drawn-step mean regresses from **33.344 to
33.750 ms**, so it is excluded. There is no candidate flight FPS claim.
Verified compressed artifacts and reports remain in `gcc-word-projection/`,
checked by `verify_word_projection_trial.py`.

## Packed glyphs and batched text rows, 2026-10-16

The GCC RTG-040 three-pixel glyph path updates each row with packed CPU
longwords and the existing nibble expansion table. It preserves the fourth
material and displayed bytes independently, retaining distance shading there.
A glyph ending exactly at the indexed page boundary uses the existing
three-byte loop. The eight-pixel text path resolves the component and source
once for the complete glyph, then applies two masked nibble groups per row.
It preserves the original covered-pixel write count and each row's publication
revision. Bound text coverage and exceptional source/component/shift cases
retain their previous owner. There is no new table, buffer, division, frame
copy, Chip RAM allocation or drawing-detail change.

The paired native drawn-step mean falls from **34.049 to 33.344 ms**, saving
**0.705 ms**. Three-pixel packing alone measures 33.741 ms. Actual Paula
flights improve from **37.34 to 38.77/s** in the short case and **27.32 to
27.87/s** in the busy case. The candidate transfers 147 fresh worlds in
3.791780 s and 747 in 26.800666 s. Both actual final images match, with
152/752 scene frames, 912/6,683 model calls, zero guards and sampled code,
state, stack, assets, heap and indexed pages in Fast RAM. Windows output is
verified muted while Paula emulation remains active. The 30 FPS busy-flight
target remains open.

Each glyph path passes 4,096 host and 64 distributed native comparisons
against the previous implementation, including component/page boundaries,
shifts, clear/inverse modes, shaded display bytes, semantic-only work,
unchanged images and revision wrap. Comparisons retain the complete indexed
owner, including counters. Deliberately broken three-pixel coverage and
eight-pixel low-nibble writes fail their references. A further host check
compares 4,096 eight-pixel cases with coverage alternately bound and unbound,
retaining every coverage cell and ink byte. Complete deterministic RAM/page
hashes and both 524-sample host replays match. All eight affected vbcc object
bodies remain unchanged across RTG-020, RTG-040, AGA-040 and AGA-060, including
compilation against the final production headers.

The normal production Game and benchmark match the timed trial byte-for-byte;
all seven RTG-040 package files are refreshed in `build/amiga-rtg/` and
`build/amiga-rtg-gcc/`. Evidence, config/executable identities, audio policy
and publication hashes remain in
`build/amiga-hardware-performance/gcc-packed-glyph8/`, checked by
`verify_packed_glyph8.py`; the isolated three-pixel trial remains in
`gcc-packed-glyph/`, checked by `verify_packed_glyph.py`. These checks qualify
the native optimization without extending original-execution parity coverage.

## Terrain coverage and assembly-range trials, 2026-10-16

A fresh host count finds 262,335 already-set material bits among 21,483,872
prepared terrain pixel visits (1.22%). Only 1,787 of 70,671 spans are wholly
redundant, covering 121,689 pixels. Both complete deterministic RAM/page hashes
remain unchanged. This does not justify a per-row coverage cache ahead of
other renderer work. Counts and current source/header identities remain in
`gcc-material-coverage-count/` and `gcc-material-coverage-host-cache/` under
`build/amiga-hardware-performance/`.

A separate private GCC trial replaces the span assembly's general memory
clobber with exact read/write array operands. The actual ordinary longword
fill, mapped-colour and prepared-material loops retain their operations.
Its paired drawn-step mean is **33.315 ms against 33.344 ms**, saving only
**0.029 ms**. It is excluded as negligible; production assembly declarations
remain unchanged. This is a CPU-only comparison, with no candidate flight FPS
claim. Both native core runs retain complete deterministic RAM/page hashes,
752 world steps and zero guards. All linked Hunks require Fast RAM, and host
output is verified muted while Paula remains enabled.

The trial passes 313,416 host and 5,832 native independent span cases, plus
4,096 host and 32 native general/prepared scan comparisons each. These retain
all original RAM and canvas state, scratch/output aliases, poll counts and
sampled image bytes at audio checkpoints. Evidence and reversible compressed
executables remain in `gcc-precise-span-asm/`, checked by
`verify_span_core_trial.py gcc-precise-span-asm`. These measurements do not
extend original-execution parity coverage.

Another private trial derives the unfogged colour masks directly and defers
the sixteen-entry map until a general per-pixel walk requires it. Its paired
drawn-step mean is **33.234 ms against 33.343 ms**, saving only **0.109 ms**.
It is also excluded under the substantial-gain priority. Checks pass 32,768
host/native colour-operation cases with 524,288 byte samples, including high
complement bits, negative colour selection and cross-plane mapping. A wrong
mask fails the independent byte expression. Both 4,096-case host and 32-case
native general/prepared scans retain complete RAM/canvas state and sampled
pixels at audio polls. The fixed workload and both 524-sample host replays
match, and all four vbcc canvas object bodies remain unchanged. Both native
core hashes match with zero guards, Fast Hunks and muted host output while
Paula remains active. No actual-flight FPS claim is made. Evidence remains in
`gcc-lazy-colour-map/`, checked by
`verify_span_core_trial.py gcc-lazy-colour-map`.

A third private trial stores the canvas's signed-word input/near-clipped
coordinates in compact views inside the existing scratch allocation. The
canonical projection-reuse reader uses the same views. GCC/vbcc layout probes
retain all twelve shared size/offset values, and the fixed workload plus both
524-sample host RAM/page replays match. However, its paired native drawn step
regresses from **33.345 to 33.511 ms**. It is excluded; no geometry-format
change ships. Both native core hashes match with zero guards, Fast Hunks and
verified muted host output while Paula remains active. Actual-flight timing
and broader scratch/output-alias qualification were not pursued after this
regression. Evidence remains in `gcc-word-geometry/`, checked by
`verify_word_geometry_core.py`.

The geometry trial's first boot stalled before either benchmark opened its
log. Repeated bounded debugger snapshots locate the CPU in WinUAE's
filesystem-helper wait loop with unchanged trap status. After PID-verified
quit and actual exit, the failed owned disk was preserved as a verified
compressed XOR delta against the retained diagnostic basis. Only the owned
test HDF was refreshed from the unchanged source disk. The successful repeat
retains the same config/executable identities and a fresh mute record; the
failed boot is excluded from timing. Its diagnostics and disk reconstruction
hashes remain in `gcc-word-geometry/boot-failure-1/`.

## Terrain material spans and row loops, 2026-10-16

The GCC RTG-040 scanner groups rows until either active edge ends and compiles
opaque integer and mapped fractional spans with fixed mode bits. It retains
the same edge phase, clipped endpoints, row order and cooperative audio polls.
Source geometry, complete canvas state and prepared descriptors remain intact.

The scene initializes every covered material row in `UPDATE_DISPLAY_PLANES`
before `UPDATE_MAP`. Background values are four-bit colours, and every map
colour operation preserves that range. An explicit prepared-terrain entry
passes this property through the canvas. For its common mask/ink pair,
`(material & 13) ^ 2` is exactly `material | 2`. The scanner applies that one
bit with ordinary CPU longword OR operations, retaining alignment bytes and
tails. General canvas callers keep the existing colour operation. This adds
no frame buffer, copy, division or Chip RAM allocation.

The paired native drawn-step mean falls from **36.040 to 34.050 ms**, saving
**1.990 ms**. Dedicated row loops alone measure 35.562 ms; the prepared
material kernel saves another 1.512 ms. Ordinary Paula flights improve from
**36.37 to 37.33/s** in the short case and **25.97 to 27.32/s** in the busy
case. The candidate transfers **147 fresh worlds in 3.938173 s** and **747 in
27.339429 s**. Complete deterministic RAM/page hashes and both actual final
images match, with 152/752 scene frames, 912/6,683 model calls, zero guards and
sampled code, state, stack, assets, heap and indexed pages in Fast RAM.
Windows output is verified muted while Paula emulation remains active.
The busy-flight 30 FPS target remains open.

Checks pass **16,592 host and native span cases**, covering all sixteen
material values and alignments, short tails, 64 KiB boundaries, large spans
and sentinels. Both 4,096-case host general/prepared scan comparisons retain
full original RAM and every canvas byte, including private intersections,
coverage and sampled pixels at audio polls. The prepared path also passes
32 distributed native scan cases and live scratch/output aliasing. A wrong
material bit fails the span reference. All 3,501 pinned rasters and both
524-sample complete RAM/page host replays match. Twelve affected vbcc object
bodies remain unchanged across RTG-020, RTG-040, AGA-040 and AGA-060.
Performance qualification here is GCC RTG-040 only.

A further 256 host/native general-API cases cover every full-byte input value
with the same mask/ink, including upper bits that must still be cleared.
Removing the prepared-material restriction fails that reference comparison.

The normal production Game and benchmark match the qualified trial
byte-for-byte. Sources, reports, config/executable identities and audio policy
remain in `build/amiga-hardware-performance/gcc-material-bit-span/`, checked
by `verify_material_bit_span.py --production`. This qualifies the existing
native runtime without extending original-execution parity coverage.

The initial row-loop trials remain in `gcc-scan-chunks/`: grouping edges alone
measures 35.812 ms against 36.040 ms; grouping plus dedicated loops measures
35.561 ms. Each passes 4,096 host and 128 native full-state reference cases,
all pinned rasters, both replays, missing-endpoint negative controls and four
unchanged vbcc canvas bodies. Their core-only checks are recorded by
`verify_scan_chunks.py` at the preceding checkout. Host row counts remain in
`gcc-scan-row-count/` and `gcc-scan-map-count/`: the reached terrain spans use
mask 13/ink 2, with 64,656 of 70,671 nonempty terrain spans covering a full row.

## HUD costs after the terrain improvement, 2026-10-16

A private native profile measures the current HUD owners. Its drawn-step mean
is 34.298 ms against the uninstrumented 34.050 ms. Both retain the complete
deterministic RAM/page hashes, 752 world steps and zero guards. Windows output
is verified muted with ordinary Paula emulation enabled. The calibrated clock
interval is 15.589 us and the read pair is 31.946 us.

After subtracting each interval's own clock delta, panel-frame drawing costs
0.657 ms per world, postflight HUD drawing 0.919 ms, altitude readouts 0.509 ms,
speed readouts 0.446 ms and heading readouts 0.374 ms. These are inclusive
diagnostic intervals, with child instrumentation still present. They must not
be added to nested backend measurements or presented as actual-flight FPS.
Only 203 of the 752 worlds use the normal cockpit; the remainder include
external views. There are only three bulk bitmap-copy calls, costing about
0.002 ms per world. The panel-image backend has 192 calls and costs 0.271 ms
per world. Bulk cockpit copying is therefore a lower priority than repeated
HUD drawing in this workload.

A freshly rebuilt host counter observes 2,162 packed-BCD conversions and
18,979 repeated subtraction steps. Of those calls, 2,145 have inputs below
10,000; none have inputs at or above 100,000,000. The full deterministic
RAM/page hashes remain unchanged. This count does not justify adding a large
formatter table ahead of measured renderer work. Profile identities and
reports remain in `build/amiga-hardware-performance/gcc-current-hud-profile/`,
checked by `verify_current_hud_profile.py`; host formatter counts remain in
`gcc-bcd-work-count/` with current source/header identities in
`gcc-current-host-cache/`.

## Excluded paired-projection caches, 2026-10-16

Two private caches retain the exact paired projection quotients, keyed by
complete signed-word coordinates, positive depth and integer/fractional scale.
Camera offsets and canvas ownership remain outside the cache. Both are
excluded under the substantial-gain priority; production rendering is unchanged.

| Cache | Paired baseline / candidate drawn step | Game size increase |
| --- | --- | --- |
| 128 entries, 2 KiB Fast RAM | 36.039 / 36.171 ms | 1,944 bytes |
| 256 entries, 4 KiB Fast RAM | 36.039 / 36.020 ms | 1,968 bytes |

The larger cache saves only 0.019 ms; the smaller one regresses. Both pass
65,536 host and 4,096 native arithmetic cases, with six calls per case covering
cache hits, collisions, scale changes and exact full quotients. A deliberately
incomplete key fails the host comparison. All 3,501 pinned raster cases and
both 524-sample complete-RAM/page host replays match. Native core runs retain
the complete deterministic RAM/page hashes and zero guards. All four vbcc
canvas object bodies remain unchanged, and every linked Hunk requires Fast
RAM. Host audio is verified muted with ordinary Paula emulation enabled.
The trial was stopped through PID-verified IPC after the complete core timings
ruled it out, with process exit verified before further compilation. Candidate
flight runs were not performed; these are not FPS measurements.

Evidence is retained in `build/amiga-hardware-performance/gcc-projection-cache/`,
checked by `verify_projection_cache.py --cpu-only`. Source additions reverse
exactly to the unchanged production canvas.

Freshly rebuilt host diagnostics using the current frontend layout retain the
same deterministic RAM/page hashes. Only 167 of 4,512 terrain polygons lie
wholly inside all four source clipping planes, too few to justify extending
the existing model projection reuse to that path. Across the full workload,
363,180 scalar projections include 120,653 polygon point pairs. A 256-entry
pair cache hits 70,576 of those polygon pairs, but that host count does not
predict a useful native saving. Evidence remains in `gcc-map-eligibility/`
and `gcc-projection-repeats/`.

The same workload makes 124,417 multiplication/division helper calls. Only
7,405 reach the wide-product bit loop, with 88,835 total loop rounds; all
7,405 mathematical quotients fit 32 bits. Cancelling common powers of two
would make 2,197 of those products fit 32 bits. These are host counts, not a
native timing claim or a reason to add a new division algorithm without a
measured benefit. Evidence remains in `gcc-wide-muldiv-count/`.

## Current raster cost profile, 2026-10-16

A finer native profile retains complete deterministic RAM/page hashes and
zero guards, with host audio output verified muted and Paula emulation enabled.
Its mean rises from 36.040 to 46.956 ms because of instrumentation. These
are diagnostic inclusive intervals, not actual-flight timings; only each
interval's own calibrated clock delta is subtracted. Child instrumentation
remains inside parent intervals, so nested values must not be added.

The paired-edge scan measures about **5.90 ms per world**, while edge
preparation measures 1.04 ms and the polygon projection loop 0.77 ms. Canvas
line drawing measures 1.58 ms. Staged canonical clipping measures 2.06 ms,
excluding the existing successful projection-reuse path. Chunky glyph drawing
measures 1.06 ms, while chunky line drawing measures 0.22 ms. The broader
fill interval is 10.87 ms and includes nested scan, preparation and collapsed
shape work. These results favor scan conversion and shape preparation over
adding a projection cache or a complex wide-division replacement.

The diagnostic resets counters immediately before the fixed workload and
calibrates the EClock afterward (15.625 us interval delta, 31.938 us read
pair). It links only private instrumented modules; production source and
executables retain their preceding identities. Evidence remains in
`build/amiga-hardware-performance/gcc-current-raster-profile/`, checked by
`verify_current_raster_profile.py`.

## Audio checkpoint timer notifications, 2026-10-16

Cooperative raster checkpoints now test a dedicated timer.device request
instead of reading the CIA-backed EClock every time. `UNIT_WAITECLOCK` arms
the next absolute music deadline; `CheckIO` observes completion, and `WaitIO`
reaps the reply before reuse. Cancellation uses `AbortIO` followed by `WaitIO`.
The alarm has its own port, so it never consumes Paula replies or the main
frame-pacing request. The idle wait includes the alarm signal. Music work
stays in task context at 50 Hz, retaining every pending tick and its existing
eight-tick catch-up batch. There is no new custom interrupt handler, audio
format change, Chip DMA pool change or per-frame allocation.

On the same nominal 68040/25 MHz, JIT-disabled setup, a pending completion
check costs **2.41 us**, versus **16.03 us** for an EClock read. Paired ordinary
Paula flights improve from **35.20 to 36.37/s** in the short case and from
**25.45 to 25.94/s** in the busy case. The candidate transfers **150 fresh
worlds in 4.124693 s** and **749 in 28.872394 s**. Complete final images and
152/752 scene frames and 912/6,683 model calls match. Sampled CPU memory
remains Fast, guards and renderer bitplane accesses stay zero, and Windows
audio output is verified muted with Paula emulation enabled. The separate
deterministic core mean remains effectively unchanged, **36.039/36.040 ms**,
with matching complete RAM/page hashes: this is a runtime polling saving.
The busy-flight 30 FPS target remains open.

Host comparisons of the actual old/new service bodies pass **800,000 cases**,
covering PAL/NTSC EClock frequencies, output enabled/disabled, profiling,
low-word wrap and long pauses with retained clock debt. A deliberately lost
unarmed debt fails the comparison. Native checks pass 128 timer completions,
64 cancellation/rearm sequences, 17 pending closes, 16 repeated closes,
64 stale signals and 128 consumed-signal completions. Focused vbcc compiles
pass the two affected platform modules for RTG-020, RTG-040, AGA-040 and
AGA-060; actual performance qualification here is RTG-040 only.

These current results include upstream lockstep/intro-fade work through
`4d3ff43`. Both variants were rebuilt against the updated frontend layout,
and the host, timer, core and flight checks were repeated. The initial
pre-integration busy-flight result was 25.97/s; its evidence is retained
separately in `gcc-audio-alarm/`.

The normal production Game and benchmark match the integrated trial
byte-for-byte. Current evidence, sources, configuration/executable identities
and audio policy remain in
`build/amiga-hardware-performance/gcc-audio-alarm-rebased/`, checked by
`verify_audio_alarm.py --rebased --production`. These checks qualify the
existing native runtime without extending original-execution parity coverage.
The local OS 3.5 NDK
timer.device and exec.library autodocs define the request lifecycle used here.

## Visible line pixel walk, 2026-10-16

The GCC RTG-040 renderer uses a tighter pixel walk when both adjusted line
endpoints lie inside the viewport. It advances a pointer by fixed major and
minor strides, preserving the original quotient/remainder phase and final
pixel. Solid lines store the ink directly; masked lines retain the colour
map. Clipped, fogged, suppressed and owner-aliased cases keep the general
path. This adds no buffer, division or frame copy.

The paired native drawn-step mean falls from **36.569 to 36.039 ms**.
Ordinary Paula flights transfer **147 fresh worlds in 4.175929 s (35.20/s)**
and **747 in 29.355536 s (25.45/s)**. Complete deterministic RAM/page hashes,
actual final images and scene/model counts match, with zero guards and
sampled code, state, stack, assets, heap and indexed pages in Fast RAM.
Windows output is verified muted while Paula remains enabled. The game
executable grows by 528 bytes. The busy-flight 30 FPS target remains open.

Checks pass 8,192 host and 128 distributed native independent line cases,
including complete owner state, external pages, sentinels, masks, styles,
suppression and aliases. Both host replay modes retain all 524 complete
RAM/page samples over 4,000 ticks. Another 3,501 pinned general-raster cases
retain their output hash. A wrong stride fails the reference comparison;
all four vbcc canvas object bodies remain unchanged. At publication, Game and
benchmark match the qualified trial byte-for-byte. Sources, identities and
reports remain in `build/amiga-hardware-performance/gcc-visible-line/`,
checked by `verify_visible_line.py --production` at that recorded checkout.

## Current cost profiles, 2026-10-16

Separate instrumented runs of the preceding 36.569 ms build retain the
deterministic RAM/page hashes, guards, configuration and muted host output
with Paula enabled. Instrumentation changes execution cost; these intervals
are diagnostic, not actual-flight FPS. Parent and child intervals overlap
and must not be added. Only each interval's own measured clock-read overhead
is subtracted.

The frame profile places about 30.34 ms in scene drawing and 3.72 ms in HUD
drawing. Within scene work, the map update costs about 6.48 ms, while the
background pass costs 1.76 ms. The command profile measures tested-face
commands at about 7.60 ms and segment-pair commands at 3.38 ms per world.
The geometry profile puts bound-point transforms at about 0.51 ms and face
tests at 0.41 ms; its strip paths are unused in this flight. These findings
keep scene and raster work ahead of further matrix or strip changes.

A separate host count finds only 3.94% display-page overdraw within eligible
opaque batches, and none on material pages. It does not justify adding a
deferred opaque compositor. Evidence remains in `gcc-current-frame-profile/`,
`gcc-current-command-profile/`, `gcc-current-geometry-profile/` and
`gcc-opaque-overdraw-profile/`, checked by `verify_current_profiles.py`.

## Excluded indexed span trials, 2026-10-16

Two private span alternatives retain the complete deterministic RAM/page
hashes and native correctness checks, but are excluded under the current
substantial-gain priority. Production span code remains unchanged.

| Alternative | Paired baseline / candidate drawn step | Busy flight |
| --- | --- | --- |
| Computed entry into unrolled longword fill/map, word prefixes/tails | 36.569 / 36.231 ms | 749 fresh worlds / 29.510786 s = 25.38/s |
| 68040 `MOVE16` opaque fill, existing map/short fill | 36.569 / 36.924 ms | 749 fresh worlds / 30.028961 s = 24.94/s |

The first saves 0.338 ms but adds separate computed-entry kernels and
prefix/tail handling. The second regresses despite using an aligned,
cache-primed source line from a 512-byte Fast RAM colour table. Its prefix
and tail stay outside the full 16-byte destination lines. Cache behaviour
and line addressing were checked against the
[68040 manual, section 4.3.3](https://www.nxp.com/docs/en/reference-manual/MC68040UM.pdf)
and the
[instruction reference, page 4-126](https://www.nxp.com/docs/en/reference-manual/M68000PRM.pdf).
Neither candidate adds a framebuffer or full-frame copy.

Each passes 313,416 host and 5,832 native small span cases, plus 120 large
cases through 128,001 bytes including 64 KiB boundaries and sentinels.
The burst trial also passes 4,352 host/native cases covering all sixteen
colours and destination alignments. Complete canvas comparisons pass 4,096
host and 32 native cases plus live scratch/output aliasing, including private
intersections, all original RAM, pixels/materials, coverage and poll counts.
Both host replay modes retain all 524 complete RAM/page samples. Deliberately
missing a span endpoint fails the comparison; the computed-entry trial also
detects a missing final solid byte and retains all eight vbcc canvas/terrain
object bodies. Both actual flights retain final images and scene/model counts,
zero guards and sampled Fast RAM placement. Host output is verified muted
with Paula enabled. Reports, sources, executable/config identities and verified
compressed artifacts remain in `gcc-span-jump/` and `gcc-move16-fill/` under
`build/amiga-hardware-performance/`; `verify_span_fill_trials.py` checks them
and the production game/benchmark identities at that recorded checkout.

## Excluded crossing inlining trial, 2026-10-16

A further three guarded declaration lines force GCC to inline the public
intersection helper into the clipping stages. Removing those declarations
recovers the current source exactly; all executable C operations and the
external function symbol remain. The native mean changes from 36.570 to
36.385 ms, while the game grows by 12,700 bytes. The busy flight transfers
749 fresh worlds in 29.628726 s (25.28/s). This small gain is excluded under
the substantial-gain priority; production clipping remains unchanged.

The candidate passes 32,768 host and 2,048 native independent clipping-stage
cases, both 524-sample complete-RAM/page host replays and the wrong-count
negative control. All four vbcc object bodies remain unchanged. Complete
deterministic RAM/page hashes and actual-flight images/scene/model counts
match, with zero guards, sampled Fast RAM placement and host audio verified
muted while Paula stays enabled. Sources, identities and reports remain in
`build/amiga-hardware-performance/gcc-inline-crossing/`, checked by
`verify_inline_crossing.py`. These exclusions leave the 30 FPS target open.

## Inlined clipping stages, 2026-10-16

The GCC RTG-040 build inlines the four fixed clipping stages into their
callers. Six guarded declaration lines remove intermediate C calls and
six-byte point argument copies; all executable C operations, public signatures,
streaming writes, rounding, counters, closure order and retained model results
remain unchanged. Other targets retain their existing declarations and code.

The paired drawn-step mean falls from **37.036 to 36.569 ms**, with matching
complete deterministic RAM/page hashes and zero guards. Ordinary Paula flights
transfer **147 fresh worlds in 4.198564 s (35.01/s)** and **747 in 29.751997 s
(25.11/s)**. Rates use those actual transferred-image counts. Both final images
and the 152/752 scene frames and 912/6,683 model calls match. Sampled code,
state, stack, assets, heap and indexed pages remain in Fast RAM. Host audio
is verified muted with Paula enabled. The 30 FPS target remains open.

Inlining only the two middle stages measures 36.908 ms and 24.97/s in the
busy flight. Full-chain inlining is selected despite its larger generated
routine, based on the native CPU and busy-flight results. Both variants pass
32,768 host and 2,048 native independent stage cases, including signed-word
limits, four entry stages, closing tags, byte-counter wrap, odd output and
live output/carry aliases. Both host replay modes retain all 524 complete
RAM/page samples per variant. A wrong passed-count increment fails the oracle.
All four vbcc clipping object bodies remain unchanged. Production Game and
benchmark match the full-chain trial byte-for-byte. Evidence is under
`build/amiga-hardware-performance/gcc-inline-clip-chain/`.

An exact reciprocal replacement for clipping's packed `DIVS.W` passes 786,432
host and native division comparisons, the independent stage cases and both
replays, but regresses from 37.036 to 37.133 ms and reaches 24.80/s in the
busy flight. It is excluded; the measured faster word-divide path remains.
Overflow rejection has a failing negative control, and the caller's
divide-by-zero fault is unchanged. Evidence remains under
`gcc-clip-reciprocal/`. These checks qualify changes against the existing
native baseline without expanding the original-game parity claim.

## Suppressed canonical compositing, 2026-10-16

The canonical polygon pass has retained model results and scratch consumers,
so it remains active after indexed drawing. Its GCC RTG-040 compositing tail
now collapses four suppressed plane operations into their exact final colour
bit consumption. Bits 0 through 2 always consume a bit; bit 3 consumes one
only when enabled. Mask-between-planes mode consumes none. No bitmap work or
cooperative polling occurs in the skipped raster calls.

The shortcut requires a complete ordinary CPU/source plane-table range.
Component, invalid and partially valid tables retain their existing scalar
accesses and owner checks. Polygon preparation, clipping, retained results,
all original RAM and the complete indexed owner state remain unchanged.
There is no new allocation, division, buffer or copy.

The paired native drawn-step mean falls from **37.477 to 37.036 ms**. Complete
deterministic RAM/page hashes match, with zero guards. Ordinary Paula flights
transfer **149 fresh worlds in 4.270329 s (34.89/s)** and **749 in 30.124762 s
(24.86/s)**, retaining final images and scene/model counts. Sampled code,
state, stack, assets, heap and indexed pages remain in Fast RAM. Host output
is verified muted with Paula enabled. This is a modest improvement; the
30 FPS target remains open.

Checks pass 4,096 host and 64 native sequential complete-RAM/indexed-owner
comparisons, including collapsed shapes, colour/complement modes, aliased
tables, CPU holes and partially valid bank-end tables. The host run covers
every plane mask. Six
host subprocesses retain actual component-table owner rejections; a wrong
bit-consumption count fails the reference comparison. Both host replay modes
retain all 524 complete RAM/page samples over 4,000 ticks. All four vbcc
polygon object bodies remain unchanged. Production Game and benchmark match
the qualified trial byte-for-byte.

Evidence is under `build/amiga-hardware-performance/gcc-semantic-composite/`.
A first attempt never created its initial test log and repeatedly executed
WinUAE boot/filesystem code. Its register/window diagnostics and a verified
compressed XOR disk delta are preserved separately and excluded from timings.
Only the owned test HDF was refreshed; the original system disk hash is
unchanged. The identical derived startup/config then completed all checks.

## Fractional edge stepping trials, 2026-10-16

Two exact alternatives to the monotone edge stepper were measured and excluded.
The first carries the fraction in a low longword and advances the crossing
with `ADD`/`ADDX`, using the existing reciprocal table. Its denominator limit
of 4,096 and 200-row limit bound cumulative rounding below the next crossing.
It measures **37.413 ms** against **37.477 ms**, and **24.63/s** in the busy
flight. The 0.064 ms saving is too small to justify the added implementation.

A wider version recovers exact ceiling phases through denominator 65,535
using reciprocal multiplication and correction, without divide instructions.
Its drawn-step mean is **37.478 ms**, with **24.59/s** in the busy flight,
giving no useful gain. Both retain the complete deterministic RAM/page hashes,
both actual final images, scene/model counts, zero guards and sampled Fast RAM.
Host output remains muted with ordinary Paula enabled.

Each passes 4,096 host and 128 native sequential reference polygons, including
the live scratch/output alias, plus both 524-sample host replay modes and the
missing-endpoint negative control. State comparisons exclude only the existing
fill-local row-intersection temporary; the alias fixture compares it too.
The wider phase calculation also passes 262,133 endpoint cases across every
denominator from 2 through 65,535 against an unbounded host arithmetic oracle.
The 200-row rounding bounds, sources, binaries, identities and final reviews
remain under `build/amiga-hardware-performance/gcc-fraction-scan/` and
`gcc-wide-fraction-scan/`. The published renderer remains unchanged.

## Outlined arithmetic trial, 2026-10-16

Keeping the complete raster multiply/divide helper out of line reduces the
canvas fill routine from 7,246 to 6,074 ELF text bytes and the line routine
from 2,956 to 1,942 bytes. The arithmetic and operation order are unchanged.
Nevertheless, the paired drawn-step mean improves only from **37.477 to
37.369 ms**, and the busy flight reaches **24.68/s**. This small gain is
excluded under the user's priority for substantial improvements.

The trial retains both deterministic hashes and actual final images, with
zero guards, the same scene/model counts and sampled Fast RAM. Checks include
the host wide-integer oracle, 2,234 native original/outlined quotient/remainder
comparisons, 4,096 host reference polygons with the scratch/output alias,
both replay modes and the missing-endpoint negative control. Host audio stays
muted with Paula enabled. Evidence is under
`build/amiga-hardware-performance/gcc-outlined-muldiv/`.

Outlining only the wide-product loop instead grows the fill routine to 8,168
bytes and was not timed. An earlier build using GCC's `cold` attribute adds
a section outside the current Fast allocation rules; the memory audit rejects
it before execution. Both diagnostics are retained under `gcc-cold-muldiv/`.

## Inlined renderer storage views, 2026-10-16

The GCC RTG-040 model and polygon-clip modules resolve complete source-bank
and ordinary CPU byte ranges in their callers. Empty, invalid and indexed
screen ranges retain the existing checked owner. This removes repeated
external storage calls while retaining live frame, matrix, tuple and clipping
bytes, their read/write order and overlapping data. The helper adds no
allocation, division or copy. Other targets retain their existing range calls.

The paired native drawn-step mean falls from **38.422 to 37.477 ms**. Both
complete deterministic hashes match, with zero heap and bitplane guards.
Ordinary Paula flights transfer **149 fresh worlds in 4.276127 s (34.84/s)**
and **749 in 30.458734 s (24.59/s)**, retaining the final images and scene/model
counts. Sampled code, state, stack, assets, heap and indexed pages remain in
Fast RAM. Windows host output is verified muted while Paula remains enabled.
The preceding busy-flight rate was 24.03/s; the 30 FPS target remains open.

Host and native checks exercise 14,176 CPU/plane-boundary and rebinding cases,
including source-bank ends and zero-length ranges, and twelve actual indexed
owner rejections through the new view helper. Both host replay modes retain
all 524 complete RAM/page samples over 4,000 ticks. All eight vbcc model/clip
object bodies remain unchanged across the four hardware targets. Production
Game and benchmark match the selected trial byte-for-byte; the benchmark also
matches the measured range-only executable. Evidence and final verification
are under `build/amiga-hardware-performance/gcc-render-storage-views/`.

An additional live-matrix rewrite passes 4,096 host and 64 native full-storage
reference cases with matrix/input/output and offset aliases, but measures
37.493 ms against the simpler range change's 37.477 ms. It is excluded. Its
interrupted actual flights do not qualify a rate; evidence remains under
`gcc-live-transform-views/`. A fresh profile of the preceding build retains
both deterministic hashes and measures 47.330 ms with instrumentation against
38.422 ms without it. Its nested stage timings and clock calibration remain
under `gcc-current-core-profile/`; parent and child timings cannot be added.

## Direct monotone edge scan, 2026-10-16

The GCC RTG-040 canvas walks two monotone polygon boundaries directly with
the existing exact quotient/remainder edge steps. Each chain must cover the
visible rows exactly once before this path is accepted. It avoids building
and rereading three temporary intersection words per row. Existing fill/map
kernels retain integer and fractional sampling, clipping, material operations
and cooperative audio-poll locations. Other polygons, atmosphere rendering,
suppressed raster work and output overlapping canvas scratch retain their
existing path. No allocation, division, extra buffer or frame copy is added.

The paired native drawn-step mean falls from **39.235 to 38.421 ms**, with
identical complete original RAM and indexed-page hashes and zero guards.
Ordinary Paula flights transfer **149 fresh worlds in 4.349369 s (34.26/s)**
and **749 in 31.166428 s (24.03/s)**. Both final images and the 152/752 scene
frames and 912/6,683 model calls match. Sampled CPU code, state, stack,
assets, heap and indexed pages remain in Fast RAM. The preceding busy-flight
rate was 23.59/s; the 30 FPS target remains open.

Reference checks pass 4,096 host and 128 native sequential cases, including
multiple crossings, long monotone chains, fractional coordinates, material
modes, suppressed raster work and output aliases. All original RAM, canvas
pixels/materials, coverage, poll counts and canvas state match except for
`NativeCanvasScratch.intersections`, a temporary used only inside the fill
converter. The live scratch/output alias fixture compares the entire canvas,
including those intersections. A missing span endpoint fails the comparison.
Both host replay modes retain all 524 complete RAM/page samples over 4,000
ticks. All four vbcc canvas object bodies remain unchanged. Production Game
and benchmark match the qualified trial byte-for-byte. This qualifies the
optimization against the existing native baseline, without expanding the
original-game parity claim. Sources, identities, logs and final verification
are retained under `build/amiga-hardware-performance/gcc-monotone-edge-scan/`.

Two alternatives were rejected. An event-array edge walker measures 39.526 ms
against 39.236 ms; its actual flights were stopped after that regression and
do not qualify a flight rate. Packing temporary spans before drawing measures
38.752 ms against the direct scan's 38.422 ms in the same run, and 23.87/s in
the busy flight. Both retain the deterministic hashes. Their evidence remains
under `gcc-active-edge-scan/` and `gcc-packed-edge-scan/`. Windows output was
muted during the latter test following the user's request, with its owned
WinUAE audio session verified muted; Paula emulation remained enabled.
Future emulator tests must also mute host output while retaining Paula work.

A phase profile of the preceding scalar-access build retains both workload
hashes and raises the drawn-step mean from 39.236 to 42.397 ms. Subtracting
the calibrated 15.624 microseconds per clock read gives approximate leaf
costs of 2.30 ms/world for paired-row preparation, 4.66 ms for paired spans,
1.34 ms for general rows and 2.02 ms for canvas lines. These are instrumented
estimates, not flight measurements; sources, logs and calibration-based
review remain under `gcc-fill-phase-profile/`.

## Inlined source-bank access, 2026-10-16

The GCC RTG-040 scalar accessor keeps the source-bank pointer and complete
unsigned range check inline. A separate helper retains the existing low-bank
CPU window, indexed-screen owner and invalid-range checks. This removes the
general helper call from ordinary source accesses without expanding all its
buffer checks into callers. The vbcc boundary modules and their ABI remain
unchanged. No storage, allocation, division or new frame copy is added.

The paired native drawn-step mean falls from **39.675 to 39.236 ms**. Both
complete deterministic hashes match and both guards remain zero. Ordinary
Paula flights transfer **150 fresh worlds in 4.434666 s (33.82/s)** and
**750 in 31.791950 s (23.59/s)**, retaining both final images and scene/model
counts. Sampled CPU code, state, stack, assets, heap and indexed pages remain
in Fast RAM. The executable is 81,760 bytes smaller than the preceding tuple
build. This is a small further improvement; the 30 FPS target remains open.

The same change limited to render/cockpit modules measures 39.553 ms and
23.41/s in the busy flight; the full-core version is selected. Host and
native checks pass all 4,096 scalar cases, 14,112 CPU/plane-boundary and
rebinding cases, and twelve actual indexed-owner rejections. The host check
uses portable big-endian loads with the exact new source/fallback control
flow; a corrupted source-bank longword read makes its fixture fail. Both
host replay modes retain all 524 complete RAM/page samples. All eight vbcc
draw-stream/storage object bodies remain unchanged across the four hardware
targets. Production Game and benchmark match the qualified full-core trial
byte-for-byte. Sources, identities, logs and final verification are retained
under `build/amiga-hardware-performance/gcc-source-scalar/`.

## Complete vertex tuple accesses, 2026-10-16

The GCC RTG-040 draw stream checks a complete six-byte source-bank tuple
once, then reads or writes its packed XY longword and Z word. Cold scalar
helpers handle other banks and incomplete ranges. Inlining this small path
also lets callers retain tuple values across their arithmetic. Reads complete
before overlapping output stores, as before. No allocation, division, buffer,
changed image detail or changed simulation cadence is introduced.

The paired native drawn-step mean falls from **40.587 to 39.676 ms**, with
identical complete RAM and indexed-page hashes. Ordinary Paula flights
transfer **149 fresh worlds in 4.463699 s (33.38/s)** and **749 in
32.086793 s (23.34/s)**. Both final images match, with the same scene/model
counts, zero guards and Fast-only sampled CPU memory. The preceding busy
flight was 22.85/s; the 30 FPS target remains open.

Reference checks pass 1,024 host and 64 native complete-storage cases,
including odd/end-of-bank accesses, both banks, overlapping copies, signed
workspace limits, live face-input/output aliases and cursor advancement.
A deliberately corrupted tuple store fails the comparison. Both host replay
modes retain all 524 complete RAM/page samples over 4,000 ticks. All four
vbcc draw-stream object bodies remain unchanged. The production Game and
benchmark are byte-identical to the measured tuple-only trial. Evidence is
under `build/amiga-hardware-performance/gcc-tuple-views/`; paired native
flight logs are under `gcc-face-tuple-views/run/`.

Additional private trials preserved deterministic state but gave smaller
returns: streaming two full-height edges saved 0.267 ms per drawn step,
normalizing paired-edge row walks saved 0.195 ms, and compiling the storage
boundary with GCC saved 0.194 ms. A separate face-input view saved 0.731 ms;
adding it to the selected tuple path saved only another 0.143 ms. These
extra implementations are excluded. Their sources and measurements remain
in the corresponding `gcc-two-edge-stream/`, `gcc-normalized-edge-rows/`,
`gcc-storage-core/`, `gcc-face-views/` and `gcc-face-tuple-views/` directories.

## Suppressed edge setup and ordinary row loops, 2026-10-16

The GCC RTG-040 canonical polygon path skips local blitter-edge preparation
when the indexed owner already suppresses its bitmap work. Valid filled
polygons retain the original final edge-counter value of zero; short counts,
collapsed shapes, ordinary bitmap rendering and absent owners retain their
existing operations. Bounds, clipping and compositing state remain intact.

The indexed canvas also separates ordinary paired-intersection spans from
the atmosphere/per-pixel row loop. It uses the existing exact fill/map kernels
and preserves clipping, fractional sampling, complement/cross operations and
cooperative audio-poll locations. Fog, multi-crossing and suppressed-raster
paths retain their existing walk. No extra buffer, allocation, division,
reduced detail or changed simulation cadence is introduced.

The paired native drawn-step mean falls from **42.219 to 41.278 ms** with
edge setup removed, then to **40.587 ms** with the simpler row loops. Complete
RAM and indexed-page hashes match throughout. Final ordinary-Paula flights
transfer **149 fresh worlds in 4.528133 s (32.91/s)** and **749 in
32.778775 s (22.85/s)**. Rates use those actual transferred-world counts.
Both final images match, with the same 152/752 scene frames and 912/6,683
model calls, zero guards and Fast-only sampled CPU memory. The preceding
busy-flight result was 22.04/s; the 30 FPS target remains open.

Reference checks pass 512 host/32 native complete edge-state cases and
1,024 host/64 native complete-canvas cases. Negative controls catch a wrong
edge-counter value and a missing span endpoint. Both existing host replay
modes retain all 524 full RAM/page samples over 4,000 ticks. All eight vbcc
canvas/polygon object bodies remain unchanged across the four hardware
targets. The production Game and benchmark are byte-identical to the measured
trial. Evidence and separate failed-emulator diagnostics are under
`build/amiga-hardware-performance/gcc-paired-spans/` and
`gcc-semantic-edges/`.

A fresh instrumented profile of the preceding build retains both workload
hashes. Successive clock reads cost about 15.6 microseconds and each pair
about 31.9 microseconds; instrumentation raises the overall mean to 51.09 ms.
After the clock-read correction, leaf polygon scan conversion accounts for
roughly 10.7 ms per world. Nested parent timings overlap and cannot be added.
Sources and calibration are retained in `current-render-profile/`.

## Batched small HUD glyphs, 2026-10-16

The GCC RTG-040 `plot_glyph3` path resolves the indexed colour component once
per glyph and updates its three covered pixels directly across the font rows.
It preserves the original material high bits, displayed bytes, pixel-write
counts and each changed row's publication revision, including counter wrap.
Bound text coverage retains the existing footprint path. Component overlaps,
partial component windows, unsupported shifts and unavailable complete source
views retain the original row operations. No allocation, division, reduced
HUD detail or changed update cadence is introduced.

The final production binary reduces the paired native 1,200-step mean drawn
cost from **44.182 to 42.218 ms**, with identical complete RAM/page hashes.
Ordinary Paula flights transfer **150 fresh worlds in 4.603429 s (32.58/s)**
and **750 in 34.022310 s (22.04/s)**, with the same final images, model counts
and zero heap/bitplane-access violations. The preceding long result was
21.12/s. All sampled CPU state, code, stack, assets and indexed pages remain
in Fast RAM. The 30 FPS target remains open.

Checks pass 1,024 host and 128 native reference cases, including shifted cell
tails, modes, component ends, row counts, displayed fog bytes, revision wrap,
unchanged images, semantic-only operation and bound coverage. Both existing
4,000-tick host replay modes retain all 524 complete RAM/page samples, and
the deterministic 1,200-step host workload retains its native hashes. Windows
Clang explicitly enables the GCC branch in these checks; a negative control
that collapses per-row revision increments must fail. All eight vbcc chunky/
text object bodies remain unchanged across RTG-020/040 and AGA-040/060.

The final Game/benchmark match the measured production run byte-for-byte.
Sources, identities, preliminary results, final verification and separate
emulator boot-stall diagnostics are under
`build/amiga-hardware-performance/gcc-glyph-rows/`; final native logs are in
its `production/run/` directory. Failed boots never reached the test program
and are excluded from the timing results. The original system disk is unchanged.

## Reusing visible polygon projections, 2026-10-16

The GCC RTG-040 path reuses the indexed renderer's shifted vertices and
screen coordinates when every vertex lies inside the four original clip
planes at positive depth. It reproduces the four stages' final first/last
tuples, flags, passed counts, scratch vertex, clipped output list and retained
high word before the original polygon preparation/compositing path. This
avoids repeating the four clip stages and two word divisions per vertex.
Projected boundary coordinates retain the canonical viewport clamps. Clipped
polygons, signed-word negation extremes, lists above 256 vertices and retained
words overlapping input/output/state/projection scratch keep the staged path.
The change is conditional on GCC RTG-040; vbcc and AGA retain their code path.

The paired native 1,200-step mean drawn cost falls from **45.958 to
44.183 ms**, with identical complete RAM and indexed-page hashes. Ordinary
Paula flights transfer **150 fresh worlds in 4.622309 s (32.45/s)** and
**750 in 35.514259 s (21.12/s)**, retaining both final image hashes and zero
heap/bitplane-access violations. The busy flight improves from 20.34/s;
the short flight's preceding result was 32.60/s. Production Game and benchmark
executables are byte-identical to the qualified trial.

The hardware-configured host check matches complete 1,200-step state/pages
and all sampled RAM/page hashes in both existing 4,000-tick replay modes.
A focused 336-case host and native reference comparison covers viewport
boundaries, clipped and collapsed faces, shifts, signed-word extremes, passed-count wrap,
oversized lists and retained-word aliases. Removing the projected-vertex
alias guard deliberately fails the comparison. Sources, identities, paired
logs and the negative control are retained in
`build/amiga-hardware-performance/gcc-reuse-projection/`.

## GCC polygon row kernels, 2026-10-16

GCC's polygon spans now use eight aligned longword stores per 32-byte fill
block and eight packed colour-map operations per block. Prefix/tail bytes,
component masks, complement and crossing behaviour retain their existing
semantics. Asm loop counters cannot overlap their unchanged mask/ink inputs.
Large terrain background clears retain the existing bulk `memset` path;
applying the inline fill there reduces the benefit. There are no new frame
allocations, quality reductions or changes to simulation cadence.

The complete deterministic 1,200-step workload falls from **46.802 to
45.959 ms per drawn step**, with identical complete RAM and indexed-page
hashes. Ordinary Paula flights transfer **150 fresh worlds in 4.600824 s
(32.60/s)** and **750 in 36.866491 s (20.34/s)**. Both final images match the
previous build, with zero heap and renderer-bitplane-access violations.
This is a small improvement; the 30 FPS long-flight target remains open.

GCC links its entry first, followed by a stable object order, and records
that order in the build report. The final packaged Game and benchmark are
byte-identical to the flight-qualified trial. An intermediate package with
both the polygon and terrain inline fills reached 20.21/s; its separate
logs remain retained. Final vbcc canvas and terrain object bodies match
their previous versions on RTG-020, RTG-040, AGA-040 and AGA-060. AGA has no
new runtime qualification. Independent span checks pass 5,832 native cases
and all 313,416 portable-host cases, including alignment, boundary and colour
operations. Fast-only segment and arithmetic audits pass for the package.

Artifacts, executable/config identities, intermediate results and the final
verifier are in `build/amiga-hardware-performance/gcc-span-blocks/`.

## Rejected compiler and addressing trials, 2026-10-16

The current packed-access core was also measured with whole-core LTO,
standard O2 and Os. These preserve both complete deterministic hashes but
regress against O3:

| Configuration | Mean drawn step |
| --- | ---: |
| Qualified O3 baseline | 46.801 ms |
| Current O3 with whole-core LTO | 52.425 ms |
| Whole-core O2 | 51.091 ms |
| Whole-core Os | 84.797 ms |

This LTO trial uses current native packed accesses and `-mno-strict-align`,
without the older private headers or extra IPA pointer-analysis option.
Actual-flight qualification was stopped after its decisive paired CPU
regression. A separate O3 source-pointer bias toward hot variables, without
reserving a register or changing the existing vbcc binding, measures
46.793 ms and is excluded as negligible. These experiments remain under
`gcc-current-lto/`, `gcc-current-levels/` and `gcc-biased-source/`.

Counters on the host with the hardware arithmetic configuration retain both
native workload hashes and find 124,417 multiply/divide calls: 111,765 small
products, 5,247 additional products fitting 32 bits, and 7,405 wide fallbacks.
The latter execute 88,835 bit steps across 752 worlds. These are call counts,
not native timing percentages; the rare path is deferred while larger render
costs remain. The diagnostic is under `hardware-muldiv-counts/`.

A narrower LTO trial combines only the 33 render modules. Against the
current polygon-kernel package in the same emulator session, the mean drawn
step regresses from **45.958 to 53.966 ms**. Both complete RAM/page hashes
match and both access/allocation guards remain zero. No actual-flight run
is needed to reject this CPU regression; the default package is unchanged.
Sources, compiler/link identities and paired logs are in `gcc-render-lto/`.

The hardware-configured host workload also counts 46,793 cooperative polls
across 752 worlds (about 62 per world), retaining both native workload hashes.
This measures call frequency only; it does not measure native audio-poll
time. The diagnostic is in `hardware-cooperative-counts/`. No audio timing
or interrupt changes were made on the strength of those counts.

## Fast RAM ownership, 2026-10-16

The controlled nominal 68040/25 MHz profile was already placing the sampled
code, globals, stack, game state, indexed pages, canvas, ADF image, decoded
splash and heap in Fast RAM (`TypeOfMem=0x505`). Paula's DMA pool was in Chip
RAM (`0x703`). Unrestricted allocation was therefore not the cause of the
remaining long-flight frame time on this profile.

Placement is now mandatory. A derived vbcc linker configuration marks all
executable code/data/BSS segments, including generated constructor/destructor
tables, as Fast-only. The build audits every output segment and records its
extent. Application startup heap wrappers allocate Fast memory explicitly,
check allocation/product overflow and preserve the old allocation when
`realloc` fails. Game and display-benchmark entries switch from a supplied
Chip RAM stack to a 256 KiB Fast stack, restoring the original task bounds on
return. CRT/OS internal allocations remain owned by their libraries; Paula
and AGA DMA retain their explicitly allocated Chip pools.

Native checks pass Fast allocation, zero fill, grow/shrink/failure preservation,
gameplay heap rejection, argument/result forwarding and nested Chip-to-Fast
stack restoration, followed by 1,664 copy and 1,456 fill oracles. Three focused
host tests cover executable flags, malformed headers and preservation of the
installed compiler configuration. Paired 1,200-step native runs retain the
complete RAM/page hashes and **46.802 ms** mean drawing cost. Actual ordinary
Paula flights retain their final images and reach **32.22** and **19.99** fresh
world images/s in the short and long scenarios respectively. Fast placement
hardening does not establish the 30 FPS long-flight target.

Artifacts are in `build/amiga-hardware-performance/fast-ram/`; the preliminary
layer run's frozen cockpit/HUD failure also reproduces in the previously
published GCC build; it is retained separately from the complete flight
results. Direct rendering into RTG display buffers is a separate display
ownership change: CPU simulation/assets stay in Fast RAM, but those output
pages would be driver-owned RTG memory.

## Direct RTG page experiment, 2026-10-16

Two measured prototypes draw into two driver-owned LUT8 RTG screen buffers
and present through `ChangeScreenBuffer`, with **zero per-frame presentation
copies**. There are two initial uploads and one final diagnostic bitmap read.
CPU game state, material indices, assets and code remain in Fast RAM. Both
buffers are confirmed on the graphics board at `0x40000000` and `0x4000fa10`,
with 320-byte row strides.

The existing CyberGraphX lock contract forbids library calls while locked.
Picasso96's lock contract permits the Exec/audio services needed during game
rendering. The trial locks both pages for game transactions, refreshes their
pointers after every lock, unlocks before presentation/waiting and observes
the display/safe replies for page flips. Its second variant locks only around
actual input/frontend work, rather than every outer-loop iteration. Its long
run reduces page locks from 3,552 to 2,404.

The same nominal cached 68040/25 MHz, JIT-disabled profile and ordinary Paula
audio give:

| Path | Short fresh worlds/s | Long fresh worlds/s |
| --- | ---: | ---: |
| Fast RAM pages plus existing RTG copy | 32.22 | 19.99 |
| Direct RTG pages, outer-loop locks | 31.83 | 19.88 |
| Direct RTG pages, transaction locks | 32.01 | 19.89 |

All final indexed image hashes match. Both new cores retain the complete
1,200-step RAM/page hashes, and all runs report zero heap/bitplane guard
violations. The last variant transfers 749 fresh long-flight worlds in
37.659241 seconds; the preceding paths transfer 750. Rates use the measured
fresh-world count, rather than presentation deadlines or total scene calls.

The prototypes demonstrate direct RTG rendering, but do not improve the
current copy path on this profile. Keep the faster qualified build as the
default. Removing its roughly 1.3 ms upload does not resolve the remaining
scene/HUD cost or establish 30 FPS. This result does not predict the relative
cost of Fast RAM and graphics memory on a physical RTG card.

The ignored `build/amiga-hardware-performance/rtg-direct/` and
`rtg-direct-sparse-locks/` directories retain sources, build/run scripts, SDK
identities, executable/config hashes and complete logs. The combined
`rtg-direct/review.json` verifies both trials. The
[Picasso96 SDK autodoc](https://github.com/mheyer32/p96drivers/blob/c6c401d19e3a17c9fe3316034a7a5ebd23d4e75b/Picasso96Develop/Include/autodocs/Picasso96API.doc)
defines the locking contract used by this experiment.

## GCC RTG-040 core, 2026-10-15

The optional `--gcc-root` build uses m68k-amiga-elf GCC 15.2.0 for 172 game
modules. AmigaOS calls, generated data, storage binding, clock callbacks and
the CRT memory implementation retain their vbcc boundary. The build compares
twelve layout sizes/offsets between the compilers, uses the existing stack
calling convention and converts ELF objects to Amiga Hunk before the existing
arithmetic audit and final vbcc link. There is no FPU or software 64-bit math
dependency. The cache and report include both compiler identities and the
module partition.

GCC uses the same exact reciprocal tables and packed DIVS/DIVU word semantics.
Its native scalar views and indexed four-byte accesses use 020+ word/long
instructions. `-mno-strict-align` permits the target's unaligned accesses;
structure packing and public layouts are unchanged. Fully opaque cached
cockpit words update sixteen indexed pixels in four longword groups, retaining
material high bits, displayed bytes, write counts and revision publication.

On the cached/no-JIT nominal WinUAE 68040/25 MHz profile, the complete
1,200-step/1,000-PAL-tick benchmark reduces the CPU step from **70.138 to
46.802 ms**, with identical complete RAM and indexed pages. With ordinary
Paula output the packaged build transfers 150 fresh world images in 4.655248
seconds (**32.22/s**). The extended run transfers 750 fresh worlds in
37.504012 seconds (**19.99/s**); its 752 scene frames contain 6,683 model
calls. This longer result prevents treating the short result as acceptance of
the 30 FPS goal. Paula controls and audio clock/requests average 0.195 and
0.281 ms per PAL tick respectively in that run.

An earlier GCC scalar-assembly candidate reaches 31.24/s and 19.33/s in the
same short/long flights. Packed C views remove redundant word updates and
reduce the long deterministic step from 48.485 to 46.802 ms. All 172 final
GCC object bodies (code, data and relocations, excluding their Hunk unit
filenames) match the qualified packed-C trial. The production executable has
also been tested directly; its different link order receives its own timings.

The native checks pass 262,140 division cases, 4,096 storage cases, 2,048
clipping cases, 36,864 span cases, 128 panels, 512 opaque bitmaps, 648 lines,
131,072 inclusive fills and 8,704 point cases. The packaged MemoryCheck is
byte-identical to the previously qualified 3,120-case binary. Both current host
replays retain all 524 full RAM/page hashes over 4,000 ticks. The native base
replay matches ten full RAM/page samples across the same 4,000 ticks. The long
native fog replay is deferred under the user's base-game priority. Both
actual game runs report zero heap/bitplane-access violations; the short final
bitmap also matches the preceding packaged build. All four vbcc hardware
builds and their arithmetic audits pass; AGA receives build/audit checks only.

Artifacts and package identities are under
`build/amiga-hardware-performance/gcc-final/`, `gcc-long-profile/` and
`gcc-scenery-profile/`. The compiler tools are from
[Bartman's toolchain](https://github.com/BartmanAbyss/vscode-amiga-debug), pinned
locally to commit `055097bba74dd1b2f764dcb90781d2017bd1d499`; the installed
tool manifest retains Git blob and SHA-256 verification. A private LTO build
regresses to 24.95/s versus the preceding non-LTO 26.98/s and is excluded.
An earlier six-byte tuple-view trial saves only 0.231 ms and is also excluded.

## Source clipping helpers, 2026-10-15

Fixed clipping stages now expand their plane test, checked-view point loads
and stores, and pass operation locally. With the bounded vbcc inliner these
were otherwise generic calls, including temporary memory for six-byte struct
returns. The four stages keep their existing argument convention and original
streaming writes, closure order, signed-word negation, counters, scratch and
retained-result aliases. Intersection division and rounding are unchanged.

The final paired cached/no-JIT nominal WinUAE 68040/25 MHz run reduces the
complete CPU step from **45.801 to 44.048 ms**. The packaged RTG game with
ordinary Paula audio transfers **150 fresh worlds in 7.058856 seconds:
21.25 world images/s**, up from 20.48/s. The 30 FPS acceptance target is still
open. Both deterministic full-RAM/page hashes and the actual final bitmap
match the preceding build. It retains 500 PAL ticks, 152 flight steps/worlds,
912 model calls and zero heap or bitplane-access violations.

The independent clipping oracle passes 32,768 host and 2,048 native cases,
including 512 signed-word boundary cases, four entries, counter wrap, odd
output and live output/carry aliases. Both host replays retain all 524 full
RAM/page samples over 4,000 ticks. All four builds and arithmetic audits pass;
AGA receives build/audit checks only. The captured game is byte-identical to
the packaged RTG-040 executable. Final identities, logs, build reports and
comparison are in `build/amiga-hardware-performance/clip-final/`.

A private explicit-register stage variant fails the native oracle and is
excluded. A complete game `-fastcall` trial passes its clipping/memory guards
and final hashes but regresses to 20.65 images/s versus the clipping-only
21.24/s trial. Eight-byte point containers pass the checks but save only
0.227 ms (21.35/s); their representation change is not included. These sources,
results and rejection/defer notes remain in `register-clip/`, `fastcall-trial/`
and `point-values/` under the same evidence directory.

## Native CPU copies and fills, 2026-10-15

The native C memory routines now use Exec `CopyMem` and 32-byte register
fills. Canvas solid spans share the fill kernel. The forced runtime include
loads `string.h` and removes only its `memcpy`/`memset` macros, which otherwise
expand calls into the SDK's inline loops. The linked standard symbols also
serve compiler-generated copies and clears. Byte prefixes, full longwords,
tails, return pointers and conversion of fill values to unsigned bytes retain
their C API semantics. The block kernel saves D2-D7/A1. It writes existing
CPU allocations; RTG bitmap transfers retain their separate locked copy.

An independent Fast RAM microbenchmark repeats 200 operations per method in
each of two rounds, with both buffers confirmed as `MEMF_FAST`. On the same
cached, no-JIT nominal WinUAE 68040/25 MHz profile:

| 64,000-byte CPU operation | Mean cost |
| --- | ---: |
| SDK inline copy | 3.405 ms |
| Exec `CopyMem` | 0.666 ms |
| Register copy | 0.713 ms |
| Previous canvas longword fill | 1.421 ms |
| Register fill | 0.572 ms |
| SDK inline `memset` | 3.408 ms |

These measure ordinary CPU buffers. The game retains the existing register
copy for its locked RTG bitmap.

The packaged build reduces the paired complete step from **48.425 to
45.800 ms**. Deterministic full RAM and both indexed pages match the reference.
Actual RTG flight with ordinary Paula audio transfers 150 fresh worlds in
7.323259 seconds, or **20.48 world images/s**, versus 19.39/s previously.
It retains 600 services, 500 PAL ticks, 152 flight steps, 152 world draws,
zero heap/bitplane-access violations and the final bitmap
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
Wall-clock audio phase changes the live game RAM hash. The 30 FPS target
remains unmet.

The native memory check calls the linked functions through volatile function
pointers and uses volatile byte oracles. Each compiler target passes 1,664
copies and 1,456 fills, covering source/destination alignments, zero counts,
32-byte boundaries, 64 KB boundaries, 128,001-byte tails, value truncation,
returned pointers and guards. Both RTG 020 and 040 checks run on the 040 test
machine; this qualifies their compiled memory routines, not 020 performance.
The current native span check passes 5,832 cases and its full host counterpart
passes 313,416. All 524 RAM/page samples over 4,000 ticks still match in each
fog mode. All four hardware builds and arithmetic audits pass. AGA receives
build/audit checks only. The packaged binaries match the tested binaries.
`--arithmetic-check` now also builds the target's standalone `MemoryCheck`;
its identity is recorded in `build-report.json`.

The initial symbol-only override left the SDK macros active, so its copy-only
trial did not route game calls through the replacement. The final objects
explicitly reference `_memcpy` and `_memset`, and the linked module supplies
both symbols. Final identities, complete logs, native byte checks, host replay
checks and the verified comparison remain in
`build/amiga-hardware-performance/memory-final/`; the independent microbenchmark
is in `memory-micro/`.

Projection-reuse and incremental-horizon trials remain excluded. A counter
profile shows zero strict-interior faces among 1,672 canvas submissions in the
bounded run, explaining why the projection shortcut yields no gain. A batch
clipper preserves the checked RAM/image bytes but regresses from 48.422 to
49.582 ms at `-O2`; both attempted `-O3` forms fail inside vbcc's optimiser.
The incremental horizon passes 233,472 native boundary/sample comparisons but
saves only about 0.14 ms per complete step. Sources, successful checks and
failing cases remain in `projection-reuse/`, `projection2-reuse/`,
`projection-counts/`, `batch-clip/`, `batch3-clip/` and `horizon-cursor/`.

## Indexed mask rows and direct RTG copies, 2026-10-15

Mark clearing and polygon lane masks now resolve an indexed destination once
for the complete rectangle. Their sources are complete, checked CPU views.
Overlapping component layouts and page spills retain the original scalar
owner. Word order, signed row strides, live CPU sources, component-write
counts and per-word revision increments are preserved. The batch accumulates
the exact number of changed words before publishing it; it adds no scratch,
allocation or division.

Linear RTG displays use `LockBitMapTagList` to obtain their current LUT8
address, dimensions and stride. The address is used only inside that lock.
Matching 320-byte strides use one contiguous 64,000-byte copy; padded bitmaps
copy each visible row. The 020+ copy uses 32-byte register blocks with saved
nonvolatile registers, exact alignment handling and tails. It makes no OS
calls while locked. Banked bitmaps retain `WritePixelArray`. Palette handling,
the ready-world loop, audio service and simulation cadence are unchanged.
No DMA object moves or grows.

Paired cached/no-JIT nominal WinUAE 68040/25 MHz measurements:

| Change | Measurement |
| --- | ---: |
| Previous complete step | 49.249 ms |
| Mask-row candidate, including overlap guard | 48.428 ms |
| Final packaged complete step | 48.430 ms |
| Driver transfers, 120 full frames | 4.162 ms/frame |
| Locked standard `memcpy`, 120 full frames | 3.967 ms/frame |
| Locked register copy, 120 full frames | 1.269 ms/frame |
| Final packaged register copy, 120 full frames | 1.270 ms/frame |

Actual RTG flight with ordinary Paula audio reaches 19.39 fresh world
images/s, versus 18.06/s in the preceding build. Mask rows alone reach
18.34/s; the transfer change supplies the larger gain. Each game run retains
500 PAL ticks, 152 flight steps and 150 world-image transfers during active
flight. The final bitmap remains
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
Wall-clock audio phase changes the live RAM hash. Sustained 50/60 FPS remains
unmet.

The CPU copy oracle passes 1,344 native comparisons against independent
`memcpy`, with guards, all source/destination alignments, zero lengths,
32-byte boundaries and 64,000-byte frame-sized tails. A separate display test
reads all 192,000 pens across three complete patterns through
`graphics.library/ReadPixel`, including odd CPU source addresses and every
8-bit pen value. Both the old and new video backends pass that readback.
These checks exercise the actual RTG bitmap, separately from the game's
indexed-page hash.

The expanded mask oracle passes 12,800 host cases, including partially
overlapping components with independent CPU masks and patterns. The first
unguarded private prototype fails the new partial-overlap fixture at mode 4,
case 2, operation 2; the production guard retains scalar ownership there.
All 524 full-RAM/page samples over 4,000 ticks still match in each fog mode.
Focused CMake checks and all four hardware builds/arithmetic audits pass.
The production 040 also passes 400 complete-storage/owner cases, the copy
guards and the full displayed-pixel readback. It transfers 150 fresh worlds
in 7.735845 seconds of active flight, with zero heap/bitplane-access
violations and unchanged protected source-HDF hash. Its raster/video object
code matches the measured candidates; the mask helper's new public prototype
changes its position in vbcc output, so this production layout has its own
native core/game qualification.

An all-inside polygon pre-scan was rejected: it preserved the replay samples
but increased the complete step from 49.250 to 49.487 ms. Its extra scan cost
more than the staged work it removed. Evidence and rejected cases remain in
`build/amiga-hardware-performance/inside-clip/`, `mask-rows/`, `mask2-rows/`,
`rtg-copy/`, `rtg-bulk-copy/` and `mask-final/`. Runtime qualification remains
RTG/040; AGA receives shared-source build checks only.

### Further profiling and private trials

Additional paired runs use the same packaged reference, nominal cached
68040/25 MHz profile, no JIT and ordinary game audio. These candidates are
retained as experiments; none changes the packaged game.

| Private candidate | Reference step | Candidate step | Actual fresh worlds/s |
| --- | ---: | ---: | ---: |
| Conditional placement-event snapshots | 48.420 ms | 48.309 ms | 19.40 |
| Broad grid source/frame views | 48.421 ms | 50.025 ms | 18.78 |
| Inlined grid source/frame views | 48.421 ms | 48.507 ms | 19.35 |
| Register grid transform | 48.426 ms | 48.538 ms | 19.34 |
| Grouped vertex reads/writes in four renderer units | 48.419 ms | 47.566 ms | 19.72 |
| Register indexed-line loop | 48.425 ms | 47.934 ms | 19.57 |
| Consecutive inside vertices through the clipping stages | 48.421 ms | 48.056 ms | 19.53 |

The completed candidates retain all 524 RAM/page checkpoints in each fog
mode, the deterministic native core hashes, 500 PAL ticks, 152 flight steps
and the final game bitmap. The register transform additionally passes
20,000 independent native arithmetic/untouched-field comparisons; the line
loop passes 128 guarded native comparisons including word-error overflow
and an initial SIGNFLAG different from the error's sign. Those focused
checks do not constitute release qualification of either private kernel.
The individual improvements remain below one millisecond, so they have
not been promoted under the priority to find larger gains.

A renderer-only inline-size-32 trial also fails to reach its first native
checkpoint. Its reference completes; its candidate has no qualified timing.
Increasing only renderer inline depth from three to six produces identical
CODE in the eight selected units. Explicit memory-effect declarations on
the existing assembly arithmetic helpers likewise produce identical CODE
in all 183 objects after forcing the private headers into each wrapper;
no runtime speedup is attributed to those declarations.

A separate host counter profile reproduces the core hashes and counts
9,228.8 scalar game-memory accesses per complete world step. Grid projection
accounts for 1,245, draw streams 1,106 and line rendering 687.3. These are
access counts, not native timings. The visible canvas and retained original
clipping still run separately in `clip_and_draw_polygon_retained`; avoiding
repeated work there needs further qualification of its original scratch,
return values and pixel coverage.

Identities, paired logs, successful checks and rejected cases remain under
`build/amiga-hardware-performance/` in `event-views`, `grid-views`,
`grid2-views`, `grid-kernel`, `vertex-views`, `line-kernel`, `clip-chain`,
`render-inline`, `math-effects2` and `memory-access-profile`.

## CPU bitmap views and grouped indexed lines, 2026-10-15

Mask lines, inclusive fill and clear now resolve an ordinary CPU bitmap once
per operation. Mark clearing and lane composition similarly resolve their
CPU sources. Complete ranges must fit one storage bank and avoid the indexed
component envelope; other walks retain their original scalar address owner.
Signed strides, overlapping rows, live aliases, one-dot rules and word error
wrap retain their previous order. Views are local to each invocation and
respect storage rebinding. No division, allocation or DMA storage is added.

Indexed horizontal lines with a constant negative error write four pixels
together. Other lines use a conservative interval to omit the preliminary
validation walk when every possible dot fits the page. Possible spills still
run the exact validation walk before touching pixels. Material high bits,
displayed fog bytes, enabled components, component-write counts and image
publication retain the existing contracts.

Paired cached/no-JIT nominal WinUAE 68040/25 MHz measurements:

| Renderer | Mean complete step |
| --- | ---: |
| Previous packaged build | 51.447 ms |
| CPU bitmap views | 50.424 ms |
| Bitmap views plus indexed lines | 49.247 ms |
| Final packaged build | 49.252 ms |

The final build saves 2.195 ms (4.3%). Actual RTG flight with normal
Paula audio transfers 150 fresh worlds in 8.304283 seconds, or 18.06 world
images/s, versus 17.35/s before. All runs retain 500 PAL ticks and 152 flight
steps; the deterministic core draws all 152 worlds. Complete core RAM and
both indexed pages match. The final bitmap remains
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
Sustained 50/60 FPS remains unmet.

The new scalar address/word oracle compares complete storage, indexed pixels,
materials, write counts and publication state in 10,240 host cases. It covers
unattached, attached, suppressed and overlapping-component owners; CPU and
source banks; indexed gaps and boundaries; odd addresses; all three plane
operations; signed/overlapping strides; live pattern aliases; zero-encoded
width/height and repeated storage binds. The existing indexed oracle also
passes 648 accepted line cases and its rejected spill cases, alongside the
span, panel, cached bitmap and 131,072 inclusive-fill comparisons. All 524
full-RAM/page samples over 4,000 ticks still match in each fog mode.
The actual emulated 040 passes 320 complete-storage/owner cases and the same
648 accepted indexed-line cases. Focused CMake checks and all four hardware
builds/arithmetic audits pass. Production raster/line code and data match the
measured candidates byte for byte.

Per-command diagnostics identify tested faces, indexed face lists and face
lattices as the main model command costs; these include nested clipping and
raster work. CPU mask lines themselves now account for about 0.36 ms per
world. Instrumented times include timer overhead and are not complete-step
benchmarks. Evidence remains under `build/amiga-hardware-performance/`
in `raw-raster/`, `command-profile/`, `line-raster/` and `raster-final/`.
This batch qualifies RTG/040 runtime work; AGA receives shared-source build
checks only.

## Edge-first rows and bulk indexed spans, 2026-10-15

The compact renderer now walks each edge once into a two-intersection row
table, using three words per row in the existing intersection scratch. A
third crossing, a taller canvas or suppressed drawing retains the general
scanner. Initial edge DDAs remain untouched until that choice is complete.
Directed endpoints, quotient/remainder stepping, fractional terrain sampling
and collapsed-face rules are retained. This preserves the previous native
renderer; it is not a new original-blitter parity claim.

Aligned indexed colour maps and opaque fills use 32-byte blocks on native
020+ builds, with exact prefix/tail bytes. Assembly explicitly preserves its
nonvolatile temporary registers. Horizon materials use the same bounded fill
and omit empty spans. Other compilers retain the portable path. No division,
heap allocation, DMA object or additional scratch storage is introduced.

Cached/no-JIT nominal WinUAE 68040/25 MHz complete-step measurements:

| Renderer | Mean complete step |
| --- | ---: |
| Previous packaged build | 55.049 ms |
| Edge-first row table | 53.958 ms |
| Row table plus bulk pixel spans | 52.843 ms |
| Final build, including horizon fills | 51.449 ms |

The final build saves 3.600 ms (6.5%). Actual RTG flight with ordinary Paula
audio transfers 150 fresh worlds in 8.640861 seconds: 17.35 world images/s,
versus 16.32/s before. All accepted runs retain 500 PAL ticks and 152 flight steps;
the deterministic core draws all 152 worlds. Complete deterministic RAM and
both indexed-page hashes match. The final bitmap remains
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
The live RAM hash varies with wall-clock audio phase. Sustained 50/60 FPS
remains unmet.

The raster check pins 3,501 image/material/coverage records from the preceding
general scanner, including concave/intersecting polygons, clipping, masks and
suppressed drawing, in both host-wide and Amiga-32 modes. Span tests pass
313,416 host cases and 5,832 native 040 cases, with byte guards, all alignments,
zero lengths, 32-byte boundaries, viewport-sized tails and opaque colours.
All 524 full-RAM/page samples over 4,000 ticks still match in each fog mode.
Focused CMake checks and all four hardware builds/arithmetic audits pass.
Production canvas/terrain code/data bytes match their measured candidates.

A separate instrumented profile leaves about 14.1 ms in HUD work, 12.6 ms in
follow-up placements/models and 10.4 ms in map submission. Nested phase timers
overlap and include instrumentation overhead; they guide the next RTG CPU
work rather than replacing complete-step measurements. A two-slot row table
was slightly slower and was rejected. A global `inline-size=32` trial reached
an Amiga CPU exception before its first benchmark report; production retains
the existing compiler settings. The initial bulk prototype's native boundary
failure is retained alongside its corrected ABI tests.

Complete identities, rejected cases and accepted logs remain under
`build/amiga-hardware-performance/paired-rows/`, `bulk2-rows/`,
`bulk-background/`, `inline32/`, `row-inline-run/` and `bulk-final/`.
The protected Workbench source HDF hash is unchanged. This batch qualifies
RTG/040 runtime performance and adds no AGA runtime claim.

## Specialized original clipping stages, 2026-10-15

C2469E, C247C0, C248B2 and C24996 now compile as four fixed clipping planes,
matching the separate stages in the observed source. A checked, local view
shares the live CLIP_FLAGS, CLIP_STATES and CLIP_SCRATCH bytes throughout one
invocation. The public stage entry resolves a fresh view, including after a
storage bind. Closing edges retain their original order and model-carry
writes at C24956/C24970 and C249D6. Crossing arithmetic, DIVS.W overflow and
rounding are unchanged. The change adds no heap allocation or DMA storage.

Paired cached/no-JIT nominal 68040/25 MHz core runs reduce the complete step
from 57.849 to 55.055 ms (4.8%); the final packaged build repeats at 55.049 ms.
Both runs retain all 500 PAL ticks, 152 flight steps and 152 complete worlds,
with identical complete RAM and both indexed-page hashes. Actual RTG flight
with Paula audio transfers 150 fresh worlds in 9.186895 seconds (16.32/s),
versus 15.60/s before. The final bitmap retains SHA-256
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
Wall-clock audio phase changes the live RAM hash. Sustained 50/60 FPS remains
unmet; the scene/HUD CPU cost remains the RTG priority.

The independent generic scalar stage oracle passes 32,768 host cases and
2,048 cases on the actual emulated 040 build. It covers all four stage entries
and retained closing-stage tags, counter/count wrap, odd output addresses,
output overlapping stage state, carry overlapping counters, repeated storage
binds and a final complete-storage comparison. Its randomized vertices have
positive depth and bounded coordinates; crossing math itself is unchanged.
All 524 complete RAM/page samples over 4,000 ticks still match in each fog
mode. The focused CMake stage test and all four hardware builds/arithmetic
audits pass. Production clipping code/data bytes match the measured private
candidate exactly. Source/config/executable identities and full oracle,
core and RTG logs remain in `build/amiga-hardware-performance/clip-stages/`
and `build/amiga-hardware-performance/clip-stages-final/`. This batch adds no
AGA runtime claim.

## Indexed HUD primitives, 2026-10-15

The original C2ECA8 point/pair/square paths now resolve their four plane
addresses together and apply the enabled colour bits once per covered indexed pixel. SET/CLEAR,
XOR, one/two-row masks and the original returned plane address are retained.
Unusual plane layouts and row spills return to the existing scalar owner
before any pixel is changed. Attachment checks component ranges once; owners
with overlapping components also retain the scalar address resolver. A
sixteen-entry bit-position table visits only covered pixels. No DMA allocation
or per-frame heap allocation is added.

Panel images fold C16AD4's original $0FCE expression directly into their final
material/display bytes. Cached artwork similarly omits intermediate plane
updates. Lines and fused primitives now increment their publication token
once when final displayed pixels change. Game logic never reads its numeric
delta; the display clients compare tokens for equality. Diagnostic component
write counts remain exact. Tests retain their original component-order pixel
oracles and check publication against the final image, including wraparound.

Paired cached/no-JIT nominal 68040/25 MHz runs reduce the uninstrumented
complete step from 61.828 to 57.844 ms (6.4%), with identical full RAM and both
indexed-page hashes. The actual RTG/audio loop transfers 150 fresh worlds
in 9.609773 seconds of active flight, or 15.60 world images/s, versus 14.68/s
before. Both runs finish 500 PAL ticks / 152 flight steps with result 0 and
zero heap/plane violations. Final bitmap SHA-256 remains
`cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`;
wall-clock audio phase changes the live RAM hash. This remains below 50/60 FPS.

The point oracle checks 139,264 host cases and a directed 8,704-case native
040 set: all word masks, enabled components, colours, XOR, material/display
differences, odd addresses, page/row ends, token wrap, aliases and semantic-only
calls. Existing span/panel/line/fill oracles pass. All 524 full-RAM and indexed
page samples over 4,000 ticks match in each fog mode. Binaries, source/config
hashes and complete paired logs remain in
`build/amiga-hardware-performance/indexed-ops/`.

A paired RTG repeat retains 57.842 ms / 15.60 world images/s, including the
packaged production executable. A private clipping tuple-view experiment
retains every checked RAM/image byte but saves only 0.833 ms per complete
step. It is rejected under the current substantial-gain priority; production
clipping is unchanged. Complete paired logs and identities remain in
`build/amiga-hardware-performance/indexed-rtg-final/`. Runtime work now
prioritizes RTG; this batch adds no AGA runtime claim.

The final packaged RTG build, including the overlap guard, retains 57.847 ms
per complete step and transfers 150 fresh worlds in 9.610603 seconds
(15.60/s). Its native point oracle passes 8,704 cases plus the overlapping
owner-table guards; the full replay still matches all 524 samples per fog
mode. Both focused CMake renderer tests and all four hardware builds/arithmetic
audits pass. Final identities and complete
core/flight/oracle logs remain in
`build/amiga-hardware-performance/indexed-guard/`.

## Present each ready world during catch-up, 2026-10-15

The Amiga loop previously retained all simulation debt but permitted a world
only on the last update of an eight-step catch-up slice. The suppressed
updates still computed geometry/visibility and drew the HUD. This paid most
of a complete step's cost seven times without presenting those worlds.

The shared Amiga entry point now enables world drawing whenever an image is
due and returns to presentation as soon as that world completes. Remaining
fixed steps stay pending; time increments, physics rate targets, game logic,
detail and audio ownership are unchanged. A slice without a new world still
has its eight-service bound. The existing timer-device/Intuition wait remains
in place. `--profile` now reports active-flight world draws, transferred world
images and their rate separately from menu/presentation deadlines.

Paired 500-PAL-tick runs on the same cached/no-JIT nominal 68040/25 MHz
profiles, with ordinary Paula audio enabled:

| Backend | Before | After | Flight steps before/after |
| --- | ---: | ---: | ---: |
| RTG/040 | 2.52 world images/s | 14.68 world images/s | 152 / 152 |
| AGA/040, current four-plane backend | 2.32 world images/s | 12.01 world images/s | 127 / 127 |

RTG transfers 150 fresh active-flight worlds in 10.217561 seconds, compared
with twenty in 7.933627 seconds. AGA transfers 125 in 10.403310 seconds,
compared with sixteen in 6.869353 seconds. Rendering the additional worlds
costs more total time; the gain is much more frequent complete images, not
faster physics computation or discarded time debt. Sustained 50/60 FPS is
still unmet, and the deterministic instrumented complete-step cost remains
about 63 ms. The source game/render routines are unchanged in this batch.

All four actual runs finish with result 0 and zero allocation/plane violations.
Both RTG final bitmaps retain SHA-256 `cec7f21ada500274bdfa88ce7e37d6162dcd4058fd9e748a7686b204e60f5e7d`.
The new AGA final bitmap also has that hash; its previous suppressed-world
image differed. Wall-clock audio phase changes the live RAM hashes. Separate
deterministic runs with every world drawn and with seven worlds suppressed
per eight updates retain the same complete RAM hash
`88c1c175d329a8b4ac3199659aa8245f8d04df04be56c5ec0691f800ec559719`.
All four hardware builds and arithmetic audits pass, as do the focused
fixed-step/debt and 32-bit clock checks. The rebuilt RTG/040 and AGA/040 main
objects' code/data bytes match their runtime-tested candidates exactly. Unique
paired programs, startup/config/source hashes and complete logs remain in
`build/amiga-hardware-performance/step-publish-*`.

A separate renderer/storage compilation group was rejected: it reduced an
uninstrumented complete step only from 61.828 to 61.779 ms, with identical
RAM/pages at both draw intervals. Production retains separate compilation.
Saved whole-program objects fail to relink even in a two-function repro;
a direct full-source attempt was stopped for excessive compiler memory use.
The failure/rejection evidence is retained, without distributing that build.

## AGA four-plane conversion, 2026-10-15

Both AGA builds now use the pinned, unmodified Kalms four-plane converter
when every byte of a base image is below 16. Images needing the original
32 colours retain the existing CPU-specific converter. The complete range
is checked, including its last byte. Each back buffer remembers its written
depth so higher planes are cleared before a lower-depth image replaces it.
The screen remains eight planes and the display pool remains 128,000 Chip
bytes; this changes conversion work, not image colours or game detail.

On the same cached/no-JIT nominal 68040/25 MHz profile, full-frame conversion
falls from 29.68 ms to 16.18 ms. Classification costs 2.00 ms; the measured
combined path costs 18.19 ms, about 39% less than the previous converter.
Paired production-backend runs use the same current game/core objects:

| Layer | Before | After |
| --- | ---: | ---: |
| Empty paced loop, no pixel transfers | 50.81 Hz | 50.81 Hz |
| Fresh blank, raw | 24.99 FPS | 49.63 FPS |
| Fresh blank, paced | 24.97 FPS | 49.98 FPS |
| Cached cockpit, paced | 25 FPS | 49.49 FPS |
| Frozen pose with HUD, raw | 17.26 FPS | 21.62 FPS |
| Forced cockpit/HUD redraw, raw | 12.37 FPS | 14.34 FPS |
| Full game step at the reached pose, raw | 8.94 FPS | 9.93 FPS |

Each layer runs 60 iterations; both runs end with result 0 and zero heap/
plane violations. VBlank independently measures approximately 50 Hz. These
blank/cached/HUD rates are not normal flight FPS. The actual PAL AGA loop
still transfers only sixteen fresh worlds in 6.869435 seconds of active
flight (2.32 world images/s), versus sixteen in 7.067690 seconds (2.26/s)
with the previous backend. Both actual runs complete with result 0, no
heap violations and the same final bitmap. The accepted deterministic core remains
63.43 ms; scene/HUD computation still prevents sustained 50/60 FPS.

The native 040 check passes twelve complete converter/oracle comparisons
with output guards, then 360 flips through 16-, 32- and 256-colour images,
including a single high-colour final pixel. Palette-only calls do not
convert or flip images. All three screen-close Chip measurements are
1,965,544 bytes after initial OS resource caching. The 060 functional check
also passes all twelve comparisons and 360 flips, with 1,965,392 Chip bytes
after each close. It uses the previously qualified A1200/JIT profile and
060 support libraries in the derived disk; it establishes functionality,
not hardware speed. The nominal A4000/060 attempt did not boot and remains
unqualified. All four hardware builds and arithmetic audits pass. Unique
configs, startup files, source/executable
hashes and complete kernel/layer/game logs are retained under
`build/amiga-hardware-performance/depth16-*` and `c2p-depth-*`.

The emulator's nominal CPU setting is not physical accelerator calibration.
A separate checked Fast-RAM instruction probe measures about 13.9 million
dependent register ADDQ operations/s, including loop and interrupt overhead,
with this profile. Instruction mix/cache effects prevent uniform rescaling
of game timings. The probe and its source/config identity are retained as
`calibration-v2*`; its earlier incomplete metadata probe remains rejected.

## Transparent native word access, 2026-10-15

The normal hardware builds now use byte-aligned C word/long views with vbcc's
`-no-alias-opt` option. `#pragma pack(1)` makes the views valid at odd
020+ addresses; the build option disables type-based alias assumptions for
the underlying byte banks. Compile-time assertions check their alignment.
Other compilation paths retain the previous access implementation.

The former inline assembly fixed every access to A0/D0 and was opaque to
vbcc's memory analysis. A directed compiler probe reduces three adjacent
word loads/adds from twelve instructions to three. The actual HUD-mark
translation unit also shrinks, without changing its calculations. This is
an access-code improvement, not a gameplay/detail/timing change.

Model entry points additionally resolve the original frame's used
-$96..-1 area once and retain live field reads/writes through that view.
Vertex input/output and the view matrix similarly use complete checked
views. This isolated part saved only 0.35 ms (67.89 to 67.54 ms); the broader
accessor change then reduces the core result to 63.43 ms. The immediate
before/after pair repeats the 67.54 ms baseline under the same nominal
68040/25 MHz, cached/no-JIT configuration. Complete RAM and indexed-page
hashes remain identical, with zero allocation/plane violations.

The actual audio/display loop transfers twenty fresh worlds in 7.933735
seconds of active flight, or 2.52 world images/s, versus 2.37 before the
accessor change. Its final bitmap is unchanged. Wall-clock music/render
phase changes the live RAM hash; deterministic core and replay comparisons
establish RAM parity. The image rate remains far below 50/60 FPS.

All four hardware builds and arithmetic audits pass. Native 040 checks cover
4,096 mixed-width/odd-address/bank-end/rebinding cases and 14,112 indexed
owner boundary cases; all twelve real owner aborts are caught. Portable
storage checks, including mixed byte/word/long aliases, and the 4,000-tick
RAM/page replay comparison pass. Compiler probes, per-phase/core/live logs,
source/config/executable hashes and the comparison summary are retained in
the ignored hardware-performance directory.

Additional coarse native profiles measure mask line/fill/clear/lane/bar work
and both text paths. Neither mask fill/clear nor text alone accounts for a
large enough part of the complete frame to justify making it the main
optimization target; those paths are unchanged in this batch.

## CPU workspace scalar access, 2026-10-15

The scalar storage adapter now resolves ordinary low-buffer CPU workspace
directly, as it already did for source-bank values. At each storage bind it
retains the low-buffer pointer and the active indexed owner's first/end
component offsets. A scalar is direct only if its complete byte range fits
the bank and lies outside that component envelope. Intersections, including
reads/writes that cross either boundary, retain the existing checked owner.
Gaps between indexed components are conservatively checked too. Unbinding
clears the cached pointer and offsets, and owner changes refresh them.

This adds 12 bytes of CPU-only binding metadata on Amiga. It adds no heap or
DMA allocation, changes no game storage layout, and preserves explicit-owner
retained views. Source-bank scalar behavior is unchanged. Portable scalar
access uses the same window decision so the host checks exercise it too.

In the same nominal 68040/25 MHz, cached/no-JIT profile, the deterministic
complete core step falls from 71.18 to 67.89 ms. The complete RAM and indexed
page hashes remain unchanged, with zero allocation/plane violations. Scene
work averages 43.50 ms and HUD work 19.07 ms; both remain well above the
overall 16.67/20 ms image budget when combined.

The actual audio/display loop completes 500 PAL ticks, 600 service calls and
152 flight steps, transferring 20 fresh worlds in 8.485877 seconds of active
flight, or 2.35 full world images/s. Its final bitmap matches the preceding
run. Its wall-clock music phase and final RAM hash differ; fixed-step RAM
parity is established by the deterministic and replay comparisons instead.
This is a bounded improvement, not proof of sustained 50/60 FPS.

The existing 4,096 mixed-width/odd-address/bank-end/rebinding checks pass on
host and native 040. A new indexed-owner check covers 14,112 CPU/component
boundary and owner-rebinding cases, including holes, invalid scalar ranges
and unbinding. Twelve isolated host processes confirm that actual byte/word/
long reads and writes, including boundary crossings, still abort at the real
bitplane owner. The native 040 test also catches all twelve expected owner
aborts through a private test-only longjmp harness. The game retains its
original error handling. The native logs include all twelve owner errors.

The 4,000-tick comparison retains all 524 complete RAM and indexed-page samples
in each fog mode. All four Amiga builds and object arithmetic audits pass.
The ignored hardware-performance directory retains the native checks, core
and actual-loop logs, private test harness, and source/executable/config hashes.

## Packed masked-colour spans, 2026-10-15

A deeper profile separates edge setup from scanline processing. In the
600-service / 500-PAL-tick / 152-flight-step case, 608 non-rejected fills
spend about 0.57 ms per flight step preparing edges and 11.94 ms processing
rows. There are 7,752 solid spans covering 2,185,152 pixels, and 8,968 masked
spans covering 2,716,392 pixels. Division setup is a small part of this fill
cost. The masked-colour byte loop is recurring work worth optimizing.

The ordinary 16-entry colour map is exactly (pixel & keep) ^ flip. The special
POLY_MASK_BLIT map instead preserves bits 0/1/3 and copies bit 3 into bit 2.
render/canvas_span.h applies either operation to four indexed pixels with
repeated 32-bit masks. Leading alignment bytes and clipped tails retain byte
writes. Upper pixel bits are discarded exactly as by the old nibble lookup.
Repeated masks make the result independent of host byte order. Polygon
coverage, clipping, collapsed faces, return values, fog drawing and original
state/cadence remain unchanged; no cache or DMA allocation is added.

In the same instrumented profile, row processing falls from 11.94 to 7.55 ms
per flight step (about 37%). Span counts and covered-pixel counts are unchanged.
Without the extra scene instrumentation, the deterministic complete step falls
from 75.64 to 71.18 ms. Complete RAM and both indexed-page hashes remain the
same, with zero heap/plane guard violations. This is still above the 16.67/20
ms budget before presentation and hardware audio.

The host span check compares 245,820 cases against the original per-pixel
expression: all 4,096 colour/plane/complement combinations, the special map,
every byte value, four alignments, short spans, word boundaries and 256-byte
spans with guards. The native 040 build passes a directed 3,900-case subset.
Both arithmetic modes retain all 1,453 saved raster outputs, and the
4,000-tick comparison retains all 524 full-RAM and indexed-page samples in each
fog mode. All four Amiga builds and arithmetic audits pass.

The actual audio/display loop completes 500 PAL ticks / 152 flight steps and
transfers 20 fresh worlds in 9.023923 seconds, or 2.21 full world images/s.
Its final bitmap matches the preceding run. Wall-clock music/render phase
changes its final RAM hash; complete RAM parity is established by the fixed
step core and replay checks above, not by comparing unlike wall-clock runs.
The longest frontend step is 123.81 ms. Sustained 50/60 FPS remains unmet.

An investigated CRT replacement was rejected before emulator testing. Although
vc.lib contains byte-loop memcpy/memset functions, the installed vbcc string.h
expands game calls to inline longword routines. The game objects have no
external memcpy/memset references. No SDK or memory-library replacement is
included. The ignored build directory retains that rejected source/object
audit alongside the accepted span profiles and source/executable/config hashes.

Another identified cost is low-buffer scalar access: model frames at $4000
and grid scratch at $4400 still use the checked range/bitplane-owner route
on each read/write, whereas source-bank scalars already have an inline path.
The indexed pages occupy $34000..$3BCFF and $40000..$47CFF. A future direct
CPU-buffer path must retain the original owner checks for every access that
overlaps those pages, including boundary-crossing and mixed-width accesses.

## Bulk cockpit copies and static redraw ownership, 2026-10-15

The full cockpit is not repainted every frame. C30764's panel-frame owner
checks REDRAW_FIRST before copying the opaque artwork; C082B8 requests three
passes to cover the original display pages. The observed
initialize_c082b8_context_latches.asm sets these byte latches to three.
Those requests and countdowns remain authoritative. The DisplayLayers
cockpit-art and cockpit-full-redraw cases deliberately request another
redraw on every iteration to measure its cost. Their earlier 47.27/97.88 ms
figures must not be interpreted as the normal per-frame cost of static art.

Opaque indexed art now uses the platform bulk copier: AmigaOS CopyMem on
Amiga and memcpy on the host. A complete unpanned rectangle is one contiguous
copy for each destination owner; cropped/panned rectangles retain row copies.
The displayed-pixel copy is omitted when its bytes already match. The separate
material owner is still updated, including when its bytes differ from the
already-correct displayed image. Original revision/publication and logical
write-count behavior is retained.

The four-plane cockpit caches mask the ILBM's fifth colour bit once during
loading. All five original source planes and original palette data remain
unchanged. This removes the per-pixel mask from each opaque redraw and allows
contiguous copying without changing the original four-plane blit's output.
There is no extra cache, allocation or DMA-pool change. C309B6's small masked
panel and changing instruments retain their existing drawing ownership.

At the same nominal 68040/25 MHz speed, no JIT and no hardware audio, forcing
the frame artwork plus panel image to repaint now takes 7.41 ms of computation
versus 47.27 ms, plus the unchanged 4.18 ms RTG transfer. Ordinary HUD calls
on the reached pose average 29.09 ms; forcing all cockpit readouts again costs
54.73 ms versus 97.88 ms. The cached-cockpit transfer case continues at 60 Hz.
These are isolated layer measurements, not full-game FPS.

Focused tests add 512 opaque bitmap comparisons with the old byte-copy rules,
including both pages and assets, odd source-byte offsets, full/cropped rows,
page-end spill/clipping, different material/display bytes, unchanged redraws,
revision wrap, semantic-only operation and rejected source/stride requests.
An independent four-plane oracle checks each cached pixel against the loaded
source planes. A bounded 64-case version also passes on the actual WinUAE
68040 build, exercising the native long loads and bulk copier. The 4,000-tick
comparison retains all 524 full-RAM and indexed-page samples in each fog mode.

A private counter build of the actual game confirms only three opaque cockpit
redraws in its 500-PAL-tick run with 152 flight steps: all three use contiguous
copies, for 52,800 logical pixels. Full static artwork was already gated;
the optimization reduces its occasional redraw cost rather than removing a
per-frame full-cockpit repaint. The source's small masked panel still draws
through C309B6, and the instruments retain their own redraw/value checks.

The deterministic core profile now measures 75.64 ms per complete step versus
76.47 ms before the copy change. Its complete game-RAM and both indexed-page
hashes remain identical, with zero allocation or plane guard violations.
The normal audio/display loop transfers 20 fresh world images in 9.115611
seconds of active flight, or 2.19 full world images/s. This bounded actual
game run has the same final RAM and bitmap hashes as the preceding 2.16 FPS
deadline-loop run. Its longest frontend step is 128.06 ms versus 170.88 ms.
The remaining scene and changing-HUD costs still prevent the 50/60 FPS goal.
All four Amiga builds and arithmetic audits pass. The ignored build directory
retains the scalar/word/bulk evidence and source/executable/config hashes.

## Empty display, cockpit layers and interrupt waits, 2026-10-15

The DisplayLayers diagnostic builds with --display-benchmark on all four
Amiga targets. It uses the production video backend, EClock, frame pacer and
fixed service clock. It tests 64 timer completions, 65 signal cancellations
(including Ctrl-C), and a zero-delay call before measuring display work.
The cockpit comes from the normal 600-service demo setup: 500 PAL ticks,
152 completed flight steps, no fog. Cockpit-only passes retain that pose;
the final layer advances another 120 complete 60 Hz service steps. These
isolated layers have no hardware audio. They measure their stated work,
not the normal game's fresh-world rate.

The same nominal 68040/25 MHz, cached, no-JIT A4000 profile described below
reports EClock 709379 Hz, CacheControl flags $80001111 and Fast RAM for both
game state and indexed pages. A debugger query outside the timing windows
also reports CACR $80008000. Both CPU caches are enabled. Original Workbench
media and configuration remain untouched.

Over 120 presentations, the empty RTG loop holds its 60 Hz schedule and AGA
holds its 50 Hz schedule. The first image is immediate, so finite-run rates
read about 60.4/50.4 Hz. Actual WaitTOF windows are about 2.02 seconds for
120 RTG waits and 2.39 seconds for 120 PAL AGA waits. Fresh blank images pass
non-NULL pixel data every time; the empty-loop case passes NULL and performs
no transfer. A cached cockpit also forces 120 complete pixel transfers.

The old RTG loop made 949 timer waits for 120 empty presentations, or 714
when transferring fresh blank frames. The revised loop makes 119 in either
case. It waits for the earliest presentation, simulation or music deadline,
and immediately continues overdue work. UNIT_ECLOCK accepts relative counter
ticks directly, removing microsecond conversion/divisions from the wait.
The request lifecycle still uses SendIO, Wait, CheckIO, AbortIO when needed,
and WaitIO before reuse. Its private idle-port signal is cleared before
arming a new request. Ctrl-C returned by Wait is now propagated to the main
loop instead of consumed and discarded. The render-due check also samples
the current clock inside each bounded catch-up slice.

Interrupt ownership remains with AmigaOS: timer.device wakes Exec, Intuition
delivers input, graphics.library replies to AGA buffer swaps at VBlank, and
audio.device owns Paula DMA completion. Game, rendering and device calls run
in task context. The 50 Hz music owner retains its cooperative checkpoints.
The OS 3.5 NDK timer.device, exec.library and graphics.library autodocs specify
the timer and SafeMessage/DispMessage contracts used here; this does not add
a custom interrupt handler or change the Chip RAM pools.

The layered measurements expose a separate AGA stall. Previously conversion
waited for both SafeMessage (old bitmap can be written) and DispMessage
(another swap can be submitted). A private timing build measures roughly
29.2 ms waiting for replies, 29.9 ms converting, 0.52 ms checking/loading the
palette, and 0.14 ms submitting each blank frame. Conversion now starts after
SafeMessage and overlaps the remaining display wait. DispMessage is consumed
before the next swap; shutdown drains both. The same two 64,000-byte buffers
and converters remain in use.

| Layer, no hardware audio | RTG-040 | PAL AGA-040 |
| --- | ---: | ---: |
| Empty task/presentation schedule | 60 Hz | 50 Hz |
| Raw full blank transfer, before separated flip waits | 4.18 ms | 59.69 ms |
| Raw full blank transfer, after separated flip waits | 4.18 ms | 39.97 ms |
| Fresh blank transfers on the normal image schedule | 60 Hz | 25 Hz |
| Cached cockpit, forcing full transfers | 60 Hz | 25 Hz |

AGA's conversion alone is still about 30 ms in this emulation profile,
above the 20 ms budget. Empty-loop pacing is correct, but fresh AGA display
output does not yet reach 50 Hz. A physical-board measurement remains needed.

The cockpit layers also reveal remaining CPU work: in RTG, forcing the frame
art and panel image to repaint costs 47.27 ms plus transfer; ordinary HUD calls
on the reached pose average 29.79 ms, and requesting every cockpit readout
again costs 97.88 ms. A cached cockpit remains cheap to display. The forced
full-step layer averages 106.98 ms of computation plus 4.18 ms transfer after
these preceding HUD-only mutations. It is a different workload from the
unchanged 76.47 ms deterministic core benchmark below. Full cockpit redraw
figures are deliberately forced work, not the normal redraw frequency.

The actual game with normal Paula and the revised deadline loop completes
500 PAL ticks / 600 service calls / 152 flight steps with zero allocation
or plane violations. It transfers 20 fresh worlds in 9.246018 seconds of
active flight, or 2.16 full world images/s. Its final bitmap hash matches the
earlier controlled 2.02 FPS baseline. Wall-clock audio/render phase changes
the final RAM hash; there is no claim of whole-RAM parity between those runs.
This short result does not establish sustained FPS improvement. The 50/60
fresh-world goal remains unmet.

Focused host checks cover every EClock fractional remainder at 50/60 Hz
(1,418,758 next-deadline cases), low-word wrap, two-hour service schedules
and retained catch-up debt. All four target builds and arithmetic audits pass.
The actual RTG-040/AGA-040 timer checks and layered runs complete successfully. The
ignored hardware-performance directory retains the before/after logs,
private instrumentation and executable/configuration/startup hashes.

## Hardware-timed HUD investigation, 2026-10-15

The 50/60 FPS goal requires fully rendered and displayed world images at the
selected hardware speed. Simulation ticks and presentation deadlines do not
prove that rate. The earlier `cpu_speed=real` samples below were approximate;
their `cpu_frequency=25000000` line did not establish a 25 MHz timed CPU core.

The new derived 040 profile selects `cpu_cycle_exact=true`,
`cpu_memory_cycle_exact=true`, `cpu_compatible=true`, `cpu_speed=real`,
`cpu_frequency=25000000`, no JIT, and an indirect UAE boot ROM
(`uaeboard=full+indirect`) so `cpu_data_cache=true` remains enabled. The running
WinUAE 6.0.3 instance reports these settings through IPC, including 25,000,000
Hz and the enabled cache. Without the indirect boot ROM, WinUAE rejected the
cache setting. See its [configuration serialization](https://github.com/tonioni/WinUAE/blob/master/cfgfile.cpp),
[timing core](https://github.com/tonioni/WinUAE/blob/master/newcpu.cpp) and
[cache-setting checks](https://github.com/tonioni/WinUAE/blob/master/main.cpp).
This is a nominal hardware-timed emulation profile, not physical-board proof.
Original profiles and the original Workbench disk remain unchanged.

A bounded 600-service / 500-PAL-tick / 152-flight-step profile initially
measures 183.05 ms per full core step: HUD 123.93 ms, scene 53.52 ms and records
4.49 ms. The masked panel image alone costs 56.58 ms and postflight HUD costs
51.95 ms. These measurements direct optimization toward indexed drawing rather
than reducing physics, detail or update cadence.

`render/chunky.c` now expands each four-bit coverage/ink group through small
integer tables and updates four indexed pixels together. Masked-out displayed
pixels retain their fog shading, independently of their material values.
Component masks, framebuffer-end clipping, write counts, publication validity
and revision wrap retain the scalar adapter's behavior. The tables add 336
bytes of CPU data, no DMA memory and no gameplay allocation.

This span change measures 149.89 ms per complete step in the same profile.
The subsequent four-plane panel and line changes measure 85.61 ms. The masked
panel falls from 56.58 to 9.23 ms; fixed HUD marks fall from about 37.9 to
3.25 ms. The complete HUD now costs 26.67 ms and scene work 53.33 ms. This is
about 11.7 complete core steps per second before display/audio output, so
50/60 full world images per second remains unmet.

The framebuffer and cached artwork were already indexed, but some HUD routines
still traversed every colour component separately. The original C309B6/C30EAA
unshifted `$0FCE` panel image now combines the four components before storing
indexed pixels. Ordinary HUD lines use one original Bresenham walk for every
enabled component, retaining original word alignment, clipping and address
spill. Both paths preserve bit-write counts, revision changes and publication
invalidation, including revision wrap and displayed/material differences.
Source aliases, overlapping panel rows and line walks outside the owned page
retain their existing word-raster handling. These changes add no allocation
or DMA memory and retain all geometry, colours and simulation cadence.

A matching A4000 ROM/profile with 16 MiB motherboard Fast memory gives the same
149.89 ms span-only result as the earlier 16 MiB Z3 profile. Moving game data
between these Fast configurations provides no measurable benefit here. The
new HUD timing uses the verified A4000 profile. An A1200-ROM attempt with only
motherboard Fast produced no benchmark result and is rejected as evidence.

Complete game-RAM and indexed-page hashes remain unchanged, with zero heap or
plane guard violations. Host checks compare 1,572,864 scalar span cases, 64
four-plane panel cases and 648 accepted line cases against the preceding
component rasterizer. Another 120 line cases verify rejection without writes.
These cover both pages, component masks, all line directions, horizontal and
vertical lines, odd word offsets, clipped ends, buffer ends and fog/material
differences. The indexed menu/world and simulation checks pass. Complete RAM
and both indexed pages also match at 524 samples in each fog mode over 4,000
demo ticks. These are optimizations against the existing native baseline,
not a new whole-game original-execution parity claim.

The immutable frame's existing decoded ILBM cache now also serves its masked
panel blit. C16AD4 builds that mask as the union of the four source planes, so
every covered pixel receives all four components. Recognizing that exact
source/mask identity avoids recombining the same artwork each frame. The
four-pixel path preserves upper material bits, shaded pixels outside the mask
and the original per-plane revision changes. No extra artwork or cache is
allocated. Another 64 comparisons use the actual ADF frame, varying source
columns, row counts, destination pages, upper bits and displayed/material
differences.

Inclusive polygon-mask fill now computes each word's carry bits with four
prefix-XOR shifts instead of sixteen conditional pixel steps. Every 16-bit
edge pattern, with each incoming carry, matches the preceding scalar loop
(131,072 comparisons). The isolated fill change measures 85.34 ms per complete
step, versus 85.61 ms before it. With the decoded masked panel path, the same
profile measures 79.57 ms: panel 3.46 ms, complete HUD 20.63 ms. RAM and pixel
hashes remain unchanged with zero allocation/plane guard violations. The
4,000-tick comparison in both fog modes and focused indexed/simulation checks
also pass. The 50/60 FPS target remains unmet.

## Scene bounds and live vertex views, 2026-10-15

Canvas polygons now reject an empty image bounding box before edge division
and row scanning. The test follows the original collapsed-face line/dot rules
and retains the terrain raster's half-pixel sample centres. Another 768 edge
cases cover every image boundary, fractional ties, collapsed faces and
suppressed-raster coverage returns. All 1,453 raster cases retain the preceding
pixels, materials and coverage results in both host-wide and Amiga-32 modes.

Model hull rotation now resolves the two matrix views and the record's cached
point storage once per batch. Input/output vertices use checked six-byte views.
The matrix bytes remain live, and the original reads, cached-point limit,
camera branch, extra-point consumption, signed word truncation and wrapping
dot products remain in order. Portable word-view accessors use bytes; Amiga
uses the existing alias-safe native word loads/stores, including odd addresses.
The storage check also exercises the checked-view words across mixed widths,
odd addresses, bank endpoints and owner rebinding.

The same verified 68040/25 profile measures 78.42 ms per full step after empty
box rejection and 76.47 ms with the vertex views, versus 79.57 ms before both.
Complete RAM and indexed-page hashes match, with zero allocation/plane guard
violations. The 4,000-tick replay in both fog modes and focused storage,
raster, indexed-image and simulation checks pass. This remains well above the
16.67/20 ms full-image budget.

All four Amiga target builds and their object arithmetic audits pass. A derived
timing build of the actual RTG-040 entry point also counts new world images
transferred during active flight, with the normal display loop and Paula
audio. Its interval starts when the simulation's completed-step counter first
advances, not when `native_flight_enabled` becomes true: that flag includes
the intro. A pending startup world is excluded when the interval opens.
The first two counter attempts are retained as rejected diagnostics.

In the same nominal 25 MHz/cached/no-JIT profile, 500 PAL ticks complete with
152 flight steps, 21 total world draws and zero heap/plane guard violations.
The active interval transfers 19 newly drawn worlds in 9,381,310 microseconds:
**2.02 full world images per second**. The startup-inclusive 18.85 presentation
deadlines/second and 218 pixel transfers include menus or repeated worlds and
are not flight FPS. The normal catch-up path preserves every simulation step
but only draws the latest due world; its intermediate geometry/state work is
still costly. The 76.47 ms forced-full-draw benchmark therefore does not imply
13 FPS in actual play. This short actual RTG-040 run establishes the remaining
slowdown; it does not qualify sustained 50/60 FPS or the other frontends.

## Paula isolation and waveform comparison, 2026-10-15

A controlled audio comparison uses the same 25 MHz profile, demo, 500 PAL
ticks and 152 flight steps. Each run transfers 19 new worlds during flight:

| Audio mode before this change | Active flight time | New world images/s |
| --- | ---: | ---: |
| Normal Paula output and audio service | 9.381451 s | 2.02 |
| --no-audio: output off, music/sample clocks retained | 9.169726 s | 2.07 |
| Private diagnostic: entire audio service bypassed | 8.975577 s | 2.11 |

All return zero with no heap or screen-plane guard violations. The first two
also retain identical final game-RAM and bitmap hashes. Bypassing the entire
service changes audio RAM and is only a diagnostic; it retains the same
flight/model counts and final bitmap in this run. Audio accounts for about
4.3% of active time here, so removing it does not resolve the frame-rate gap.
It also affects spikes: the longest frontend step falls from 226.63 to
151.78 ms with Paula output disabled. This maximum covers the whole test,
including startup/scene transitions, rather than a steady-flight percentile.

The waveform event path hashed every sample byte before comparing the bytes
exactly. Its measured hash scans consume 125.27 ms in the instrumented run,
with one scan taking 9.97 ms. The local vbcc vc.lib implementation of
memcmp (string/memcmp.c) also reads Chip RAM one byte at a time.
The audio event now compares bytes directly through native 32-bit loads and
a 16-bit tail. Identical loops retain their running DMA buffer; changes to a
reused source buffer are still detected. Hash bookkeeping is removed.
The 1 MiB Chip pool, buffer slots, request/queue handling, periods, volumes
and PAL music cadence retain their existing owners.

The comparison check passes 9,216 cases on both the host and actual 68040
code under WinUAE: empty/even lengths through 131,070 bytes, every byte of
short buffers, first/middle/last changes in long buffers, restored samples,
word/tail boundaries and unaligned views. All four Amiga builds and their
object arithmetic audits pass. The actual display/audio runs also return
zero with 152 flight steps and no heap/plane violations.

The instrumented waveform-event total falls from 353.76 to 116.02 ms; its
maximum falls from 30.13 to 6.77 ms. In the normal display run, the longest
frontend step falls to 170.88 ms and active flight takes 9.209008 s. That run
transfers 18 new worlds (1.95 FPS); the instrumented run transfers 19 (2.05
FPS). World-image counts in this bounded sample are sensitive to
deadline/catch-up phase. These results establish cheaper waveform handling and
smaller spikes, not a sustained world-FPS gain. The 50/60 FPS goal remains
unmet, and scene/state work is still the main cost.

## Sea background and base renderer, 2026-10-15

The 32-bit Amiga horizon test mixed signed heights with unsigned span
coordinates. C converted negative half-plane heights to unsigned before the
comparison with zero. Sea rows then retained the grey haze background instead
of their distance-shaded sea material. `render/terrain.c:horizon_boundary`
now converts the coordinates to the signed height type before multiplication,
preserving the existing rule that height zero belongs to the ground.

The raster comparison now includes the actual live background renderer. All
84 added sea/sky cases failed against the wide reference before this fix.
The expanded 685-case check passes with the fix: indexed pixels and logical
materials match for sea/land, three altitudes, pitch, both bank directions,
inverted views, fog on/off, clipped polygons, masked/complement drawing and
cockpit occlusion. Earlier tests covered the atmosphere in isolation but did
not exercise this background classification on the Amiga compilation path.

Base-game optimization is qualified with fog disabled. Polygon setup reads
its colour, mask and complement state once per primitive, rather than sixteen
times. Opaque colour tables use a bulk fill; suppressed catch-up rasters omit
colour-table setup. Lines retain their clipped starting phase and carry pixel
coordinates incrementally, writing original-colour pixels directly instead of
calling the general atmosphere/point compositor at every pixel.

`native_muldiv32` also recognizes products that fit 32 bits when one factor
exceeds 16 bits. Two word products prove the bound without an overflow-check
division. Such fractional terrain edges use the reciprocal path below; larger
products retain the exact existing rational carry. Directed overflow-boundary cases and
100,000 randomized products match a wide quotient/remainder oracle.

AGA now uses the same bounded `-O3 -speed` and small-inline settings as RTG.
No detail, simulation cadence, palette, DMA allocation or fog design changes.
The user's current performance target is the base game on a 68040 at 25 MHz.

The focused compact indexed menu/world and simulation checks pass. A separate
before/after comparison covers 4,000 demo ticks in each fog mode, with identical
complete game RAM and both indexed pages at all 524 sampled states per mode.
The comparison baseline includes the sea correction, separating its intended
pixel change from the exact base-renderer optimization. Another 685-case
comparison with the preceding renderer includes 512 randomized clipped lines,
plane masks and suppressed-raster coverage returns. All four hardware executables
build and pass the object arithmetic audit.

## Original word divisions and exact reciprocals, 2026-10-15

The observed original projection at `$C24CFE` (`project_clamp_and_submit_polygon_tuple_list.asm`
in the reconstruction project's `source_amiga/observed`) uses two `MULS.W` /
`DIVS.W` pairs per vertex. The original rounded divider at `$C25996` and
square-root refinement at `$C2564E` also use word division. The original does
contain divisions; the port had additionally compiled several quotient and
remainder expressions into separate long divides. Textual instruction counts
in bounded observed files do not measure divisions executed per frame.

Fixed math, matrix ratios and the reconstructed clipping/projection helpers now
use one packed `DIVS.W` or `DIVU.W` on Amiga, retaining the original overflow
result and remainder. A true long division computes its remainder with
`n - q*d`, avoiding a second divide. Host builds retain portable integer C.

The software canvas adds divisions beyond the original blitter renderer. Its
signed-word depths and near-clip denominators use an offline-generated table
of `floor(2^32/d)` and an exact quotient correction. Unsigned powers of two use
shifts. This preserves truncation, negative numerators and complete offscreen
quotients; it does not approximate the scene or reduce drawing detail.
The table adds 256 KiB of constant CPU data, with no Chip allocation or
per-frame initialization. Larger rational-edge denominators retain the long
divide and exact wide-product carry.

020/040 use a full-result multiply for the high product word. The signed
projection kernel explicitly saves its callee-saved registers under vbcc's
calling convention. 060 uses four word products to obtain the same high word,
avoiding an unimplemented full-result multiply instruction.

Build a standalone target check with `--arithmetic-check` on any Amiga builder;
run the corresponding `FA18-*-DivisionCheck-0.9.0` on the Amiga with a 262144-byte
stack. It compares 262,140 cases with independent C division, covering every
nonzero word denominator, signed quotients, remainders and packed overflow.
Host integer checks also cover directed boundaries and 100,000 random products.
All four target-check executables pass under the 040 interpreter, exercising
both the 020/040 assembly and the 060 word-product implementation. This is not
a 060 hardware timing measurement. AGA conversion passes eight full-frame
comparisons and 360 flips, with stable Chip RAM across three close cycles.
Both actual 040 frontends complete 500 demo ticks with fog off and Paula audio,
returning zero with no heap violations. In this short startup-inclusive run,
before the masked-span change below, RTG draws 81 worlds over 152 flight steps
and PAL AGA draws 57 over 127;
simulation steps, presentation deadlines and pixel transfers remain distinct.

A paired, JIT-disabled WinUAE `cpu_speed=max` run, without concurrent builds,
measured 20.10 ms for the sea-fixed baseline before the base-renderer/division
changes and 19.59 ms for the updated complete fog-off flight steps.
The interval-eight catch-up sample was 19.35 / 19.74 ms for drawn steps, so
these short interpreter measurements do not establish a consistent frame-rate
gain. Both schedules retain identical complete RAM and indexed-page hashes,
with zero heap and screen-plane violations. They exclude display/audio output.
The slower `cpu_speed=real` pair measures 457.59 / 455.59 ms, a 0.4% change;
division removal alone does not resolve the hardware-like emulation slowdown.
Neither interpreter `max` nor an approximate `real` profile qualifies a physical
68040/25. Sustained 50–60 full images per second remains unqualified.

## Masked base spans, 2026-10-15

The base renderer still called the general pixel compositor for every masked
or complement polygon pixel. With fog disabled, these spans now walk their
destination directly through the same sixteen-entry colour map. This hoists
the row multiplication and avoids repeated function calls and atmosphere tests.
Opaque spans already used bulk fills; fog spans retain their existing path.

An alternating pair of repeated interpreter runs measures 19.02 / 19.46 ms
before and 17.12 / 17.31 ms after for complete flight steps. All four runs
retain identical RAM and pixel hashes and zero guard violations. This is a
consistent core-time reduction of roughly 10%, rather than a claim of 60
displayed world images per second. The `max` profile and display exclusions
above still apply.

The matching `cpu_speed=real` pair measures 455.59 / 379.77 ms per complete
flight step, a 16.6% time reduction. The baseline repeats the preceding
455.59 ms result. RAM and pixel hashes still match, with zero heap/plane
violations. This improves the reported hardware-like emulation slowdown but
remains far from 50–60 images per second in this approximate profile; it is
not a calibrated measurement of a physical 68040/25.

The rebuilt RTG and PAL AGA frontends each complete 500 demo ticks with Paula
audio and zero heap violations. World draws rise to 97 / 152 flight steps for
RTG and 69 / 127 for AGA in these short startup-inclusive runs; the earlier
81 / 57 counts are from the preceding arithmetic build. These are bounded
samples, with clock-driven catch-up and audio, rather than sustained FPS.
The 685-case raster oracle and 4,000-tick-per-mode sampled RAM/page comparisons
still match, including plane masks, complements, clipping and fog regression.

## 32-bit hardware arithmetic, 2026-10-13

The Amiga game uses 32-bit integer arithmetic throughout its simulation,
geometry, fog, scheduling and Paula byte-clock code. Hardware builds reject
game object references to software 64-bit arithmetic and double-precision
IEEE helpers. Desktop-only presentation/replay modules and PCM integration
are excluded from the hardware link. The standard SDK/CRT implementation is
outside this object audit. The following changes do not qualify the outstanding
[full-demo timing regression](demo-gameplay-qualification.md).

| Owner | Hardware arithmetic |
| --- | --- |
| Simulation scaling | Exact byte-contribution lookups, 12 KiB for both rates; no runtime multiplication or division |
| ADD/SUB branch signs | Original overflow-aware comparisons using 32-bit signs, with wrapped record values retained |
| Polygon/line setup | 32-bit quotient/remainder arithmetic; exact bitwise rational carry for extreme clipped products |
| Ground fog | Six precomputed displayed-colour boundaries; six divisions per altitude change instead of 4,096 |
| Fog view/distance | 32-bit cofactors, inverse ratios, norm lookup and scaled square roots |
| EClock/presentation | Wrapping low-word clock, separate game seconds/microseconds, precomputed presentation period |
| Paula requests | Bounded 960-frame byte-clock intervals, 32-bit products and handoffs; hardware produces the waveform |

Ordinary Q8 camera rotations and power-of-two zooms retain exact inverse
coefficients. Very large zoom/shear coefficients discard common low bits before
cofactor calculation. Distant fog vectors shrink before squaring, and model fog
uses Q8 inverse coefficients. These approximations affect atmospheric shading;
collision, control and gameplay calculations retain their exact arithmetic.
Remaining original variable divisions use native 32-bit arithmetic; converting
all of them to approximate reciprocals would need separate gameplay evidence.

Focused checks:

- 100,000 randomized integer cases against a wide host oracle, including signed
  overflow, shifts and exact product quotient/remainder.
- 100,000 exact metre conversions and 143,360 displayed ground-fog comparisons.
- 33 exact reference/Amiga raster and sky image comparisons, including extreme
  near-clipped polygons, fractional terrain and clipped line phases.
- 8,000 audio blocks at 44.1/48 kHz with PCM-identical request order, voice RAM,
  periods and byte phases, using the actual hardware boundary branch.
- Two-hour 50/60 Hz schedules across EClock wrap and a separate seconds/
  microseconds callback test.
- Complete desktop demo traces retained before and after the arithmetic changes
  to ensure that optimisation does not hide or add to the known timing failure.

The 020/040 RTG and 040/060 AGA builds all pass the compiler-object audit
without wide arithmetic references, including the AGA assembly objects. The
optional 040 RTG benchmark also passes. The final 600-second desktop demo trace
is byte-identical to the pre-optimisation trace: SHA-256
`874d93d9820b190bc20c759826e62fdf5e8ea7571f3447c01b1dff7cf5cd3186`.
This preserves the known failure rather than resolving it. These are
arithmetic/build checks, not a new physical-hardware FPS measurement. The cost
measurements below describe their recorded earlier builds.

## Earlier compiler and runtime measurements

The 68040 RTG build is `FA18-RTG-040-0.9.0`, launched with `StartRTG040`
or `StartDemoRTG040`. Build it with `python scripts/build_amiga_rtg.py --cpu 68040`.
It lives beside the existing 68020+ RTG and AGA executables. It requires no FPU.
Both RTG targets now use vbcc `-O3 -speed -inline-depth=3 -inline-size=8
-unroll-size=0`, with the appropriate `-cpu`. Small access wrappers can inline;
large dispatch routines and loops stay compact. AGA now uses these settings too.
Compiler flags and executable hashes are recorded in the ignored object
directory's `build-report.json`.

The initial `-O3` experiment allowed larger inline routines. It expanded the
large flight dispatchers and took minutes to compile them. The selected small
inline threshold avoids this expansion. `-O2 -speed` was also measured on the
same final code and CPU target; the selected flags reduced full-step cost by
about 16% without fog and 18% with fog. No fast-math or FPU flags are enabled.
The installed toolchain's `-O4` whole-program trial failed to link its C startup
(`undefined _main`), including a trial with explicit startup-root annotations.
Its failure log and input identity are retained in local diagnostic storage.
That executable is not part of the distribution; the selected `-O3` build
passes the runtime comparisons below.

## Exact hot-path changes

The native Amiga storage accessor uses 68k word/long loads and stores instead
of assembling big-endian words from bytes. Inline assembly preserves odd-address
020+ accesses without introducing C alignment or type-alias assumptions.
Source-range checks and indexed screen-component guards remain active.
The portable desktop/browser accessors retain their existing byte implementation.

The background half-plane is tested once per span boundary rather than with
64-bit arithmetic at every pixel. Polygon edges retain the directed original
endpoint and carry exact quotient/remainder values between rows. Lines retain
their clipped starting phase and carry the same rounding remainder between
pixels. This removes repeated software 64-bit divisions without changing
coverage, clipping, colours or collapsed faces. The edge cache adds 30,640
startup-owned Fast bytes; it introduces no frame allocations or frontend copies.

The earlier simulation adapter reduced its fraction exactly and computed its
native 32-bit limit once. The current scaler uses exact lookup tables instead.
Physics still runs at the selected 50/60 Hz rate, with the
same calibrated travel and countdowns. See [timing](amiga-timing.md).
Fog distance conversion and square root use exact 32-bit arithmetic when their
inputs fit. Camera-ray formulas cancel common factors before dividing; the
normal viewport rays therefore use native 32-bit division. Wide arithmetic is
retained for outlying inputs. Tests compare 200 camera matrices/centres against
the previous formulas, including centres outside the viewport and all supported
width limits. These arithmetic changes preserve sky and fog colours exactly.

## Controlled 68040 measurements

WinUAE 6.0.3, JIT disabled (`cachesize=0`), `cpu_speed=max`, 8 MiB Fast and
2 MiB Chip. The Workbench disk and emulator configuration were derived copies;
the user's original disk and settings were unchanged.

A deterministic benchmark runs 1,200 service steps at 60 Hz: 1,000 PAL services
and 752 active flight steps after the demo startup. It measures the actual live
indexed renderer without display waits or wall-clock audio variation.

| Mean complete flight step | Previous build | Optimized 040, `-O2 -speed` | Optimized 040, selected flags |
| --- | ---: | ---: | ---: |
| Fog off | 42.36 ms | 24.04 ms | 20.36 ms |
| Fog on | 136.33 ms | 110.49 ms | 90.60 ms |

The selected build is about 2.1 times faster without fog and 1.5 times faster
with fog in this test. These are individual bounded runs; host scheduling adds
variation (the optimized full-step fog mean ranged from about 88 to 91 ms
during this batch). With seven of eight world rasters suppressed by the
benchmark, mean intermediate-step cost falls from 10.74 to 7.44 ms; suppression
is an explicit benchmark parameter, not a new gameplay setting.

The actual RTG window/Paula demo retains all 1,200 service steps and 752 flight
steps. Its fog-off run completes 1,000 PAL ticks in about 20.05 seconds, and
world draws increase from 95 to 407 in the paired run. Display deadlines and
HUD transfers are counted separately from full world draws. The fog-on run
takes about 22.92 seconds for the same simulation interval, so it still falls
behind real time under this interpreter setup. RTG transfer itself averages
about 0.25 ms; fog evaluation and game/scene work dominate.

These measurements do not qualify a physical board or establish sustained
60 full world images per second. Even the unfogged full-step mean exceeds the
16.67 ms budget in this emulator; catch-up is still needed. The interpreter's
`max` CPU setting is not a calibrated 68040 clock. Physical hardware throughput
requires a board measurement. The game retains its 60 Hz RTG simulation,
no interpolation, 320x200 indexed output and original drawing detail.

## Reproducing the bounded check

Build the optional benchmark alongside the game:

```console
python scripts/build_amiga_rtg.py --cpu 68040 --benchmark
```

On the Amiga, with the standard `FA18:` directory mount:

```text
Stack 262144
FA18:FA18-RTG-040-Bench-0.9.0 FA18:fa18.adf FA18:saves 1
```

The saved Graphics Options choice selects fog. The final argument `1` draws
every world frame; `8` exercises deterministic catch-up. The check prints total
core time, full-draw and intermediate-step means, the longest step, complete
game-RAM and indexed-page hashes, and allocation/screen-plane guard counts.
It excludes RTG transfer and hardware audio; use the actual game's `--profile
--demo --frames 1000` for the end-to-end path.

## Correctness checks

All four deterministic schedules (fog off/on, draw interval 1/8) retain the
previous complete game-RAM and indexed-page hashes. The Amiga scalar-access
check passes 4,096 mixed-width/odd-address/end-of-bank/rebinding cases.
Host checks compare 524 full RAM and indexed-page samples per fog mode over
4,000 demo ticks. A differential raster check also compares 2,500 clipped or
offscreen lines and 1,000 directed/near-clipped polygons with the previous
renderer, including fractional terrain coverage.

The existing actual-demo timing/cockpit check passes at 50/60 Hz, with fog
off/on and full/catch-up rendering. Signed time scaling also matches the
unreduced fraction for 200,000 increments including signed 32-bit extremes.
These checks qualify these optimizations against the existing native port;
they are not a new whole-game original-execution parity claim.
