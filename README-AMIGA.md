# F/A-18 Interceptor: Amiga RTG and AGA v1.0.0

This build runs F/A-18 Interceptor as an AmigaOS application. It opens an
exact 320x200, 256-colour RTG screen when that mode is available. World,
cockpit, menus and HUD retain the original indexed 320x200 raster. If the
configured RTG modes are larger or high-colour, the game selects a compatible
mode and presents the original view at an integer scale, centered in the screen.
Palette changes are preserved in high-colour modes. Paula audio uses
`audio.device` and requires no FPU.
Every RTG frame is composed in Fast RAM. Presentation briefly locks compatible
linear indexed or ARGB32 bitmaps and copies the completed frame using aligned
32-bit stores on GCC and VBCC, with one contiguous transfer when the pitch
matches. Scaled and high-colour output is prepared in Fast RAM. The driver
pixel-array path handles colour conversion, banked bitmaps and unusable locks.

The AGA build uses the same 320x200 indexed renderer, followed by Kalms C2P
into two Chip RAM screen buffers. All executables live in `build/amiga-rtg`
and share `fa18.adf` and `saves`:

- `FA18-RTG-1.0.0`: 68020+ and RTG.
- `FA18-RTG-040-1.0.0`: RTG build tuned for 68040+.
- `FA18-RTG-060-1.0.0`: 68060 and RTG.
- `FA18-AGA-040-1.0.0`: 68040+ and AGA, with no RTG driver required.
- `FA18-AGA-060-1.0.0`: 68060 and AGA, with no RTG driver required.

The [typed-core Amiga qualification](docs/amiga-qualification.md) records all
five targets with both compilers, complete demo and mission-entry checks, and
earlier performance. Use unprofiled GCC/LTO for the measured builds: WinUAE
gives about 29.5 fresh frames/s on RTG-040, 36–37 on RTG-060 and 22–23 on AGA.
These historical results reflect older binaries and configurations.
The current 060 RTG renderer enables the prepared terrain and cockpit kernels,
larger polygon caches and native assembly throughout the shared core.
The [December 2026 performance checks](docs/amiga-performance.md) measure
39.75 fresh frames/s in the longer, cycle-exact 50 MHz 68060 flight with
unprofiled GCC/LTO and 45.63 fresh frames/s with the checked 060 branch profile.
The profiled build also reaches 45.37 fresh frames/s in the 600-tick flight
with 8 MiB of Fast RAM.
Physical accelerator throughput depends on the machine and scene.
Fog is off by default.

All builds target the full display cadence: 50 Hz PAL AGA or 60 Hz NTSC AGA.
RTG defaults to 60 Hz, with `--display-hz 50` for a 50 Hz RTG mode.
Choose RTG-020 (68020+) for a modern RTG accelerator. PiStorm's Emu68
is detected through `devicetree.resource`, and its 68040 CPU personality
can also launch the integer-only 68060 builds. Menus, viewport
services and Paula retain their independent 50 Hz clock. Amiga builds
display live frames without interpolation.
When service debt builds up, the game skips intermediate world rasterizations
while keeping the physics steps and the independent Paula clock.

The 22 December 2026 upload checks passed 192,000 displayed-pixel readbacks
at 320x200 in indexed, RGB565PC and ARGB32 modes, including palette-only
high-colour updates. All five CPU/display builds completed 600-tick demos
with identical final image hashes and no gameplay heap violations.

The earlier December 2026 compatibility check used WinUAE's 68040 CPU, an Emu68
resource marker and 128 MiB Zorro III Fast RAM at `$40000000`. All five builds
completed 900-tick demos with 835 flight steps, identical final image hashes
and zero gameplay heap violations. The 320x200 RTG display check passed
192,000 pixel readbacks in RGB565PC, including a palette-only update. It also
passed 192,000 readbacks in the classic indexed mode, followed by a successful
600-tick RTG-020 demo. A diagnostic restricted to 640x480 also verified the
2x integer-scaled image in indexed and RGB565PC modes, including opposite
corners of every expanded pixel and palette-only high-colour updates.
Physical PiStorm testing remains pending.

WinUAE 5.3.1 audio was checked with maximum CPU speed, compatible CPU enabled,
JIT disabled, exact 48 kHz sound, sinc interpolation and a 32768-byte sound
buffer. The audible popping heard during the fast JIT test disappeared with
these settings while the RTG-020 build continued near 60 fresh frames/s.

Security clearance displays **SECURITY CLEARANCE GRANTED** and continues
automatically, without a countercode or acknowledgement key. This changes the
loaded message script; the supplied ADF and existing saves remain intact.

Support the project on [Patreon](https://www.patreon.com/c/retrofoundry) and join [Discord](https://discord.gg/QjARJ67V9U).

## Release ZIP

The Amiga distribution **does not include an ADF or other original game media**.
Each CPU/display variant is distributed in a separate ZIP with its executable,
game/demo launchers, an empty saves directory, versioned NFO, setup guide,
converter credits and checksums. Supply your own supported game disk image.
Copy it into the extracted folder as `fa18.adf`, assign that folder to
`FA18:`, and use the matching launcher.

Package each variant using its own build report, for example:

```text
python scripts/package_amiga_release.py --input build/amiga-rtg --report <RTG-020-build-report.json> --output build/FA18-1.0.0-Amiga-RTG-020.zip
```

The packager requires matching version, executable hash, launchers and
Fast RAM/arithmetic audits. It excludes game media, existing saves,
emulator settings and diagnostic executables.

## Requirements

- AmigaOS 3.0 or later.
- 68020 or faster. The build uses integer and fixed-point game and rendering
  code; no FPU is required.
  The hardware game uses 32-bit arithmetic; build checks reject software
  64-bit arithmetic references. Simulation scaling uses exact lookup tables,
  and fog uses six displayed-colour boundaries. See
  [arithmetic checks and limits](docs/amiga-performance.md).
- Install the accelerator's appropriate 040/060 system support libraries in
  Workbench for either RTG or AGA.
- Picasso96 (including PiStorm VideoCore and uaegfx) or CyberGraphX, with
  a 320x200 or larger indexed or high-colour RTG mode enabled. An exact
  320x200, 8-bit mode gives a 1:1 transfer. RTG defaults to 60 Hz; use
  `--display-hz 50` for a 50 Hz mode.
- At least 1 MiB of free Chip RAM for the bounded Paula sample buffers.
- Enough Fast RAM for the game, indexed RTG pages and loaded assets. The
  live builds were checked with 8 MiB Fast RAM; 16 MiB gives more headroom.

Executable code, constants, globals, the game stack, render pages and startup
asset allocations require Fast RAM. They do not spill into Chip RAM when Fast
RAM is exhausted. Launching from a Chip RAM Shell stack switches game work to
a 256 KiB Fast RAM stack and restores the Shell stack on return. Paula's sample
DMA pool still requires Chip RAM; the RTG driver owns its display memory.
- A legally obtained, supported F/A-18 Interceptor game ADF.

For AGA, use an A1200/A4000 with a 68040 or 68060, 2 MiB Chip RAM and
at least 8 MiB Fast RAM. Keep at least 1 MiB plus 128,000 bytes of Chip RAM
free for Paula audio and the two display buffers, with additional memory for
Workbench and screen resources. Use the accelerator's appropriate 040/060
system support libraries. The build does not require an FPU.

## Prepare the game ADF

Game media is not tracked in the source checkout. For building, place your
supported disk image at:

```text
local/media/fa18.adf
```

The build verifies the disk before copying it to `build/amiga-rtg/fa18.adf`.
Use `--adf PATH` to select a different location. The known original
`FA-18 Interceptor (1988)(Electronic Arts).adf` is supported; the build rejects
unsupported, altered and overdump images rather than substituting game data.

## Build on the host

Install Python 3.10+, Clang, `lhafile`, vbcc with the `m68k-amigaos` target,
and an AmigaOS 3.x NDK. From this directory run:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68040
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68060
python scripts/build_amiga_aga040.py --vbcc-root C:/amiga-dev
python scripts/build_amiga_aga060.py --vbcc-root C:/amiga-dev
```

All five targets can also compile the game core with
[Bartman's m68k-amiga-elf GCC](https://github.com/BartmanAbyss/vscode-amiga-debug).
Pass its `opt` directory, containing `bin/m68k-amiga-elf-gcc`, with `--gcc-root`:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68040 --gcc-root C:/amiga-gcc/opt --gcc-lto --arithmetic-check
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68060 --gcc-root C:/amiga-gcc/opt --gcc-lto --gcc-profile tools/native/profiles/rtg060-demo-arcs.json.gz --arithmetic-check
python scripts/build_amiga_aga060.py --vbcc-root C:/amiga-dev --gcc-root C:/amiga-gcc/opt --gcc-lto --arithmetic-check
```

This keeps the AmigaOS, allocation, clock and storage-binding modules on vbcc.
It checks 12 shared layout values, converts GCC ELF objects to Amiga Hunk,
and audits those actual linked objects. The core uses integer arithmetic,
explicit 68k word accesses and 020+ unaligned-access support. Each target has
its own GCC cache, such as `build/amiga-rtg040-gcc-obj`. The selected CPU and
RTG/AGA definitions apply to both compilers. Existing guarded geometry,
clipping and span optimizations are shared by the GCC targets.
GCC 15.2.0 requires `-fno-auto-inc-dec`: its byte-copy loop can otherwise
increment a register before reusing it for the destination address. The
target sorting check retains a failing control and complete-record vectors.

The optional `--gcc-profile` dataset uses branch counts collected on the target
with GCC 15.2.0. The build checks source text, headers, compiler options and each
function's control-flow graph before applying them. It retains ordinary game
detail, simulation and audio; the installed Game contains no training code.
Omit this option for the preceding unprofiled GCC build. Changed source or
compiler versions require fresh training, described in
[the profile workflow](tools/native/profiles/README.md).
Use `rtg060-demo-arcs.json.gz` with the current RTG-060 source for the fastest
measured 50 MHz build. The historical `rtg040-demo-arcs.json.gz` belongs to
the earlier source and remains useful as a reference.

The optional `--gcc-lto` compiles the GCC core units as intermediate
objects and optimizes them together in one partition. Only the resulting
machine-code Hunk enters the Amiga linker and arithmetic audit. Compiler
identities include the LTO tools, flags and unit order; AmigaOS/CRT boundaries
and auxiliary checks keep their ordinary compilation. Reproducible LTO assembly
is retired after assembly; the linked Hunk remains the audited input. Both options can be
omitted to reproduce the earlier compiler modes.

Historical 40.22/54.95 FPS measurements used an earlier source, timing workload
and profile. They do not qualify the current typed binaries; see the
[current evidence and limits](docs/amiga-qualification.md) and
[historical performance work](docs/amiga-performance.md).

The script downloads pinned CyberGraphX development headers into ignored build
storage, builds `FA18-RTG-1.0.0`, and creates `build/amiga-rtg/`. That directory also
contains the validated `fa18.adf`, `StartFA18`, `StartDemo`, a `saves` directory
and a concise Amiga-readable `ReadMe`.

For a 68040 accelerator, use the additional `--cpu 68040` build and run
`Execute FA18:StartRTG040` (or `StartDemoRTG040`). It lives beside the 68020+
executable and shares the same ADF and saves. Default RTG and AGA builds use
vbcc `-O3`, `-speed` and bounded inlining, with integer physics and regular Paula audio.
The exact compiler flags are recorded in each object directory's
`build-report.json`. See [measured costs and test limits](docs/amiga-performance.md).
For a 68060 RTG accelerator, use `--cpu 68060` and run `StartRTG060` or
`StartDemoRTG060`; its executable and object cache are separate from RTG-040.

Add `--arithmetic-check` to build the selected target's division and CPU-memory
checks. For the RTG 040 build, run `FA18:FA18-RTG-040-MemoryCheck-1.0.0` on the
Amiga. It checks copies and fills against byte oracles, including returned
pointers, guards, odd alignments and lengths across 64 KB. The check performs
startup allocations; gameplay retains its allocation guard.
With `--gcc-root`, the arithmetic check also builds
`FA18-RTG-040-StorageCheck-1.0.0` to exercise the GCC scalar-access instructions,
including mixed widths, odd addresses, bank endpoints and owner rebinding.

Add `--platform-check` to build `ClockCheck`, `SortCheck`, `RegionCheck`, `VoiceCheck`, `VideoCheck` and `RouteCheck`
for the selected target, for example `FA18-RTG-040-ClockCheck-1.0.0`.
ClockCheck checks timer carry/wrap, the actual callback ABI, packed record
layouts and placement descriptors with sorting flags. SortCheck compares all
24 bytes of independently ordered records at both word alignments. VoiceCheck
checks the scripted sound's native program pointer, pitch/slide and waits. RegionCheck
checks coarse-cell region transitions, HEAD/state spawn eligibility and packed
descriptor collision access. VideoCheck compares
RTG pixel readback or AGA C2P output, palette transitions and repeated
open/close cycles. RouteCheck accepts `ADF SAVES SERVICE_HZ MODE NEXT KEYS`,
using an existing earned pilot log to check mission selection, briefing,
flight entry and Shift+Escape return. Use a separate save directory per case.
Build `--demo-check` for the complete recording check; its arguments are
`ADF SAVES SERVICE_HZ FLIGHT_HZ ASSISTED [CATCHUP]`.

The typed image uses standard tagged structs and scoped vbcc record packing;
compile-time size/offset assertions also run on the actual target compiler.
Only its static data initializer uses `-O1` to avoid a vbcc optimizer crash.
Game code retains `-O3 -speed`; each build report records that exception.

The AGA scripts compile and link for `68040` or `68060`, using vbcc and its
`vasmm68k_mot` assembler. It adds `FA18-AGA-060-1.0.0`, `StartAGA060` and
`StartDemoAGA060` to the same directory without replacing the RTG executable
or its launch scripts. The AGA build needs no CyberGraphX development SDK.

The 040 script adds `FA18-AGA-040-1.0.0`, `StartAGA040` and `StartDemoAGA040`
to that same directory. It has its own 68040 object cache and does not replace
the 060 executable or scripts.

Both AGA builds use Kalms' four-plane converter when a complete base image
contains only indices 0..15. The selection checks every pixel; frames using
more colours retain the converters below. Higher planes are cleared when
changing back to fewer colours, with the same 128,000-byte display pool.

The 060 build's original 32-colour output uses Kalms' dedicated
[`c2p1x1_5_c5_060`](https://github.com/Kalmalyzer/kalms-c2p/blob/main/normal/c2p1x1_5_c5_060.s).
Fog uses his eight-plane
[`c2p1x1_8_c5_040`](https://github.com/Kalmalyzer/kalms-c2p/blob/main/normal/c2p1x1_8_c5_040.s),
which is optimized for both 040 and 060. The upstream `normal/` directory has
no eight-plane routine named `_060`. The public-domain assembly is vendored
at a pinned revision; its notice is included in `Kalms-C2P-ReadMe.txt`.

The 040 build uses
[`c2p1x1_6_c5_040`](https://github.com/Kalmalyzer/kalms-c2p/blob/main/normal/c2p1x1_6_c5_040.s)
for base images requiring more than 16 colours. This converter writes six planes; the sixth is zero for
the original 32-colour indices. It uses the same eight-plane converter for fog,
with both routines assembled for 68040. Display memory stays at 128,000 bytes.

To generate a separate WinUAE configuration from an existing Workbench RTG
profile:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev `
  --winuae-config "C:/path/to/A1200.uae" `
  --winuae-exe "C:/path/to/winuae64.exe"
```

This writes `FA18-A1200.uae` and `Launch-WinUAE.cmd` inside the build directory.

To isolate display and cockpit costs on an Amiga, add `--display-benchmark`
to any of the four build commands. For example:

```text
FA18:FA18-RTG-040-DisplayLayers-1.0.0 FA18:fa18.adf RAM:fa18-test-saves 120 >RAM:display-layers.log
FA18:FA18-AGA-040-DisplayLayers-1.0.0 FA18:fa18.adf RAM:fa18-test-saves 120 >RAM:display-layers-aga.log
```

Use a separate save directory and 60..600 frames. The diagnostic checks timer
completion, cancellation and Ctrl-C, then measures the empty paced loop, fresh
blank transfers, VBlank waits, cached cockpit, cockpit artwork, HUD, forced
cockpit redraw and full game steps. It uses the actual RTG/AGA backend, with
audio output disabled. Cockpit layers use a reached demo pose; they do not
advance flight physics. Only the full-step layer draws new worlds. Its raw
rate and the blank/cached transfer rates are not the normal game's flight FPS.
Run the actual game with `--fps-profile` for fresh-world FPS, or `--profile`
for detailed loop costs. See
[the performance evidence](docs/amiga-performance.md).
The source configuration remains unchanged.

The AGA script accepts the same configuration options, using an existing
working AGA/68060 Workbench profile. It writes `FA18-AGA-060.uae` and
`Launch-WinUAE-AGA060.cmd` alongside the RTG profile and launcher. Install
the correct 060 system libraries in Workbench before using that profile;
changing the CPU selection alone is insufficient for an old 040 installation.

The 040 script uses a working AGA/68040 profile to generate `FA18-AGA-040.uae`
and `Launch-WinUAE-AGA040.cmd`, alongside the existing profiles.

## Run in Workbench or WinUAE

Mount `build/amiga-rtg` as a writable directory drive with an unused device
name, volume name `FA18`, and priority `-128`. Boot Workbench with RTG enabled,
open a Shell and run:

```text
Execute FA18:StartFA18
```

For the recorded demonstration, run `Execute FA18:StartDemo`. `Ctrl-C` exits.
`Launch-WinUAE.cmd` starts the generated WinUAE profile when one was requested.

For AGA, select the AGA chipset and a 68060 CPU in WinUAE, with 2 MiB Chip
RAM and 8 MiB or more Fast RAM. Mount the same directory and run
`Execute FA18:StartAGA060` or `Execute FA18:StartDemoAGA060`. RTG may remain
available for Workbench; the AGA executable opens a native chipset screen.
For 040, select a 68040 CPU and run `Execute FA18:StartAGA040` or
`Execute FA18:StartDemoAGA040`, with the same memory settings. The builds
write separate `fa18-rtg.log`, `fa18-aga040.log` and `fa18-aga060.log` files.

Graphics Options uses `9`, then `2`, to enable distance fog and the altitude
sky. Use `9`, then `1`, to restore the original colours.

Amiga builds display the live game directly, with interpolation disabled.
Flight simulation uses 25 Hz on PAL AGA/040/060 and 30 Hz on NTSC AGA/040/060
or RTG/040/060. Legacy RTG/020 uses
60 Hz. Time-dependent motion, controls, fuel and countdowns use shorter
steps to retain the browser's calibrated gameplay speed. PAL menu/viewport
services and Paula music remain at 50 Hz. Raster checkpoints service music
during long frames. Catch-up retains every pending simulation step and presents
each completed due world immediately; cockpit delta updates remain active.
`--render-hz N` overrides display presentation alone.

There are no interpolation snapshots or copied presentation frames. One
indexed page owner uses about 0.25 MiB Fast RAM, alongside the approximately
1.3 MiB game and 0.48 MiB fog canvas. AGA still reserves 128,000 Chip bytes
for its display buffers; Paula reserves a separate 1 MiB Chip pool.
Performance on a physical accelerator still needs hardware qualification.
Exact reciprocal arithmetic adds 256 KiB of constant CPU data. Original packed
word divisions retain their remainder and overflow behavior. See
[the arithmetic and base-renderer checks](docs/amiga-performance.md).

Converter, screen-swap and game regression checks are recorded in
[the AGA/060 qualification notes](docs/amiga-aga060.md).
The 040 build's checks and WinUAE settings are in
[the AGA/040 qualification notes](docs/amiga-aga040.md).
Current 25/30/50/60 Hz game-speed checks are in [Amiga timing](docs/amiga-timing.md).
The [2026-10-19 regression review](docs/amiga-regression.md) covers ordinary
missions, repeated demo playback, display drivers, input, Paula and saves.
## Performance diagnostics

`--fps-profile --demo --frames 1000` measures fresh-world FPS using the
existing service timestamp, with detailed CPU timers disabled. Normal play
also omits these diagnostic timers and unused outer-loop timing reads.
`--profile --demo --frames 1000` records frontend, Paula-control and hardware
audio-clock costs; its extra EClock reads reduce the measured rate. Display deadlines and actual pixel
transfers are counted separately from simulation and music ticks. A 50/60 Hz
simulation clock does not establish 50/60 drawn images per second on a physical
accelerator. The active-flight line reports complete world images transferred
per second, excluding menu deadlines and repeated HUD-only images. See
[timing and measured limits](https://github.com/retro-foundry/fa18-interceptor-decomp/blob/main/docs/amiga-timing.md).
