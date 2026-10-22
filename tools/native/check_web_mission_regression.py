"""Replay selected qualified mission flights in the actual browser WASM.

Checks final RAM, earned pilot bytes, menu return, allocation guards and cold
Next Mission through localStorage. Inputs and initial logs are the sealed
desktop qualification; no flight state or outcome is supplied to the game.
Requires Playwright and Chromium. Game media stays local.
"""
import argparse
from functools import partial
import gzip
import hashlib
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]


def sha(data):
    return hashlib.sha256(data).hexdigest()


class StaticHandler(SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def replay(page, adf, controls, frames):
    page.locator('#files').set_input_files(str(adf.resolve()))
    page.wait_for_function("!document.getElementById('start').disabled")
    page.evaluate("""v => {
        Module.FS.writeFile('/data/flight.e9k', v.controls);
        Module.arguments.push('--headless', '--simulation-hz', '60',
            '--render-hz', '10', '--demo-corrections', 'off', '--frames', String(v.frames),
            '--replay', '/data/flight.e9k', '--data-out', '/data/final.dat',
            '--memory-report', '/data/memory.json');
        setTimeout(() => document.getElementById('start').click(), 0);
    }""", dict(controls=controls, frames=frames))
    page.wait_for_function("""Module.FS.analyzePath('/data/memory.json').exists ||
        document.getElementById('launcher').classList.contains('error')""", timeout=240000)
    return page.evaluate("""() => ({
        status: document.getElementById('status').textContent,
        memory: Module.FS.analyzePath('/data/memory.json').exists
            ? JSON.parse(Module.FS.readFile('/data/memory.json', {encoding:'utf8'})) : null,
        saved: Array.from(Module.FS.readFile('/save/config')),
        stored: localStorage.getItem('fa18-interceptor:pilot-config')
    })""")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=ROOT / 'build/web')
    parser.add_argument('--page', choices=('fa18.html', 'index.html'), default='fa18.html')
    parser.add_argument('--adf', type=Path, default=ROOT / 'local/media/fa18.adf')
    parser.add_argument('--fixtures', type=Path,
                        default=ROOT / 'tools/native/fixtures/browser-missions-60-2026-10-22')
    parser.add_argument('--modes', type=int, choices=range(3, 9), nargs='+', default=[5, 6, 7, 8])
    parser.add_argument('--browser', type=Path, help='Use an existing Chromium executable')
    parser.add_argument('--output', type=Path, default=ROOT / 'build/web-later-missions')
    args = parser.parse_args()
    manifest = json.loads((args.fixtures / 'qualification.json').read_text())
    assert manifest['simulation_hz'] == 60
    assert set(args.modes) <= {case['mode'] for case in manifest['cases']}, 'Requested mission fixture missing'
    assert sha(args.adf.read_bytes()) == manifest['adf_sha256']
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    if (output / 'qualification.json').exists():
        raise ValueError('Choose a fresh output directory; previous results are retained')
    report = dict(schema=1, simulation_hz=60, render_hz=10, flight_state_seeded=False,
                  adf_sha256=manifest['adf_sha256'], fixtures=args.fixtures.name,
                  web_sha256={name: sha((args.directory / name).read_bytes())
                              for name in (args.page, 'fa18.js', 'fa18.wasm')}, cases=[])
    server = ThreadingHTTPServer(('127.0.0.1', 0),
                                partial(StaticHandler, directory=str(args.directory.resolve())))
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        with sync_playwright() as playwright:
            launch = {'headless': True}
            if args.browser:
                launch['executable_path'] = str(args.browser.resolve())
            browser = playwright.chromium.launch(**launch)
            report['browser'] = browser.version
            url = f'http://127.0.0.1:{server.server_port}/{args.page}'
            for reference in manifest['cases']:
                if reference['mode'] not in args.modes:
                    continue
                mode = reference['mode']
                case = dict(mode=mode, passed=False, errors=[], states=[])
                report['cases'].append(case)
                context = browser.new_context(viewport={'width': 1280, 'height': 720},
                                              screen={'width': 1920, 'height': 1080})
                page = context.new_page()
                page.on('pageerror', lambda error: case['errors'].append(str(error)))

                def console(message):
                    if message.type == 'error':
                        case['errors'].append(message.text)
                    elif message.text.startswith('{') and '"frame_owner_exit":' in message.text:
                        case['states'].append(json.loads(message.text))

                page.on('console', console)
                try:
                    page.goto(url)
                    page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                    initial = bytes.fromhex(reference['initial_config_hex'])
                    controls = gzip.decompress((args.fixtures / reference['input']).read_bytes())
                    assert sha(initial) == reference['initial_config_sha256']
                    assert sha(controls) == reference['input_sha256']
                    page.evaluate("v => Module.FS.writeFile('/save/config', new Uint8Array(v))", list(initial))
                    case['input_sha256'] = sha(controls)
                    result = replay(page, args.adf, controls.decode(), reference['frames'])
                    case['result'] = result
                    assert result['memory'], result['status']
                    data = bytes(page.evaluate("Array.from(Module.FS.readFile('/data/final.dat'))"))
                    (output / f'mission-{mode}.final.dat.gz').write_bytes(gzip.compress(data, mtime=0))
                    case['final_ram_sha256'] = sha(data)
                    case['ram_equal'] = sha(data) == reference['final_ram_sha256']
                    case['saved_equal'] = bytes(result['saved']).hex() == reference['saved_config_hex']
                    assert case['ram_equal'] and case['saved_equal'], 'Final RAM or pilot log differs'
                    state = case['states'][-1]
                    assert state['screen'] == 'menu' and state['stage'] == 'C0FCB4' and state['mode'] == 0
                    assert state['frames'] == reference['frames']
                    assert state['simulation_steps'] == reference['physics_steps']
                    assert state['simulation_us'] == reference['simulation_us']
                    assert state['interpolation_enabled']
                    assert not any(state[key] for key in ('postflight_resets', 'input_queued',
                                                          'host_replay_pending', 'cpu_emulation', 'chipset_emulation'))
                    assert not any(result['memory'][key] for key in
                                   ('project_gameplay_heap_violations', 'sdl_failures', 'sdl_gameplay_pool_requests'))
                    assert result['status'] == 'Game ended. Reload this page to play again.'
                    # Reload the real launcher; it restores the earned save from localStorage.
                    page.reload()
                    page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                    restored = bytes(page.evaluate("Array.from(Module.FS.readFile('/save/config'))"))
                    case['reload_equal'] = restored.hex() == reference['saved_config_hex']
                    assert case['reload_equal'], 'Earned pilot log did not survive page reload'
                    next_controls = ('E9K_INPUT_V1\nF 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\n'
                                     'F 2100 K 32 0 0 1\nF 2102 K 32 0 0 0\n'
                                     'F 6500 K 55 0 0 1\nF 6502 K 55 0 0 0\n')
                    cold = replay(page, args.adf, next_controls, 7000)
                    case['next_mission'] = case['states'][-1]
                    assert case['next_mission']['mode'] == reference['next_mode'], 'Cold Next Mission selected wrong mode'
                    assert case['next_mission']['screen'] in ('mode-intro', 'scene-setup')
                    assert case['next_mission']['stage'] in ('C0FECE', 'C105A6')
                    assert not any(case['next_mission'][key] for key in
                                   ('simulation_steps', 'postflight_resets', 'input_queued', 'host_replay_pending'))
                    assert bytes(cold['saved']) == restored
                    assert not case['errors'], case['errors']
                    case['passed'] = True
                except Exception as error:
                    case['failure'] = str(error)
                finally:
                    context.close()
                    report['all_completed'] = all(item['passed'] for item in report['cases'])
                    (output / 'qualification.json').write_text(json.dumps(report, indent=2) + '\n')
                print(f'Browser mode {mode}: {"passed" if case["passed"] else "FAILED: " + case["failure"]}', flush=True)
            browser.close()
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    assert sha(args.adf.read_bytes()) == manifest['adf_sha256']
    return 0 if report['all_completed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
