"""Build the model viewer, fa18_model_viewer (docs/MODEL_DATA.md), and copy it to build/native/fa18_model_viewer.

It shares the build directory, the 32-bit settings and the options of scripts/build_native.py (-m32 on Linux, LLVM clang-cl
with the Visual Studio x86 SDK on Windows), so it builds incrementally beside the game. Run it from anywhere; with Nix:
nix develop --command python3 scripts/build_model_viewer.py. Then, from the repository root:
build/native/fa18_model_viewer [--adf local/media/fa18.adf] [INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL[,PANX,PANY]]]]]"""
from pathlib import Path
import argparse
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build_native import ROOT, windows_environment

def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--debug', action='store_true',
                        help='Debug build: debug information, no optimisation, separate build directory and output name')
    parser.add_argument('--sdl3-source-dir', type=Path, help='Local SDL3 source tree when SDL3 is not installed')
    parser.add_argument('--clang', action='store_true', help='Build with clang (Linux)')
    args = parser.parse_args()
    configure = []
    environment = None
    flags = ['-m32'] if sys.platform == 'linux' else []
    if sys.platform == 'win32':
        environment, compiler = windows_environment()
        configure += ['-G', 'Ninja', '-DCMAKE_C_COMPILER=' + compiler, '-DCMAKE_CXX_COMPILER=' + compiler,
                      '-DCMAKE_CXX_FLAGS=/clang:--target=i686-pc-windows-msvc']
        flags += ['/clang:--target=i686-pc-windows-msvc', '/clang:-fms-extensions']
    if args.clang and sys.platform != 'win32':
        configure.append('-DCMAKE_C_COMPILER=clang')
    if flags:
        configure.append('-DCMAKE_C_FLAGS=' + ' '.join(flags))
    if args.sdl3_source_dir:
        source = args.sdl3_source_dir.resolve()
        if not (source / 'CMakeLists.txt').is_file():
            parser.error('--sdl3-source-dir must contain SDL3 CMakeLists.txt')
        configure.append('-DFA18_SDL3_SOURCE_DIR=' + str(source))
    if sys.platform == 'linux':
        build = ROOT / ('build/linux32-cmake' + ('-clang' if args.clang else '') + ('-debug' if args.debug else ''))
    else:
        build = ROOT / ('build/native32-cmake' + ('-debug' if args.debug else ''))
    config = 'Debug' if args.debug else 'Release'
    subprocess.run([sys.executable, 'scripts/prune_build_artifacts.py', '--quiet'], cwd=ROOT, check=True)
    subprocess.run(['cmake', '-S', '.', '-B', str(build), '-DBUILD_TESTING=OFF', '-DCMAKE_BUILD_TYPE=' + config, *configure],
                   cwd=ROOT, env=environment, check=True)
    subprocess.run(['cmake', '--build', str(build), '--config', config, '--target', 'fa18_model_viewer', '--parallel', '8'],
                   cwd=ROOT, env=environment, check=True)
    name = 'fa18_model_viewer.exe' if sys.platform == 'win32' else 'fa18_model_viewer'
    source = next((p for p in (build / 'native' / config / name, build / 'native' / name) if p.is_file()), None)
    if source is None:
        raise SystemExit('The build did not produce the model viewer')
    output = ROOT / 'build/native' / name.replace('fa18_model_viewer', 'fa18_model_viewer' + ('_debug' if args.debug else ''))
    output.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, output)
    print(output)

if __name__ == '__main__':
    main()
