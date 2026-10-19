"""Check hidden-tab suspension of the WASM loop and its real AudioWorklet."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]


def metrics(snapshot):
    return {key:value for key,value in snapshot.items() if key != 'samples'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--base', help='Deployed launcher URL; default serves build/web')
    parser.add_argument('--audio-rate', choices=('44100', '48000'), default='48000')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-visibility')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    server = None
    url = args.base
    if not url:
        class Handler(SimpleHTTPRequestHandler):
            def log_message(self, *args):
                pass
        server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=str(ROOT/'build/web')))
        Thread(target=server.serve_forever, daemon=True).start()
        url = f'http://127.0.0.1:{server.server_port}/fa18.html'
    errors, samples = [], []
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(headless=True, executable_path=str(args.browser))
            page = browser.new_page()
            page.on('pageerror', lambda error: errors.append(str(error)))
            page.goto(url)
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("rate => Module.arguments.push('--demo','--audio-rate',rate)", args.audio_rate)
            page.locator('#start').click()
            page.wait_for_function("Module.fa18Visibility && Module.fa18Pcm.submitted > 48000")
            # Headless Chrome keeps its targets visible even when another tab
            # is activated. Exercise the Page Visibility boundary explicitly;
            # the WASM loop, clocks and audio device are the production build.
            page.evaluate("""() => {
                window.testHidden = false;
                Object.defineProperty(document, 'hidden', {configurable:true, get:()=>testHidden});
                window.setTestHidden = value => {
                    testHidden = value;
                    document.dispatchEvent(new Event('visibilitychange'));
                };
            }""")
            def snapshot():
                return page.evaluate("""async () => {
                    const s = await Module.fa18Pcm.snapshot();
                    return {...s, samples:Array.from(s.samples), submitted:Module.fa18Pcm.submitted,
                        contextTime:Module.fa18AudioContext.currentTime, origin:Module.fa18Pcm.origin};
                }""")
            for phase in ('flight', 'menu'):
                if phase == 'menu':
                    page.keyboard.press('Escape')
                page.wait_for_timeout(1500)
                before = snapshot()
                page.evaluate('setTestHidden(true)')
                page.wait_for_function("Module.fa18AudioContext.state === 'suspended'")
                frozen = page.evaluate('({time:Module.fa18AudioContext.currentTime,submitted:Module.fa18Pcm.submitted})')
                first_image = page.screenshot()
                page.wait_for_timeout(2200)
                assert frozen == page.evaluate('({time:Module.fa18AudioContext.currentTime,submitted:Module.fa18Pcm.submitted})')
                assert page.screenshot() == first_image, 'Hidden game image changed'
                page.evaluate('setTestHidden(false)')
                page.wait_for_function("Module.fa18AudioContext.state === 'running' && !Module.fa18Visibility.pause")
                resumed = snapshot()
                page.wait_for_timeout(1000)
                after = snapshot()
                advanced = after['submitted'] - frozen['submitted']
                (args.output/f'{phase}.json').write_text(json.dumps({'before':before,'frozen':frozen,
                    'resumed':resumed,'after':after}, indent=2)+'\n')
                assert int(args.audio_rate)*0.8 < advanced < int(args.audio_rate)*1.3, advanced
                assert after['underrunFrames'] == before['underrunFrames'], (metrics(before), metrics(after))
                assert after['lateFrames'] == before['lateFrames'], (metrics(before), metrics(after))
                samples.append({'phase':phase, 'frozen':frozen, 'resumed_frames':advanced,
                    'underrun_frames':after['underrunFrames'], 'late_frames':after['lateFrames'],
                    'nonzero_samples':sum(bool(value) for value in after['samples'])})
            # Queue opposing transitions before suspend/resume promises settle.
            page.evaluate('() => {for(let i=0;i<6;++i) {setTestHidden(true);setTestHidden(false);}}')
            page.wait_for_function("!Module.fa18Visibility.pause && Module.fa18AudioContext.state === 'running'")
            page.wait_for_timeout(1500)
            final = snapshot()
            assert final['submitted'] > after['submitted'] + int(args.audio_rate), metrics(final)
            assert final['underrunFrames'] == after['underrunFrames'], metrics(final)
            assert final['lateFrames'] == after['lateFrames'], metrics(final)
            assert any(s['nonzero_samples'] for s in samples), samples
            assert not errors, errors
            browser.close()
        report = {'url':url, 'audio_rate':int(args.audio_rate), 'visibility_events':'injected',
            'samples':samples, 'rapid_switches':6, 'errors':errors}
        (args.output/'report.json').write_text(json.dumps(report, indent=2)+'\n')
    finally:
        if server:
            server.shutdown()
    print(f'Chrome {args.audio_rate} Hz: hidden flight/menu freeze; clean resume and rapid switches; no additional missed/late PCM')


if __name__ == '__main__':
    main()
