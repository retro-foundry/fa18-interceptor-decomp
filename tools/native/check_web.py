"""Focused real-browser checks for ADF import, display, audio and pilot saves.

Requires Playwright and its Chromium browser. All media stays local; the HTTP
server serves only build/web and the test uses a fresh browser context.
"""
import argparse
import base64
from functools import partial
import hashlib
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from math import floor
from pathlib import Path
from threading import Thread
import time

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]


class StaticHandler(SimpleHTTPRequestHandler):
    def do_GET(self):
        if (getattr(self.server, 'reject_audio_module', False)
                and self.path == '/fa18-pcm-worklet.js'):
            self.send_error(404, 'Audio module deliberately unavailable')
        else:
            super().do_GET()

    def log_message(self, *_):
        pass


def observe_scene_uploads(page):
    # Inspect the actual SDL texture upload, so a wide CSS rectangle cannot
    # conceal a game that still renders the narrow launch tab's field of view.
    page.add_init_script("""{
        window.fa18SceneUpload = null;
        for (const Context of [window.WebGLRenderingContext, window.WebGL2RenderingContext]) {
            if (!Context) continue;
            const upload = Context.prototype.texSubImage2D;
            Context.prototype.texSubImage2D = function(...args) {
                if (args.length >= 9 && args[5] === 256 && args[4] > 0)
                    window.fa18SceneUpload = [args[4], args[5]];
                return Reflect.apply(upload, this, args);
            };
        }
    }""")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--directory', type=Path, default=ROOT / 'build/web')
    parser.add_argument('--browser', type=Path, help='Use an existing Chromium executable')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/web-check')
    parser.add_argument('--rejected-adf', type=Path,
                        help='Known damaged ADF that the launcher must reject')
    args = parser.parse_args()
    media = args.adf.read_bytes()
    seal = hashlib.sha256(media).hexdigest()
    errors = []
    stats = []
    display_checks = []
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(StaticHandler, directory=str(args.directory.resolve())))
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        with sync_playwright() as playwright:
            launch = {'headless': True}
            if args.browser:
                launch['executable_path'] = str(args.browser.resolve())
            browser = playwright.chromium.launch(**launch)
            # Reproduce launching in a narrow tab on a widescreen monitor.
            context = browser.new_context(viewport={'width': 800, 'height': 600},
                                          screen={'width': 1920, 'height': 1080})
            page = context.new_page()
            observe_scene_uploads(page)
            scene_width = 500  # Native 16:9, 256 rows and the original 10:11 pixels.
            page.on('pageerror', lambda error: errors.append(str(error)))

            def console(message):
                if message.type == 'error':
                    errors.append(message.text)
                elif (message.type == 'log' and message.text.startswith('{')
                      and '"frame_owner_exit":' in message.text):
                    stats.append(json.loads(message.text))

            page.on('console', console)
            url = f'http://127.0.0.1:{server.server_port}/fa18.html'

            def ready():
                page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                # This regression explicitly qualifies monitor-selected source
                # widths. Automatic window sizing has its own browser check.
                page.locator('#display-aspect').select_option('screen')

            def load_disk(drop=False):
                if drop:
                    # Dispatch a real browser File/DataTransfer through the drop handler.
                    page.evaluate("""encoded => {
                        const bytes = Uint8Array.from(atob(encoded), c => c.charCodeAt(0));
                        const transfer = new DataTransfer();
                        transfer.items.add(new File([bytes], 'flight.adf'));
                        document.getElementById('launcher').dispatchEvent(new DragEvent('drop', {dataTransfer: transfer, bubbles: true}));
                    }""", base64.b64encode(media).decode())
                else:
                    page.locator('#files').set_input_files(str(args.adf.resolve()))
                page.wait_for_function("!document.getElementById('start').disabled")

            def check_display():
                viewport = page.evaluate("""() => {
                    const v = window.visualViewport;
                    return {width: v ? v.width : innerWidth,
                            height: v ? v.height : innerHeight,
                            x: v ? v.offsetLeft : 0, y: v ? v.offsetTop : 0,
                            density: devicePixelRatio * (v ? v.scale : 1)};
                }""")
                aspect = page.evaluate('displayAspect')
                scale = min(viewport['width'] / aspect[0], viewport['height'] / aspect[1])
                fitted = [aspect[0] * scale, aspect[1] * scale]
                available = [viewport['width'], viewport['height']]
                density = viewport['density']
                buffer = [max(1, min(int(limit * density), int(value * density + 0.5)))
                          for value, limit in zip(fitted, available)]
                expected = [value / density for value in buffer]
                page.wait_for_function("size => Module.ctx && canvas.width === size[0] && canvas.height === size[1]", arg=buffer)
                # Let the running renderer present after the CSS resize and
                # prove that the final GPU resampling fits physical display pixels.
                page.evaluate("async () => { for (let i = 0; i < 3; ++i) await new Promise(requestAnimationFrame); }")
                rect = page.locator('#canvas').bounding_box()
                # Chromium lays out fractional sizes in 1/64 CSS-pixel units.
                tolerance = 1 / 32
                assert rect and abs(rect['width'] - expected[0]) <= tolerance and abs(rect['height'] - expected[1]) <= tolerance, (viewport, rect, expected)
                origin = [floor((limit * density - pixels) / 2) / density
                          for limit, pixels in zip(available, buffer)]
                assert abs(rect['x'] - viewport['x'] - origin[0]) <= tolerance, (viewport, rect)
                assert abs(rect['y'] - viewport['y'] - origin[1]) <= tolerance, (viewport, rect)
                assert rect['x'] >= viewport['x'] - tolerance and rect['y'] >= viewport['y'] - tolerance, (viewport, rect)
                assert rect['x'] + rect['width'] <= viewport['x'] + viewport['width'] + tolerance, (viewport, rect)
                assert rect['y'] + rect['height'] <= viewport['y'] + viewport['height'] + tolerance, (viewport, rect)
                drawing = page.evaluate("""() => ({size: [Module.ctx.drawingBufferWidth, Module.ctx.drawingBufferHeight],
                    viewport: Array.from(Module.ctx.getParameter(Module.ctx.VIEWPORT))})""")
                assert drawing['size'] == buffer, drawing
                x, y, width, height = drawing['viewport']
                assert 0 <= x <= x + width <= buffer[0] and 0 <= y <= y + height <= buffer[1], drawing
                assert page.evaluate('window.fa18SceneUpload') == [scene_width, 256], 'Game view no longer matches screen aspect'
                display_checks.append({'visible': viewport, 'canvas': rect, 'drawing': drawing,
                                       'device_scale_factor': page.evaluate('devicePixelRatio'),
                                       'screen': page.evaluate('[screen.width, screen.height]'),
                                       'scene_upload': page.evaluate('window.fa18SceneUpload')})

            def watch_buffer():
                page.wait_for_function('Module.fa18CanvasWidth > 0 && Module.fa18CanvasHeight > 0 && Module.ctx')
                assert page.evaluate('[Module.fa18AspectWidth, Module.fa18AspectHeight]') == [scene_width * 10, 256 * 11], 'Source geometry changed with the tab'
                page.wait_for_function('size => JSON.stringify(window.fa18SceneUpload) === JSON.stringify(size)', arg=[scene_width, 256])

            page.goto(url)
            ready()
            assert page.locator('#start').is_disabled()
            for name, payload, reason in [('wrong.txt', b'x', '.adf disk image'),
                                          ('damaged.adf', bytes(len(media)), 'unsupported or damaged disk')]:
                page.locator('#files').set_input_files({'name': name, 'mimeType': 'application/octet-stream', 'buffer': payload})
                page.wait_for_function("text => document.getElementById('status').textContent.includes(text)", arg=reason)
                assert page.locator('#start').is_disabled()
            if args.rejected_adf:
                page.locator('#files').set_input_files(str(args.rejected_adf.resolve()))
                page.wait_for_function("document.getElementById('status').textContent.includes('unsupported or damaged disk')")
                assert page.locator('#start').is_disabled()
            load_disk(drop=True)
            # Leave enough bounded play time for GPU readback and repeated
            # resizes on slower browser backends before collecting diagnostics.
            page.evaluate("Module.arguments.push('--demo', '--frames', '1500', '--memory-report', '/data/memory.json')")
            page.locator('#start').click()
            page.wait_for_function("Module.fa18AudioContext.state === 'running' && Module.fa18Pcm")
            watch_buffer()
            check_display()
            for width, height in [(1280, 800), (1200, 800), (1024, 768), (1680, 720),
                                  (1600, 450), (480, 270), (320, 180), (256, 144),
                                  (200, 80), (80, 40), (800, 1200), (1, 1), (640, 360)]:
                page.set_viewport_size({'width': width, 'height': height})
                check_display()
            page.screenshot(path=str(output / 'small-flight.png'))
            session = context.new_cdp_session(page)
            session.send('Emulation.setPageScaleFactor', {'pageScaleFactor': 2})
            page.wait_for_function('visualViewport.scale === 2')
            check_display()
            page.set_viewport_size({'width': 480, 'height': 270})
            check_display()
            page.screenshot(path=str(output / 'zoom-flight.png'))
            session.send('Emulation.setPageScaleFactor', {'pageScaleFactor': 1})
            page.wait_for_function('visualViewport.scale === 1')
            # Repeated shrinks update physical output without changing the game view.
            for width, height in [(1600, 450), (800, 450), (480, 270), (320, 180)]:
                page.set_viewport_size({'width': width, 'height': height})
            check_display()
            page.keyboard.press('ArrowLeft')
            page.keyboard.press('ArrowRight')
            page.keyboard.press('Alt+Enter')
            page.wait_for_function("document.fullscreenElement === document.getElementById('game-viewport')")
            check_display()
            page.keyboard.press('F11')
            page.wait_for_function("document.fullscreenElement === null")
            check_display()
            page.set_viewport_size({'width': 1280, 'height': 720})
            check_display()
            page.screenshot(path=str(output / 'flight.png'))
            page.keyboard.press('Escape')
            page.wait_for_function("Module.FS.analyzePath('/data/memory.json').exists", timeout=60000)
            memory = json.loads(page.evaluate("Module.FS.readFile('/data/memory.json', {encoding: 'utf8'})"))
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0, memory
            assert memory['sdl_gameplay_growth_bytes'] == 0, memory
            assert stats[-1]['scene_frames'] > 0 and stats[-1]['audio_device'], stats
            assert stats[-1]['screen'] == 'menu', stats[-1]
            assert stats[-1]['nonzero_sample_frames'] > 0 and stats[-1]['input_events'] > 0, stats

            # Start the original first-tour flow, enter a callsign with actual
            # SDL keyboard events, then reload while the game is still running.
            page.reload()
            ready()
            assert not page.evaluate("Module.FS.analyzePath('/data/fa18.adf').exists"), 'ADF persisted across reload'
            page.evaluate("Module.FS.writeFile('/save/config', new Uint8Array(78))")
            load_disk()
            page.locator('#start').click()
            page.wait_for_timeout(300)
            page.keyboard.press('Space')
            # The original-paced title fade takes 138 PAL ticks before the
            # credits appear. A second key acknowledges that separate screen.
            page.wait_for_timeout(3000)
            page.keyboard.press('Space')
            # C32CEE's original welcome/prompt sequence owns this interval.
            # Existing native frontend fixture enters its first character
            # 600 PAL ticks after acknowledging the title (12 seconds).
            deadline = time.monotonic() + 12
            while time.monotonic() < deadline:
                page.wait_for_timeout(500)
                assert page.locator('#launcher').is_hidden(), page.locator('#status').inner_text()
            page.keyboard.type('PILOX', delay=100)
            page.keyboard.press('Backspace')
            page.keyboard.type('T')
            page.keyboard.press('Enter')
            page.wait_for_function("""() => {
                const saved = Module.FS.readFile('/save/config');
                return saved[5] === 1 && String.fromCharCode(...saved.slice(30, 36)) === 'PILOT\\0';
            }""", timeout=15000)
            saved = page.evaluate("Array.from(Module.FS.readFile('/save/config'))")
            assert len(saved) == 78
            # The completed original file close must store the exact bytes;
            # no manual persistence call may conceal a missing save hook.
            encoded = page.evaluate("localStorage.getItem('fa18-interceptor:pilot-config')")
            assert base64.b64decode(encoded) == bytes(saved)
            # The native graphics submenu writes through the runtime-safe file
            # path; the browser callback must persist that choice independently.
            page.wait_for_timeout(10000)
            page.screenshot(path=str(output / 'menu.png'))
            page.keyboard.press('9')
            page.wait_for_timeout(200)
            page.keyboard.press('2')
            page.wait_for_function("localStorage.getItem('fa18-interceptor:graphics') === '1'", timeout=10000)
            assert page.evaluate("Module.FS.readFile('/save/graphics', {encoding: 'utf8'})") == '1'
            page.screenshot(path=str(output / 'graphics.png'))
            page.keyboard.press('Escape')
            page.reload()
            ready()
            assert page.evaluate("Array.from(Module.FS.readFile('/save/config'))") == saved
            assert page.evaluate("Module.FS.readFile('/save/graphics', {encoding: 'utf8'})") == '1'
            assert not page.evaluate("Module.FS.analyzePath('/data/fa18.adf').exists")
            page.evaluate("localStorage.setItem('fa18-interceptor:pilot-config', btoa('damaged'))")
            page.reload()
            page.wait_for_function("document.getElementById('status').textContent.includes('expected 78')")
            assert page.locator('#start').is_disabled()
            assert not errors, errors
            context.close()
            # Source renderer widths independently established for these display
            # ratios. The launch tab deliberately has a different aspect ratio.
            # Include 43:18 to catch rounding to a nearby common ratio.
            for width, height, scene_width, tab_width, tab_height in [
                    (1920, 1080, 500, 800, 600), (1920, 1200, 450, 480, 800),
                    (1440, 960, 422, 320, 180), (1600, 1200, 376, 640, 360),
                    (2520, 1080, 658, 800, 600), (3840, 1080, 1002, 480, 800),
                    (3440, 1440, 672, 800, 600), (1280, 1024, 352, 640, 360),
                    (1080, 1920, 352, 800, 600), (5760, 1080, 1502, 800, 600),
                    (6480, 1080, 1690, 800, 600),
                    (5880, 1080, 1534, 800, 600),
                    (7680, 1080, 2002, 800, 600),
                    (6016, 1080, 1568, 800, 600),
                    (10800, 1080, 2816, 800, 600)]:
                context = browser.new_context(viewport={'width': tab_width, 'height': tab_height},
                                              screen={'width': width, 'height': height}, device_scale_factor=2)
                page = context.new_page()
                observe_scene_uploads(page)
                page.on('pageerror', lambda error: errors.append(str(error)))
                page.on('console', console)
                page.goto(url)
                ready()
                load_disk()
                page.evaluate("Module.arguments.push('--demo')")
                page.locator('#start').click()
                watch_buffer()
                check_display()
                if width in (5760, 5880, 6480, 7680, 6016):
                    # Matching arbitrary/combined desktops must fill every
                    # physical pixel, including ratios beyond the old cap.
                    page.set_viewport_size({'width': width, 'height': height})
                    check_display()
                    rect = page.locator('#canvas').bounding_box()
                    assert rect == {'x': 0, 'y': 0, 'width': width, 'height': height}, rect
                    drawing = display_checks[-1]['drawing']
                    assert drawing['viewport'] == [0, 0, *drawing['size']], drawing
                    page.keyboard.press('F11')
                    page.wait_for_function('!!document.fullscreenElement')
                    check_display()
                    assert page.locator('#canvas').bounding_box() == rect
                    drawing = display_checks[-1]['drawing']
                    assert drawing['viewport'] == [0, 0, *drawing['size']], drawing
                    page.keyboard.press('F11')
                    page.wait_for_function('!document.fullscreenElement')
                page.set_viewport_size({'width': 320, 'height': 180})
                check_display()
                session = context.new_cdp_session(page)
                session.send('Emulation.setPageScaleFactor', {'pageScaleFactor': 2})
                page.wait_for_function('visualViewport.scale === 2')
                check_display()
                page.set_viewport_size({'width': 800, 'height': 1200})
                check_display()
                context.close()
            assert not errors, errors
            audio_failures = []
            for failure, expected in [('missing-module', 'Cannot open browser PCM'),
                                      ('processor', 'AudioWorklet processor failed')]:
                context = browser.new_context()
                page = context.new_page()
                server.reject_audio_module = failure == 'missing-module'
                page.goto(url)
                ready()
                load_disk()
                page.evaluate("Module.arguments.push('--demo')")
                page.locator('#start').click()
                if failure == 'processor':
                    page.wait_for_function('Module.fa18Pcm && Module.fa18Pcm.submitted > 0')
                    # A failed device must report its error even if no transport
                    # buffer is available; otherwise capacity polling can hang.
                    page.evaluate("Module.fa18Pcm.free = 0; Module.fa18Pcm.node.onprocessorerror()")
                page.wait_for_function("text => document.getElementById('status').textContent.includes(text)",
                                       arg=expected)
                assert page.locator('#launcher').is_visible()
                audio_failures.append(failure)
                context.close()
            server.reject_audio_module = False
            (output / 'report.json').write_text(json.dumps({
                'browser': browser.version, 'adf_sha256': seal,
                'demo': stats[-1], 'memory': memory,
                'pilot_save_bytes': len(saved),
                'pilot_save_sha256': hashlib.sha256(bytes(saved)).hexdigest(),
                'storage': 'localStorage', 'reload_exact': True,
                'fog_reloaded': True,
                'display_checks': display_checks,
                'runtime_errors': errors,
                'audio_failures_reported': audio_failures,
            }, indent=2) + '\n')
            browser.close()
    except Exception:
        (output / 'failure.json').write_text(json.dumps({'runtime_errors': errors, 'stats': stats}, indent=2) + '\n')
        if 'page' in locals() and not page.is_closed():
            try:
                page.screenshot(path=str(output / 'failure.png'), timeout=5000)
            except Exception as error:
                print(f'Could not capture failed browser page: {error}')
        raise
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    assert hashlib.sha256(args.adf.read_bytes()).hexdigest() == seal
    print('Browser ADF drop/chooser/rejection, screen-selected actual scene widths in narrow/portrait tabs, '
          'physical-pixel output through small/rapid/high-DPI/zoom resize, '
          'fullscreen, keyboard, audible PCM, allocation guards, pilot save and fog localStorage reload pass; ADF unchanged')


if __name__ == '__main__':
    main()
