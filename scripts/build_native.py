"""Build the standalone native game without CPU or chipset objects.

The game's data is compiled in (src/data/game_data.c, regenerated with
tools/native/regen_game_data.sh); the build reads neither the ADF nor the executable.
The structure layout is the 68000's, with 32-bit pointers, so the build is 32-bit: -m32 on Linux
(build/linux32-cmake; needs a 32-bit libc and SDL3 for -m32), LLVM clang-cl/Ninja with the Visual Studio x86 SDK on Windows.
With Nix: nix develop --command python3 scripts/build_native.py (or nix build .#native).
--lockstep builds the peer host/fa18.lua drives (fa18_native_lockstep, indexed pages like the Amiga build).
--debug builds with debug information and no optimisation (CMAKE_BUILD_TYPE=Debug) in its own build directory and
copies the result to build/native/fa18_native_debug (fa18_native_lockstep_debug with --lockstep), so a release build is not overwritten."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def windows_environment():
    """Use the installed x86 SDK with LLVM; never reuse a 64-bit cache."""
    vswhere = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
    if not vswhere.is_file():
        raise SystemExit('Windows builds require Visual Studio C++ Build Tools and LLVM clang-cl')
    installation = subprocess.check_output([str(vswhere), '-latest', '-products', '*',
        '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip()
    setup = Path(installation) / 'VC/Auxiliary/Build/vcvars32.bat'
    compiler = shutil.which('clang-cl')
    if not installation or not setup.is_file() or not compiler:
        raise SystemExit('Install Visual Studio x86 C++ Build Tools and put LLVM clang-cl on PATH')
    output = subprocess.check_output(f'cmd /d /s /c ""{setup}" >nul && set"', text=True)
    environment = dict(os.environ)
    for line in output.splitlines():
        key, separator, value = line.partition('=')
        if separator and key:
            environment[key] = value
    return environment, compiler

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lockstep', action='store_true',
                        help='Build the indexed-video peer the lockstep harness drives (build/native/fa18_native_lockstep)')
    parser.add_argument('--debug', action='store_true',
                        help='Debug build: debug information, no optimisation, separate build directory and output name')
    parser.add_argument('--sdl3-source-dir', type=Path,
                        help='Local SDL3 source tree when SDL3 is not installed')
    parser.add_argument('--clang', action='store_true',
                        help='Build with clang (game_data.c, one huge initialiser, takes gcc about 20 s and clang under a second)')
    args = parser.parse_args()
    configure = []
    environment = None
    flags = ['-m32'] if sys.platform == 'linux' else []
    if sys.platform == 'win32':
        environment, compiler = windows_environment()
        configure += ['-G', 'Ninja', '-DCMAKE_C_COMPILER=' + compiler,
                      '-DCMAKE_CXX_COMPILER=' + compiler,
                      '-DCMAKE_CXX_FLAGS=/clang:--target=i686-pc-windows-msvc']
        flags += ['/clang:--target=i686-pc-windows-msvc', '/clang:-fms-extensions']
    if args.lockstep:
        # the renderer path the Amiga build runs (indexed pages, exact raster), on the host
        flags.append('-DFA18_AMIGA_RTG040')
        configure.append('-DFA18_COMPACT_VIDEO=ON')
    if args.clang and sys.platform != 'win32':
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
        build = ROOT / (("build/linux32-lockstep" if args.lockstep else "build/linux32-cmake") + ("-clang" if args.clang else "") + ("-debug" if args.debug else ""))
    else:
        build = ROOT / (("build/native32-lockstep-cmake" if args.lockstep else "build/native32-cmake") + ("-debug" if args.debug else ""))
    config = "Debug" if args.debug else "Release"
    subprocess.run([sys.executable, "scripts/prune_build_artifacts.py", "--quiet"],
                   cwd=ROOT, check=True)
    subprocess.run(["cmake", "-S", ".", "-B", str(build),
                    "-DBUILD_TESTING=OFF", "-DCMAKE_BUILD_TYPE=" + config, *configure], cwd=ROOT, env=environment, check=True)
    subprocess.run(["cmake", "--build", str(build), "--config", config,
                    "--target", "fa18_native", "--parallel", "8"], cwd=ROOT, env=environment, check=True)
    name = "fa18_native.exe" if sys.platform == "win32" else "fa18_native"
    candidates = [build / "native" / config / name, build / "native" / name]
    source = next((path for path in candidates if path.is_file()), None)
    if source is None:
        raise SystemExit("Native build did not produce the executable")
    suffix = "_debug" if args.debug else ""
    output = ROOT / "build/native" / (name.replace("fa18_native", "fa18_native_lockstep" + suffix) if args.lockstep else name.replace("fa18_native", "fa18_native" + suffix))
    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, output)
    print(output)

if __name__ == "__main__":
    main()
