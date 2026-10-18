#!/usr/bin/env python3
"""One progress observation; the Ilium server owns recurring observations."""
import json
from pathlib import Path
import sys
root=Path(sys.argv[1])
if not (root/'progress.json').exists():
    print(json.dumps(dict(job_id=root.name,status='not-started-yet',percent=0,message='Preparing immutable machine parity verification snapshot')))
    sys.exit(0)
record=json.loads((root/'progress.json').read_text())
if record['status']=='running':
    owner=json.loads((root/'owner.json').read_text())
    process=Path('/proc')/str(owner['pid'])
    alive=owner['boot_id']==Path('/proc/sys/kernel/random/boot_id').read_text().strip() and process.exists()
    if alive:
        try: alive='run_remote.py' in (process/'cmdline').read_bytes().decode(errors='replace')
        except OSError: alive=False
    if not alive:
        record=json.loads((root/'progress.json').read_text())
        if record['status']=='running':record.update(status='error',message='Machine verification process vanished without terminal result',error='Preserve remote job and inspect its receipt before retrying')
print(json.dumps(record))
