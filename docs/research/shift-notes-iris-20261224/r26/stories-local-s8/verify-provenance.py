import hashlib,json
from pathlib import Path
stage=Path('/media/arthur/tmp/iris-control-r26-local-lane1-s8-20261226')
prior=Path('/media/arthur/tmp/iris-control-r26-local-lane1-s7-20261226')
source=Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/source-r26-stories-main')
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
x=json.load(open(stage/'PROVENANCE.json'));m=source.parent/'r26-stories-main-source-manifest.json'
assert sha(m)==x['manifest_sha256'] and sha(prior/'attempt.log')==x['prior_full_manifest_receipt_sha256'] and sha(prior/'CHECKPOINT.json')==x['prior_checkpoint_sha256']
assert (prior/'exit-code').read_text().strip()=='0'
paths=json.load(open(m));assert len(paths)==x['prior_full_hash_count'] and all((source/f).stat().st_mtime_ns<=x['prior_checkpoint_mtime_ns'] for f in paths)
project=Path.home()/'dev/smoothieware/smoothie-control'
assert all(sha(project/f)==h for f,h in x['exact_current_authored_route_hashes'].items())
print('Prior exact frozen manifest provenance retained; 1517 unchanged file timestamps, three current authored route hashes match',flush=True)
