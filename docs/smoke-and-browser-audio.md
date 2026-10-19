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

## Browser presentation policy

The original audio sequencer and mixer still generate every PAL 20 ms block.
Previously, a browser stall could leave seconds of catch-up PCM in the
131,072-frame output ring. New input affected current game state while its
sound waited behind those old samples; ordinary playback never closed the gap.

Browser `pcm_output.c` retains at most 54 ms of PCM for audible
playback. Its SDL hint is 128 frames, which SDL's browser backend doubles to
the ScriptProcessor minimum of 256 frames (5.3 ms at 48 kHz, 5.8 ms at 44.1 kHz).
Desktop retains its 1,024-frame device hint.

Playback initially waits for the bounded queue to fill and starts a fresh
prefill after an underrun. The 60 Hz producer sometimes publishes adjacent
20 ms PAL blocks 33 ms apart; draining a partially filled queue with a small
callback otherwise creates recurring gaps. The 54 ms queue reserves another
6 ms of a 60 ms delivery budget for the device. A write retires only the oldest queued
presentation frames when necessary. The stream lock protects both publication
and prefill/consumption from concurrent access.
Simulation debt, original sample requests, filtering and complete WAV capture
remain intact. Desktop playback retains its existing lossless ring policy;
the Amiga audio-device backend is separate. No runtime allocations were added.

`check_web_audio_latency.py` matches actual Web Audio callback PCM to the
lossless game-clock WAV, before and after a deliberate 1.8-second main-thread
stall. It flushes the WAV writer at each observation to include the complete
generated endpoint, and includes the callback's scheduled playback lead.
An older delivered block is matched and subsequent output accounted for, so
even the small callback has a complete WAV counterpart. Both 44.1 and 48 kHz
must remain below 60 ms and avoid stereo silence lasting 1 ms or longer during
the continuous-engine observation windows, including after stall recovery.

The initial 80 ms queue with a 2,048-frame callback measured up to 111 ms at
48 kHz and 101 ms at 44.1 kHz. The smaller callback is checked against the
stricter 60 ms bound with a full-queue prefill; the final checks measured
55.3 ms at 48 kHz and 49.6 ms at 44.1 kHz, with no stereo gaps in either
observation window. Partially filled starts and
smaller ceilings produced recurring stereo gaps and were rejected. These
are browser PCM delivery measurements rather
than physical speaker latency or full original/native waveform acceptance.

## Focused checks

After building the game and the named component targets:

```console
ctest --test-dir build/native-cmake -C Release -R "^fa18_native_(damage_speed|preallocation|pcm_buffers|audio_rate|audio_advance)$" --output-on-failure
python tools/native/check_web_audio_latency.py
python tools/native/check_web_audio_latency.py --audio-rate 44100 --output build/web-audio-latency-44100
python tools/native/check_web.py
```

Use `build/linux-cmake` on Linux. Both browser checks accept `--browser PATH`.
The preallocation check covers bounded stereo queue retention across wrap,
oversized writes, startup/recovery prefill, existing lossless overflow/silence
behavior and heap guards. SDL's startup handshake feeds 6,144 silent frames
through the real callback, retaining its previous warmup volume at either
callback size; counting six small callbacks alone leaves a later queue chunk
to allocate during gameplay.
The audio-rate check explicitly selects original stepping for device/headless
comparisons, so window-default timing metadata cannot invalidate its sound
ownership comparison. The browser integration check also exercises display,
input, localStorage and allocation guards. Reports and negative cases stay in
ignored `build/` storage. No full test suite was run for these changes.
