# Bounded live model-cache experiment

This learns C1EE14's existing `control` work, checks its exact incoming state,
and replays source updates, live counter deltas, ordered pixel operations,
scratch prefixes and the retained result. It caches operations on the current
indexed buffers. The production game does not enable it.

`cache.c` reserves 32 entries at startup, each limited to 2,048 source words,
2,048 eight-byte spans and 4,096 incoming/output scratch bytes. Learning copies
the initial scratch once, then packs only the explicitly notified prefixes.
Every restored prefix byte is also an incoming key byte, including gaps.
Unknown operations, protected audio addresses and exhausted storage reject the
entry after ordinary rendering completes. First-touch flags are cleared even
after exhaustion. Lookup, learning and replay allocate nothing.

`instrument.py` creates separate canvas/span-header copies for recording. It
uses the existing explicit scratch-stage notifications. Pixel operations retain
all eight input bits: `x & 15` clears the high nibble, and material `x | 2`
preserves it. Only the true eight-bit identity is omitted. Adjacent equal spans
merge without changing the order of overlapping operations.

The caller supplies eligibility. `audio_guard.c` qualifies only the owned
tick/advance and waveform-copy service: channel descriptors/slots must have
their original identities; every reachable voice and waveform must lie in the
actual audio allocation arenas; all reachable program delays must be zero.
Unknown/scripted states use ordinary rendering. This does not disable their
sound or programs. The flight experiment suspends source capture around the
known audio callback; other callbacks require separate qualification.

`test_limits.c` checks source/span/prefix exhaustion, ordinary completion,
first-touch cleanup, recovery, 1,280 varied-byte operation cases and invalid
descriptor/output/slot/sample/program/buffer/owner/link guards. It runs inside
the actual attached-game workload audit, using loaded audio and game owners.
No test assets are distributed.

The retained `model-native-live-cache/` case passes 32 native complete-state
variants on nominal WinUAE 040/25 JIT0, including both pages, counter wrap,
nonzero scratch and eight-bit backgrounds. Two warm calls fall from
5.709/12.518 ms to 1.678/4.060 ms. Host ordinary/differential/replay-only workloads
pass complete state and image hashes; the audio-interleaving audit compares
complete audio state, typed events and waveform hashes. Deliberate replay
corruption is rejected.

**The first actual flight candidate is slower than production.** Its plain
GCC/LTO build measures 29.65 short / 22.88 busy fresh images/s, versus the
production PGO build's 54.56 / 39.80 in the paired run. Both final images and
simulation counts match. Recording overhead and a fresh target profile still
need work. Warm-call timings do not establish a game-speed improvement.

Local builders, exact wrappers/objects/programs, host adaptations, flight
configuration and reports remain in ignored `build/amiga-hardware-performance/`
under `model-native-live-cache/`, `model-live-cache-workload/`,
`model-live-cache-audio-guard/`, `model-live-cache-audio-guard-limits/` and
`model-live-cache-flight/`. These preserve the concrete experimental integration
without changing normal game sources or packages. See the
[performance report](../../../docs/amiga-performance.md).
