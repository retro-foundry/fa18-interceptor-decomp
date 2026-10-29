# Amiga before/after CPU comparison, 2026-10-29

The current core uses about **22% less CPU time** than the pre-typed core in
this matched unfogged demo. Normal RTG-040 play still targets 30 images/s;
its measured 29.5 fresh world images/s therefore conceals most of the added
headroom. Scene/world work remains the largest cost. This is a nominal-speed
WinUAE measurement, not a physical accelerator result or a new qualification
of the 060/AGA frame rates.

The [receipt](amiga-typed-comparison.json) retains logs, counts, pixel hashes,
compiler identities, configuration hashes and the diagnostic source patches.
Local build/run evidence is under `build/amiga-perf-*` and
`build/amiga-profile/`. Original media/configurations were not modified.

## Matched workload

The reference is `2e5344893159de38a8145c02feb1350ff6e7f46d`, before the typed
reconstruction. Both cores use unprofiled GCC 15.2.0, `-O3` and LTO, with vbcc
at the OS/CRT boundary. The derived reference builder adds the current
`-fno-auto-inc-dec` correctness workaround and `FA18_AMIGA_FAST_CORE`, so the
comparison does not turn an existing renderer optimization off on one side.
Historical PGO feedback is not used.

WinUAE 5.3.1 runs the same 68040/25 MHz configuration: JIT off, CPU/data caches
enabled, 8 MiB motherboard Fast RAM, AGA chipset, 60 Hz NTSC and indexed RTG.
The guest EClock reports 715,909 Hz. Host sound is muted; emulated sound remains
enabled. Simulation input uses a deterministic 60 Hz clock and 50 Hz PAL
services, with no RTG presentation or real-time pacing in the core benchmark.

| Original core benchmark, 1,200 services | Before | Current |
| --- | ---: | ---: |
| Draw every step: total CPU time | 27.004925 s | 20.929157 s |
| Mean drawn service | 27.867 ms | 21.632 ms |
| Draw every eighth step: total CPU time | 22.656109 s | 16.552371 s |
| Mean service without a new world image | 22.688 ms | 16.415 ms |

Each pair reaches 1,000 PAL ticks and 955 physics updates. The fully drawn
case produces 965 world draws; the reduced-draw case produces 130. Complete
indexed-page hashes match before/after in both schedules, with zero runtime
memory violations and zero renderer bitplane accesses. The final current
executables include the Amiga arithmetic repairs below and the integrated
upstream model-viewer changes through `0cc4f05`.

The old benchmark exits 20 because it still asserts a historical 752-step
startup count. Its printed timings/counts are retained as observations, not
passed qualification. A common diagnostic below replaces that stale assumption
and passes with identical active work on both versions. Full RAM hashes are
not compared: native pointers and storage ownership changed.

## Active-flight components

A common diagnostic initializes its fake clock before opening the frontend,
warms both games to 120 physics updates, then measures exactly 600 more.
Both reach that boundary after 365 services and 130 world draws. The only
flight-source instrumentation brackets the existing records, scene and HUD
calls with EClock reads; it does not alter their arguments or scheduling.
These instrumented binaries derive from `c150787` with the first division
repair. Their exact patches and binary identities are retained separately
from the final, uninstrumented current binaries above.

| Mean per active update, every step drawn | Before | Current |
| --- | ---: | ---: |
| Records/physics call | 3.157 ms | 1.692 ms |
| Scene/world call | 23.447 ms | 19.186 ms |
| HUD call | 2.093 ms | 1.607 ms |
| Complete service, including other work | 29.159 ms | 22.700 ms |

All six active-work runs pass: 600 physics, record and HUD updates; 600 world
draws at interval one or 75 at interval eight; zero memory/bitplane violations.
The before/after indexed pages match for each schedule. Repeating the fully
drawn case gives 17.495121/17.495079 seconds before and
13.620067/13.620250 seconds current, a repeat difference below 0.01%.

The current scene/world call accounts for about 85% of the complete service.
At interval eight it still averages 14.229 ms across all 600 calls. Suppressing
a new world image retains scene/geometry work; the skipped-service timing is
**not** a measurement of physics alone. The records timing includes the
existing demo-pose correction callback. Component boundaries do not claim
function-level attribution within the scene.

## Display and interpretation

The ordinary final RTG-040 executable runs the demo with Paula audio,
`--profile --frames 1200`, and the normal 30 Hz simulation/display policy.
Its result and fresh-image rate are recorded in the receipt. The final
run measured 29.52 fresh world images/s, mean RTG presentation about 0.96 ms and
zero heap/bitplane violations. A separate blank-page diagnostic measured
0.937 ms for the indexed transfer. That diagnostic then rejected its chosen
demo pose because the cockpit was not visible; it does not supply a valid
cockpit-art/HUD layer benchmark. The live flight timers above provide the HUD
measurement instead.

The pre-typed Amiga path already used packed native word/long loads, or
`move.w`/`move.l` in its vbcc alternative (`src/game/storage.h`). It did not
swap every access from big endian. Typed field access can remove address
resolution and expose more optimization to the compiler. These results compare
the complete pre-typed/current revisions, including intervening corrections;
they do not isolate an endian-conversion cost. The practical next optimization
target is scene/world computation. Changing mission cadence or the 30 Hz
policy is outside this measurement.

## Build repairs and focused checks

Fresh builds exposed unsupported wide-arithmetic dependencies introduced by
the submarine effect: `__divdi3` on 040 and `__muldi3` on 060. Sea-plane
scaling now shifts an unsigned magnitude and restores its sign, preserving
division's truncation toward zero. Intersection division and the sea-plane/
spark products use explicit 32-bit word arithmetic on Amiga. The 060 does
not require an emulated 64-bit-result multiply instruction or new CRT helper.
The vbcc alternative also uses word shifts and a native big-endian word view
to avoid its `__lshint64`/`__rshuint64`/`__rshsint64` CRT calls.

The final GCC/LTO RTG-040 and RTG-060 builds and the vbcc RTG-060 build pass
their Fast-Hunk/arithmetic audits with no wide-arithmetic CRT or
double-precision references.
The focused integer, sea-plane and carrier-sub tests pass. Integer coverage
compares 100,000 varied wide products, quotients and shifts with host 64-bit
arithmetic.
A separately compiled `FA18_AMIGA` clipper also passes the existing geometric
fixture on the host. Target arithmetic checks cover seven shifts, five wide
products, seven wide quotients and 262,140 existing reciprocal/signed/packed
cases.

The final GCC and vbcc RTG-060 games each complete a focused 300-tick rendered
demo with Paula audio: 115 physics updates, 125 scene frames, 750 model calls,
matching final bitmap hashes and zero heap/bitplane violations. An earlier
GCC build also completes the 1,200-tick original-cadence headless diagnostic;
its binary is retained separately because it predates the vbcc shift repair.

This is a focused build/runtime check and demo comparison. It does not replace
the separately recorded mission qualification or establish a new measured
060 performance result. Failed links, failed startup scripts and the rejected
cockpit-layer pose are retained alongside the successful evidence.
