# Amiga regression review — 2026-10-19

The current review found and fixed two runtime defects:

- The C2CD14/C2CD1E control-record point tail can retain the last plotted
  plane-word address. Its read/bit-clear at A0+38 bypassed the indexed owner
  and aborted a long 25 Hz final mission. That access now uses indexed
  read/masked-write operations, preserving the original address and bit mask.
- Demo guidance was reset only by the command-line startup shortcut. Ordinary
  C0FA04 demo entry now resets it, including when the recording repeats after
  its sentinel. A previous recording's stopped flag no longer disables guidance.

The rate policy remains PAL AGA040 25 Hz, NTSC AGA040 and RTG040 30 Hz,
and PAL/NTSC 060 50/60 Hz. No gameplay constants, hit tests, damage, mission
awards or save contents were replaced to obtain successful runs.

## Completed checks

| Check | Result and scope |
| --- | --- |
| Six ordinary missions at both 25 and 30 Hz | All 12 complete their objectives, take off and land, operate gear, return to the menu, earn exactly one completion/grade increment, write the exact 78-byte log and cold-load it. All five carrier missions also catch the wire. This uses the actual core compiled with Amiga/RTG040 macros on the host, not an AmigaOS mission-duration run. |
| Demo at 25/30/50/60 Hz | All eight full-draw/catch-up cases consume 2,045 samples, launch, hit and remove the enemy, land healthy, stop and finish the recording. Each retains 15,250 PAL/audio ticks with no guarded allocation or screen-bitplane access. |
| Repeated menu demo | Two consecutive complete recordings hit the enemy in both the host Amiga-macro build and the actual GCC RTG040 core in WinUAE. |
| RTG driver | 192,000 independent graphics.library pixel readbacks match, including three source alignments; 120 additional transfers pass. |
| AGA driver | Twelve full-frame converter comparisons, guards, 360 flips, 16/32/256-colour changes, palette-only updates and three opens/closes pass. Chip RAM is unchanged after each close. |
| Actual entry points and Paula | RTG/AGA040 PAL and RTG/AGA060 PAL/NTSC each run title and demo entry/exit. All 12 runs return zero with zero heap violations; all CPU allocations report Fast RAM. Demo renderer bitplane accesses remain zero. Hardware audio is enabled and host output is muted before testing. |
| Actual keyboard and exit | Injected Amiga keyboard events advance the 060 RTG title/credits; Ctrl-C exits at 2,368 PAL ticks, before the requested 10,000-tick limit, with result zero. |
| Indexed rendering/storage | 1,572,864 span cases, 128 panel cases, 512 opaque bitmap cases, 648 line cases, 131,072 fill comparisons, 12,800 CPU raster comparisons, 8,704 point cases and 14,112 storage-boundary checks pass. A point-tail regression checks the plotted pixel and the original A0+38 bit clear. |
| Audio/HUD/host controls | 9,216 Paula buffer comparisons, PCM ownership, HUD tracking, rudder/keypad input and four title/menu/flight music transitions pass. |
| Packaging | All five hardware variants rebuild and pass their arithmetic and Fast-Hunk audits. |

The ordinary-flight pilot is validation-only keyboard input. It now obtains
departure clearance before turning in patrol/stolen-aircraft scenarios, rather
than turning at a fixed time while still low over airport buildings. The final
mission uses missiles at 25 Hz and guns at 30 Hz; the older 30 Hz missile pilot
misses its final opponent. Earlier failed input runs and the original crashing
case remain retained. These input choices do not change the game.

Keyboard/music component fixtures now start from a sealed, ordinarily earned
pilot log, acknowledge credits separately and wait through aircraft selection.
The AGA verifier now expects 25 Hz for PAL040 and reports all twelve converter
comparisons.

## Reproducing the added regressions

With `FA18_COMPACT_VIDEO=ON` and `BUILD_TESTING=ON`, build
`fa18_native_demo_restart_test`, `fa18_native_chunky_points_test` and
`fa18_native_mission_flight_check_test`, then run:

```text
ctest --test-dir build/<compact-build> -C Release --output-on-failure -R "fa18_native_(demo_restart|chunky_points|amiga_missions)$"
```

`tools/native/check_amiga_missions.py` accepts `--runner` and `--out` for an
existing compact mission-check executable. It verifies the ADF and starting
pilot hashes, retains the produced inputs/results and compresses full traces
and final RAM. It never loads a captured flight state.

Local detailed evidence is retained under the framework project's ignored
`build/amiga-review-20261019/` and the native ignored
`build/amiga-mission-review/`. WinUAE OS copies and source/derived profile
hashes are separate from the original disk/configurations. All emulator runs
use interpreter maximum speed with JIT disabled for functional checks; they
do not establish physical 040/25 or 060 throughput. Physical board testing
and an uninterrupted campaign remain outside this review.
