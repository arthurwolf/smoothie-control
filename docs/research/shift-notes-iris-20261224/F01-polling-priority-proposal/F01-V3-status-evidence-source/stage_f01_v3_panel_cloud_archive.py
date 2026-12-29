#!/usr/bin/env python3
"""Exactly the reviewed portable panel component; no unrelated native desktop/runner files."""
import pathlib,hashlib,json,tarfile,os
d=pathlib.Path(__file__).resolve().parent
root=pathlib.Path('/media/arthur/build/iris-bench-plotter-priority-v3-20261229')
manifest=root/'panel-sources.json'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(manifest)=='2b9eda4ff69a1968f97641697133c694f37a24ae8073d5d1341aa5f2de221ede'
entries=json.loads(manifest.read_text());assert len(entries)==1118
for n,h in entries.items():
 p=root/'panel-source'/n
 assert p.is_file() and not p.is_symlink() and sha(p)==h,n
out=pathlib.Path('/media/arthur/build/iris-bench-plotter-priority-v3-panel-cloud-input-20261229.tar.gz')
assert not out.exists()
os.umask(0o077)
with tarfile.open(out,'x:gz',compresslevel=3) as t:
 t.add(manifest,arcname='panel-sources.json',recursive=False)
 for n in entries:t.add(root/'panel-source'/n,arcname='panel-source/'+n,recursive=False)
with tarfile.open(out,'r:gz') as t:
 names=t.getnames();assert len(names)==1119
 assert set(names)=={'panel-sources.json'}|{'panel-source/'+n for n in entries}
 for n,h in entries.items():assert hashlib.sha256(t.extractfile('panel-source/'+n).read()).hexdigest()==h,n
j={'status':'exact task-owned input archive, no compilation or transfer yet','path':str(out),'bytes':out.stat().st_size,'sha256':sha(out),'manifest_sha256':sha(manifest),'source_entries':1118,'other_entries':1}
(d/'F01-V3-panel-cloud-archive.PRIVATE.json').write_text(json.dumps(j,indent=2)+'\n')
print(json.dumps(j,indent=2))
