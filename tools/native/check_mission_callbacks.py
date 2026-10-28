"""Check actual mission entry/return consumers at 50/60 Hz using earned logs."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[2]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--probe',type=Path,required=True)
    parser.add_argument('--adf',type=Path,default=ROOT/'local/media/fa18.adf')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    manifest=json.loads((ROOT/'tools/native/fixtures/desktop-missions-60-missile-damping/qualification.json').read_text())
    base=args.output.resolve();args.output=base;attempt=1
    while args.output.exists():
        attempt+=1;args.output=base.with_name(base.name+f'-attempt-{attempt}')
    args.output.mkdir(parents=True)
    report={'probe_sha256':hashlib.sha256(args.probe.read_bytes()).hexdigest(),
            'adf_sha256':hashlib.sha256(args.adf.read_bytes()).hexdigest(),
            'flight_state_seeded':False,'cases':[]}
    for rate in (50,60):
        for case in manifest['cases']:
            for next_mission in (0,1):
                work=args.output/f"{rate}-mode-{case['mode']}-{'next' if next_mission else 'select'}"
                work.mkdir()
                config=bytes.fromhex(case['initial_config_hex'])
                assert hashlib.sha256(config).hexdigest()==case['initial_config_sha256']
                (work/'config').write_bytes(config)
                run=subprocess.run([str(args.probe.resolve()),str(args.adf.resolve()),str(work.resolve()),
                    str(rate),str(case['mode']),str(next_mission),str((work/'controls.e9k').resolve())],
                    cwd=ROOT,capture_output=True,text=True,timeout=60)
                (work/'run.log').write_text(run.stdout+run.stderr,encoding='utf-8')
                rows=[json.loads(line) for line in run.stdout.splitlines() if line.startswith('{')]
                result={'rate':rate,'mode':case['mode'],'next':bool(next_mission),'exit':run.returncode,
                        'passed':run.returncode==0 and any(row.get('passed') for row in rows),
                        'transitions':rows}
                report['cases'].append(result)
                report['passed']=all(c['passed'] for c in report['cases'])
                (args.output/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
                print(f"{rate} mode {case['mode']} next={next_mission}: {result['passed']}",flush=True)
    return int(not report['passed'])

if __name__=='__main__':raise SystemExit(main())
