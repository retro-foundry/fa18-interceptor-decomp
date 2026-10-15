# AGA/68060 backend and qualification

Current Amiga builds use live presentation, with interpolation disabled.
PAL AGA loops at 50 Hz; NTSC AGA and RTG at 60 Hz. Original game/audio timing
stays 50 Hz at both rates, preserving elapsed-time gameplay speed. The checks
below record the initial interpolated build; see the Amiga readme for the
current memory and timing policy.

The AGA build uses the existing compact 320x200 indexed renderer and the same
game, interpolation, fog rasterization, input and Paula audio as RTG. Only the
display backend and compiler CPU target differ. Build and launch instructions
are in [README-AMIGA.md](../README-AMIGA.md).

`scripts/build_amiga.py` shares compilation and packaging between the two
entry scripts, using separate object caches for 68020/RTG and 68060/AGA.
Both executables and their launch scripts go into `build/amiga-rtg`.
AGA compilation and assembly use `-cpu=68060` and `-m68060`; linking retains
software floating-point support for diagnostics, without an FPU requirement
for the game. AGA does not link or open cybergraphics.library.

The AGA backend owns a 128,000-byte Chip pool: two contiguous eight-plane
320x200 bitmaps, 8,000 bytes per plane. Intuition owns the screen, copper list
and display scheduling. Each accepted `ChangeScreenBuffer` requests both
safe-to-write and displayed replies, which must arrive before the next reuse.
Waiting yields to Exec. Shutdown drains outstanding replies before closing
the screen and releasing the pool. Fast RAM owns renderer pages and backend
metadata; Paula's existing 1 MiB Chip pool remains a separate owner.

The four-plane Kalms routine handles base images whose complete byte range
contains only indices 0..15; the five-plane 060 routine handles other
original images. The eight-plane 040/060 routine handles fog. Each buffer's
stale higher planes are cleared when reducing depth. Current checks and
paired 040 performance results are in [Amiga performance](amiga-performance.md).
Vendored
sources, revision and public-domain notice are recorded under
`src/platform/kalms_c2p`.

## Focused qualification, 2026-10-13

WinUAE 5.3.1, A1200 AGA, 68060, PAL, 2 MiB Chip and 16 MiB Z3 Fast RAM.
The isolated Workbench copy used Kickstart 3.1 and Phase 5's 060 support
libraries. The original Workbench disk's SHA-256 stayed unchanged. An initial
old 040 installation failed before the game started; the required 060 system
support is an OS prerequisite, separate from executable rendering correctness.

- Eight complete assembly/C converter comparisons at 320x200, covering zero,
  all bits, cycling indices and pseudorandom indices at five/eight planes;
  output guards passed.
- 360 screen flips with repeated original/fog palette transitions and sampled
  displayed pixels checked against chunky input.
- Three screen open/close cycles; free Chip RAM after each was 1,965,392 bytes,
  showing no continued loss after OS screen resources warmed up.
- RTG and AGA headless demos, 1,000 ticks each: complete diagnostic state files
  byte-identical, RAM SHA-256
  `1908d704c884e495ef4e2cf2b07fb12cbe21da6860b1079fa7b9867a6d374dfb`.
- AGA title (150 ticks), original/fog demos (1,000 ticks each), plus RTG demo
  regression (150 ticks): successful exits, nonzero Paula submissions and zero
  project allocation-guard violations. Original/fog AGA demo RAM hashes matched.

The service/presentation target stays 60 Hz with interpolation. PAL complete
screen swaps are limited to 50 Hz by the display. Emulator timings do not
qualify physical accelerator performance; fog still costs more than the
original palette.

`tools/native/native_amiga_aga_test.c` contains the converter/display check.
After building both executables, prepare a fresh isolated test with:

```powershell
python scripts/check_amiga_aga060.py --vbcc-root C:/path/to/vbcc `
  --profile C:/path/to/working-AGA060.uae `
  --workbench-hdf C:/path/to/working-AGA060-System.hdf
```

This needs `amitools` and an existing working 060 Workbench installation.
Launch the reported `build/amiga-aga060-test/test.uae` in WinUAE. After its
`completed` marker appears, close that test instance and run
`python scripts/check_amiga_aga060.py --verify`. Reports and bounded captures
stay in ignored build storage. `--rebuild-check --vbcc-root PATH` rebuilds the
check executable for an existing isolated run.
