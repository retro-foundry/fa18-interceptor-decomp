# AGA/68040 build

Current Amiga builds use live presentation, with interpolation disabled.
PAL AGA loops at 50 Hz; NTSC AGA and RTG at 60 Hz. Original game/audio timing
stays 50 Hz at both rates, preserving elapsed-time gameplay speed. The checks
below record the initial interpolated build; see the Amiga readme for the
current memory and timing policy.

Build `scripts/build_amiga_aga040.py` with the same vbcc/NDK installation as
RTG and AGA/060. `FA18-AGA-040-0.9.0`, `StartAGA040` and `StartDemoAGA040`
go into the shared `build/amiga-rtg` directory. Compiler, assembler and linker
target 68040; this executable requires a 68040 or faster CPU and AGA.

The game, 320x200 renderer, memory pools and Paula audio stay shared.
`c2p1x1_4_c5_gen` converts base images containing only indices 0..15 after
a complete byte-range check. `c2p1x1_6_c5_040` handles other original images
(indices 0..31, with the sixth output plane zero); `c2p1x1_8_c5_040` handles
fog. Each buffer's stale higher planes are cleared when reducing depth.
Both eight-plane display buffers still total 128,000 Chip bytes. Current
converter/display checks and paired performance results are in
[Amiga performance](amiga-performance.md).

The upstream six-plane initializer modifies d5. A small local assembly wrapper
preserves d3/d5 around it for vbcc's stack ABI. The upstream converter itself
is unchanged at the same pinned Kalms revision as the 060 build.

## Qualification, 2026-10-13

WinUAE 6.0.3, AGA/68040 with 2 MiB Chip and 16 MiB Z3 Fast RAM:

- Eight full-frame converter comparisons at six/eight planes, with output
  guards; 360 flips and repeated fog switches, checking displayed pixels.
- Three screen open/close cycles with the same free Chip memory after each.
- RTG/AGA diagnostic demos, 1,000 ticks: byte-identical complete state files.
- Title (150 ticks), original/fog demos (1,000 ticks each), RTG regression
  (150 ticks): successful exits, Paula submissions and zero heap violations.
- Original/fog AGA demo RAM hashes matched. The original-colour bitmap hash
  matched the previous AGA/060 result.

The tests mounted an isolated Workbench copy. Its source disk changed after
the copy while the user resumed their own Workbench; this is recorded
separately from game validation, without claiming final source-hash equality.

Run `scripts/check_amiga_aga040.py` with the same preparation/verification
options as the [060 check](amiga-aga060.md). Both wrappers use
`scripts/check_amiga_aga.py`, with separate CPU-specific test directories and
the appropriate assembly objects. Physical accelerator speed is unqualified.

## Performance scope

The isolated JIT profile measured about 50 fps without fog and 41 fps with
fog. These measurements validate emulator execution, not physical accelerator
speed. The service/presentation target remains 60 Hz with interpolation; PAL
complete screen swaps remain bounded by the 50 Hz display. Real hardware
performance remains a separate requirement.
