"""Regress browser standard and raw SN30 Pro shoulder/Menu routing.

Uses actual WASM/SDL polling in Free Flight and inspects source RAM on exit.
Synthetic devices validate routing, not physical controller firmware.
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--directory', type=Path, default=ROOT/'build/web')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-gamepad-buttons')
    parser.add_argument('--case', choices=('standard-rb', 'standard-menu', 'sn30-rb', 'sn30-menu'))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)

    class Handler(SimpleHTTPRequestHandler):
        def log_message(self, *_):
            pass

    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=str(args.directory)))
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    results = []
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(headless=True, executable_path=str(args.browser))
            for name, standard, button, paused in (
                    ('sn30-rb', False, 7, 0), ('sn30-menu', False, 11, 255),
                    ('standard-rb', True, 5, 0), ('standard-menu', True, 9, 255)):
                if args.case and args.case != name:
                    continue
                page = browser.new_page(viewport={'width': 1280, 'height': 800})
                errors, messages = [], []
                page.on('pageerror', lambda e: errors.append(str(e)))
                page.on('console', lambda m: messages.append(m.text))
                page.add_init_script("""{
                    window.testPad = {id:'8BitDo SN30 Pro (Vendor: 2dc8 Product: 6001)',
                        index:0, connected:false, mapping:%s,
                        axes:%s, buttons:Array.from({length:17},()=>({value:0,pressed:false,touched:false}))};
                    Object.defineProperty(testPad,'timestamp',{get:()=>performance.now()});
                    Object.defineProperty(navigator,'getGamepads',{value:()=>testPad.connected?[testPad]:[]});
                    for(const type of ['gamepadconnected','gamepaddisconnected'])
                        window.addEventListener(type,e=>{
                            if(e.gamepad!==testPad) e.stopImmediatePropagation();
                        },true);
                    window.connectPad=()=>{
                        testPad.connected=true;
                        const e=new Event('gamepadconnected');
                        Object.defineProperty(e,'gamepad',{value:testPad});window.dispatchEvent(e);
                    };
                }""" % (json.dumps('standard' if standard else ''),
                          json.dumps([0]*4 if standard else [0]*9+[3.2857142857142856])))
                page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
                pilot = bytearray(78)
                pilot[5] = 1
                pilot[30:36] = b'PILOT\0'
                page.evaluate('v=>localStorage.setItem("fa18-interceptor:pilot-config",v)',
                              base64.b64encode(pilot).decode())
                page.reload()
                page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
                page.wait_for_function("!document.getElementById('start').disabled")
                page.evaluate("Module.arguments.push('--frames','3000','--data-out','/data/buttons.bin')")
                page.locator('#start').click()
                page.wait_for_timeout(300)
                page.keyboard.press('Space')
                page.wait_for_timeout(3000)
                page.keyboard.press('Space')
                page.wait_for_timeout(12000)
                page.keyboard.press('2')
                page.wait_for_timeout(14000)
                page.keyboard.press('2')
                page.wait_for_timeout(6500)
                page.keyboard.press('1')
                page.wait_for_timeout(5000)
                page.keyboard.press('F1')
                page.wait_for_timeout(1500)
                page.evaluate('connectPad()')
                page.wait_for_timeout(200)
                page.evaluate('i=>testPad.buttons[i]={value:1,pressed:true,touched:true}', button)
                page.wait_for_timeout(200)
                page.evaluate('i=>testPad.buttons[i]={value:0,pressed:false,touched:false}', button)
                page.wait_for_function("Module.FS.analyzePath('/data/buttons.bin').exists", timeout=30000)
                pause = page.evaluate("Module.FS.readFile('/data/buttons.bin')[0x80000+0x457ae]")
                thrust = page.evaluate("Module.FS.readFile('/data/buttons.bin')[0x80000+0x46184+0x2b]")
                stats = [json.loads(m) for m in messages if m.startswith('{') and '"frame_owner_exit":' in m]
                target = page.evaluate("Module.FS.readFile('/data/buttons.bin')[0x80000+0x45870]")
                result = {'case': name, 'button': button, 'pause': pause, 'expected_pause': paused,
                          'thrust': thrust, 'throttle_target': target,
                          'errors': errors, 'messages': messages}
                results.append(result)
                (args.output/'report.json').write_text(json.dumps(results, indent=2)+'\n', encoding='utf-8')
                assert not errors, result
                assert stats and stats[-1]['mode'] == 1 and stats[-1]['scene_selected'] and stats[-1]['scene_frames'] > 0, result
                assert pause == paused, result
                # C1B35A's original trim phase can stop within eight of its
                # target. RB must advance beyond the F1 level; Menu must
                # retain it. The native fixture covers the complete ramp.
                assert (thrust <= 12 if paused else thrust > 12), result
                page.close()
            browser.close()
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    print('Browser controller button checks passed: '+', '.join(r['case'] for r in results))


if __name__ == '__main__':
    main()
