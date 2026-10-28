"""Replay fresh keyboard flights in release WASM; keep historical seals intact.

Requires a check_enhanced_missions.py report and its retained captures. Compare
all sixteen numeric record cores, earned save, callbacks and cold progression.
Whole RAM is reported separately because native pointer values are not portable.
"""
import argparse
from functools import partial
import gzip
import hashlib
from http.server import ThreadingHTTPServer
import json
from pathlib import Path
from threading import Thread
from playwright.sync_api import sync_playwright
from check_web_mission_regression import ROOT, StaticHandler, replay
from check_enhanced_missions import cores


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference',type=Path,required=True)
    parser.add_argument('--modes',type=int,nargs='+',default=[3,4,6,7])
    parser.add_argument('--browser',type=Path,required=True)
    parser.add_argument('--directory',type=Path,default=ROOT/'build/web')
    parser.add_argument('--page',choices=('fa18.html','index.html'),default='fa18.html')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();args.output.mkdir(parents=True,exist_ok=False)
    source=json.loads(args.reference.read_text());assert source['rate']=='60'
    manifest=json.loads((ROOT/'tools/native/fixtures/desktop-missions-60-missile-damping/qualification.json').read_text())
    initial={c['mode']:c for c in manifest['cases']}
    adf=ROOT/'local/media/fa18.adf';assert sha(adf.read_bytes())==source['adf_sha256']
    report={'reference_sha256':sha(args.reference.read_bytes()),'cases':[],
            'web_sha256':{p:sha((args.directory/p).read_bytes()) for p in (args.page,'fa18.js','fa18.wasm')}}
    server=ThreadingHTTPServer(('127.0.0.1',0),partial(StaticHandler,directory=str(args.directory.resolve())))
    thread=Thread(target=server.serve_forever,daemon=True);thread.start()
    try:
        with sync_playwright() as playwright:
            browser=playwright.chromium.launch(headless=True,executable_path=str(args.browser.resolve()))
            report['browser']=browser.version
            for mode in args.modes:
                ref=next(c for c in source['cases'] if c['mode']==mode)
                assert ref['passed'] and ref['actual']['passed']
                work=args.reference.parent/f'mission-{mode}'
                expected=gzip.decompress((work/'flight.final.dat.gz').read_bytes())
                controls=(work/'flight.e9k').read_text()
                saved=(work/'pilot/config').read_bytes()
                config=bytes.fromhex(initial[mode]['initial_config_hex'])
                assert sha(config)==initial[mode]['initial_config_sha256']
                case={'mode':mode,'input_sha256':sha(controls.encode()),'passed':False,'states':[],'errors':[]}
                report['cases'].append(case)
                context=browser.new_context();page=context.new_page()
                page.on('pageerror',lambda e:case['errors'].append(str(e)))
                def console(message):
                    if message.type=='error':case['errors'].append(message.text)
                    elif message.text.startswith('{') and '"frame_owner_exit":' in message.text:
                        case['states'].append(json.loads(message.text))
                page.on('console',console)
                try:
                    page.goto(f'http://127.0.0.1:{server.server_port}/{args.page}')
                    page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                    page.evaluate("v=>Module.FS.writeFile('/save/config',new Uint8Array(v))",list(config))
                    result=replay(page,adf,controls,ref['ending']['tick']);case['result']=result
                    assert result['memory'],result['status']
                    data=bytes(page.evaluate("Array.from(Module.FS.readFile('/data/final.dat'))"))
                    (args.output/f'mission-{mode}.dat.gz').write_bytes(gzip.compress(data,mtime=0))
                    case['raw_ram_sha256']=sha(data);case['raw_ram_equal']=data==expected
                    case['record_cores_equal']=cores(data)==cores(expected)
                    case['saved_equal']=bytes(result['saved'])==saved
                    assert case['record_cores_equal'] and case['saved_equal']
                    state=case['states'][-1]
                    assert state['stage']=='C0FCB4' and state['screen']=='menu' and state['mode']==0
                    assert state['frames']==ref['ending']['tick']
                    assert state['simulation_steps']==ref['ending']['physics_steps'] and state['simulation_us']==ref['ending']['us']
                    assert state['interpolation_enabled'] and not any(state[k] for k in ('postflight_resets','input_queued','host_replay_pending'))
                    assert not any(result['memory'][k] for k in ('project_gameplay_heap_violations','sdl_failures','sdl_gameplay_pool_requests'))
                    page.reload();page.wait_for_function("document.getElementById('status').textContent.includes('Drop your ADF')")
                    assert bytes(page.evaluate("Array.from(Module.FS.readFile('/save/config'))"))==saved
                    next_result=replay(page,adf,(work/'next.e9k').read_text(),3020)
                    case['next_state']=case['states'][-1]
                    assert case['next_state']['mode']==(mode+1 if mode<8 else 3) and case['next_state']['stage']=='C0FECE'
                    assert bytes(next_result['saved'])==saved and not case['errors']
                    case['passed']=True
                except Exception as error:
                    case['failure']=str(error)
                finally:
                    context.close();report['passed']=all(c['passed'] for c in report['cases'])
                    (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n')
                print(f"Browser mission {mode}: {case['passed']} {case.get('failure','')}",flush=True)
            browser.close()
    finally:
        server.shutdown();server.server_close();thread.join()
    return int(not report['passed'])


if __name__=='__main__':raise SystemExit(main())
