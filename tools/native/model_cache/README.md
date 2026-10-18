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
simulation counts match. Warm-call timings do not establish a game-speed
improvement.

Fresh checked target feedback raises that candidate to 40.24 short / 30.38
busy images/s. The current counter-mask and caller-guarded hook implementation
reaches 40.64 / 30.95. It still trails production and remains experimental.
The mask preserves four consecutive frame-counter bytes plus `LIST_COUNT`
with direct word comparisons; hooks avoid their no-op calls when recording
is inactive. Both retain native complete-state checks and the full host/audio
workload. Test the actual mask body against its independent byte oracle with:

```console
python tools/native/model_cache/check_counter_masks.py
```

All 5,242,370 cases pass, including every admitted frame alignment and words
at/around each excluded counter. The fresh-profile same-binary diagnostic
measures 30.54 busy images/s with caching off and 30.38 with it on. Most of
the production deficit remains even when no cache transaction runs. Further
work must reduce that inactive cost; a new target profile alone is insufficient.
The local three-module scoped-access experiment retains its native and host
checks but reaches only 31.15 busy images/s. Its entry guards reject any learned
transaction that reaches an untracked function. It remains a local experiment.

`instrument.inline_storage_accessors` keeps the four captured word/longword
accesses inline while preserving their touch checks. Its generated header
matches the separately tested snapshot exactly. Fresh target PGO and final ELF
inspection confirm the outlined helpers are absent; the actual game reaches
40.98 short / 31.42 busy fresh images/s, versus 30.93 busy with caching off and
39.83 for the paired production reference. Native complete-state variants,
core RAM/pages and the full host/audio audit still pass. The small gain does
not resolve the experimental renderer's deficit; production remains unchanged.

An exact-source comparison trains with cache transactions declined through a
benchmark-entry runtime option. Source/header/CFG metadata remains identical;
target counters confirm no recording, lookup or replay. That profile measures
31.05 busy images/s with caching off and 29.55 with it on, plus 39.85 in short
flight. The paired production reference remains 39.83 busy images/s. Native
complete-state variants and the deterministic core still pass. Training with
caching disabled does not resolve the remaining cost.

The recorder's `indexed_word_accessors` transformation now gives indexed
page/material and immutable cockpit-cache loops ordinary packed word access.
`span_header` applies it as well as recording span operations. These generated
copies require the captured storage header's raw helpers. Source mask/pattern
reads retain recording. Cache admission checks complete output owners and
64,000-byte targets for source-bank overlap; `test_limits.c` covers 14 declines,
ordinary completion and recovery. The published code matches the native
snapshot and passes a separate complete host/audio audit.

Fresh target PGO measures 42.55 short / 32.18 busy images/s, with 31.75 busy
when caching is disabled and 39.83 for the paired production reference. Native
variants, complete core state/pages and host corruption checks pass. A host
miss audit finds no first private-prefix failures. Metadata versions add only
11 hits; guarded retained-state omission adds none because source-frame keys
then differ. These diagnostics remain local and establish no further FPS gain.

A subsequent local byte-role experiment distinguishes source bytes read before
their first write from replay output bytes. It passes 2,256 host state pairs,
32 native variants, 216,000 independent role sequences and deliberate input/
output omission negatives. Fresh target PGO reaches 41.55 short / 32.33 busy
images/s, versus 30.01 busy with caching off and 39.83 for paired production.
It remains excluded. Its complete evidence and the collection-only 32 MiB RAM
loader diagnostic are documented in the performance report; actual flights
retain the original 16 MiB, nominal 040/25, JIT0 configuration. These newer
byte-role sources remain an isolated snapshot rather than the generator here.

`entry_capture.transform_source(original_bytes, target_ast)` creates ordinary
and recorded bodies for a qualified captured snapshot. Stage
`entry_capture_access.h` as `game/capture_plain.h` in its generated include tree.
The target AST must use the original bytes and actual compiler defines. Existing
entry names select by capture state; direct ordinary calls within a unit use
ordinary bodies, while callback addresses retain their entry wrappers. File
scope state is shared. Local static state, special attributes and recorder-state
writes retain the existing function. Fresh checked feedback is required after
generation. This module is independent of compiler discovery and experiment
storage; generated C stays in ignored build storage.

The optional `ordinary_exports` set extends direct ordinary calls across source
units. Collect eligible global names from each initial report's
`external_functions`, then regenerate every providing unit with the same set.
Those ordinary bodies have external linkage; static bodies remain private.
AST-resolved callees and block-scope `__typeof__` declarations preserve the
original function type. Function-pointer variables, callback addresses and
same-name static functions retain their bindings. The default mode is unchanged.
Check actual compiled C routing and deliberate indirect-call corruption with:

```console
python tools/native/model_cache/check_entry_calls.py
```

The published module reproduces the tested 137 changed C files and 1,177
transformations byte for byte. Full host/audio comparisons and 32 native variants
pass. The fixed native core falls from 22.05 to 18.36 seconds, and cache-off busy
flight improves from 30.01 to 34.46 images/s. Cache-on flight reports 37.91 busy,
but transfers 745 rather than the required 750 images, so its strict qualification
fails. A same-core diagnostic attributes the five additional omissions to
existing main-loop draw requests. Production still measures 39.83 in the paired
run. This experimental tool does not enable the cache in normal builds.

Local builders, exact wrappers/objects/programs, host adaptations, flight
configuration and reports remain in ignored `build/amiga-hardware-performance/`
under `model-native-live-cache/`, `model-live-cache-workload/`,
`model-live-cache-audio-guard/`, `model-live-cache-audio-guard-limits/` and
`model-live-cache-flight/`. These preserve the concrete experimental integration
without changing normal game sources or packages. See the
[performance report](../../../docs/amiga-performance.md).
