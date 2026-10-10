# F/A-18 Interceptor native C port

This repository contains the playable native C port of the 1988 Amiga game.
It was extracted from the reconstruction repository at commit
`ffcd1e6300724fcb20d186f67eeead4bd5c37f43` on 2026-10-10. The runtime uses SDL2
and original disk assets. It builds without the decompilation framework,
Musashi, an Amiga emulator, Kickstart, translated CPU routines or captured RAM.

Install CMake, a C11 compiler, Git and Python 3.11 or newer. SDL2 2.30.11 is
fetched at configure time unless an explicit local SDL source is supplied.
Place your supported game disk at `local/media/fa18.adf`, or pass `--adf FILE`
when launching. Game media, captures, saves and build products are local and
ignored by Git; the disk is not distributed in this repository.

Build and launch from the repository root:

```powershell
python scripts/build_native.py
build/native/fa18_native.exe --adf local/media/fa18.adf
```

For a build with standalone tests:

```powershell
cmake -S . -B build/native-cmake -DBUILD_TESTING=ON
cmake --build build/native-cmake --config Release --parallel 8
ctest --test-dir build/native-cmake -C Release --output-on-failure
```

On platforms with a single-configuration generator, select
`-DCMAKE_BUILD_TYPE=Release` and run `build/native/fa18_native`.
Tests run from the repository root. Media-dependent checks are registered when
the local disk is present. Replay checks additionally require their original
control files under `captures/native`; these files remain local. Native tests
and their earned pilot/input fixtures are included. Component RAM is temporary;
large original-comparison export fixtures remain available outside default CTests.
Comparisons executing the
original instructions remain in the reconstruction repository.

Sources live in `src/`, grouped by game system: flight, world, rendering,
cockpit, menus, input, audio, math and assets. The main loop and shared state
live in `src/game`; host facilities in `src/platform`; recording and diagnostic
output in `src/diagnostics`. See [source ownership](src/README.md).
Startup allocates the game, renderer, audio,
input and SDL pools; gameplay allocation guards remain enabled. The existing
4 GiB artifact cleanup hooks and 512 MiB diagnostic limits remain in force.

Complete original/native sound acceptance remains open; named-state cleanup is
a separate step. The original game source, disk behavior and recorded
comparisons remain authoritative.
