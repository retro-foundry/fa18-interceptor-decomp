"""Build the browser game with an activated Emscripten SDK and Ninja."""
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def main():
    emcmake = shutil.which("emcmake")
    if not emcmake:
        raise SystemExit("Activate the Emscripten SDK before building the browser game")
    # Use the SDK's Python entry directly on Windows, avoiding shell quoting.
    entry = Path(emcmake).with_suffix(".py")
    configure = [sys.executable, str(entry)] if entry.is_file() else [emcmake]
    build = ROOT / "build/web-cmake"
    subprocess.run([sys.executable, "scripts/prune_build_artifacts.py", "--quiet"], cwd=ROOT, check=True)
    subprocess.run(configure + ["cmake", "-S", ".", "-B", str(build), "-G", "Ninja",
                               "-DBUILD_TESTING=OFF", "-DCMAKE_BUILD_TYPE=Release"], cwd=ROOT, check=True)
    subprocess.run(["cmake", "--build", str(build), "--target", "fa18_native", "--parallel", "8"], cwd=ROOT, check=True)
    output = ROOT / "build/web"
    output.mkdir(parents=True, exist_ok=True)
    for name in ("fa18.html", "fa18.js", "fa18.wasm", "fa18-pcm-worklet.js", "retro-foundry.png", "gamepad-controls.svg",
                 "flight-controls.js", "controller-overlay.js", "flightstick-controls.svg", "hotas-controls.svg",
                 "flightstick-controls.png", "hotas-controls.png"):
        source = build / "native" / name
        if not source.is_file():
            raise SystemExit(f"Browser build did not produce {source.name}")
        shutil.copy2(source, output / source.name)
    print(output / "fa18.html")


if __name__ == "__main__":
    main()
