"""Check actual enhanced gameplay, original pixels and PCM across display rates.

Retain full RAM hashes separately from portable numeric flight observations.
The in-process enhanced-state test additionally checks every live byte around
each isolated presentation draw, including buffers containing native pointers.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import subprocess
from check_flight_cadence import travel_ratio

ROOT=Path(__file__).resolve().parents[2]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();base=args.output.resolve();args.output=base;attempt=1
    while args.output.exists():
        attempt+=1;args.output=base.with_name(base.name+f'-attempt-{attempt}')
    args.output.mkdir(parents=True)
    env=os.environ.copy();env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy')
    report={'runner_sha256':hashlib.sha256(args.runner.read_bytes()).hexdigest(),'cases':[]}
    for physics in (50,60):
        baseline=None
        for display,aspect,interpolation in ((60,'16:9','on'),(30,'16:9','on'),(144,'21:9','on'),(144,'21:9','off')):
            work=args.output/f'{physics}-{display}-{interpolation}';work.mkdir()
            command=[str(args.runner.resolve()),'--headless','--demo','--frames','1750',
                '--simulation-hz',str(physics),'--render-hz',str(display),'--aspect',aspect,
                '--interpolation',interpolation,'--adf',str(ROOT/'local/media/fa18.adf'),
                '--save-dir',str(work/'pilot'),'--data-out',str(work/'final.dat'),
                '--ppm',str(work/'original.ppm'),'--wav',str(work/'sound.wav'),
                '--flight-trace',str(work/'flight.jsonl'),'--memory-report',str(work/'memory.json')]
            run=subprocess.run(command,env=env,cwd=ROOT,capture_output=True,text=True,timeout=90)
            (work/'run.log').write_text(run.stdout+run.stderr)
            state=next((json.loads(l) for l in run.stdout.splitlines() if l.startswith('{')),None)
            result={'physics':physics,'display':display,'aspect':aspect,'interpolation':interpolation,'exit':run.returncode,'state':state,'passed':False}
            if run.returncode==0 and state:
                hashes={name:hashlib.sha256((work/name).read_bytes()).hexdigest() for name in ('original.ppm','sound.wav','flight.jsonl','final.dat')}
                result['sha256']=hashes;result['travel']=travel_ratio(work/'flight.jsonl',physics)
                result['memory']=json.loads((work/'memory.json').read_text())
                portable={k:v for k,v in hashes.items() if k!='final.dat'}
                counters={k:v for k,v in state.items() if k!='interpolation_enabled'}
                if baseline is None:baseline=(portable,counters,hashes['final.dat'])
                result['raw_ram_equal']=hashes['final.dat']==baseline[2]
                result['passed']=bool((portable,counters)==baseline[:2] and .98<result['travel']['travel_speed_ratio']<1.02 and
                    state['voice_ticks']==1750 and state['sample_frames']==1680000 and
                    not any(result['memory'][k] for k in ('project_gameplay_heap_violations','sdl_failures')))
            for name in ('final.dat','flight.jsonl','sound.wav','original.ppm'):
                path=work/name
                if path.exists():path.with_suffix(path.suffix+'.gz').write_bytes(gzip.compress(path.read_bytes(),mtime=0));path.unlink()
            report['cases'].append(result);report['passed']=all(c['passed'] for c in report['cases'])
            (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n')
            print(physics,display,interpolation,result['passed'],flush=True)
    return int(not report['passed'])


if __name__=='__main__':raise SystemExit(main())
