# Ordered raster span experiment

This records the existing four-bit canvas operations as an ordered program.
It omits identity operations and merges consecutive adjacent spans with the
same plane and operation. Overlapping operations retain their original order.
Replay applies the program to the current pixel and material buffers.

The recorder uses a bounded 65,552-byte working buffer. Begin each recording
with `lr_begin`, append validated plane/offset/length/operation tuples with
`lr_span`, and finalize with `lr_finish`. A failed append or insufficient output
capacity rejects the program. The two planes are distinct 320x200 byte buffers;
the operation encoding is documented in `learner.h`. The caller owns buffers,
lifetimes, admission and service boundaries.

Run the portable focused test from the repository root:

```console
clang -std=c11 -O2 -DLR_TEST_HOST tools/native/raster_span_recorder/test.c tools/native/raster_span_recorder/learner.c -o build/raster-span-test.exe
build/raster-span-test.exe
```

It checks all 2,359,296 compositions against a byte truth-table oracle,
46,080 byte-application cases with alignments and guards, 1,024 generated
ordered workloads, repeated resets, invalid extents, capacity and recovery.
The native test runs 32 generated workloads plus the complete composition and
byte-application checks through the actual GCC/m68k span kernels.

The native `worker.c` also checks four span streams captured from the real
workload. `case-N.bin` contains the ordered program; `oracle-N.bin` contains
the independently checked composited program for exactly the same input
stream. The worker verifies all pixels against those operations on varied
backgrounds. Fixtures stay in ignored build evidence under
`build/amiga-hardware-performance/raster-span-recorder/`. They are not game
assets. `entry.c` runs the worker on the Fast stack using the native clock.
Build the worker/test/learner with the normal RTG-040 GCC flags, the entry with
vbcc, and link the normal platform/core objects in place of `amiga_main.c`.
The recorded run and compiler identities preserve the exact build.

This experiment excludes source/private-state learning, cache lookup, pool
management and live audio eligibility. It is not connected to the game.
See [native costs and limits](../../../docs/amiga-performance.md#bounded-raster-learning-2026-10-18).
