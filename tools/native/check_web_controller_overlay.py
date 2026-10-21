"""Check live controller editing, fullscreen, suspension and adapter switching."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread
from playwright.sync_api import sync_playwright
from check_web_flightstick import frame, learn_axis, learn_button

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser', type=Path, required=True)
    parser.add_argument('--directory', type=Path, default=ROOT/'build/web')
    parser.add_argument('--output', type=Path, default=ROOT/'build/web-controller-overlay')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    class Handler(SimpleHTTPRequestHandler):
        def log_message(self, *_): pass
    server = ThreadingHTTPServer(('127.0.0.1',0), partial(Handler,directory=str(args.directory)))
    Thread(target=server.serve_forever,daemon=True).start()
    errors, messages = [], []
    try:
        with sync_playwright() as p:
            browser=p.chromium.launch(executable_path=str(args.browser),args=['--disable-gpu'])
            page=browser.new_page(viewport={'width':1280,'height':900})
            page.on('pageerror',lambda e:errors.append(str(e)))
            page.on('console',lambda m:messages.append(m.text))
            page.add_init_script("""{
                const make=(id,index,mapping,axes,n)=>({id,index,connected:true,mapping,axes,
                    buttons:Array.from({length:n},()=>({pressed:false,value:0,touched:false})),get timestamp(){return performance.now()}});
                window.pad=make('Xbox 360 Controller (XInput STANDARD GAMEPAD)',0,'standard',[0,0,0,0],17);
                window.stick=make('Overlay USB Stick',2,'',[0,0,0,0],64);
                window.throttle=make('Overlay USB Throttle',5,'',[1,0,0,0],32);
                Object.defineProperty(navigator,'getGamepads',{value:()=>[pad,null,stick,null,null,throttle]});
                for(const type of ['gamepadconnected','gamepaddisconnected'])window.addEventListener(type,e=>{
                    if(![pad,stick,throttle].includes(e.gamepad))e.stopImmediatePropagation();},true);
                window.sceneUploads=0;
                for(const C of [window.WebGLRenderingContext,window.WebGL2RenderingContext])if(C){
                    const upload=C.prototype.texSubImage2D;
                    C.prototype.texSubImage2D=function(...args){if(args[5]===256)++sceneUploads;return Reflect.apply(upload,this,args);};}
            }""")
            page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
            page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
            assert page.locator('#launcher details').count()==0
            def open_editor():
                page.locator('#controller-button').click()
                assert page.locator('#controller-dialog').is_visible()
            def resumed():
                page.wait_for_function("!Module.fa18ControlsOpen && Module.fa18AudioContext.state==='running' && !Module.fa18Visibility.pause")
            def frozen():
                page.wait_for_function("Module.fa18AudioContext.state==='suspended'")
                return page.evaluate('({time:Module.fa18AudioContext.currentTime,submitted:Module.fa18Pcm.submitted,uploads:sceneUploads})')
            def configure():
                page.locator('#flight-family').select_option('other')
                page.locator('#flight-stick').select_option('2')
                page.locator('#flight-throttle').select_option('5')
                learn_axis(page,'roll','stick',0,1,-1,0)
                learn_axis(page,'pitch','stick',1,1,-1,0)
                learn_axis(page,'throttle','throttle',0,-1,1,1)
                if not page.locator('#flight-direct').evaluate('e=>e.open'):
                    page.locator('#flight-direct > summary').click()
                learn_button(page,4,'throttle',19,'direct')
            open_editor()
            page.locator('[data-controller-panel="diagrams"]').click()
            page.locator('.controller-diagram').wait_for(state='visible')
            assert page.locator('#controller-diagrams a[download]').count()==2
            page.set_viewport_size({'width':390,'height':844})
            rect=page.locator('#controller-dialog').bounding_box()
            assert 0<=rect['x'] and rect['x']+rect['width']<=390
            assert 0<=rect['y'] and rect['y']+rect['height']<=844
            page.screenshot(path=str(args.output/'mobile-diagrams.png'))
            page.locator('#controller-close').click()
            page.set_viewport_size({'width':1280,'height':900})
            page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
            page.wait_for_function("!document.getElementById('start').disabled")
            page.evaluate("Module.arguments.push('--demo','--frames','1200','--memory-report','/data/overlay-memory.json')")
            page.locator('#start').click()
            page.wait_for_function('Module.fa18Pcm && Module.fa18Pcm.submitted>48000')
            page.keyboard.press('F11')
            page.wait_for_function("document.fullscreenElement===document.getElementById('game-viewport')")
            assert page.locator('#controller-button').is_visible()
            original=page.evaluate("localStorage.getItem('fa18-interceptor:flight-controls:v1')")
            open_editor(); before=frozen()
            page.wait_for_timeout(350)
            assert frozen()==before
            configure()
            assert page.evaluate('Module.fa18FlightInput===null')
            # Keyboard events in the modal must not reach SDL, including Esc.
            page.evaluate("() => {const input=document.createElement('input');input.id='test-editor-key';document.querySelector('.controller-content').prepend(input);input.focus();}")
            page.keyboard.type('P ')
            page.keyboard.press('Escape')
            assert not page.locator('#controller-dialog').is_visible()
            assert page.evaluate("localStorage.getItem('fa18-interceptor:flight-controls:v1')")==original
            resumed()
            open_editor(); frozen(); configure()
            page.screenshot(path=str(args.output/'fullscreen-editor.png'))
            page.locator('#controller-apply').click();resumed()
            assert page.evaluate('!!Module.fa18FlightInput')
            page.evaluate("() => {const read=Module.fa18FlightInput.sample;window.liveReads=0;Module.fa18FlightInput.sample=()=>{++liveReads;return read();};}")
            page.wait_for_function('liveReads>2')
            open_editor(); frozen()
            page.get_by_role('button',name='Clear Analog throttle',exact=True).click()
            page.locator('#controller-apply').click()
            assert 'Learn the flight stick throttle' in page.locator('#controller-error').inner_text()
            assert page.locator('#controller-dialog').is_visible()
            assert page.evaluate("Module.fa18AudioContext.state==='suspended'")
            page.locator('#controller-cancel').click();resumed()
            # Runtime selection can leave and re-enter the learned adapter.
            open_editor();frozen();page.locator('#flight-family').select_option('gamepad')
            page.locator('#controller-apply').click();resumed()
            assert page.evaluate('Module.fa18FlightInput===null')
            open_editor();frozen();page.locator('#flight-family').select_option('other')
            page.locator('#controller-apply').click();resumed()
            assert page.evaluate('!!Module.fa18FlightInput')
            # Closing a dialog in a hidden tab must not restart the device.
            page.evaluate("""() => {window.testHidden=false;Object.defineProperty(document,'hidden',{configurable:true,get:()=>testHidden});
                window.setHidden=v=>{testHidden=v;document.dispatchEvent(new Event('visibilitychange'));};}""")
            open_editor();frozen();page.evaluate('setHidden(true)')
            page.locator('#controller-cancel').click()
            page.wait_for_timeout(250)
            assert page.evaluate("Module.fa18AudioContext.state==='suspended'")
            page.evaluate('setHidden(false)');resumed()
            for _ in range(3):
                open_editor();page.locator('#controller-cancel').click()
            resumed()
            page.wait_for_function("Module.FS.analyzePath('/data/overlay-memory.json').exists",timeout=35000)
            memory=json.loads(page.evaluate("Module.FS.readFile('/data/overlay-memory.json',{encoding:'utf8'})"))
            assert memory['project_gameplay_heap_violations']==memory['sdl_failures']==0,memory
            stats=[json.loads(m) for m in messages if m.startswith('{') and '"frame_owner_exit":' in m]
            assert stats and stats[-1]['mode']==3 and stats[-1]['scene_selected'],stats
            assert not errors,errors
            (args.output/'report.json').write_text(json.dumps({'freeze':before,'memory':memory,'stats':stats,'errors':errors,
                'cancel_restores_storage':True,'live_adapter_switching':True,'fullscreen':True,'mobile':True},indent=2))
            browser.close()
    except Exception:
        (args.output/'failure.json').write_text(json.dumps({'errors':errors,'messages':messages},indent=2))
        raise
    finally:server.shutdown()
    print('Controller overlay: mobile/fullscreen, frozen clocks/render/audio, keyboard isolation, Cancel/Apply, live adapter switches and allocation guards pass')


if __name__=='__main__': main()
