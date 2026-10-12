# Browser build

The browser target compiles the existing C game, renderer, original disk loader
and PCM mixer to WebAssembly. It requires Emscripten's SDL2 browser backend,
WebGL and Web Audio. It has no CPU interpreter, Amiga chipset emulator, Kickstart
dependency or embedded game disk. This platform build inherits the native
port's original-behavior qualification and remaining complete audio-acceptance
limit; browser execution alone does not establish new whole-game parity.

## Ownership

- `web/shell.html` owns the launcher, ADF drop/chooser, localStorage and canvas
  fitting. Its six aspect ratios and nearest-ratio sizing are copied from the
  supplied Perfect Dark browser example. Raw disks are required.
- `platform/browser.c` bridges the fitted canvas to SDL, waits for the browser's
  `requestAnimationFrame` and exposes the original native media validator.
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
  HTML, JavaScript, WASM and the supplied logo to `build/web`. Generated atmosphere tables are produced
  by the same generator through Node and NODERAWFS during cross-compilation.

The runtime retains the original 32 MiB fixed SDL arena, upfront presentation
snapshots, output/texture capacity and gameplay heap guard. Browser backing
dimensions follow fitted CSS pixels; the game still renders through its existing
low-resolution indexed presentation, including its 10:11 pixel aspect.

The pilot log is stored as base64 under `fa18-interceptor:pilot-config`. The
encoding preserves all 78 bytes. Startup restores it into `/save/config` before
the native loader runs. Completed original save operations synchronously update
localStorage, so a live reload requires no page-exit flush. The ADF remains only
in `/data/fa18.adf` in the tab's memory filesystem. Invalid storage, unsupported
media and runtime errors are visible on the launcher; no replacement game,
guessed media or substituted gameplay is used.

## Focused validation

`tools/native/check_web.py` runs a real Chromium browser with local media and a
fresh browser context. It checks drop and file-picker import, invalid suffix and
damaged disk rejection, six aspect ratios, portrait and one-pixel viewport
resizes, centred CSS/backing dimensions, browser fullscreen, live SDL keyboard events, active Web
Audio with nonzero original PCM, and a bounded demo's allocation report. It also
uses Space, callsign typing, Backspace and Return through SDL to save `PILOT`,
checks all 78 bytes in localStorage, reloads during live execution, verifies the
same saved bytes return and the ADF does not, and rejects a damaged stored log.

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
