"""Run the compact demo matrix with a fresh typed image for each process."""
import argparse
from pathlib import Path
import subprocess


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runner',type=Path,required=True)
    parser.add_argument('--adf',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    for services,flight in ((50,25),(60,30),(50,50),(60,60)):
        for catchup in (0,1):
            case=args.output/f'{services}-{flight}-{catchup}';case.mkdir(exist_ok=True)
            result=subprocess.run([str(args.runner.resolve()),str(args.adf.resolve()),str(case.resolve()),
                str(services),str(flight),'1',str(catchup)],capture_output=True,text=True,timeout=300)
            (case/'run.log').write_text(result.stdout+result.stderr)
            print(result.stdout+result.stderr,end='',flush=True)
            if result.returncode:return result.returncode
    return 0


if __name__=='__main__':raise SystemExit(main())
