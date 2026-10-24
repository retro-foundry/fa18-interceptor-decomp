# Browser build

The browser target compiles the existing C game, renderer, original disk loader
and PCM mixer to WebAssembly. It requires SDL3 built for Emscripten from source (no emsdk port is used; `nix develop` or `nix build .#web` supplies nixpkgs' SDL3 source through `FA18_SDL3_SOURCE_DIR`),
WebGL and Web Audio. It has no CPU interpreter, Amiga chipset emulator, Kickstart
dependency or embedded game disk. This platform build inherits the native
port's original-behavior qualification and remaining complete audio-acceptance
limit; browser execution alone does not establish new whole-game parity.

## Ownership

- `web/shell.html` owns the launcher, ADF drop/chooser, localStorage and canvas
  fitting. Automatic follows the visible viewport, including fullscreen, with
  a minimum 5:4 view. Screen-at-launch and explicit ratios pin the source view.
  Arbitrary wider ratios are bounded by renderer capacity. The viewport controls
  final physical display dimensions and letterboxing. SDL fills that fitted
  canvas, avoiding a second one-pixel border from source-width rounding.
  Raw disks are required.
- `platform/browser.c` reads the shell's automatic aspect and updates SDL's
  final physical display surface at the existing `requestAnimationFrame`
  boundary. It also exposes the original native media validator and suspends
  the frame waiter and AudioContext while the document is hidden.
- `platform/pixel_scale.c` shares ZXSC-style nearest supersampling and filtered
  mip resampling with desktop, preserving the original source pixel aspect.
- `main.c` retains the existing synchronous loop with Asyncify. Browser waits
  replace desktop presentation deadlines. The fixed 60 Hz service clock, 50 Hz
  original callbacks/PCM and calibrated flight cadence keep their owners.
- Browser builds route plain Escape through the original modified-Escape
  return command and display one Escape help line in the main menu. Desktop
  key handling and the original two help lines stay unchanged.
- `menu/files.c` notifies browser persistence only after the original save-file
  close succeeds. Both C1643A menu writes and postflight create/close use this
  boundary. Desktop return values and disk-overlay semantics remain unchanged.
- `scripts/build_web.py` uses a separate `build/web-cmake` cache and copies the
  HTML, JavaScript, WASM, AudioWorklet module and supplied logo to `build/web`.
  Generated atmosphere tables use the same generator through Node and NODERAWFS
  during cross-compilation.

The runtime retains the original 32 MiB fixed SDL arena, upfront presentation
snapshots, source texture capacity and gameplay heap guard. The game image
retains 256 source rows and the original pixel aspect. The output surface
follows visible physical display pixels, including devicePixelRatio and
visual-viewport zoom, so the shared resampler performs the final scaling.
Automatic resizes also update the source width through the existing
`native_extended_width` and `native_extended_draw` owners. Source textures and
mip capacities remain allocated upfront: at least 1536 columns, or the initial
source width if larger. A resize exceeding that reservation reports the existing
capacity error; it requires restarting at the larger aspect. Screen/explicit
choices retain their source view through resizing and fullscreen. See
[pixel scaling](pixel-scaling.md) for the technique and storage limits.

The pilot log is stored as base64 under `fa18-interceptor:pilot-config`. The
encoding preserves all 78 bytes. Startup restores it into `/save/config` before
the native loader runs. Completed original save operations synchronously update
localStorage, so a live reload requires no page-exit flush. The ADF remains only
in `/data/fa18.adf` in the tab's memory filesystem. Invalid storage, unsupported
media and runtime errors are visible on the launcher; no replacement game,
guessed media or substituted gameplay is used.

Audible browser PCM uses `platform/browser_pcm.c` and
`web/fa18-pcm-worklet.js`. The launcher creates the AudioContext in the Start
button gesture; native startup loads the worklet before gameplay. Its device
thread consumes timestamped original PAL blocks independently of rendering.
A fixed 80 ms source-clock offset accommodates PAL publication on the 60 Hz
service loop. Preallocated transfer buffers and an upfront device ring avoid
PCM-buffer allocation in the rendering callback. Only frames whose actual
device deadlines have passed are retired after a long main-thread stall;
normal catch-up bursts retain every playable sample. Desktop SDL playback,
original audio sequencing and full WAV capture keep their existing behavior.
HTTPS or localhost is required; cross-origin isolation is not required.
See the [smoke and audio correction](smoke-and-browser-audio.md) for source
scope and focused device-thread continuity checks at both sample rates.

Switching tabs or minimizing the browser explicitly pauses game service,
rendering and audio. Returning resumes the preserved game and queued PCM;
hidden time does not become simulation catch-up debt. The browser frame waiter
reports AudioContext time to `main.c`, which uses it as the monotonic elapsed
counter for fixed stepping, retaining PAL/flight phases and interpolation
history. The simulation and PCM follow the same suspendable clock, including
hardware refill immediately after resume, preserving the existing PCM timestamp offset.
Superseded visibility transitions are coalesced before touching the device.
This is browser lifecycle policy; original game routines and desktop behavior
are unchanged.

## Focused validation

`tools/native/check_web_visibility.py --browser <chromium-executable>` checks
flight and menu suspension with the real WASM game and AudioWorklet. Headless
Chrome keeps tabs visible, so this fixture injects Page Visibility events. It
verifies a frozen canvas, unchanged submitted PCM and AudioContext time during
each 2.2-second pause, normal-speed resumption, and six rapid opposing switches
without additional missed/late PCM. `--audio-rate 44100` checks the other
supported device rate; `--base <launcher-url>` checks a deployed build.
Both device rates passed on 2026-10-19 with zero missed/late frames and page
errors. The desktop executable rebuilt and the focused fixed-step check passed.

`tools/native/check_web_demo_entry.py --browser <chromium-executable>` checks
normal title/credits/menu entry into the demonstration with fog enabled, without
the `--demo` shortcut. It verifies entry into recorded flight, audible sample
production, zero page errors and no project gameplay heap violations. `--fog off` checks
original colours; `--base <launcher-url>` checks an already deployed build.
The title-to-flight transition's SDL requests are reported separately within
the existing fixed arena; this check does not assert zero SDL pool growth.
This covers the startup plane-table alias described in
[the presentation notes](widescreen.md#fog-during-opening-demo-messages).
Add `--mode free-flight --location 0 --aircraft 1` to exercise the unlisted
location through its actual location and aircraft prompts. Locations 1 through
4 and aircraft 2 can also be selected. The
[timing notes](timing.md#free-flight-initialization-and-secret-location-0) record
the original initialization path and focused native checks.

`tools/native/check_web.py` runs a real Chromium browser with local media and a
fresh browser context. It checks drop and file-picker import, invalid suffix and
damaged disk rejection, visible worklet-load/device failure reporting,
screen-selected ratios in narrow and portrait launch tabs, portrait and one-pixel viewport resizes, centred CSS placement with a physical-pixel drawing
buffer, browser fullscreen, live SDL keyboard events, active Web
Audio with nonzero original PCM, and a bounded demo's allocation report. It also
uses Space, callsign typing, Backspace and Return through SDL to save `PILOT`,
checks all 78 bytes in localStorage, reloads during live execution, verifies the
same saved bytes return and the ADF does not, and rejects a damaged stored log.
WebGL texture uploads independently verify the actual scene's width and 256
rows. Display cases include the six common ratios, exact 43:18, 5:4 and the
renderer's lower/upper aspect limits. Drawing-buffer checks cover
tab resizing, high-DPI display scaling, zoom and fullscreen while the original
source upload dimensions remain unchanged.

Native regression checks cover fixed stepping, fullscreen, widescreen geometry
and the original frontend's exact settled pixels/save bytes. These focused
checks are separate from a full original-emulator campaign or full audio parity.

Validation on 2026-10-12 passed the browser check and the focused native frontend,
fullscreen, fixed-step and widescreen checks. The browser demo reported no SDL
gameplay pool requests, arena failures or project gameplay heap violations.
Its 32 MiB SDL arena used 1,216,536 bytes, with the same peak; presentation and
widescreen storage remained allocated upfront. Cross-compiled and Windows-native
atmosphere generation produced identical source-table hashes. The framework's
explicitly selected `build_web` wrapper also completed successfully. Browser
reports/screenshots and failing cases remain under ignored `build/web-check`.
