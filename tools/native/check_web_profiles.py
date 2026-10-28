"""Check both launch profiles in a real browser against their runtime reports."""
import argparse
from functools import partial
from http.server import ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread
from playwright.sync_api import sync_playwright
from check_web import StaticHandler, observe_scene_uploads

ROOT=Path(__file__).resolve().parents[2]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--browser',type=Path,required=True)
    parser.add_argument('--directory',type=Path,default=ROOT/'build/web')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    server=ThreadingHTTPServer(('127.0.0.1',0),partial(StaticHandler,directory=str(args.directory.resolve())))
    Thread(target=server.serve_forever,daemon=True).start()
    report={}
    try:
        with sync_playwright() as p:
            browser=p.chromium.launch(executable_path=str(args.browser.resolve()))
            for profile in ('vanilla','enhanced'):
                page=browser.new_page(viewport={'width':1280,'height':720})
                errors=[];messages=[]
                page.on('pageerror',lambda e:errors.append(str(e)))
                page.on('console',lambda m:errors.append(m.text) if m.type=='error' else messages.append(m.text))
                observe_scene_uploads(page)
                page.goto(f'http://127.0.0.1:{server.server_port}/fa18.html')
                page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                page.locator('#game-profile').select_option(profile)
                assert page.locator('#display-aspect').is_disabled()==(profile=='vanilla')
                assert page.locator('#controller-button').is_disabled()==(profile=='vanilla')
                page.locator('#files').set_input_files(str(ROOT/'local/media/fa18.adf'))
                page.wait_for_function("!document.getElementById('start').disabled")
                page.evaluate("Module.arguments.push('--demo','--frames','300','--memory-report','/data/profile-memory.json')")
                page.locator('#start').click()
                page.wait_for_function("Module.FS.analyzePath('/data/profile-memory.json').exists",timeout=30000)
                memory=page.evaluate("JSON.parse(Module.FS.readFile('/data/profile-memory.json',{encoding:'utf8'}))")
                stats=json.loads(next(m for m in reversed(messages) if m.startswith('{') and '"simulation_hz"' in m))
                assert not errors,errors
                assert memory['project_gameplay_heap_violations']==memory['sdl_failures']==0
                assert stats['voice_ticks']==stats['frames']==300
                assert stats['sample_frames']==300*960
                assert stats['interpolation_enabled']==(profile=='enhanced')
                if profile=='vanilla':
                    assert memory['presentation_storage_bytes']==memory['widescreen_storage_bytes']==0
                    assert memory['display_width']==320 and memory['display_pixel_aspect']==[16,15]
                    assert abs(stats['simulation_hz']-74080/10287)<1e-10
                else:
                    assert memory['presentation_storage_bytes']>0 and memory['widescreen_storage_bytes']>0
                    assert memory['display_width']==500 and stats['simulation_hz']==60
                report[profile]={'stats':stats,'memory':memory,'errors':errors}
                page.close()
            browser.close()
        (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    finally:
        server.shutdown()
    print('Original and enhanced browser profiles, audio clocks and allocation guards pass')

if __name__=='__main__':
    main()
