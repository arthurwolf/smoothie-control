#!/usr/bin/env python3
"""Machine-only immutable inputs for the installed ni-build bash whole-job route."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--suite', choices=('all', 'native', 'typescript', 'cmake', 'probing'), default='all')
    args = parser.parse_args()
    output = args.output.resolve()
    if output.parent != Path('/media/arthur/build') or not output.name.startswith('smoothie-control-machine-'):
        raise SystemExit('Choose a fresh task-owned directory directly under /media/arthur/build')
    subprocess.run(['findmnt', '--mountpoint', '/media/arthur/build'], check=True, capture_output=True)
    output.mkdir(exist_ok=False)
    (output / '.scratch-reaper').touch()
    (output / 'owner.json').write_text(json.dumps({'pid': os.getpid(), 'boot_id': Path('/proc/sys/kernel/random/boot_id').read_text().strip()}))
    def progress(status, percent, message, **extra):
        record = dict(job_id=output.name, status=status, percent=percent, message=message, details='What: Portable machine TypeScript/C++17 verification\nWhy: Compile and execute real service and protocol regressions\nNow: '+message+'\nNext: Inspect the verified terminal receipt\nWatch: No physical transport or machine connection', **extra)
        temporary=output/'progress.next'
        temporary.write_text(json.dumps(record)+'\n')
        temporary.replace(output/'progress.json')
    progress('running',10,'Snapshotting machine and canonical contract verification inputs')
    project=Path(__file__).resolve().parents[4]
    snapshot=output/'source'
    snapshot.mkdir()
    inputs=('contracts/native','contracts/fixtures','packages/contracts','packages/machine','native/machine','native/core')
    for relative in inputs:
        destination=snapshot/relative
        destination.parent.mkdir(parents=True,exist_ok=True)
        shutil.copytree(project/relative,destination,ignore=shutil.ignore_patterns('node_modules','target','__pycache__'))
    hashes={str(p.relative_to(snapshot)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(snapshot.rglob('*')) if p.is_file()}
    (output/'source-hashes.json').write_text(json.dumps(hashes,indent=2)+'\n')
    (output/'artifacts').mkdir()
    command=['nice','-n','10','ionice','-c','3','ni-build','arm','--root',str(snapshot),'--out',str(output/'artifacts')]
    for relative in inputs: command.extend(['--include',relative])
    command.extend(['--','bash','native/machine/tests/run.sh',args.suite])
    progress('running',35,'Remote machine '+args.suite+' compiler and regression checks')
    try:
        with (output/'output.log').open('w') as log:
            result=subprocess.run(command,cwd=snapshot,stdout=log,stderr=subprocess.STDOUT)
        (output/'result.json').write_text(json.dumps({'command':command,'exit_code':result.returncode})+'\n')
        if result.returncode:
            progress('error',100,'Remote machine verification attempt failed',error='Remote verification exit '+str(result.returncode))
        else:
            progress('done',100,'Remote machine '+args.suite+' verification passed with returned receipt')
        return result.returncode
    except Exception as error:
        progress('error',100,'Machine verification launcher failed',error=str(error))
        raise


if __name__=='__main__':
    sys.exit(main())
