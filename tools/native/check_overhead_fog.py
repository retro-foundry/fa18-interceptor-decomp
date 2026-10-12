"""The preflight overhead map stays clear while perspective flight retains fog."""

import argparse
import json
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="overhead-fog-", dir=ROOT / "build") as directory:
        work = Path(directory)
        replay = work / "map.e9k"
        replay.write_text(
            "E9K_INPUT_V1\n"
            "F 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\n"
            "F 3000 K 50 0 0 1\nF 3002 K 50 0 0 0\n"
        )

        def render(name, fog, demo):
            save = work / name
            save.mkdir()
            if not demo:
                config = bytearray(78)
                config[5] = 1
                config[30:36] = b"PILOT\0"
                (save / "config").write_bytes(config)
            ppm = work / f"{name}.ppm"
            command = [str(args.runner.resolve()), "--adf", str(ROOT / "local/media/fa18.adf"),
                       "--save-dir", str(save), "--headless", "--frames", "80" if demo else "3500",
                       "--aspect", "16:9", "--atmosphere", fog, "--presentation-ppm", str(ppm)]
            command += ["--demo"] if demo else ["--replay", str(replay)]
            result = subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=30)
            assert result.returncode == 0, result.stderr
            stats = json.loads(result.stdout)
            image = ppm.read_bytes()
            assert image.startswith(b"P6\n500 256\n255\n")
            return stats, image

        map_off, clear_map = render("map-off", "off", False)
        map_on, fog_map = render("map-on", "on", False)
        assert map_off["screen"] == map_on["screen"] == "scene-setup"
        assert map_off["mode"] == map_on["mode"] == 1
        assert clear_map == fog_map, "overhead map changed when fog was enabled"

        flight_off, clear_flight = render("flight-off", "off", True)
        flight_on, fog_flight = render("flight-on", "on", True)
        assert flight_off["scene_frames"] and flight_on["scene_frames"]
        assert clear_flight != fog_flight, "perspective flight lost fog"
    print("Overhead map is clear in both settings; perspective fog still renders")


if __name__ == "__main__":
    main()
