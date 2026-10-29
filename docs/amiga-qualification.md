# Amiga typed-core qualification, 2026-10-28

## 2026-10-29 regression follow-up

The [mission repair](mission-regression.md), source `cfbf0c4`, rebuilds all
five targets with both vbcc and unprofiled GCC/LTO. All ten builds pass their
Fast-Hunk and arithmetic audits. GCC passes forty target component checks,
including the added RegionCheck and VoiceCheck. The five vbcc games and its
040 region/voice/clock/sort/video checks pass in WinUAE. Fresh complete demos
and twenty-four mission-entry/return routes pass too. Full earned mission
flights are qualified on desktop at 50/60 Hz and in the browser at 60 Hz;
they are not new mission-duration runs on Amiga hardware.

The [current receipt](mission-regression.json) binds the builds, installed
programs, derived emulator configurations and results. Updated nominal
measurements retain 29.50 FPS for RTG-040 in NTSC, 21.83 for AGA-040 in NTSC,
36.20 for RTG-060 in PAL and 23.06 for AGA-060 in PAL. This preserves the
previous throughput and its limits; physical boards remain unqualified.

The remainder of this document and its original JSON describe the dated
2026-10-28 qualification.

## Historical qualification

All five Amiga targets build with both vbcc and GCC/LTO after the typed
reconstruction. **Unprofiled GCC 15.2.0 with LTO is the recommended build** for
performance. The five GCC games are installed in `build/amiga-rtg`; their hashes,
the ten build reports and the runtime evidence are indexed in
[amiga-qualification.json](amiga-qualification.json). The qualified code is
`21b4d2ba4b17790c4e25740c1c868ace51cc8334`, including upstream model-table
refinements through `14901f3`. Subsequent documentation does not change it.
The later upstream model-viewer tooling through `92d4f3f` is integrated too;
its diagnostic patch is not applied and runtime/build inputs are unchanged.

These are accelerated AmigaOS applications: RTG on 020/040/060, AGA on 040/060.
They retain the compact indexed renderer, live presentation, integer physics
and Paula audio. This does not qualify A500 compatibility or physical boards.

## Correctness fixes

- Use the actual tagged `GameImage` type, scoped vbcc record packing and target
  size/offset assertions. The hardware clock uses its actual 32-bit
  seconds/microseconds ABI, including the C16D04 menu callback. Only vbcc's
  static data initializer uses `-O1` to avoid an optimizer internal error;
  game code retains `-O3 -speed` and bounded inlining.
- Placement sorting reserves the top two descriptor-address bits for flags.
  Store the source-numbered descriptor address and decode at access time.
  A native pointer in high Z3 Fast RAM previously lost its upper bits and
  caused a missing-descriptor fault. The failing run is retained.
- Disable GCC's auto-increment/decrement optimization with
  `-fno-auto-inc-dec`. The retained negative control fails the first two-record
  copy: `move.b (a0)+,(a0,d0)` reuses the incremented source register for the
  destination. The corrected target code passes 42 independently ordered
  complete 24-byte records at both word alignments.
- Share the existing checked GCC geometry, clipping and span paths across all
  five targets. Both 060 builds avoid the 64-bit-result multiply path. The
  simulation, services, audio and presentation policies are unchanged.

The target benchmark now hashes both the real low buffers and the separate
source image. Its old contiguous-storage hash omitted the latter. Native
pointer-bearing RAM hashes are diagnostic identities, not cross-platform
parity seals. The old PGO dataset is retained and rejected for changed inputs;
none of these builds uses it.

## Runtime checks

The final matrix runs the actual GCC-linked Amiga executables in isolated
WinUAE 5.3.1 boots. Each command has a checked zero Shell return code; a
completion marker alone is insufficient. Configurations and executable hashes
are retained. Original Workbench media is read only for extraction and is
never mounted by these tests. No source media, saves or user emulator settings
are rewritten.

- Eight complete 305-second demo checks: service/flight rates 50/25, 60/30,
  50/50 and 60/60, each with full rendering and catch-up rendering. Every case
  consumes all 2,045 samples, launches, hits and removes the enemy, lands
  healthy, stops and reaches the recording end. Each retains exactly 15,250
  PAL/audio ticks and zero gameplay allocation violations. The existing
  rate-specific demo guidance remains enabled; this is the enhanced demo
  contract, not an assertion that the unassisted original recording flies at
  every enhanced rate.
- Twenty-four mission-entry routes on Amiga and another 24 on the desktop:
  missions 3..8, direct selection/Next and 50/60 Hz. They use earned pilot logs
  from the sealed manifest, run real briefing/flight entry and return through
  Shift+Escape. No flight poses, objectives or outcomes are seeded. Amiga
  checks attach the real indexed renderer. These checks do not qualify complete
  stolen-aircraft or final-mission flights.
- The actual menu clock callback, 14 carry/wrap/provider/NOW-BEGIN cases,
  536 flagged-descriptor round trips, and packed/outer layouts pass on target.
  Host checks additionally cover two-hour PAL/NTSC schedules and EClock wrap.
  The 32-bit lockstep product matches a wide-integer oracle in 100,030 cases.
- Linear RTG readback matches all 192,000 checked pixels. Each AGA backend
  passes twelve full-frame C2P comparisons, 360 flips, 16/32/256-colour
  transitions and three open/close cycles without a Chip RAM leak. Division,
  memory and typed storage checks pass for the five GCC targets.
- A displayed, audible 6,000-PAL-tick live demo retains a healthy player and
  the hit/removed enemy in its saved state. It completes 3,478 physics steps,
  3,488 scene draws and 91 Paula waveform submissions without heap or
  bitplane-access violations. Its throughput is excluded from the table below
  because host compilation briefly overlapped this functional run.
- At 50/60 Hz physics, reducing presentation to 25/30 Hz leaves every byte of
  all sixteen 164-byte aircraft record cores identical. RTG and AGA match too;
  no fields are masked. This checks presentation independence, not real-time
  performance under overload.
- Eight fresh desktop render cases pass at 50/60 Hz physics, 30/60/144 Hz
  display, 16:9/21:9 and interpolation on/off. Within each physics rate, the
  flight trace, original bitmap and PCM match exactly, with no gameplay heap
  or SDL allocation failures. Complete native RAM need not match because of
  pointers and presentation state.

Every one of the ten builds passes Fast-Hunk and integer arithmetic audits.
GCC/vbcc agree on all twelve shared ABI values per target. Runtime reports
show all six CPU owners in Fast RAM, including the high-address Z3 test.
The final boots use 8 MiB Fast RAM; no FPU, JIT, SDL or CPU emulation is part
of the Amiga game executable. WinUAE itself supplies the emulated hardware.

## Measured performance

These are **WinUAE measurements, not physical accelerator benchmarks**. The
derived performance configurations retain CPU/data caches, compatible CPU,
cycle and memory modelling, no JIT/FPU, 8 MiB motherboard Fast RAM and ordinary
Paula emulation. Host sound is muted. The table measures fresh, transferred
world images during active flight, rather than service deadlines or repeated
bitmap transfers. Fog is off. RTG uses linear uaegfx; the banked-driver path
has not been qualified on physical hardware.

| Target/configured clock | Standard | Physics/presentation target | Fresh world images/s |
| --- | --- | ---: | ---: |
| RTG-040, 25 MHz | NTSC/60 Hz mode | 30/30 Hz | 29.50 |
| AGA-040, 25 MHz | PAL | 25/25 Hz | 21.84 |
| AGA-040, 25 MHz | NTSC | 30/30 Hz | 21.83 |
| RTG-060, 50 MHz | PAL | 50/50 Hz | 36.20 |
| RTG-060, 50 MHz | NTSC | 60/60 Hz | 36.80 |
| AGA-060, 50 MHz | PAL | 50/50 Hz | 23.05 |
| AGA-060, 50 MHz | NTSC | 60/60 Hz | 23.13 |

The earlier retained RTG-040 package measured 29.22 FPS in the same derived
040 profile; the typed vbcc build measured 16.75 FPS. GCC restores approximately
the retained package's throughput. Historical 40.22/54.95 FPS figures used an
earlier source, timing workload and profile and do not qualify these binaries.
The 020 run uses maximum-speed emulation for functional checks only.

The 060's 50/60 Hz targets are **not attained** in these configurations.
Lower presentation produces 24.06/29.13 fresh RTG images/s but does not prove
the higher physics runs in real time. AGA remains about 22–23 FPS. Fog remains
CPU-heavy: the retained RTG-040 control gives 1.66 FPS and current code gives
1.67 FPS, with identical final pixels and update/model counts. Fog is off by
default. Further speed work needs a separately measured change, especially
for AGA and fog; these checks do not establish full-game original parity.

## Reproduction and retention

Follow [README-AMIGA](../README-AMIGA.md) to build each target with
`--gcc-root <Bartman-opt> --gcc-lto --arithmetic-check --platform-check
--demo-check`. Omit GCC options to reproduce vbcc. Use separate object
directories per CPU/backend/compiler. Keep the accelerator's appropriate
040/060 libraries installed and set a 256 KiB Shell stack for checks.

For example, run a fresh process and save directory for each demo case:

```text
FA18:FA18-RTG-040-DemoCheck-0.9.2 FA18:fa18.adf RAM:demo-60-full 60 60 1 0
FA18:FA18-RTG-040-DemoCheck-0.9.2 FA18:fa18.adf RAM:demo-60-catch 60 60 1 1
```

Run ClockCheck, SortCheck, RegionCheck, VoiceCheck and VideoCheck without arguments. RouteCheck takes
`ADF SAVES SERVICE_HZ MODE NEXT KEYS`; use the corresponding earned pilot log
and retained case script for input. Do not manufacture an earned outcome.
Normal game profiling uses `--demo --frames N --fps-profile` and the target's
selected rates; the retained startup scripts record all exact arguments.

The ignored evidence root is `build/amiga-qualification-20261028/`. It retains
build reports, compiler logs, failed controls/disassembly, derived configs,
program/config hashes, return codes, compressed programs/state and retention
receipts. Reproducible compiler objects/listings were retired after successful
links to remain within the 4 GiB storage gate. The committed JSON records their
identities and results without redistributing ROMs, Workbench or game bytes.
No unfiltered test suite or new PGO training was run.

The checked local distribution is
`build/amiga-qualification-20261028/FA18-0.9.2-Amiga-typed.zip` (five games,
launchers, matching manifest/checksums and the locally supplied ADF). It has
not been published. Installation preserved existing saves and emulator
settings; all installed package checksums were rechecked.
