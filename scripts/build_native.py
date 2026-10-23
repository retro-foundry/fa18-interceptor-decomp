"""Build the standalone native game without CPU or chipset objects.

The game's data is compiled in (src/data/game_data.c, regenerated with
tools/native/regen_game_data.sh); the build reads neither the ADF nor the executable.
The structure layout is the 68000's, with 32-bit pointers, so on Linux the default is a
32-bit build (-m32, build/linux32-cmake). --bits 64 builds with the layout checks off."""
from pathlib import Path
import argparse
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdl3-source-dir', type=Path,
                        help='Local SDL3 source tree when SDL3 is not installed')
    parser.add_argument('--bits', type=int, choices=(32, 64), default=32 if sys.platform == 'linux' else 64,
                        help='pointer size of the build; the data structures are laid out for 32 (default on Linux)')
    args = parser.parse_args()
    configure = []
    if args.bits == 32 and sys.platform == 'linux':
        configure.append('-DCMAKE_C_FLAGS=-m32')
    if args.sdl3_source_dir:
        source = args.sdl3_source_dir.resolve()
        if not (source / 'CMakeLists.txt').is_file():
            parser.error('--sdl3-source-dir must contain SDL3 CMakeLists.txt')
        configure.append('-DFA18_SDL3_SOURCE_DIR=' + str(source))
    # Windows and Linux can share a checkout (for example through WSL), but
    # compiler/generator caches cannot be shared between the two systems.
    if sys.platform == "linux":
        build = ROOT / ("build/linux32-cmake" if args.bits == 32 else "build/linux-cmake")
    else:
        build = ROOT / "build/native-cmake"
    subprocess.run([sys.executable, "scripts/prune_build_artifacts.py", "--quiet"],
                   cwd=ROOT, check=True)
    subprocess.run(["cmake", "-S", ".", "-B", str(build),
                    "-DBUILD_TESTING=OFF", "-DCMAKE_BUILD_TYPE=Release", *configure], cwd=ROOT, check=True)
    subprocess.run(["cmake", "--build", str(build), "--config", "Release",
                    "--target", "fa18_native", "--parallel", "8"], cwd=ROOT, check=True)
    name = "fa18_native.exe" if sys.platform == "win32" else "fa18_native"
    candidates = [build / "native/Release" / name, build / "native" / name]
    source = next((path for path in candidates if path.is_file()), None)
    if source is None:
        raise SystemExit("Native build did not produce the executable")
    output = ROOT / "build/native" / (name if args.bits == 64 or sys.platform != "linux" else name + "32")
    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, output)
    print(output)

if __name__ == "__main__":
    main()
