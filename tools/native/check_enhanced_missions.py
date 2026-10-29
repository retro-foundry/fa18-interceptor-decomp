"""Complete enhanced missions with the retained read-only keyboard pilot.

Historical whole-RAM hashes remain separate. Typed native pointers vary with
process placement; acceptance here requires actual flight/result events,
replay equality of all sixteen record cores, earned saves and cold progression.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[2]

def sha(data):return hashlib.sha256(data).hexdigest()
def pack(path):
    if path.exists():
        path.with_suffix(path.suffix+'.gz').write_bytes(gzip.compress(path.read_bytes(),mtime=0))
        path.unlink()
def cores(data):
    if len(data)!=0x100000:
        raise ValueError('Expected complete buffer and image capture (1 MiB)')
    # Typed ControlRecord: endian-specific prefix, fixed numeric tail. Every
    # byte is retained; this only puts its overlaid prefix in original order.
    records=[]
    for slot in range(16):
        r=data[0x80000+0x46184+512*slot:0x80000+0x46184+512*slot+164]
        records.append(r[2:4]+r[0:2]+r[5:6]+r[4:5]+r[8:10]+r[6:8]+r[13:14]+r[12:13]+r[10:12]+r[14:])
    return records

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe',type=Path,required=True)
    parser.add_argument('--runner',type=Path,required=True)
    parser.add_argument('--rate',choices=('50','60'),required=True)
    parser.add_argument('--modes',type=int,nargs='+',default=list(range(3,9)))
    parser.add_argument('--gun-only',action='store_true')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=False)
    env={k:v for k,v in os.environ.items() if not k.startswith(('FA18_','SDL_'))}
    env.update(SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy')
    adf=ROOT/'local/media/fa18.adf'
    manifest=json.loads((ROOT/f'tools/native/fixtures/desktop-missions-{args.rate}-missile-damping/qualification.json').read_text())
    references={case['mode']:case for case in manifest['cases']}
    report={'schema':1,'rate':args.rate,'flight_state_seeded':False,'demo_assistance':False,
            'scope':'complete individual flights, all record-core bytes, earned saves and cold progression; raw RAM equality reported separately',
            'probe_sha256':sha(args.probe.read_bytes()),'runner_sha256':sha(args.runner.read_bytes()),
            'adf_sha256':sha(adf.read_bytes()),'cases':[]}
    for mode in args.modes:
        work=args.output/f'mission-{mode}';work.mkdir()
        save=work/'pilot';save.mkdir()
        config=bytes.fromhex(references[mode]['initial_config_hex'])
        assert sha(config)==references[mode]['initial_config_sha256']
        (save/'config').write_bytes(config)
        prefix=work/'flight'
        command=[str(args.probe.resolve()),str(adf),str(save.resolve()),args.rate,str(mode),
                 str(3600 if mode==8 else 1800),str(prefix.resolve())]
        gun_only=args.gun_only or references[mode]['weapon_strategy']=='cannon'
        if gun_only:command.append('gun')
        run=subprocess.run(command,cwd=ROOT,env=env,capture_output=True,text=True,timeout=300)
        (work/'run.log').write_text(run.stdout+run.stderr,encoding='utf-8')
        rows=[]
        if prefix.with_suffix('.jsonl').exists():
            rows=[json.loads(line) for line in prefix.with_suffix('.jsonl').read_text().splitlines()]
        ending=next((row for row in rows if row.get('finished')),None)
        result={'mode':mode,'weapon_strategy':'cannon' if gun_only else 'normal',
                'pilot_exit':run.returncode,'ending':ending,'passed':False}
        if run.returncode==0 and ending and ending['success']:
            actual=work/'actual-pilot';actual.mkdir();(actual/'config').write_bytes(config)
            data=work/'actual.dat';memory=work/'memory.json'
            base=[str(args.runner.resolve()),'--headless','--timing','fixed','--simulation-hz',args.rate,
                  '--demo-corrections','off','--adf',str(adf),'--save-dir',str(actual.resolve())]
            replay=subprocess.run([*base,'--replay',str(prefix.with_suffix('.e9k').resolve()),'--frames',str(ending['tick']),
                '--data-out',str(data.resolve()),'--memory-report',str(memory.resolve())],
                cwd=ROOT,env=env,capture_output=True,text=True,timeout=240)
            (work/'actual.log').write_text(replay.stdout+replay.stderr,encoding='utf-8')
            state=next((json.loads(line) for line in replay.stdout.splitlines() if line.startswith('{')),None)
            allocation=json.loads(memory.read_text()) if memory.exists() else None
            same_save=(actual/'config').read_bytes()==(save/'config').read_bytes()
            expected=prefix.with_suffix('.final.dat').read_bytes()
            actual_data=data.read_bytes() if data.exists() else b''
            same_cores=bool(actual_data) and cores(actual_data)==cores(expected)
            actual_ok=bool(replay.returncode==0 and state and allocation and same_save and same_cores and
                state['screen']=='menu' and state['stage']=='C0FCB4' and state['mode']==0 and
                state['simulation_steps']==ending['physics_steps'] and state['simulation_us']==ending['us'] and
                state['interpolation_enabled'] and not any(state[k] for k in ('postflight_resets','input_queued','host_replay_pending')) and
                not any(allocation[k] for k in ('project_gameplay_heap_violations','sdl_failures')))
            result['actual']={'exit':replay.returncode,'passed':actual_ok,'saved_equal':same_save,'all_record_cores_equal':same_cores,
                'raw_ram_equal':actual_data==expected,'raw_ram_sha256':sha(actual_data),'state':state,'memory':allocation}
            if actual_ok:
                keys=work/'next.e9k';keys.write_text('E9K_INPUT_V1\nF 1800 K 32 0 0 1\nF 1802 K 32 0 0 0\nF 3000 K 55 0 0 1\nF 3002 K 55 0 0 0\n')
                before=(actual/'config').read_bytes()
                # The reconstructed menu schedules keyboard input five PAL
                # ticks later. Observe its actual selection after that delay.
                cold=subprocess.run([*base,'--replay',str(keys.resolve()),'--frames','3020'],
                    cwd=ROOT,env=env,capture_output=True,text=True,timeout=30)
                (work/'next.log').write_text(cold.stdout+cold.stderr,encoding='utf-8')
                next_state=next((json.loads(line) for line in cold.stdout.splitlines() if line.startswith('{')),None)
                next_mode=mode+1 if mode<8 else 3
                next_ok=bool(cold.returncode==0 and next_state and next_state['mode']==next_mode and
                    next_state['screen']=='mode-intro' and next_state['stage']=='C0FECE' and (actual/'config').read_bytes()==before)
                result['next_mission']={'passed':next_ok,'expected':next_mode,'state':next_state}
                result['passed']=next_ok
            pack(data)
        pack(prefix.with_suffix('.jsonl'));pack(prefix.with_suffix('.final.dat'))
        report['cases'].append(result);report['passed']=all(case['passed'] for case in report['cases'])
        (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        print(f"{args.rate} mission {mode}: passed={result['passed']}; pilot={run.returncode}; replay={result.get('actual',{}).get('passed')}",flush=True)
    return int(not report['passed'])

if __name__=='__main__':raise SystemExit(main())
