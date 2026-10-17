# Private scratch prefix experiment

The model cache experiment restores a conservative prefix of each scratch
array. Its key includes the incoming bytes of every restored prefix, including
unwritten gaps. Named private metadata, counter deltas and retained results
remain separate. This preserves unchanged bytes without comparing the entire
53,620-byte scratch buffer on every hit.

`instrument_canvas.py` adds notifications to a separate diagnostic copy of
`canvas.c`. Parts 0 through 4 are input points, clipped points, screen points,
intersections and edges. It reports bounded array counts at stage boundaries,
including geometry reuse, early clipped returns and the two intersection paths.
The recording owner supplies `model_private_prefix_mark(part, bytes)`, resets
its counts before a call and disables recording afterward. The actual project
canvas is left unchanged:

```console
python tools/native/private_scratch_prefix/instrument_canvas.py src/render/canvas.c build/marked-canvas.c
```

The instrumented host canvas has been rebuilt through the existing native
inline storage adapter and independent compiler load/store observer. All private
scratch writes fit the explicit prefixes on the full checked workload.
Conservative keys/restores retain 1,813 hits and 443 misses, complete source,
canvas, indexed-owner and retained state, including varied backgrounds.
Omitting a screen notification, omitting a gap from the key and corrupting a
restored gap are detected. The marked native canvas has not yet been compiled
or run on the target.

`worker.c` and `entry.c` separately measure key comparison, copying and snapshots
on a Fast stack in the native 040 build. They consume the local
`FA18PROF:prefix.bin` diagnostic: five offset/size/prefix triples followed by
opaque incoming/final snapshots and compiler-observed written-byte flags.
The flags must fit the prefixes, and all bytes outside them must be unchanged.
The probe checks every prefix-byte mutation, untouched suffixes, copy guards
and complete scratch reconstruction. `Check bad` deliberately changes an
outside-prefix expected byte and must fail the complete-state comparison.

Build the worker with the normal RTG-040 GCC flags and
`-fno-builtin-memcmp`, the entry with vbcc, and link the normal platform/core
objects in place of `amiga_main.c`. Exact local build and run identities remain
under `build/amiga-hardware-performance/model-private-prefix-key/`.

This is an isolated opaque-byte test, not native model-prefix execution.
Live audio, cache admission, storage and flight integration remain required.
See [costs and evidence](../../../docs/amiga-performance.md#conservative-private-scratch-prefixes-2026-10-18).
