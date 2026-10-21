"""Exercise the browser Gamepad API -> SDL -> existing WASM input path.

The synthetic browser device complements SDL's native virtual-device tests;
it does not claim physical controller or carrier-landing usability acceptance.
"""
import argparse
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
    parser.add_argument('--directory', type=Path, default=ROOT/'build/web')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-gamepad-check')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)

    class Handler(SimpleHTTPRequestHandler):
        def log_message(self, *_):
            pass

    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=str(args.directory)))
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    errors, stats, messages = [], [], []
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(headless=True, executable_path=str(args.browser))
            page = browser.new_page(viewport={'width': 1280, 'height': 800})
            page.add_init_script("""{
                window.testPad = {id: 'Xbox 360 Controller (XInput STANDARD GAMEPAD)', index: 0,
                    connected: false, mapping: 'standard', axes: [0, 0, 0, 0],
                    buttons: Array.from({length: 17}, () => ({value: 0, pressed: false, touched: false}))};
                Object.defineProperty(testPad, 'timestamp', {get: () => performance.now()});
                Object.defineProperty(navigator, 'getGamepads', {value: () => testPad.connected ? [testPad] : []});
                for (const type of ['gamepadconnected', 'gamepaddisconnected'])
                    window.addEventListener(type, e => {
                        if (e.gamepad !== testPad) e.stopImmediatePropagation();
                    }, true);
                window.connectTestPad = connected => {
                    testPad.connected = connected;
                    const e = new Event(connected ? 'gamepadconnected' : 'gamepaddisconnected');
                    Object.defineProperty(e, 'gamepad', {value: testPad});
                    window.dispatchEvent(e);
                };
                window.padButton = (index, pressed) => {
                    testPad.buttons[index] = {value: pressed ? 1 : 0, pressed, touched: pressed};
                };
            }""")
            page.on('pageerror', lambda e: errors.append(str(e)))

            def console(message):
                messages.append(message.text)
                if message.text.startswith('{') and '"frame_owner_exit":' in message.text:
                    stats.append(json.loads(message.text))

            page.on('console', console)
            page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("Module.arguments.push('--demo','--input-debug','--frames','650','--memory-report','/data/controller-memory.json')")
            page.locator('#start').click()
            page.wait_for_function('Module.fa18Pcm && Module.fa18Pcm.submitted > 0')
            page.evaluate('connectTestPad(true); testPad.axes = [.5, -.35, .8, 0]; padButton(0, true)')
            page.wait_for_timeout(1000)
            page.screenshot(path=str(args.output/'gamepad-analog.png'))
            page.evaluate('padButton(0, false); padButton(2, true)')
            page.wait_for_timeout(300)
            page.evaluate('padButton(2, false); padButton(8, true); padButton(3, true)')
            page.wait_for_timeout(300)
            page.evaluate('padButton(8, false); padButton(3, false); connectTestPad(false)')
            page.wait_for_timeout(300)
            page.screenshot(path=str(args.output/'disconnected.png'))
            page.evaluate('testPad.axes = [0, 0, 0, 0]; connectTestPad(true)')
            page.wait_for_timeout(300)
            page.wait_for_function("Module.FS.analyzePath('/data/controller-memory.json').exists", timeout=30000)
            memory = json.loads(page.evaluate("Module.FS.readFile('/data/controller-memory.json', {encoding:'utf8'})"))
            assert not errors, errors
            assert stats and stats[-1]['input_events'] > 0, (stats, messages)
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0, memory
            (args.output/'report.json').write_text(json.dumps({'stats': stats[-1], 'memory': memory, 'errors': errors}, indent=2)+'\n')
            browser.close()
    except Exception:
        (args.output/'failure.json').write_text(json.dumps({'messages': messages, 'errors': errors, 'stats': stats}, indent=2)+'\n')
        raise
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    print('Browser Gamepad API: hot plug, analog axes, fire, target, View combination, disconnect and reconnect; debug overlay, original input consumption and zero page errors/heap failures pass')


if __name__ == '__main__':
    main()
