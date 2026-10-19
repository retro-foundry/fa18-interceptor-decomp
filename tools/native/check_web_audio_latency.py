"""Measure delivered browser PCM against its lossless game-clock WAV after a stall."""
import argparse
import base64
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import struct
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
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    server = ThreadingHTTPServer(('127.0.0.1', 0),
                                partial(QuietHandler, directory=str(args.directory.resolve())))
    Thread(target=server.serve_forever, daemon=True).start()
    report = {'audio_rate': args.audio_rate, 'stall_ms': 1800, 'samples': [], 'errors': []}
    try:
        with sync_playwright() as playwright:
            launch = {'headless': True}
            if args.browser:
                launch['executable_path'] = str(args.browser.resolve())
            browser = playwright.chromium.launch(**launch)
            # Use the same output sample rate as the WAV for byte-exact matching.
            page = browser.new_page()
            page.add_init_script("""{
                const rate = SAMPLE_RATE;
                const Original = window.AudioContext;
                window.AudioContext = class extends Original {
                    constructor(options) { super({...options, sampleRate: rate}); }
                };
            }""".replace('SAMPLE_RATE', str(args.audio_rate)))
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
            page.wait_for_function('Module.SDL3?.audio_playback?.scriptProcessorNode')
            page.evaluate("""() => {
                const node = Module.SDL3.audio_playback.scriptProcessorNode;
                const original = node.onaudioprocess;
                window.pcmProbe = null;
                node.onaudioprocess = event => {
                    original(event);
                    const pcm = event.outputBuffer.getChannelData(0);
                    let first = 0;
                    while (first < pcm.length && !pcm[first]) ++first;
                    if (first + 128 > pcm.length) return;
                    // The front of the block precedes the WAV's stdio flush
                    // boundary even when the ring has just run dry.
                    const last = first + 128;
                    window.pcmProbe = {tail: Array.from(pcm.slice(first, last)),
                        trailing_frames: pcm.length - last,
                        playback_ms: 1000 * (event.playbackTime - Module.SDL3.audioContext.currentTime),
                        callback_frames: node.bufferSize};
                };
            }""")
            page.wait_for_timeout(1600)
            for phase in ('normal', 'recovered'):
                if phase == 'recovered':
                    page.evaluate("() => { const end = performance.now() + 1800; while (performance.now() < end) {} }")
                    page.wait_for_timeout(700)
                for _ in range(4):
                    page.wait_for_timeout(250)
                    sample = page.evaluate("""() => {
                        const wave = Module.FS.readFile('/data/latency.wav');
                        // Only the last three seconds are needed. Preserve the
                        // left channel's exact signed-16 bytes, without JSON PCM.
                        const first = Math.max(44, wave.length - 3 * 4 * Module.SDL3.audioContext.sampleRate);
                        const left = new Uint8Array((wave.length - first) / 2);
                        for (let i = first, j = 0; i < wave.length; i += 4) {
                            left[j++] = wave[i]; left[j++] = wave[i + 1];
                        }
                        let binary = '';
                        for (let i = 0; i < left.length; i += 8192)
                            binary += String.fromCharCode(...left.subarray(i, i + 8192));
                        return {...pcmProbe, wave: btoa(binary), rate: Module.SDL3.audioContext.sampleRate};
                    }""")
                    wave = base64.b64decode(sample.pop('wave'))
                    tail = sample.pop('tail')
                    needle = b''.join(struct.pack('<h', round(value * 32768)) for value in tail)
                    match = wave.rfind(needle)
                    if match < 0:
                        (args.output / 'left.pcm').write_bytes(wave)
                        (args.output / 'needle.pcm').write_bytes(needle)
                    assert any(tail) and match >= 0, ('Delivered PCM did not match the game WAV', sample, tail[:8])
                    sample['queued_ms'] = max(0, 1000 * ((len(wave) - match - len(needle)) / 2
                                                       - sample['trailing_frames']) / sample['rate'])
                    sample['phase'] = phase
                    report['samples'].append(sample)
            browser.close()
        assert not report['errors'], report['errors']
        # Includes one 20 ms stdio buffer of uncertainty and the Web Audio
        # callback scheduling lead. The old unbounded queue retains ~1.8 s.
        assert max(s['queued_ms'] + s['playback_ms'] for s in report['samples']) < 200, report['samples']
        print('Browser PCM stays within 200 ms of game audio before and after a 1.8 s stall')
    finally:
        server.shutdown()
        (args.output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
