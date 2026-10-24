"""Focused controller-learning and privacy-safe display checks in a real browser.

Synthetic controllers test exposure, release/press edges and permissions errors;
they do not qualify a physical Flightstick or HOTAS driver. The actual WASM
renderer then runs with an explicit widescreen ratio and restricted screen data.
"""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright
from check_web_flightstick import frame
from check_web import observe_scene_uploads

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--directory', type=Path, default=ROOT / 'build/web')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    class Handler(SimpleHTTPRequestHandler):
        def log_message(self, *_):
            pass
    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=str(args.directory.resolve())))
    Thread(target=server.serve_forever, daemon=True).start()
    report = {'errors': [], 'passed': False}
    try:
        with sync_playwright() as playwright:
            browser = playwright.chromium.launch(executable_path=str(args.browser.resolve()))
            report['browser'] = browser.version
            page = browser.new_page(viewport={'width': 1280, 'height': 720}, screen={'width': 1920, 'height': 1080})
            observe_scene_uploads(page)
            page.on('pageerror', lambda error: report['errors'].append(str(error)))
            page.on('console', lambda message: report['errors'].append(message.text) if message.type == 'error' else None)
            page.add_init_script("""{
                window.reportedScreen = {width: screen.width, height: screen.height};
                Object.defineProperty(screen, 'width', {get: () => 800});
                Object.defineProperty(screen, 'height', {get: () => 600});
                window.exposed = true; window.denied = false;
                window.stick = {id:'Synthetic Flightstick', index:0, connected:true, mapping:'',
                    axes:[0,0,1], buttons:Array.from({length:16}, () => ({pressed:false,value:0}))};
                Object.defineProperty(navigator, 'getGamepads', {value: () => {
                    if (denied) throw new DOMException('Gamepad permission denied', 'SecurityError');
                    return exposed ? [stick] : [];
                }});
            }""")
            url = f'http://127.0.0.1:{server.server_port}/fa18.html'
            page.goto(url)
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            report['reported_screen'] = page.evaluate('reportedScreen')
            page.locator('#controller-button').click()
            page.locator('#flight-family').select_option('other')
            page.locator('#flight-buttons > summary').click()
            # A held control must become learnable after release and a new press.
            frame(page, 'stick.buttons[7]={pressed:true,value:1}')
            page.locator('#flight-learn-buttons-0').click()
            frame(page, 'stick.buttons[7]={pressed:false,value:0}')
            frame(page, 'stick.buttons[7]={pressed:true,value:1}')
            assert 'Button 8' in page.locator('#flight-value-buttons-0').inner_text(), 'Released initial button could not be learned'
            frame(page, 'stick.buttons[7]={pressed:false,value:0}')
            report['held_button_relearned'] = True
            # Both kinds of learning expose their actual pending state.
            axis = page.locator('#flight-learn-axes-roll')
            axis.click()
            assert axis.get_attribute('aria-pressed') == 'true'
            assert axis.inner_text() == 'Listening…'
            assert axis.evaluate('e => getComputedStyle(e).backgroundColor') == 'rgb(244, 185, 66)'
            page.locator('#flight-finish').click()
            assert 'full range' in page.locator('#flight-status').inner_text()
            page.locator('#flight-cancel-learning').click()
            assert axis.get_attribute('aria-pressed') == 'false' and axis.inner_text() == 'Learn'
            axis.click()
            for value in (1, -1, 0):
                frame(page, f'stick.axes[0]={value}')
            page.locator('#flight-finish').click()
            assert 'Axis 1' in page.locator('#flight-value-axes-roll').inner_text()
            assert axis.get_attribute('aria-pressed') == 'false'
            page.locator('#flight-learn-buttons-1').click()
            page.locator('#controller-apply').click()
            assert 'axis sweep' not in page.locator('#controller-error').inner_text()
            assert 'Cancel learning' in page.locator('#controller-error').inner_text()
            page.locator('#flight-cancel-learning').click()
            report['amber_and_cancel'] = True
            # Initial privacy gating is visible on this site and discovery recovers.
            axis.click()
            frame(page, 'exposed=false')
            assert axis.get_attribute('aria-pressed') == 'false'
            page.locator('#controller-detect').click()
            assert 'press a controller button' in page.locator('#controller-devices').inner_text()
            frame(page, 'exposed=true')
            page.wait_for_function("document.getElementById('controller-devices').textContent.includes('Synthetic Flightstick')")
            frame(page, 'denied=true')
            assert 'permission denied' in page.locator('#controller-devices').inner_text()
            axis.click()
            assert 'permission denied' in page.locator('#flight-status').inner_text()
            assert axis.get_attribute('aria-pressed') == 'false'
            frame(page, 'denied=false')
            page.wait_for_function("document.getElementById('controller-devices').textContent.includes('Synthetic Flightstick')")
            report['discovery_and_access_recovery'] = True
            page.locator('#controller-cancel').click()
            # Default automatic sizing follows the window despite restricted screen data.
            assert page.locator('#display-aspect').input_value() == 'window'
            assert page.evaluate('launchAspect()') == [1280, 720]
            page.locator('#display-aspect').select_option('screen')
            assert page.evaluate('launchAspect()') == [800, 600]
            page.locator('#display-aspect').select_option('window')
            assert page.evaluate('launchAspect()') == [1280, 720]
            page.locator('#display-aspect').select_option('16:9')
            page.reload()
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            assert page.locator('#display-aspect').input_value() == '16:9'
            report['aspect_reload_equal'] = True
            # Exercise the new automatic path in WASM, not just its UI calculation.
            page.locator('#display-aspect').select_option('window')
            page.locator('#files').set_input_files(str(ROOT / 'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("Module.arguments.push('--demo','--frames','150','--memory-report','/data/compat-memory.json')")
            page.locator('#start').click()
            page.wait_for_function("Module.FS.analyzePath('/data/compat-memory.json').exists || document.getElementById('launcher').classList.contains('error')", timeout=30000)
            assert page.evaluate("Module.FS.analyzePath('/data/compat-memory.json').exists"), page.locator('#status').inner_text()
            memory = page.evaluate("JSON.parse(Module.FS.readFile('/data/compat-memory.json',{encoding:'utf8'}))")
            assert memory['display_width'] == 500, memory
            assert page.evaluate('fa18SceneUpload') == [500, 256], 'Actual scene upload is not widescreen'
            assert not memory['project_gameplay_heap_violations'] and not memory['sdl_failures']
            report['memory'] = memory
            assert not report['errors'], report['errors']
            report['passed'] = True
            browser.close()
    finally:
        server.shutdown()
        server.server_close()
        (args.output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
    print('Held-button learning, amber state/cancel, local controller discovery, access recovery and restricted-screen widescreen rendering pass')


if __name__ == '__main__':
    main()
