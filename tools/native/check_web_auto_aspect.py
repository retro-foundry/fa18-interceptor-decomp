"""Check automatic source geometry through window/fullscreen aspect changes."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright
from PIL import Image
from check_web import observe_scene_uploads

ROOT = Path(__file__).resolve().parents[2]


class QuietHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--directory', type=Path, default=ROOT / 'build/web')
    parser.add_argument('--base', help='Check an existing launcher URL instead of serving a local build')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    server = None
    url = args.base
    if not url:
        server = ThreadingHTTPServer(('127.0.0.1', 0), partial(
            QuietHandler, directory=str(args.directory.resolve())))
        Thread(target=server.serve_forever, daemon=True).start()
        url = f'http://127.0.0.1:{server.server_port}/fa18.html'
    report = {'errors': [], 'cases': [], 'passed': False}
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(executable_path=str(args.browser.resolve()))
            report['browser'] = browser.version
            for choice in ('window', 'screen', '16:9'):
                context = browser.new_context(viewport={'width': 800, 'height': 600},
                                              screen={'width': 1920, 'height': 1080})
                page = context.new_page()
                observe_scene_uploads(page)
                page.add_init_script("""{
                    Object.defineProperty(screen, 'width', {get: () => 800});
                    Object.defineProperty(screen, 'height', {get: () => 600});
                }""")
                page.on('pageerror', lambda error: report['errors'].append(str(error)))
                page.on('console', lambda msg: report['errors'].append(msg.text) if msg.type == 'error' else None)
                page.goto(url)
                page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                page.locator('#display-aspect').select_option(choice)
                page.locator('#files').set_input_files(str(ROOT / 'local/media/fa18.adf'))
                page.wait_for_function("!document.getElementById('start').disabled")
                page.evaluate("Module.arguments.push('--demo','--frames','650','--memory-report','/data/aspect-memory.json')")
                case = {'choice': choice, 'transitions': []}
                report['cases'].append(case)
                page.locator('#start').click()
                page.wait_for_timeout(1600)

                def check(label, width, height, automatic_source):
                    source = automatic_source if choice == 'window' else 376 if choice == 'screen' else 500
                    ratio = max(1.25, width / height) if choice == 'window' else 4 / 3 if choice == 'screen' else 16 / 9
                    page.wait_for_function('size => JSON.stringify(fa18SceneUpload) === JSON.stringify(size)',
                                           arg=[source, 256], timeout=10000)
                    scale = min(width / ratio, height)
                    expected = [round(ratio * scale), round(scale)]
                    page.wait_for_function('size => canvas.width === size[0] && canvas.height === size[1]', arg=expected)
                    page.evaluate('async () => {for(let i=0;i<3;++i) await new Promise(requestAnimationFrame);}')
                    rect = page.locator('#canvas').bounding_box()
                    assert abs(rect['width'] - expected[0]) < .04 and abs(rect['height'] - expected[1]) < .04, (rect, expected)
                    case['transitions'].append(dict(label=label, viewport=[width, height],
                                                     source=[source, 256], drawing=expected,
                                                     fullscreen=page.evaluate('!!document.fullscreenElement')))

                check('initial', 800, 600, 376)
                page.keyboard.press('Alt+Enter')
                page.wait_for_function('!!document.fullscreenElement')
                # Headless fullscreen viewport changes are controlled explicitly,
                # just as the real compositor resizes a foreground fullscreen tab.
                page.set_viewport_size({'width': 1280, 'height': 720})
                check('fullscreen', 1280, 720, 500)
                screenshot = page.screenshot(path=str(args.output / (choice.replace(':', '-') + '-fullscreen.png')))
                image = Image.open(BytesIO(screenshot)).convert('RGB')
                assert image.crop((0, 180, 1280, 720)).getbbox(), 'Game scene is black after fullscreen'
                case['fullscreen_scene_visible'] = True
                page.keyboard.press('Alt+Enter')
                page.wait_for_function('!document.fullscreenElement')
                page.set_viewport_size({'width': 800, 'height': 600})
                check('window-restored', 800, 600, 376)
                page.set_viewport_size({'width': 5826, 'height': 1079})
                check('triple-monitor', 5826, 1079, 1520)
                page.set_viewport_size({'width': 600, 'height': 900})
                check('portrait', 600, 900, 352)
                page.set_viewport_size({'width': 1280, 'height': 720})
                check('landscape-restored', 1280, 720, 500)
                page.wait_for_function("Module.FS.analyzePath('/data/aspect-memory.json').exists", timeout=30000)
                case['memory'] = page.evaluate("JSON.parse(Module.FS.readFile('/data/aspect-memory.json',{encoding:'utf8'}))")
                assert case['memory']['sdl_failures'] == case['memory']['project_gameplay_heap_violations'] == 0
                assert case['memory']['display_width'] == (376 if choice == 'screen' else 500)
                context.close()
            assert not report['errors'], report['errors']
            report['passed'] = True
            browser.close()
    finally:
        if server:
            server.shutdown()
        (args.output / 'report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('Automatic source follows fullscreen/resize; Screen and explicit ratios stay fixed; allocation guards pass')


if __name__ == '__main__':
    main()
