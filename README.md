# F/A-18 Interceptor native C port

This repository contains the playable native C port of the 1988 Amiga game.
It was extracted from the reconstruction repository at commit
`ffcd1e6300724fcb20d186f67eeead4bd5c37f43` on 2026-10-10. The runtime uses SDL3
and original disk assets. It builds without the decompilation framework,
Musashi, an Amiga emulator, Kickstart, translated CPU routines or captured RAM.

The reconstructed game from PR #6 is the common core. Desktop and browser
play default to the **enhanced** profile: 60 Hz physics, interpolated images,
widescreen, gamepads/flight sticks, optional fog and the existing browser controls.
Use `--profile vanilla` for the original flight cadence, 4:3 presentation,
keyboard/mouse input and original graphics. Vanilla allocates no interpolation
or widescreen storage and disables demo assistance and native graphics options.
`--profile enhanced` selects the default explicitly; its individual options
remain available. Contradictory vanilla options are rejected.

The [integration record](docs/enhancement-layer.md) describes the typed-state
boundary and current checks. Earlier mission and performance reports below
retain their recorded revisions; they do not qualify the newly merged core.
The [mission regression repair](docs/mission-regression.md) records the fixes
and successful complete flights for all six missions at both 50 and 60 Hz,
including saves, callbacks, playable replay and next-mission selection.
The [mission-menu label repair](docs/mission-menu-labels.md) restores the
unlocked F2–F6 labels while preserving mission selection and saved progress.
The [menu and launch-audio follow-up](docs/menu-and-launch-audio.md) fixes the
completed-pilot return prompt and restores the original missile launch voice.

The recommended way to build on Linux is the nix flake, which supplies the
compiler, CMake, Emscripten and SDL3 (see [Building with nix](#building-with-nix)).
Without nix you need CMake, a C11 compiler, Git, Python 3.10 or newer and SDL3
3.2 or newer. SDL3 is never downloaded: an installed copy is found automatically,
otherwise set `FA18_SDL3_SOURCE_DIR` (CMake or environment variable) to an SDL3
source tree. Windows supports MSVC directly through Visual Studio, or the optional
LLVM build script below.

Place your supported game disk at `local/media/fa18.adf`, or pass `--adf FILE`
when launching. Game media, captures, saves and build products are local and
ignored by Git; the disk is not distributed in this repository.
The original `FA-18 Interceptor (1988)(Electronic Arts).adf` is supported,
along with A-Ha, `[cr]`, `[cr][a]`, four MAAD images, three MAAD/ACU images,
MWB/Ikari, Spanish UA/Anybody, UA `[a2]` and UA/Mighty. The port recognizes
their original or renamed executable and checks its SHA-256 and the 19 fixed
game resources before starting. The two damaged UA `[a]` and `[a3]` images
are rejected; AGA fixes and archive/overdump images are outside this set.

Build and launch from the repository root. On Linux with nix:

```sh
nix build .#native
result/bin/fa18_native --adf local/media/fa18.adf
```

For Visual Studio 2022, install the Desktop development with C++ workload and
CMake 3.21 or newer. From this repository's root, generate and build the Win32
solution with MSVC:

```powershell
cmake --preset windows-msvc-win32
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
```

If SDL3 is not installed, add `-DFA18_SDL3_SOURCE_DIR=C:/dependencies/SDL3`
to the configure command. Open `build/native-vs32-msvc/fa18_interceptor.sln`
in Visual Studio, select **Win32** and **Debug** or **Release**, and set
`fa18_native` as the startup project. F5 uses the repository root as its working
directory, so it finds `local/media/fa18.adf`. Executables are under
`build/native-vs32-msvc/native/Debug` and `native/Release`.
An older x64 solution in `build/native-cmake` cannot be retargeted in place;
open the new Win32 solution. No LLVM toolset is needed for this route.

MSVC 19.44 Win32 Debug and Release were checked on 2026-10-29. Each matched
the validated desktop executable's normalized aircraft records and rendered
image after 1,750 demo ticks at both 50 and 60 Hz. The diagnostic-image,
region-dispatch and voice-program tests also passed under MSVC Debug.

For the optional LLVM script on Windows, or on Linux without nix:

```powershell
python scripts/build_native.py
build/native/fa18_native.exe --adf local/media/fa18.adf
```
(`build/native/fa18_native` on Linux.)

Add `--demo` to start directly in the disk's recorded flight demonstration,
skipping the title, menu pause and demo introduction:

```powershell
build/native/fa18_native.exe --adf local/media/fa18.adf --demo
```

If SDL3 is not installed, select an existing SDL3 source tree explicitly:

```powershell
python scripts/build_native.py --sdl3-source-dir C:/dependencies/SDL3
```

The typed source layouts require 32-bit pointers. On Windows the script uses
LLVM `clang-cl`, Ninja and Visual Studio's x86 C++ tools/SDK in
`build/native32-cmake`; install those tools and put clang-cl on PATH.
An existing 64-bit build cache cannot be reused. Linux uses `-m32` in
`build/linux32-cmake` and needs a 32-bit libc and SDL3. Emscripten is already
32-bit. The dependency path is recorded in the CMake cache. The build never
downloads SDL3 automatically.

This uses the existing menu selection and scene/recorder setup, with all
resources allocated before gameplay. The demo keeps its normal flight cadence.

Desktop demo playback interpolates offline original-tick poses at the current
fine simulation time for the player, missile and enemy. Ordinary gameplay runs
its own simulation; there is no second 7 Hz model.
Use `--simulation-hz original|50|60|x7` to select the calibrated original
~7.2 Hz flight cadence, 50 Hz, 60 Hz, or the diagnostic source multiple. This
option selects fixed wall-clock timing automatically, including headless runs.
The original choice runs unscaled flight calculations through the existing
cadence owner; menus and audio retain their 50 Hz services and demo corrections
are unused. Use
`--demo-corrections off` for an unassisted diagnostic. The default remains
60 Hz with interpolation. Use `--interpolation off` to display the latest
simulation pose without blending; `--interpolation on` restores the default.
See [demo playback and full desktop checks](docs/demo-playback.md).
See [HUD tracking and closing-speed qualification](docs/hud-tracking.md) for
seeker and weapon-cue behavior at the fine update rate.

Before PR #6, all six ordinary missions completed at 50 and 60 Hz through takeoff,
objectives, landing, save, menu return and cold Next Mission selection, with
demo corrections disabled. The [desktop mission report](docs/desktop-missions.md)
includes the reproducible regression commands and the qualified keyboard routes.
Browser checks before PR #6 of the four missions after escort also completed landing,
save/reload and Next Mission with exact native RAM/save agreement; see the
[recorded browser mission evidence](tools/native/fixtures/browser-missions-60-2026-10-22/browser-qualification.json).
The [missile timestep checks](docs/missile-retiming.md) separately compare
uncorrected missile physics against the calibrated original model.

## Gamepads and flight sticks

Xbox-compatible gamepads and USB flight sticks are detected automatically.
See [controller controls and configuration](docs/controllers.md) for analog
flight, the View modifier, button mappings and the optional input overlay.
The top-right joystick button opens controller setup and the
[gamepad SVG diagram](web/gamepad-controls.svg), before starting or during play.
Use `--no-gamepad` to disable controller input.
The browser controller overlay includes flight-stick/HOTAS setup with learned axes,
analog throttle, independent USB throttle selection, saved device layouts and
[stick](web/flightstick-controls.svg) / [HOTAS](web/hotas-controls.svg) diagrams.
Spare buttons and hat directions can activate all nine modifier functions
directly through **Direct actions — no modifier** in the browser setup.
The overlay pauses the game and audio, including in fullscreen. **Apply and
resume** activates the new bindings; **Cancel** keeps the previous setup.

## Amiga RTG and AGA builds

See [README-AMIGA.md](README-AMIGA.md) for requirements, preparing a supported
game ADF, building, Workbench/WinUAE setup and controls.

The AmigaOS backend runs the same native game core on a 68020 or faster CPU,
with Picasso96/CyberGraphX graphics and ordinary four-channel Paula audio via
`audio.device`. No FPU or AHI is required. Flight and rendering use integers
and fixed point. Hardware builds exclude the desktop PCM filter and reject
software 64-bit arithmetic references in game objects. Host tools generate
atmosphere and simulation lookup tables before cross-compilation; see
[the arithmetic checks](docs/amiga-performance.md).

Install vbcc's `m68k-amigaos` target, the AmigaOS 3.x NDK, a host Clang compiler
and Python's `lhafile` package. Set `VBCC` or pass `--vbcc-root`. The build
downloads pinned CyberGraphX SDK headers into ignored build storage:

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68040
python scripts/build_amiga_aga040.py --vbcc-root C:/amiga-dev
python scripts/build_amiga_aga060.py --vbcc-root C:/amiga-dev
```

For the GCC core option on RTG-040, keep vbcc/NDK installed and add the prefix
from [Bartman's m68k-amiga-elf toolchain](https://github.com/BartmanAbyss/vscode-amiga-debug):

```powershell
python scripts/build_amiga_rtg.py --vbcc-root C:/amiga-dev --cpu 68040 --gcc-root C:/amiga-gcc/opt --gcc-profile tools/native/profiles/rtg040-demo-arcs.json.gz --gcc-lto --benchmark --arithmetic-check
```

AmigaOS, allocation, clock and storage-binding code retains vbcc. The build
checks shared layouts, converts the GCC core objects to Hunk before the
arithmetic audit, and records both compilers' flags and identities. This
option currently targets RTG/68040. See [performance evidence](docs/amiga-performance.md).

The optional checked profile uses real target branch counts for GCC 15.2.0.
It verifies source/header text and current compiler control-flow records before
applying the counts; no instrumentation remains in the game. See
[collecting a fresh profile](tools/native/profiles/README.md) after source changes.
The optional `--gcc-lto` optimizes all GCC core units together, then converts
the resulting machine code to Hunk for the same arithmetic and Fast RAM
audits. AmigaOS/CRT boundaries and auxiliary checks retain their own compilers.

The AGA script adds `FA18-AGA-060-1.0.0` beside `FA18-RTG-1.0.0` in the same
`build/amiga-rtg` directory. Run `Execute FA18:StartAGA060` or
`Execute FA18:StartDemoAGA060` on AGA with a 68060, 2 MiB Chip and at least
16 MiB Fast RAM. It uses the Kalms 060 five-plane C2P for original colours
and the Kalms 040/060 eight-plane C2P for fog. Two display buffers reserve
128,000 Chip bytes in addition to Paula's 1 MiB pool. The renderer, assets,
saves and live presentation are shared with RTG; only AGA performs
the final chunky-to-planar conversion. See the Amiga readme for details.

The 040 script adds `FA18-AGA-040-1.0.0` to the same directory. Run
`Execute FA18:StartAGA040` or `Execute FA18:StartDemoAGA040` on AGA/68040.
It uses Kalms' 040 six-plane converter for original colours and eight-plane
converter for fog, with the same display buffers, memory requirements and
Paula audio as the 060 build.

Mount `build/amiga-rtg` as a writable directory drive with volume **FA18** and
an unused device name, priority -128. Boot an existing AmigaOS 3.0+ Workbench
with RTG enabled. In its Shell, run `Execute FA18:StartFA18`, or
`Execute FA18:StartDemo`. The executable, supported local ADF, scripts, saves
and log live in that folder. Ctrl-C exits. Output is an exact 320x200, 8-bit
RTG mode with 256 palette entries. Graphics Options (9, then 2) enables the
same indexed distance fog and altitude sky as the desktop port, within the
original viewport. World, HUD and menus draw into indexed RTG pages; screen
bitplanes and per-frame bitmap conversion are bypassed. Fog is applied during
the world raster, with one world draw per image. Original ILBM panel images are
decoded into indexed sprites at startup. Cockpit
artwork and instruments keep their original colours and one pixel per pixel.
There is no bitmap scaling or expanded view. Amiga interpolation is disabled;
the live indexed pages are displayed directly. All Amiga builds target full
display cadence: 50 Hz PAL AGA or 60 Hz NTSC AGA, and 60 Hz RTG by default.
For a 50 Hz RTG screen mode use `--display-hz 50`. Choose the RTG-020 build
for a modern RTG accelerator. Time-scaled steps preserve travel speed,
controls and countdowns; menu/viewport and Paula owners retain 50 Hz.
`--render-hz N` overrides display presentation alone.

To prepare a separate WinUAE configuration from a working Workbench/RTG
profile, add `--winuae-config PATH`. Add `--winuae-exe PATH` to generate
`Launch-WinUAE.cmd`. The source profile is copied and an unused directory
device added; the existing OS disk and other settings are retained. Source and
derived configuration hashes are recorded in the build report. The derived
profile resizes the host RTG window to its screen and disables filtering and
scaling. These files contain local absolute paths; regenerate them after
relocating the checkout.

The optional `--cpu 68040` RTG build adds `FA18-RTG-040-1.0.0`,
`StartRTG040` and `StartDemoRTG040` to the same directory. Its CPU-specific
code generation and bounded speed optimizations are documented with measured
results in [Amiga performance](docs/amiga-performance.md).

The fixed game allocation is about 1.3 MiB Fast RAM, plus the executable,
assets, C runtime and OS. There are no Amiga presentation snapshots. The
fog canvas reserves about 0.51 MiB Fast RAM at startup for the exact 320x200
indexed buffers and renderer scratch; desktop RGB conversion and maximum-width
storage are omitted. One indexed page/material owner reserves another 0.25 MiB
for the live game. Available memory is
checked at startup.
Paula reserves 1 MiB Chip RAM for eight bounded DMA sample buffers.
No project heap allocations occur during the game loop. Fast RAM and
DMA-visible Chip RAM have separate owners; `--no-audio` explicitly disables
sound for diagnostics. `--headless --frames N --data-out FILE` provides a
bounded native-state check without opening a screen. WinUAE qualification
does not establish performance on a physical accelerator. The supplied A1200
profile with 16 MiB Fast RAM measured about 55 fps with fog and 60 fps without
fog in an earlier interpolated bounded demo, retaining about 6 MB free Fast
RAM. Those historical figures do not qualify the current live presentation
path or physical hardware speed.

## Building with nix

`flake.nix` pins the toolchain and SDL3 through `flake.lock`, so a build does not
depend on host packages. Enable flakes (`experimental-features = nix-command flakes`)
and run from this directory:

```sh
nix build .#native        # result/bin/fa18_native
nix build .#web           # result/fa18.html, fa18.js, fa18.wasm, retro-foundry.png
nix build .#sdl3-emscripten
nix develop               # shell with cmake, ninja, gcc, node, emscripten, SDL3, Python + Playwright
```

With [direnv](https://direnv.net/), `direnv allow` loads the same shell
automatically through `.envrc`.

- **Native:** `packages.native` links the dynamic `libSDL3.so.0` and is patched to
  use the 32-bit system loader (`/lib/ld-linux.so.2`)
  with no rpath. The 32-bit binary runs on non-nix Linux hosts with a 32-bit libc and SDL3 installed.
  It still needs a glibc at least as new as nixpkgs' (currently 2.43 symbols).
  SDL loads the X11/Wayland/audio libraries from the host at run time.
- **Browser:** `sdl3-emscripten.nix` compiles nixpkgs' SDL3 source for Emscripten
  once, as its own package. `packages.web` links it through `SDL3_DIR`, so game
  changes do not rebuild SDL3.
- **Dev shell:** it sets `FA18_SDL3_SOURCE_DIR` to nixpkgs' SDL3 source and
  `EM_CACHE` to `build/emscripten-cache`. Inside it, `python scripts/build_native.py`,
  `python scripts/build_web.py` and the CMake test commands below work as on any
  host, building incrementally in `build/` instead of the nix sandbox.
- Flakes only see files known to git; `git add` new source files before
  `nix build`. Run `nix flake update` to move the nixpkgs pin.

## Browser build

With nix, build and serve:

```console
nix build .#web
python -m http.server 8000 --directory result
```

Without the flake's package, run `python scripts/build_web.py` inside
`nix develop`, or with an activated Emscripten SDK, Ninja and `FA18_SDL3_SOURCE_DIR`
set to an SDL3 source tree, and serve `build/web` instead.

Open `http://localhost:8000/fa18.html`, drop your supported `.adf` (or use
**Choose ADF**), then press **Start Game**. The launcher validates the disk with
the same OFS reader and executable SHA-256 gate as the native port. The disk
remains in memory for this tab and is never uploaded or included in the build.
The deployable output (`result/` or `build/web/`) is `fa18.html`, `fa18.js`,
`fa18.wasm`, `fa18-pcm-worklet.js` and `retro-foundry.png`; serve them together
over HTTPS (or localhost for development). The launcher displays the
supplied Retro Foundry logo, and the page keeps Discord and Patreon links in
the top-right corner. No special isolation headers or
server backend are required. ADF ZIPs are not accepted.

Both desktop and web use [ZXSC-style pixel resampling](docs/pixel-scaling.md):
nearest supersampling followed by mip filtering, with exact nearest copies
when displayed pixel dimensions are integral. This preserves sharp pixel
interiors while fitting non-square source pixels to modern displays.

The browser's automatic widescreen view follows the visible browser window and
fullscreen, without using monitor dimensions. **Display aspect** can instead select
the reported screen or a fixed ratio; the choice is saved in this browser.
Arbitrary window/screen ratios beyond 48:9 remain supported within the reserved
renderer capacity. Screen and explicit ratios stay fixed for the session;
automatic updates the source field of view when the viewport changes. The
original pixel aspect remains fixed. Resizing, zooming and fullscreen fit the
canvas into the visible tab with centred letterboxing where needed and
render the final image at physical display resolution, including high DPI.
Browser animation frames pace presentation; native fixed service, flight
cadence and PAL audio clocks retain their existing ownership.
F11, F12 or Alt+Enter toggles game fullscreen. Browser play uses plain
**Esc** to return from flight to the main menu; other keyboard and mouse input
remains available. Audio starts from the **Start Game** button gesture.

Completed in-game pilot saves store the exact original 78-byte `config` log
in `localStorage` under `fa18-interceptor:pilot-config`. Opening the page restores
it before game startup, including callsign, mission availability and progress.
This is the original game's pilot save/load, rather than an emulator snapshot.
Storage is scoped to the page's origin; clearing browser site data removes the
save. Private browsing can also discard it. Storage failures and invalid saved
lengths are shown on the launcher.

From the main menu, press **9** for **Graphics
Options**, then **1** for fog off or **2** for fog on; **Esc** returns to the
main menu. Fog defaults to off. The choice applies to the next flight frame
and is stored separately from the original pilot log under
`fa18-interceptor:graphics` in `localStorage`.

For focused browser validation, run inside `nix develop` (Playwright and its
Chromium are provided), after `python scripts/build_web.py`:

```console
python tools/native/check_web.py
```

Outside nix, install them first with `python -m pip install playwright` and
`python -m playwright install chromium`.

The check serves the build on a temporary local port and exercises dropped and
chosen ADFs, invalid disks, all six ratios, portrait/tiny resizes, real keyboard
input, audio, allocation guards, original callsign editing and exact localStorage
save/load across a live page reload. `--browser PATH` uses an existing Chromium.
See [browser implementation and validation](docs/browser.md).

Press **F12** (or **F11**) to toggle desktop fullscreen and return to the window.
Fullscreen uses the current monitor resolution and refresh rate. Returning to
windowed mode restores the previous window size and position. Holding the key
does not repeatedly toggle, and the shortcut is kept out of game input.

Window play uses fixed 60 Hz flight simulation and automatically draws interpolated
aircraft and camera poses at the refresh rate of the monitor containing the
window. A 120 Hz monitor therefore targets 120 images per second without any
configuration, and moving between monitors updates presentation pacing.
Each physics step scales the original increments to 1/60 second, retaining
fractional motion. Travel agrees with elapsed time and displayed knots:
at a constant 600 knots, one nautical mile takes six seconds. PAL callbacks
and audio remain at 50 Hz; additional images interpolate the 60 Hz poses.
`--render-hz N` overrides automatic selection; `--render-hz 0` requests
uncapped output. `--interpolation off` disables pose blending while retaining
the selected simulation and presentation rates and the widescreen view.
All pose snapshots and renderer work storage are allocated
before gameplay starts. If the display reports no refresh rate, output uses 60 Hz.
Headless diagnostics retain original tick stepping; `--timing fixed` exercises
the independent presentation path deterministically. `--timing original`
retains the previous uncalibrated diagnostic path (including its faster flight).
Normal play needs no timing configuration. See
[timing policy and validation](docs/timing.md).

Window play defaults to the aspect ratio of the monitor containing the window,
and follows it when moved between monitors. Flight views show additional scenery
at the sides and above, using the full display height. External views also expose
scenery below. The original artwork's 10:11 pixel aspect controls display scaling;
the cockpit stays anchored at the bottom and menus remain centred.
When a view turns the cockpit sideways, its panel and HUD continue into the
added columns instead of being clipped at the old 320-pixel boundary.
Extended presentation reveals scenery outside the cockpit's rounded upper
corners. The cockpit uses only its original bitmap, without added side panels.
The instrument artwork keeps its original size and follows view panning and
vertical cockpit movement. Original-aspect output retains the Amiga bitmap.
The extended HUD leaves scenery visible beside a shifted cockpit, omitting
the original renderer's rectangular side filler.
Use `--aspect 16:9` (or another `W:H`) to select a ratio, `--aspect auto` to follow
the window dimensions, or `--aspect original` for the original 320x256 output.
Use `--aspect amiga` for that same 320x256 raster displayed at **4:3**, with
16:15 pixel aspect and letterboxing when the window is resized. This preserves
the original bitmap and viewport; `--aspect 4:3` instead requests an expanded
view. For example:

```console
build/native/fa18_native.exe --simulation-hz original --aspect amiga --interpolation off
build/native/fa18_native.exe --simulation-hz 50 --aspect amiga
build/native/fa18_native.exe --simulation-hz 60 --aspect amiga
```

The defaults remain 60 Hz simulation with interpolation and monitor-aspect output.
Arbitrary widescreen ratios are supported, including 16:10, 16:9, 21:9,
43:18, 64:27, 32:10, 32:9, 48:9, 6:1 and 64:9. The exact monitor ratio controls
presentation; even source-pixel rounding does not add fullscreen bars.
Raster/texture capacity errors are reported explicitly; ratios are never
silently clamped. See [display limits](docs/widescreen.md).
The game retains its original 320x200 bitmaps and Amiga drawing routines;
the expanded view is composed separately by the host renderer.
All widescreen output and SDL texture capacity are reserved at startup.
Terrain, horizon and original model draw streams use one continuous image
plane, with one world scene and no model tiles. The original cockpit overlays
that scene in isolated presentation storage allocated before gameplay.
Headless runs default to the original aspect; `--presentation-ppm PATH` captures
the displayed image separately from the original-state `--ppm` diagnostic.
See [widescreen behavior and qualification](docs/widescreen.md).

Extended window views can enable an altitude-sensitive sky and distance fog
through **Graphics Options**. Ordered dithering and sun-direction colouring are temporarily
disabled; sky and fog use the nearest palette colour without a pixel pattern.
Cockpit instruments keep their original colours. Fog is off by default;
`--atmosphere on|off` overrides the saved choice at startup. Original-aspect diagnostics retain
the original bitmap. The atmosphere renderer uses integer indexed pixels and
includes portable eight-plane C2P and AGA palette adapters for the later Amiga
port. See [atmosphere design, allocation and focused validation](docs/atmosphere.md).

## Building and testing with CMake

`scripts/build_native.py` builds Release with CMake. Use `--debug` for a
separate debug cache/output and `--lockstep` for the indexed original-recording
peer. On Windows it selects `build/native32-cmake`; Linux uses
`build/linux32-cmake` (or `build/linux32-cmake-clang` with `--clang`).

To enable focused local checks, configure that existing cache with
`-DBUILD_TESTING=ON`, build the relevant test targets, then select their CTests.
For example, the restoration checks are `fa18_native_enhanced_state_50`,
`fa18_native_enhanced_state_60`, `fa18_native_gamepad` and
`fa18_native_sdl_gamepad`. The game-state checks require a supported local ADF.

Without nix, install a compiler, CMake, Ninja, Python 3 and SDL3 3.2 or newer.
If your distribution has no SDL3 package, build it from a source tree through
`FA18_SDL3_SOURCE_DIR`; on Ubuntu its backends need:

```sh
sudo apt-get install build-essential cmake ninja-build git pkg-config python3 \
  libasound2-dev libpulse-dev libx11-dev libxext-dev libxrandr-dev \
  libxcursor-dev libxfixes-dev libxi-dev libxss-dev libwayland-dev \
  libxkbcommon-dev libegl1-mesa-dev libgl1-mesa-dev libdbus-1-dev libudev-dev
```

The Linux executable is `build/native/fa18_native` (no `.exe` suffix). It
requires a working X11 or Wayland desktop and an audio backend for normal play.

Linux CI builds Release and Debug and uploads a compressed executable with its
execute permission preserved. Without a local game disk, CI runs the
disk-independent pacing, clock, preallocation, widescreen geometry and artifact checks.
Tests run from the repository root. Media-dependent checks are registered when
the local disk is present. Replay checks additionally require their original
control files under `captures/native`; these files remain local. Native tests
and their earned pilot/input fixtures are included. Component RAM is temporary;
large original-comparison export fixtures remain available outside default CTests.
Comparisons executing the
original instructions remain in the reconstruction repository.

Sources live in `src/`, grouped by game system: flight, world, rendering,
cockpit, menus, input, audio, math and assets. The main loop and shared state
live in `src/game`; host facilities in `src/platform`; recording and diagnostic
output in `src/diagnostics`. See [source ownership](src/README.md).
Startup allocates the game, renderer, audio,
input and SDL pools; gameplay allocation guards remain enabled. The existing
4 GiB artifact cleanup hooks and 512 MiB diagnostic limits remain in force.

Complete original/native sound acceptance remains open; named-state cleanup is
a separate step. The original game source, disk behavior and recorded
comparisons remain authoritative.
