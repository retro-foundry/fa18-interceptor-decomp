# Amiga simulation, live presentation and game speed

The [Amiga qualification and 2026-10-29 follow-up](amiga-qualification.md) check this timing
policy on the typed core: eight complete target demos, 24 mission-entry routes,
the real menu-clock callback and exact aircraft-state comparisons with lower
presentation rates. It also records measured throughput; selecting 50/60 Hz
does not establish that an accelerator sustains it in real time.

All Amiga executables display the live indexed pages, with interpolation
disabled. They allocate one indexed owner and no pose snapshots or work-copy
frontends. This removes about 5.6 MiB of Fast allocations and the full
frontend/indexed-buffer copies previously made for interpolated images.
Desktop/browser use 60 Hz physics with interpolation; Amiga uses the rates
below without interpolation. See [the shared timing contract](timing.md).

Release 1.0.0 uses full display cadence for every CPU target: 50 Hz PAL
AGA and 60 Hz NTSC AGA. RTG defaults to 60 Hz independently of chipset PAL;
use `--display-hz 50` with a 50 Hz RTG mode. The 040 and 060 half-refresh
restriction from release 0.9.3 has been removed. Input/service scheduling
runs at the selected 50/60 Hz cadence. PAL services and Paula keep their
independent 50 Hz owners. Menu/viewport/audio services and original-paced
scene setup continue normally.
Under display overload, intermediate flight steps retain their simulation work
while suppressing the raster. The last due step of each bounded catch-up slice
may render; audio is serviced between steps and following presentation.

Each due step advances aircraft physics. A fixed-storage integer timing adapter
scales the source's motion, angular response, fuel and countdown
increments, carrying fractional remainders. The source distance/speed units
establish 10287/74080 seconds per unscaled increment; the adapter uses
74080/(Hz*10287) of that increment at each actual simulation step. This preserves
the browser's calibrated gameplay speed while increasing temporal resolution.
Pointers, flags, teleports, initialization and event counts remain unscaled.
The adapter stores this fraction in lowest terms (14816/51435 at 25 Hz,
7408/30861 at 30 Hz,
7408/51435 at 50 Hz,
3704/30861 at 60 Hz) and computes its 32-bit limit once at startup. This removes
repeated limit divisions and keeps more source position increments within native
32-bit arithmetic. Signed division and fractional remainders remain exact;
300,000 mixed increments, including signed 32-bit extremes, match the unreduced
fraction step for step.

Recorded input retains its original sample format and cadence, with held input
applied on every simulation step. Its discrete throttle history and stick
ramps advance with each input sample; subdividing that history twice lost
brief pulses and broke the demo's takeoff at 60 Hz. Angular damping scales
with elapsed time, and matrix extraction rounding is excluded from angular
velocity. The player-aircraft regression checks 90 seconds of takeoff, climb
and turns against the earlier recording's control history; current results
and the retained 60 Hz diagnostic failure are listed below.
Original menu/viewport services retain 50 Hz.
The 25/30 Hz response tables retime the original coupled rotation, roll and
velocity/displacement maps as well as the scalar increments. HUD range samples
use their actual four/five-step intervals; discontinuous samples retain their
original accumulated difference. Existing 50/60 coefficients remain unchanged.
Paula has a separate 50 Hz EClock owner, serviced at bounded actor, raster-row,
fog-table and AGA flip boundaries. Rendering cannot hold its control clock until
an entire fog image finishes. Desktop/browser use the same time adapter at
60 Hz, with an independent interpolation layer above those physics steps.

Catch-up retains every simulation step and writes the latest due world raster.
It still computes geometry/visibility results on intermediate steps; covered
polygons can stop after establishing their first visible span. Persistent cockpit
delta writes continue on both indexed pages. The live world respects the source's
last world row (144 in a front cockpit), preserving the instrument artwork below
it. The earlier live path incorrectly used the isolated presentation's 200-row
world, erasing cockpit artwork after its redraw counters expired.
`--render-hz` changes presentation alone.

Amiga presentation reads the indexed pages directly. The diagnostic `indices`
array is published once at shutdown, removing its remaining 64 KB copy from
each simulation step. Source scalar reads/writes validate their known source
range directly; indexed components are validated in the separate low buffer
range when attached. Byte-safe big-endian access and failure checks remain.
Under sustained catch-up, an overdue image draws on the next complete world
step. The loop then returns immediately to presentation, retaining all remaining
simulation debt. A slice without a new world still processes at most eight
steps before yielding to Intuition. Waiting for the last step of every slice
previously suppressed seven out of eight worlds while retaining their scene/HUD
computation. Current measurements are in [Amiga performance](amiga-performance.md).

## Recorded demo and 25 Hz policy (2026-10-18)

The Amiga flight owner previously excluded the demo pose callback with
`FA18_AMIGA`, and the hardware source manifest omitted `demo_corrections.c`.
Desktop bound the offline track; Amiga ran the uncorrected recording. This
was a platform difference, independent of presentation interpolation.
The track is now in the shared core and bound before Amiga demo startup,
including the title/menu route. It updates positions and orientations after
C1C63E/C22C80 dynamics and collisions, before the camera consumes records.
C2377E still launches the missile; the live collision and record owners still
produce damage and removal. Assistance rejects ordinary missions and other
recorders. It neither forces hits nor changes their outcomes directly.

25 Hz uses the same source-derived 74080/(Hz*10287) time scale: the reduced
fraction is 14816/51435. Build-host generators produce its byte scaling,
rotation and coupled response tables. HUD range intervals are three or four
steps, with generated Q14 coefficients 18959/14220. No runtime division or
64-bit arithmetic was added to the game scaler.

`native_amiga_demo_test.c` follows all 2,045 disk-recorded samples, requiring
missile launch, enemy hit/removal, healthy touchdown, stopping and recording
completion. It runs 305 simulation seconds with live indexed rendering and
with catch-up at 50/25, 60/30, 50/50 and 60/60 service/flight rates. This catches
failures that the earlier 500-PAL-tick startup runs could not reach. Build a
native Amiga test linked against the actual target core with `--demo-check`;
it accepts `ADF SAVES [SERVICE_HZ FLIGHT_HZ ASSISTED]`.

The host build with Amiga macros passes all eight full-recording cases with
15,250 PAL/audio ticks and zero allocation or renderer-bitplane violations.
The uncorrected 30 Hz diagnostic fails before recording completion; in this
host case it does hit the enemy, so it is not an exact reproduction of the
reported missed shot. Ordinary unassisted service/travel and full-vs-catch-up
RAM checks pass at 25, 30, 50 and 60 Hz. The independent wide-integer scaler,
coupled responses and HUD intervals pass at all four rates.

The actual GCC RTG and vbcc AGA 040 cores also pass the full recording at
both 25 and 30 Hz in WinUAE, with the same outcomes and exact 15,250 PAL/audio
ticks. The separate actual display-loop checks finish 500 PAL ticks at 25 Hz
PAL AGA (148 active flight steps) and 30 Hz RTG (178), with zero heap or
renderer violations and all CPU allocations in Fast RAM. These use the
68040 interpreter with JIT disabled at maximum speed for functional checks;
they do not qualify physical 040/25 throughput.

A separate actual RTG-040 display/EClock run continues for 6,000 PAL ticks
(120 simulation seconds), through the shot and enemy removal. Its saved source
RAM retains the enemy-hit bit (record 10 +2, mask 0x1000), an inactive enemy,
and a healthy active player. It has zero allocation/renderer violations and
keeps code, globals, stack, assets, heap and indexed pages in Fast RAM.

The unassisted 25 Hz player regression additionally preserves 620 recorded
control samples through 90 seconds of takeoff/climb/turns, with 1,635 moving
airborne steps. The focused desktop HUD, demo-isolation and scalar checks pass.
All five hardware variants build with no software 64-bit/double arithmetic
references and pass their Fast-Hunk audits.

The actual RTG/AGA 060 entry points also finish 500 PAL ticks at PAL 50 Hz
(296 active flight steps) and NTSC 60 Hz (355), with zero heap/renderer
violations and all CPU-owned allocations in Fast RAM. These bounded checks
use the earlier qualified 060/50 interpreter profile and its MMULib-compatible
SetPatch. Hardware audio is explicitly disabled and host output is muted.

## Earlier 30 Hz focused checks

The subsequent [2026-10-19 regression review](amiga-regression.md) adds all six
ordinary missions at 25 and 30 Hz, repeated menu-demo playback, and current
040/060 PAL/NTSC entry checks with Paula enabled and host output muted.

The 30/50/60 Hz scalar check compares 300,000 mixed signed increments with an
independent wide-integer oracle and integrates ten minutes of equal travel,
turns and countdowns. Coupled response/velocity precision and 30 Hz HUD range
interval checks pass. Both generated table checks pass.

The actual-game service check runs 30 seconds for 60/30, 50/30, 50/50 and
60/60 Hz service/simulation pairs, with full drawing and catch-up. All eight
runs retain 1,500 PAL/audio ticks, 1,440,000 audio sample intervals and zero
allocation/bitplane violations. Every second's complete game RAM agrees
between full drawing and catch-up. Measured travel is within 0.12% of the
independently integrated displayed knots. The 30 Hz player check retains
620 exact recorded input samples and 1,962 moving airborne steps through
90 seconds of takeoff, climb and turns, plus identity-rotation checks.

The older strict unassisted 60 Hz recording diagnostic fails at cursor 131621,
control field 1 (`2` versus `1`); the frozen pre-change build reproduces the
same failure. It is retained separately from these 30 Hz and ordinary timing
checks. Evidence is under `build/amiga-hardware-performance/simulation-30/`.

The current RTG/AGA 040 binaries also complete 500 PAL ticks on nominal
WinUAE 68040/25 MHz with JIT disabled: each records 178 complete 30 Hz
flight steps. RTG uses 600 service steps and PAL AGA uses 500. Both retain
the same final image, zero heap/renderer-bitplane violations and Fast RAM
for code, constants, globals, stack, assets, heap and indexed pages.

The RTG/AGA 060 binaries complete the same bounded check at both PAL 50 Hz
(296 flight steps) and NTSC 60 Hz (355 flight steps), on nominal 68060/50 MHz
with JIT disabled. These are functional startup/demo checks; their configured
simulation rates do not establish sustained frame rates or physical-board
throughput. The longer player-flight and distance checks above run on the host.

All native checks retain ordinary Paula operation with host output muted
before game logging. The dedicated 060 Workbench copy needed CPU support:
the [MMULib distribution](https://aminet.net/package/util/libs/MMULib) supplied
its 68060/680x0/mmu libraries and the official patch for its SetPatch 43.6.
The original OS disk was untouched; failed boot profiles and logs are retained.
All four builds pass their Fast-Hunk and arithmetic audits, and all 186 C
source/header stamps per build match the qualified executable hashes.
`simulation-30/native-review.json` records the six configurations, program and
log hashes, service/flight counts, memory checks, mute verification and owned
process exits. All six final image hashes agree.

The earlier measurements below predate the 30 Hz policy and subsequent
original-paced frontend changes; their fixed startup counts are historical.

`native_simulation_time_test.c` integrates ten minutes at 50 and 60 Hz. Travel,
turns and countdowns agree exactly between rates, including large signed motion
increments. `native_simulation_game_test.c` runs the actual disk demo at both
rates with fog off/on and with seven of eight world rasters suppressed. Aircraft
positions move on every measured simulation step, with travel within 0.1% of
the independently integrated displayed knots. Thirty complete game-RAM samples
per run agree between full-raster and catch-up execution. Each 30-second run
retains exactly 1,500 PAL/music ticks and 1,440,000 audio-clock sample intervals.

The live cockpit check holds an aircraft front view and exercises 64 successive
world/HUD frames, including catch-up. Both 320x55 instrument panels remain
byte-identical after their initial redraw, with fog off and on. Images are emitted
for review. Existing 11 menu and 18 snapshot world/HUD image comparisons pass.

The menu check also compares all 11 images directly from the indexed owner
with diagnostic publication disabled. It includes title, edited callsign,
graphics options, missions and pilot log.

Current WinUAE 6.0.3 runs use JIT disabled, 8 MiB Fast and 2 MiB Chip, on an
isolated Workbench disk. PAL AGA/040, RTG and NTSC AGA/060 complete with zero
heap violations and zero renderer bitplane accesses. Logs record 627 flight
steps in a 1,000-PAL-tick PAL run and 752 in its RTG counterpart; the first
373 PAL ticks are the demo's startup phase. The 600-PAL-tick NTSC 060 checks
record 272 flight steps. Each run makes one diagnostic bitmap publication.
Both converters retain eight reference comparisons, 360 flips, palette-only
updates and stable Chip RAM after repeated screen closes.

In paired 1,000-tick RTG tests, the source-range and direct-publication changes
reduce mean frontend cost from 18,463 to 14,326 microseconds per PAL game tick.
The bounded catch-up raster rule increases actual world draws from 12 to 94,
preventing the picture from waiting for all clock debt to clear. Fog remains
expensive: its corresponding run averages 23,018 microseconds per PAL game tick
with 91 world draws. These measurements do not demonstrate sustained 50/60 Hz
rendering or physical-board performance. Music advances independently of the
slower simulation/render task, so voice-RAM hashes need not match across runs
with different elapsed times.

## Earlier optimization measurements

The following measurements qualify the earlier audio/renderer optimization
batches, before the actual simulation adapter and live cockpit correction.
Their state hashes and throughput are historical, rather than current-build
performance claims.

## Focused checks, 2026-10-13

The fixed-step test runs ten exact seconds at both service rates: 500/600
service steps, respectively, and exactly 500 game ticks in each case. Existing
display-rate and retained-debt checks still pass.

WinUAE 6.0.3, 68040, JIT disabled, 8 MiB Z3 Fast and 2 MiB Chip RAM, using an
isolated Workbench copy and normal Paula audio:

| Mode | Service steps | Game ticks | Waveform submissions | Free Fast RAM |
| --- | ---: | ---: | ---: | ---: |
| PAL AGA | 300 | 300 | 30 | 3,563,392 bytes |
| NTSC AGA | 360 | 300 | 30 | 3,566,960 bytes |
| RTG | 360 | 300 | 30 | 3,515,512 bytes |

All three completed demo runs produced byte-identical complete source/buffer
state files. RAM SHA-256:
`953054c468aa2ca5be73ddd5f7ea6b525267733ab59074ad6e8a6acd1538152f`.
Their original-colour bitmap SHA-256 also matched:
`57357227db5feb1e1a40ab80064c02809cb77ece612c33e5d78f03bb61924331`.
The PAL fog run retained that RAM hash, displayed fog and completed with
30 waveform submissions. Every run returned success with zero allocation
guard violations and zero renderer screen-bitplane accesses.

The converters also passed eight full-frame reference comparisons, 360
screen flips and repeated fog changes, with stable Chip RAM after three
screen open/close cycles. All RTG, AGA/040 and AGA/060 executables rebuilt.
These checks prove timing/state consistency and emulator execution, not
physical accelerator frame-rate performance.
## Hardware audio scheduling cost

Hardware Paula playback now advances the source byte clock in batches between
buffer handoffs. It no longer runs the PCM interval loop at 48 kHz. Handoff
intervals retain the PCM implementation's channel order and exact timestamps;
period changes still latch at the next source byte. Desktop PCM is unchanged.

`native_audio_advance_test.c` compares 8,000 title/demo blocks at 44.1/48 kHz,
including zero-length, one-frame and 4,096-frame blocks. All 3,288 requests,
stream cursors/phases, output levels and original voice RAM match PCM execution.
An isolated PAL WinUAE 68040 test with JIT disabled and 8 MiB Fast RAM retains
the same 300-tick game RAM, bitmap and 30 Paula submissions. RTG mean game
service cost fell from 3,214 to 1,835 microseconds per display deadline in that
paired run. This is emulator evidence; physical board throughput is unqualified.

## Changed-image presentation

Indexed pages carry revisions at span, bitmap, clear and direct-world writes.
Publication reuses an unchanged decoded image. Amiga display deadlines retain
the existing bitmap when its page/revision and fog format are unchanged;
palette changes still reach the screen independently. An AGA palette-only
update performs neither C2P nor a screen flip. RTG remains a direct LUT8 transfer.
The startup title and native graphics-menu text are also placed in these live
pages, so they are visible without relying on a separate diagnostic bitmap.

The log distinguishes display deadlines from actual pixel transfers and
palette loads. A deadline count is not a count of distinct animated frames.
Both 040 and 060 converters passed eight reference comparisons, 360 flips,
palette-only updates, fog transitions and three stable Chip RAM close cycles.
Host checks compare 11 menu images and 18 fogged world/HUD images; each menu
tick also checks that a page cannot change without changing its revision.
JIT-disabled PAL 040/060 demo runs retain the prior 300-tick RAM and bitmap.

## Renderer CPU work and remaining timing limits

Native work-bank clears now validate each contiguous bank once and clear it
in bulk. Longword data reads/writes resolve one checked span, while retaining
big-endian bytes and screen-plane access guards. Polygon filling visits only
rows allowed by its existing edge rule. Solid unfogged spans use bulk fills;
uniform model fog resolves the 16 material shades once per primitive.

The altitude fog table factors its common 256 denominator before its 4,096
divisions. Flight-altitude values that fit use 32-bit division; larger values
retain 64-bit arithmetic. This identity changes neither rounding nor fog.
Ground colour lookup is inline at raster writes, without another fog pass.

`native_amiga_render_test.c` samples original RAM and both live indexed pages
over 4,000 demo ticks. Before/after optimization hashes match at all 524
sampled states with fog off and all 524 with fog on. Atmosphere component
checks retain horizon, palette, zoomed rays, guards and eight-plane round trips.
Six live 1,000-tick runs on PAL 040, NTSC 060 and RTG (JIT off, 8 MiB Fast,
2 MiB Chip) have identical game RAM, matching images per fog setting, 42 Paula
submissions each, and no heap or renderer bitplane violations.

`--profile` reports frontend, Paula-control and audio-clock costs plus the
longest complete game tick. In paired RTG fog runs, mean frontend cost fell
from 17,815 to 14,891 microseconds per game tick; the longest tick fell from
219,666 to 188,304 microseconds. Those long synchronous render ticks can still
delay source music control. Hardware audio clock/request work averaged about
65 microseconds per tick; PCM intervals are no longer the dominant cost.

These historical timings do not establish current 50/60 Hz physical throughput.
The current Amiga loop retains clock debt under load and prioritizes simulation
over world pixel work; sustained accelerator throughput still needs measurement
on physical hardware. Logs distinguish complete flight steps, PAL services,
wall-clock music ticks, display deadlines and actual pixel transfers.

