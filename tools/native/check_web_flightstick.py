"""Exercise learned flight controls, independent USB throttle and real WASM flight.

Synthetic devices establish browser/input/source routing, not physical hardware
qualification. Deliberately nonstandard axes and high button numbers ensure the
setup uses the learned controls instead of guessing a product's factory layout.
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


def frame(page, script):
    page.evaluate("async()=>{"+script+";await new Promise(requestAnimationFrame);await new Promise(requestAnimationFrame);}")


def learn_axis(page, role, device, axis, first, second, rest):
    page.locator('#flight-learn-axes-'+role).click()
    frame(page, f'{device}.axes[{axis}]={first}')
    frame(page, f'{device}.axes[{axis}]={second}')
    frame(page, f'{device}.axes[{axis}]={rest}')
    page.locator('#flight-finish').click()
    assert 'Not assigned' not in page.locator('#flight-value-axes-'+role).inner_text()


def learn_button(page, slot, device, button):
    page.locator('#flight-learn-buttons-'+str(slot)).click()
    frame(page, f'{device}.buttons[{button}]={{pressed:true,value:1}}')
    frame(page, f'{device}.buttons[{button}]={{pressed:false,value:0}}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--directory', type=Path, default=ROOT/'build/web')
    parser.add_argument('--case', choices=('full', 'idle', 'resume'), default='full')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-flightstick')
    parser.add_argument('--setup-only', action='store_true')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)

    class Handler(SimpleHTTPRequestHandler):
        def log_message(self, *_):
            pass

    server = ThreadingHTTPServer(('127.0.0.1', 0), partial(Handler, directory=str(args.directory)))
    thread = Thread(target=server.serve_forever, daemon=True)
    thread.start()
    errors, messages, report = [], [], {}
    try:
        with sync_playwright() as p:
            browser = p.chromium.launch(headless=True, executable_path=str(args.browser), args=['--disable-gpu'])
            page = browser.new_page(viewport={'width': 1280, 'height': 900})
            page.on('pageerror', lambda e: errors.append(str(e)))
            page.on('console', lambda m: messages.append(m.text))
            page.add_init_script("""{
                const pad=(id,index,axes,buttons)=>({id,index,connected:true,mapping:'',axes,
                    buttons:Array.from({length:buttons},()=>({value:0,pressed:false})),
                    get timestamp(){return performance.now()}});
                window.stick=pad('Logitech X56 H.O.T.A.S. Stick (Vendor: 0738 Product: 2221)',2,Array(12).fill(0),64);
                window.throttle=pad('Logitech X56 H.O.T.A.S. Throttle (Vendor: 0738 Product: a221)',5,Array(8).fill(0),48);
                stick.axes[0]=stick.axes[1]=-1; // Unused axes must not steer.
                stick.axes[9]=3.2857142857142856; // Unmapped neutral POV code.
                throttle.axes[3]=1; // Reversed hardware: +1 idle, -1 full.
                Object.defineProperty(navigator,'getGamepads',{value:()=>{
                    const pads=Array(8).fill(null);
                    if(stick.connected)pads[stick.index]=stick;
                    if(throttle.connected)pads[throttle.index]=throttle;
                    return pads;
                }});
                for(const type of ['gamepadconnected','gamepaddisconnected'])
                    window.addEventListener(type,e=>{if(e.gamepad!==stick&&e.gamepad!==throttle)e.stopImmediatePropagation()},true);
                window.currentFlightSample=()=>Fa18FlightControls.sample(JSON.parse(localStorage.getItem('fa18-interceptor:flight-controls:v1'))).values;
            }""")
            page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#flight-setup > summary').click()
            page.locator('#flight-family').select_option('x56')
            page.locator('#flight-stick').select_option('2')
            page.locator('#flight-throttle').select_option('5')
            page.locator('#flight-source').select_option('2')
            learn_axis(page, 'roll', 'stick', 4, 1, -1, 0)
            learn_axis(page, 'pitch', 'stick', 6, 1, -1, 0)
            learn_axis(page, 'rudder', 'stick', 7, -1, 1, 0)
            learn_axis(page, 'throttle', 'throttle', 3, -1, 1, 1)
            page.locator('#flight-controls details > summary').click()
            learn_button(page, 0, 'stick', 23)
            learn_button(page, 6, 'stick', 17)
            learn_button(page, 7, 'stick', 29)
            page.locator('#flight-source').select_option('5')
            learn_button(page, 5, 'throttle', 31)
            page.locator('#flight-source').select_option('2')
            neutral = 3.2857142857142856
            for direction, value in [('up', -1), ('right', -3/7), ('down', 1/7), ('left', 5/7)]:
                page.locator('#flight-learn-hat-'+direction).click()
                frame(page, f'stick.axes[9]={value}')
                frame(page, f'stick.axes[9]={neutral}')

            frame(page, 'stick.axes[4]=.5;stick.axes[6]=-.5;stick.axes[7]=-.5;throttle.axes[3]=0')
            sample = page.evaluate('currentFlightSample()')
            assert sample == [1, .5, -.5, 0, 0, 0, .5, .5, 1, 0], sample
            frame(page, 'stick.axes[9]=-1;stick.buttons[23]={pressed:true,value:1}')
            sample = page.evaluate('currentFlightSample()')
            assert sample[4] == -1 and sample[9] == 1, sample
            frame(page, 'stick.connected=false')
            assert page.evaluate('currentFlightSample()') == [0]*10
            frame(page, 'stick.connected=true;stick.index=3;stick.axes[9]=3.2857142857142856;stick.buttons[23]={pressed:false,value:0}')
            assert page.evaluate('currentFlightSample()[0]') == 1
            frame(page, 'throttle.connected=false')
            assert page.evaluate('currentFlightSample()[8]') == 0
            frame(page, 'throttle.connected=true;stick.axes[4]=stick.axes[6]=stick.axes[7]=0')
            assert page.evaluate('currentFlightSample()[8]') == 1
            frame(page, 'stick.buttons[17]={pressed:true,value:1};throttle.buttons[31]={pressed:true,value:1}')
            assert page.evaluate('currentFlightSample()[9]') == (1 << 6) | (1 << 5)
            frame(page, 'stick.buttons[17]={pressed:false,value:0};throttle.buttons[31]={pressed:false,value:0}')
            assert page.evaluate("Fa18FlightControls.sample(JSON.parse(localStorage.getItem('fa18-interceptor:flight-controls:v1')),[{...stick,index:4},{...stick,index:6},throttle]).values") == [0]*10

            # Each current device-family choice has an independent saved
            # assignment set. Switching back restores the learned X56 setup.
            families = page.evaluate("Fa18FlightControls.families.filter(f=>f[0]!=='gamepad').map(f=>f[0])")
            for family in families:
                page.locator('#flight-family').select_option(family)
                assert page.locator('#flight-numbered').is_disabled() == (family == 'velocity')
            # An incomplete setup must remain editable, with no audio device
            # allocated and no transition into the game viewport.
            page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.locator('#start').click()
            assert 'Learn the flight stick roll' in page.locator('#status').inner_text()
            assert page.evaluate('!Module.fa18AudioContext && !document.getElementById("launcher").hidden')
            page.locator('#flight-family').select_option('x56')
            assert page.evaluate('currentFlightSample()[8]') == 1
            report['setup'] = {'families': families, 'learned_sample': sample,
                               'independent_throttle': True, 'disconnect_and_reordered_reconnect': True}
            page.set_viewport_size({'width': 390, 'height': 844})
            assert page.locator('#flight-controls').evaluate('e=>e.getBoundingClientRect().width') < 390
            page.set_viewport_size({'width': 1280, 'height': 900})
            page.screenshot(path=str(args.output/'setup.png'))
            if args.setup_only:
                assert not errors, errors
                (args.output/'report.json').write_text(json.dumps(report, indent=2)+'\n')
                browser.close()
                return

            pilot = bytearray(78)
            pilot[5] = 1
            pilot[30:36] = b'PILOT\0'
            page.evaluate('v=>localStorage.setItem("fa18-interceptor:pilot-config",v)', base64.b64encode(pilot).decode())
            page.reload()
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("throttle.axes[3]=-1;Module.arguments.push('--frames','3200','--data-out','/data/flight.bin','--memory-report','/data/flight-memory.json')")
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
            if args.case == 'idle':
                frame(page, 'throttle.axes[3]=1')
            elif args.case == 'resume':
                frame(page, 'stick.buttons[29]={pressed:true,value:1}')
                page.wait_for_timeout(200)
                frame(page, 'stick.buttons[29]={pressed:false,value:0};throttle.axes[3]=0')
                page.wait_for_timeout(500)
                frame(page, 'stick.buttons[29]={pressed:true,value:1}')
                page.wait_for_timeout(200)
                frame(page, 'stick.buttons[29]={pressed:false,value:0}')
            page.wait_for_function("Module.FS.analyzePath('/data/flight.bin').exists", timeout=35000)
            source = page.evaluate("Array.from(Module.FS.readFile('/data/flight.bin').slice(0x80000))")
            thrust, pause = source[0x46184+0x2b], source[0x457ae]
            stats = [json.loads(m) for m in messages if m.startswith('{') and '"frame_owner_exit":' in m]
            memory = json.loads(page.evaluate("Module.FS.readFile('/data/flight-memory.json',{encoding:'utf8'})"))
            report.update(case=args.case, thrust=thrust, pause=pause, stats=stats, memory=memory, errors=errors)
            (args.output/'report.json').write_text(json.dumps(report, indent=2)+'\n')
            assert not errors and stats and stats[-1]['mode'] == 1 and stats[-1]['scene_selected'], report
            assert pause == 0, report
            assert abs(thrust-{'full':120, 'idle':0, 'resume':60}[args.case]) <= 8, report
            assert memory['project_gameplay_heap_violations'] == memory['sdl_failures'] == 0, memory
            browser.close()
    except Exception:
        (args.output/'failure.json').write_text(json.dumps({'errors':errors,'messages':messages,'report':report},indent=2)+'\n')
        raise
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    print('Learned stick / separate USB throttle, POV, high button numbers, persistence, hot plug and WASM Free Flight source thrust pass: '+args.case)


if __name__ == '__main__':
    main()
