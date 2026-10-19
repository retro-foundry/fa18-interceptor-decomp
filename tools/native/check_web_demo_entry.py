"""Check ordinary title/menu flight entry in Chromium, without --demo."""
import argparse
import base64
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--base', help='Existing launcher URL; otherwise serve build/web locally')
    parser.add_argument('--adf', type=Path, default=ROOT/'local/media/fa18.adf')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-demo-entry')
    parser.add_argument('--fog', choices=('on', 'off'), default='on')
    parser.add_argument('--mode', choices=('demo', 'free-flight'), default='demo')
    parser.add_argument('--location', choices=('0', '1', '2', '3', '4'), default='0')
    parser.add_argument('--aircraft', choices=('1', '2'), default='1')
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
    errors, messages, stats = [], [], []
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(headless=True, executable_path=str(args.browser))
            page = browser.new_page(viewport={'width':1280, 'height':800}, screen={'width':1280, 'height':800})
            page.on('pageerror', lambda error: errors.append(str(error)))
            def console(message):
                messages.append(message.text)
                if message.text.startswith('{') and '"frame_owner_exit":' in message.text:
                    stats.append(json.loads(message.text))
            page.on('console', console)
            page.goto(url)
            # Same 78-byte completed-enlistment fixture as check_frontend.py.
            pilot = bytearray(78);pilot[5] = 1;pilot[30:36] = b'PILOT\0'
            page.evaluate('v=>{localStorage.setItem("fa18-interceptor:pilot-config",v[0]);localStorage.setItem("fa18-interceptor:graphics",v[1]);}',
                          [base64.b64encode(pilot).decode(), '1' if args.fog=='on' else '0'])
            page.reload()
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(args.adf.resolve()))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("frames=>Module.arguments.push('--frames',String(frames),'--memory-report','/data/demo-entry-memory.json')",2600 if args.mode=='free-flight' else 2000)
            page.locator('#start').click()
            page.wait_for_timeout(300)
            page.keyboard.press('Space')
            page.wait_for_timeout(3000)
            page.keyboard.press('Space')
            page.wait_for_timeout(12000)
            page.screenshot(path=str(args.output/'menu.png'))
            page.keyboard.press('2' if args.mode=='free-flight' else '1')
            if args.mode=='free-flight':
                page.wait_for_timeout(14000)
                page.screenshot(path=str(args.output/'location.png'))
                page.keyboard.press(args.location)
                if args.location!='4':
                    page.wait_for_timeout(6500)
                    page.screenshot(path=str(args.output/'aircraft.png'))
                    page.keyboard.press(args.aircraft)
            # The old renderer aborts on the first isolated startup image.
            page.wait_for_function("Module.FS.analyzePath('/data/demo-entry-memory.json').exists || document.getElementById('status').textContent.startsWith('Game stopped:')", timeout=60000)
            assert not errors and not any('native data range invalid' in m for m in messages), (errors, messages)
            assert stats and stats[-1]['screen']=='scene-setup' and stats[-1]['mode']==(1 if args.mode=='free-flight' else 3), stats
            assert stats[-1]['scene_selected'] and stats[-1]['scene_frames']>100, stats[-1]
            assert stats[-1]['nonzero_sample_frames']>0 and stats[-1]['audio_device'], stats[-1]
            memory = json.loads(page.evaluate("Module.FS.readFile('/data/demo-entry-memory.json',{encoding:'utf8'})"))
            assert memory['project_gameplay_heap_violations']==memory['sdl_failures']==0, memory
            # This route includes SDL's first title-to-flight transition.
            # Record its pool growth separately from project heap violations;
            # all requests must stay within the existing fixed startup arena.
            assert memory['sdl_startup_bytes']<=memory['sdl_peak_bytes']<=memory['sdl_arena_bytes'], memory
            (args.output/'report.json').write_text(json.dumps({'url':url,'mode':args.mode,'location':args.location,'aircraft':args.aircraft,'fog':args.fog,'stats':stats,'memory':memory,'errors':errors}, indent=2)+'\n')
            browser.close()
    except Exception:
        (args.output/'failure.json').write_text(json.dumps({'errors':errors,'messages':messages}, indent=2)+'\n')
        raise
    finally:
        if server:
            server.shutdown()
    print(f'Chrome menu flight entry ({args.mode}, location {args.location}, aircraft {args.aircraft}, fog {args.fog}): selected flight runs; zero page errors/heap violations')


if __name__ == '__main__':
    main()
