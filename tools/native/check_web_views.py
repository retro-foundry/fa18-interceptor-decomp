"""Capture the reported triple-monitor cockpit/text case through normal input.

Images require visual inspection; allocation and flight-entry guards are checked
automatically. Uses the same completed-enlistment save as check_web_demo_entry.
"""
import argparse
import base64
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
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--browser-arg', action='append', default=[])
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/web-views')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(
        QuietHandler, directory=str(ROOT / 'build/web')))
    Thread(target=server.serve_forever, daemon=True).start()
    report = {'errors': [], 'stats': [], 'browser_args': args.browser_arg,
              'viewport': [5826, 1079], 'visual_inspection_required': True}
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(executable_path=str(args.browser.resolve()),
                                        args=args.browser_arg)
            report['browser'] = browser.version
            page = browser.new_page(viewport={'width': 5826, 'height': 1079})
            page.on('pageerror', lambda error: report['errors'].append(str(error)))

            def console(message):
                if message.text.startswith('{') and '"frame_owner_exit":' in message.text:
                    report['stats'].append(json.loads(message.text))

            page.on('console', console)
            page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            pilot = bytearray(78)
            pilot[5] = 1
            pilot[30:36] = b'PILOT\0'
            page.evaluate("v => localStorage.setItem('fa18-interceptor:pilot-config', v)",
                          base64.b64encode(pilot).decode())
            page.reload()
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(args.adf.resolve()))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("Module.arguments.push('--frames','4000','--memory-report','/data/views-memory.json')")
            page.locator('#start').click()
            page.wait_for_timeout(300)
            page.keyboard.press('Space')
            page.wait_for_timeout(3000)
            page.keyboard.press('Space')
            page.wait_for_timeout(12000)
            page.keyboard.press('2')
            page.wait_for_timeout(14000)
            page.screenshot(path=str(args.output / 'clearance.png'))
            page.keyboard.press('2')
            page.wait_for_timeout(6500)
            page.keyboard.press('1')
            page.wait_for_timeout(20000)

            def capture(name):
                page.screenshot(path=str(args.output / (name + '.png')))

            capture('forward')
            page.keyboard.press('NumpadEnter')
            page.wait_for_timeout(600)
            capture('external')
            page.screenshot(path=str(args.output / 'external-readouts.png'),
                            clip={'x': 2300, 'y': 950, 'width': 1200, 'height': 129})
            page.keyboard.press('Numpad6')
            page.wait_for_timeout(150)
            capture('external-right')
            page.keyboard.press('NumpadEnter')
            page.wait_for_timeout(400)
            page.keyboard.press('Numpad8')
            page.wait_for_timeout(400)
            for _ in range(6):
                page.keyboard.press('Numpad6')
                page.wait_for_timeout(150)
            capture('rear-via-right')
            page.keyboard.press('Numpad8')
            page.wait_for_timeout(400)
            for _ in range(6):
                page.keyboard.press('Numpad4')
                page.wait_for_timeout(150)
            capture('rear-via-left')
            page.wait_for_function("Module.FS.analyzePath('/data/views-memory.json').exists", timeout=90000)
            report['memory'] = json.loads(page.evaluate(
                "Module.FS.readFile('/data/views-memory.json', {encoding:'utf8'})"))
            assert not report['errors'], report['errors']
            memory = report['memory']
            assert memory['display_width'] == 1520, memory
            assert memory['sdl_failures'] == memory['project_gameplay_heap_violations'] == 0, memory
            assert report['stats'] and report['stats'][-1]['scene_frames'] > 100, report['stats']
            assert report['stats'][-1]['mode'] == 1, report['stats'][-1]
            report['passed'] = True
            browser.close()
    finally:
        server.shutdown()
        (args.output / 'report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('Browser 5826x1079: forward/external/rear captures; flight and allocation guards pass')


if __name__ == '__main__':
    main()
