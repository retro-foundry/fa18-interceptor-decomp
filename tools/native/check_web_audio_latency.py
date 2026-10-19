"""Check device-thread PCM, menu/flight continuity, render load and stall recovery."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]


class QuietHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=ROOT / 'build/web')
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--browser', type=Path)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/web-audio-latency')
    parser.add_argument('--audio-rate', type=int, choices=(44100, 48000), default=48000)
    parser.add_argument('--observations', type=int, default=12,
                        help='150 ms observations per playback phase')
    parser.add_argument('--device-scale-factor', type=float, default=1,
                        help='Physical display pixels per CSS pixel')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    server = ThreadingHTTPServer(('127.0.0.1', 0),
                                partial(QuietHandler, directory=str(args.directory.resolve())))
    Thread(target=server.serve_forever, daemon=True).start()
    report = {'audio_rate': args.audio_rate, 'samples': [], 'errors': []}
    try:
        with sync_playwright() as playwright:
            launch = {'headless': True}
            if args.browser:
                launch['executable_path'] = str(args.browser.resolve())
            browser = playwright.chromium.launch(**launch)
            page = browser.new_page(device_scale_factor=args.device_scale_factor)
            page.on('pageerror', lambda error: report['errors'].append(str(error)))
            page.on('console', lambda message: report['errors'].append(message.text)
                    if message.type == 'error' else None)
            page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(args.adf.resolve()))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("rate => Module.arguments.push('--demo', '--audio-rate', String(rate), "
                          "'--wav', '/data/latency.wav')", args.audio_rate)
            page.locator('#start').click()
            page.wait_for_function("Module.fa18Pcm && Module.fa18AudioContext.state === 'running'")
            page.wait_for_timeout(1600)

            def snapshot(phase):
                sample = page.evaluate("""async () => {
                    const state = Module.fa18Pcm;
                    const played = await state.snapshot();
                    if (_fflush(0)) throw new Error('Cannot flush PCM capture');
                    const wave = Module.FS.readFile('/data/latency.wav');
                    const start = 44 + 4 * (played.sourceEnd - 128);
                    const expected = [];
                    for (let i = start; i < start + 512; i += 2) {
                        const word = wave[i] | wave[i + 1] << 8;
                        expected.push(word >= 32768 ? word - 65536 : word);
                    }
                    return {...played, samples: Array.from(played.samples), expected,
                        submitted: state.submitted, rate: state.context.sampleRate,
                        context: state.context.currentTime, base_latency_ms: 1000 * state.context.baseLatency};
                }""")
                actual = sample.pop('samples')
                expected = sample.pop('expected')
                sample['phase'] = phase
                sample['nonzero_frames'] = sum(bool(actual[i] or actual[i + 1])
                                               for i in range(0, len(actual), 2))
                sample['delivery_ms'] = 1000 * (sample['submitted'] - sample['sourceEnd']) / sample['rate']
                report['samples'].append(sample)
                assert actual == expected, ('Device-rendered PCM differs from the exact WAV position', sample)
                return sample

            startup = snapshot('startup')
            assert startup['underrunFrames'] == startup['lateFrames'] == 0, startup
            for phase in ('flight', 'render-load', 'menu', 'recovered'):
                if phase == 'menu':
                    page.keyboard.press('Escape')
                    page.wait_for_timeout(700)
                if phase == 'recovered':
                    page.evaluate("() => { const end = performance.now() + 1800; while (performance.now() < end) {} }")
                    page.wait_for_timeout(700)
                page.evaluate("Module.fa18Pcm.node.port.postMessage({kind: 'reset-metrics'})")
                previous = snapshot(phase)
                for _ in range(args.observations):
                    if phase == 'render-load':
                        # The worklet must actually continue rendering while
                        # the game/UI thread is busy with representative work.
                        page.evaluate("() => { const end = performance.now() + 20; while (performance.now() < end) {} }")
                    page.wait_for_timeout(150)
                    current = snapshot(phase)
                    assert current['renderEnd'] > previous['renderEnd'], 'Device thread did not advance'
                    previous = current
            browser.close()
        assert not report['errors'], report['errors']
        report['max_delivery_ms'] = max(s['delivery_ms'] for s in report['samples'])
        report['underrun_frames'] = max(s['underrunFrames'] for s in report['samples'])
        report['late_frames'] = max(s['lateFrames'] for s in report['samples'])
        assert report['max_delivery_ms'] < 80, report
        assert report['underrun_frames'] == report['late_frames'] == 0, report
        for phase in ('flight', 'render-load', 'menu', 'recovered'):
            assert any(s['nonzero_frames'] for s in report['samples'] if s['phase'] == phase), phase
        print(f"AudioWorklet: {report['max_delivery_ms']:.1f} ms peak; exact device-rendered PCM, "
              'zero missed frames in flight, render load, menu and recovery')
    finally:
        server.shutdown()
        (args.output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
