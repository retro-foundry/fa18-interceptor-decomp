"""Build the standalone native game without CPU or chipset objects.

The game's data is compiled in (src/data/game_data.c, regenerated with
tools/native/regen_game_data.sh); the build reads neither the ADF nor the executable.
The structure layout is the 68000's, with 32-bit pointers, so the build is 32-bit: -m32 on Linux
(build/linux32-cmake; needs a 32-bit libc and SDL3 for -m32), a Win32 generator elsewhere.
With Nix: nix develop --command python3 scripts/build_native.py (or nix build .#native).
--lockstep builds the peer host/fa18.lua drives (fa18_native_lockstep, indexed pages like the Amiga build)."""
from pathlib import Path
import argparse
import shutil
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def system_environment():
    """The environment without a Nix dev shell's compiler/library paths: the system clang must link the system SDL3
    and libc (a Nix libSDL3 pulls in Nix's glibc, which the system linker cannot combine with the system one)."""
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join(p for p in env.get('PATH', '').split(os.pathsep) if '/nix/store' not in p)
    for name in list(env):
        if name.startswith('NIX_') or name in ('PKG_CONFIG_PATH', 'CMAKE_PREFIX_PATH', 'CMAKE_LIBRARY_PATH',
                                              'CMAKE_INCLUDE_PATH', 'LIBRARY_PATH', 'CPATH', 'C_INCLUDE_PATH',
                                              'LD_LIBRARY_PATH', 'CC', 'CXX', 'LD'):
            del env[name]
    return env

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lockstep', action='store_true',
                        help='Build the indexed-video peer the lockstep harness drives (build/native/fa18_native_lockstep)')
    parser.add_argument('--sdl3-source-dir', type=Path,
                        help='Local SDL3 source tree when SDL3 is not installed')
    parser.add_argument('--clang', action='store_true',
                        help='Build with clang (game_data.c, one huge initialiser, takes gcc about 20 s and clang under a second)')
    args = parser.parse_args()
    configure = []
    flags = ['-m32'] if sys.platform == 'linux' else []
    if args.lockstep:
        # the renderer path the Amiga build runs (indexed pages, exact raster), on the host
        flags.append('-DFA18_AMIGA_RTG040')
        configure.append('-DFA18_COMPACT_VIDEO=ON')
    if args.clang:
        configure.append('-DCMAKE_C_COMPILER=clang')
    if flags:
        configure.append('-DCMAKE_C_FLAGS=' + ' '.join(flags))
    if args.sdl3_source_dir:
        source = args.sdl3_source_dir.resolve()
        if not (source / 'CMakeLists.txt').is_file():
            parser.error('--sdl3-source-dir must contain SDL3 CMakeLists.txt')
        configure.append('-DFA18_SDL3_SOURCE_DIR=' + str(source))
    # Windows and Linux can share a checkout (for example through WSL), but
    # compiler/generator caches cannot be shared between the two systems.
    if sys.platform == "linux":
        build = ROOT / (("build/linux32-lockstep" if args.lockstep else "build/linux32-cmake") + ("-clang" if args.clang else ""))
    else:
        build = ROOT / ("build/native-lockstep-cmake" if args.lockstep else "build/native-cmake")
    env = system_environment() if args.clang else None
    subprocess.run([sys.executable, "scripts/prune_build_artifacts.py", "--quiet"],
                   cwd=ROOT, check=True)
    subprocess.run(["cmake", "-S", ".", "-B", str(build),
                    "-DBUILD_TESTING=OFF", "-DCMAKE_BUILD_TYPE=Release", *configure], cwd=ROOT, check=True, env=env)
    subprocess.run(["cmake", "--build", str(build), "--config", "Release",
                    "--target", "fa18_native", "--parallel", "8"], cwd=ROOT, check=True, env=env)
    name = "fa18_native.exe" if sys.platform == "win32" else "fa18_native"
    candidates = [build / "native/Release" / name, build / "native" / name]
    source = next((path for path in candidates if path.is_file()), None)
    if source is None:
        raise SystemExit("Native build did not produce the executable")
    output = ROOT / "build/native" / (name.replace("fa18_native", "fa18_native_lockstep") if args.lockstep else name)
    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, output)
    print(output)

if __name__ == "__main__":
    main()
