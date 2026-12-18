# Falling-aircraft smoke and browser audio latency

The 2026-10-19 fixes restore the history buffer's original flight cadence and
bound the browser's audible PCM backlog after a main-thread stall.

## Smoke authority and correction

`flight/control_records.c:record_position_history` implements original `C2651E`.
It retains six world positions at `HISTORY_SLOTS`, the next-slot/count bytes,
and the followed aircraft's history length at `+$3D`. `C0D04C`, implemented in
`render/history_projection.c`, draws those positions with intermediate circles.
The original producer's static instruction scope is retained in the framework's
`analysis/data/flight_geometry_source_scope.json`; its historical checkpoint
report records 4,946 matched calls, separately from this native regression.

Fine physics previously replaced a history position every 60 Hz update. Five
intervals then covered only 83 ms of movement, bunching smoke around the wreck.
The existing calibrated source clock now gates both sampling and tail decay.
The six slots, original coordinate copies, traversal, colours and radii retain
their source implementations. Unscaled original stepping is unchanged.

The damage-speed component check obtains a real hit from the disk demo and
replays its retained velocity through the history producer at 25/30/50/60 Hz.
Independent elapsed-time integration checks fourteen samples in two seconds,
five original intervals of spatial extent, pause/selection gates, and tail
expiry in approximately half a second. The actual history renderer draws
235–239 indexed pixels across 66–68 columns in a controlled side view.
Removing the cadence gate fails the sample-count assertion. These are focused
producer/render checks, rather than new whole-game original-emulator parity.

## Missile impacts and smoke, 2026-12-18

An original A500 PAL replay of the retained disk demo enters the first target
expiry at source update 636 (VBlank 6599). The target in slot 10 has type
`0x12`, status `0x42` and an expiry timer of 15. The timer counts down by
one per source update, and the smoke history fills to six positions with four
visible intervals. The native 50 and 60 Hz demo traces, with aircraft pose
checkpoints and natural missile motion, reproduce that countdown and history
growth. The captured impact has the original yellow-orange fragments and
grey smoke.

The corrected C2D082 radius calculation preserves the 68000 DIVU.W overflow
result in the last two explosion stages. C2D16C shape vertices reach polygon
clipping even when they cross the compact cockpit raster boundary. C2F1C0
circle drawing uses the original compact row clipping and fills contiguous
indexed spans. Suppressed rasters retain circle table and coverage state.
The C1F02E impact request arms when the countdown reaches 14, with the C12950
positive delay advancing on source updates.

The focused `fa18_native_effects` test checks the full positive signed-word
radius range at all 16 scales, clipped fragment coverage, the symmetric
circle spans, suppressed drawing, six-slot history rollover and decay, the
17 projected samples from four intervals, and sound delay at 50 and 60 Hz.

## Browser presentation policy

The original audio sequencer and mixer still generate every PAL 20 ms block.
Previously, a browser stall could leave seconds of catch-up PCM in the
131,072-frame output ring. New input affected current game state while its
sound waited behind those old samples; ordinary playback never closed the gap.

The first fixes reduced the queue to 54 ms and SDL's ScriptProcessor callback
to 256 frames. That callback still ran on Chrome's rendering thread; it could
miss device deadlines even when its output buffer contained correct samples.
Clipping old queued samples on publication could also splice healthy menu
music. The earlier callback-buffer check did not detect those delivery gaps,
and the user reported stuttering in both menus and flight.

Browser playback now bypasses SDL's ScriptProcessor. `platform/browser_pcm.c`
loads `web/fa18-pcm-worklet.js` on the AudioContext's device thread. Sixteen
preallocated transferable stereo buffers carry complete 20 ms PAL blocks.
The worklet copies them into an upfront 16,384-frame ring and returns each
transport buffer immediately. Absolute frame tags distinguish valid timestamps
across ring wrap. The device render loop allocates no PCM buffers and executes
no game or sample sequencing. HTTPS or localhost is required; ordinary GitHub
Pages hosting needs no special isolation headers.

`amiga_pcm_start` anchors playback to the existing gameplay clock with a fixed
80 ms offset, before the first PAL tick. Anchoring at the first publication
instead would add its initial rendering/catch-up delay to all later playback.
The service loop may publish adjacent PAL blocks 33 ms apart; 48 ms missed
deadlines in ordinary flight and 64 ms missed 256 frames
(5.3 ms at 48 kHz) under repeated 20 ms main-thread work. Both were rejected.
All still-playable samples survive catch-up bursts. After a long main-thread
stall, only samples whose device timestamps have already passed are retired,
so neither playback delay nor a new prefill delay accumulates. Simulation debt,
original sample requests, filtering and complete WAV capture retain every
sample. Desktop playback keeps its existing lossless SDL ring; the Amiga
backend is separate.

`check_web_audio_latency.py` now observes PCM written by the worklet's actual
device-thread render loop. It compares the last 128 stereo frames byte for
byte against their exact source offset in the lossless WAV, rather than
searching for a potentially repeating waveform. It checks advancing device
frames, zero underruns, zero late submissions and a sub-80 ms generated-to-
device endpoint separation during flight, repeated 20 ms main-thread work,
menu playback and recovery after a deliberate 1.8-second stall. The deliberate
stall itself exceeds the available audio and is excluded from the continuity
window; its recovery must return to the same timing. This is software delivery
validation, not a measurement of physical speakers or whole-game audio parity.

Focused Chrome runs on 2026-10-19 measured 69.3 ms peak at 48 kHz and 71.1 ms
at 44.1 kHz, with exact device-output/WAV samples and zero missed/late frames
in each normal, rendering-stress, menu and recovered window. An extended
100-observation-per-phase run (over one minute total) measured 68.0 ms peak,
also with zero missed/late frames, including startup. These replace the earlier
callback-only measurements; the deliberately blocked 1.8 seconds still exceed
the finite output cushion. Reports remain in ignored build storage.

## Focused checks

After building the game and the named component targets:

```console
ctest --test-dir build/native-cmake -C Release -R "^fa18_native_(damage_speed|preallocation|pcm_buffers|audio_rate|audio_advance)$" --output-on-failure
node tools/native/browser_pcm_test.mjs
python tools/native/check_web_audio_latency.py
python tools/native/check_web_audio_latency.py --audio-rate 44100 --output build/web-audio-latency-44100
python tools/native/check_web.py
```

Use `build/linux-cmake` on Linux. Both browser checks accept `--browser PATH`.
The worklet component check covers PAL/device boundary crossings, exact stereo
PCM, catch-up burst continuity, deadline retirement, diagnostic snapshots,
absolute-tag ring wrap, capacity errors and stop. The native preallocation
check retains lossless overflow/silence behavior and heap guards. Desktop SDL's
startup handshake still feeds 6,144 silent frames through its callback before
gameplay to populate reusable audio chunks.
The audio-rate check explicitly selects original stepping for device/headless
comparisons, so window-default timing metadata cannot invalidate its sound
ownership comparison. The browser integration check also exercises display,
input, localStorage, allocation guards, missing worklet modules and failed
audio processors. Runtime audio errors remain visible even when SDL teardown
triggers the browser exit callback with a zero status. Reports and negative cases stay in
ignored `build/` storage. No full test suite was run for these changes.
