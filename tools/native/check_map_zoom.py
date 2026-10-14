"""Complete normal-key map/location/aircraft zoom against the offline source.

Qualify elapsed time, selection handoff, bounded fine movement and real desktop
RAM identity. No original or fine state is supplied to another simulation.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

from check_demo_gameplay import ROOT, compress, lines


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe', type=Path, required=True)
    parser.add_argument('--runner', type=Path, required=True)
    args = parser.parse_args()
    work = Path(tempfile.mkdtemp(prefix='map-zoom-', dir=ROOT/'build'))
    env = {k:v for k,v in os.environ.items() if not k.startswith(('FA18_', 'SDL_'))}
    env.update(SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy')
    keys=work/'selection.e9k';keys.write_text('E9K_INPUT_V1\n'+''.join(
        f'F {tick+offset} K {key} 0 0 {down}\n' for tick,key in
        ((1800,32),(3000,50),(4100,13),(5000,50),(5400,49)) for offset,down in ((0,1),(2,0))))
    report=dict(desktop_only=True, second_live_simulation=False, rates={})
    for rate in ('legacy','50','60','x7'):
        path=work/f'{rate}.jsonl';save=work/f'pilot-{rate}';save.mkdir()
        run=subprocess.run([str(args.probe.resolve()),str(ROOT/'local/media/fa18.adf'),str(save),rate,str(path)],
                           cwd=ROOT,env=env,capture_output=True,text=True,timeout=45)
        assert run.returncode==0,run.stdout+run.stderr
        rows=list(lines(path));finish=rows[-1];rows=rows[:-1]
        assert finish['passed'] and not finish['violations']
        # The source map remains at its overview pose while choosing a location
        # and aircraft. In the bug, a fine frame at tick 5001 teleported to them.
        overview=next(row['position'] for row in rows if row['state']==5)
        assert all(row['position']==overview for row in rows if 5000<=row['tick']<5400)
        moving=[row for row in rows if row['stage']==0xc10c08 and row['state']==6]
        arrived=next(row for row in rows if row['stage']==0xc10c08 and row['state']==0)
        duration=(arrived['us']-moving[0]['us'])/1e6
        if rate=='legacy':
            source_duration=duration
        else:
            assert abs(duration-source_duration)<1, f'{rate}: zoom duration {duration} vs source {source_duration}'
            numerator,denominator=(1,7) if rate=='x7' else (3704,30861) if rate=='60' else (7408,51435)
            count=0
            for a,b in zip(moving,moving[1:]):
                delta=[y-x for x,y in zip(a['position'],b['position'])]
                if not any(delta) or b['adjust']==6:
                    continue
                assert all(abs(d*denominator-v*numerator)<=denominator*2
                           for d,v in zip(delta,b['velocity'])), f'{rate}: camera movement not scaled at {b["tick"]}'
                count+=1
            assert count>400
            actual=work/f'actual-{rate}';actual.mkdir();data=work/f'actual-{rate}.dat'
            run=subprocess.run([str(args.runner.resolve()),'--adf',str(ROOT/'local/media/fa18.adf'),
                '--save-dir',str(actual),'--headless','--timing','fixed','--simulation-hz',rate,
                '--aspect','original','--replay',str(keys),'--frames',str(finish['tick']),'--data-out',str(data)],
                cwd=ROOT,env=env,capture_output=True,text=True,timeout=60)
            (work/f'actual-{rate}.log').write_text(run.stdout+run.stderr)
            assert run.returncode==0,run.stderr
            state=json.loads(run.stdout)
            reference=Path(str(path)+'.dat')
            assert data.read_bytes()==reference.read_bytes(), f'{rate}: standalone desktop RAM differs'
            assert state['stage']=='C10DAE' and state['mode']==1 and state['interpolation_enabled']
            compress(data)
        report['rates'][rate]=dict(zoom_seconds=duration,finished_us=finish['us'],overview_pose=overview,
                                  final_position=arrived['position'],standalone_ram_equal=rate!='legacy',
                                  midpoint_checks=finish['midpoint_checks'])
        compress(path);compress(Path(str(path)+'.dat'))
        print(f'{rate}: map zoom {duration:.3f}s; complete free-flight selection passed',flush=True)
    report['passed']=True
    (work/'qualification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(f'Zoom qualification retained in {work}')
    return 0


if __name__=='__main__':
    raise SystemExit(main())
