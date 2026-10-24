# Pixel scaling on desktop and web

The shared SDL presentation path adapts the nearest supersampling and mip
filtering in [ZXSC](https://github.com/binaryfoundry/zxsc/blob/65e20bcdba14ad5550caa31ed0d8a10abc84e42e/src/speccy/Render.cpp),
observed at commit `65e20bcdba14ad5550caa31ed0d8a10abc84e42e`.
See the [upstream MIT notice](third-party/zxsc-LICENSE.txt).
This changes presentation only: the native indexed image, palettes, original
cockpit pixel aspect, widescreen geometry, simulation and audio stay with their
existing owners.

## Resampling

`platform/pixel_scale.c` reserves an integer nearest-neighbour enlargement and
a box-filtered mip chain before gameplay. The preferred factor is ZXSC's 12.
The factor is halved when needed to meet the renderer's maximum texture size
or the explicit storage budget: 256 MiB of GPU texture storage, or 16 MiB for
software-renderer pixels inside the existing 32 MiB SDL arena. Unsupported
resources fail visibly; no alternate game renderer is substituted.

The displayed pixel footprint selects two adjacent mip levels. Linear texture
sampling and an alpha-weighted second copy implement trilinear resampling on
SDL backends, including WebGL and Direct3D 11. Blend weights have 8-bit precision.
When both displayed source-pixel dimensions are integral, a direct nearest copy
preserves every pixel exactly, including non-square 10:11 cockpit pixels.
Above the supersampling resolution, magnification uses nearest sampling as in
ZXSC. Fractional scales filter boundaries without the full-source-pixel blur
of ordinary bilinear upscaling.

Mip levels with integral source-pixel widths (12, 6, 3) can be reproduced
exactly from the source using nearest sampling. Each frame starts at the
largest needed integral level, then generates only the lower levels needed
for its display footprint. It does not redraw the full large chain every frame.
Unused reserved width is filled from the real rightmost source pixel so mip
filtering cannot pull black or stale columns into the cropped game view.
Zero-weight second copies are omitted. Every target and render path is warmed
before the gameplay memory lock. A one-pixel readback completes GPU
initialization before the gameplay/audio clocks start; flushing only SDL commands can leave that work in flight.

## Browser output

The automatic source field of view follows the visible browser viewport,
with 256 source rows and the original pixel aspect. This automatic mode uses
`visualViewport`/`innerWidth`/`innerHeight`, without reading monitor dimensions.
It follows the same window-based sizing used by the Stunt Car browser shell;
including fullscreen transitions. Screen-at-launch and explicit ratios remain
fixed for the session. The launcher fits the selected aspect
inside the visible viewport and reports the final physical display dimensions
using `devicePixelRatio` and visual-viewport zoom. Both CSS size and the
canvas origin are snapped to that physical grid, preventing fractional CSS
scaling or half-pixel positioning from softening the finished image. The
existing browser frame boundary updates SDL's final drawing surface to those dimensions. Source
textures, game buffers and mip textures retain their upfront capacities.
Desktop windows request high pixel density as well. Fullscreen, zoom, high-DPI
changes and tab resizing now resample directly to the displayed pixels; CSS
does not resize an already resampled fixed 3x image.
This supersedes the previous fixed-backing-buffer browser presentation policy.

**Display aspect** also offers **Screen at launch** and explicit ratios.
Screen mode uses exactly what the browser exposes; it does not infer a hidden
monitor size. The choice persists separately under
`fa18-interceptor:display-aspect`. Some browsers restrict screen metrics for
fingerprinting protection, so automatic window sizing avoids relying on those
values. Brave's [screen-coordinate protection design](https://github.com/brave/brave-browser/issues/23170)
documents that distinction.

`check_web_browser_compat.py` exercises automatic window sizing with `screen`
deliberately restricted to 800x600 while the viewport is 1280x720. The actual
WASM source upload remains 500x256 at 16:9. It also checks explicit screen/window
choices and a saved fixed-ratio choice across reload. These checks pass in the
installed Brave, Edge and Opera builds. `check_web.py` explicitly selects Screen mode
to retain its existing monitor-ratio, resize and physical-pixel coverage.

The 2026-10-24 UI update is live in website commit `5c52605`; the published HTML
and controller script match the tested files. All pushes used `[skip ci]` and
no workflows were dispatched manually. However, the website's **dynamic Pages
deployment** still ran automatically despite that tag ([observed run](https://github.com/retro-foundry/retro-foundry.github.io/actions/runs/40075422917)).
The native and framework commits had no Actions runs. A website push therefore
does not satisfy a strict no-workflow requirement with `[skip ci]` alone; under
that requirement, keep site changes local until the publishing mechanism is
changed or automatic Pages publishing is explicitly permitted.

## Focused validation

### Automatic fullscreen regression (2026-10-24)

The first viewport-based launcher pinned its starting ratio. A game started in
an 800x600 window retained a 376-column 4:3 source after entering 1280x720
fullscreen. `check_web_auto_aspect.py` reproduces that failure in the previous
Brave build. Automatic now publishes the current viewport ratio to the browser
adapter, and the existing extended renderer changes source width within its
upfront texture reservation. This fixes both the field of view and the fitted
canvas. It adds no game rules, guessed screen size or runtime texture allocation.

The focused check exercises initial 4:3, 16:9 fullscreen, return to the window,
5826x1079, portrait and restored landscape, with reported screen dimensions
restricted to 800x600 throughout. It observes actual source uploads, physical
drawing dimensions, a visible rendered fullscreen scene and allocation guards.
Separate runs retain Screen and explicit 16:9 views through the same changes.
All 18 transitions pass in Brave and again in Edge, with visible fullscreen
scenes and zero allocation-guard failures. The controller/privacy check also
passes. The Brave AudioWorklet check retains exact PCM and zero missed/late
frames across 37 observations, but its strict `<80 ms` delivery assertion fails
at exactly 80.0 ms. The previously deployed build gives the same 80.0 ms failure
in an independent comparison; this does not establish a new audio regression.
Both failures are retained, without loosening the audio test.

Results and build hashes are retained in
[`browser-auto-aspect-2026-10-24.json`](../tools/native/fixtures/browser-auto-aspect-2026-10-24.json).

```console
python tools/native/check_web_auto_aspect.py --browser <chromium-browser> --output build/auto-aspect
```

This supersedes the fixed-session policy for automatic mode only. Ratios wider
than the texture capacity reserved at startup still require restarting with
that larger launch view; see [browser ownership](browser.md#ownership).

### Opera verification (2026-10-24)

Installed Opera 138.0.6044.24 (Chromium 154.0.8037.99) passes the controller and
viewport checks, plus all 90 display cases in `check_web.py`: fullscreen,
resizing, zoom, high DPI, media import, saves and deliberate audio-failure
reporting. Controller exposure is synthetic; physical hardware is unqualified.

The retained `check_web_views.py` generalizes the earlier local triple-monitor
capture. It enters Free Flight through the ordinary menus using the existing
completed-enlistment save fixture, then captures forward, external, external
side and rear views reached by turning in each direction. At 5826x1079 the
source is 1520x256. Inspected Opera images show no hidden cockpit fragment or
broken external readouts. Flight entry, browser errors and allocation guards
pass. The WASM is unchanged. Run after building the web target:

```console
python tools/native/check_web_views.py --browser <opera-executable> --browser-arg=--disable-frame-rate-limit --output build/opera-views
```

That explicit flag is needed for these headless captures on this installation;
it does not qualify ordinary foreground pacing. Without it, Opera animation
callbacks settle at approximately one per second. The same behavior occurs
with a minimal WebGL page that just clears its canvas on every animation
callback, independently of the game. Disabling GPU acceleration, emulating
focus and unmuting do not remove it. Gamepad polls take at most 0.1 ms.

The normal `check_web_audio_latency.py` consequently fails during startup:
79,744 underrun frames and 12,480 late frames, with no device-played PCM. This
is retained as a failed check; ordinary Opera foreground audio is unqualified,
and no game timing change is inferred from the headless result. The reporter
described working Opera audio. Version/reproduction details from that machine
were not supplied. The flag-enabled graphics captures also do not establish
audio continuity.

Compact results and screenshot hashes are in
[`opera-browser-2026-10-24.json`](../tools/native/fixtures/opera-browser-2026-10-24.json).
Full reports, screenshots and the minimal-page diagnostic remain under ignored
`build/browser-report-2026-10-24/`. No runtime or website artifact changed.

### Other focused checks

Build `fa18_native` and `fa18_native_pixel_scale_test`, then run:

```console
ctest --test-dir build/native-cmake -C Release -R "^fa18_native_pixel_scale$" --output-on-failure
python tools/native/check_web.py
python tools/native/check_web_audio_latency.py
python tools/native/check_web_audio_latency.py --audio-rate 44100
python tools/native/check_web_audio_latency.py --device-scale-factor 2 --observations 40
```

The component check uses an independent black/white stripe and checkerboard
input: 3x/6x integer output is exact; fractional boundary pixels blend while
interiors stay sharp; spare magenta columns never leak through cropped mip
edges. It also checks tiny outputs, the cockpit's 10:11 aspect and repeated
drawing under the project heap guard with no live SDL pool growth. It passed
on software and Direct3D 11. The windowed game reported zero project heap
violations, SDL failures or gameplay SDL pool growth.

The browser check verifies physical drawing dimensions and CSS placement at
normal, portrait, tiny, zoomed, high-DPI and fullscreen sizes while observing
the original source upload dimensions. It also checks controls, saves, media
validation, audio and allocation guards. Generated reports and screenshots
remain under ignored build storage; no complete test suite is required.

With GPU initialization completed before the clocks, Chrome audio checks pass
at 44.1 kHz (70.4 ms peak), 48 kHz (69.3 ms peak), and 48 kHz with 2x device
density and 40 observations per phase (72.0 ms peak). Device-rendered samples match the exact WAV offsets;
startup, flight, repeated 20 ms rendering stress, menu and stall-recovery
windows report zero missed/late frames. The deliberate 1.8-second stall itself
exceeds the finite audio cushion and is outside the continuity windows.
