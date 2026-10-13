# Live Amiga presentation and unchanged game speed

All Amiga executables display the live indexed pages, with interpolation
disabled. They allocate one indexed owner and no pose snapshots or work-copy
frontends. This removes about 5.6 MiB of Fast allocations and the full
frontend/indexed-buffer copies previously made for interpolated images.
Desktop/browser interpolation is unchanged.

PAL AGA selects a 50 Hz service/display loop; NTSC AGA and RTG select 60 Hz.
`FA18FixedStep` converts elapsed EClock time into those service steps and
retains the original 50 Hz owner for game logic, clock requests and Paula
waveform updates. At 60 Hz, its fractional phase produces exactly five game
ticks for six service steps. The existing unscaled flight-update cadence is
preserved. Movement, timers, recording and music consequently do not run
20% faster on NTSC or RTG. `--render-hz` changes presentation alone.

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

The 50/60 Hz service cadence is not a 50/60 Hz flight simulation. The existing
source flight-update budget is 10,287/74,080 seconds, about 7.2 updates/sec.
It was introduced in `cff4034`, following the web/desktop 60 Hz service loop
in `39942ff`. Web/desktop interpolate the resulting poses; Amiga no longer
does. These CPU optimizations preserve that existing simulation and game speed.
They do not establish smooth 50/60 Hz physical flight updates or real-board
throughput. Raising the simulation rate while retaining game speed requires
addressing its per-update motion, control, AI, weapon and recorder timing.

