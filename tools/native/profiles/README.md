# Amiga RTG GCC arc profiles

## Current 68060 feedback

`rtg060-demo-arcs.json.gz` contains checked GCC 15.2.0 branch counts for 183
source units from the December 2026 RTG-060 build with indexed dirty HUD
updates, native word-wide terrain coverage and publication, trimmed covered
rows and one-dot mask edges. The target collection uses the local reviewed
WinUAE 68060 emulator with SHA-256
`7511ba18715246340c165243f92fa72e3b0760ea6426dde469dbccf269a9feef`.
The selected dataset combines equal-weight, independently checked assisted
3,500-PAL-tick captures. Both complete 3,955 physics steps, with 3,965
full-draw and 505 interval-eight world images respectively. Their matching
reference/trainer indexed pages and complete 1 MiB state dumps are checked,
including 948 equivalent relocated address words per capture.
The selected profile SHA-256 is
`25368bad77e02aa3444c2328f8d77b0fd85b1bd978ead7ec2472d2e11d1b9877`.

Build the optimized RTG-060 game with:

```console
python scripts/build_amiga_rtg.py --cpu 68060 --vbcc-root <vbcc> --gcc-root <gcc-opt> --gcc-lto --gcc-profile tools/native/profiles/rtg060-demo-arcs.json.gz --benchmark --arithmetic-check
```

For fresh training, first build the same target without `--gcc-profile`, then
run `scripts/train_amiga_gcc.py build --cpu 68060 --pal-ticks 3500 --assist-demo`
with the selected compiler roots, object cache and a fresh output directory.
Supply state-dump paths and matching workload arguments to the benchmark and
trainer:

```text
FA18:FA18-RTG-060-Bench-1.0.0 FA18:fa18.adf FA18PROF:reference-save 1 FA18PROF:reference.state 3500 1 >FA18PROF:reference.log
FA18PROF:FA18-RTG-060-ProfileTrain FA18:fa18.adf FA18PROF:training-save 1 FA18PROF:training.raw FA18PROF:training.state 3500 1 >FA18PROF:training.log
```

Add `--reference-state` and `--training-state` to the import command below.
The importer checks both raw dump hashes against their logs and compares all
bytes, accepting only equivalent relocated addresses in the two known banks.
For mixed feedback, also run the same benchmark and trainer with draw interval
`8`, retaining separate raw counters, logs and state dumps. Supply
`--catchup-raw`, `--catchup-reference-log`, `--catchup-training-log`,
`--catchup-reference-state` and `--catchup-training-state` to the import.
The importer checks each schedule before adding its matching arc counters.
The freestanding trainer also supplies the word-product helper used by GCC's
instrumented arc counters. The normal optimized game contains no counter
collection or training helper.

## Historical 68040 feedback

This is retained historical feedback. The typed reconstruction and compiler
workarounds change its inputs, so current builds reject it and use unprofiled
GCC/LTO. The collection/import recipe below describes its recorded source and
752-step workload; it does not qualify a new typed-core profile or its RAM
normalization. Keep the current hardware qualification separate.

`rtg040-demo-arcs.json.gz` contains target execution counts, compiler CFG
checksums and source identities. It contains no game media, generated game
code, local paths or live runtime instrumentation. The checked dataset was
collected with GCC 15.2.0 over the complete unfogged deterministic base demo:
1,200 services at 60 Hz, 1,000 PAL services and 752 complete world steps.
The performance report separately qualifies ordinary-audio flights; training
speed is never a game FPS measurement.

The current dataset covers 173 units after the merged frontend initializer fix.
Fresh collection retains complete reference/training state and pages. The normal
GCC/LTO build reproduces the qualified current-source Game/Core byte for byte;
the [performance report](../../../docs/amiga-performance.md) records the explicit
two-byte initialization difference and the strict 150/750-image flight checks.

Use it with the normal build:

```console
python scripts/build_amiga_rtg.py --cpu 68040 --vbcc-root <vbcc> --gcc-root <gcc-opt> --gcc-profile tools/native/profiles/rtg040-demo-arcs.json.gz --benchmark --arithmetic-check
```

The build rejects changed source text, headers, compiler options, function
names, CFG checksums or counter extents. CRLF/LF differences are normalized
as C translation does. Installation paths are excluded from the portable
dataset; current function IDs, line checksums and output filenames come from
the actual compiler metadata for this build. The checked counts remain tied
to their original function and CFG. GCC also treats missing or mismatched
feedback as errors. Auxiliary checks and the vbcc OS/CRT boundary retain
their ordinary compilation.

To collect new counts, first run the normal GCC build with `--benchmark` to
prepare its generated assets and configuration. Then select a fresh ignored
training directory:

```console
python scripts/train_amiga_gcc.py build --vbcc-root <vbcc> --gcc-root <gcc-opt> --output build/amiga-gcc-profile-training
```

The trainer is a diagnostic executable. Run the normal benchmark once and
retain its complete log, then run the trainer with a separate, equivalent
fog-off save directory. For example, with the derived training directory
mounted as `FA18PROF:` on an Amiga:

```text
Stack 262144
FA18:FA18-RTG-040-Bench-0.9.0 FA18:fa18.adf FA18PROF:reference-save 1 >FA18PROF:reference.log
FA18PROF:FA18-RTG-040-ProfileTrain FA18:fa18.adf FA18PROF:training-save 1 FA18PROF:training.raw >FA18PROF:training.log
```

Keep original saves/media/configurations unchanged; use equivalent derived
save directories for these commands. Mute host output during emulator tests
while retaining ordinary Paula emulation. Do not compile during timed tests.
The exporter writes after the deterministic workload, outside the allocation
lock. Code, counters and game allocations require Fast RAM. Inline word-pair
counter increments need no software 64-bit helpers or FPU. The training-only
merge entry aborts if unexpectedly called; no profile merge is performed.

Import the capture on the host:

```console
python scripts/train_amiga_gcc.py import --metadata build/amiga-gcc-profile-training/metadata.json --raw build/amiga-gcc-profile-training/training.raw --reference-log build/amiga-gcc-profile-training/reference.log --training-log build/amiga-gcc-profile-training/training.log --output build/amiga-gcc-profile-training/arcs.json.gz
```

Import checks the capture's metadata fingerprint, record bounds, complete
workload counts, guards and reference/training RAM/page hashes. Retain this
metadata, both logs and raw capture with the profile. Build with the imported
dataset and qualify the resulting executable separately; successful training
does not establish a speed gain. Keep training binaries out of the game package.
